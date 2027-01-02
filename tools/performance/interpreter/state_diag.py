#!/usr/bin/env python3
"""Private state mismatch diagnosis, no state bytes retained/exported."""
import pathlib,struct,subprocess,sys,tempfile
from performance import materialize
here=pathlib.Path(__file__).resolve().parent
src=pathlib.Path(sys.argv[1]);rom=pathlib.Path(sys.argv[2])
with tempfile.TemporaryDirectory(prefix='tfx-state-') as tmp:
 root=pathlib.Path(tmp);states=[]
 for variant in ('reference','predecode'):
  w=root/variant;w.mkdir();c=materialize(src,w,variant);exe=w/'probe';snapshot=w/'state'
  subprocess.run(['g++','-O2','-ffp-contract=off','-std=c++17','-I'+str(c),str(here/'state_diag.cpp'),*[str(c/f) for f in ('adsp2105.cpp','board.cpp','unit.cpp','adsp21xx_dasm.cpp')],'-o',str(exe)],check=True)
  print(variant,subprocess.check_output([str(exe),str(rom),str(snapshot)],text=True).strip(),flush=True)
  states.append(snapshot.read_bytes())
 a,b=states;assert len(a)==len(b)
 n=struct.unpack_from('<I',a,8)[0];ram0=12+n;ram1=ram0+65536*2
 diffs=[i for i,(x,y) in enumerate(zip(a,b)) if x!=y]
 print('state_bytes',len(a),'cpu_size',n,'differences',len(diffs))
 print('cpu_offsets',[i-12 for i in diffs if 12<=i<ram0][:128])
 print('dram_differing_bytes',sum(ram0<=i<ram1 for i in diffs))
 print('peripheral_offsets',[i-ram1 for i in diffs if i>=ram1][:128])
