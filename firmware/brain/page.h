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
.card h2{margin:0 0 10px;font-size:16px;display:flex;align-items:center;gap:4px 8px;flex-wrap:wrap}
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
.jr{display:grid;grid-template-columns:62px 1fr 64px;gap:8px;align-items:center;padding:9px 0;border-top:1px solid var(--line)}
.jn{font-weight:600}.jn small{display:block;font-weight:400;color:var(--mut);font-size:11px;line-height:1.2}
.lim{display:flex;justify-content:space-between;font-size:11px;color:var(--mut);margin-top:2px}
.val.near{color:#f0a64f}.val.lim2{color:var(--bad)}
.sm{padding:6px 9px;font-size:13px}
.prow .sm.on{background:var(--acc);border-color:var(--acc)}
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
canvas{width:100%;border-radius:10px;background:#0b0b0c;touch-action:pan-y;display:block}
.cvw{position:relative}.cvw #gl{position:absolute;left:0;top:0;height:100%}.cvw #cv{position:relative;background:transparent}
[hidden]{display:none!important}
.nw{white-space:nowrap;display:inline-flex;align-items:center;gap:4px}.nw input{width:62px}
details summary{cursor:pointer;color:var(--mut);margin-top:8px}
@media(max-width:560px){
body{font-size:16px}header{padding:8px 10px;gap:6px}h1{font-size:18px}
main{padding:8px;gap:10px}.card{padding:11px}
button{min-height:42px;padding:9px 10px}.sm{min-height:36px;padding:6px 9px}
input,select{min-height:40px}input[type=range]{min-height:34px}
.jg{grid-template-columns:repeat(4,1fr)}
.xyz{grid-template-columns:repeat(2,1fr)}
.tcp{grid-template-columns:repeat(3,1fr)}.tcp b{font-size:15px}
.deg{font-size:26px}
.fab{width:66px;height:66px;right:10px;bottom:10px}
input.w,select.w{width:100%}
}
</style></head><body>
<header>
<h1>Armold</h1>
<span id="conn" class="pill bad">nincs kapcsolat</span>
<span id="robot" class="pill">Robot: -</span>
<span id="grchip" class="pill">Markoló: -</span>
<span id="refchip" class="pill" hidden>Referencia: -</span>
<span id="net" class="mut"></span>
</header>
<main>
<section class="card">
<div class="seg"><button id="mphys">FIZIKAI</button><button id="mvirt" class="act">VIRTUÁLIS</button></div>
<div class="row"><button id="ref" class="pri" hidden>Referencia felvétel</button><button id="arm" hidden>Mozgásengedély (ARM): ki</button><button id="home">Alaphelyzet</button><button id="sync">Szinkron a fizikaihoz</button></div>
<div class="mut" id="modehint"></div>
</section>
<section class="card"><h2>Kar és TCP <span class="mut">(húzd a forgatáshoz, görgő/+− a nagyításhoz)</span></h2>
<div class="cvw"><canvas id="gl" width="640" height="400" hidden></canvas><canvas id="cv" width="640" height="400"></canvas></div>
<div class="row"><button id="v_iso">Térbeli</button><button id="v_front">Elöl</button><button id="v_side">Oldal</button><button id="v_top">Felül</button><button id="v_ax">Tengelyek</button><button id="v_zin">+</button><button id="v_zout">−</button></div>
<details id="meshcard"><summary>3D modell (STEP-ből) <span id="meshst" class="mut"></span></summary>
<div class="row"><input type="file" id="meshf" accept=".gz"><button id="meshup">Feltöltés</button><button id="meshdel">Törlés</button></div>
<div class="mut">Az armold_mesh.bin.gz fájlt egyszer kell feltölteni, a kar flash-ében marad (frissítés után is). Nélküle az egyszerű rajz látszik.</div></details>
<div class="tcp" id="tcp"></div></section>
<section class="card"><h2>Derékszögű mozgás <span class="mut">(TCP, egyenes pálya)</span></h2>
<div class="row"><span class="mut">lépés</span><select id="lstep"><option>1</option><option selected>5</option><option>10</option><option>25</option></select><span class="mut">mm</span>
<select id="lrstep"><option>1</option><option selected>5</option><option>10</option><option>15</option></select><span class="mut">°</span>
<span class="mut">sebesség</span><input id="lsp" type="number" min="1" max="500" value="50"><span class="mut">mm/s</span></div>
<div class="jg" id="jogg"></div>
<div class="row"><label class="mut"><input type="checkbox" id="lkeys" checked> Billentyűk: W/S = Y+/−, A/D = X−/+, E/Q = Z+/−, R/F = Z körüli forgatás (Esc = vészstop)</label></div>
<h2 style="margin-top:14px">Mozgás pozícióba</h2>
<div class="xyz" id="lpos"></div>
<div class="row"><button id="lcur">Aktuális</button><button id="lgo" class="pri">Mozgás pozícióba</button></div>
<div class="mut">A pálya az indulás előtt végig ellenőrzött: ha nem érhető el vagy szingularitáson megy át, nem indul el. Forgatás a talp tengelyei körül.</div></section>
<section class="card"><h2>Markoló <span class="pill" id="grst">-</span></h2>
<input type="range" id="grp" min="0" max="100" value="100"><div class="row"><span class="mut">zárt</span><b id="grv">100%</b><span class="mut">nyitott</span><span class="mut" id="grma"></span></div>
<div class="row"><button id="gropen">Nyit</button><button id="grclose">Zár</button><button id="grstop">Megáll</button><button id="grrel">Elenged</button></div>
<div class="row"><span class="mut">sebesség</span><input id="grsp" type="number" min="1" max="255" value="80"><span class="mut">%/s</span>
<span class="mut">tárgy-érzékelés</span><input id="grlim" type="number" min="1" max="3000" value="450"><span class="mut">mA</span></div>
<details><summary>Végállások beállítása</summary>
<div class="row"><span class="mut">nyitott</span><input id="grus0" type="number" min="500" max="2500" value="1900"><span class="mut">µs</span>
<span class="mut">zárt</span><input id="grus1" type="number" min="500" max="2500" value="1100"><span class="mut">µs</span><button id="grcfg">Mentés a markolóba</button></div>
<div class="mut">Fizikai módban, ARM nélkül is. Óvatosan, kis lépésekkel keresd meg a mechanikus végállást: a servo ne feszüljön az ütközőnek.</div></details>
<div class="mut">Zárás közben, ha az áram a korlát fölé megy és ott marad, a markoló megáll és tartja a tárgyat. Zárás/nyitás Fizikai módban ARM-hoz kötött (mozgásengedély).</div></section>
<section class="card"><h2>Ízületi szögek <span class="mut" id="seqinfo"></span></h2>
<div class="row"><span class="mut">sebesség</span><input id="gsp" type="number" min="1" max="360" value="20"><span class="mut">°/s</span><label class="mut" title="Jerk-korlátos (S-görbe) mozgás: simább indulás és megállás az Alaphelyzet, a mentett pozíciók, a szekvenciák és a derékszögű mozgás esetén."><input type="checkbox" id="smooth"> sima mozgás (S-görbe)</label></div>
<div id="rows"></div></section>
<section class="card"><h2>Mentett pozíciók</h2>
<div class="row"><input id="pname" class="w" placeholder="Név" maxlength="23"><input id="pfolder" class="w" placeholder="Mappa (nem kötelező)" list="folders" maxlength="23"><datalist id="folders"></datalist><label class="mut"><input type="checkbox" id="pgrip"> markoló állapota is</label><button id="psave" class="pri">Pozíció mentése</button></div>
<div id="plist"></div></section>
<section class="card"><h2>Szekvenciák</h2>
<div id="slist"></div>
<div class="row"><button id="snew">+ Új szekvencia</button><button id="sstop">Szekvencia leállítása</button></div>
<div id="sed" hidden>
<div class="row"><input id="sname" class="w" placeholder="Szekvencia neve" maxlength="23"></div>
<div id="ssteps"></div>
<div class="row"><button id="sadd">+ Lépés</button><button id="ssave" class="pri">Mentés</button><button id="scancel">Mégse</button></div>
<div class="mut">Egy lépés: pozíció, sebesség (°/s), szünet (ms). Legfeljebb 16 lépés.</div>
</div></section>
<details class="card" id="wiz"><summary>Kalibrációs varázsló</summary>
<div class="mut" id="wizstep"></div>
<div id="wiztext" style="margin:8px 0"></div>
<div class="row" id="wizbtn"></div></details>
<details class="card" id="comm"><summary>Üzembe helyezés és ízületi beállítások</summary>
<div class="row"><button id="stopall">Lassú leállítás</button><button id="enall">Mind engedélyez</button><button id="disall">Mind letilt</button></div>
<div class="mut">Csak Fizikai módban. Tanítás, nullázás, jog, konfiguráció ízületenként.</div>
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
const NM=['Talp','Váll','Könyök','1. csukló','2. csukló','3. csukló'];
const SN={0:'hiba',1:'áll',2:'gyorsul',3:'lassul',4:'teljes seb.',5:'nullpontkeresés',6:'kalibráció'};
let ws,armed=false,virt=true,cfg=[],cards=[],rows=[],ang=[],learned={},positions=[],seqs=[],editing=null,drag=-1;
const el=(t,x,c)=>{const e=document.createElement(t);if(x!=null)e.textContent=x;if(c)e.className=c;return e};
const clean=s=>String(s).replace(/[|;:,\n\r]/g,' ').trim().slice(0,23);
const gspeed=()=>Math.min(360,Math.max(1,+$('#gsp').value||20));
/* nyomva tartott mozgatás: rövid koppintás = lépés (onclick), 0,25 s-nál hosszabb nyomás = folyamatos mozgás (100 ms-onként újraküldve) */
const HOLD_MS=250,holds=new Set();
function holdBtn(b,cmd,stop){
  let tm=null,iv=null;b._held=false;
  const end=()=>{if(tm){clearTimeout(tm);tm=null}if(iv){clearInterval(iv);iv=null;send(stop())}};
  holds.add(end);
  b.addEventListener('pointerdown',()=>{b._held=false;tm=setTimeout(()=>{tm=null;b._held=true;send(cmd());iv=setInterval(()=>send(cmd()),100)},HOLD_MS)});
  ['pointerup','pointerleave','pointercancel'].forEach(t=>b.addEventListener(t,end));
  return ()=>{const h=b._held;b._held=false;return h};
}
window.addEventListener('blur',()=>holds.forEach(f=>f()));
document.addEventListener('visibilitychange',()=>{if(document.hidden)holds.forEach(f=>f())});
function send(t){if(ws&&ws.readyState===1)ws.send(t)}
function log(m){const l=$('#log');l.textContent+=m+'\n';if(l.textContent.length>6000)l.textContent=l.textContent.slice(-4000);l.scrollTop=l.scrollHeight}
function setConn(ok){const c=$('#conn');c.textContent=ok?'kapcsolódva':'nincs kapcsolat';c.className='pill '+(ok?'ok':'bad')}
function connect(){
  ws=new WebSocket('ws://'+location.host+'/ws');
  ws.onopen=()=>{setConn(true);send('smooth '+($('#smooth').checked?1:0));send('cfg?');send('wifi?');loadData()};
  ws.onclose=()=>{setConn(false);setTimeout(connect,1000)};
  ws.onmessage=e=>{let m;try{m=JSON.parse(e.data)}catch(x){return}handle(m)};
}
function handle(m){
  if(m.t==='st')onStatus(m);else if(m.t==='cfg')onCfg(m);else if(m.t==='log')log(m.m);
  else if(m.t==='learned')onLearned(m);else if(m.t==='net')onNet(m);else if(m.t==='kin'){kin=m;drawArm()}
}
/* ---- kinematika: a modellt a firmware küldi (kin üzenet), a TCP-t az állapotüzenet ---- */
let showAx=true;try{showAx=localStorage.getItem('ax')!=='0'}catch(e){}
let smoothSaved=false;try{smoothSaved=localStorage.getItem('smooth')==='1'}catch(e){}
let kin=null,az=0.7,elv=0.35,zoom=1.3,dragCv=null;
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
  return{pts,cum,RT,pT,tcp:[pT[0],pT[1],pT[2],Math.atan2(RT[2][1],RT[2][2])*D,-Math.asin(Math.max(-1,Math.min(1,RT[2][0])))*D,Math.atan2(RT[1][0],RT[0][0])*D]};
}
/* ---- 3D nézet: tömör, árnyékolt kar (festő-algoritmus), méretek a kin üzenetből ---- */
const hexRgb=h=>[1,3,5].map(i=>parseInt(h.slice(i,i+2),16));
function parts(){
  const z2=kin.ax[1].p[2],z3=kin.ax[2].p[2],z4=kin.ax[3].p[2],y5=kin.ax[4].p[1],z6=kin.ax[5].p[2],ty=kin.p0[1];
  const O='#17b8d1',D='#3b3b40',G='#6a6a72',K='#26262a';
  return[
   {k:0,c:D,a:[0,0,0],b:[0,0,12],r:64},{k:0,c:G,a:[0,0,12],b:[0,0,70],r:46},
   {k:1,c:O,a:[0,0,70],b:[0,0,z2],r:40},{k:1,c:D,a:[0,-50,z2],b:[0,50,z2],r:44},
   {k:2,c:O,a:[0,0,z2],b:[0,0,z3],r:30},{k:2,c:D,a:[0,-44,z3],b:[0,44,z3],r:38},
   {k:3,c:O,a:[0,0,z3],b:[0,0,z4],r:28},{k:3,c:D,a:[0,-40,z4],b:[0,40,z4],r:34},
   {k:4,c:O,a:[0,0,z4],b:[0,y5,z4],r:24},{k:4,c:D,a:[0,y5,z4-5],b:[0,y5,z4+75],r:30},
   {k:5,c:O,a:[0,y5,z4+75],b:[0,y5,z6],r:24},{k:5,c:D,a:[0,y5-36,z6],b:[0,y5+36,z6],r:30},
   {k:6,c:G,a:[0,y5+36,z6],b:[0,ty-42,z6],r:22},
   {k:6,c:K,box:[-28,ty-42,z6-22,28,ty-12,z6+22]},
   {k:6,c:K,box:[-26,ty-12,z6-8,-14,ty+14,z6+8]},{k:6,c:K,box:[14,ty-12,z6-8,26,ty+14,z6+8]}];
}
const vsub=(a,b)=>[a[0]-b[0],a[1]-b[1],a[2]-b[2]],vcr=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
const vdot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2],vnorm=a=>{const l=Math.hypot(a[0],a[1],a[2])||1;return[a[0]/l,a[1]/l,a[2]/l]};
function meshPart(pt,out,tf){
  const add=(vs)=>out.push({v:vs.map(tf),c:pt.c});
  if(pt.box){const[x0,y0,z0,x1,y1,z1]=pt.box,P=(x,y,z)=>[x,y,z];
    const c=[P(x0,y0,z0),P(x1,y0,z0),P(x1,y1,z0),P(x0,y1,z0),P(x0,y0,z1),P(x1,y0,z1),P(x1,y1,z1),P(x0,y1,z1)];
    [[0,1,2,3],[4,5,6,7],[0,1,5,4],[2,3,7,6],[1,2,6,5],[0,3,7,4]].forEach(f=>add(f.map(i=>c[i])));return}
  const ax=vsub(pt.b,pt.a),L=Math.hypot(ax[0],ax[1],ax[2]),d=vnorm(ax),h=Math.abs(d[2])<.9?[0,0,1]:[1,0,0],
    u=vnorm(vcr(d,h)),w=vcr(d,u),N=16,S=Math.max(1,Math.ceil(L/45));
  const ring=(t,i)=>{const th=i*2*Math.PI/N,c=Math.cos(th)*pt.r,s=Math.sin(th)*pt.r;
    return[0,1,2].map(j=>pt.a[j]+d[j]*L*t+u[j]*c+w[j]*s)};
  for(let sg=0;sg<S;sg++)for(let i=0;i<N;i++)add([ring(sg/S,i),ring(sg/S,i+1),ring((sg+1)/S,i+1),ring((sg+1)/S,i)]);
  [0,1].forEach(t=>{const v=[];for(let i=0;i<N;i++)v.push(ring(t,i));add(v)});
}
/* ---- WebGL: a STEP-ből készült háló (mesh.bin), saját minimál renderelővel ---- */
let glc=null,meshB=null,glOn=false;
const VS='attribute vec3 aP;attribute vec3 aN;uniform mat3 uR;uniform mat3 uV;uniform vec3 uT;uniform vec3 uK;uniform float uCe;varying vec3 vN;'+
 'void main(){vec3 v=uV*(uR*aP+uT);vN=uV*(uR*aN);gl_Position=vec4(v.x*uK.x,(v.y-300.*uCe)*uK.y,-v.z*0.001,1.);}';
