// SPDX-FileCopyrightText: 2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// The deck page, served from flash. Everything is in this one page: the hotspot has no internet.
#pragma once
const char PAGE_HTML[] PROGMEM = R"SLMPAGE(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>SeaLabMOS</title>
<style>
:root{--bg:#eef1f5;--card:#fff;--fg:#111827;--mut:#5b6472;--line:#cfd6df;--acc:#0b6bcb;--bad:#c62828;--ok:#1b7f3b;--plot1:#0b6bcb;--plot2:#c2410c;--plot3:#15803d;--plot4:#7e22ce}
body.night{--bg:#0d1117;--card:#161b22;--fg:#e6edf3;--mut:#9aa4b0;--line:#30363d;--acc:#58a6ff;--bad:#ff7b72;--ok:#3fb950;--plot1:#58a6ff;--plot2:#f0883e;--plot3:#3fb950;--plot4:#d2a8ff}
body.red{--bg:#000;--card:#0a0000;--fg:#e0281e;--mut:#a01810;--line:#4a0a06;--acc:#e0281e;--bad:#ff3b2f;--ok:#e0281e;--plot1:#e0281e;--plot2:#a01810;--plot3:#ff6a5c;--plot4:#7a120c}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--fg);font:15px/1.4 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
header{display:flex;align-items:center;gap:8px;padding:10px 16px;background:var(--card);border-bottom:1px solid var(--line);flex-wrap:wrap}
#hname{flex:1}
header b{font-size:17px}
#chips{display:flex;gap:6px;flex-wrap:wrap;flex-basis:100%;order:3}
.chip{padding:2px 8px;border:1px solid var(--line);border-radius:12px;font-size:13px;color:var(--mut)}
.chip.bad{color:var(--bad);border-color:var(--bad)}
nav{display:flex;gap:4px;padding:8px 16px;overflow-x:auto}
nav button{flex:0 0 auto}
nav button.on{background:var(--acc);color:var(--card);border-color:var(--acc)}
main{padding:0 16px 24px;max-width:980px;margin:0 auto}
.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:14px;margin:10px 0}
.card h2{font-size:16px;margin:0 0 8px}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(140px,1fr));gap:8px}
.v{border:1px solid var(--line);border-radius:8px;padding:8px}
.v .k{font-size:12px;color:var(--mut)}.v .n{font-size:20px;font-variant-numeric:tabular-nums}
button,select,input{font:inherit;color:var(--fg);background:var(--bg);border:1px solid var(--line);border-radius:6px;padding:6px 10px;accent-color:var(--acc)}
button{cursor:pointer}
button.warn{color:var(--bad);border-color:var(--bad)}
input[type=checkbox]{width:18px;height:18px;vertical-align:middle}
label.chk{display:inline-flex;align-items:center;gap:6px;margin:4px 14px 4px 0}
.row{display:flex;gap:8px;align-items:center;flex-wrap:wrap;margin:6px 0}
.row>label:not(.chk){min-width:150px;color:var(--mut)}
.cols{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:0 8px;margin:6px 0}
.sub{color:var(--mut);font-size:13px}
.info{margin-top:8px;color:var(--mut);font-size:13px}
.mini{font-size:13px;padding:3px 8px;margin-top:8px}
table{width:100%;border-collapse:collapse;font-size:14px}
td,th{padding:6px 4px;border-bottom:1px solid var(--line);text-align:left;overflow-wrap:anywhere}
canvas{width:100%;display:block;background:var(--card)}
#msg{position:fixed;left:16px;right:16px;bottom:16px;max-width:600px;margin:0 auto;background:var(--fg);color:var(--card);padding:10px 14px;border-radius:8px;display:none}
.hide{display:none}
</style></head><body>
<header><b id="hname">SeaLabMOS</b><div id="chips"></div>
<select id="theme" aria-label="Display mode"><option value="">Day</option><option value="night">Night</option><option value="red">Red</option></select></header>
<nav id="tabs"><button data-t="live" class="on">Live</button><button data-t="plot">Plot</button><button data-t="files">Files</button><button data-t="set">Settings</button><button data-t="sys">System</button></nav>
<main>
<section id="t-live">
 <div class="card"><h2>Live readings</h2><div class="grid" id="live"></div>
  <div class="row"><button id="tare">Tare now (in air)</button><span class="sub" id="tarev"></span></div>
  <button class="mini infob">Show instructions</button><div class="info hide">The newest readings, once a second. A blank value wasn't read (sensor not fitted, not found, or not read in this mode: the timed modes read only when a row is due). EC, sal, SP and density are the EZO-EC's newest reading, shown while it is under 5 s old. Depth is TEOS-10 depth from the sea pressure: the pressure less the tare, taken in air for 10 s after power-up. Tare now takes a new one: only in air (it is refused under 900 or over 1100 mbar). SP is practical salinity worked out here from the EZO-EC's conductivity, the temperature and the pressure; sal is the EZO-EC's own salinity, which assumes 25 &deg;C.</div>
 </div>
