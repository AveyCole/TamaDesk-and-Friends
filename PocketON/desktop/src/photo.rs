use std::sync::atomic::{AtomicUsize,Ordering};
static PHOTO:AtomicUsize=AtomicUsize::new(9);
pub fn identify(filename:&str)->bool{
    let names=["ONWonderGardenEN.bin","ONMagicEN.bin","ONFairyEN.bin","MeetsSweetsJP.bin","MeetsSanrioJP.bin","MeetsPastelJP.bin","MeetsMagicJP.bin","MeetsFantasyJP.bin","MeetsFairyJP.bin"];
    let id=names.iter().position(|s|filename.eq_ignore_ascii_case(s)).unwrap_or(9);
    PHOTO.swap(id,Ordering::Relaxed)!=id
}
macro_rules! photo {($n:literal)=>{include_bytes!(concat!(env!("TAMA_SHELLS"),"/",$n,".raw"))}}
static PHOTOS:[&[u8;660*660*3];9]=[photo!("4"),photo!("2"),photo!("0"),photo!("12"),photo!("10"),photo!("8"),photo!("3"),photo!("6"),photo!("1")];
// LCD center, side, A/B/C locations, case bounds measured in 200-unit source space.
const FIT:[[i32;12];9]=[
 [99,92,78,70,161,168,129,161,18,1,182,199],
 [101,92,79,71,160,167,130,160,16,1,184,199],
 [100,93,79,71,161,168,130,161,17,1,183,199],
 [100,89,73,73,155,162,127,155,22,7,178,194],
 [100,90,74,73,155,162,127,155,20,6,180,194],
 [101,90,72,74,154,160,127,154,26,11,176,189],
 [101,93,79,72,161,168,130,161,18,1,183,199],
 [99,89,73,72,155,162,126,155,20,7,178,194],
 [100,93,79,71,161,168,130,161,17,1,183,199]];
fn device(g:&mut Geo,scale:u32,dpi:f64){
 let id=PHOTO.load(Ordering::Relaxed);g.photo=id;
 if id>=9{return}
 let f=FIT[id];
 let height=unsafe{GetSystemMetrics(1)}.max(540);
 let size=((scale as f64*300.0*dpi).round() as i32).min(height-30).max(320);
 let k=size as f32/200.0;
 let at=|v:i32| (v as f32*k).round() as i32;
 let side=at(f[2]+2);let x=at(f[0])-side/2;let y=at(f[1])-side/2;
 g.w=size;g.h=size;g.k=side as f32/256.;
 g.screen=RECT{left:x,top:y,right:x+side,bottom:y+side};
 g.buttons=[(f[3],f[4]),(f[0],f[5]),(f[6],f[7])].map(|(x,y)|(at(x) as f32,at(y) as f32,k*9.));
}
fn draw_device(g:&Geo)->Vec<u32>{
 let id=g.photo;let pic=PHOTOS[id];let f=FIT[id];
 let w=g.w as usize;
 let mut pixels=vec![0;w*w];
 let span=(f[10]-f[8]) as f32*0.5;let cx=f[8] as f32+span;
 let h=(f[11]-f[9]) as f32;let cy=f[9] as f32+h*0.56;
 for y in 0..w{
  let v=(y as f32+0.5)*200./w as f32;
  let dy=(v-cy)/if v<cy{h*0.56}else{h*0.44};
  if dy.abs()>=1.{continue}
  let half=span*(1.-dy*dy).sqrt()*(1.+0.052*dy);
  for x in 0..w{
   let u=(x as f32+0.5)*200./w as f32;
   let alpha=((half-(u-cx).abs())*w as f32/200.).clamp(0.,1.);
   if alpha<=0.{continue}
   let sx=x as f32*660./w as f32;let sy=y as f32*660./w as f32;
   let i=((sy as usize).min(658)*660+(sx as usize).min(658))*3;
   let fx=sx.fract();let fy=sy.fract();
   let c=|j:usize| {
    let sample=|k:usize|pic[k+j] as f32*(1.-fx)+pic[k+j+3] as f32*fx;
    (alpha*(sample(i)*(1.-fy)+sample(i+1980)*fy)) as u32
   };
   pixels[y*w+x]=(((255.*alpha) as u32)<<24)|(c(2)<<16)|(c(1)<<8)|c(0);
  }
 }
 pixels
}
