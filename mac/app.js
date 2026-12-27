'use strict';
const $=id=>document.getElementById(id),root=$('root'),post=s=>window.webkit.messageHandlers.tama.postMessage(s);
const models=['Connection V3','Wonder Garden','Magic','Fairy','Sweets','Sanrio','Pastel','Magical','Fantasy','Fairy','P1','P1 JP','P2 JP','Angel','Mothra','Morino','Umino','Genjintch','TamaOtch','Yasashii'];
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
function photo(i){return i===0?'v'+skin+'.png':i<10?'c'+(i-1)+'.png':'p'+(i-10)+'.png'}
function library(mask,info){
 bits=mask;model=-1;let a=header('TamaDesk','Choose a Tama to play'),h=a.firstChild;
 for(let [txt,fn] of [['＋ Import',()=>post('O')]])h.insertBefore(btn(h,txt,fn),h.children[h.children.length-3]);
 let body=el(a,'div','','scroll fill');
 for(let [title,lang,start,end,cn] of [['Tamagotchi ON','English',1,4,''],['Meets','Japanese',4,10,'lav'],['Connection','English',0,1,''],['Classic','Experimental',10,20,'mini']]){
  el(el(body,'h3',title),'span',lang);
  let grid=el(body,'div','','grid '+cn);
  for(let i=start;i<end;i++){
   let b=btn(grid,models[i],()=>startGame(i)),img=el(b,'img');if(i){
    img.onload=()=>{
     let c=document.createElement('canvas');c.width=80;c.height=96;
     let r=i<10?colors[i-1].slice(8):classic[i-10].slice(0,4),w=r[2]-r[0],h=r[3]-r[1],scale=Math.min(80/w,96/h);
     let g=c.getContext('2d');g.translate(40,48);g.scale(scale,scale);g.translate(-(r[0]+r[2])/2,-(r[1]+r[3])/2);paintShell(g,img,r);img.replaceWith(c)
    }
   }img.src=photo(i);b.prepend(img);
   if(!i){b.style.gridColumn='1 / -1';b.className='pink';let t=el(b,'span','39 shells');t.style.marginLeft='auto'}
   if(!(mask&(1<<i)))b.title='Import your ROM to play';
  }
 }
 el(a,'footer',info?info:mask?'Each Tama has its own save.':'Import your .bin files to get started.').id='hint'
}
document.ondragover=e=>e.preventDefault();
document.ondrop=e=>{e.preventDefault();if(model<0&&!$('people')){pendingFiles=[...e.dataTransfer.files];good=bad=0;nextFile()}};
let pendingFiles=[],good=0,bad=0;
$('file').onchange=e=>{pendingFiles=[...e.target.files];good=bad=0;e.target.value='';nextFile()};
async function nextFile(){
 if(!pendingFiles.length){library(bits);$('hint').textContent=good+' imported  •  '+bad+' unsupported';return}
 let f=pendingFiles.shift();if(f.size>8388608)return imported(-1);
 let reader=new FileReader();reader.onload=()=>post('I'+reader.result.split(',')[1]);reader.onerror=()=>imported(-1);reader.readAsDataURL(f)
}
function imported(i){if(i<0)bad++;else{bits|=1<<i;good++}nextFile()}
function missing(){library(bits);$('hint').textContent='Import the matching ROM first.'}
function startGame(i){if(!(bits&(1<<i))){post('O');return}
 if(!audio){audio=new (window.AudioContext||window.webkitAudioContext)();osc=audio.createOscillator();osc.type='square';gain=audio.createGain();gain.gain.value=0;osc.connect(gain);gain.connect(audio.destination);osc.start()}
 audio.resume();model=i;post('B'+i)
}
function started(){
 running=true;lastFrame=null;paused=false;waiting=false;keys=0;taps={};then=performance.now();
 root.innerHTML='<section id="device"><canvas width="880" height="1080"></canvas></section>';
 canvas=root.querySelector('canvas');ctx=canvas.getContext('2d');ctx.scale(2,2);
 btn(root,'•••',menu).id='tools';canvas.oncontextmenu=e=>{e.preventDefault();menu()};
 canvas.onpointerdown=e=>{
  if(e.button!==0)return;
  let r=canvas.getBoundingClientRect(),x=(e.clientX-r.left)*440/r.width,y=(e.clientY-r.top)*540/r.height;
  for(let i=0;i<buttons.length;i+=2)if(Math.hypot(buttons[i]-x,buttons[i+1]-y)<(buttons.length>6?27:36)){
   press(i/2);canvas.setPointerCapture(e.pointerId);return}
  post('D')
 };
 canvas.onpointerup=canvas.onpointercancel=()=>keys=0;loadArt()
}
function loadArt(){
 shell=new Image();shell.onload=()=>{if(running){drawCase();then=performance.now();if(paused&&lastFrame)frame(0,lastFrame)}};shell.src=photo(model);
 if(model===0){fit=[0,0,1];screenBox=v3[skin].slice(0,4);buttons=v3[skin].slice(4);return}
 let c=model<10,f=c?colors[model-1]:classic[model-10],r=c?f.slice(8):f.slice(0,4);
 let s=Math.min(430/(r[2]-r[0]),520/(r[3]-r[1])),x=220-s*(r[0]+r[2])/2,y=270-s*(r[1]+r[3])/2;
 fit=[x,y,s,r];let w=f[2]+2;
 let a=c?[f[0]-w/2,f[1]-w/2,w,w]:f.slice(4,8);
 screenBox=a.map((t,i)=>s*t+(i===0?x:i===1?y:0));
 buttons=(c?[f[3],f[4],f[0],f[5],f[6],f[7]]:f.slice(8)).map((t,i)=>s*t+(i%2?y:x))
}
function drawCase(){
 let g=ctx;g.clearRect(0,0,440,540);if(!model){g.drawImage(shell,0,0,440,540);return}
 let [x,y,s,r]=fit;g.save();g.translate(x,y);g.scale(s,s);paintShell(g,shell,r);g.restore()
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
function pause(){paused=!paused;gain.gain.value=0;then=performance.now()}
function stop(){running=false;gain.gain.value=0;post('E');model=-1}
function menu(){
 if($('menu')){$('menu').remove();return}
 let m=el(root,'aside');m.id='menu';el(m,'img').src='mametchi.png';el(m,'h3','TamaDesk');
 if(!model)btn(m,'Shells   ›',()=>{
  m.replaceChildren();m.style.maxHeight='540px';m.className='scroll';
  skins.forEach((n,i)=>btn(m,n,()=>{localStorage.skin=String(skin=i);m.remove();loadArt()},skin===i?'active':''))
 });
 btn(m,paused?'Resume':'Pause',()=>{pause();m.remove()});btn(m,'Speed    '+speed+'×',e=>{speed=speed===4?1:speed*2;e.target.textContent='Speed    '+speed+'×'});
 btn(m,muted?'Enable sound':'Mute',()=>{muted=!muted;gain.gain.value=0;m.remove()});
 btn(m,'Choose a Tama',()=>{stop();library(bits)},'lav');btn(m,'Close',()=>post('Q'),'pink')
}
const lcd=document.createElement('canvas');lcd.width=lcd.height=128;const lc=lcd.getContext('2d'),pic=lc.createImageData(128,128);
let lastFrame;function frame(hz,data){lastFrame=data;
 waiting=false;if(!running)return;
 if(!paused&&!muted&&hz>0&&hz<7900){osc.frequency.value=hz;gain.gain.value=.045}else gain.gain.value=0;
 let raw=atob(data),g=ctx,[x,y,w,h]=screenBox;
 if(model>0&&model<10){
  for(let i=0;i<16384;i++){let p=raw.charCodeAt(i*2)+256*raw.charCodeAt(i*2+1);pic.data.set([(p>>8)&248,(p>>3)&252,(p<<3)&248,255],i*4)}
  lc.putImageData(pic,0,0);g.imageSmoothingEnabled=false;g.drawImage(lcd,x,y,w,h);return
 }
 let span=model?w*.95:w*.8,n=model?16:30,px=span/32,ox=x+(w-span)/2,oy=y+(h-px*n)/2;
 g.fillStyle='#cfd9be';g.fillRect(x,y,w,h);g.fillStyle='#202928';
 for(let j=0;j<n;j++)for(let i=0;i<32;i++){
  let k=model===19?(15-j)*32+(i<16?i+16:31-i):j*32+i;
  if(raw.charCodeAt(k)){let l=Math.round(2*(ox+i*px)),t=Math.round(2*(oy+j*px));g.fillRect(l/2,t/2,(Math.round(2*(ox+(i+1)*px))-l)/2,(Math.round(2*(oy+(j+1)*px))-t)/2)}
 }
 if(model>12)return;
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
post('L')
