"""Original ADSP-2105 morph arithmetic and cycle workload, using local MAME.
No commercial ROM is read or required. Generates only our own test boot image.
"""
from pathlib import Path
import argparse, subprocess, time, concurrent.futures, json, re
def imm(reg,v): return 0x400000 | ((v & 0xffff)<<4) | reg
def read(reg,addr): return 0x800000 | (addr<<4) | reg
def write(reg,addr): return 0x900000 | (addr<<4) | reg
def mac(kind,x=0,y=0): return 0x200000 | (kind<<13) | (y<<11) | (x<<8) | 15
def jump(pc): return 0x18000f | (pc<<4)
def boot(words):
    n=(len(words)+7)//8
    assert 0<n<=128
    data=bytearray(65536)
    for i,w in enumerate(words): data[i*4:i*4+3]=w.to_bytes(3,'big')
    data[3]=n-1
    return data

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('--mame',type=Path,required=True)
    ap.add_argument('--seconds',type=int,default=4)
    args=ap.parse_args()
    exe=args.mame.resolve()
    root=Path(__file__).resolve().parent
    rom=root/'roms'/'vortexsynthetic'
    rom.mkdir(parents=True,exist_ok=True)
    # MX0=.5, MX1=-.25. MY0=.75, MY1=.25.
    # MR = MX0*MY0 + MX1*MY1 => MR1=.3125 (0x2800).
    words=[imm(2,0x4000),imm(3,0xe000),imm(6,0x6000),imm(7,0x2000),
           mac(4),mac(8,1,1),write(12,0x3800)]
    entry=len(words)
    # 106 x read / signed multiply / store, plus NOP and jump.
    # 320 instructions per synthetic stereo frame, no busy-loop shortcut.
    for i in range(106):
        addr=0x3800+(i%32)
        words += [read(2,addr),mac(4),write(12,addr)]
    words += [0,jump(entry)]
    (rom/'synthetic.bin').write_bytes(boot(words))
    def command(extra):
        return [str(exe),'vortexsynthetic','-rompath',str(root/'roms'),
                '-cfg_directory',str(root/'cfg'),'-nvram_directory',str(root/'nvram'),
                '-skip_gameinfo',*extra]
    debug=root/'verify.script'
    trace=root/'verify.trace'
    trace.unlink(missing_ok=True)
    debug.write_text('trace '+str(trace)+',,noloop,{tracelog "PC=%04X MR1=%04X",pc,mr1}\nstep 8\ntrace off\ntraceflush\nquit\n')
    try:
        result=subprocess.run(command(['-video','none','-sound','none','-debug','-debugger','windows','-debugscript',str(debug)]),cwd=root,capture_output=True,text=True,timeout=15)
        print('Verification exit:',result.returncode, (result.stdout+result.stderr)[-1200:],flush=True)
    except subprocess.TimeoutExpired:
        print('Debugger unavailable or timed out; arithmetic not verified',flush=True)
    if trace.exists():
        lines=trace.read_text(errors='replace')
        print(lines[:2500],flush=True)
        print('Arithmetic result:', 'PASS' if re.search(r'MR1=2800',lines,re.I) else 'NOT VERIFIED',flush=True)
    def run(i):
        t=time.perf_counter()
        r=subprocess.run(command(['-bench',str(args.seconds),'-noreadconfig','-nowriteconfig']),cwd=root,capture_output=True,text=True,timeout=60)
        return dict(worker=i,elapsed=round(time.perf_counter()-t,3),returncode=r.returncode,output=(r.stdout+r.stderr)[-1300:])
    single=run(1)
    print('SINGLE',json.dumps(single),flush=True)
    t=time.perf_counter()
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        dual=list(pool.map(run,(1,2)))
    result={'single':single,'dual':dual,'dual_wall_seconds':round(time.perf_counter()-t,3)}
    print('DUAL',json.dumps(result),flush=True)
    (root/'benchmark.json').write_text(json.dumps(result,indent=2))
if __name__=='__main__': main()
