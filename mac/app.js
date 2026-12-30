'use strict';
const $=id=>document.getElementById(id),root=$('root'),post=s=>window.webkit.messageHandlers.tama.postMessage(s);
const models=['Connection V3','Wonder Garden','Magic','Fairy','Sweets','Sanrio','Pastel','Magical','Fantasy','Fairy','P1','P1 JP','P2 JP','Angel','Mothra','Morino','Umino','Genjintch','TamaOtch','Yasashii','Fairy','Magical','Fantasy','Pastel','Sanrio','Sweets',"P\u2019s EN","4U+ EN","4U EN","iD EN","iD L EN","Plus Color EN","Hexagon EN","P\u2019s JP","4U+ JP","4U JP","iD JP","iD L JP","Plus Color JP","Princess Spacy JP","iD L 15th JP","iD Lovely Melody JP","m!x 20th","m!x Dream 1","m!x Dream 2","m!x Gift","m!x Melody","m!x Sanrio","m!x Spacy","Pix Wave 2","Pix Party"];
models.push(...["P2 US", "P1 Oyajitchi EN", "P1 Bill EN", "P2 V1 EN", "P2 V2 EN", "P1 Card Match EN", "P1 Grave + Cards EN", "P1 Card Match JP", "P2 V1 Slots EN", "P2 V2 Slots EN", "P2 V1 Slots JP", "Angel EN", "Mothra EN", "Morino EN", "Umino EN", "Genjintch EN", "TamaOtch EN", "Tama-Go", "Friends", "Uratama JP", "Mini 2017", "Smart EN", "Smart JP"]);
const hardware=[2, 1, 0, 2, 2, 1, 0, 1, 2, 2, 2, 3, 4, 5, 6, 7, 8], geometry=[[1051,1051,320,332,405,406,382,853,522,881,664,853],[461,461,139,118,178,185,161,357,228,372,293,357],[512,452,109,183,175,172,145,396,197,408,249,396],[750,750,235,291,277,260,278,652,371,676,465,652],[1200,1200,375,390,447,463,710,739,710,503,486,503,486,739,600,981]];
const classicSlot=i=>i>=51?hardware[i-51]:i-10;
let bits=0,model=-1,skin=Number(localStorage.skin??1),running=false,paused=false,muted=false,speed=1,keys=0,taps={},shell,canvas,ctx,fit,screenBox,buttons,waiting=false,then=0,osc,gain,audio;
let missedUpdates=0;
let bubbleColor=Number(localStorage.bubbleColor??3);
const guestColors=['#ffcade', '#ffd5b0', '#ffed99', '#acecd6', '#b8e1ff', '#ddcbff'];
const el=(p,t,txt,cn)=>{let x=document.createElement(t);x.textContent=txt||'';if(cn)x.className=cn;p.appendChild(x);return x};
function btn(p,text,fn,cn){let b=el(p,'button',text,cn);b.onclick=fn;return b}
function header(title,hint){
 root.innerHTML='<main><article><header><img src="mametchi.png"><h1></h1></header></article></main>';
 let h=root.querySelector('header'),a=h.parentElement;
 h.onmousedown=e=>{if(!e.target.closest('button'))post('D')};
 h.children[1].textContent=title;el(h.children[1],'small',hint);
 btn(h,'−',()=>post('M'));btn(h,'×',()=>post('Q'));return a
}
const has=(mask,i)=>i>=51?Math.floor((window.extraBits||0)/2**(i-51))%2===1:Math.floor(mask/2**i)%2===1;
const colorModel=i=>i>=68||i>0&&(i<10||i>=20&&i<51);
const art=i=>i<20?i:i<26?[9,7,8,6,5,4][i-20]:10+[0,1,2,3,4,5,6,0,1,2,3,4,5,4,4,3,7,8,9,10,11,12,13,14,15][i-26];
const s1fit=[[100, 98, 85, 70, 162, 168, 127, 162, 15, 0, 185, 200], [82, 98, 85, 53, 162, 168, 103, 162, 14, 0, 185, 200], [83, 98, 85, 55, 162, 168, 105, 162, 14, 0, 185, 200], [79, 103, 88, 52, 164, 170, 98, 165, 21, 0, 179, 200], [99, 103, 82, 70, 170, 176, 130, 170, 15, 0, 185, 200], [87, 90, 92, 58, 159, 167, 115, 159, 15, 0, 185, 200], [89, 89, 94, 56, 159, 167, 114, 159, 15, 0, 185, 200],[100, 96, 72, 72, 165, 172, 126, 165, 20, 6, 180, 195],[101, 94, 75, 73, 164, 171, 128, 165, 18, 4, 182, 198],[101, 94, 74, 73, 164, 170, 128, 164, 18, 4, 182, 196],[100, 90, 73, 72, 160, 167, 127, 160, 20, 6, 179, 195],[100, 94, 74, 73, 164, 171, 127, 164, 20, 5, 180, 195],[100, 90, 73, 72, 159, 165, 126, 159, 19, 5, 180, 195],[100, 94, 74, 73, 164, 170, 126, 164, 22, 8, 178, 193],[100, 107, 72, 68, 157, 162, 132, 157, 20, 7, 180, 193],[98, 111, 75, 64, 163, 169, 132, 163, 12, 1, 185, 199]];
const colorFit=i=>i>=26?s1fit[art(i)-10]:colors[art(i)-1];
function photo(i){if(i>=68)return ['v7go','v7friends','ura','mini','smart','smart'][i-68]+'.jpg';if(i>=51)return 'p'+classicSlot(i)+'.png';if(i>=26)return 'c'+(art(i)-1)+'.png';i=art(i);return i===0?'v'+skin+'.png':i<10?'c'+(i-1)+'.png':'p'+(i-10)+'.png'}
function library(mask,info){
 bits=mask;model=-1;let a=header('TamaDesk','Choose a Tama to play'),h=a.firstChild;
 for(let [txt,fn] of [['♥ Friends',friends],['＋ Import',()=>post('O')]])h.insertBefore(btn(h,txt,fn),h.children[h.children.length-3]);
 let body=el(a,'div','','scroll fill');
 for(let [title,lang,start,end,cn] of [['Tamagotchi ON','English',1,4,''],['Meets','English',20,26,'lav'],['Meets','Japanese',4,10,'lav'],['Connection','English',0,1,''],['Classic','Experimental',10,20,'mini'],['Color','English',26,33,''],['Color','Japanese',33,42,'lav'],['m!x','Japanese',42,49,''],['Pix','Experimental',49,51,'lav'],['Classic editions','Experimental',51,68,'mini'],['More models','Experimental',68,74,'lav']]){
  el(el(body,'h3',title),'span',lang);
  let grid=el(body,'div','','grid '+cn);
  for(let i=start;i<end;i++){
   let b=btn(grid,models[i],()=>startGame(i)),img=el(b,'img');if(i&&i<68){
    img.onload=()=>{
     let c=document.createElement('canvas');c.width=80;c.height=96;
     let r=colorModel(i)?colorFit(i).slice(8):classic[classicSlot(i)].slice(0,4),w=r[2]-r[0],h=r[3]-r[1],scale=Math.min(80/w,96/h);
     let g=c.getContext('2d');g.translate(40,48);g.scale(scale,scale);g.translate(-(r[0]+r[2])/2,-(r[1]+r[3])/2);paintShell(g,img,r);img.replaceWith(c)
    }
   }img.src=photo(i);b.prepend(img);
   if(!i){b.style.gridColumn='1 / -1';b.className='pink';let t=el(b,'span','39 shells');t.style.marginLeft='auto'}
   if(!has(mask,i))b.title='Import your ROM to play';
  }
 }
 el(a,'footer',info?info:mask?'Each Tama has its own save.':'Import a ZIP or BIN to get started.').id='hint'
}
document.ondragover=e=>e.preventDefault();
document.ondrop=e=>{e.preventDefault();if(model<0&&!$('people')){pendingFiles=[...e.dataTransfer.files];good=bad=0;nextFile()}};
let pendingFiles=[],good=0,bad=0;
$('file').onchange=e=>{pendingFiles=[...e.target.files];good=bad=0;e.target.value='';nextFile()};
async function nextFile(){
 if(!pendingFiles.length){library(bits);$('hint').textContent=good+' imported  •  '+bad+' unsupported';return}
 let f=pendingFiles.shift();if(f.size>16777216)return imported(-1);
 let reader=new FileReader();reader.onload=()=>post('I'+reader.result.split(',')[1]);reader.onerror=()=>imported(-1);reader.readAsDataURL(f)
}
function imported(i){if(i<0)bad++;else{if(!has(bits,i)){if(i>=51)window.extraBits=(window.extraBits||0)+2**(i-51);else bits+=2**i;}good++}nextFile()}
function missing(){post("X");paired=false;library(bits);$('hint').textContent='Import the matching ROM first.'}
function startGame(i){if(!has(bits,i)){post('O');return}
 if(!audio){audio=new (window.AudioContext||window.webkitAudioContext)();osc=audio.createOscillator();osc.type='square';gain=audio.createGain();gain.gain.value=0;osc.connect(gain);gain.connect(audio.destination);osc.start()}
 audio.resume();model=i;post('B'+i)
}
function started(){
 post('A'+Number(!model&&localStorage.careV3==='1'));
 running=true;lastFrame=null;paused=false;waiting=false;keys=0;taps={};then=performance.now();
 root.innerHTML='<section id="device"><canvas width="880" height="1080"></canvas></section>';
 canvas=root.querySelector('canvas');ctx=canvas.getContext('2d');ctx.scale(2,2);
 btn(root,'•••',menu).id='tools';canvas.oncontextmenu=e=>{e.preventDefault();menu()};
 canvas.onpointerdown=e=>{
  if(e.button!==0)return;
  let r=canvas.getBoundingClientRect(),x=(e.clientX-r.left)*440/r.width,y=(e.clientY-r.top)*540/r.height;
  if(model>=72){let [a,b,w,h]=screenBox;if(x>=a&&x<a+w&&y>=b&&y<b+h){press(y<b+h/2?(x<a+w/2?2:1):(x<a+w/2?3:0));canvas.setPointerCapture(e.pointerId);return}}
  for(let i=0;i<buttons.length;i+=2)if(Math.hypot(buttons[i]-x,buttons[i+1]-y)<(buttons.length>6?27:36)){
   press(i/2);canvas.setPointerCapture(e.pointerId);return}
  post('D')
 };
 canvas.onpointerup=canvas.onpointercancel=()=>keys=0;loadArt()
}
function loadArt(){
 shell=new Image();shell.onload=()=>{if(running){drawCase();then=performance.now();if(paused&&lastFrame)frame(0,lastFrame)}};shell.src=photo(model);
 if(model>=68){
  let f=geometry[Math.min(model-68,4)],s=Math.min(430/f[0],520/f[1]),x=220-f[0]*s/2,y=270-f[1]*s/2;
  fit=[x,y,s,f];screenBox=[x+f[2]*s,y+f[3]*s,f[4]*s,f[5]*s];
  buttons=f.slice(6).map((a,i)=>a*s+(i%2?y:x));return
 }
 if(model===0){fit=[0,0,1];screenBox=v3[skin].slice(0,4);buttons=v3[skin].slice(4);return}
 let c=colorModel(model),f=c?colorFit(model):classic[classicSlot(model)],r=c?f.slice(8):f.slice(0,4);
 let s=Math.min(430/(r[2]-r[0]),520/(r[3]-r[1])),x=220-s*(r[0]+r[2])/2,y=270-s*(r[1]+r[3])/2;
 fit=[x,y,s,r];let w=f[2]+2;
 let a=c?[f[0]-w/2,f[1]-w/2,w,w]:f.slice(4,8);
 screenBox=a.map((t,i)=>s*t+(i===0?x:i===1?y:0));
 buttons=(c?[f[3],f[4],f[0],f[5],f[6],f[7]]:f.slice(8)).map((t,i)=>s*t+(i%2?y:x))
}
function drawCase(){
 let g=ctx;g.clearRect(0,0,440,540);if(!model){g.drawImage(shell,0,0,440,540);return}
 let [x,y,s,r]=fit;if(model>=68){g.drawImage(shell,x,y,s*r[0],s*r[1]);return}g.save();g.translate(x,y);g.scale(s,s);paintShell(g,shell,r);g.restore()
}
function paintShell(g,image,r){g.beginPath();
 let w=r[2]-r[0],h=r[3]-r[1];
 for(let i=0;i<256;i++){let t=i*Math.PI/128,v=Math.sin(t);g.lineTo(r[0]+w/2+Math.cos(t)*w*.5*(1+.052*v),r[1]+h*(.56+v*(v<0?.56:.44)))}
 g.closePath();g.clip();g.drawImage(image,0,0,200,200)
}
function press(i){keys|=1<<i;taps[i]=performance.now()+115}
window.onkeydown=e=>{
 if(e.metaKey&&e.key==='q'){post('Q');return}
 if(!running)return;
 let i='abc'.indexOf(e.key.toLowerCase());
 if(i>=0)press(i);if(e.key==='Escape')menu();
 if(e.key===' '){e.preventDefault();pause()}
};
window.onkeyup=e=>{let i='abc'.indexOf(e.key.toLowerCase());if(i>=0)keys&=~(1<<i)};
window.onblur=()=>{keys=0;if(running)post('S')};
function pause(){quietPix();paused=!paused;post('Z'+Number(paused));gain.gain.value=0;then=performance.now()}
function stop(){quietPix();paired=waitingIR=false;running=false;gain.gain.value=0;post('E');model=-1}
function menu(){
 if($('menu')){$('menu').remove();return}
 let m=el(root,'aside');m.id='menu';el(m,'img').src='mametchi.png';el(m,'h3','TamaDesk');
 btn(m,'Friends',()=>{stop();friends()});
 if(!model)btn(m,'Shells   ›',()=>{
  m.replaceChildren();m.style.maxHeight='540px';m.className='scroll';
  skins.forEach((n,i)=>btn(m,n,()=>{localStorage.skin=String(skin=i);m.remove();loadArt()},skin===i?'active':''))
 });
 btn(m,paused?'Resume':'Pause',()=>{pause();m.remove()});btn(m,'Speed    '+speed+'×',e=>{if(paired)return;speed=speed===4?1:speed*2;e.target.textContent='Speed    '+speed+'×'});
 btn(m,muted?'Enable sound':'Mute',()=>{muted=!muted;quietPix();gain.gain.value=0;m.remove()});
 if(!model)btn(m,'Care alerts   '+(localStorage.careV3==='1'?'On':'Off'),()=>{
  localStorage.careV3=localStorage.careV3==='1'?'0':'1';post('A'+localStorage.careV3);m.remove()
 });
 btn(m,'Choose a Tama',()=>{stop();library(bits)},'lav');btn(m,'Close',()=>post('Q'),'pink')
}
const lcd=document.createElement('canvas');lcd.width=lcd.height=128;const lc=lcd.getContext('2d'),pic=lc.createImageData(128,128);
let soundAt=0, pixGain;
function quietPix(){if(pixGain){pixGain.disconnect();pixGain=null}soundAt=0}
function pixSound(n,data){
 if(!running||paused||muted||model<49||!audio||!n)return;
 if(!pixGain){pixGain=audio.createGain();pixGain.connect(audio.destination)}
 const now=audio.currentTime;
 if(soundAt>now+.13)return;
 const raw=atob(data),buffer=audio.createBuffer(1,n,32000),channel=buffer.getChannelData(0);
 for(let i=0;i<n;i++)channel[i]=((raw.charCodeAt(i*2)|(raw.charCodeAt(i*2+1)<<8))<<16>>16)/32768;
 const source=audio.createBufferSource();source.buffer=buffer;source.connect(pixGain);
 if(soundAt<=now)soundAt=now+.035;
 source.start(soundAt);soundAt+=n/32000;
}
let lastFrame;function frame(hz,data){lastFrame=data;
 waiting=false;if(!running)return;
 if(!paused&&!muted&&hz>0&&hz<7900){osc.frequency.value=hz;gain.gain.value=.045}else gain.gain.value=0;
 let raw=atob(data),g=ctx,[x,y,w,h]=screenBox;
 if(colorModel(model)){
  for(let i=0;i<16384;i++){let p=raw.charCodeAt(i*2)+256*raw.charCodeAt(i*2+1);pic.data.set([(p>>8)&248,(p>>3)&252,(p<<3)&248,255],i*4)}
  lc.putImageData(pic,0,0);g.imageSmoothingEnabled=false;g.drawImage(lcd,x,y,w,h);return
 }
 let span=model?w*.95:w*.8,n=model?16:30,px=span/32,ox=x+(w-span)/2,oy=y+(h-px*n)/2;
 g.fillStyle='#cfd9be';g.fillRect(x,y,w,h);g.fillStyle='#202928';
 for(let j=0;j<n;j++)for(let i=0;i<32;i++){
  let k=model===19?(15-j)*32+(i<16?i+16:31-i):j*32+i;
  if(raw.charCodeAt(k)){let l=Math.round(2*(ox+i*px)),t=Math.round(2*(oy+j*px));g.fillRect(l/2,t/2,(Math.round(2*(ox+(i+1)*px))-l)/2,(Math.round(2*(oy+(j+1)*px))-t)/2)}
 }
 if(model>12&&(model<51||classicSlot(model)>2))return;
 let cols=model?4:5,bw=model?40:30,bh=model?32:24,scale=Math.min(w/(cols*bw)*.9,(oy-y-2)/bh);
 for(let k=0;k<2*cols;k++){
  let on=raw.charCodeAt((model?512:960)+k),left=x+w*(k%cols+.5)/cols-bw*scale/2,top=k<cols?y+1:y+h-1-bh*scale;
  g.globalAlpha=on?1:.18;
  for(let j=0;j<bh;j++)for(let i=0;i<bw;i++)if((model?p1:marks)[(k*bh+j)*bw+i]>90)g.fillRect(left+i*scale,top+j*scale,scale+.15,scale+.15)
 }g.globalAlpha=1
}
function step(t){
 requestAnimationFrame(step);
 if(!running||paused||waiting||!shell.complete||t-then<15)return;
 let mask=keys;for(let i in taps)if(t<taps[i])mask|=1<<i;
 let ms=Math.min(90,Math.round(t-then));then=t;waiting=true;post('F'+ms*speed+','+mask)
}
requestAnimationFrame(step);setInterval(()=>{if(running)post('S')},10000);
let sizeChoice=Number(localStorage.bubbleSize??1),alertMode=Number(localStorage.alertMode||0),watching=false,watchCursor='',watchMode=0;
const alertLabels=['Alerts off','Friends only','All chats'];
function resizeChat(delta){
 const log=$('log'),follow=log.scrollHeight-log.scrollTop-log.clientHeight<24;
 sizeChoice=Math.max(0,Math.min(4,sizeChoice+delta));localStorage.bubbleSize=sizeChoice;
 log.style.fontSize=[13,15,18,21,25][sizeChoice]+'px';
 $('sizeChoice').textContent=(sizeChoice+1)+'/5';
 if(follow)log.scrollTop=log.scrollHeight
}
function permissionDenied(){
 localStorage.careV3='0';post('A0');
 alertMode=0;localStorage.alertMode='0';watchCursor='';
 if($('alertToggle')){$('alertToggle').textContent=alertLabels[0];$('hint').textContent='Allow TamaDesk notifications in System Settings to use alerts.'}
}
function watch(){
 if(!myCode||!alertMode||watching)return;
 watching=true;watchMode=alertMode;
 post('W'+JSON.stringify({op:'watch',plaza:alertMode===2,cursor:watchCursor}))
}
function watchReply(_,data){
 watching=false;
 if(!alertMode||watchMode!==alertMode){watch();return}
 try{
  let j=JSON.parse(new TextDecoder().decode(Uint8Array.from(atob(data),c=>c.charCodeAt(0))));
  if(!j.cursor||!Array.isArray(j.events))throw Error();
  watchCursor=j.cursor;
  for(let e of j.events){
   if(e.kind==='send'&&$('log')&&room===e.room&&document.hasFocus())continue;
   let title=e.room==='plaza'?'Tama Plaza':e.kind==='add'?'Friend request':e.kind==='invite'?'Play invite':'New message';
   let line=title+' • '+e.name;post('N'+line);
   if(document.hasFocus()){
    if($('alertToast'))$('alertToast').remove();
    let toast=btn(root,line,()=>{if(running)stop();friends()},'pink');toast.id='alertToast';
    toast.style.cssText='position:fixed;top:20px;left:25%;width:50%;box-shadow:0 3px 10px #392a5933';
    setTimeout(()=>toast.remove(),5000)
   }
  }
  setTimeout(watch,300)
 }catch(e){setTimeout(watch,10000)}
}
let room='',contacts=[],previous=null,typing=false,editTime=0,request=null,myCode='',queued=null;
function field(p,hint,max){let x=el(p,'input');x.placeholder=hint;x.maxLength=max;return x}
let paired=false,waitingIR=false;
function readyIR(){
 if(!waitingIR||!$('people')){post('X');return}
 waitingIR=false;paired=true;speed=1;startGame(0);
}
function endedIR(){
 paired=false;waitingIR=false;
 if($('hint'))$('hint').textContent='Link ended. Send another invitation to retry.';
}
function hostReady(code){
 if(!code){if($('hint'))$('hint').textContent='Could not save this server profile.';return}
 myCode=code;friends();watch()
}
function friends(){
 if(!myCode){
  let a=header('TamaLink','Connect to your own server');
  el(a,'h3','Server address');
  let line=el(a,'div','','row'),address=field(line,'https://…ts.net',110);
  address.value=localStorage.linkAddress||'';
  btn(line,'Connect',()=>{
   let s=address.value.trim().toLowerCase().replace(/\/$/,'');
   if(!/^https:\/\/(?=.{3,100}$)([a-z0-9][a-z0-9-]*\.)+[a-z]{2,}$/.test(s)){
    $('hint').textContent='Enter the complete HTTPS address from the host.';return
   }
   localStorage.linkAddress=s;post('H'+s.slice(8))
  });
  el(a,'p','Choose a trusted host. Each server gets its own code. Quit and reopen TamaDesk to change servers.');
  btn(a,'Back to library',()=>library(bits),'pink');
  el(a,'footer','Copy your friend code after connecting and give it to the host.').id='hint';return
 }
 let a=header('TamaLink','Friends  •  Tama Plaza'),h=a.firstChild;
 h.insertBefore(btn(h,'‹ Library',()=>{room='';queued=null;waitingIR=false;post('X');library(bits)}),h.children[2]);
 let row=el(a,'div','','row');let nick=field(row,'Display name',16);nick.value=localStorage.nick||'';
 btn(row,'Save name',()=>{localStorage.nick=nick.value.trim();sync()});
 btn(row,'Copy my friend code',()=>{if(myCode){post('P'+myCode);$('hint').textContent='Friend code copied'}},'pink');
 btn(row,alertLabels[alertMode],e=>{
  alertMode=(alertMode+1)%3;localStorage.alertMode=alertMode;watchCursor='';
  e.target.textContent=alertLabels[alertMode];if(alertMode){post('U');watch()}
 },'lav').id='alertToggle';
 let grid=el(a,'div','','fill');grid.style.cssText='display:grid;grid-template-columns:220px 1fr;gap:12px';
 let left=el(grid,'div','','col fill'),right=el(grid,'div','','col fill');
 btn(left,"Pi sync",()=>{if(!request&&!waitingIR)piPanel()});
 let people=el(left,'div','','scroll fill');people.id='people';
 const shades=['Rose','Peach','Lemon','Mint','Sky','Lilac'];
 let shade=btn(left,'',()=>{bubbleColor=(bubbleColor+1)%6;localStorage.bubbleColor=bubbleColor;showShade()});
 function showShade(){shade.textContent='Bubble color • '+shades[bubbleColor];shade.style.backgroundColor=guestColors[bubbleColor]}
 showShade();
 let add=field(left,'Friend code',14);add.style.flex='none';
 btn(left,'Add friend',()=>{let dest=add.value.replace(/[- ]/g,'');if(/^\d{12}$/.test(dest))sync('add',dest);else $('hint').textContent='Enter a 12-digit friend code'},'lav');
 let top=el(right,'div','','row');el(top,'div','','pink fill').id='room';
 btn(top,'A−',()=>resizeChat(-1),'lav');el(top,'span','','').id='sizeChoice';btn(top,'A+',()=>resizeChat(1),'lav');let box=el(right,'div','','frame');el(box,'div','','scroll fill').id='log';
 resizeChat(0);let compose=el(right,'div','','row'),input=field(compose,'Write a message',240);input.id='draft';
 input.oninput=()=>{let now=Date.now(),start=now-editTime>3500;editTime=input.value?now:0;if(start&&editTime)sync()};
 const send=()=>{if(input.value.trim())sync('send',room,input.value.trim())};
 btn(compose,'Send',send);input.onkeydown=e=>{if(e.key==='Enter')send()};
 el(a,'footer','Connecting…').id='hint';room='';contacts=[];selectRoom('')
}
function selectRoom(id){
 room=id;previous=null;typing=false;editTime=0;$('draft').value='';$('log').replaceChildren();
 $('room').textContent=id==='plaza'?'Tama Plaza  •  Public':'Your friends';sync()
}
function sync(op='sync',to=room,text=''){
 if(!$('people'))return;
 if(request){if(op!=='sync')queued=[op,to,text];return}
 request={op,to,text};post('C'+JSON.stringify({op,to,text,color:bubbleColor,name:localStorage.nick||'',typing:op==='sync'&&Date.now()-editTime<3500}))
}
function reply(_,data){
 const {op,to,text}=request;request=null;
 if(!$('people'))return;
 try{
  if(!data)throw Error('Offline • retrying');
  let j=JSON.parse(new TextDecoder().decode(Uint8Array.from(atob(data),c=>c.charCodeAt(0))));
  if(j.error)throw Error(j.error);
  missedUpdates=0;myCode=j.id;
  if(to!=='plaza')contacts=j.friends.filter(c=>c.id!=='plaza');
  if(op==='remove'){selectRoom('');return}
  if(to!==room){sync();return}
  let p=$('people');p.replaceChildren();
  btn(p,'Tama Plaza   •   Public',()=>selectRoom('plaza'),room==='plaza'?'active':'');
  for(let c of contacts)btn(p,c.name,()=>selectRoom(c.id),room===c.id?'active':'lav');
  if(!room){selectRoom('plaza');return}
  let c=contacts.find(x=>x.id===room);
  let title=$('room');title.textContent=room==='plaza'?'Tama Plaza   •   Public':c?.name||'Friend';
  if(j.typing)title.textContent+='    •    Typing…';
  if(c){
   let del=btn(title,'Remove',()=>{del.textContent='Confirm';del.onclick=()=>sync('remove')});del.style.cssText='float:right;padding:3px 12px';
   if(c.status==='request')btn(title,'Accept',()=>sync('accept'));
   if((bits&1)&&['online','invite','invited'].includes(c.status)){
    let join=c.status==='invite';
    let b=btn(title,join?'Join V3':c.status==='invited'?'Invited':'Invite V3',()=>sync(join?'join':'invite'));
    b.disabled=c.status==='invited'||waitingIR;b.style.cssText='margin-left:6px;padding:3px 9px';
   }
   if(j.ready&&(bits&1)&&!waitingIR){waitingIR=true;post('J')}
  }
  $('draft').disabled=!!c&&['sent','request'].includes(c.status);
  if(op==='send'&&$('draft').value.trim()===text)$('draft').value='';
  let log=$('log'),follow=!previous||log.scrollHeight-log.clientHeight-log.scrollTop<25,notes=j.messages||[];
  const equal=(a,b)=>a.mine===b.mine&&a.text===b.text&&a.color===b.color;
  let k=previous?Math.min(notes.length,previous.length):0;
  while(k&&!previous.slice(-k).every((n,i)=>equal(n,notes[i])))k--;
  let arrived=previous&&notes.slice(k).some(n=>!n.mine);
  if(!muted&&(arrived||j.typing&&!typing))post(arrived?'R':'T');
  typing=j.typing;
  if(!previous||k!==notes.length||k!==previous.length){
   let pos=log.scrollTop;log.replaceChildren();for(let m of notes){let bubble=el(log,'div',m.text,m.mine?'mine':'');if(Number.isInteger(m.color)&&guestColors[m.color])bubble.style.backgroundColor=guestColors[m.color]}
   log.scrollTop=follow?log.scrollHeight:pos
  }
  previous=notes;$('hint').textContent=room==='plaza'?'Everyone on this server can read these messages.':c?.status==='sent'?'Request sent':'Private chat'
 }catch(e){if(op!=='sync'||!previous||++missedUpdates>=2)$('hint').textContent=op==='send'&&!data?'Send unconfirmed - check chat':e.message}
 finally{if(queued&&!request){let args=queued;queued=null;sync(...args)}}
}
setInterval(()=>sync(),3000);post('L')

