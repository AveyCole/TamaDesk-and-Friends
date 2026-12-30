
let frozen=false;
function freezePet(){frozen=true;keys=0;taps={};quietPix();if(gain)gain.gain.value=0}
function resumePet(){frozen=false;waiting=false;then=performance.now();if(audio)audio.resume()}
function loadingFiles(on){
 root.inert=on;
 if(on&&$('hint'))$('hint').textContent='Checking firmware…'
}
document.addEventListener('visibilitychange',()=>document.hidden?freezePet():resumePet());
post('L');