</section>
<section id="t-plot" class="hide">
 <div class="card"><h2>Plot</h2>
  <div class="row"><label for="pf">File</label><select id="pf"></select></div>
  <div class="row"><label for="pk">Plot</label><select id="pk"><option value="time">Against time</option><option value="depth">Profile (against depth)</option><option value="track">Track (GPS)</option></select></div>
  <div class="cols" id="pcols"></div>
  <div class="row"><button id="pgo">Draw</button><span class="sub" id="pst"></span></div>
  <canvas id="cv" height="480"></canvas>
  <button class="mini infob">Show instructions</button><div class="info hide">Pick a file and what to plot, tick up to four columns, then Draw. Each column is thinned to about 1500 readings spread evenly in time, read on the SeaLabMOS, so a long file takes a few seconds. Lines join only readings that follow each other at the column's usual step: where there is a gap in time the line breaks, and a reading alone between gaps shows as a dot. Nothing is drawn where there was no reading. A profile plots each column against the TEOS-10 depth (or brDepth in files without it), deepest at the bottom.</div>
 </div>
</section>
<section id="t-files" class="hide">
 <div class="card"><h2>Files on the card</h2><div class="sub" id="fsum"></div><table><thead><tr><th>File</th><th>Size</th><th></th></tr></thead><tbody id="ft"></tbody></table>
  <button class="mini infob">Show instructions</button><div class="info hide">Download saves a file to this phone or laptop. Delete removes it from the card for good: it asks first, and the file being written now can't be deleted. Over Wi-Fi a large file takes a while (roughly 0.5 MB a second); for weeks of data, take the card out.</div>
 </div>
</section>
<section id="t-set" class="hide">
 <div class="card"><h2>Wi-Fi</h2>
  <label class="chk"><input type="checkbox" id="walways">Keep Wi-Fi on all the time</label>
  <div class="sub" id="wsub"></div>
  <button class="mini infob">Show instructions</button><div class="info hide">Wi-Fi comes on for the minutes set below after power-up or a press of the Feather's BOOT button, and stays on while a phone is joined. Ticked, it never goes off, so the data can be looked at as soon as the SeaLabMOS is back on deck. Wi-Fi doesn't reach through water, and it costs battery: with it always on the Feather never sleeps between rows in the timed and bpr modes. It takes effect at once, without a restart.</div>
 </div>
 <div class="card"><h2>Settings</h2><form id="sf"></form>
  <div class="row"><button id="ssave">Save and restart</button><span class="sub" id="ssub"></span></div>
  <button class="mini infob">Show instructions</button><div class="info hide">Saved to settings.txt on the card, over the firmware's defaults, and the SeaLabMOS restarts with them (a new file starts in profile and pressure modes). Modes: profile logs as fast as the sensors allow; short and long interval log one row every so many minutes and sleep in between; charge only shows the battery on the NeoPixel; bpr logs for the first minutes of each hour; pressure logs pressure alone, as fast as it can; float logs the GPS at 10 Hz. EC gain multiplies the EZO-EC's conductivity before the salinity is worked out. Latitude is used for the TEOS-10 depth when there is no GPS fix. Time zone is that of the computer the firmware was compiled on: it sets a new RTC to UTC from the compile time.</div>
 </div>