const FS='precision mediump float;varying vec3 vN;uniform vec3 uC;uniform float uLine;uniform float uSpec;'+
 'void main(){if(uLine>.5){gl_FragColor=vec4(uC,1.);return;}vec3 n=normalize(vN);if(n.z<0.)n=-n;'+
 'vec3 L1=normalize(vec3(-.45,.6,.65));vec3 L2=normalize(vec3(.7,.15,.35));vec3 L3=normalize(vec3(0.,-.6,.4));'+
 'float d=max(dot(n,L1),0.)*.8+max(dot(n,L2),0.)*.35+max(dot(n,L3),0.)*.2;'+
 'vec3 H=normalize(L1+vec3(0.,0.,1.));float s=pow(max(dot(n,H),0.),uSpec)*.6;float rim=pow(1.-n.z,3.)*.3;'+
 'gl_FragColor=vec4(uC*(.25+.2*(.5+.5*n.y)+d)+vec3(s+rim),1.);}';
const MYEL=[.90,1.0,.0,30];  /* a markoló ujjai neonsárgák */
const MCOL=[[.10,.10,.11,60],[.0,.72,.82,30],[.26,.26,.28,40]];
function glInit(){
  try{
    const c=$('#gl'),g=c.getContext&&c.getContext('webgl',{antialias:true,alpha:false});
    if(!g||!g.getShaderParameter)return false;
    const sh=(t,s)=>{const o=g.createShader(t);g.shaderSource(o,s);g.compileShader(o);return g.getShaderParameter(o,g.COMPILE_STATUS)?o:null};
    const vs=sh(g.VERTEX_SHADER,VS),fs=sh(g.FRAGMENT_SHADER,FS);if(!vs||!fs)return false;
    const pr=g.createProgram();g.attachShader(pr,vs);g.attachShader(pr,fs);g.linkProgram(pr);
    if(!g.getProgramParameter(pr,g.LINK_STATUS))return false;
    g.useProgram(pr);
    const u={};['uR','uV','uT','uK','uCe','uC','uLine','uSpec'].forEach(n=>u[n]=g.getUniformLocation(pr,n));
    const grid=[];for(let i=-4;i<=4;i++){const a=i*100;grid.push(a,-400,0,a,400,0,-400,a,0,400,a,0)}
    const gb=g.createBuffer();g.bindBuffer(g.ARRAY_BUFFER,gb);g.bufferData(g.ARRAY_BUFFER,new Float32Array(grid),g.STATIC_DRAW);
    glc={g,u,aP:g.getAttribLocation(pr,'aP'),aN:g.getAttribLocation(pr,'aN'),gb,gn:grid.length/3};
    g.enable(g.DEPTH_TEST);return true;
  }catch(e){return false}
}
function parseMesh(buf){
  const dv=new DataView(buf),tag=String.fromCharCode(dv.getUint8(0),dv.getUint8(1),dv.getUint8(2),dv.getUint8(3));
  if(tag!=='ARM2')throw new Error('hibas formatum');
  const nb=dv.getUint16(4,true),g=glc.g,out=[];let o=6;
  for(let i=0;i<nb;i++){
    const k=dv.getUint8(o),c=dv.getUint8(o+1),cnt=dv.getUint16(o+2,true),nt=dv.getUint32(o+4,true);o+=8;
    const mn=[0,1,2].map(j=>dv.getFloat32(o+4*j,true)),sz=[0,1,2].map(j=>dv.getFloat32(o+12+4*j,true));o+=24;
    const q=new Uint16Array(buf.slice(o,o+cnt*6));o+=cnt*6;
    const nq=new Int8Array(buf,o,cnt*3);o+=cnt*3+((cnt*3)&1);
    const idx=new Uint16Array(buf.slice(o,o+nt*6));o+=nt*6;
    const P=new Float32Array(cnt*3),N=new Float32Array(cnt*3);
    for(let j=0;j<cnt*3;j++){P[j]=mn[j%3]+q[j]/65535*sz[j%3];N[j]=nq[j]/127}
    const mk=(t,d)=>{const b=g.createBuffer();g.bindBuffer(t,b);g.bufferData(t,d,g.STATIC_DRAW);return b};
    out.push({k,c,nt,pb:mk(g.ARRAY_BUFFER,P),nb:mk(g.ARRAY_BUFFER,N),ib:mk(g.ELEMENT_ARRAY_BUFFER,idx)});
  }
  meshB=out;
}
/* markoló: 7/8 = ujjak (±X a nullhelyzeti keretben), 9 = fogaskerék (Y körül); 0 % zárt .. 100 % nyitott */
let grVis=null;const GRS=10,GRR=5,GRC=605.75;
function gripXf(f,k,dd){
  if(k<7)return f.cum[k];
  const[Rc,pc]=f.cum[6];let A=I3,b=[0,0,0];
  if(k===7)b=[-dd,0,0];else if(k===8)b=[dd,0,0];
  else{const t=-dd/GRR,c=Math.cos(t),s=Math.sin(t);A=[[c,0,s],[0,1,0],[-s,0,c]];const o=mv(A,[0,0,GRC]);b=[-o[0],0,GRC-o[2]]}
  return[mm(Rc,A),vadd(mv(Rc,b),pc)];
}
const cm=R=>[R[0][0],R[1][0],R[2][0],R[0][1],R[1][1],R[2][1],R[0][2],R[1][2],R[2][2]];
function drawGL(f){
  const{g,u}=glc,c=$('#gl'),W=c.width,H=c.height,sc=H*0.78/700*zoom,ce=Math.cos(elv),se=Math.sin(elv),ca=Math.cos(az),sa=Math.sin(az);
  g.viewport(0,0,W,H);g.clearColor(.105,.115,.13,1);g.clear(g.COLOR_BUFFER_BIT|g.DEPTH_BUFFER_BIT);
  g.uniform3f(u.uK,sc*2/W,sc*2/H,0);g.uniform1f(u.uCe,ce);
  g.uniformMatrix3fv(u.uV,false,[ca,se*sa,-ce*sa,-sa,se*ca,-ce*ca,0,ce,se]);
  g.uniformMatrix3fv(u.uR,false,[1,0,0,0,1,0,0,0,1]);g.uniform3f(u.uT,0,0,0);
  g.uniform1f(u.uLine,1);g.uniform3f(u.uC,.22,.24,.27);
  g.bindBuffer(g.ARRAY_BUFFER,glc.gb);g.enableVertexAttribArray(glc.aP);g.vertexAttribPointer(glc.aP,3,g.FLOAT,false,0,0);g.disableVertexAttribArray(glc.aN);
  g.drawArrays(g.LINES,0,glc.gn);g.uniform1f(u.uLine,0);
  const dd=(100-(grVis==null?100:grVis))/100*GRS;
  meshB.forEach(b=>{const[R,p]=gripXf(f,b.k,dd),m=b.k>=7&&b.c===1?MYEL:MCOL[b.c]||MCOL[0];
    g.uniformMatrix3fv(u.uR,false,cm(R));g.uniform3f(u.uT,p[0],p[1],p[2]);g.uniform3f(u.uC,m[0],m[1],m[2]);g.uniform1f(u.uSpec,m[3]);
    g.bindBuffer(g.ARRAY_BUFFER,b.pb);g.enableVertexAttribArray(glc.aP);g.vertexAttribPointer(glc.aP,3,g.FLOAT,false,0,0);
    g.bindBuffer(g.ARRAY_BUFFER,b.nb);g.enableVertexAttribArray(glc.aN);g.vertexAttribPointer(glc.aN,3,g.FLOAT,false,0,0);
    g.bindBuffer(g.ELEMENT_ARRAY_BUFFER,b.ib);g.drawElements(g.TRIANGLES,b.nt*3,g.UNSIGNED_SHORT,0)});
}
function meshStatus(t){const e=$('#meshst');if(e)e.textContent=t}
async function loadMesh(force){
  if(typeof fetch!=='function')return;
  try{
    if(!glc&&!glInit()){meshStatus('(WebGL nem érhető el, egyszerű rajz)');return}
    const r=await fetch('/mesh',force?{cache:'reload'}:{});
    if(!r.ok){glOn=false;$('#gl').hidden=true;meshStatus('(nincs feltöltve, egyszerű rajz)');$('#meshcard').open=true;drawArm();return}
    parseMesh(await r.arrayBuffer());glOn=true;$('#gl').hidden=false;meshStatus('(betöltve)');drawArm();
  }catch(e){glOn=false;$('#gl').hidden=true;meshStatus('(betöltési hiba, egyszerű rajz)')}
}
$('#meshup').onclick=async()=>{const f=$('#meshf').files[0];if(!f){alert('Válaszd ki az armold_mesh.bin.gz fájlt.');return}
  meshStatus('(feltöltés…)');
  try{const r=await fetch('/mesh',{method:'POST',body:f});if(!r.ok){meshStatus('(hiba: '+(await r.text())+')');return}await loadMesh(true)}catch(e){meshStatus('(feltöltési hiba)')}};
