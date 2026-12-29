const {JSDOM}=require('jsdom');const fs=require('fs');const assert=require('assert');
const src=fs.readFileSync(__dirname+'/../../firmware/brain/page.h','utf8');
const html=src.slice(src.indexOf('R"HTML(')+7,src.lastIndexOf(')HTML"'));
const sent=[],calls=[],alerts=[],prompts=[];let sock;
const store={positions:'Home|Alap|0.00,0.00,0.00,0.00,0.00,0.00\n',sequences:'Regi|Home:20:500\n'};
class WS{constructor(u){sock=this;this.url=u;this.readyState=1;setTimeout(()=>this.onopen&&this.onopen(),0)}send(t){sent.push(t)}close(){}}
const draws={lines:0,moves:0,arcs:0};
const fakeCtx=new Proxy({},{get:(t,k)=>k==='lineTo'?()=>draws.lines++:k==='moveTo'?()=>draws.moves++:k==='arc'?()=>draws.arcs++:()=>{} ,set:()=>true});
const dom=new JSDOM(html,{runScripts:'dangerously',url:'http://armold.local/',pretendToBeVisual:true,
  beforeParse(w){w.HTMLCanvasElement.prototype.getContext=()=>fakeCtx;w.WebSocket=WS;w.confirm=()=>true;w.prompt=m=>prompts.shift();w.alert=m=>alerts.push(m);
    w.fetch=async(u,o)=>{const k=u.replace('/data/','');calls.push({u,o});
      if(o&&o.method==='POST'){store[k]=o.body;return{ok:true,text:async()=>'OK'}}
      return{ok:true,text:async()=>store[k]||''}}}});
