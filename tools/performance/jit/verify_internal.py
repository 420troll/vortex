#!/usr/bin/env python3
"""Check A32 emission encodings against assembled ELF32 .text independently."""
import pathlib,struct,sys
b=pathlib.Path(sys.argv[1]).read_bytes()
assert b[:6]==b'\x7fELF\x01\x01'
shoff=struct.unpack_from('<I',b,32)[0];ents,names,strings=struct.unpack_from('<HHH',b,46)
def sh(i):return struct.unpack_from('<10I',b,shoff+i*ents)
s=sh(strings);st=b[s[4]:s[4]+s[5]]
for i in range(names):
 s=sh(i);name=st[s[0]:].split(b'\0')[0]
 if name==b'.text':code=b[s[4]:s[4]+s[5]];break
else:raise ValueError('No .text')
expected=[0xe1a03001,0xe30023fe,0xe19310b2,0xe18310b2,0xe1d210b0,0xe6af1071,0xe6bf1071,0xe1a017c1,0xe12fff1e]
assert code==struct.pack('<9I',*expected),(code.hex(),expected)
print('PASS: 9 A32 machine words exactly match independent assembler .text')
