const {JSDOM}=require('jsdom');const fs=require('fs');const assert=require('assert');
const src=fs.readFileSync(__dirname+'/../../firmware/brain/page.h','utf8');
const html=src.slice(src.indexOf('R"HTML(')+7,src.lastIndexOf(')HTML"'));
const sent=[];let sock;
class WS{constructor(u){sock=this;this.url=u;this.readyState=1;setTimeout(()=>this.onopen&&this.onopen(),0)}send(t){sent.push(t)}close(){}}
const dom=new JSDOM(html,{runScripts:'dangerously',url:'http://armold.local/',pretendToBeVisual:true,
  beforeParse(w){w.WebSocket=WS;w.confirm=()=>true;}});
const w=dom.window,d=w.document;
const feed=o=>sock.onmessage({data:JSON.stringify(o)});
const click=s=>d.querySelector(s).click();
setTimeout(()=>{
  assert(sock.url==='ws://armold.local/ws');
  assert(sent.includes('cfg?')&&sent.includes('wifi?'),'connect handshake');
  const axes=[1,2,3,4,5,6].map(i=>({id:i,gear:26,inv:0,min:-90,max:90,rpm:130,acc:50}));
  feed({t:'cfg',axes});
  assert.strictEqual(d.querySelectorAll('#joints .card').length,6);
  feed({t:'st',armed:0,cl:1,learn:{id:0,min:0,max:0},axes:[{id:1,on:1,en:1,s:1,d:9.99},...[2,3,4,5,6].map(i=>({id:i,on:0,en:0,s:0,d:0}))]});
  const c1=d.querySelectorAll('#joints .card')[0];
  assert.strictEqual(c1.querySelector('.a').textContent,'9.99');
  assert(c1.querySelector('.dot').className.includes('on'));
  assert.strictEqual(c1.querySelector('.st').textContent,'áll');
  assert.strictEqual(d.querySelectorAll('#joints .card')[1].querySelector('.st').textContent,'offline');
  assert.strictEqual(d.querySelector('#arm').textContent,'ARM: ki');
  // gombok -> parancsok
  sent.length=0;
  click('#arm'); assert.strictEqual(sent.pop(),'arm 1');
  click('#estopb'); assert.strictEqual(sent.pop(),'estop');
  c1.querySelector('.tg').value='25';c1.querySelector('.mv').click(); assert.strictEqual(sent.pop(),'move 1 25 20');
  c1.querySelector('.jp').click(); assert.strictEqual(sent.pop(),'jog 1 5 20');
  c1.querySelector('.jm').click(); assert.strictEqual(sent.pop(),'jog 1 -5 20');
  c1.querySelector('.en').click(); assert.strictEqual(sent.pop(),'en 1 0');   // most enabled -> disable
  c1.querySelector('.zero').click(); assert.strictEqual(sent.pop(),'zero 1');
  c1.querySelector('.learn').click(); assert.strictEqual(sent.pop(),'learn 1 1');
  c1.querySelector('.save').click(); assert.strictEqual(sent.pop(),'cfg 1 26 0 -90 90 130 50');
  click('#stopall'); assert.strictEqual(sent.pop(),'stop all');
  d.querySelector('#ssid').value='Otthon';d.querySelector('#wpass').value='titkos1234';click('#wsave');
  assert.strictEqual(sent.pop(),'wifi Otthon|titkos1234');
  // armed + tanítás állapot
  feed({t:'st',armed:1,cl:1,learn:{id:1,min:-5,max:40},axes:[{id:1,on:1,en:0,s:1,d:12},...[2,3,4,5,6].map(i=>({id:i,on:0,en:0,s:0,d:0}))]});
  assert.strictEqual(d.querySelector('#arm').textContent,'ARM: be');
  assert(c1.querySelector('.lr').textContent.includes('tanítás'));
  assert.strictEqual(c1.querySelector('.en').textContent,'Enable');
  c1.querySelector('.learn').click(); assert.strictEqual(sent.pop(),'learn 1 0');
  feed({t:'learned',id:1,min:-30,max:50});
  c1.querySelector('.apply').click();
  assert.strictEqual(c1.querySelector('.mn').value,'-27.0');assert.strictEqual(c1.querySelector('.mx').value,'47.0');
  feed({t:'log',m:'teszt <b>x</b>'}); assert(d.querySelector('#log').textContent.includes('teszt <b>x</b>'));
  feed({t:'net',mode:'AP',ip:'192.168.4.1',ssid:'Armold-Robot'}); assert(d.querySelector('#net').textContent.includes('192.168.4.1'));
  console.log('PAGE TEST OK');process.exit(0);
},50);