$('#meshdel').onclick=async()=>{if(!confirm('Törlöd a feltöltött 3D modellt?'))return;
  try{await fetch('/mesh',{method:'POST',body:''});await loadMesh(true)}catch(e){}};
function fit(){const w=$('#cv').parentNode.clientWidth;if(!w)return;const d=Math.min(2,window.devicePixelRatio||1),W=Math.round(w*d),H=Math.round(W*(w<560?.9:.625));
  ['#cv','#gl'].forEach(s=>{$(s).width=W;$(s).height=H});drawArm()}
window.addEventListener('resize',fit);
function drawArm(){
  const cv=$('#cv'),g=cv.getContext&&cv.getContext('2d');if(!g)return;
  const W=cv.width,H=cv.height,sc=H*0.78/700*zoom,cx=W/2,cy=H*0.5,ce=Math.cos(elv),se=Math.sin(elv),ca=Math.cos(az),sa=Math.sin(az);
  const P=v=>{const xr=v[0]*ca-v[1]*sa,yr=v[0]*sa+v[1]*ca;return[cx+xr*sc,cy-((v[2]-300)*ce+yr*se)*sc]};
  const T=v=>-(v[0]*sa+v[1]*ca)*ce+v[2]*se;  /* nagyobb = közelebb a kamerához */
  const f=kin&&fkPose(ang);
  if(glOn&&meshB&&f){g.clearRect(0,0,W,H);drawGL(f)}
  else{
  g.fillStyle='#0b0b0c';g.fillRect(0,0,W,H);g.clearRect&&g.clearRect(0,0,W,H);
  g.strokeStyle='#2a2a2d';g.lineWidth=1;
  for(let i=-4;i<=4;i++){const a=i*100;[[[a,-400,0],[a,400,0]],[[-400,a,0],[400,a,0]]].forEach(l=>{
    const A=P(l[0]),B=P(l[1]);g.beginPath();g.moveTo(A[0],A[1]);g.lineTo(B[0],B[1]);g.stroke()})}
  if(!f)return;
  const polys=[];
  parts().forEach(pt=>{const[R,p]=f.cum[pt.k];meshPart(pt,polys,v=>vadd(mv(R,v),p))});
  const wv=[-ce*sa,-ce*ca,se],L=vnorm([wv[0]*.8+ca*-.5,wv[1]*.8+sa*.5,wv[2]*.8+.6]);
  polys.forEach(q=>{const n=vnorm(vcr(vsub(q.v[1],q.v[0]),vsub(q.v[2],q.v[1])));
    const nn=vdot(n,wv)<0?[-n[0],-n[1],-n[2]]:n;q.sh=.38+.62*Math.max(0,vdot(nn,L));
    const m=q.v.reduce((a,v)=>[a[0]+v[0],a[1]+v[1],a[2]+v[2]],[0,0,0]).map(x=>x/q.v.length);q.t=T(m)});
  polys.sort((a,b)=>a.t-b.t);
  g.lineWidth=.8;g.lineJoin='round';
  polys.forEach(q=>{const[r,gr,b]=hexRgb(q.c),col=`rgb(${Math.round(r*q.sh)},${Math.round(gr*q.sh)},${Math.round(b*q.sh)})`;
    g.fillStyle=col;g.strokeStyle=col;g.beginPath();q.v.forEach((v,i)=>{const s=P(v);if(i)g.lineTo(s[0],s[1]);else g.moveTo(s[0],s[1])});
    g.closePath();g.fill();g.stroke()});
  }
  /* TCP: pont és a szerszám tengelyei (X piros, Y zöld, Z kék) */
  if(!f)return;
  const o=f.pT;if(showAx)[['#ff4d4d',0],['#4dff6a',1],['#4d9bff',2]].forEach(([c,i])=>{
    const e=[o[0]+f.RT[0][i]*45,o[1]+f.RT[1][i]*45,o[2]+f.RT[2][i]*45],A=P(o),B=P(e);
    g.strokeStyle=c;g.lineWidth=3;g.beginPath();g.moveTo(A[0],A[1]);g.lineTo(B[0],B[1]);g.stroke()});
  const tp=P(o);if(showAx){g.fillStyle='#fff';g.beginPath();g.arc(tp[0],tp[1],5,0,7);g.fill()}
}
(function(){const box=$('#tcp');['X','Y','Z','RX','RY','RZ'].forEach((n,i)=>{const d=document.createElement('div');
  d.innerHTML=`<span class="mut">${n} ${i<3?'(mm)':'(°)'}</span><b id="t${i}">-</b>`;box.appendChild(d)})})();
