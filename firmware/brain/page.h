#pragma once
// Az ESP32 által kiszolgált weboldal (egyetlen fájl). Szerkesztés: firmware/brain/page.h, majd fordítás.
static const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="hu"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Armold vezérlő</title>
<style>
:root{--bg:#10141a;--card:#1a212b;--line:#2b3440;--tx:#e6edf3;--mut:#8b98a8;--ok:#2ea043;--warn:#d29922;--bad:#f85149;--acc:#388bfd}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--tx);font:15px system-ui,sans-serif}
header{position:sticky;top:0;z-index:5;background:#0d1117;border-bottom:1px solid var(--line);padding:8px 12px;display:flex;gap:8px;flex-wrap:wrap;align-items:center}
h1{font-size:17px;margin:0 8px 0 0}
main{padding:12px;display:grid;gap:12px;grid-template-columns:repeat(auto-fit,minmax(310px,1fr))}
.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:12px}
.card h2{margin:0 0 8px;font-size:15px;display:flex;align-items:center;gap:8px}
.dot{width:10px;height:10px;border-radius:50%;background:var(--bad);display:inline-block}
.dot.on{background:var(--ok)}
.deg{font-size:34px;font-weight:600;font-variant-numeric:tabular-nums}
.deg small{font-size:16px;color:var(--mut);font-weight:400}
.mut{color:var(--mut);font-size:13px}
.row{display:flex;gap:6px;flex-wrap:wrap;align-items:center;margin:6px 0}
button{background:#263040;color:var(--tx);border:1px solid var(--line);border-radius:7px;padding:8px 11px;font:inherit;cursor:pointer}
button:hover{background:#2f3b50}
button.pri{background:var(--acc);border-color:var(--acc)}
button.on{background:var(--ok);border-color:var(--ok)}
button.bad{background:var(--bad);border-color:var(--bad);font-weight:700}
button:disabled{opacity:.45;cursor:default}
input,select{background:#0d1117;color:var(--tx);border:1px solid var(--line);border-radius:6px;padding:7px;font:inherit;width:82px}
input.w{width:150px}
details{margin-top:8px}summary{cursor:pointer;color:var(--mut)}
.grid{display:grid;grid-template-columns:auto 1fr;gap:5px 8px;align-items:center;margin-top:6px}
#log{height:170px;overflow:auto;background:#0d1117;border:1px solid var(--line);border-radius:6px;padding:6px;font:12px ui-monospace,monospace;white-space:pre-wrap}
.pill{padding:3px 9px;border-radius:12px;background:#263040;font-size:13px}
.pill.ok{background:var(--ok)}.pill.bad{background:var(--bad)}
progress{width:100%}
</style></head><body>
<header>
<h1>Armold</h1>
<span id="conn" class="pill bad">nincs kapcsolat</span>
<button id="arm" title="Mozgás engedélyezése">ARM: ki</button>
<button id="estopb" class="bad" title="Esc">VÉSZSTOP</button>
<button id="stopall">Stop (lassú)</button>
<button id="enall">Mind enable</button>
<button id="disall">Mind disable</button>
<span id="net" class="mut"></span>
</header>
<main id="joints"></main>
<main>
<div class="card"><h2>Napló</h2><div id="log"></div></div>
<div class="card"><h2>WiFi</h2>
<div class="mut" id="netinfo"></div>
<div class="row"><input id="ssid" class="w" placeholder="SSID"><input id="wpass" class="w" type="password" placeholder="WPA2 jelszó"></div>
<div class="row"><button id="wsave">Mentés és újraindítás</button></div>
<div class="mut">Üres jelszó = nyílt hálózat. Ha a hálózat nem érhető el, a kar saját hotspotot indít (Armold-Robot).</div></div>
<div class="card"><h2>Firmware frissítés</h2>
<div class="row"><input type="file" id="fw" accept=".bin"><button id="fwgo">Feltöltés</button></div>
<progress id="fwp" value="0" max="100" hidden></progress><div class="mut" id="fwmsg">A fordított <b>brain.ino.bin</b> fájlt válaszd (GitHub Actions letöltés).</div></div>
</main>
<script>
const $=(s,r=document)=>r.querySelector(s);
const SN={0:'hiba',1:'áll',2:'gyorsul',3:'lassul',4:'teljes seb.',5:'homing',6:'kalibráció'};
let ws,armed=false,cards=[],cfg=[],learned={};
function send(t){if(ws&&ws.readyState===1)ws.send(t)}
function log(m){const l=$('#log');l.textContent+=m+'\n';if(l.textContent.length>6000)l.textContent=l.textContent.slice(-4000);l.scrollTop=l.scrollHeight}
function setConn(ok){const c=$('#conn');c.textContent=ok?'kapcsolódva':'nincs kapcsolat';c.className='pill '+(ok?'ok':'bad')}
function connect(){
  ws=new WebSocket('ws://'+location.host+'/ws');
  ws.onopen=()=>{setConn(true);send('cfg?');send('wifi?')};
  ws.onclose=()=>{setConn(false);setTimeout(connect,1000)};
  ws.onmessage=e=>{let m;try{m=JSON.parse(e.data)}catch(x){return}handle(m)};
}
function handle(m){
  if(m.t==='st')onStatus(m);else if(m.t==='cfg')onCfg(m);else if(m.t==='log')log(m.m);
  else if(m.t==='learned')onLearned(m);else if(m.t==='net')onNet(m);
}
function build(n){
  const box=$('#joints');box.innerHTML='';cards=[];
  for(let i=0;i<n;i++){
    const j=i+1,d=document.createElement('div');d.className='card';
    d.innerHTML=`<h2><span class="dot"></span>J${j} <span class="mut st">-</span></h2>
<div class="deg"><span class="a">0.00</span><small>°</small></div>
<div class="mut lr"></div>
<div class="row"><button class="en">Enable</button><button class="zero">Nulla</button><button class="learn">Tanítás</button></div>
<div class="row"><input class="tg" type="number" step="1" value="0"><button class="mv pri">Mozgás</button><span class="mut">sebesség</span><input class="sp" type="number" min="1" max="360" value="20"><span class="mut">°/s</span></div>
<div class="row"><button class="jm">−</button><select class="step"><option>1</option><option selected>5</option><option>10</option><option>30</option></select><button class="jp">+</button><button class="stp">Stop</button></div>
<details><summary>Beállítások</summary><div class="grid">
<span class="mut">Áttétel</span><input class="g" type="number" step="0.001">
<span class="mut">Irány fordítva</span><input class="inv" type="checkbox" style="width:auto">
<span class="mut">Min (°)</span><input class="mn" type="number" step="0.1">
<span class="mut">Max (°)</span><input class="mx" type="number" step="0.1">
<span class="mut">Max RPM (motor)</span><input class="rp" type="number">
<span class="mut">Gyorsulás (0-255)</span><input class="ac" type="number"></div>
<div class="row"><button class="apply" hidden>Tanított határ (3° ráhagyás)</button><button class="save pri">Mentés</button></div></details>`;
    box.appendChild(d);
    const q=s=>$(s,d),c={d,dot:q('.dot'),st:q('.st'),a:q('.a'),lr:q('.lr'),en:q('.en'),learn:q('.learn'),
      tg:q('.tg'),sp:q('.sp'),step:q('.step'),g:q('.g'),inv:q('.inv'),mn:q('.mn'),mx:q('.mx'),rp:q('.rp'),ac:q('.ac'),apply:q('.apply'),enOn:false,learning:false};
    c.en.onclick=()=>send(`en ${j} ${c.enOn?0:1}`);
    q('.zero').onclick=()=>{if(confirm(`J${j}: a jelenlegi helyzet legyen a 0°?`))send(`zero ${j}`)};
    c.learn.onclick=()=>send(`learn ${j} ${c.learning?0:1}`);
    q('.mv').onclick=()=>send(`move ${j} ${+c.tg.value} ${+c.sp.value||20}`);
    q('.jm').onclick=()=>send(`jog ${j} ${-c.step.value} ${+c.sp.value||20}`);
    q('.jp').onclick=()=>send(`jog ${j} ${+c.step.value} ${+c.sp.value||20}`);
    q('.stp').onclick=()=>send(`stop ${j}`);
    c.apply.onclick=()=>{const L=learned[j];if(!L)return;c.mn.value=(L.min+3).toFixed(1);c.mx.value=(L.max-3).toFixed(1);d.querySelector('details').open=true};
    q('.save').onclick=()=>send(`cfg ${j} ${+c.g.value} ${c.inv.checked?1:0} ${+c.mn.value} ${+c.mx.value} ${parseInt(c.rp.value)} ${parseInt(c.ac.value)}`);
    cards.push(c);
  }
}
function onCfg(m){
  cfg=m.axes;if(cards.length!==cfg.length)build(cfg.length);
  cfg.forEach((a,i)=>{const c=cards[i];c.g.value=a.gear;c.inv.checked=!!a.inv;c.mn.value=a.min;c.mx.value=a.max;c.rp.value=a.rpm;c.ac.value=a.acc;
    c.lr.textContent=`határok: ${a.min}° … ${a.max}°`});
}
function onStatus(m){
  armed=!!m.armed;const b=$('#arm');b.textContent='ARM: '+(armed?'be':'ki');b.className=armed?'on':'';
  m.axes.forEach((a,i)=>{const c=cards[i];if(!c)return;
    c.dot.className='dot'+(a.on?' on':'');c.a.textContent=a.d.toFixed(2);
    c.st.textContent=a.on?(SN[a.s]||a.s)+(a.en?'':' · letiltva'):'offline';
    c.enOn=!!a.en;c.en.textContent=a.en?'Disable':'Enable';c.en.className='en'+(a.en?' on':'');
    c.learning=m.learn.id===a.id;c.learn.className='learn'+(c.learning?' on':'');
    c.learn.textContent=c.learning?'Tanítás vége':'Tanítás';
    if(c.learning)c.lr.textContent=`tanítás: min ${m.learn.min.toFixed(1)}° max ${m.learn.max.toFixed(1)}°`;
  });
}
function onLearned(m){learned[m.id]=m;const c=cards[m.id-1];if(!c)return;c.apply.hidden=false;
  c.lr.textContent=`tanított: ${m.min.toFixed(1)}° … ${m.max.toFixed(1)}° (alkalmazás a Beállításoknál)`}
function onNet(m){$('#net').textContent=`${m.mode} ${m.ip}`;$('#netinfo').textContent=`Mód: ${m.mode} · SSID: ${m.ssid} · IP: ${m.ip}`}
$('#arm').onclick=()=>send('arm '+(armed?0:1));
$('#estopb').onclick=()=>send('estop');
$('#stopall').onclick=()=>send('stop all');
$('#enall').onclick=()=>send('en all 1');
$('#disall').onclick=()=>{if(confirm('Minden tengely elengedése? A kar leeshet!'))send('en all 0')};
$('#wsave').onclick=()=>{const s=$('#ssid').value.trim();if(!s)return;send(`wifi ${s}|${$('#wpass').value}`)};
document.addEventListener('keydown',e=>{if(e.key==='Escape')send('estop')});
$('#fwgo').onclick=()=>{
  const f=$('#fw').files[0];if(!f)return;if(!confirm('Firmware feltöltése? A kar leáll és újraindul.'))return;
  const x=new XMLHttpRequest(),p=$('#fwp');p.hidden=false;
  x.upload.onprogress=e=>{p.value=100*e.loaded/e.total};
  x.onload=()=>{$('#fwmsg').textContent=x.status===200?'Kész, újraindul. Frissítsd az oldalt pár másodperc múlva.':'Hiba: '+x.responseText};
  x.onerror=()=>{$('#fwmsg').textContent='Hálózati hiba'};
  x.open('POST','/update');x.send(f);
};
setInterval(()=>send('ping'),200);
connect();
</script></body></html>)HTML";
