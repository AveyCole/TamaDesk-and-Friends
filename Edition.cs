using System;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Windows.Forms;

sealed class Edition : Form {
 const string dll="editions.dll";
 [DllImport(dll)] static extern int edition_boot(int id,byte[] rom,int length,string save);
 [DllImport(dll)] static extern int edition_tick(int ms,int buttons);
 [DllImport(dll)] static extern IntPtr edition_screen();
 [DllImport(dll)] static extern int edition_pcm([Out] short[] data,int count);
 [DllImport(dll)] static extern int edition_save();
 [DllImport(dll)] static extern void edition_close();
 static readonly int[][] dimensions={
  new[]{1051,1051,320,332,405,406,382,853,522,881,664,853},
  new[]{461,461,139,118,178,185,161,357,228,372,293,357},
  new[]{512,452,109,183,175,172,145,396,197,408,249,396},
  new[]{750,750,235,291,277,260,278,652,371,676,465,652},
  new[]{1200,1200,375,390,447,463,710,739,710,503,486,503,486,739,600,981}
 };
 public static string Photo(int id){return new[]{"v7go","v7friends","ura","mini","smart","smart"}[id-68];}
 readonly Timer timer=new Timer{Interval=15};
 readonly Stopwatch watch=Stopwatch.StartNew();
 readonly Bitmap screen=new Bitmap(128,128,PixelFormat.Format16bppRgb565);
 readonly Buzzer audio=new Buzzer();
 readonly short[] pcm=new short[2048], pixels=new short[16384];
 readonly Image shell;
 readonly int[] f;
 int keyboard,mouse,tap;long last,saved,until;bool paused,muted;
 public Edition(int id,string input,string home){
  string name=Path.GetFileNameWithoutExtension(input);
  f=dimensions[Math.Min(id-68,4)];
  using(var stream=Assembly.GetExecutingAssembly().GetManifestResourceStream(Photo(id)))shell=new Bitmap(stream);
  byte[] data=File.ReadAllBytes(input);
  if(edition_boot(id,data,data.Length,Path.Combine(home,name+".sav"))==0)throw new InvalidDataException("Could not open "+name+". Check the firmware and save.");
  Text="TamaDesk  /  "+name;Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
  DoubleBuffered=true;StartPosition=FormStartPosition.CenterScreen;BackColor=Color.White;
  ClientSize=new Size(510,510*f[1]/f[0]);MinimumSize=new Size(260,260);
  ResizeRedraw=true;
  var menu=new ContextMenuStrip();
  var pause=new ToolStripMenuItem("Pause"){CheckOnClick=true};
  pause.CheckedChanged+=delegate{paused=pause.Checked;};
  var mute=new ToolStripMenuItem("Mute"){CheckOnClick=true};
  mute.CheckedChanged+=delegate{muted=mute.Checked;};
  menu.Items.Add(pause);menu.Items.Add(mute);
  menu.Items.Add("Save and close",null,delegate{Close();});
  TamaMenu.Style(menu,"TamaDesk");ContextMenuStrip=menu;
  KeyDown+=(s,e)=>{int k="ABCDE".IndexOf((char)e.KeyCode);if(k>=0){keyboard|=1<<k;Press(1<<k);}else if(e.KeyCode==Keys.Space)pause.PerformClick();};
  KeyUp+=(s,e)=>{int k="ABCDE".IndexOf((char)e.KeyCode);if(k>=0)keyboard&=~(1<<k);};
  MouseUp+=delegate{mouse=0;};Deactivate+=delegate{mouse=keyboard=tap=0;};
  timer.Tick+=Step;timer.Start();
 }
 void Press(int bit){tap|=bit;until=watch.ElapsedMilliseconds+100;}
 float ScaleFactor(){return Math.Min(ClientSize.Width/(float)f[0],ClientSize.Height/(float)f[1]);}
 protected override void OnMouseDown(MouseEventArgs e){
  if(e.Button!=MouseButtons.Left)return;
  float s=ScaleFactor(),x=(e.X-ClientSize.Width/2f)/s+f[0]/2f,y=(e.Y-ClientSize.Height/2f)/s+f[1]/2f;
  if(f.Length==16&&x>=f[2]&&x<f[2]+f[4]&&y>=f[3]&&y<f[3]+f[5])
   mouse=y<f[3]+f[5]/2?(x<f[2]+f[4]/2?4:2):(x<f[2]+f[4]/2?8:1);
  else for(int j=6;j<f.Length;j+=2)if(Math.Pow(x-f[j],2)+Math.Pow(y-f[j+1],2)<Math.Pow(f[0]*.065,2)){mouse=1<<((j-6)/2);break;}
  Press(mouse);
 }
 void Step(object sender,EventArgs args){
  long now=watch.ElapsedMilliseconds;int dt=(int)Math.Min(now-last,64);last=now;
  if(paused||dt<=0)return;
  if(now>until)tap=0;
  if(edition_tick(dt,keyboard|mouse|tap)==0){timer.Stop();MessageBox.Show(this,"Emulation stopped. Your previous save is still available.");return;}
  audio.Play(pcm,edition_pcm(pcm,pcm.Length),muted);
  Marshal.Copy(edition_screen(),pixels,0,pixels.Length);
  var b=screen.LockBits(new Rectangle(0,0,128,128),ImageLockMode.WriteOnly,screen.PixelFormat);
  try{Marshal.Copy(pixels,0,b.Scan0,pixels.Length);}finally{screen.UnlockBits(b);}
  if(now-saved>=15000){saved=now;if(edition_save()==0)Text="TamaDesk  /  Save failed";}
  Invalidate();
 }
 protected override void OnPaint(PaintEventArgs e){
  float s=ScaleFactor();var g=e.Graphics;
  g.TranslateTransform((ClientSize.Width-s*f[0])/2,(ClientSize.Height-s*f[1])/2);g.ScaleTransform(s,s);
  g.DrawImage(shell,0,0,f[0],f[1]);
  g.InterpolationMode=System.Drawing.Drawing2D.InterpolationMode.NearestNeighbor;
  g.PixelOffsetMode=System.Drawing.Drawing2D.PixelOffsetMode.Half;
  g.DrawImage(screen,f[2],f[3],f[4],f[5]);
 }
 protected override void OnFormClosing(FormClosingEventArgs e){
  if(timer.Enabled&&edition_save()==0&&MessageBox.Show(this,"Could not save. Close anyway?","TamaDesk",MessageBoxButtons.YesNo)!=DialogResult.Yes)e.Cancel=true;
  base.OnFormClosing(e);
 }
 protected override void OnFormClosed(FormClosedEventArgs e){
  timer.Stop();timer.Dispose();edition_close();audio.Dispose();shell.Dispose();screen.Dispose();base.OnFormClosed(e);
 }
}
