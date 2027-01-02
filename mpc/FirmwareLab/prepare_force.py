#!/usr/bin/env python3
"""Materialize the pinned, open-source Lemus core into the SDK project. No ROM access."""
import argparse, pathlib, subprocess, tarfile, tempfile, io, shutil
PIN='60d0c5c8114b4fd6bf36fffa73fc5350adb0fd76'
p=argparse.ArgumentParser(description=__doc__);p.add_argument('lemus',type=pathlib.Path)
a=p.parse_args();dst=pathlib.Path(__file__).resolve().parent
data=subprocess.check_output(['git','-C',str(a.lemus),'archive',PIN,'machines/vortex/core','LICENSE'])
with tempfile.TemporaryDirectory() as tmp:
 root=pathlib.Path(tmp)
 with tarfile.open(fileobj=io.BytesIO(data)) as t:t.extractall(root,filter='data')
 for s in (root/'machines/vortex/core').iterdir():
  if s.is_file():
   target=dst/'src'/s.name
   if target.exists() and target.read_bytes()!=s.read_bytes():raise FileExistsError(target)
   if not target.exists():shutil.copy2(s,target)
 target=dst/'LICENSE'
 if target.exists() and target.read_bytes()!=(root/'LICENSE').read_bytes():raise FileExistsError(target)
 if not target.exists():shutil.copy2(root/'LICENSE',target)
print('Pinned Lemus core materialized; original ROM remains external.')
