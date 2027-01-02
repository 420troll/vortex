#!/usr/bin/env python3
"""Reproducible exact firmware optimization lab. Local ROM stays private."""
import argparse,io,json,pathlib,statistics,subprocess,tarfile,tempfile,time
PIN='60d0c5c8114b4fd6bf36fffa73fc5350adb0fd76'
HERE=pathlib.Path(__file__).resolve().parent
def patch(p,old,new):
 s=p.read_text()
 if s.count(old)!=1:raise RuntimeError(f'{p.name}: unexpected anchor {old[:100]}')
 p.write_text(s.replace(old,new,1))
def materialize(src,work,variant):
 data=subprocess.check_output(['git','-C',str(src),'archive',PIN,'machines/vortex/core','LICENSE'])
 with tarfile.open(fileobj=io.BytesIO(data)) as t:t.extractall(work,filter='data')
 c=work/'machines/vortex/core'
 if variant in ('fastregs','predecode','combined'):
  ops=c/'adsp2105_ops.inc'
  s=ops.read_text();a=s.index('void Adsp2105::write_reg0(');b=s.index('\nvoid Adsp2105::write_reg1(',a)
  # All 16 group-0 registers are already mapped by m_read0_ptr. Preserve the three
  # special write semantics and fallback on any invalid index.
  s=s[:a]+'''void Adsp2105::write_reg0(int regnum, int32_t val)
{
 if (unsigned(regnum) >= 16) return;
 if (regnum == 0x09 || regnum == 0x0d) val = int8_t(val);
 *m_read0_ptr[regnum] = int16_t(val);
 if (regnum == 0x0c) m_core.mr.mrx.mr2.s = int16_t(val) >> 15;
}
'''+s[b:];ops.write_text(s)
 if variant in ('predecode','combined'):
  h=c/'adsp2105.h';cpu=c/'adsp2105.cpp'
  # Exact raw word guard handles every possible write, including boot and restoration.
  # Only supported immediate and immediate DM group-0 forms are cached; all others
  # go through the unchanged semantic implementation.
  patch(h,'uint32_t m_pmInt[1024]{};', '''struct TfxDecoded { uint32_t tag=0xffffffffu; uint16_t arg=0; uint8_t reg=0, kind=0; };
 TfxDecoded m_tfxDecoded[1024]{};
 uint32_t m_pmInt[1024]{};''')
  patch(cpu,'execute_op(op);', '''{
   auto &d = m_tfxDecoded[m_ppc & 0x3ff];
   if (d.tag != op) {
    d.tag=op; d.reg=op&15; d.kind=0;
    unsigned high=op>>16;
    if ((high&0xf0)==0x40){d.kind=1;d.arg=(op>>4)&0xffff;}
    else if ((high&0xfc)==0x80){d.kind=2;d.arg=(op>>4)&0x3fff;}
    else if ((high&0xfc)==0x90){d.kind=3;d.arg=(op>>4)&0x3fff;}
   }
   switch(d.kind){
    case 1:write_reg0(d.reg,d.arg);break;
    case 2:write_reg0(d.reg,data_read(d.arg));break;
    case 3:data_write(d.arg,read_reg0(d.reg));break;
    default:execute_op(op);break;
   }
  }''')
 if variant in ('gains','combined'):
  h=c/'unit.h';u=c/'unit.cpp'
  patch(h,'double m_adcNoise = 0, m_dacNoise = 0;', '''double m_tfxGain[16]{}, m_tfxAtten[32]{};
 double m_tfxLastShare=-1, m_tfxHiss=0;
 double m_adcNoise = 0, m_dacNoise = 0;''')
  patch(u,'m_hostRate = hostRate;', '''m_hostRate = hostRate;
 for(int i=0;i<16;++i)m_tfxGain[i]=(i?std::pow(10.0,1.5*i/20):1.0)/kCodecFS;
 for(int i=0;i<32;++i)m_tfxAtten[i]=std::pow(10.0,-1.5*i/20);
 m_tfxLastShare=-1;''')
  patch(u,'const double toCodec = (gain != 0 ? std::pow(10.0, 1.5 * gain / 20) : 1.0) / kCodecFS;','const double toCodec = m_tfxGain[gain];')
  patch(u,'const double hiss = analog::inputNoise(share) * std::sqrt(0.5 * analog::kRate);','if(share!=m_tfxLastShare){m_tfxLastShare=share;m_tfxHiss=analog::inputNoise(share)*std::sqrt(0.5*analog::kRate);}\n const double hiss=m_tfxHiss;')
  patch(u,'d *= std::pow(10.0, -1.5 * atten / 20);','d *= m_tfxAtten[atten];')
 return c
def main():
 p=argparse.ArgumentParser();p.add_argument('lemus',type=pathlib.Path);p.add_argument('rom',type=pathlib.Path);p.add_argument('--out',type=pathlib.Path,required=True)
 p.add_argument('--variants',nargs='+',default=['reference','fastregs','predecode','gains','combined','compiler']);p.add_argument('--repeat',type=int,default=2);a=p.parse_args()
 if a.out.exists():raise FileExistsError(a.out)
 if not a.variants or a.variants[0]!='reference' or a.repeat<1:raise ValueError('Run reference first and use repeat >=1')
 result={'revision':PIN,'host_rate':44100,'seconds_per_pair':3,'variants':{}}
 ref=None
 with tempfile.TemporaryDirectory(prefix='tfx-perf-') as tmp:
  root=pathlib.Path(tmp)
  for v in a.variants:
   if v not in ('reference','fastregs','predecode','gains','combined','compiler'):raise ValueError(v)
   w=root/v;w.mkdir();c=materialize(a.lemus,w,v);exe=w/'probe'
   flags=['-O3','-flto'] if v=='compiler' else ['-O2']
   subprocess.run(['g++',*flags,'-ffp-contract=off','-std=c++17','-I'+str(c),str(HERE/'parity.cpp'),*[str(c/f) for f in ('adsp2105.cpp','board.cpp','unit.cpp','adsp21xx_dasm.cpp')],'-o',str(exe)],check=True)
   runs=[]
   for i in range(a.repeat):
    rows=[s.split() for s in subprocess.check_output([str(exe),str(a.rom)],text=True).splitlines()]
    if len(rows)!=16 or any(len(x)!=8 for x in rows):raise RuntimeError('incomplete run')
    runs.append(rows)
   exact=[r[:5]+[r[7]] for r in runs[0]]
   if not all([r[:5]+[r[7]] for r in k]==exact for k in runs):raise RuntimeError('reference repeatability failure')
   if ref is None:ref=exact
   avg=statistics.median(statistics.mean(float(r[5]) for r in k) for k in runs)
   result['variants'][v]={'parity':exact==ref,'average_pct':avg,'worst_pct':max(float(r[6]) for k in runs for r in k),'runs':runs}
   print(f'{v}: parity={exact==ref} average={avg:.3f}% worst={result["variants"][v]["worst_pct"]:.3f}%',flush=True)
   stage=a.out.with_suffix('.tmp');stage.write_text(json.dumps(result,indent=2));stage.replace(a.out)
if __name__=='__main__':main()
