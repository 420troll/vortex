#!/usr/bin/env python3
"""Firmware workbench V0.2, built from pinned local Lemus and user-owned ROM.
Private report only: sampled ordered DRAM addresses, not ROM words/code or audio.
"""
import argparse,json,pathlib,subprocess,tempfile,shutil,collections,hashlib,time,tarfile,io
PIN='60d0c5c8114b4fd6bf36fffa73fc5350adb0fd76'
HERE=pathlib.Path(__file__).resolve().parent
def patch(p,a,b):
    s=p.read_text()
    if s.count(a)!=1: raise ValueError(f'Unexpected anchor {p.name}: {a}')
    p.write_text(s.replace(a,b,1))
def build(source,work,compiler,trace):
    archive=subprocess.check_output(['git','-C',str(source),'archive',PIN,'machines/vortex/core'])
    with tarfile.open(fileobj=io.BytesIO(archive)) as t:t.extractall(work,filter='data')
    core=work/'machines/vortex/core'
    if trace:
        h=core/'adsp2105.h';cpu=core/'adsp2105.cpp';board=core/'board.cpp'
        patch(h,'uint32_t pc() const { return m_pc; }','uint32_t pc() const { return m_pc; }\n uint32_t tfxLastPc() const { return m_ppc; }')
        for p in (cpu,board):p.write_text('namespace vortex { void tfxTrace(int,unsigned,unsigned,bool); }\n'+p.read_text())
        patch(cpu,'m_pmInt[addr] = data & 0xffffff;','tfxTrace(0,m_ppc,addr,m_pmInt[addr]!=(data & 0xffffff)); m_pmInt[addr] = data & 0xffffff;')
        patch(cpu,'if (addr < 0x3a00) m_dmInt[addr - 0x3800] = data;','if (addr < 0x3a00) {tfxTrace(1,m_ppc,addr,m_dmInt[addr - 0x3800]!=data); m_dmInt[addr - 0x3800] = data;}')
        patch(board,'if (!(addr & 0x0800)) return m_dram[m_dramAddr];','if (!(addr & 0x0800)) {tfxTrace(2,m_cpu.tfxLastPc(),m_dramAddr,false);return m_dram[m_dramAddr];}')
        patch(board,'case 1: m_dram[m_dramAddr] = data; break;','case 1: tfxTrace(3,m_cpu.tfxLastPc(),m_dramAddr,m_dram[m_dramAddr]!=data);m_dram[m_dramAddr] = data;break;')
    exe=work/'probe'
    subprocess.run([compiler,'-O2','-std=c++17','-I'+str(core),str(HERE/'ordered_probe.cpp'),*[str(core/x) for x in ('adsp2105.cpp','board.cpp','unit.cpp','adsp21xx_dasm.cpp')],'-o',str(exe)],check=True)
    return exe
def run(exe,rom,preset,action,trace):
    rows=[json.loads(x) for x in subprocess.check_output([str(exe),str(rom),str(preset),str(action),str(trace)],text=True).splitlines()]
    if len(rows)!=51 or any(w['overflow'] for w in rows[:-1]):raise RuntimeError('Trace incomplete or overflow')
    return rows[:-1],rows[-1]['hash']
def summarize(rows):
    # Use only 12R/4W frames. Compare 12 read addresses against each of the four
    # same-frame write addresses modulo 64K; offsets are hypotheses, not measured delay lengths.
    windows=[]
    for w in rows:
        offsets=[[[] for _ in range(4)] for _ in range(12)]
        pcs=collections.Counter();valid=0
        for _,events in w['frames']:
            rr=[x for x in events if x[0]==2];ww=[x for x in events if x[0]==3]
            if len(rr)!=12 or len(ww)!=4:continue
            valid+=1;pcs[tuple(x[1] for x in rr+ww)]+=1
            for i,r in enumerate(rr):
                for j,v in enumerate(ww):offsets[i][j].append((v[2]-r[2])%65536)
        # Circular range by largest gap, so wrap at 0 does not look like 65K movement.
        def stats(values):
            if not values:return None
            v=sorted(set(values));g=[(v[(i+1)%len(v)]-v[i])%65536 for i in range(len(v))]
            if len(v)==1:return [v[0],0]
            i=max(range(len(v)),key=lambda i:g[i])
            return [v[(i+1)%len(v)],65536-g[i]]
        windows.append({**{k:v for k,v in w.items() if k!='frames'},'valid_samples':valid,
                        'offsets':[[stats(x) for x in line] for line in offsets],
                        'dominant_order':list(pcs.most_common(1)[0][0]) if pcs else [],
                        'order_variants':len(pcs)})
    return windows
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('source',type=pathlib.Path);p.add_argument('rom',type=pathlib.Path);p.add_argument('--out',type=pathlib.Path,required=True)
    p.add_argument('--raw-out',type=pathlib.Path,help='optional private JSONL with 25 ordered snapshots per window')
    p.add_argument('--presets',nargs='+',type=int,default=list(range(1,17)));p.add_argument('--compiler',default='g++')
    p.add_argument('--export-exe',type=pathlib.Path,help='copy pristine test executable for local portability checks')
    a=p.parse_args();a.source=a.source.resolve();a.rom=a.rom.resolve()
    if a.out.exists():raise FileExistsError(a.out)
    if a.raw_out and a.raw_out.exists():raise FileExistsError(a.raw_out)
    if subprocess.check_output(['git','-C',str(a.source),'rev-parse','HEAD'],text=True).strip()!=PIN:raise ValueError('Wrong Lemus revision')
    result={'pin':PIN,'rom_sha256':hashlib.sha256(a.rom.read_bytes()).hexdigest(),'rate':31250,'window_frames':3125,'sampling_stride':125,'pairs':[]}
    with tempfile.TemporaryDirectory(prefix='tfx-fw02-') as tmp:
        root=pathlib.Path(tmp);t=root/'trace';n=root/'pristine';t.mkdir();n.mkdir()
        tx=build(a.source,t,a.compiler,True);nx=build(a.source,n,a.compiler,False)
        if a.export_exe:shutil.copy2(nx,a.export_exe)
        for pair in a.presets:
            start=time.monotonic()
            control,ch=run(tx,a.rom,pair,0,1);morph,mh=run(tx,a.rom,pair,1,1)
            _,gold=run(nx,a.rom,pair,1,0)
            if mh!=gold:raise RuntimeError(f'Pair {pair} instrumented != pristine audio')
            if a.raw_out:
                with a.raw_out.open('a',encoding='utf-8') as raw:raw.write(json.dumps({'pair':pair,'control':control,'morph':morph},separators=(',',':'))+'\n')
            c=summarize(control);m=summarize(morph)
            result['pairs'].append({'pair':pair,'control':c,'morph':m,'control_hash':ch,'morph_hash':mh,'pristine_match':True})
            print(f'pair {pair:02}: pristine match; lamps A/B start {m[0]["A"]:.2f}/{m[0]["B"]:.2f}, mid {m[25]["A"]:.2f}/{m[25]["B"]:.2f}, end {m[-1]["A"]:.2f}/{m[-1]["B"]:.2f}; {time.monotonic()-start:.2f}s',flush=True)
            # Atomic checkpoint, retains completed pairs if an experiment fails.
            stage=a.out.with_suffix('.tmp');stage.write_text(json.dumps(result,separators=(',',':')));stage.replace(a.out)
if __name__=='__main__':main()
