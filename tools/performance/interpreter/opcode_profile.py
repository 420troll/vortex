#!/usr/bin/env python3
"""Aggregate opcode-class coverage for optimization planning. No firmware words."""
import json,pathlib,subprocess,sys,tempfile
from performance import materialize,patch
here=pathlib.Path(__file__).resolve().parent
src=pathlib.Path(sys.argv[1]);rom=pathlib.Path(sys.argv[2]);out=pathlib.Path(sys.argv[3])
with tempfile.TemporaryDirectory(prefix='tfx-opmix-') as tmp:
 w=pathlib.Path(tmp);c=materialize(src,w,'reference')
 patch(c/'adsp2105.h','uint64_t instructions() const { return m_instructions; }','uint64_t instructions() const { return m_instructions; }\n uint64_t tfxCount(unsigned i) const { return m_tfxHistogram[i&255]; }')
 patch(c/'adsp2105.h','uint32_t m_pmInt[1024]{};','uint64_t m_tfxHistogram[256]{};\n uint32_t m_pmInt[1024]{};')
 patch(c/'adsp2105.cpp','execute_op(op);','++m_tfxHistogram[(op>>16)&255]; execute_op(op);')
 exe=w/'probe'
 subprocess.run(['g++','-O2','-ffp-contract=off','-std=c++17','-I'+str(c),str(here/'opcode_profile.cpp'),*[str(c/f) for f in ('adsp2105.cpp','board.cpp','unit.cpp','adsp21xx_dasm.cpp')],'-o',str(exe)],check=True)
 rows=[list(map(int,s.split())) for s in subprocess.check_output([str(exe),str(rom)],text=True).splitlines()]
 groups={'nop':lambda i:i==0,'load_data_immediate':lambda i:0x40<=i<=0x4f,'direct_DM_group0':lambda i:0x80<=i<=0x83 or 0x90<=i<=0x93,'parallel_mac_alu_dual_read':lambda i:i>=0xc0,'other_mac_alu_read_or_write':lambda i:0x50<=i<=0x7f,'other':lambda i:True}
 aggregate={g:0 for g in groups};total=0
 for pair,n,*counts in rows:
  assert len(counts)==256 and sum(counts)==n
  total+=n
  for i,k in enumerate(counts):
   group=next(g for g,match in groups.items() if match(i))
   aggregate[group]+=k
 result={'pairs':len(rows),'instructions':total,'categories':{k:{'count':v,'percent':100*v/total} for k,v in aggregate.items()}}
 print(json.dumps(result,indent=2));out.write_text(json.dumps(result,indent=2))