function setTcp(t){lastTcp=t;t.forEach((v,i)=>{$('#t'+i).textContent=(v>=0?'+':'')+v.toFixed(1)})}
const ptrs=new Map();let pinch0=0,zoom0=1;
$('#cv').onpointerdown=e=>{ptrs.set(e.pointerId,[e.clientX,e.clientY]);dragCv=[e.clientX,e.clientY];
  if(ptrs.size===2){const[a,b]=[...ptrs.values()];pinch0=Math.hypot(a[0]-b[0],a[1]-b[1]);zoom0=zoom}
  try{$('#cv').setPointerCapture(e.pointerId)}catch(x){}};
const ptrEnd=e=>{ptrs.delete(e.pointerId);if(!ptrs.size)dragCv=null};
window.addEventListener('pointerup',ptrEnd);window.addEventListener('pointercancel',ptrEnd);
$('#cv').onpointermove=e=>{
  if(ptrs.has(e.pointerId))ptrs.set(e.pointerId,[e.clientX,e.clientY]);
  if(ptrs.size===2){const[a,b]=[...ptrs.values()],dd=Math.hypot(a[0]-b[0],a[1]-b[1]);
    if(pinch0>0){zoom=Math.max(.5,Math.min(3,zoom0*dd/pinch0));drawArm()}return}
  if(!dragCv)return;
  az+=(e.clientX-dragCv[0])*0.01;
  if(e.pointerType!=='touch')elv=Math.max(-0.1,Math.min(1.55,elv+(e.clientY-dragCv[1])*0.01));  /* érintésnél a függőleges húzás görgeti az oldalt */
  dragCv=[e.clientX,e.clientY];drawArm()};
