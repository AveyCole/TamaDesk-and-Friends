using System;
using System.IO;
using System.Drawing;
using System.Diagnostics;
using System.Windows.Forms;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Linq;
partial class Pocket:Form {
 [DllImport("PocketCore.dll")] static extern int boot(byte[] rom,int n);
 [DllImport("PocketCore.dll")] static extern int advance(int ms,int keys,[Out] byte[] screen);
 [DllImport("PocketCore.dll")] static extern int snapshot([In,Out] byte[] data,int n,int load);

 [DllImport("PocketCore.dll")] static extern int careCall(ulong ms);
 [DllImport("PocketCore.dll")] static extern void resetCare();
 NotifyIcon tray;
 bool care;
 int lastCall=-1;
 long nextCall,nextCheck;
 void RestorePet(){
  if(WindowState==FormWindowState.Minimized)WindowState=FormWindowState.Normal;
  Show();Activate();
 }
 void SetCare(bool on){
  care=on;
  if(on&&tray==null){
   tray=new NotifyIcon{Icon=Icon,Text="TamaDesk  /  Connection V3"};
   tray.BalloonTipClicked+=delegate{RestorePet();};
   tray.MouseClick+=delegate{RestorePet();};
  }
  if(tray!=null)tray.Visible=on;
  resetCare();lastCall=-1;
  try{File.WriteAllText(prefs+".care",on?"1":"0");}catch(IOException){}
 }
 void CarePulse(long now){
  if(!care||pause||now<nextCheck||peer!=null)return;
  nextCheck=now+150;
  int kind=careCall((ulong)now);
  if(kind<0||kind>3||ContainsFocus||(kind==lastCall&&now<nextCall))return;
  lastCall=kind;nextCall=now+300000;
  string[] calls={"Your Tama is calling","Your Tama is hungry","Your Tama is sick","Your Tama hatched or grew"};
  tray.ShowBalloonTip(8000,"Connection V3",calls[kind],ToolTipIcon.None);
 }
 static byte[] lcd=new byte[970],rom;
 static int size;
 static string save;
 static byte[] State(){var a=new byte[size];snapshot(a,size,0);return a;}
 static void Run(int ms,int keys){while(ms>0){int n=Math.Min(ms,10);advance(n,keys,lcd);ms-=n;}}
 static void Test(string path){
 using(var w=new StreamWriter(path)){
 for(int i=0;i<2;i++){
 if(i==0)Run(5017,0);else {Run(170,2);Run(850,0);}
 w.WriteLine("Frame "+i);
 for(int y=0;y<30;y++)w.WriteLine(new string(lcd.Skip(y*32).Take(32).Select(x=>x>0?'#':' ').ToArray()));
 }
 // Compare the real clock framebuffer with all segments off and on.
 using(var f=new Pocket()){
  f.timer.Stop();
  byte[] original=(byte[])lcd.Clone();
  foreach(float factor in new[]{.75f,1f,1.25f,1.5f}){
   f.ResizeShell(factor);
   for(int n=0;n<Count;n++){
    f.Switch(n);
    using(var dim=new Bitmap(f.Width,f.Height))
    using(var lit=new Bitmap(f.Width,f.Height)){
     Array.Clear(lcd,960,10);f.DrawToBitmap(dim,f.ClientRectangle);
     for(int j=960;j<970;j++)lcd[j]=1;
     f.DrawToBitmap(lit,f.ClientRectangle);
     float cy=f.Y(d[n,1]);
     var matrix=Rectangle.FromLTRB((int)(124*f.zoom),(int)((cy-90)*f.zoom),
      (int)Math.Ceiling(316*f.zoom),(int)Math.Ceiling((cy+90)*f.zoom));
     for(int y=matrix.Top;y<matrix.Bottom;y++)
      for(int x=matrix.Left;x<matrix.Right;x++)
       if(dim.GetPixel(x,y)!=lit.GetPixel(x,y))throw new Exception("Icon overlaps LCD on "+n+" at "+factor);
     // Check every device pixel of every lit clock cell for seams.
     for(int cell=0;cell<960;cell++)if(lcd[cell]!=0){
      int x0=124+cell%32*6;float y0=cy-90+cell/32*6;
      for(int y=(int)Math.Round(y0*f.zoom);y<(int)Math.Round((y0+6)*f.zoom);y++)
       for(int x=(int)Math.Round(x0*f.zoom);x<(int)Math.Round((x0+6)*f.zoom);x++)
        if(dim.GetPixel(x,y).ToArgb()!=Color.FromArgb(32,40,40).ToArgb())
         throw new Exception("LCD gap on "+n+" at "+factor+" cell "+cell);
     }
     if(n==0&&factor==1.25f)dim.Save(path+".neon.png");
     if(n==1&&factor==1.25f){dim.Save(path+".clock.png");lit.Save(path+".lit.png");}
    }
   }
  }
  lcd=original;
  w.WriteLine("Clock bounds passed for all shells and four sizes");
 }
 var a=State();Run(137,1);Run(763,0);var b=State();
 snapshot(a,size,1);Run(137,1);Run(763,0);w.WriteLine("Replay "+State().SequenceEqual(b));
 snapshot(a,size,1);advance(137,1,lcd);advance(763,0,lcd);w.WriteLine("Chunk timing "+State().SequenceEqual(b));
 snapshot(a,size,1);Run(900,0);var baseline=(byte[])lcd.Clone();
 foreach(int key in new[]{1,2,4}){snapshot(a,size,1);Run(160,key);Run(740,0);
 w.WriteLine("LCD changes key "+key+" = "+lcd.Where((x,i)=>x!=baseline[i]).Count());}
 snapshot(a,size,1);Run(123,1);Run(178,0);var expected=State();
 for(int t=0;t<50;t++){
 snapshot(a,size,1);Run(123,1);Run(178,0);
 if(!State().SequenceEqual(expected))throw new Exception("replay mismatch "+t);
 Run(t+1,0);}
 w.WriteLine("50 replays passed");
 foreach(int key in new[]{0,4}){
 snapshot(a,size,1);
 foreach(int k in new[]{2,key,1}){Run(150,k);Run(350,0);}
 w.WriteLine("Back key "+key);
 for(int y=0;y<7;y++)w.WriteLine(new string(lcd.Skip(y*32).Take(32).Select(x=>x>0?'#':' ').ToArray()));
 }
 boot(rom,rom.Length);Run(5017,0);using(var f=new Pocket()){using(var img=new Bitmap(f.Width,f.Height)){f.DrawToBitmap(img,new Rectangle(0,0,f.Width,f.Height));img.Save(path+".png");}using(var all=new Bitmap(880,675))using(var g=Graphics.FromImage(all)){for(int i=0;i<Count;i++){f.Switch(i);using(var tmp=new Bitmap(f.Width,f.Height)){f.DrawToBitmap(tmp,f.ClientRectangle);g.DrawImage(tmp,i%8*110,i/8*135,110,135);}}all.Save(path+".all.png");}}
 }}
 [STAThread] public static void Main(string[] args){
 bool test=args.Length==2&&args[0]=="--test";
 try{
 autoJoin=args.Contains("--partner");second=autoJoin||args.Contains("--second");string file=Environment.GetEnvironmentVariable("POCKET_V3_ROM")??"ConnectionV3EN.bin";
 if(!File.Exists(file)){var d=new OpenFileDialog{Filter="Connection V3 EN|*.bin"};if(d.ShowDialog()!=DialogResult.OK)return;file=d.FileName;}
 romPath=file;rom=File.ReadAllBytes(file);
 string id=BitConverter.ToString(SHA256.Create().ComputeHash(rom)).Replace("-","");
 if(id!="7F4DA8DC89D3843B42B3BA73B9311989332706978AF5367B5EF041C365A1902F")throw new Exception("Select the original ConnectionV3EN.bin.");
 size=boot(rom,rom.Length);
 if(args.Length==3&&args[0]=="--wiretest"){
 save=Path.GetFullPath(args[2]);
 try{using(var f=new Pocket()){f.timer.Stop();var state=File.ReadAllBytes(args[1]);if(snapshot(state,state.Length,1)==0)throw new Exception("invalid test state");
 bool host=args[1].EndsWith("ready");
 if(host){f.listener=new System.Net.Sockets.TcpListener(System.Net.IPAddress.Loopback,31832);f.listener.Start();}else f.Join("127.0.0.1");
 var sw=Stopwatch.StartNew();while(f.peer==null&&sw.ElapsedMilliseconds<6000){f.Pump();System.Threading.Thread.Sleep(1);}
 sw.Restart();int lastMs=0;while(lastMs<12000){int t=(int)sw.ElapsedMilliseconds;Run(t-lastMs,host&&t>100&&t<260?2:0);lastMs=t;f.Pump();System.Threading.Thread.Sleep(5);}
 File.WriteAllText(save,f.LinkStatus());f.Disconnect();}}
 catch(Exception ex){File.WriteAllText(save,ex.ToString());}return;}
 if(test){save=Path.GetFullPath(args[1]);Test(args[1]);return;}
 using(var gate=new System.Threading.Mutex(false,second?"PocketV3EN2":"PocketV3EN")){
 bool taken=false;try{taken=gate.WaitOne(0);}catch(System.Threading.AbandonedMutexException){taken=true;}if(!taken){MessageBox.Show("TamaDesk is already open.");return;}
 string folder=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"PocketV3");
 Directory.CreateDirectory(folder);save=Path.Combine(folder,id+(second?".second.sav":".sav"));
 if(File.Exists(save)){var a=File.ReadAllBytes(save);if(snapshot(a,a.Length,1)==0)throw new Exception("Cannot restore "+save);}
 Application.EnableVisualStyles();Application.Run(new Pocket());}
 }catch(Exception e){if(test)File.WriteAllText(args[1],e.ToString());else MessageBox.Show(e.Message,"TamaDesk");}}
 int[] taps=new int[3];
 void Tap(int i){if(!pause)taps[i]=80;}
 int Buttons(){int v=keys|mouse;for(int i=0;i<3;i++)if(taps[i]>0){taps[i]--;v|=1<<i;}return v;}
 long irUntil;
 int Rate(long now){return peer!=null&&now<irUntil?1:speed;}
 int keys,mouse,speed=1;bool pause,mute,failed;
 Buzzer audio=new Buzzer();
 Stopwatch clock=Stopwatch.StartNew();long last,saved;
 Timer timer=new Timer{Interval=10};
 void Save(){
 try{File.WriteAllBytes(save+".new",State());if(File.Exists(save))File.Replace(save+".new",save,save+".bak");else File.Move(save+".new",save);failed=false;}
 catch(Exception e){if(!failed){failed=true;MessageBox.Show(e.Message,"Save failed");}}}
 Pocket(){
 Text="TamaDesk   /   Connection EN";Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
 ClientSize=new Size(440,540);FormBorderStyle=FormBorderStyle.None;MaximizeBox=false;StartPosition=FormStartPosition.CenterScreen;
 DoubleBuffered=true;BackColor=TransparencyKey=Color.FromArgb(1,2,3);int initial=second?2:1;if(File.Exists(prefs))int.TryParse(File.ReadAllText(prefs),out initial);skin=Math.Abs(initial%Count);int pct=125;if(File.Exists(prefs+".size"))int.TryParse(File.ReadAllText(prefs+".size"),out pct);ResizeShell(pct>=75&&pct<=150?pct/100f:1.25f);Shown+=delegate{if(autoJoin){Left=Screen.FromControl(this).WorkingArea.Left+Screen.FromControl(this).WorkingArea.Width/2;Join("127.0.0.1");}};
 if(File.Exists(prefs+".care")&&File.ReadAllText(prefs+".care")=="1")SetCare(true);
 Deactivate+=delegate{keys=mouse=0;held=false;};
 FormClosing+=delegate{timer.Stop();if(tray!=null)tray.Dispose();audio.Dispose();Disconnect();Save();try{File.WriteAllText(prefs,skin.ToString());File.WriteAllText(prefs+".size",((int)Math.Round(zoom*100)).ToString());}catch(IOException){}};

 timer.Tick+=delegate{long now=clock.ElapsedMilliseconds;int dt=(int)Math.Min(200,now-last);last=now;
 if(peer!=null)Pump();
 int rate=Rate(now);
 if(!pause){for(int j=0;j<dt*rate;j++){
  int hz=advance(1,Buttons(),lcd);audio.Push(mute||rate>1?0:hz);
  if(peer!=null&&rate>1&&j%4==3){Pump();if(Rate(now)==1)break;}
 }}else audio.Push(0);Pump();
 CarePulse(now);
 if(now-saved>15000){saved=now;Save();}Invalidate();};timer.Start();}
 void Toggle(int i){if(i==0)pause=!pause;if(i==1)speed=speed==1?2:speed==2?4:1;if(i==2)mute=!mute;}
 protected override void OnKeyDown(KeyEventArgs e){int k=e.KeyValue-65;if(k>=0&&k<3){if((keys&(1<<k))==0)Tap(k);keys|=1<<k;}
 if(e.KeyCode==Keys.Right)Switch(skin+1);if(e.KeyCode==Keys.Left)Switch(skin-1);if(e.KeyCode==Keys.F1)MenuAt(new Point(160,90));if(e.KeyCode==Keys.Space&&!held){Toggle(0);held=true;}}
 bool held;
 protected override void OnKeyUp(KeyEventArgs e){int k=e.KeyValue-65;if(k>=0&&k<3)keys&=~(1<<k);if(e.KeyCode==Keys.Space)held=false;}
}



