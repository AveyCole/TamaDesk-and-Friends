using System;
using System.IO;
using System.Drawing;
using System.Windows.Forms;
using System.Runtime.InteropServices;
using System.Drawing.Imaging;
using System.Reflection;
class Portable:Form {
 [DllImport("Portable.dll")]static extern int initPet(byte[] rom);
 [DllImport("Portable.dll")]static extern int tickPet(int ms,int keys,[Out]int[] pixels);
 [DllImport("Portable.dll")]static extern int freezePet([Out]byte[] buf);
 [DllImport("Portable.dll")]static extern int thawPet(byte[] buf,int n);
 [DllImport("S1.dll")]static extern int s1_open(int id,byte[] data,int len,string file);
 [DllImport("S1.dll")]static extern int s1_frame(int ms,int buttons,[Out]int[] pixels);
 [DllImport("S1.dll")]static extern int s1_save();
 [DllImport("S1.dll")]static extern int s1_autosave();
 [DllImport("S1.dll")]static extern int s1_pcm([Out] short[] buffer,int count);
 readonly short[] sensorAudio=new short[2048];
 bool extra;
 static int[,] fit={
  {99,92,78,70,161,168,129,161,18,1,182,199},
  {101,92,79,71,160,167,130,160,16,1,184,199},
  {100,93,79,71,161,168,130,161,17,1,183,199},
  {100,89,73,73,155,162,127,155,22,7,178,194},
  {100,90,74,73,155,162,127,155,20,6,180,194},
  {101,90,72,74,154,160,127,154,26,11,176,189},
  {101,93,79,72,161,168,130,161,18,1,183,199},
  {99,89,73,72,155,162,126,155,20,7,178,194},
  {100,93,79,71,161,168,130,161,17,1,183,199},
  {100,98,85,70,162,168,127,162,15,0,185,200},
  {82,98,85,53,162,168,103,162,14,0,185,200},
  {83,98,85,55,162,168,105,162,14,0,185,200},
  {79,103,88,52,164,170,98,165,21,0,179,200},
  {99,103,82,70,170,176,130,170,15,0,185,200},
  {87,90,92,58,159,167,115,159,15,0,185,200},
  {89,89,94,56,159,167,114,159,15,0,185,200},
  {100,96,72,72,165,172,126,165,20,6,180,195},
  {101,94,75,73,164,171,128,165,18,4,182,198},
  {101,94,74,73,164,170,128,164,18,4,182,196},
  {100,90,73,72,160,167,127,160,20,6,179,195},
  {100,94,74,73,164,171,127,164,20,5,180,195},
  {100,90,73,72,159,165,126,159,19,5,180,195},
  {100,94,74,73,164,170,126,164,22,8,178,193},
  {100,107,72,68,157,162,132,157,20,7,180,193},
  {98,111,75,64,163,169,132,163,12,1,185,199}
 };
 Bitmap lcd=new Bitmap(128,128,PixelFormat.Format32bppArgb);Image shell;
 int[] pixels=new int[16384];int id,keys,mouse;bool pause,mute;
 string path;byte[] rom;Buzzer sound=new Buzzer();
 Timer timer=new Timer{Interval=15};
 void LoadPet(byte[] data){if(initPet(rom)==0||(data!=null&&thawPet(data,data.Length)==0))throw new InvalidDataException("Cannot open portable save.");}
 void SavePet(bool periodic=false){if(extra){if((periodic?s1_autosave():s1_save())==0){pause=true;MessageBox.Show("Save failed. Keep this window open and check disk space.","TamaDesk");}return;}var b=new byte[freezePet(null)];if(freezePet(b)!=b.Length)throw new IOException();
 File.WriteAllBytes(path+".new",b);if(File.Exists(path))File.Replace(path+".new",path,path+".bak");else File.Move(path+".new",path);}
 public Portable(int n,string cart,string home,string title,int slot=-1){
 if(slot<0)slot=n;
 id=n;Text="TamaDesk   •   "+title+"   •   Portable";Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
 ClientSize=new Size(500,500);DoubleBuffered=true;StartPosition=FormStartPosition.CenterScreen;
 FormBorderStyle=FormBorderStyle.None;BackColor=TransparencyKey=Color.Fuchsia;
 shell=Image.FromStream(Assembly.GetExecutingAssembly().GetManifestResourceStream("Toy"+n));
 extra=slot>=26;path=Path.Combine(home,"portable"+slot+(extra?".s1":".state"));rom=File.ReadAllBytes(cart);
 if(extra){if(s1_open(slot-26,rom,rom.Length,path)==0)throw new InvalidDataException("Cannot load this ROM or save.");}
 else LoadPet(File.Exists(path)?File.ReadAllBytes(path):null);
 var m=new ContextMenuStrip();m.Items.Add("Pause / resume",null,delegate{pause=!pause;});
 m.Items.Add("Sound on / off",null,delegate{mute=!mute;});
 if(!extra){m.Items.Add("Pi sync",null,delegate{timer.Stop();try{SavePet();Friends.Pi(this,slot,path,LoadPet);}finally{timer.Start();}});
 foreach(bool sending in new[]{true,false}){bool send=sending;m.Items.Add(send?"Send save":"Receive save",null,delegate{
 timer.Stop();try{SavePet();pause=PetWire.Run(this,slot,send,path,LoadPet,pause);}finally{timer.Start();}});}
 }m.Items.Add("Close",null,delegate{Close();});TamaMenu.Style(m,"TamaDesk");ContextMenuStrip=m;
 Point drag=Point.Empty;MouseDown+=(o,e)=>{if(e.Button!=MouseButtons.Left)return;
 for(int i=0;i<3;i++){double x=e.X/2.5-fit[n,i==0?3:i==1?0:6],y=e.Y/2.5-fit[n,i==0?4:i==1?5:7];if(x*x+y*y<200){mouse=1<<i;return;}}drag=e.Location;};
 MouseMove+=(o,e)=>{if(!drag.IsEmpty)Location=new Point(Left+e.X-drag.X,Top+e.Y-drag.Y);};
 MouseUp+=delegate{mouse=0;drag=Point.Empty;};Deactivate+=delegate{mouse=keys=0;drag=Point.Empty;};
 KeyDown+=(o,e)=>{if(e.KeyValue>=65&&e.KeyValue<=67)keys|=1<<(e.KeyValue-65);};
 KeyUp+=(o,e)=>{if(e.KeyValue>=65&&e.KeyValue<=67)keys&=~(1<<(e.KeyValue-65));};
 int[] previousFrame=new int[16384];
 var clock=System.Diagnostics.Stopwatch.StartNew();long last=0,saved=0;
 timer.Tick+=delegate{long now=clock.ElapsedMilliseconds;int delta=(int)Math.Min(64,now-last);last=now;if(pause)return;
 for(int i=0;i<delta;i+=4){int ms=Math.Min(4,delta-i),hz=extra?s1_frame(ms,mouse|keys,i+ms>=delta?pixels:null):tickPet(ms,mouse|keys,pixels);if(slot<49)for(int j=0;j<ms;j++)sound.Push(mute?0:hz);}
 if(slot>=49&&delta>0){s1_pcm(sensorAudio,delta*32);sound.Play(sensorAudio,delta*32,mute);}
 int same=0;while(same<pixels.Length&&previousFrame[same]==pixels[same])same++;
 if(same<pixels.Length){
 Array.Copy(pixels,previousFrame,pixels.Length);
 var data=lcd.LockBits(new Rectangle(0,0,128,128),ImageLockMode.WriteOnly,lcd.PixelFormat);Marshal.Copy(pixels,0,data.Scan0,16384);lcd.UnlockBits(data);Invalidate();}
 if(now-saved>20000){SavePet(true);saved=now;}};
 FormClosing+=delegate{timer.Stop();SavePet();sound.Dispose();};timer.Start();}
 protected override void OnPaint(PaintEventArgs e){var g=e.Graphics;
 if(extra){
  var points=new PointF[256];
  float span=fit[id,10]-fit[id,8],h=fit[id,11]-fit[id,9];
  for(int i=0;i<256;i++){
   double t=i*Math.PI/128,v=Math.Sin(t);
   points[i]=new PointF((float)(2.5*(fit[id,8]+span/2+Math.Cos(t)*span*.5*(1+.052*v))),(float)(2.5*(fit[id,9]+h*(.56+v*(v<0?.56:.44)))));
  }
  using(var clip=new System.Drawing.Drawing2D.GraphicsPath()){clip.AddPolygon(points);g.SetClip(clip);}
 }
 g.DrawImage(shell,0,0,500,500);int w=(int)((fit[id,2]+2)*2.5);g.DrawImage(lcd,(int)(fit[id,0]*2.5)-w/2,(int)(fit[id,1]*2.5)-w/2,w,w);}
}