$('#cv').onwheel=e=>{e.preventDefault();zoom=Math.max(.5,Math.min(3,zoom*(e.deltaY<0?1.1:.9)));drawArm()};
[['iso',.7,.35],['front',0,.04],['side',Math.PI/2,.04],['top',0,1.55]].forEach(([n,a,e])=>{$('#v_'+n).onclick=()=>{az=a;elv=e;drawArm()}});
$('#v_ax').onclick=()=>{showAx=!showAx;try{localStorage.setItem('ax',showAx?'1':'0')}catch(e){}$('#v_ax').className=showAx?'on':'';drawArm()};
$('#v_ax').className=showAx?'on':'';
$('#v_zin').onclick=()=>{zoom=Math.min(3,zoom*1.2);drawArm()};
$('#v_zout').onclick=()=>{zoom=Math.max(.5,zoom/1.2);drawArm()};
/* ---- kalibrációs varázsló: a meglévő parancsokra épül (mode, ref, arm, jog, learn, cfg) ---- */
const WZ={s:0,j:0,phase:0,ax:[],t:null};  /* s: lépés; j: ízület; phase: a határtanítás állapota */
const wzN=()=>cfg.length||6;
function wzCfg(i,patch){const a=cfg[i];if(!a)return;const v={gear:a.gear,inv:a.inv?1:0,min:a.min,max:a.max,rpm:a.rpm,acc:a.acc,...patch};
  send(`cfg ${i+1} ${v.gear} ${v.inv} ${v.min} ${v.max} ${v.rpm} ${v.acc}`)}
function wzGo(s,j){WZ.s=s;if(j!=null)WZ.j=j;WZ.phase=0;WZ.sig=null;wizRender()}
function wizRender(){
  const T=$('#wiztext'),B=$('#wizbtn'),S=$('#wizstep');if(!T)return;
  const n=wzN(),on=WZ.ax.filter(a=>a.on).length,rf=WZ.ax.filter(a=>a.on&&a.rf).length;
  /* csak változáskor építjük újra: a 10 Hz-es állapotfrissítés ne cserélje ki a gombokat kattintás közben */
  const sig=[WZ.s,WZ.j,WZ.phase,on,rf,armed,virt,!!learned[WZ.j+1],n].join();
  if(sig===WZ.sig)return;WZ.sig=sig;B.innerHTML='';
  const btn=(t,f,c,dis)=>{const b=el('button',t,c||'');if(dis)b.disabled=true;b.onclick=f;B.appendChild(b);return b};
  const nm=i=>`J${i+1} (${NM[i]||''})`;
  const steps=['Bevezető','Fizikai mód','Elérhetőség','Referencia','Mozgásengedély','Irányellenőrzés','Határtanítás','Kész'];
  S.textContent=`${WZ.s+1}/${steps.length} · ${steps[WZ.s]}`+((WZ.s===5||WZ.s===6)?` · ${nm(WZ.j)}`:'');
  const stop=()=>btn('Kilépés',()=>{WZ.s=0;WZ.phase=0;wizRender()},'');
  switch(WZ.s){
  case 0:T.textContent='A varázsló végigvezet a fizikai kar beállításán: fizikai mód, elérhetőség, referencia, mozgásengedély, a mozgásirányok ellenőrzése és (nem kötelezően) a határok tanítása. A vészleállító legyen kéznél, a kar környéke szabad.';
    btn('Indítás',()=>wzGo(1,0),'pri');break;
  case 1:T.textContent=virt?'Most Virtuális mód van. A varázsló a valódi karral dolgozik, ezért kapcsolj Fizikai módba.':'Fizikai mód be van kapcsolva.';
    if(virt)btn('Fizikai mód',()=>{if(confirm('Fizikai mód: a motorok mozoghatnak (ARM után). Folytatod?'))send('mode physical')},'pri');
    btn('Tovább',()=>wzGo(2),'pri',virt);stop();break;
  case 2:T.textContent=`Elérhető motorok: ${on}/${n}. Mindegyiknek elérhetőnek kell lennie (CAN-kábel, táp, azonosító 1-${n}).`;
    btn('Tovább',()=>wzGo(3),'pri',on!==n);stop();break;
  case 3:T.textContent=`Állítsd a kart a nullhelyzetbe (függőleges, minden ízület 0°), majd vedd fel a referenciát. Referenciázott: ${rf}/${n}.`;
    btn('Referencia felvétel',()=>{if(confirm('A kar most ismert nullhelyzetben áll (függőleges, minden ízület 0°)?\nA jelenlegi helyzet lesz a 0°.'))send('ref')},'pri');
    btn('Tovább',()=>wzGo(4),'',rf!==n);stop();break;
  case 4:T.textContent=armed?'A mozgásengedély (ARM) be van kapcsolva.':'Kapcsold be a mozgásengedélyt (ARM). Utána a kar mozoghat, a vészleállító legyen kéznél.';
    if(!armed)btn('Mozgásengedély bekapcsolása',()=>send('arm 1'),'pri');
    btn('Tovább',()=>wzGo(5,0),'pri',!armed);stop();break;
  case 5:T.textContent=`${nm(WZ.j)}: a gomb 5°-ot mozgat a pozitív irányban. A valódi kar ugyanarra forduljon, mint a 3D modell. Ha ellenkező irányba megy, jelöld fordítottnak, és a varázsló átállítja.`;
    btn('+5° mozgatás',()=>send(`jog ${WZ.j+1} 5 10`),'pri');
    btn('Jó irány',()=>{send(`jog ${WZ.j+1} -5 10`);if(WZ.j+1<n)wzGo(5,WZ.j+1);else wzGo(6,0)});
    btn('Fordított',()=>{send(`jog ${WZ.j+1} -5 10`);const j=WZ.j,v=cfg[j]?!cfg[j].inv:true;
      clearTimeout(WZ.t);WZ.t=setTimeout(()=>{wzCfg(j,{inv:v?1:0});log('Az irány megfordítva ('+nm(j)+'). Próbáld újra.')},2500)});
    btn('Kihagy',()=>{if(WZ.j+1<n)wzGo(5,WZ.j+1);else wzGo(6,0)});stop();break;
  case 6:{const j=WZ.j,L=learned[j+1];
    if(WZ.phase===0){T.textContent=`${nm(j)} határtanítás (nem kötelező): a tanítás alatt a motor elenged, a kar leeshet. Támaszd alá! Utána told kézzel a két végállásig.`;
      btn('Tanítás indítása',()=>{if(confirm('A motor elenged, a kar leeshet. Alá van támasztva?')){delete learned[j+1];send(`en ${j+1} 0`);send(`learn ${j+1} 1`);WZ.phase=1;wizRender()}},'pri')}
    else if(WZ.phase===1){T.textContent=`${nm(j)}: told kézzel a két végállásig, majd nyomd meg a Kész gombot.`;
      btn('Kész',()=>{send(`learn ${j+1} 0`);WZ.phase=2;wizRender()},'pri')}
    else{T.textContent=L?`Tanított tartomány: ${L.min.toFixed(1)}° … ${L.max.toFixed(1)}°. Az alkalmazás 3°-os ráhagyással menti a határokat.`:'Várakozás a tanított értékre…';
      btn('Alkalmaz és tovább',()=>{if(L){wzCfg(j,{min:+(L.min+3).toFixed(1),max:+(L.max-3).toFixed(1)})}send(`en ${j+1} 1`);if(j+1<n)wzGo(6,j+1);else wzGo(7)},'pri',!L)}
    btn('Kihagy',()=>{if(WZ.phase>0){send(`learn ${j+1} 0`);send(`en ${j+1} 1`)}if(j+1<n)wzGo(6,j+1);else wzGo(7)});stop();break}
  case 7:T.textContent='Kész. A beállítások mentve. Ha a határtanítás közben megmozgattad a kart, vedd fel újra a referenciát a nullhelyzetben. Ezután kipróbálhatod a mozgásokat Virtuális módban, majd Fizikaiban.';
    btn('Újrakezdés',()=>wzGo(0),'');btn('Bezár',()=>{WZ.s=0;wizRender();$('#wiz').open=false},'pri');break;
  }
}
$('#wiz').addEventListener('toggle',()=>{if($('#wiz').open)wizRender()});
/* ---- mód ---- */
function setMode(v){virt=v;$('#mvirt').classList.toggle('act',v);$('#mphys').classList.toggle('act',!v);
  $('#arm').hidden=v;$('#ref').hidden=v;$('#refchip').hidden=v;$('#sync').hidden=!v;
  $('#modehint').textContent=v?'Virtuális: a kar nem mozog, a felület szimulál. Mozgatás előtt kapcsolj Fizikai módba.':'Fizikai: a motorok mozognak, de csak referenciafelvétel és mozgásengedély (ARM) után. A vészleállító legyen kéznél.'}
