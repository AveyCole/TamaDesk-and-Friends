'use strict';
const $ = s => document.querySelector(s);
const tabs = [...document.querySelectorAll('.tab')];
const panels = [...document.querySelectorAll('.panel')];
const pic = i => {
  const [,src,x,y,w,h] = shells[i];
  return '<svg class="shell" viewBox="0 0 440 540" aria-hidden="true"><image clip-path="url(#shell-mask)" href="'+src+'" x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'"/></svg>';
};
document.querySelectorAll('[data-shell]').forEach(el => el.innerHTML = pic(+el.dataset.shell));

$('.pick').setAttribute('role','tablist');
function select(index){
  tabs.forEach((link,i) => {
    const active = i === index;
    link.setAttribute('aria-selected',active);
    link.tabIndex = active ? 0 : -1;
    panels[i].hidden = !active;
  });
}
function pickHash(){
  const hash = location.hash.slice(1);
  const index = panels.findIndex(p => p.id === hash);
  if (index !== -1) select(index);
}
tabs.forEach((tab,i) => {
  tab.setAttribute('role','tab');
  tab.setAttribute('aria-controls',panels[i].id);
  panels[i].setAttribute('role','tabpanel');
  tab.addEventListener('click',event => {
    if(event.ctrlKey || event.metaKey || event.shiftKey || event.altKey) return;
    event.preventDefault();
    select(i);
    history.replaceState(null,'',tab.hash);
    if(panels[i].getBoundingClientRect().top > innerHeight - 190)
      $('#downloads').scrollIntoView({block:'start'});
  });
  tab.addEventListener('keydown',event => {
    const n=tabs.length;
    const next={ArrowRight:(i+1)%n,ArrowLeft:(i+n-1)%n,Home:0,End:n-1,' ':i}[event.key];
    if(next===undefined)return;
    event.preventDefault();
    tabs[next].focus();
    tabs[next].click();
  });
});
select(0);
pickHash();
window.addEventListener('hashchange',pickHash);

const viewer=$('#viewer'), stage=$('#stage'), strip=$('#strip');
let shown=-1;
function show(title,content,num=-1){
  shown=num;
  $('#caption').textContent=title;
  stage.replaceChildren();
  if(typeof content==='string') stage.innerHTML=content;
  else stage.append(content);
  $('#viewer .arrows').hidden=num<0;
  if(num>=0) $('#number').textContent=(num+1)+' / '+shells.length;
  if(!viewer.open) viewer.showModal();
  viewer.scrollTop=0;
}
$('.close').onclick=()=>viewer.close();
viewer.addEventListener('click',event=>{
  if(event.target!==viewer)return;
  const r=viewer.getBoundingClientRect();
  if(event.clientX<r.left||event.clientX>r.right||event.clientY<r.top||event.clientY>r.bottom)viewer.close();
});
document.querySelectorAll('[data-screen]').forEach(btn=>{
  btn.onclick=()=>show(btn.nextElementSibling.textContent,btn.querySelector('img').cloneNode(true));
});
document.querySelectorAll('[data-files]').forEach(btn=>{
  btn.onclick=()=>{
    const id=btn.dataset.files;
    let list=['wii','3ds'].includes(id)?firmware.console:firmware.desktop;
    if(id==='windows'||id==='android')list={...list,...Object.fromEntries(Object.entries(firmware.console).filter(([k])=>/^Meets.*(EN|English)\.bin$/.test(k)))};
    const group=document.createElement('div');
    group.className='filename';
    const heading=document.createElement('p');
    heading.textContent=id==='android'?'Android checks the contents of the BIN, so the name can differ. Tap a filename for the expected SHA-256. A patch file alone cannot be imported.':'Use these exact filenames. Select a file to see its expected SHA-256 checksum. You only need the models you want to play.';
    group.append(heading);
    for(const [file,hash] of Object.entries(list)){
      const details=document.createElement('details');
      const name=document.createElement('summary');
      name.textContent=file;
      const value=document.createElement('code');
      value.textContent=hash;
      details.append(name,value);
      group.append(details);
    }
    show($('#tab-'+id+' span').textContent+' firmware',group);
  };
});
function viewShell(i){
  const n=(i+shells.length)%shells.length;
  show(shells[n][0],pic(n),n);
}
shells.forEach(([name],i)=>{
  const button=document.createElement('button');
  button.className='gallery-item';
  button.innerHTML=pic(i);
  button.append(name);
  button.onclick=()=>viewShell(i);
  strip.append(button);
});
function scrollGallery(direction){
  const step=strip.children[1].offsetLeft-strip.children[0].offsetLeft;
  const count=Math.round(strip.clientWidth/step);
  strip.scrollBy({left:direction*count*step,behavior:matchMedia('(prefers-reduced-motion:reduce)').matches?'instant':'smooth'});
}
function refresh(){
  $('#shells .back').disabled=strip.scrollLeft<=1;
  $('#shells .forward').disabled=strip.scrollLeft+strip.clientWidth>=strip.scrollWidth-1;
}
for(const [cls,sign] of [['.back',-1],['.forward',1]]){
  $('#shells '+cls).onclick=()=>scrollGallery(sign);
  $('#viewer '+cls).onclick=()=>viewShell(shown+sign);
}
viewer.addEventListener('keydown',e=>{
  if(shown>=0&&['ArrowRight','ArrowLeft'].includes(e.key)){
    e.preventDefault();
    viewShell(shown+(e.key==='ArrowRight'?1:-1));
  }
});
strip.addEventListener('scroll',refresh,{passive:true});
window.addEventListener('resize',refresh);
refresh();