</section>
<section id="t-sys" class="hide">
 <div class="card"><h2>Clock</h2><div class="row"><span>SeaLabMOS (UTC): <b id="ct">--</b></span></div><div class="row"><span class="sub" id="cd"></span></div>
  <div class="row"><button id="cset">Set from this phone</button></div>
  <button class="mini infob">Show instructions</button><div class="info hide">The Adalogger FeatherWing's clock keeps UTC. Set from this phone sends this phone's time. With a GPS fitted, the GPS sets it whenever they differ by more than 2 s.</div>
 </div>
 <div class="card"><h2>Firmware</h2><div class="row"><span>Installed: <b id="fwv">--</b></span></div>
  <div class="row"><input type="file" id="fwf" accept=".slmos,.bin"><button id="fwgo" class="warn">Install</button></div><div class="sub" id="fws"></div>
  <button class="mini infob">Show instructions</button><div class="info hide">Pick a standalone SeaLabMOS image (SeaLabMOS_vX.Y.Z.slmos from a release, or the .ino.bin of your own build), then Install: the SeaLabMOS checks it carries the standalone SeaLabMOS tag, installs it and restarts. Logging stops while it installs. Settings on the card are kept.</div>
 </div>
 <div class="card"><h2>About</h2><div class="sub">SeaLabMOS&trade; standalone, &copy; 2025-2026 Aspect Wave LLC. Firmware GPL-3.0-or-later with the GSW additional permission; TEOS-10 GSW-C under the GSW licence. github.com/sscopazzi/SeaLabMOS</div></div>
</section>
</main><div id="msg"></div>
<script>
const $=id=>document.getElementById(id);
let tab='live',files=[],last={};
function msg(t,ms){const m=$('msg');m.textContent=t;m.style.display='block';clearTimeout(msg.t);msg.t=setTimeout(()=>m.style.display='none',ms||3500);}
function get(k){try{return localStorage.getItem(k)}catch(e){return null}}
function put(k,v){try{localStorage.setItem(k,v)}catch(e){}}
function theme(t){document.body.className=t;$('theme').value=t;put('slm-theme',t);}
theme(get('slm-theme')||'');$('theme').onchange=e=>theme(e.target.value);
document.querySelectorAll('.infob').forEach(b=>b.onclick=()=>{const i=b.nextElementSibling;i.classList.toggle('hide');b.textContent=i.classList.contains('hide')?'Show instructions':'Hide instructions';});
document.querySelectorAll('#tabs button').forEach(b=>b.onclick=()=>{tab=b.dataset.t;document.querySelectorAll('#tabs button').forEach(x=>x.classList.toggle('on',x===b));
 document.querySelectorAll('main>section').forEach(s=>s.classList.toggle('hide',s.id!=='t-'+tab));if(tab==='files'||tab==='plot')loadFiles();if(tab==='set')loadSettings();});
async function post(u,body){const r=await fetch(u,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:body||''});const t=await r.text();if(!r.ok)throw new Error(t);return t;}
const LABEL={battV:['Battery','V'],depthTEOS_m:['Depth (TEOS-10)','m'],pressure_mbar:['Pressure','mbar'],brFastTemp:['Temperature (TSYS01)','\u00b0C'],ec:['EC','\u00b5S/cm'],salPSS78:['SP (worked out)',''],sal:['sal (EZO)',''],rhoInSitu:['Density in situ','kg/m\u00b3'],
 brTemperature:['Pressure sensor temp','\u00b0C'],dallasTemp:['DS18B20','\u00b0C'],thermTemp:['Thermistor','\u00b0C'],pt100Temp:['PT100','\u00b0C'],lt450:['Light 450 nm',''],lt650:['Light 650 nm',''],gpsLat:['Latitude','\u00b0'],gpsLon:['Longitude','\u00b0']};
