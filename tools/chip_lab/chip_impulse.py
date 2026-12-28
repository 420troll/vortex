"""Original, firmware-independent two-tap feedback impulse test.
Each output sample is computed by the MAME ADSP-2105 instruction interpreter.
The debugger is used for extraction, not a real-time audio connection.
"""
from pathlib import Path
import argparse, subprocess, re, wave, struct, json
from chip_bench import imm, read, write, mac, jump, boot

def run(exe,root,morph):
    ring=128
    base=0x3800
    # Both routes share a delay history. Interpolate signed Q15 feedback gains.
    a=round(0.82*(1-morph)*32768)
    b=round(0.82*morph*32768)
    words=[imm(2,0)]
    words += [write(2,base+i) for i in range(ring)]
    # Impulse at t=-1; process 4096 frames starting at t=0.
    words += [imm(2,16384),write(2,base+ring-1),imm(6,a),imm(7,b)]
    entry=len(words)
    output_pcs=set()
    for i in range(ring):
        words += [read(2,base+((i-16)%ring)),read(3,base+i),mac(4),mac(8,1,1)]
        output_pcs.add(len(words))
        words += [write(12,base+i)]
    words += [jump(entry)]
    rom=root/'roms'/'vortexsynthetic'
    rom.mkdir(parents=True,exist_ok=True)
    (rom/'synthetic.bin').write_bytes(boot(words))
    label=str(round(morph*100)).zfill(3)
    trace=root/f'impulse-{label}.trace'
    trace.unlink(missing_ok=True)
    script=root/f'impulse-{label}.script'
    frames=4096
    step=entry+frames*5+(frames//ring)+2
    script.write_text(f'trace {trace},,noloop,{{tracelog "PC=%04X MR1=%04X",pc,mr1}}\nstep {step}\ntrace off\ntraceflush\nquit\n')
    cmd=[str(exe),'vortexsynthetic','-rompath',str(root/'roms'),
         '-cfg_directory',str(root/'cfg'),'-nvram_directory',str(root/'nvram'),
         '-skip_gameinfo','-video','none','-sound','none','-debug','-debugger','windows',
         '-debugscript',str(script),'-window']
    p=subprocess.run(cmd,cwd=root,capture_output=True,text=True,timeout=60)
    if p.returncode or not trace.exists(): raise RuntimeError(p.stdout+p.stderr)
    y=[]
    for line in trace.read_text(errors='replace').splitlines():
        match=re.search(r'PC=([0-9A-F]{4}) MR1=([0-9A-F]{4})',line,re.I)
        if match and int(match[1],16) in output_pcs:
            v=int(match[2],16)
            y.append(v if v<32768 else v-65536)
    y=y[:frames]
    assert len(y)==frames, f'only {len(y)} captured'
    expected=[0]*ring
    expected[-1]=16384
    ref=[]
    for n in range(frames):
        i=n%ring
        v=(expected[(i-16)%ring]*a+expected[i]*b)//32768
        expected[i]=v
        ref.append(v)
    error=max(abs(x-z) for x,z in zip(y,ref))
    assert error<=1, f'actual core differs by {error} LSB'
    with wave.open(str(root/f'impulse-{label}.wav'),'wb') as w:
        w.setnchannels(1);w.setsampwidth(2);w.setframerate(31250)
        w.writeframes(struct.pack(f'<{len(y)+1}h',16384,*y))
    report=dict(morph=morph,frames=len(y),max_q15_error=error,first_nonzero=[i+1 for i,x in enumerate(y) if x][:12],peak=max(map(abs,y)))
    print(json.dumps(report),flush=True)
    return report

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--mame',type=Path,required=True);args=p.parse_args()
    root=Path(__file__).resolve().parent/'impulse';root.mkdir(exist_ok=True)
    results=[run(args.mame.resolve(),root,m) for m in (0,.5,1)]
    (root/'results.json').write_text(json.dumps(results,indent=2))
