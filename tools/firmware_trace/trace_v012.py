#!/usr/bin/env python3
"""Offline, observation-only ADSP-2105/board tracer for Lemus LX-FX-V 0.1.2.
Creates an isolated temporary copy; never writes to the ROM or original checkout.
Outputs only aggregate observed memory access metadata and audio hashes.
Integrates AGPL upstream locally; keep its source and notices with any distributed build.
"""
import argparse
import json
import pathlib
import shutil
import subprocess
import tempfile

CPP = r'''
#include "unit.h"
#include <fstream>
#include <iostream>
#include <map>
#include <tuple>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <cstdlib>
using namespace vortex;
struct Counts {
 uint64_t n=0, changed=0;
 unsigned lo=65536, hi=0;
 void add(unsigned a, bool c){++n; changed+=c;lo=std::min(lo,a);hi=std::max(hi,a);}
};
static bool on=false;
static std::map<std::pair<int,unsigned>,Counts> counts;
namespace vortex {
void tfxTrace(int kind,unsigned pc,unsigned addr,bool changed) {
 if(on) counts[{kind,pc}].add(addr,changed);
}
}
int main(int argc,char**argv) {
 if(argc!=5)return 2;
 std::ifstream f(argv[1],std::ios::binary);
 std::vector<uint8_t> rom((std::istreambuf_iterator<char>(f)),{});
 if(!Board::checkRom(rom)){std::cerr<<"ROM mismatch\n";return 2;}
 int preset=std::atoi(argv[2]), action=std::atoi(argv[3]), trace=std::atoi(argv[4]);
 if(preset<1||preset>16)return 2;
 Unit u(std::move(rom));u.factoryInitialize();u.powerOn();auto& b=u.board();
 b.setKnob(Board::kProgram,preset-1);
 uint32_t rng=12345;uint64_t hash=14695981039346656037ULL;
 auto frame=[&](){rng=rng*1664525u+1013904223u;
  int16_t x=int16_t((int32_t(rng>>16)-32768)/4),l=0,r=0;
  b.runFrame(x,x,l,r);
  hash=(hash^uint16_t(l))*1099511628211ULL;
  hash=(hash^uint16_t(r))*1099511628211ULL;
 };
 for(int i=0;i<93750;++i)frame();
 hash=14695981039346656037ULL;
 on=trace!=0;
 for(int w=0;w<15;++w){
  counts.clear();
  if(action&&w==0)b.setSwitch(Board::kAB,true);
  for(int j=0;j<3125;++j){
   if(action&&w==1&&j==1563)b.setSwitch(Board::kAB,false);
   frame();
  }
  std::cout<<"{\"window\":"<<w<<",\"bank\":"<<(b.relay()?1:0)<<",\"sites\":[";
  bool first=true;
  for(auto const& item:counts){
   auto k=item.first;auto c=item.second;
   if(!first) std::cout<<",";first=false;
   std::cout<<"["<<k.first<<","<<k.second<<","<<c.n<<","<<c.changed<<","<<c.lo<<","<<c.hi<<"]";
  }
  std::cout<<"]}\n";
 }
 on=false;
 std::cout<<"{\"audio_hash\":\""<<std::hex<<hash<<"\"}\n";
}
'''

DECL = 'namespace vortex { void tfxTrace(int, unsigned, unsigned, bool); }\n'
def patch(file,old,new):
    s=file.read_text()
    if s.count(old)!=1: raise RuntimeError(f"Expected unique trace anchor in {file.name}: {old}")
    file.write_text(s.replace(old,new,1))