function chip(t,bad){return '<span class="chip'+(bad?' bad':'')+'">'+t+'</span>';}
function fmtT(u){if(!u)return '--';const d=new Date(u*1000);return d.toISOString().replace('T',' ').slice(0,19);}
async function live(){
 try{const r=await fetch('/api/live');const j=await r.json();last=j;
  $('hname').textContent=j.name;$('fwv').textContent=j.fw;document.title='SeaLabMOS '+j.name;
  let c=chip(j.mode)+chip(j.battV==null?'battery --':j.battV.toFixed(2)+' V',j.battV!=null&&j.battV<3.35);
  c+=chip(j.sd?(j.sdFreeMB!=null?j.sdFreeMB.toFixed(0)+' MB free':'card'):'no card',!j.sd);
  if(j.fault)c+=chip('can\u2019t log: '+j.fault,true);else if(j.file)c+=chip(j.file);
  c+=chip(j.wifiAlways?'Wi-Fi always on':'Wi-Fi off in '+Math.ceil(j.wifiLeft_s/60)+' min');
  $('chips').innerHTML=c;
  let g='';for(const k in LABEL){if(!(k in j))continue;const v=j[k];if(v==null&&!['battV','depthTEOS_m','brFastTemp','salPSS78'].includes(k))continue;
   g+='<div class="v"><div class="k">'+LABEL[k][0]+'</div><div class="n">'+(v==null?'--':v)+' <span class="sub">'+LABEL[k][1]+'</span></div></div>';}
  if(j.gpsFix!==undefined)g+='<div class="v"><div class="k">GPS</div><div class="n">'+(j.gpsFix?'fix':'no fix')+' <span class="sub">'+j.gpsSats+' sats</span></div></div>';
  let miss=[];for(const s in j.sensors)if(j.sensors[s]===0)miss.push(s);
  if(miss.length)g+='<div class="v"><div class="k">Not found</div><div class="n" style="font-size:15px;color:var(--bad)">'+miss.join(', ')+'</div></div>';
  $('live').innerHTML=g;$('tarev').textContent=j.tare_mbar!=null?'tare '+j.tare_mbar+' mbar':'';$('tare').disabled=j.tare_mbar==null;
  $('ct').textContent=fmtT(j.unix);const d=j.unix?Math.round(Date.now()/1000-j.unix):null;$('cd').textContent=d==null?'':(Math.abs(d)<2?'Matches this phone':'This phone is '+Math.abs(d)+' s '+(d>0?'ahead':'behind'));
  $('walways').checked=j.wifiAlways;$('wsub').textContent=j.wifiAlways?'Wi-Fi stays on.':'Wi-Fi goes off in about '+Math.ceil(j.wifiLeft_s/60)+' min unless a phone is joined.';
 }catch(e){$('chips').innerHTML=chip('not answering',true);}
}
setInterval(()=>{if(tab==='live'||tab==='sys'||tab==='set')live();},1000);live();
$('tare').onclick=async()=>{try{const t=await post('/api/tare');msg('Tare '+t+' mbar');}catch(e){msg(e.message);}};
$('cset').onclick=async()=>{try{await post('/api/time','unix='+Math.round(Date.now()/1000));msg('Clock set');live();}catch(e){msg(e.message);}};
$('walways').onchange=async e=>{try{await post('/api/wifi','always='+(e.target.checked?1:0));msg(e.target.checked?'Wi-Fi stays on':'Wi-Fi goes off after the set minutes');}catch(x){msg(x.message);e.target.checked=!e.target.checked;}};
function size(b){return b>1048576?(b/1048576).toFixed(1)+' MB':b>1024?(b/1024).toFixed(0)+' KB':b+' B';}
async function loadFiles(){
 try{const j=await (await fetch('/api/files')).json();files=j.files.sort((a,b)=>a.n<b.n?1:-1);}catch(e){files=[];}
 let tot=0;$('ft').innerHTML=files.map(f=>{tot+=f.s;const n=encodeURIComponent(f.n);return '<tr><td>'+f.n+'</td><td>'+size(f.s)+'</td><td style="white-space:nowrap"><a href="/dl?f='+n+'"><button>Download</button></a> <button class="warn" data-d="'+f.n+'">Delete</button></td></tr>';}).join('');
 $('fsum').textContent=files.length+' files, '+size(tot);
 document.querySelectorAll('[data-d]').forEach(b=>b.onclick=async()=>{if(!confirm('Delete '+b.dataset.d+' from the card? It can\u2019t be undone.'))return;try{await post('/api/del','f='+encodeURIComponent(b.dataset.d));loadFiles();}catch(e){msg(e.message);}});
 const pf=$('pf'),keep=pf.value;pf.innerHTML=files.filter(f=>f.n.endsWith('.csv')).map(f=>'<option>'+f.n+'</option>').join('');if(keep)pf.value=keep;loadCols();
}
let cols=[];
async function loadCols(){
 const f=$('pf').value;if(!f){$('pcols').innerHTML='<span class="sub">No CSV files yet.</span>';return;}
 try{cols=(await (await fetch('/api/plot?f='+encodeURIComponent(f))).text()).trim().split(',');}catch(e){cols=[];}
 const skip=['time','gpsTime','deviceMode','gpsFix','gpsSats','uptime_ms','gpsMs'];
 const pre=['brFastTemp','salPSS78','depthTEOS_m'];
 $('pcols').innerHTML=cols.filter(c=>!skip.includes(c)).map(c=>'<label class="chk"><input type="checkbox" value="'+c+'"'+(pre.includes(c)?' checked':'')+'>'+c+'</label>').join('');
}
$('pf').onchange=loadCols;
$('pgo').onclick=draw;
async function series(f,cols,need){const r=await fetch('/api/plot?f='+encodeURIComponent(f)+'&n=1500&need='+need+'&c='+cols.join(','));const t=await r.text();if(!r.ok)throw new Error(t);
 const L=t.trim().split('\n');L.shift();return L.map(l=>{const p=l.split(',');return p.map((v,k)=>k===0?Date.parse(v+'Z'):(v===''?NaN:+v));});}
