#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Local DSP observation dashboard. No firmware distributed."""
import json, subprocess, threading, csv, time
from pathlib import Path
from http.server import BaseHTTPRequestHandler, HTTPServer
ROOT=Path(__file__).resolve().parent
ROM=ROOT.parent/"mame-vortex/roms/vortexexec/vortex.bin"
proc=subprocess.Popen([str(ROOT/"trollfx_lab"),str(ROM)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1)
if proc.stdout.readline().strip()!="READY": raise SystemExit("Engine did not initialize")
HTML=r"""<!doctype html><html><head><meta charset="utf-8"><title>TROLLfx • Vortex DSP Lab</title><meta name="viewport" content="width=device-width,initial-scale=1"><style>
*{box-sizing:border-box}body{background:#10151a;color:#e5eced;font:14px system-ui;margin:0}header{display:flex;justify-content:space-between;align-items:center;padding:20px 28px;border-bottom:1px solid #344044}h1{font-size:25px;margin:0;font-weight:650;letter-spacing:-.6px}small,.hint{color:#9caeaf}main{padding:20px 28px;max-width:1700px;margin:auto}.controls,.metrics,.panels{display:grid;gap:12px}.controls{grid-template-columns:repeat(4,minmax(150px,1fr))}.metrics{grid-template-columns:repeat(6,1fr);margin:12px 0}.panels{grid-template-columns:1fr 1.1fr}.panel,.ctrl,.metric{background:#192126;border:1px solid #303d42;border-radius:9px;padding:14px}.ctrl label,.metric label{font-size:12px;color:#9caeaf;display:block;margin-bottom:8px;text-transform:uppercase;letter-spacing:.7px}.metric strong{font:26px monospace;color:#a8eadd}.metric span{display:block;font-size:11px;color:#9caeaf;margin-top:5px}.panel h2{font-size:15px;margin:0 0 8px}canvas{width:100%;display:block;background:#10191c;border-radius:5px;margin:8px 0}button,select{background:#25353a;color:#e4f1ee;border:1px solid #465c5e;border-radius:6px;padding:9px 12px;font:inherit}button{cursor:pointer}button:hover{background:#395451}button.active{background:#29796b;border-color:#70d8c4}input[type=range]{width:100%;accent-color:#6be0c9}.bar{display:flex;gap:8px;flex-wrap:wrap;margin:12px 0}.status{color:#8af0d4;font:12px monospace}.lamp{display:inline-block;padding:6px 9px;border-radius:4px;background:#202b30;color:#7c8b8d; margin:3px}.lamp.on{background:#315f4f;color:#bbffe7}.legend{display:flex;gap:14px;color:#9caeaf;font-size:12px}pre{font:12px monospace;white-space:pre-wrap;overflow-wrap:anywhere;color:#a7c9c2;min-height:48px}select{width:100%}@media(max-width:850px){.controls,.metrics{grid-template-columns:repeat(2,1fr)}.panels{grid-template-columns:1fr}}
</style></head><body><header><div><h1>TROLLfx / Vortex DSP Lab</h1><small>Lemus 0.1.2 · ADSP-2105 · firmware 1.1 · digital codec probe</small></div><span id="status" class="status">CONNECTING</span></header><main>
<div class="controls"><div class="ctrl"><label>Factory program</label><select id="preset"></select><div class="bar"><button id="ab">A ↔ B morph</button><button id="auto">Cycle A/B</button></div></div>
<div class="ctrl"><label>Expression pedal <span id="pv">0%</span></label><input id="pedal" type="range" min="0" max="100" value="0"><div class="bar"><label style="text-transform:none"><input id="plug" type="checkbox"> Connected</label><button id="sweep">Sweep pedal</button></div></div>
<div class="ctrl"><label>Parameter selector</label><select id="parameter"></select><div class="bar"><button id="assign">Pedal / Tap</button><button id="bypass">Bypass</button></div></div>
<div class="ctrl"><label>Test stimulus</label><select id="signal"><option value="0">Silence</option><option value="1">Impulse / second</option><option value="2" selected>440 Hz sine</option><option value="3">White noise</option></select><label style="margin-top:10px">Amplitude <span id="av">20%</span></label><input id="amp" type="range" min="0" max="85" value="20"></div></div>
<div class="bar"><button id="pause">Pause</button><button id="baseline">Mark memory baseline</button><button id="record">Record trace</button><button id="save">Export CSV</button><span id="recinfo" class="hint"></span></div>
<div id="lamps"></div><div class="metrics" id="metrics"></div>
<div class="panels"><section class="panel"><h2>Codec output scope</h2><div class="legend"><span style="color:#6ee4c6">● Left</span><span style="color:#e9bd65">● Right</span><span style="color:#8ea3af">● Input</span></div><canvas id="scope" width="800" height="240"></canvas><div id="levels" class="hint"></div><h2 style="margin-top:17px">Memory change history</h2><div class="legend"><span style="color:#e9bd65">● Program</span><span style="color:#6ee4c6">● Data</span><span style="color:#7ca4fb">● Delay RAM</span></div><canvas id="history" width="800" height="200"></canvas><div class="hint">Each line normalized to its memory size. Snapshots 100 ms apart.</div></section>
<section class="panel"><h2>Delay RAM · 65,536 words</h2><div class="legend"><span>Brighter = more changed words since last sample</span></div><canvas id="heat" width="640" height="256"></canvas><div id="cell" class="hint">Hover over a memory block for address and word activity.</div><h2 style="margin-top:13px">Internal program / data changes</h2><canvas id="map" width="640" height="90"></canvas><pre id="addresses"></pre><div class="hint">Observed values, not decoded coefficients. A/B invokes firmware morph; pedal controls the assigned parameter, not necessarily morph. Codec-level input/output; analog stages are bypassed in this probe.</div></section></div></main>
<script>
const $=id=>document.getElementById(id);for(let i=1;i<=16;i++){for(let id of ['preset','parameter'])$(id).add(new Option(String(i).padStart(2,'0'),i))}
let paused=false,auto=false,sweep=false,record=false,trace=[],hist=[],action=0,mark=0,last=null,step=0,busy=false;let start=performance.now();
const toggle=(id,v)=>$(id).classList.toggle('active',v);
$('ab').onclick=()=>action=1;$('assign').onclick=()=>action=2;$('bypass').onclick=()=>action=3;
$('auto').onclick=()=>{auto=!auto;toggle('auto',auto);step=0};$('sweep').onclick=()=>{sweep=!sweep;toggle('sweep',sweep);if(sweep)$('plug').checked=true};
$('pause').onclick=()=>{paused=!paused;$('pause').textContent=paused?'Resume':'Pause'};
$('baseline').onclick=()=>mark=1;$('record').onclick=()=>{record=!record;toggle('record',record);$('record').textContent=record?'Stop recording':'Record trace'};
$('save').onclick=()=>{let rows=trace.length?trace:hist;if(!rows.length)return;let k=['t','preset','parameter','pedal','bank','pc','cycles','instructions','pm','dm','pmBase','dmBase','ram','input','left','right'];let content=k.join(',')+'\n'+rows.map(r=>k.map(x=>r[x]).join(',')).join('\n');let a=document.createElement('a');a.href=URL.createObjectURL(new Blob([content],{type:'text/csv'}));a.download='vortex-trace-'+Date.now()+'.csv';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000)};
function graph(id,series,colors,range){let el=$(id),c=el.getContext('2d'),w=el.width,h=el.height;c.clearRect(0,0,w,h);c.strokeStyle='#273b40';for(let j=0;j<=4;j++){c.beginPath();c.moveTo(0,j*h/4);c.lineTo(w,j*h/4);c.stroke()}series.forEach((s,i)=>{c.beginPath();c.strokeStyle=colors[i];c.lineWidth=1.5;s.forEach((v,j)=>{let x=j*w/Math.max(1,s.length-1),y=h-(v-range[0])*h/(range[1]-range[0]);j?c.lineTo(x,y):c.moveTo(x,y)});c.stroke()})}
function draw(d){last=d;hist.push(d);if(hist.length>200)hist.shift();if(record&&trace.length<36000)trace.push(d);$('recinfo').textContent=trace.length+' recorded samples';$('status').textContent='RUNNING · '+d.t.toFixed(1)+' DSP seconds';
$('lamps').innerHTML=['A','B','VALUE','REG','PEDAL','LVL','OVL'].map((x,i)=>'<span class="lamp '+(d.lamps[i]>.1?'on':'')+'">'+x+'</span>').join('');
$('metrics').innerHTML=[['DSP PC','0x'+d.pc.toString(16).padStart(4,'0'),'sampled instruction address'],['Instructions',Math.round(d.instructions/1000)+'k','last 100 ms'],['PM changes',d.pm,'vs baseline: '+d.pmBase],['DM changes',d.dm,'vs baseline: '+d.dmBase],['Delay changes',d.ram,'of 65,536 words'],['Relay',d.bank?'B':'A','hardware A/B output']].map(x=>'<div class="metric"><label>'+x[0]+'</label><strong>'+x[1]+'</strong><span>'+x[2]+'</span></div>').join('');
graph('scope',[d.waveI,d.waveL,d.waveR],['#8ea3af','#6ee4c6','#e9bd65'],[-32768,32768]);graph('history',[hist.map(x=>x.pm/1024),hist.map(x=>x.dm/512),hist.map(x=>x.ram/65536)],['#e9bd65','#6ee4c6','#7ca4fb'],[0,1]);
$('levels').textContent='ADC '+d.input.toFixed(1)+' dBFS  /  DAC L '+d.left.toFixed(1)+' dBFS  /  DAC R '+d.right.toFixed(1)+' dBFS';
let c=$('heat').getContext('2d');for(let i=0;i<256;i++){let v=Math.sqrt(d.changed[i]/256);c.fillStyle='rgb('+Math.round(18+35*v)+','+Math.round(34+175*v)+','+Math.round(38+135*v)+')';c.fillRect(i%32*20,Math.floor(i/32)*32,19,31)}
let m=$('map').getContext('2d');m.clearRect(0,0,640,90);for(let i=0;i<1024;i++){m.fillStyle=d.pmaddr.includes(i)?'#e9bd65':'#253539';m.fillRect((i%128)*5,Math.floor(i/128)*6,4,5)}for(let i=0;i<512;i++){m.fillStyle=d.dmaddr.includes(i)?'#6ee4c6':'#253539';m.fillRect((i%128)*5,58+Math.floor(i/128)*7,4,6)}
$('addresses').textContent='PM: '+(d.pmaddr.slice(0,40).map(x=>x.toString(16).padStart(3,'0')).join(' ')||'none')+'\nDM: '+(d.dmaddr.slice(0,40).map(x=>x.toString(16).padStart(3,'0')).join(' ')||'none');}
$('heat').onmousemove=e=>{if(!last)return;let r=e.target.getBoundingClientRect(),i=Math.min(255,Math.floor((e.clientX-r.left)/r.width*32)+32*Math.floor((e.clientY-r.top)/r.height*8));if(i<0)return;$('cell').textContent='0x'+(i*256).toString(16).padStart(4,'0')+'–0x'+(i*256+255).toString(16).padStart(4,'0')+' · '+last.changed[i]+' changed words · peak code '+last.heat[i]};
async function tick(){if(!paused&&!busy){busy=true;try{step++;if(auto&&step%50===0&&!action)action=1;if(sweep)$('pedal').value=Math.round((1-Math.cos(step/50*Math.PI))*50);$('pv').textContent=$('pedal').value+'%';$('av').textContent=$('amp').value+'%';let payload=[+$('preset').value,+$('parameter').value,+$('plug').checked,+$('pedal').value/100,+$('signal').value,+$('amp').value/100,action,mark];action=mark=0;let res=await fetch('/step',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(payload)});if(!res.ok)throw Error(await res.text());draw(await res.json())}catch(e){$('status').textContent='ENGINE ERROR: '+e.message;paused=true;$('pause').textContent='Resume'}finally{busy=false}}setTimeout(tick,100)}tick();
</script></body></html>"""
class Handler(BaseHTTPRequestHandler):
    def log_message(self,*args): pass
    def do_GET(self):
        if self.path!='/': self.send_error(404);return
        data=HTML.encode()
        self.send_response(200);self.send_header("Content-Type","text/html; charset=utf-8");self.send_header("Content-Length",str(len(data)));self.end_headers();self.wfile.write(data)
    def do_POST(self):
        if self.path!='/step' or self.headers.get("Origin") not in (None,"http://localhost:8765","http://127.0.0.1:8765"): self.send_error(403);return
        try:
            n=int(self.headers.get('Content-Length',0))
            if not 0<n<1024: raise ValueError("invalid input size")
            a=json.loads(self.rfile.read(n))
            if len(a)!=8 or any(not isinstance(x,(int,float)) for x in a): raise ValueError("invalid parameters")
            proc.stdin.write(' '.join(map(str,a))+'\n');proc.stdin.flush()
            data=proc.stdout.readline().encode()
            if not data: raise RuntimeError("engine exited")
            json.loads(data)
            self.send_response(200);self.send_header("Content-Type","application/json");self.send_header("Content-Length",str(len(data)));self.end_headers();self.wfile.write(data)
        except Exception as e: self.send_error(500,str(e))
try:
    print("TROLLfx DSP Lab listening at http://localhost:8765",flush=True)
    HTTPServer(("127.0.0.1",8765),Handler).serve_forever()
finally:
    proc.terminate()
