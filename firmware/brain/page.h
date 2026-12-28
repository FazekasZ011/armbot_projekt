#pragma once
// Az ESP32 által kiszolgált weboldal (egyetlen fájl). Szerkesztés: firmware/brain/page.h, majd fordítás.
static const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="hu"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Armold vezérlő</title>
<style>
:root{--bg:#0b0b0c;--card:#151516;--line:#2a2a2d;--tx:#f2f2f3;--mut:#8d8d94;--ok:#34c759;--bad:#f0524f;--acc:#ec6a2f}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--tx);font:15px system-ui,sans-serif;padding-bottom:90px}
header{position:sticky;top:0;z-index:5;background:#0b0b0cf0;border-bottom:1px solid var(--line);padding:10px 14px;display:flex;gap:8px;flex-wrap:wrap;align-items:center}
h1{font-size:20px;margin:0 6px 0 0}
main{max-width:760px;margin:0 auto;padding:12px;display:grid;gap:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:14px}
.card h2{margin:0 0 10px;font-size:16px;display:flex;align-items:center;gap:8px}
.mut{color:var(--mut);font-size:13px}
.dot{width:10px;height:10px;border-radius:50%;background:var(--bad);display:inline-block}
.dot.on{background:var(--ok)}
.pill{padding:4px 10px;border-radius:14px;background:#26262a;font-size:13px}
.pill.ok{background:#1f5c33}.pill.bad{background:#6b2523}
.row{display:flex;gap:6px;flex-wrap:wrap;align-items:center;margin:8px 0}
button{background:#232326;color:var(--tx);border:1px solid var(--line);border-radius:10px;padding:9px 13px;font:inherit;cursor:pointer}
button:hover{background:#2c2c30}
button.pri{background:var(--acc);border-color:var(--acc);color:#fff}
button.on{background:var(--ok);border-color:var(--ok);color:#000}
button:disabled{opacity:.45}
.seg{display:grid;grid-template-columns:1fr 1fr;border:1px solid var(--line);border-radius:10px;overflow:hidden}
.seg button{border:0;border-radius:0;background:transparent;letter-spacing:2px;font-size:13px;color:var(--mut)}
.seg button.act{background:#f4f4f5;color:#000}
input,select{background:#0b0b0c;color:var(--tx);border:1px solid var(--line);border-radius:8px;padding:8px;font:inherit;width:84px}
input.w,select.w{width:150px}select.wsel{width:140px}
input[type=range]{width:100%;padding:0;accent-color:var(--acc)}
input[type=checkbox]{width:auto}
.jr{display:grid;grid-template-columns:34px 1fr 62px 78px;gap:8px;align-items:center;padding:9px 0;border-top:1px solid var(--line)}
.val{font:15px ui-monospace,monospace;text-align:right}
.prow{display:flex;gap:6px;align-items:center;flex-wrap:wrap;padding:7px 0;border-top:1px solid var(--line)}
.pn{font-weight:600;flex:1;min-width:90px}.pa{flex-basis:100%;order:3}
.fh{margin-top:10px;text-transform:uppercase;letter-spacing:1.5px}
details>summary{cursor:pointer;font-size:16px;font-weight:600}
.grid2{display:grid;gap:12px;grid-template-columns:repeat(auto-fit,minmax(290px,1fr));margin-top:12px}
.sub{border:1px solid var(--line);border-radius:12px;padding:12px}
.deg{font-size:30px;font-weight:600;font-variant-numeric:tabular-nums}
.deg small{font-size:15px;color:var(--mut)}
.g{display:grid;grid-template-columns:auto 1fr;gap:5px 8px;align-items:center;margin-top:6px}
#log{height:160px;overflow:auto;background:#0b0b0c;border:1px solid var(--line);border-radius:8px;padding:6px;font:12px ui-monospace,monospace;white-space:pre-wrap}
.fab{position:fixed;right:16px;bottom:16px;width:74px;height:74px;border-radius:50%;background:#e5534f;border:6px solid #7a1f1d;color:#fff;font-weight:800;letter-spacing:1px;z-index:9}
progress{width:100%}
.tcp{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-top:10px}
.tcp div{background:#0b0b0c;border:1px solid var(--line);border-radius:10px;padding:8px}
.tcp b{display:block;font:600 17px ui-monospace,monospace}
.jg{display:grid;grid-template-columns:repeat(6,1fr);gap:6px;margin-top:8px}
.jg button{padding:10px 0}
.xyz{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.xyz label{display:block;font-size:12px;color:var(--mut)}.xyz input{width:100%}
canvas{width:100%;border-radius:10px;background:#0b0b0c;touch-action:none}
</style></head><body>
<header>
<h1>Armold</h1>
<span id="conn" class="pill bad">nincs kapcsolat</span>
<span id="robot" class="pill">Robot: -</span>
<span id="refchip" class="pill" hidden>Ref: -</span>
<span id="net" class="mut"></span>
</header>
<main>
<section class="card">
<div class="seg"><button id="mphys">PHYSICAL</button><button id="mvirt" class="act">VIRTUAL</button></div>
<div class="row"><button id="ref" class="pri" hidden>Referencia felvétel</button><button id="arm" hidden>ARM: ki</button><button id="home">Reset to Home</button><button id="sync">Sync to Physical</button></div>
<div class="mut" id="modehint"></div>
</section>
<section class="card"><h2>Kar és TCP <span class="mut">(húzd a képet a forgatáshoz)</span></h2>
<canvas id="cv" width="640" height="400"></canvas>
<div class="tcp" id="tcp"></div></section>
<section class="card"><h2>Derékszögű mozgás <span class="mut">(TCP, egyenes pálya)</span></h2>
<div class="row"><span class="mut">lépés</span><select id="lstep"><option>1</option><option selected>5</option><option>10</option><option>25</option></select><span class="mut">mm</span>
<select id="lrstep"><option>1</option><option selected>5</option><option>10</option><option>15</option></select><span class="mut">°</span>
<span class="mut">sebesség</span><input id="lsp" type="number" min="1" max="500" value="50"><span class="mut">mm/s</span></div>
<div class="jg" id="jogg"></div>
<div class="row"><label class="mut"><input type="checkbox" id="lkeys" checked> Billentyűk: W/S = Y+/−, A/D = X−/+, E/Q = Z+/−, R/F = Z körüli forgatás (Esc = vészstop)</label></div>
<h2 style="margin-top:14px">Move to position</h2>
<div class="xyz" id="lpos"></div>
<div class="row"><button id="lcur">Aktuális</button><button id="lgo" class="pri">Move to position</button></div>
<div class="mut">A pálya az indulás előtt végig ellenőrzött: ha nem érhető el vagy szingularitáson megy át, nem indul el. Forgatás a talp tengelyei körül.</div></section>
<section class="card"><h2>Joint angles <span class="mut" id="seqinfo"></span></h2>
<div class="row"><span class="mut">sebesség</span><input id="gsp" type="number" min="1" max="360" value="20"><span class="mut">°/s</span></div>
<div id="rows"></div></section>
<section class="card"><h2>Mentett pozíciók</h2>
<div class="row"><input id="pname" class="w" placeholder="Név" maxlength="23"><input id="pfolder" class="w" placeholder="Mappa (nem kötelező)" list="folders" maxlength="23"><datalist id="folders"></datalist><button id="psave" class="pri">Pozíció mentése</button></div>
<div id="plist"></div></section>
<section class="card"><h2>Szekvenciák</h2>
<div id="slist"></div>
<div class="row"><button id="snew">+ Új szekvencia</button><button id="sstop">Szekvencia stop</button></div>
<div id="sed" hidden>
<div class="row"><input id="sname" class="w" placeholder="Szekvencia neve" maxlength="23"></div>
<div id="ssteps"></div>
<div class="row"><button id="sadd">+ Lépés</button><button id="ssave" class="pri">Mentés</button><button id="scancel">Mégse</button></div>
<div class="mut">Egy lépés: pozíció, sebesség (°/s), szünet (ms). Legfeljebb 16 lépés.</div>
</div></section>
<details class="card" id="comm"><summary>Üzembe helyezés és ízületi beállítások</summary>
<div class="row"><button id="stopall">Stop (lassú)</button><button id="enall">Mind enable</button><button id="disall">Mind disable</button></div>
<div class="mut">Csak Physical módban. Tanítás, nullázás, jog, konfiguráció ízületenként.</div>
<div id="joints" class="grid2"></div></details>
<section class="card"><h2>Napló</h2><div id="log"></div></section>
<section class="card"><h2>WiFi</h2>
<div class="mut" id="netinfo"></div>
<div class="row"><input id="ssid" class="w" placeholder="SSID"><input id="wpass" class="w" type="password" placeholder="WPA2 jelszó"></div>
<div class="row"><button id="wsave">Mentés és újraindítás</button></div>
<div class="mut">Üres jelszó = nyílt hálózat. Ha a hálózat nem érhető el, a kar saját hotspotot indít (Armold-Robot).</div></section>
<section class="card"><h2>Firmware frissítés</h2>
<div class="row"><input type="file" id="fw" accept=".bin" style="width:auto"><button id="fwgo">Feltöltés</button></div>
<progress id="fwp" value="0" max="100" hidden></progress><div class="mut" id="fwmsg">A fordított <b>brain.ino.bin</b> fájlt válaszd (GitHub Actions letöltés).</div></section>
</main>
<button id="estop" class="fab" title="Vészstop (Esc)">STOP</button>
<script>
const $=(s,r=document)=>r.querySelector(s);
const NM=['BASE','SHOULDER','ELBOW','WRIST 1','WRIST 2','WRIST 3'];
const SN={0:'hiba',1:'áll',2:'gyorsul',3:'lassul',4:'teljes seb.',5:'homing',6:'kalibráció'};
let ws,armed=false,virt=true,cfg=[],cards=[],rows=[],ang=[],learned={},positions=[],seqs=[],editing=null,drag=-1;
const el=(t,x,c)=>{const e=document.createElement(t);if(x!=null)e.textContent=x;if(c)e.className=c;return e};
const clean=s=>String(s).replace(/[|;:,\n\r]/g,' ').trim().slice(0,23);
const gspeed=()=>Math.min(360,Math.max(1,+$('#gsp').value||20));
function send(t){if(ws&&ws.readyState===1)ws.send(t)}
function log(m){const l=$('#log');l.textContent+=m+'\n';if(l.textContent.length>6000)l.textContent=l.textContent.slice(-4000);l.scrollTop=l.scrollHeight}
function setConn(ok){const c=$('#conn');c.textContent=ok?'kapcsolódva':'nincs kapcsolat';c.className='pill '+(ok?'ok':'bad')}
function connect(){
  ws=new WebSocket('ws://'+location.host+'/ws');
  ws.onopen=()=>{setConn(true);send('cfg?');send('wifi?');loadData()};
  ws.onclose=()=>{setConn(false);setTimeout(connect,1000)};
  ws.onmessage=e=>{let m;try{m=JSON.parse(e.data)}catch(x){return}handle(m)};
}
function handle(m){
  if(m.t==='st')onStatus(m);else if(m.t==='cfg')onCfg(m);else if(m.t==='log')log(m.m);
  else if(m.t==='learned')onLearned(m);else if(m.t==='net')onNet(m);else if(m.t==='kin'){kin=m;drawArm()}
}
/* ---- kinematika: a modellt a firmware küldi (kin üzenet), a TCP-t az állapotüzenet ---- */
let kin=null,az=0.6,elv=0.35,dragCv=null;
const I3=[[1,0,0],[0,1,0],[0,0,1]];
const mv=(R,v)=>[0,1,2].map(i=>R[i][0]*v[0]+R[i][1]*v[1]+R[i][2]*v[2]);
const mm=(A,B)=>[0,1,2].map(i=>[0,1,2].map(j=>A[i][0]*B[0][j]+A[i][1]*B[1][j]+A[i][2]*B[2][j]));
const vadd=(a,b)=>[a[0]+b[0],a[1]+b[1],a[2]+b[2]];
function rodr(w,q){const c=Math.cos(q),s=Math.sin(q),t=1-c,x=w[0],y=w[1],z=w[2];
  return[[c+x*x*t,x*y*t-z*s,x*z*t+y*s],[y*x*t+z*s,c+y*y*t,y*z*t-x*s],[z*x*t-y*s,z*y*t+x*s,c+z*z*t]]}
function fkPose(q){
  if(!kin||q.length!==kin.ax.length)return null;
  let R=I3,p=[0,0,0];const cum=[[R,p]];
  kin.ax.forEach((a,k)=>{const Rk=rodr(a.w,q[k]*Math.PI/180),rp=mv(Rk,a.p);
    p=vadd(mv(R,[a.p[0]-rp[0],a.p[1]-rp[1],a.p[2]-rp[2]]),p);R=mm(R,Rk);cum.push([R,p])});
  const pts=kin.draw.map(d=>{const c=cum[d.k];return vadd(mv(c[0],d.p),c[1])});
  const r0=[kin.r0.slice(0,3),kin.r0.slice(3,6),kin.r0.slice(6,9)],RT=mm(R,r0),pT=vadd(mv(R,kin.p0),p),D=180/Math.PI;
  return{pts,tcp:[pT[0],pT[1],pT[2],Math.atan2(RT[2][1],RT[2][2])*D,-Math.asin(Math.max(-1,Math.min(1,RT[2][0])))*D,Math.atan2(RT[1][0],RT[0][0])*D]};
}
function proj(v,sc,cx,cy){const c=Math.cos(az),s=Math.sin(az),xr=v[0]*c-v[1]*s,yr=v[0]*s+v[1]*c;
  return[cx+xr*sc,cy-(v[2]*Math.cos(elv)-yr*Math.sin(elv))*sc]}
function drawArm(){
  const cv=$('#cv'),g=cv.getContext&&cv.getContext('2d');if(!g)return;
  const W=cv.width,H=cv.height,sc=H*0.78/700,cx=W/2,cy=H*0.92;g.clearRect(0,0,W,H);
  g.strokeStyle='#2a2a2d';g.lineWidth=1;
  for(let i=-4;i<=4;i++){const a=i*100;[[[a,-400,0],[a,400,0]],[[-400,a,0],[400,a,0]]].forEach(l=>{
    const A=proj(l[0],sc,cx,cy),B=proj(l[1],sc,cx,cy);g.beginPath();g.moveTo(A[0],A[1]);g.lineTo(B[0],B[1]);g.stroke()})}
  const f=fkPose(ang);if(!f)return;
  g.lineWidth=9;g.lineCap='round';g.lineJoin='round';g.strokeStyle='#ec6a2f';g.beginPath();
  f.pts.forEach((p,i)=>{const P=proj(p,sc,cx,cy);if(i)g.lineTo(P[0],P[1]);else g.moveTo(P[0],P[1])});g.stroke();
  g.fillStyle='#f2f2f3';f.pts.forEach(p=>{const P=proj(p,sc,cx,cy);g.beginPath();g.arc(P[0],P[1],5,0,7);g.fill()});
}
(function(){const box=$('#tcp');['X','Y','Z','RX','RY','RZ'].forEach((n,i)=>{const d=document.createElement('div');
  d.innerHTML=`<span class="mut">${n} ${i<3?'(mm)':'(°)'}</span><b id="t${i}">-</b>`;box.appendChild(d)})})();
function setTcp(t){lastTcp=t;t.forEach((v,i)=>{$('#t'+i).textContent=(v>=0?'+':'')+v.toFixed(1)})}
$('#cv').onpointerdown=e=>{dragCv=[e.clientX,e.clientY]};
window.addEventListener('pointerup',()=>{dragCv=null});
$('#cv').onpointermove=e=>{if(!dragCv)return;az+=(e.clientX-dragCv[0])*0.01;elv=Math.max(0,Math.min(1.4,elv+(e.clientY-dragCv[1])*0.01));dragCv=[e.clientX,e.clientY];drawArm()};
/* ---- mód ---- */
function setMode(v){virt=v;$('#mvirt').classList.toggle('act',v);$('#mphys').classList.toggle('act',!v);
  $('#arm').hidden=v;$('#ref').hidden=v;$('#refchip').hidden=v;$('#sync').hidden=!v;
  $('#modehint').textContent=v?'Virtual: a kar nem mozog, a felület szimulál. Mozgatás előtt kapcsolj Physical módba.':'Physical: a motorok mozognak, de csak referenciafelvétel és ARM után. A vészleállító kéznél legyen.'}
$('#mvirt').onclick=()=>send('mode virtual');
$('#mphys').onclick=()=>{if(confirm('Physical mód: a motorok mozoghatnak (ARM után). Folytatod?'))send('mode physical')};
$('#arm').onclick=()=>send('arm '+(armed?0:1));
$('#ref').onclick=()=>{if(confirm('A kar most ismert nullhelyzetben áll (függőleges, minden ízület 0°)?\nA jelenlegi helyzet lesz a 0°.'))send('ref')};
$('#home').onclick=()=>send('home '+gspeed());
$('#sync').onclick=()=>send('sync');
$('#estop').onclick=()=>send('estop');
$('#stopall').onclick=()=>send('stop all');
$('#enall').onclick=()=>send('en all 1');
$('#disall').onclick=()=>{if(confirm('Minden tengely elengedése? A kar leeshet!'))send('en all 0')};
/* ---- ízületi csúszkák ---- */
function buildRows(){
  const box=$('#rows');box.innerHTML='';rows=[];
  cfg.forEach((a,i)=>{
    const r=document.createElement('div');r.className='jr';
    r.innerHTML='<span class="jn"></span><input type="range" step="0.1"><span class="val">0.0°</span><span class="nm mut"></span>';
    $('.jn',r).textContent='J'+(i+1);$('.nm',r).textContent=NM[i]||'';
    const s=$('input',r),v=$('.val',r);s.min=a.min;s.max=a.max;s.value=ang[i]||0;
    s.oninput=()=>{drag=i;v.textContent=(+s.value).toFixed(1)+'°'};
    s.onchange=()=>{send(`move ${i+1} ${+s.value} ${gspeed()}`);drag=-1};
    box.appendChild(r);rows.push({s,v});
  });
}
/* ---- üzembe helyezési kártyák ---- */
function build(n){
  const box=$('#joints');box.innerHTML='';cards=[];
  for(let i=0;i<n;i++){
    const j=i+1,d=document.createElement('div');d.className='sub';
    d.innerHTML=`<h2><span class="dot"></span>J${j} <span class="mut st">-</span></h2>
<div class="deg"><span class="a">0.00</span><small>° (fizikai)</small></div>
<div class="mut lr"></div>
<div class="row"><button class="en">Enable</button><button class="zero">Nulla</button><button class="learn">Tanítás</button></div>
<div class="row"><button class="jm">−</button><select class="step"><option>1</option><option selected>5</option><option>10</option><option>30</option></select><button class="jp">+</button><button class="stp">Stop</button></div>
<details><summary class="mut">Beállítások</summary><div class="g">
<span class="mut">Áttétel</span><input class="g1" type="number" step="0.001">
<span class="mut">Irány fordítva</span><input class="inv" type="checkbox">
<span class="mut">Min (°)</span><input class="mn" type="number" step="0.1">
<span class="mut">Max (°)</span><input class="mx" type="number" step="0.1">
<span class="mut">Max RPM (motor)</span><input class="rp" type="number">
<span class="mut">Gyorsulás (0-255)</span><input class="ac" type="number"></div>
<div class="row"><button class="apply" hidden>Tanított határ (3° ráhagyás)</button><button class="save pri">Mentés</button></div></details>`;
    box.appendChild(d);
    const q=s=>$(s,d),c={d,dot:q('.dot'),st:q('.st'),a:q('.a'),lr:q('.lr'),en:q('.en'),learn:q('.learn'),step:q('.step'),
      g:q('.g1'),inv:q('.inv'),mn:q('.mn'),mx:q('.mx'),rp:q('.rp'),ac:q('.ac'),apply:q('.apply'),enOn:false,learning:false};
    c.en.onclick=()=>send(`en ${j} ${c.enOn?0:1}`);
    q('.zero').onclick=()=>{if(confirm(`J${j}: a jelenlegi helyzet legyen a 0°?`))send(`zero ${j}`)};
    c.learn.onclick=()=>send(`learn ${j} ${c.learning?0:1}`);
    q('.jm').onclick=()=>send(`jog ${j} ${-c.step.value} ${gspeed()}`);
    q('.jp').onclick=()=>send(`jog ${j} ${+c.step.value} ${gspeed()}`);
    q('.stp').onclick=()=>send(`stop ${j}`);
    c.apply.onclick=()=>{const L=learned[j];if(!L)return;c.mn.value=(L.min+3).toFixed(1);c.mx.value=(L.max-3).toFixed(1);q('details').open=true};
    q('.save').onclick=()=>send(`cfg ${j} ${+c.g.value} ${c.inv.checked?1:0} ${+c.mn.value} ${+c.mx.value} ${parseInt(c.rp.value)} ${parseInt(c.ac.value)}`);
    cards.push(c);
  }
}
function onCfg(m){
  cfg=m.axes;if(cards.length!==cfg.length)build(cfg.length);buildRows();
  cfg.forEach((a,i)=>{const c=cards[i];c.g.value=a.gear;c.inv.checked=!!a.inv;c.mn.value=a.min;c.mx.value=a.max;c.rp.value=a.rpm;c.ac.value=a.acc;
    c.lr.textContent=`határok: ${a.min}° … ${a.max}°`});
}
function onStatus(m){
  setMode(!!m.mode);armed=!!m.armed;
  const b=$('#arm');b.textContent='ARM: '+(armed?'be':'ki');b.className=armed?'on':'';
  $('#seqinfo').textContent=m.seq&&m.seq.n>0?`· szekvencia: ${m.seq.i}/${m.seq.n}`:'';
  let on=0,rf=0;
  m.axes.forEach((a,i)=>{
    ang[i]=virt?a.v:a.d;if(a.on)on++;if(a.on&&a.rf)rf++;
    const r=rows[i];if(r&&drag!==i){r.s.value=ang[i];r.v.textContent=ang[i].toFixed(1)+'°'}
    const c=cards[i];if(!c)return;
    c.dot.className='dot'+(a.on?' on':'');c.a.textContent=a.d.toFixed(2);
    c.st.textContent=a.on?(SN[a.s]||a.s)+(a.en?'':' · letiltva')+(a.rf||virt?'':' · nincs ref.'):'offline';
    c.enOn=!!a.en;c.en.textContent=a.en?'Disable':'Enable';c.en.className='en'+(a.en?' on':'');
    c.learning=m.learn.id===a.id;c.learn.className='learn'+(c.learning?' on':'');
    c.learn.textContent=c.learning?'Tanítás vége':'Tanítás';
    if(c.learning)c.lr.textContent=`tanítás: min ${m.learn.min.toFixed(1)}° max ${m.learn.max.toFixed(1)}°`;
  });
  if(m.tcp)setTcp(m.tcp);drawArm();
  $('#robot').textContent=`Robot: ${on}/${m.axes.length} online`;$('#robot').className='pill'+(on?' ok':' bad');
  const rc=$('#refchip');rc.textContent=`Ref: ${rf}/${on}`;rc.className='pill'+(on&&rf===on?' ok':' bad');
}
function onLearned(m){learned[m.id]=m;const c=cards[m.id-1];if(!c)return;c.apply.hidden=false;
  c.lr.textContent=`tanított: ${m.min.toFixed(1)}° … ${m.max.toFixed(1)}° (alkalmazás a Beállításoknál)`}
function onNet(m){$('#net').textContent=`${m.mode} ${m.ip}`;$('#netinfo').textContent=`Mód: ${m.mode} · SSID: ${m.ssid} · IP: ${m.ip}`}
/* ---- mentett adatok (pozíciók, szekvenciák) ---- */
const posText=()=>positions.map(p=>`${p.name}|${p.folder}|${p.a.map(x=>x.toFixed(2)).join(',')}`).join('\n');
const seqText=()=>seqs.map(s=>`${s.name}|${s.steps.map(t=>`${t.pos}:${t.dps}:${t.pause}`).join(';')}`).join('\n');
function parsePos(t){return t.split('\n').filter(l=>l.trim()).map(l=>{const [n,f,a]=l.trim().split('|');return{name:n,folder:f||'',a:(a||'').split(',').map(Number)}})}
function parseSeq(t){return t.split('\n').filter(l=>l.trim()).map(l=>{const [n,st]=l.trim().split('|');
  return{name:n,steps:(st||'').split(';').filter(Boolean).map(x=>{const [p,d,w]=x.split(':');return{pos:p,dps:+d,pause:+w}})}})}
async function loadData(){
  try{positions=parsePos(await(await fetch('/data/positions')).text());seqs=parseSeq(await(await fetch('/data/sequences')).text());renderPos();renderSeq()}
  catch(e){log('Mentett adatok betöltése sikertelen')}
}
async function saveData(k){
  try{const r=await fetch('/data/'+k,{method:'POST',body:k==='positions'?posText():seqText()});if(!r.ok)log('Mentési hiba: '+await r.text())}
  catch(e){log('Mentési hiba')}
}
function renderPos(){
  const box=$('#plist'),dl=$('#folders');box.innerHTML='';dl.innerHTML='';
  const groups={};positions.forEach((p,i)=>{(groups[p.folder]=groups[p.folder]||[]).push(i)});
  Object.keys(groups).forEach(f=>{
    box.appendChild(el('div',f||'(mappa nélkül)','mut fh'));
    if(f){const o=document.createElement('option');o.value=f;dl.appendChild(o)}
    groups[f].forEach(i=>{const p=positions[i],r=el('div',null,'prow');
      r.appendChild(el('span',p.name,'pn'));r.appendChild(el('span',p.a.map(x=>x.toFixed(0)).join('  '),'mut pa'));
      const g=el('button','Go','pri');g.onclick=()=>send(`movej ${p.a.join(' ')} ${gspeed()}`);
      const d=el('button','Töröl');d.onclick=()=>{if(confirm('Törlöd: '+p.name+'?')){positions.splice(i,1);saveData('positions');renderPos();if(editing)renderEd()}};
      r.append(g,d);box.appendChild(r)});
  });
  if(!positions.length)box.appendChild(el('div','Még nincs mentett pozíció. Állítsd be a kart, és mentsd el.','mut'));
}
$('#psave').onclick=()=>{
  const n=clean($('#pname').value);if(!n){alert('Adj nevet a pozíciónak.');return}
  if(!cfg.length||ang.length!==cfg.length){alert('Még nincs szögadat.');return}
  const p={name:n,folder:clean($('#pfolder').value),a:ang.map(x=>+x.toFixed(2))};
  const i=positions.findIndex(q=>q.name===n);if(i>=0)positions[i]=p;else positions.push(p);
  saveData('positions');renderPos();$('#pname').value='';
};
/* ---- szekvenciák ---- */
function renderSeq(){
  const box=$('#slist');box.innerHTML='';
  seqs.forEach((s,i)=>{const r=el('div',null,'prow');
    r.appendChild(el('span',s.name,'pn'));r.appendChild(el('span',s.steps.length+' lépés','mut pa'));
    const run=el('button','Futtat','pri');run.onclick=()=>send('seq run '+s.name);
    const lp=el('button','Ismétel');lp.onclick=()=>send('seq loop '+s.name);
    const ed=el('button','Szerk.');ed.onclick=()=>openEd(i);
    const de=el('button','Töröl');de.onclick=()=>{if(confirm('Törlöd: '+s.name+'?')){seqs.splice(i,1);saveData('sequences');renderSeq()}};
    r.append(run,lp,ed,de);box.appendChild(r)});
  if(!seqs.length)box.appendChild(el('div','Még nincs szekvencia. Előbb legalább 2 pozíciót ments el.','mut'));
}
function openEd(i){editing=i>=0?JSON.parse(JSON.stringify(seqs[i])):{name:'',steps:[]};editing.idx=i;renderEd()}
function numIn(v,cb,min,max){const e=document.createElement('input');e.type='number';e.min=min;e.max=max;e.value=v;e.onchange=()=>cb(+e.value);return e}
function renderEd(){
  $('#sed').hidden=false;$('#sname').value=editing.name;
  const box=$('#ssteps');box.innerHTML='';
  editing.steps.forEach((st,k)=>{
    const r=el('div',null,'row'),sel=document.createElement('select');sel.className='wsel';
    positions.forEach(p=>{const o=document.createElement('option');o.value=o.textContent=p.name;if(p.name===st.pos)o.selected=true;sel.appendChild(o)});
    sel.onchange=()=>{st.pos=sel.value};
    const x=el('button','✕');x.onclick=()=>{editing.steps.splice(k,1);renderEd()};
    r.append(sel,numIn(st.dps,v=>st.dps=v,1,360),el('span','°/s','mut'),numIn(st.pause,v=>st.pause=v,0,60000),el('span','ms','mut'),x);
    box.appendChild(r);
  });
}
$('#sname').oninput=()=>{if(editing)editing.name=$('#sname').value};
$('#snew').onclick=()=>openEd(-1);
$('#scancel').onclick=()=>{editing=null;$('#sed').hidden=true};
$('#sadd').onclick=()=>{
  if(!editing)return;if(!positions.length){alert('Előbb ments el pozíciókat.');return}
  if(editing.steps.length>=16){alert('Legfeljebb 16 lépés.');return}
  editing.steps.push({pos:positions[0].name,dps:gspeed(),pause:500});renderEd();
};
$('#ssave').onclick=()=>{
  if(!editing)return;const n=clean($('#sname').value);
  if(!n){alert('Adj nevet a szekvenciának.');return}
  if(!editing.steps.length){alert('Legalább egy lépés kell.');return}
  for(const t of editing.steps){if(!positions.some(p=>p.name===t.pos)){alert('Ismeretlen pozíció: '+t.pos);return}
    if(!(t.dps>=1&&t.dps<=360)||!(t.pause>=0&&t.pause<=60000)){alert('Érvénytelen sebesség vagy szünet.');return}}
  const s={name:n,steps:editing.steps.map(t=>({pos:t.pos,dps:t.dps,pause:Math.round(t.pause)}))};
  const i=seqs.findIndex(q=>q.name===n);if(i>=0)seqs[i]=s;else seqs.push(s);
  saveData('sequences');renderSeq();editing=null;$('#sed').hidden=true;
};
$('#sstop').onclick=()=>send('seq stop');
/* ---- WiFi, firmware ---- */
$('#wsave').onclick=()=>{const s=$('#ssid').value.trim();if(!s)return;send(`wifi ${s}|${$('#wpass').value}`)};
/* ---- derékszögű mozgás ---- */
let lastTcp=null;
const lspeed=()=>Math.min(500,Math.max(1,+$('#lsp').value||50));
function jogl(ax,sg){const rot=ax[0]==='r';send(`jogl ${ax} ${sg*(+(rot?$('#lrstep'):$('#lstep')).value)} ${lspeed()}`)}
(function(){
  const jg=$('#jogg');
  [['x','X'],['y','Y'],['z','Z'],['rx','RX'],['ry','RY'],['rz','RZ']].forEach(([a,n])=>[-1,1].forEach(sg=>{
    const b=el('button',n+(sg<0?'−':'+'));b.id='j_'+a+(sg<0?'m':'p');b.onclick=()=>jogl(a,sg);jg.appendChild(b)}));
  const box=$('#lpos');
  ['X','Y','Z','RX','RY','RZ'].forEach((n,i)=>{const d=document.createElement('div');
    d.innerHTML=`<label>${n} ${i<3?'(mm)':'(°)'}</label><input type="number" step="0.1" id="lp${i}">`;box.appendChild(d)});
})();
$('#lcur').onclick=()=>{if(lastTcp)lastTcp.forEach((v,i)=>{$('#lp'+i).value=v.toFixed(1)})};
$('#lgo').onclick=()=>{
  const v=[0,1,2,3,4,5].map(i=>$('#lp'+i).value);
  if(v.some(x=>x===''||!isFinite(+x))){alert('Töltsd ki mind a 6 értéket (az Aktuális gomb kitölti).');return}
  send(`movel ${v.map(Number).join(' ')} ${lspeed()}`);
};
const JK={w:['y',1],s:['y',-1],a:['x',-1],d:['x',1],e:['z',1],q:['z',-1],r:['rz',1],f:['rz',-1]};
document.addEventListener('keydown',e=>{
  if(e.key==='Escape'){send('estop');return}
  const t=e.target;if(t&&/^(INPUT|SELECT|TEXTAREA)$/.test(t.tagName)&&t.type!=='range'&&t.type!=='checkbox')return;
  if(e.repeat||e.ctrlKey||e.metaKey||e.altKey||!$('#lkeys').checked)return;
  const k=JK[(e.key||'').toLowerCase()];if(k){e.preventDefault();jogl(k[0],k[1])}
});
$('#fwgo').onclick=()=>{
  const f=$('#fw').files[0];if(!f)return;if(!confirm('Firmware feltöltése? A kar leáll és újraindul.'))return;
  const x=new XMLHttpRequest(),p=$('#fwp');p.hidden=false;
  x.upload.onprogress=e=>{p.value=100*e.loaded/e.total};
  x.onload=()=>{$('#fwmsg').textContent=x.status===200?'Kész, újraindul. Frissítsd az oldalt pár másodperc múlva.':'Hiba: '+x.responseText};
  x.onerror=()=>{$('#fwmsg').textContent='Hálózati hiba'};
  x.open('POST','/update');x.send(f);
};
setMode(true);
setInterval(()=>send('ping'),200);
connect();
</script></body></html>)HTML";