async function draw(){
 const f=$('pf').value,kind=$('pk').value;if(!f)return;
 const tc=cols.includes('time')?'time':'gpsTime';
 let ys=[...document.querySelectorAll('#pcols input:checked')].map(i=>i.value),x=tc;
 if(kind==='depth'){x=cols.includes('depthTEOS_m')?'depthTEOS_m':'brDepth';ys=ys.filter(c=>!['brDepth','depthTEOS_m','pSea_dbar'].includes(c));}
 else if(kind==='track'){x='gpsLon';ys=['gpsLat'];}
 ys=ys.slice(0,4);if(!cols.includes(x)||!ys.length){msg(kind==='track'?'No GPS columns in this file':'Pick at least one column the file has');return;}
 $('pst').textContent='Reading...';const S=[];let n=0;
 try{for(const y of ys){const R=await series(f,x===tc?[tc,y]:[tc,x,y],y);n+=R.length;S.push(R.map(r=>x===tc?[r[0],r[0],r[1]]:[r[0],r[1],r[2]]));}}catch(e){$('pst').textContent=e.message;return;}
 $('pst').textContent=n+' points';plot(kind,x,ys,S);
}
function niceT(a,b,n){const st=[1,2,5,10,15,30,60,120,300,600,900,1800,3600,7200,10800,21600,43200,86400].map(x=>x*1000).find(m=>(b-a)/m<=n)||86400000*Math.ceil((b-a)/n/86400000);
 const out=[];for(let v=Math.ceil(a/st)*st;v<=b;v+=st)out.push(v);return out;}
function nice(a,b,n){if(!(b>a)){a-=1;b+=1;}const s=Math.pow(10,Math.floor(Math.log10((b-a)/n)));const st=[1,2,5,10].map(m=>m*s).find(m=>(b-a)/m<=n)||s*10;const out=[];for(let v=Math.ceil(a/st)*st;v<=b+1e-9;v+=st)out.push(+v.toPrecision(12));return out;}
function rng(v){let a=Infinity,b=-Infinity;for(const x of v)if(isFinite(x)){if(x<a)a=x;if(x>b)b=x;}return a===Infinity?[0,1]:[a,b];}
// a step in time more than 1.5x the usual one (and more than two thinning bins) is a gap: the line breaks there
function gapAt(T){const d=[];for(let i=1;i<T.length;i++)if(isFinite(T[i])&&isFinite(T[i-1]))d.push(T[i]-T[i-1]);d.sort((a,b)=>a-b);
 const span=T.length>1?(T[T.length-1]-T[0]):0;return d.length?Math.max(d[d.length>>1]*1.5,span/1500*2,1500):Infinity;}