const w=dom.window,d=w.document;
const feed=o=>sock.onmessage({data:JSON.stringify(o)});
const click=s=>d.querySelector(s).click();
const tick=()=>new Promise(r=>setTimeout(r,10));
const axes=(f)=>[1,2,3,4,5,6].map(i=>f(i));
const st=(mode,armed,fn,extra={})=>({t:'st',mode,armed,cl:1,seq:{i:0,n:0},learn:{id:0,min:0,max:0},tcp:[0,24.7,605,-90,0,0],axes:axes(fn).map(a=>({rf:1,...a})),...extra});
(async()=>{
  await tick();
  assert.strictEqual(sock.url,'ws://armold.local/ws');
  assert(sent.includes('cfg?')&&sent.includes('wifi?'),'handshake');
  assert(calls.some(c=>c.u==='/data/positions')&&calls.some(c=>c.u==='/data/sequences'),'adatok betoltese');
  await tick();
  // betöltött adatok megjelennek
  assert(d.querySelector('#plist').textContent.includes('Home'));
  assert(d.querySelector('#slist').textContent.includes('Regi'));
  assert(d.querySelector('#meshcard')&&d.querySelector('#meshup')&&d.querySelector('#gl').hidden,'3D modell kartya, GL rejtve hálo nélkül');

  feed({t:'cfg',axes:axes(i=>({id:i,gear:26,inv:0,min:-90,max:90,rpm:130,acc:50}))});
  assert.strictEqual(d.querySelectorAll('#rows .jr').length,6);
  assert.strictEqual(d.querySelectorAll('#joints .sub').length,6);
  const r1=d.querySelectorAll('#rows .jr')[0];
  assert.strictEqual(r1.querySelector('input').min,'-90');assert.strictEqual(r1.querySelector('.nm').textContent,'Talp');

  // kinematika: a firmware kin üzenete alapján a JS előre kinematikája a mért pózokat adja
  const kinMsg=JSON.parse(fs.readFileSync(__dirname+'/../kin_expected.json','utf8'));
  feed(kinMsg);
  const M=[[[0,0,0,0,0,0],[0.0,24.7,605.0,-90.0,0.0,0.0]],[[45,0,0,0,0,0],[-17.5,17.5,605.0,-90.0,0.0,45.0]],[[0,45,0,0,0,0],[-335.9,24.7,465.9,-90.0,-45.0,0.0]],
    [[0,0,0,0,45,0],[-67.8,-3.4,605.0,-90.0,0.0,45.0]],[[30,-20,40,10,-30,50],[289.6,180.9,424.0,166.1,66.8,-95.5]],[[-45,30,-60,70,20,-40],[-174.9,201.7,125.4,97.2,21.0,118.7]]];
  M.forEach(([q,m])=>{const f=w.fkPose(q);assert(f,'fk');
    for(let i=0;i<3;i++)assert(Math.abs(f.tcp[i]-m[i])<0.15,`pos ${q} ${i}: ${f.tcp[i]} vs ${m[i]}`);
    for(let i=3;i<6;i++){const dd=((f.tcp[i]-m[i]+540)%360)-180;assert(Math.abs(dd)<0.1,`ang ${q} ${i}`)}
    assert.strictEqual(f.pts.length,7)});
  // virtuális mód: v értékek látszanak, ARM rejtett, Sync látszik
  feed(st(1,0,i=>({id:i,on:i===1?1:0,en:1,s:1,d:9.99,v:i===1?12.5:0})));
  assert(d.querySelector('#mvirt').classList.contains('act'));
  assert(d.querySelector('#arm').hidden && !d.querySelector('#sync').hidden&&d.querySelector('#ref').hidden&&d.querySelector('#refchip').hidden);
  assert.strictEqual(r1.querySelector('.val').textContent,'12.5°');
  assert.strictEqual(d.querySelector('#robot').textContent,'Robot: 1/6 elérhető');
  assert.deepStrictEqual([0,1,2,3,4,5].map(i=>d.querySelector('#t'+i).textContent),['+0.0','+24.7','+605.0','-90.0','+0.0','+0.0']);

  // markoló
  feed({...st(1,0,i=>({id:i,on:1,en:1,s:1,d:0,v:0})),gr:{on:1,p:30,t:0,ma:312,f:3}});
  assert(d.querySelector('#grst').textContent.includes('tárgy megfogva')&&d.querySelector('#grst').textContent.includes('30%')&&d.querySelector('#grma').textContent==='312 mA');
  assert.strictEqual(d.querySelector('#grp').value,'0');
  sent.length=0;d.querySelector('#grsp').value='60';d.querySelector('#grlim').value='500';click('#grclose');assert.strictEqual(sent.pop(),'grip 0 60 500');
  click('#gropen');assert.strictEqual(sent.pop(),'grip 100 60 500');
  d.querySelector('#grp').value='42';d.querySelector('#grp').dispatchEvent(new w.Event('change'));assert.strictEqual(sent.pop(),'grip 42 60 500');
  click('#grstop');assert.strictEqual(sent.pop(),'grip stop');click('#grrel');assert.strictEqual(sent.pop(),'grip release');
  d.querySelector('#grus0').value='1950';d.querySelector('#grus1').value='1050';click('#grcfg');assert.strictEqual(sent.pop(),'gripcfg 1950 1050');
  feed({...st(1,0,i=>({id:i,on:1,en:1,s:1,d:0,v:0})),gr:{on:0,p:0,t:0,ma:0,f:8}});
  assert.strictEqual(d.querySelector('#grst').textContent,'nem elérhető');
  feed({...st(1,0,i=>({id:i,on:1,en:1,s:1,d:0,v:0})),gr:{on:1,p:50,t:50,ma:20,f:4}});
  assert(d.querySelector('#grst').className.includes('bad')&&d.querySelector('#grst').textContent.includes('TÚLÁRAM'));
  feed({...st(1,0,i=>({id:i,on:1,en:1,s:1,d:0,v:0})),gr:{on:1,sim:1,p:70,t:70,ma:0,f:0}});
  assert.strictEqual(d.querySelector('#grchip').textContent,'Markoló: elérhető');assert(d.querySelector('#grchip').className.includes('ok'));
  assert(d.querySelector('#grst').textContent.includes('szimuláció')&&d.querySelector('#grst').textContent.includes('70%'));
  feed({...st(1,0,i=>({id:i,on:1,en:1,s:1,d:0,v:0})),gr:{on:0,sim:1,p:70,t:70,ma:0,f:0}});
  assert.strictEqual(d.querySelector('#grchip').textContent,'Markoló: nem elérhető');assert(d.querySelector('#grchip').className.includes('bad'));
  assert(d.querySelector('#grst').textContent.includes('a valódi nem elérhető'));
  // fizikai mód: d értékek, ARM látszik
  sent.length=0;click('#mphys');assert.strictEqual(sent.pop(),'mode physical');
  feed(st(0,0,i=>({id:i,on:1,en:1,s:1,d:i===1?9.99:0,v:50})));
  assert(d.querySelector('#mphys').classList.contains('act'));
  assert(!d.querySelector('#arm').hidden && d.querySelector('#sync').hidden);
  assert.strictEqual(r1.querySelector('.val').textContent,'10.0°');
  assert(!d.querySelector('#ref').hidden&&!d.querySelector('#refchip').hidden);
  assert.strictEqual(d.querySelector('#refchip').textContent,'Referencia: 6/6');
  click('#ref');assert.strictEqual(sent.pop(),'ref');
  feed(st(0,0,i=>({id:i,on:1,en:1,s:1,d:0,v:0,rf:i<=2?1:0})));
  assert.strictEqual(d.querySelector('#refchip').textContent,'Referencia: 2/6');
  assert(d.querySelector('#refchip').classList.contains('bad'));
  assert(d.querySelectorAll('#joints .sub')[2].querySelector('.st').textContent.includes('nincs ref'));
  assert(!d.querySelectorAll('#joints .sub')[0].querySelector('.st').textContent.includes('nincs ref'));
  feed(st(0,0,i=>({id:i,on:1,en:1,s:1,d:9.99,v:50})));
  click('#arm');assert.strictEqual(sent.pop(),'arm 1');
  feed(st(0,1,i=>({id:i,on:1,en:1,s:1,d:0,v:0})));
  assert.strictEqual(d.querySelector('#arm').textContent,'Mozgásengedély (ARM): be');
  click('#mvirt');assert.strictEqual(sent.pop(),'mode virtual');

  // csúszka: húzás közben nem írja felül az állapot, elengedéskor move megy
  const s2=d.querySelectorAll('#rows .jr')[1].querySelector('input');
  s2.value='15';s2.dispatchEvent(new w.Event('input'));
  feed(st(1,0,i=>({id:i,on:1,en:1,s:1,d:0,v:0})));
  assert.strictEqual(s2.value,'15');
  s2.dispatchEvent(new w.Event('change'));assert.strictEqual(sent.pop(),'move 2 15 20');
  feed(st(1,0,i=>({id:i,on:1,en:1,s:1,d:0,v:i===2?15:0})));
  assert.strictEqual(s2.value,'15');

  // home / sync / estop / sebesség
  d.querySelector('#gsp').value='35';
  click('#home');assert.strictEqual(sent.pop(),'home 35');
  click('#sync');assert.strictEqual(sent.pop(),'sync');
  click('#estop');assert.strictEqual(sent.pop(),'estop');
  d.querySelector('#gsp').value='20';

  // pozíció mentése
  feed(st(1,0,i=>({id:i,on:1,en:1,s:1,d:0,v:i===2?15:(i===1?-3.5:0)})));
  d.querySelector('#pname').value='Fel|veszem;';d.querySelector('#pfolder').value='Munka';
  calls.length=0;click('#psave');await tick();
  const post=calls.find(c=>c.o&&c.o.method==='POST'&&c.u==='/data/positions');
  assert(post,'pozicio POST');
  assert(post.o.body.includes('Fel veszem|Munka|-3.50,15.00,0.00,0.00,0.00,0.00'),post.o.body);
  assert(d.querySelector('#plist').textContent.includes('Fel veszem'));
  assert(d.querySelector('#plist').textContent.includes('Munka'));
  // Go
  const go=[...d.querySelectorAll('#plist .prow')].find(r=>r.textContent.includes('Fel veszem')).querySelector('button.pri');
  go.click();assert.strictEqual(sent.pop(),'movej -3.5 15 0 0 0 0 20');
  // nevet kérő riasztás
  d.querySelector('#pname').value='';click('#psave');assert(alerts.pop().includes('nevet'));

  // pozíció markolóval
  feed({...st(1,0,i=>({id:i,on:1,en:1,s:1,d:0,v:0})),gr:{on:1,p:60,t:0,ma:0,f:0}});
  d.querySelector('#pname').value='Fog';d.querySelector('#pgrip').checked=true;calls.length=0;click('#psave');await tick();
  const post2=calls.find(c=>c.o&&c.o.method==='POST'&&c.u==='/data/positions');
  assert(post2.o.body.includes('Fog|Munka|0.00,0.00,0.00,0.00,0.00,0.00,0'),post2.o.body);
  assert(d.querySelector('#plist').textContent.includes('markoló 0%'));
  const go2=[...d.querySelectorAll('#plist .prow')].find(r=>r.textContent.includes('Fog')).querySelector('button.pri');
  sent.length=0;go2.click();assert.strictEqual(sent.shift(),'movej 0 0 0 0 0 0 20');assert(sent.shift().startsWith('grip 0 '));
  d.querySelector('#pgrip').checked=false;

  // szekvencia szerkesztő
  click('#snew');
  d.querySelector('#sname').value='Korbe';d.querySelector('#sname').dispatchEvent(new w.Event('input'));
  click('#sadd');click('#sadd');
  const sels=d.querySelectorAll('#ssteps select');assert.strictEqual(sels.length,2);
  sels[1].value='Fel veszem';sels[1].dispatchEvent(new w.Event('change'));
  const ins=d.querySelectorAll('#ssteps input');
  ins[0].value='25';ins[0].dispatchEvent(new w.Event('change'));
  ins[2].value='12';ins[2].dispatchEvent(new w.Event('change'));
  ins[4].value='1200';ins[4].dispatchEvent(new w.Event('change'));
  calls.length=0;click('#ssave');await tick();
  const sp=calls.find(c=>c.o&&c.o.method==='POST'&&c.u==='/data/sequences');
  assert(sp&&sp.o.body.includes('Korbe|Home:25:500:12;Fel veszem:20:1200'),sp&&sp.o.body);
  assert(d.querySelector('#sed').hidden);
  const row=[...d.querySelectorAll('#slist .prow')].find(r=>r.textContent.includes('Korbe'));
  const b=row.querySelectorAll('button');
  b[0].click();assert.strictEqual(sent.pop(),'seq run Korbe');
  b[1].click();assert.strictEqual(sent.pop(),'seq loop Korbe');
  click('#sstop');assert.strictEqual(sent.pop(),'seq stop');
  feed(st(1,0,i=>({id:i,on:1,en:1,s:1,d:0,v:0}),{seq:{i:2,n:3}}));
  assert(d.querySelector('#seqinfo').textContent.includes('2/3'));

  // derékszögű mozgás: jog gombok, billentyűk, Move to position
  sent.length=0;
  click('#j_xp');assert.strictEqual(sent.pop(),'jogl x 5 50');
  click('#j_zm');assert.strictEqual(sent.pop(),'jogl z -5 50');
  click('#j_rzp');assert.strictEqual(sent.pop(),'jogl rz 5 50');
  d.querySelector('#lstep').value='25';d.querySelector('#lsp').value='80';
  click('#j_ym');assert.strictEqual(sent.pop(),'jogl y -25 80');
  const kev=(t,k,o={})=>{const e=new w.KeyboardEvent(t,{key:k,bubbles:true,cancelable:true,...o});d.body.dispatchEvent(e);return e};
  const key=(k,o={})=>{const e=kev('keydown',k,o);if(!o.repeat&&!o.ctrlKey)kev('keyup',k);return e};  /* koppintás: le + fel */
  key('w');assert.strictEqual(sent.pop(),'jogl y 25 80');
  key('A');assert.strictEqual(sent.pop(),'jogl x -25 80');
  key('e');assert.strictEqual(sent.pop(),'jogl z 25 80');
  key('q');assert.strictEqual(sent.pop(),'jogl z -25 80');
  key('r');assert.strictEqual(sent.pop(),'jogl rz 5 80');
  key('f');assert.strictEqual(sent.pop(),'jogl rz -5 80');
  const n0=sent.length;key('w',{repeat:true});key('w',{ctrlKey:true});assert.strictEqual(sent.length,n0,'ismetles / ctrl nem jogol');
  d.querySelector('#lkeys').checked=false;key('w');assert.strictEqual(sent.length,n0,'kikapcsolt billentyuk');
  d.querySelector('#lkeys').checked=true;
  const inp=d.querySelector('#lp0');inp.dispatchEvent(new w.KeyboardEvent('keydown',{key:'w',bubbles:true,cancelable:true}));
  assert.strictEqual(sent.length,n0,'beviteli mezoben a billentyu nem jogol');
  const sel=d.querySelector('#lstep');sel.dispatchEvent(new w.KeyboardEvent('keydown',{key:'d',bubbles:true,cancelable:true}));sel.dispatchEvent(new w.KeyboardEvent('keyup',{key:'d',bubbles:true,cancelable:true}));
  assert.strictEqual(sent.pop(),'jogl x 25 80','fokuszalt lenyilo mellett is jogol a billentyu');
  sel.focus();sel.dispatchEvent(new w.Event('change',{bubbles:true}));assert.notStrictEqual(d.activeElement,sel,'valasztas utan elengedi a fokuszt');
  key('Escape');assert.strictEqual(sent.pop(),'estop');
  // Move to position: ures mezok -> riasztas; Aktualis kitolti a TCP-t
  click('#lgo');assert(alerts.pop().includes('6'));
  click('#lcur');
  assert.deepStrictEqual([0,1,2,3,4,5].map(i=>d.querySelector('#lp'+i).value),['0.0','24.7','605.0','-90.0','0.0','0.0']);
  d.querySelector('#lp0').value='100';d.querySelector('#lp2').value='400.5';
  click('#lgo');assert.strictEqual(sent.pop(),'movel 100 24.7 400.5 -90 0 0 80');

  // üzembe helyezési kártyák
  const c1=d.querySelectorAll('#joints .sub')[0];
  c1.querySelector('.jp').click();assert.strictEqual(sent.pop(),'jog 1 5 20');
  c1.querySelector('.jm').click();assert.strictEqual(sent.pop(),'jog 1 -5 20');
  c1.querySelector('.en').click();assert.strictEqual(sent.pop(),'en 1 0');
  c1.querySelector('.zero').click();assert.strictEqual(sent.pop(),'zero 1');
  c1.querySelector('.learn').click();assert.strictEqual(sent.pop(),'learn 1 1');
  c1.querySelector('.save').click();assert.strictEqual(sent.pop(),'cfg 1 26 0 -90 90 130 50');
  click('#stopall');assert.strictEqual(sent.pop(),'stop all');
  feed({t:'learned',id:1,min:-30,max:50});c1.querySelector('.apply').click();
  assert.strictEqual(c1.querySelector('.mn').value,'-27.0');assert.strictEqual(c1.querySelector('.mx').value,'47.0');

  d.querySelector('#ssid').value='Otthon';d.querySelector('#wpass').value='titkos1234';click('#wsave');
  assert.strictEqual(sent.pop(),'wifi Otthon|titkos1234');
  feed({t:'log',m:'teszt <b>x</b>'});assert(d.querySelector('#log').textContent.includes('teszt <b>x</b>'));
  assert.strictEqual(d.querySelector('#log').querySelectorAll('b').length,0);
  feed({t:'net',mode:'AP',ip:'192.168.4.1',ssid:'Armold-Robot'});assert(d.querySelector('#net').textContent.includes('192.168.4.1'));
  assert(draws.arcs>=1&&draws.moves>=300&&draws.lines>=900,'a tomor kar rajzolasa lefutott: '+JSON.stringify(draws));
  // nezetvalto gombok, zoom, gorgo
  const before=draws.moves;
  ['#v_front','#v_side','#v_top','#v_iso','#v_zin','#v_zout'].forEach(click);
  d.querySelector('#cv').dispatchEvent(new w.WheelEvent('wheel',{deltaY:-100,cancelable:true}));
  assert(draws.moves>before+7*300,'minden nezetvaltas ujrarajzol');

  // ---- folyamatos mozgatás: hosszú nyomás ----
  const sleep=ms=>new Promise(r=>setTimeout(r,ms));
  const np=()=>sent.filter(x=>x!=='ping');
  sent.length=0;kev('keydown','w');assert.strictEqual(np().length,0,'a koppintás még nem küld semmit');
  await sleep(330);assert.strictEqual(np()[0],'jogvl y 1 80');
  await sleep(230);assert(sent.filter(x=>x==='jogvl y 1 80').length>=3,'100 ms-onként újraküldi');
  kev('keydown','w',{repeat:true});
  kev('keyup','w');assert.strictEqual(np().pop(),'jogvl y 0');assert(!sent.some(x=>x.startsWith('jogl ')),'hosszú nyomásnál nincs lépés');
  const nn=np().length;await sleep(250);assert.strictEqual(np().length,nn,'elengedés után nem küld többet');
  sent.length=0;kev('keydown','d');kev('keyup','d');assert.strictEqual(np().pop(),'jogl x 25 80');  // koppintás = lépés
  // ablak elvesztése megállítja
  sent.length=0;kev('keydown','e');await sleep(300);w.dispatchEvent(new w.Event('blur'));assert.strictEqual(np().pop(),'jogvl z 0');
  // ízületi gomb: nyomva tartva folyamatos, rövid kattintás lépés
  const jp=d.querySelector('.jp');sent.length=0;
  jp.dispatchEvent(new w.MouseEvent('pointerdown',{bubbles:true}));await sleep(320);
  assert(sent.includes('jogv 1 1 20'),sent.join('|'));
  jp.dispatchEvent(new w.MouseEvent('pointerup',{bubbles:true}));assert.strictEqual(np().pop(),'jogv 1 0');
  const nj=np().length;jp.click();assert.strictEqual(np().length,nj,'a hosszú nyomás utáni click nem lép');
  jp.dispatchEvent(new w.MouseEvent('pointerdown',{bubbles:true}));jp.dispatchEvent(new w.MouseEvent('pointerup',{bubbles:true}));jp.click();
  assert(np().pop().startsWith('jog 1 '),'koppintás = lépés');
  const xp=d.querySelector('#j_xp');sent.length=0;
  xp.dispatchEvent(new w.MouseEvent('pointerdown',{bubbles:true}));await sleep(320);
  assert(sent.some(x=>x.startsWith('jogvl x 1 ')));xp.dispatchEvent(new w.MouseEvent('pointerleave'));assert.strictEqual(np().pop(),'jogvl x 0');

  // ---- v0.9: határcímkék, átnevezés, sorrend ----
  const jr0=d.querySelectorAll('#rows .jr')[0];
  assert.strictEqual(jr0.querySelector('.l0').textContent,'-90°');assert.strictEqual(jr0.querySelector('.l1').textContent,'90°');
  feed(st(1,0,i=>({id:i,on:1,en:1,s:1,d:0,v:i===1?88:0})));assert(d.querySelector('#rows .jr .val').className.includes('near'),'közel a határhoz');
  feed(st(1,0,i=>({id:i,on:1,en:1,s:1,d:0,v:i===1?90:0})));assert(d.querySelector('#rows .jr .val').className.includes('lim2'),'a határon');
  feed(st(1,0,i=>({id:i,on:1,en:1,s:1,d:0,v:0})));
  const names=()=>[...d.querySelectorAll('#plist .prow .pn')].map(x=>x.textContent);
  const prow=n=>[...d.querySelectorAll('#plist .prow')].find(r=>r.querySelector('.pn').textContent===n);
  const lastPost=u=>[...calls].reverse().find(c=>c.o&&c.o.method==='POST'&&c.u===u).o.body;
  assert.deepStrictEqual(names().sort(),['Fel veszem','Fog','Home']);
  prow('Fog').querySelector('.up').click();await tick();
  assert(lastPost('/data/positions').indexOf('Fog|')<lastPost('/data/positions').indexOf('Fel veszem|'),'a Fog a Fel veszem elé került');
  prow('Home').querySelector('.up').click();   // egyedül van a mappájában: nem mozog
  prow('Fog').querySelector('.dn').click();await tick();
  assert(lastPost('/data/positions').indexOf('Fel veszem|')<lastPost('/data/positions').indexOf('Fog|'),'vissza a sorrend');
  prompts.push('Home');prow('Fel veszem').querySelector('.rn').click();assert(alerts.pop().includes('Már van'),'ütköző név');
  prompts.push('Felvétel');prow('Fel veszem').querySelector('.rn').click();await tick();
  assert(lastPost('/data/positions').includes('Felvétel|Munka|'));
  assert(lastPost('/data/sequences').includes('Felvétel:20:1200'),'a szekvencia a régi névre hivatkozott: átírva');
  prompts.push('Raktár');prow('Home').querySelector('.fo').click();await tick();
  assert(lastPost('/data/positions').includes('Home|Raktár|'));
  // szekvencia: lépések sorrendje, másolása, átnevezése
  [...d.querySelectorAll('#slist .prow')].find(r=>r.textContent.includes('Korbe')).querySelectorAll('button')[4].click();
  assert.strictEqual(d.querySelectorAll('#ssteps select').length,2);
  d.querySelector('#ssteps .std').click();
  assert.strictEqual(d.querySelectorAll('#ssteps select')[0].value,'Felvétel');
  d.querySelector('#ssteps .stc').click();assert.strictEqual(d.querySelectorAll('#ssteps select').length,3);
  d.querySelector('#sname').value='Kör';d.querySelector('#sname').dispatchEvent(new w.Event('input'));
  click('#ssave');await tick();
  const sb=lastPost('/data/sequences');
  assert(sb.includes('Kör|Felvétel:20:1200;Felvétel:20:1200;Home:25:500')&&!sb.includes('Korbe'),sb);
  assert.strictEqual(d.querySelectorAll('#slist .prow').length,2,'átnevezéskor nem másolódik');

  // ---- kalibrációs varázsló ----
  const wz=d.querySelector('#wiz');wz.open=true;wz.dispatchEvent(new w.Event('toggle'));
  const wb=t=>[...d.querySelectorAll('#wizbtn button')].find(b=>b.textContent===t);
  const wc=t=>{const b=wb(t);assert(b&&!b.disabled,'varázsló gomb: '+t);b.click()};
  wc('Indítás');assert(d.querySelector('#wiztext').textContent.includes('Virtuális'));
  assert(wb('Tovább').disabled,'virtuális módban nem lehet továbbmenni');
  sent.length=0;wc('Fizikai mód');assert.strictEqual(sent.pop(),'mode physical');
  feed(st(0,0,i=>({id:i,on:1,en:1,s:1,d:0,v:0})));
  wc('Tovább');assert(d.querySelector('#wiztext').textContent.includes('6/6'));
  wc('Tovább');wc('Tovább');                           // elérhetőség, referencia (mind rf:1)
  assert(wb('Tovább').disabled);sent.length=0;wc('Mozgásengedély bekapcsolása');assert.strictEqual(sent.pop(),'arm 1');
  feed(st(0,1,i=>({id:i,on:1,en:1,s:1,d:0,v:0})));wc('Tovább');
  assert(d.querySelector('#wizstep').textContent.includes('J1'));
  sent.length=0;wc('+5° mozgatás');assert.strictEqual(sent.pop(),'jog 1 5 10');
  wc('Fordított');assert.strictEqual(sent.pop(),'jog 1 -5 10');
  await new Promise(r=>setTimeout(r,2700));
  assert(sent.includes('cfg 1 26 1 -90 90 130 50'),'az irány megfordítva: '+sent.join(' | '));
  wc('Jó irány');assert(d.querySelector('#wizstep').textContent.includes('J2'));
  for(let i=0;i<5;i++)wc('Kihagy');                    // J2..J6 irány kihagyva
  assert(d.querySelector('#wizstep').textContent.includes('Határtanítás'));
  sent.length=0;wc('Tanítás indítása');assert.deepStrictEqual(sent.slice(-2),['en 1 0','learn 1 1']);
  wc('Kész');assert.strictEqual(sent.pop(),'learn 1 0');
  assert(wb('Alkalmaz és tovább').disabled);
  feed({t:'learned',id:1,min:-80,max:85});
  sent.length=0;wc('Alkalmaz és tovább');
  assert.deepStrictEqual(sent,['cfg 1 26 0 -77 82 130 50','en 1 1']);
  assert(d.querySelector('#wizstep').textContent.includes('J2'));

  // ---- markoló 3D: ujjak és fogaskerék ----
  const idf={cum:[0,1,2,3,4,5,6].map(()=>[[[1,0,0],[0,1,0],[0,0,1]],[0,0,0]])};
  const x7=w.eval('gripXf')(idf,7,10),x8=w.eval('gripXf')(idf,8,10),x9=w.eval('gripXf')(idf,9,10),x3=w.eval('gripXf')(idf,3,10);
  assert.strictEqual(x7[1][0],-10);assert.strictEqual(x8[1][0],10);assert.strictEqual(x3,idf.cum[3]);
  assert(Math.abs(x9[0][0][2]-Math.sin(-2))<1e-9,'a fogaskerék a Y körül forog');
  // a forgástengely pontja (0,*,605.75) nem mozdul
  const c0=[0,0,605.75],cr=w.eval('(R,p,v)=>[0,1,2].map(i=>R[i][0]*v[0]+R[i][1]*v[1]+R[i][2]*v[2]+p[i])')(x9[0],x9[1],c0);
  assert(Math.abs(cr[0])<1e-9&&Math.abs(cr[2]-605.75)<1e-9,'a fogaskerék középpontja áll');
  const ax0=d.querySelector('#v_ax');assert(ax0.className==='on');ax0.click();assert.strictEqual(ax0.className,'');ax0.click();assert.strictEqual(ax0.className,'on');
  sent.length=0;const sm=d.querySelector('#smooth');sm.checked=true;sm.dispatchEvent(new w.Event('change'));assert.strictEqual(sent.pop(),'smooth 1');sm.checked=false;sm.dispatchEvent(new w.Event('change'));assert.strictEqual(sent.pop(),'smooth 0');
  console.log('PAGE TEST OK');process.exit(0);
})().catch(e=>{console.error(e);process.exit(1)});
