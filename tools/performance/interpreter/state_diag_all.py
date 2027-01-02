#!/usr/bin/env python3
"""Identify byte offsets of state mismatches across all 16 cases, no values logged."""
import pathlib,struct,subprocess,sys,tempfile,json
from performance import materialize
here=pathlib.Path(__file__).resolve().parent
src=pathlib.Path(sys.argv[1]);rom=pathlib.Path(sys.argv[2]);out=pathlib.Path(sys.argv[3])
with tempfile.TemporaryDirectory(prefix='tfx-state-') as tmp:
 root=pathlib.Path(tmp);states=[]
 for v in ('reference','predecode'):
  w=root/v;w.mkdir();c=materialize(src,w,v);exe=w/'probe';prefix=w/'snapshot'
  subprocess.run(['g++','-O2','-ffp-contract=off','-std=c++17','-I'+str(c),str(here/'state_diag_all.cpp'),*[str(c/f) for f in ('adsp2105.cpp','board.cpp','unit.cpp','adsp21xx_dasm.cpp')],'-o',str(exe)],check=True)
  rows=[s.split() for s in subprocess.check_output([str(exe),str(rom),str(prefix)],text=True).splitlines()]
  states.append((rows,[(w/f'snapshot{i}').read_bytes() for i in range(1,17)]))
  print(v,'completed',flush=True)
 report=[]
 for i,(a,b) in enumerate(zip(states[0][1],states[1][1]),1):
  n=struct.unpack_from('<I',a,8)[0];ram0=12+n;ram1=ram0+65536*2
  diffs=[j for j,(x,y) in enumerate(zip(a,b)) if x!=y]
  report.append({'pair':i,'state_bytes':len(a),'cpu_size':n,'audio_equal':states[0][0][i-1][1]==states[1][0][i-1][1],
   'diff_count':len(diffs),'cpu_offsets':[j-12 for j in diffs if 12<=j<ram0][:128],
   'dram_diff_count':sum(ram0<=j<ram1 for j in diffs),'peripheral_offsets':[j-ram1 for j in diffs if j>=ram1][:128]})
 print(json.dumps(report,indent=1));out.write_text(json.dumps(report,indent=2))