function plot(kind,xn,ys,S){
 const cv=$('cv'),dpr=window.devicePixelRatio||1,W=cv.clientWidth,H=kind==='depth'?520:Math.max(240,170*ys.length);
 cv.style.height=H+'px';cv.width=W*dpr;cv.height=H*dpr;const g=cv.getContext('2d');g.setTransform(dpr,0,0,dpr,0,0);
 const cs=getComputedStyle(document.body),fg=cs.getPropertyValue('--fg'),mut=cs.getPropertyValue('--mut'),ln=cs.getPropertyValue('--line');
 const pc=[1,2,3,4].map(i=>cs.getPropertyValue('--plot'+i));
 g.clearRect(0,0,W,H);g.font='12px system-ui,sans-serif';g.lineWidth=1.5;
 function panel(x0,y0,w,h,P,xi,yi,xr,yr,col,xlab,ylab,invY,timeX,yLabels=true){
  const nx=Math.max(2,Math.min(timeX?4:5,Math.floor(w/(timeX?70:45)))),xt=timeX?niceT(xr[0],xr[1],nx):nice(xr[0],xr[1],nx),yt=nice(yr[0],yr[1],5);
  const sx=v=>x0+(v-xr[0])/(xr[1]-xr[0]||1)*w,sy=v=>invY?y0+(v-yr[0])/(yr[1]-yr[0]||1)*h:y0+h-(v-yr[0])/(yr[1]-yr[0]||1)*h;
  g.strokeStyle=ln;g.fillStyle=mut;g.beginPath();
  for(const t of xt){const p=sx(t);if(p<x0-1||p>x0+w+1)continue;g.moveTo(p,y0);g.lineTo(p,y0+h);const l=timeX?(xr[1]-xr[0]>2*86400000?new Date(t).toISOString().slice(5,16).replace('T',' '):new Date(t).toISOString().slice(11,19)):String(t);const lw=g.measureText(l).width;g.fillText(l,Math.min(Math.max(p-lw/2,2),W-lw-2),y0+h+14);}
  for(const t of yt){const p=sy(t);if(p<y0-1||p>y0+h+1)continue;g.moveTo(x0,p);g.lineTo(x0+w,p);if(yLabels)g.fillText(t,x0-g.measureText(String(t)).width-6,p+4);}
  g.stroke();g.fillStyle=fg;if(ylab)g.fillText(ylab,x0,y0-6);if(xlab)g.fillText(xlab,x0+(w-g.measureText(xlab).width)/2,y0+h+30);
  const gap=gapAt(P.map(r=>r[0]));
  g.strokeStyle=col;g.fillStyle=col;g.beginPath();let pen=false,pt=NaN,run=[],dots=[];
  const end=()=>{if(run.length===1)dots.push(run[0]);run=[];};
  for(let i=0;i<P.length;i++){const a=P[i][xi],b=P[i][yi],t=P[i][0];if(!isFinite(a)||!isFinite(b)){pen=false;end();continue;}
   if(pen&&t-pt>gap){pen=false;end();}const X1=sx(a),Y1=sy(b);if(pen)g.lineTo(X1,Y1);else g.moveTo(X1,Y1);run.push([X1,Y1]);pen=true;pt=t;}
  end();g.stroke();for(const q of dots)g.fillRect(q[0]-1.5,q[1]-1.5,3,3);   // a reading alone between gaps: a dot
 }
 if(kind==='time'){const xr=rng([].concat(...S.map(P=>P.map(r=>r[0])))),h=(H-30)/ys.length;ys.forEach((c,i)=>panel(52,i*h+18,W-64,h-40,S[i],0,2,xr,rng(S[i].map(r=>r[2])),pc[i],i===ys.length-1?'UTC':'',c,false,true));}
 else if(kind==='depth'){const L=46,w=(W-L-8)/ys.length,dr=rng([].concat(...S.map(P=>P.map(r=>r[1]))));g.fillStyle=fg;g.fillText(xn+' (down)',4,12);
  ys.forEach((c,i)=>panel(L+i*w+(i?10:0),26,w-(i?20:10),H-70,S[i],2,1,rng(S[i].map(r=>r[2])),dr,pc[i],c,'',true,false,i===0));}
 else{const P=S[0];panel(52,18,W-64,H-60,P,1,2,rng(P.map(r=>r[1])),rng(P.map(r=>r[2])),pc[0],'gpsLon','gpsLat',false,false);}
}
async function loadSettings(){
 let s;try{s=await (await fetch('/api/settings')).json();}catch(e){return;}
 const modes=[['profile','Profile'],['short_interval','Short interval'],['long_interval','Long interval'],['charge','Charge'],['bpr','Bottom pressure (bpr)'],['pressure','Pressure only'],['float','GPS float']];
 const num=(k,l,st)=>'<div class="row"><label for="s_'+k+'">'+l+'</label><input id="s_'+k+'" name="'+k+'" type="number" step="'+(st||1)+'" value="'+s[k]+'" style="width:9em"></div>';
 const sens=[['salinity','EZO-EC conductivity'],['tsys01','TSYS01 fast temperature'],['bar02','Bar02'],['bar30','Bar30'],['bar100','Bar100'],['dallas','DS18B20'],['therm','Thermistor'],['pt100','PT100 (MAX31865)'],['light','AS7262 light'],['gps','GPS'],['beacon','Beacon'],['display','OLED display']];
 $('sf').innerHTML='<div class="row"><label for="s_name">Name</label><input id="s_name" name="name" value="'+s.name+'" maxlength="23"></div>'+
  '<div class="row"><label for="s_mode">Mode</label><select id="s_mode" name="mode">'+modes.map(m=>'<option value="'+m[0]+'"'+(m[0]===s.mode?' selected':'')+'>'+m[1]+'</option>').join('')+'</select></div>'+
  num('short_min','Short interval, min')+num('long_min','Long interval, min')+num('bpr_min','bpr: minutes each hour')+num('bpr_hz','bpr: rows a second')+
  '<div class="row"><span class="sub">Sensors fitted</span></div><div class="cols">'+sens.map(x=>'<label class="chk"><input type="checkbox" name="'+x[0]+'"'+(s[x[0]]?' checked':'')+'>'+x[1]+'</label>').join('')+'</div>'+
  num('ec_gain','EC gain',0.00001)+num('lat','Latitude, \u00b0',0.0001)+num('therm_r','Thermistor resistor, \u03a9',0.1)+
  num('tz','Compile time zone, h')+num('wifi_min','Wi-Fi minutes');
}
$('ssave').onclick=async e=>{e.preventDefault();const f=$('sf'),p=new URLSearchParams();
 f.querySelectorAll('input,select').forEach(i=>p.append(i.name,i.type==='checkbox'?(i.checked?1:0):i.value));
 if(!confirm('Save these settings and restart the SeaLabMOS?'))return;
 try{const t=await post('/api/settings',p.toString());$('ssub').textContent=t+' Join the Wi-Fi again if it changed name.';}catch(x){$('ssub').textContent=x.message;}};
$('fwgo').onclick=()=>{const f=$('fwf').files[0];if(!f){msg('Pick a firmware file first');return;}
 if(!confirm('Install '+f.name+'? Logging stops while it installs, then the SeaLabMOS restarts.'))return;
 const fd=new FormData();fd.append('fw',f);const x=new XMLHttpRequest();x.open('POST','/update');
 x.upload.onprogress=e=>{if(e.lengthComputable)$('fws').textContent='Sending '+Math.round(e.loaded/e.total*100)+'%';};
 x.onload=()=>{$('fws').textContent=x.responseText;};x.onerror=()=>{$('fws').textContent='Lost the connection';};x.send(fd);};
</script></body></html>)SLMPAGE";
