use tg18::{Machine,rtc_seconds_now,png};
fn main(){
 for file in std::env::args().skip(1){
 let data=std::sync::Arc::new(std::fs::read(&file).unwrap());
 assert!(tg18::is_image(&data));
 let mut m=Machine::new(data.clone(),&data,rtc_seconds_now());
 let (w,h)=Machine::screen_size();
 m.press(4.0,tg18::Key::B);for step in 1..=6 {
 let status=m.run_with_sleep(step*96_000_000);
 let pixels=m.lcd_rgb();
 println!("{} {:?} {:.2}s colors {} fault {:?}",file,status,m.now(),pixels.chunks_exact(3).collect::<std::collections::HashSet<_>>().len(),m.fault());
 png::write(&format!("{}.{}.png",file,step),w,h,&pixels,1).unwrap();
 if m.fault().is_some(){break;}
 }
 }}