watch();
let piPending=null;
function piPanel(){
 room='';queued=null;
 const page=header('Pi sync','Manual saves and shared profiles');
 const info=el(page,'div','Checking your Pi…');info.id='piInfo';
 const actions=el(page,'div','','row');actions.id='piActions';
 const body=el(page,'div','','col fill scroll');body.id='piBody';
 const note=el(page,'footer','Choose a device to use as your primary profile.');note.id='piNote';
 btn(page,'Back to Friends',()=>{if(!piPending)friends()},'pink');
 piCall({action:'status'},status=>{
  info.textContent=(status.linked?'Linked profile ':'Primary profile ')+status.profile+'   •   Device '+status.device;
  myCode=status.profile;
  if(!status.linked){
   btn(actions,'Make link code',()=>piCall({action:'offer'},r=>piDone('Private link code   '+r.pin+'   •   One use in 5 minutes')));
   const code=field(actions,'Link code',14);
   btn(actions,'Link',()=>piConfirm('Use the primary device’s chat and Pi saves?',()=>piCall({action:'join',pin:code.value.replace(/[- ]/g,'')},piPanel)));
  }
  btn(actions,status.linked?'Leave profile':'Unlink all',()=>piConfirm('Return linked devices to separate profiles?',()=>piCall({action:'unlink'},piPanel)),'pink');
  el(body,'h3','Choose a pet');
  const grid=el(body,'div','','grid');
  models.forEach((title,i)=>{
   if(i>=26||!has(bits,i))return;
   btn(grid,(i>0&&i<4?'ON ':i>=20?'Meets EN ':i>=4&&i<10?'Meets JP ':'')+title,()=>{
    if(piPending)return;
    body.replaceChildren();el(body,'h3',title);
    for(const [name,op] of [['Save to Pi','push'],['Resume from Pi','pull'],['Previous Pi save','previous']])
     btn(body,name,()=>piInspect(i,op),op==='push'?'pink':'lav');
    btn(body,'All pets',()=>{if(!piPending)piPanel()});
   });
  });
  if(!bits)piDone('Import a supported ROM in the library first.');
 });
}
function piConfirm(label,fn){
 if(piPending)return;
 const box=$('piNote');box.textContent=label+' ';
 btn(box,'Continue',()=>{piDone('Checking…');fn()},'pink');
 btn(box,'Cancel',()=>piDone('Nothing changed.'));
}
function piDone(msg){piPending=null;if($('piNote'))$('piNote').textContent=msg}
function piError(msg){piDone(msg)}
function piCall(data,cb){
 if(piPending)return;
 piPending=cb;$('piNote').textContent='Checking your Pi…';
 post('Y'+JSON.stringify(data))
}
function piReply(_,encoded){
 const cb=piPending;piPending=null;
 if(!cb||!$('piNote'))return;
 try{
  if(!encoded)throw Error('Check the Pi connection and server version.');
  const raw=atob(encoded),bytes=new Uint8Array(raw.length);
  for(let i=0;i<bytes.length;i++)bytes[i]=raw.charCodeAt(i);
  const data=JSON.parse(new TextDecoder().decode(bytes));
  if(data.error)throw Error(data.error);
  piDone('Choose an action.');cb(data)
 }catch(e){piError(e.message)}
}
function piInspect(model,action){
 const slot=model===0?9:model<10?model-1:model;
 piCall({action:'inspect',slot},h=>{
  const push=action==='push';
  if(!push&&h.rev<(action==='previous'?2:1)){piDone('No matching Pi save.');return}
  const current=h.rev?'Pi v'+h.rev+(h.other?' from another device':'')+' • '+new Date(h.stamp*1000).toLocaleString():'Empty Pi slot';
  piConfirm(current+'. '+(push?'Save this pet?':'Back up and replace local save?'),()=>{
   const body={action,slot,profile:h.profile,rev:h.rev};
   if(push){piPending=data=>piCall({...body,data},r=>piDone('Saved version '+r.rev));post('G'+model)}
   else piCall(body,r=>{piPending=true;post('V'+model+','+r.data)})
  });
 })
}
function piLocal(i,data){
 const cb=piPending;piPending=null;
 if(!data||!cb){piDone('Play and save this pet first.');return}
 cb(data)
}