$('#mvirt').onclick=()=>send('mode virtual');
$('#mphys').onclick=()=>{if(confirm('Fizikai mód: a motorok mozoghatnak (ARM után). Folytatod?'))send('mode physical')};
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
    r.innerHTML='<span class="jn"></span><div><input type="range" step="0.1"><div class="lim"><span class="l0"></span><span class="l1"></span></div></div><span class="val">0.0°</span>';
    const jn=$('.jn',r);jn.appendChild(document.createTextNode('J'+(i+1)));jn.appendChild(el('small',NM[i]||'','nm'));
    $('.l0',r).textContent=a.min+'°';$('.l1',r).textContent=a.max+'°';
    const s=$('input',r),v=$('.val',r);s.min=a.min;s.max=a.max;s.value=ang[i]||0;
    s.oninput=()=>{drag=i;v.textContent=(+s.value).toFixed(1)+'°'};
    s.onchange=()=>{send(`move ${i+1} ${+s.value} ${gspeed()}`);drag=-1};
    box.appendChild(r);rows.push({s,v,min:+a.min,max:+a.max});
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
<div class="row"><button class="en">Engedélyez</button><button class="zero">Nulla</button><button class="learn">Tanítás</button></div>
<div class="row"><button class="jm">−</button><select class="step"><option>1</option><option selected>5</option><option>10</option><option>30</option></select><button class="jp">+</button><button class="stp">Állj</button></div>
<details><summary class="mut">Beállítások</summary><div class="g">
<span class="mut">Áttétel</span><input class="g1" type="number" step="0.001">
<span class="mut">Irány fordítva</span><input class="inv" type="checkbox">
<span class="mut">Min (°)</span><input class="mn" type="number" step="0.1">
<span class="mut">Max (°)</span><input class="mx" type="number" step="0.1">
<span class="mut">Max fordulat (motor, ford/perc)</span><input class="rp" type="number">
<span class="mut">Gyorsulás (0-255)</span><input class="ac" type="number"></div>
<div class="row"><button class="apply" hidden>Tanított határ (3° ráhagyás)</button><button class="save pri">Mentés</button></div></details>`;
    box.appendChild(d);
    const q=s=>$(s,d),c={d,dot:q('.dot'),st:q('.st'),a:q('.a'),lr:q('.lr'),en:q('.en'),learn:q('.learn'),step:q('.step'),
      g:q('.g1'),inv:q('.inv'),mn:q('.mn'),mx:q('.mx'),rp:q('.rp'),ac:q('.ac'),apply:q('.apply'),enOn:false,learning:false};
    c.en.onclick=()=>send(`en ${j} ${c.enOn?0:1}`);
    q('.zero').onclick=()=>{if(confirm(`J${j}: a jelenlegi helyzet legyen a 0°?`))send(`zero ${j}`)};
    c.learn.onclick=()=>send(`learn ${j} ${c.learning?0:1}`);
    const hm=holdBtn(q('.jm'),()=>`jogv ${j} -1 ${gspeed()}`,()=>`jogv ${j} 0`),hp=holdBtn(q('.jp'),()=>`jogv ${j} 1 ${gspeed()}`,()=>`jogv ${j} 0`);
    q('.jm').onclick=()=>{if(!hm())send(`jog ${j} ${-c.step.value} ${gspeed()}`)};
    q('.jp').onclick=()=>{if(!hp())send(`jog ${j} ${+c.step.value} ${gspeed()}`)};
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
  const b=$('#arm');b.textContent='Mozgásengedély (ARM): '+(armed?'be':'ki');b.className=armed?'on':'';
  $('#seqinfo').textContent=m.seq&&m.seq.n>0?`· szekvencia: ${m.seq.i}/${m.seq.n}`:'';
  let on=0,rf=0;
  WZ.ax=m.axes;
  m.axes.forEach((a,i)=>{
    ang[i]=virt?a.v:a.d;if(a.on)on++;if(a.on&&a.rf)rf++;
    const r=rows[i];if(r&&drag!==i){r.s.value=ang[i];r.v.textContent=ang[i].toFixed(1)+'°'}
    if(r){const dm=Math.min(ang[i]-r.min,r.max-ang[i]);r.v.className='val'+(dm<=0.5?' lim2':dm<=3?' near':'')}
    const c=cards[i];if(!c)return;
    c.dot.className='dot'+(a.on?' on':'');c.a.textContent=a.d.toFixed(2);
    c.st.textContent=a.on?(SN[a.s]||a.s)+(a.en?'':' · letiltva')+(a.rf||virt?'':' · nincs ref.'):'nem elérhető';
    c.enOn=!!a.en;c.en.textContent=a.en?'Letilt':'Engedélyez';c.en.className='en'+(a.en?' on':'');
    c.learning=m.learn.id===a.id;c.learn.className='learn'+(c.learning?' on':'');
    c.learn.textContent=c.learning?'Tanítás vége':'Tanítás';
    if(c.learning)c.lr.textContent=`tanítás: min ${m.learn.min.toFixed(1)}° max ${m.learn.max.toFixed(1)}°`;
  });
  if(m.gr)onGrip(m.gr);
  if(m.tcp)setTcp(m.tcp);drawArm();
  $('#robot').textContent=`Robot: ${on}/${m.axes.length} elérhető`;$('#robot').className='pill'+(on?' ok':' bad');
  if($('#wiz').open)wizRender();
  const rc=$('#refchip');rc.textContent=`Referencia: ${rf}/${on}`;rc.className='pill'+(on&&rf===on?' ok':' bad');
}
function onLearned(m){learned[m.id]=m;if($('#wiz').open)wizRender();const c=cards[m.id-1];if(!c)return;c.apply.hidden=false;
  c.lr.textContent=`tanított: ${m.min.toFixed(1)}° … ${m.max.toFixed(1)}° (alkalmazás a Beállításoknál)`}
function onNet(m){$('#net').textContent=`${m.mode} ${m.ip}`;$('#netinfo').textContent=`Mód: ${m.mode} · SSID: ${m.ssid} · IP: ${m.ip}`}
/* ---- mentett adatok (pozíciók, szekvenciák) ---- */
const posText=()=>positions.map(p=>`${p.name}|${p.folder}|${p.a.map(x=>x.toFixed(2)).join(',')}${p.g!=null?','+p.g:''}`).join('\n');
const seqText=()=>seqs.map(s=>`${s.name}|${s.steps.map(t=>`${t.pos}:${t.dps}:${t.pause}${t.blend>0?':'+t.blend:''}`).join(';')}`).join('\n');
function parsePos(t){return t.split('\n').filter(l=>l.trim()).map(l=>{const [n,f,a]=l.trim().split('|');const v=(a||'').split(',').map(Number),nj=cfg.length||6;return{name:n,folder:f||'',a:v.slice(0,nj),g:v.length>nj?v[nj]:null}})}
function parseSeq(t){return t.split('\n').filter(l=>l.trim()).map(l=>{const [n,st]=l.trim().split('|');
  return{name:n,steps:(st||'').split(';').filter(Boolean).map(x=>{const [p,d,w,b]=x.split(':');return{pos:p,dps:+d,pause:+w,blend:+b||0}})}})}
async function loadData(){
  try{positions=parsePos(await(await fetch('/data/positions')).text());seqs=parseSeq(await(await fetch('/data/sequences')).text());renderPos();renderSeq()}
  catch(e){log('Mentett adatok betöltése sikertelen')}
}
async function saveData(k){
  try{const r=await fetch('/data/'+k,{method:'POST',body:k==='positions'?posText():seqText()});if(!r.ok)log('Mentési hiba: '+await r.text())}
  catch(e){log('Mentési hiba')}
}
function movePos(i,dir){
  const f=positions[i].folder;let j=i+dir;
  while(j>=0&&j<positions.length&&positions[j].folder!==f)j+=dir;
  if(j<0||j>=positions.length)return;
  [positions[i],positions[j]]=[positions[j],positions[i]];saveData('positions');renderPos();if(editing)renderEd();
}
function renamePos(i){
  const p=positions[i],n=clean(prompt('Új név a pozíciónak:',p.name)||'');
  if(!n||n===p.name)return;
  if(positions.some(q=>q.name===n)){alert('Már van ilyen nevű pozíció.');return}
  const old=p.name;p.name=n;
  seqs.forEach(s=>s.steps.forEach(t=>{if(t.pos===old)t.pos=n}));
  if(editing)editing.steps.forEach(t=>{if(t.pos===old)t.pos=n});
  saveData('positions');saveData('sequences');renderPos();renderSeq();if(editing)renderEd();
}
function folderPos(i){
  const p=positions[i],f=prompt('Mappa neve (üresen: nincs mappa):',p.folder);
  if(f===null)return;p.folder=clean(f);saveData('positions');renderPos();
}
function updatePos(i){
  const p=positions[i];
  if(ang.length!==p.a.length){alert('Még nincs szögadat.');return}
  if(!confirm('Felülírod a(z) '+p.name+' pozíciót a kar jelenlegi állásával?'))return;
  p.a=ang.map(x=>+x.toFixed(2));if($('#pgrip').checked&&grNow!=null)p.g=grNow;
  saveData('positions');renderPos();
}
function renderPos(){
  const box=$('#plist'),dl=$('#folders');box.innerHTML='';dl.innerHTML='';
  const groups={};positions.forEach((p,i)=>{(groups[p.folder]=groups[p.folder]||[]).push(i)});
  Object.keys(groups).forEach(f=>{
    box.appendChild(el('div',f||'(mappa nélkül)','mut fh'));
    if(f){const o=document.createElement('option');o.value=f;dl.appendChild(o)}
    groups[f].forEach(i=>{const p=positions[i],r=el('div',null,'prow');
      r.appendChild(el('span',p.name,'pn'));r.appendChild(el('span',p.a.map(x=>x.toFixed(0)).join('  ')+(p.g!=null?'  ·  markoló '+p.g+'%':''),'mut pa'));
      const g=el('button','Go','pri sm');g.onclick=()=>{send(`movej ${p.a.join(' ')} ${gspeed()}`);if(p.g!=null)grSend(p.g)};
      const up=el('button','↑','sm up');up.title='Feljebb';up.onclick=()=>movePos(i,-1);
      const dn=el('button','↓','sm dn');dn.title='Lejjebb';dn.onclick=()=>movePos(i,1);
      const rn=el('button','Átnevez','sm rn');rn.onclick=()=>renamePos(i);
      const fo=el('button','Mappa','sm fo');fo.onclick=()=>folderPos(i);
      const up2=el('button','Frissít','sm upd');up2.title='Felülírás a jelenlegi állással';up2.onclick=()=>updatePos(i);
      const d=el('button','Töröl','sm');d.onclick=()=>{if(confirm('Törlöd: '+p.name+'?')){positions.splice(i,1);saveData('positions');renderPos();if(editing)renderEd()}};
      r.append(g,up,dn,rn,fo,up2,d);box.appendChild(r)});
  });
  if(!positions.length)box.appendChild(el('div','Még nincs mentett pozíció. Állítsd be a kart, és mentsd el.','mut'));
}
$('#psave').onclick=()=>{
  const n=clean($('#pname').value);if(!n){alert('Adj nevet a pozíciónak.');return}
  if(!cfg.length||ang.length!==cfg.length){alert('Még nincs szögadat.');return}
  const p={name:n,folder:clean($('#pfolder').value),a:ang.map(x=>+x.toFixed(2)),g:$('#pgrip').checked&&grNow!=null?grNow:null};
  const i=positions.findIndex(q=>q.name===n);if(i>=0)positions[i]=p;else positions.push(p);
  saveData('positions');renderPos();$('#pname').value='';
};
/* ---- szekvenciák ---- */
function renderSeq(){
  const box=$('#slist');box.innerHTML='';
  seqs.forEach((s,i)=>{const r=el('div',null,'prow');
    r.appendChild(el('span',s.name,'pn'));r.appendChild(el('span',s.steps.length+' lépés','mut pa'));
    const run=el('button','Futtat','pri sm');run.onclick=()=>send('seq run '+s.name);
    const lp=el('button','Ismétel','sm');lp.onclick=()=>send('seq loop '+s.name);
    const up=el('button','↑','sm sup');up.title='Feljebb';up.onclick=()=>{if(i>0){[seqs[i-1],seqs[i]]=[seqs[i],seqs[i-1]];saveData('sequences');renderSeq()}};
    const dn=el('button','↓','sm sdn');dn.title='Lejjebb';dn.onclick=()=>{if(i<seqs.length-1){[seqs[i+1],seqs[i]]=[seqs[i],seqs[i+1]];saveData('sequences');renderSeq()}};
    const ed=el('button','Szerkeszt / átnevez','sm');ed.onclick=()=>openEd(i);
    const de=el('button','Töröl','sm');de.onclick=()=>{if(confirm('Törlöd: '+s.name+'?')){seqs.splice(i,1);saveData('sequences');renderSeq()}};
    r.append(run,lp,up,dn,ed,de);box.appendChild(r)});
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
    const x=el('button','✕','sm');x.title='Lépés törlése';x.onclick=()=>{editing.steps.splice(k,1);renderEd()};
    const u=el('button','↑','sm stu');u.title='Feljebb';u.onclick=()=>{if(k>0){[editing.steps[k-1],editing.steps[k]]=[editing.steps[k],editing.steps[k-1]];renderEd()}};
    const dn=el('button','↓','sm std');dn.title='Lejjebb';dn.onclick=()=>{if(k<editing.steps.length-1){[editing.steps[k+1],editing.steps[k]]=[editing.steps[k],editing.steps[k+1]];renderEd()}};
    const cp=el('button','⧉','sm stc');cp.title='Lépés másolása';cp.onclick=()=>{if(editing.steps.length<16){editing.steps.splice(k+1,0,{...st});renderEd()}};
    const grp=(...c)=>{const s=el('span',null,'nw');s.append(...c);return s};
    r.append(sel,grp(numIn(st.dps,v=>st.dps=v,1,360),el('span','°/s','mut')),grp(numIn(st.pause,v=>st.pause=v,0,60000),el('span','ms','mut')),grp((()=>{const b=numIn(st.blend||0,v=>st.blend=v,0,90);b.className='blend';b.title='Simítás (°): a következő lépés ennyi fokra a céltól már elindul. 0 = pontos megállás. Csak sima (S-görbe) módban, 0 szünettel.';return b})(),el('span','° simítás','mut')),u,dn,cp,x);
    box.appendChild(r);
  });
}
$('#sname').oninput=()=>{if(editing)editing.name=$('#sname').value};
$('#snew').onclick=()=>openEd(-1);
$('#scancel').onclick=()=>{editing=null;$('#sed').hidden=true};
$('#sadd').onclick=()=>{
  if(!editing)return;if(!positions.length){alert('Előbb ments el pozíciókat.');return}
  if(editing.steps.length>=16){alert('Legfeljebb 16 lépés.');return}
  editing.steps.push({pos:positions[0].name,dps:gspeed(),pause:500,blend:0});renderEd();
};
$('#ssave').onclick=()=>{
  if(!editing)return;const n=clean($('#sname').value);
  if(!n){alert('Adj nevet a szekvenciának.');return}
  if(!editing.steps.length){alert('Legalább egy lépés kell.');return}
  for(const t of editing.steps){if(!positions.some(p=>p.name===t.pos)){alert('Ismeretlen pozíció: '+t.pos);return}
    if(!(t.dps>=1&&t.dps<=360)||!(t.pause>=0&&t.pause<=60000)||!(!t.blend||(t.blend>=0&&t.blend<=90))){alert('Érvénytelen sebesség, szünet vagy simítás.');return}}
  const s={name:n,steps:editing.steps.map(t=>({pos:t.pos,dps:t.dps,pause:Math.round(t.pause),blend:t.blend>0?Math.round(t.blend*10)/10:0}))};
  const i=seqs.findIndex(q=>q.name===n);
  if(editing.idx>=0&&seqs[editing.idx]&&seqs[editing.idx].name!==n){  /* átnevezés: ugyanazon a helyen marad */
    if(i>=0){alert('Már van ilyen nevű szekvencia.');return}
    seqs[editing.idx]=s;
  }else if(i>=0)seqs[i]=s;else seqs.push(s);
  saveData('sequences');renderSeq();editing=null;$('#sed').hidden=true;
};
$('#sstop').onclick=()=>send('seq stop');
/* ---- WiFi, firmware ---- */
$('#wsave').onclick=()=>{const s=$('#ssid').value.trim();if(!s)return;send(`wifi ${s}|${$('#wpass').value}`)};
/* ---- markoló ---- */
const GF={1:'mozog',2:'tárgy megfogva',4:'TÚLÁRAM',8:'elengedve',16:'nincs áramérzékelő'};
let grNow=null;
function onGrip(g){
  const pv=(g.on||g.sim)?g.p:null;if(pv!==grVis){grVis=pv;if(typeof drawArm==='function'&&kin)drawArm()}
  grNow=(g.on||g.sim)?g.t:null;
  const ch=$('#grchip');ch.textContent='Markoló: '+(g.on?'elérhető':'nem elérhető');ch.className='pill'+(g.on?' ok':' bad');
  const st=$('#grst');
  if(!g.on&&!g.sim){st.textContent='nem elérhető';st.className='pill bad';$('#grma').textContent='';return}
  const t=[1,2,4,8,16].filter(b=>g.f&b).map(b=>GF[b]);
  st.textContent=(t.length?t.join(', '):'nyugalom')+' · '+g.p+'%'+(g.sim?' · szimuláció'+(g.on?'':' (a valódi nem elérhető)'):'');
  st.className='pill'+((g.f&4)?' bad':(g.f&2)?' ok':'');
  $('#grma').textContent=g.sim?'':g.ma+' mA';
  if(document.activeElement!==$('#grp')){$('#grp').value=g.t;$('#grv').textContent=g.t+'%'}
}
const grSend=v=>send(`grip ${v} ${Math.max(1,Math.min(255,+$('#grsp').value||80))} ${Math.max(1,Math.min(3000,+$('#grlim').value||450))}`);
$('#grp').oninput=()=>{$('#grv').textContent=$('#grp').value+'%'};
$('#grp').onchange=()=>grSend($('#grp').value);
$('#gropen').onclick=()=>{$('#grp').value=100;$('#grv').textContent='100%';grSend(100)};
$('#grclose').onclick=()=>{$('#grp').value=0;$('#grv').textContent='0%';grSend(0)};
$('#grstop').onclick=()=>send('grip stop');
$('#grrel').onclick=()=>send('grip release');
$('#grcfg').onclick=()=>{const a=+$('#grus0').value,b=+$('#grus1').value;
  if(!(a>=500&&a<=2500&&b>=500&&b<=2500)){alert('A végállás 500-2500 µs között legyen.');return}send(`gripcfg ${a} ${b}`)};
/* ---- derékszögű mozgás ---- */
let lastTcp=null;
const lspeed=()=>Math.min(500,Math.max(1,+$('#lsp').value||50));
function jogl(ax,sg){const rot=ax[0]==='r';send(`jogl ${ax} ${sg*(+(rot?$('#lrstep'):$('#lstep')).value)} ${lspeed()}`)}
(function(){
  const jg=$('#jogg');
  [['x','X'],['y','Y'],['z','Z'],['rx','RX'],['ry','RY'],['rz','RZ']].forEach(([a,n])=>[-1,1].forEach(sg=>{
    const b=el('button',n+(sg<0?'−':'+'));b.id='j_'+a+(sg<0?'m':'p');const h=holdBtn(b,()=>`jogvl ${a} ${sg} ${lspeed()}`,()=>`jogvl ${a} 0`);b.onclick=()=>{if(!h())jogl(a,sg)};jg.appendChild(b)}));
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
/* a lenyíló és szám mezők a választás/Enter után elengedik a fókuszt, hogy a billentyűk tovább működjenek */
document.querySelectorAll('select').forEach(s=>s.addEventListener('change',()=>s.blur()));
document.querySelectorAll('input[type=number]').forEach(i=>i.addEventListener('keydown',e=>{if(e.key==='Enter')i.blur()}));
const JK={w:['y',1],s:['y',-1],a:['x',-1],d:['x',1],e:['z',1],q:['z',-1],r:['rz',1],f:['rz',-1]};
document.addEventListener('keydown',e=>{
  if(e.key==='Escape'){send('estop');return}
  const t=e.target;if(t&&(t.tagName==='TEXTAREA'||(t.tagName==='INPUT'&&/^(text|number|password|search|email|url|tel)$/.test(t.type))))return;
  if(e.repeat||e.ctrlKey||e.metaKey||e.altKey||!$('#lkeys').checked)return;
  const key=(e.key||'').toLowerCase(),k=JK[key];if(!k)return;e.preventDefault();
  if(keyHold[key])return;
  const st=keyHold[key]={iv:null,tm:setTimeout(()=>{st.tm=null;send(`jogvl ${k[0]} ${k[1]} ${lspeed()}`);st.iv=setInterval(()=>send(`jogvl ${k[0]} ${k[1]} ${lspeed()}`),100)},HOLD_MS)};
});
const keyHold={};
function keyEnd(key,tap){
  const st=keyHold[key];if(!st)return;delete keyHold[key];
  const k=JK[key];
  if(st.tm){clearTimeout(st.tm);if(tap)jogl(k[0],k[1])}   /* koppintás: lépés */
  if(st.iv){clearInterval(st.iv);send(`jogvl ${k[0]} 0`)}   /* elengedés: lassú megállás */
}
document.addEventListener('keyup',e=>keyEnd((e.key||'').toLowerCase(),true));
window.addEventListener('blur',()=>Object.keys(keyHold).forEach(k=>keyEnd(k,false)));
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
fit();loadMesh(false);
$('#smooth').checked=smoothSaved;
$('#smooth').onchange=()=>{const v=$('#smooth').checked;try{localStorage.setItem('smooth',v?'1':'0')}catch(e){}send('smooth '+(v?1:0))};
</script></body></html>)HTML";