def build(src,work):
    core=work/'core'
    shutil.copytree(src/'machines/vortex/core',core)
    h=core/'adsp2105.h'; cpu=core/'adsp2105.cpp'; board=core/'board.cpp'
    patch(h,'uint32_t pc() const { return m_pc; }',
          'uint32_t pc() const { return m_pc; }\n\tuint32_t tfxLastPc() const { return m_ppc; }')
    for f in (cpu,board):
        f.write_text(DECL+f.read_text())
    patch(cpu,'m_pmInt[addr] = data & 0xffffff;',
          'tfxTrace(0,m_ppc,addr,m_pmInt[addr]!=(data & 0xffffff));\n\t\tm_pmInt[addr] = data & 0xffffff;')
    patch(cpu,'if (addr < 0x3a00) m_dmInt[addr - 0x3800] = data;',
          'if (addr < 0x3a00) { tfxTrace(1,m_ppc,addr,m_dmInt[addr-0x3800]!=data); m_dmInt[addr - 0x3800] = data; }')
    patch(board,'if (!(addr & 0x0800)) return m_dram[m_dramAddr];',
          'if (!(addr & 0x0800)) { tfxTrace(2,m_cpu.tfxLastPc(),m_dramAddr,false); return m_dram[m_dramAddr]; }')
    patch(board,'case 1: m_dram[m_dramAddr] = data; break;',
          'case 1: tfxTrace(3,m_cpu.tfxLastPc(),m_dramAddr,m_dram[m_dramAddr]!=data); m_dram[m_dramAddr] = data; break;')
    probe=work/'probe.cpp';probe.write_text(CPP)
    exe=work/'probe'
    subprocess.run(['g++','-O2','-std=c++17','-I'+str(core),str(probe),
      *[str(core/x) for x in ('adsp2105.cpp','board.cpp','unit.cpp','adsp21xx_dasm.cpp')],'-o',str(exe)],check=True)
    return exe

def run(exe,rom,preset,action,trace):
    output=subprocess.check_output([str(exe),str(rom),str(preset),str(action),str(trace)],text=True)
    data=[json.loads(x) for x in output.splitlines()]
    assert len(data)==16 and 'audio_hash' in data[-1]
    return data[:-1],data[-1]['audio_hash']

def summarize(windows):
    result={}
    for kind,label in enumerate(('pm_write','dm_write','dram_read','dram_write')):
        sites=[row for w in windows for row in w['sites'] if row[0]==kind]
        per_window=[sum(r[2] for r in w['sites'] if r[0]==kind) for w in windows]
        writer={}
        for _,pc,n,c,lo,hi in sites:
            writer[pc]=writer.get(pc,0)+n
        result[label]={'total':sum(per_window),'peak_100ms':max(per_window),
          'sites':len(writer),'top_pc_counts':sorted(writer.items(),key=lambda t:-t[1])[:5]}
    return result

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('source',type=pathlib.Path);p.add_argument('rom',type=pathlib.Path)
    p.add_argument('presets',type=int,nargs='*',default=[1,9,16])
    p.add_argument('--out',type=pathlib.Path,help='optional private JSON report with per-window site aggregates')
    a=p.parse_args()
    source=a.source.resolve();rom=a.rom.resolve()
    head=subprocess.check_output(['git','-C',str(source),'rev-parse','HEAD'],text=True).strip()
    if head!='60d0c5c8114b4fd6bf36fffa73fc5350adb0fd76':
        raise RuntimeError('Expected pinned Lemus 0.1.2 checkout; inspect anchors and revalidate before adapting.')
    reports=[]
    with tempfile.TemporaryDirectory(prefix='tfx-adsp-trace-') as tmp:
        exe=build(source,pathlib.Path(tmp))
        for preset in a.presets:
            c,ch=run(exe,rom,preset,0,1)
            m,mh=run(exe,rom,preset,1,1)
            _,untraced=run(exe,rom,preset,1,0)
            if mh!=untraced:raise RuntimeError('Trace changed output hash')
            report={'preset':preset,'control':summarize(c),'morph':summarize(m),
                    'bank_control':c[-1]['bank'],'bank_morph':m[-1]['bank'],
                    'trace_on_off_audio_hash_match':True}
            print(json.dumps(report),flush=True)
            reports.append(dict(report,control_windows=c,morph_windows=m))
        if a.out:
            with a.out.open('x') as f:json.dump(reports,f,indent=2)
if __name__=='__main__':main()
