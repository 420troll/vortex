import json, pathlib, statistics
p=pathlib.Path(__file__).with_name('private_report.json')
d=json.loads(p.read_text())
summary=[]
for x in d['pairs']:
 c,m=x['control'],x['morph']
 def circ(a,b):return min((a-b)%65536,(b-a)%65536)
 def moved(a,b):
  # dominant ordered PC signatures must match; use write slot 1 as reference.
  if a['dominant_order']!=b['dominant_order']:return None
  return [circ(a['offsets'][i][0][0],b['offsets'][i][0][0]) for i in range(12) if a['offsets'][i][0] and b['offsets'][i][0]]
 a,b=moved(c[25],m[25]),moved(c[2],m[2])
 row={'pair':x['pair'],'pristine':x['pristine_match'],'control_morph_different':x['control_hash']!=x['morph_hash'],
  'control_reads':sum(w['reads'] for w in c),'morph_reads':sum(w['reads'] for w in m),
  'control_writes':sum(w['writes'] for w in c),'morph_writes':sum(w['writes'] for w in m),
  'control_irregular':sum(w['irregular'] for w in c),'morph_irregular':sum(w['irregular'] for w in m),
  'stable_read_slot_offset_changes_at_2_5s':sum(v>1 for v in a) if a is not None else None,
  'largest_offset_change_words':max(a,default=0) if a is not None else None,
  'early_equal_offset_starts':b is not None and all(v==0 for v in b),
  'lamp_confirmed_A_B_A':m[0]['A']>.15 and m[25]['B']>.15 and m[-1]['A']>.15}
 summary.append(row)
print(json.dumps(summary,indent=1))
p.with_name('summary.json').write_text(json.dumps(summary,indent=2))
