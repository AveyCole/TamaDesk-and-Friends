using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Windows.Forms;
using System.Linq;
using System.Threading;
partial class Library:Form {
 [DllImport("pocket_on.dll",CallingConvention=CallingConvention.Cdecl)]static extern void pocket_on_run();
 static string home=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"TamaDeskLocal");
 static string archive="";
 static string[] colors=Read("color");
 static string[] Read(string name){using(var s=new StreamReader(Assembly.GetExecutingAssembly().GetManifestResourceStream(name)))return s.ReadToEnd().Trim().Split('\n');}
 static string[] english=Read("allModels").Skip(10).Take(6).ToArray();
 static int[] translations={25,24,23,21,22,20};
 bool englishMeets;
 int Version(int n){return englishMeets&&n>=3&&n<=8?translations[n-3]:n;}
 static string[] classics={"P1","P1 JP","P2 JP","Angel","Mothra","Morino","Umino","Genjintch","TamaOtch","Yasashii"};
 static string[] titles={"Wonder Garden","Magic","Fairy","Sweets","Sanrio","Pastel","Magical","Fantasy","Fairy"};
 static void Locate(){
 if(File.Exists(archive))return;
 using(var f=new OpenFileDialog{Filter="Tamagotchi ROM archive|*.zip"}){if(f.ShowDialog()!=DialogResult.OK)throw new OperationCanceledException();archive=f.FileName;File.WriteAllText(Path.Combine(home,"archive.txt"),archive);}}
 static string LoadCart(string row){
 var a=row.Trim().Split(',');string folder=Path.Combine(home,"roms");Directory.CreateDirectory(folder);
 string dest=Path.Combine(folder,a[0]);if(File.Exists(dest))using(var f=File.OpenRead(dest))if(Hash(f)==a[1])return dest;
 Locate();using(var zip=ZipFile.OpenRead(archive)){
 var e=zip.GetEntry(a[0])??zip.Entries.FirstOrDefault(x=>x.Name.Equals(a[0],StringComparison.OrdinalIgnoreCase));if(e==null){archive="";Locate();using(var replacement=ZipFile.OpenRead(archive)){if(!replacement.Entries.Any(x=>x.Name.Equals(a[0],StringComparison.OrdinalIgnoreCase)))throw new Exception("Missing "+a[0]);}return LoadCart(row);}if(e.Length!=(a[0].StartsWith("ON")||a[0].StartsWith("Meets")?8388608:524288))throw new Exception("Missing "+a[0]);
 using(var m=new MemoryStream()){using(var f=e.Open())f.CopyTo(m);m.Position=0;if(Hash(m)!=a[1])throw new Exception("Unknown version of "+a[0]);File.WriteAllBytes(dest,m.ToArray());}}
 return dest;}
 static string Hash(Stream s){using(var h=SHA256.Create())return BitConverter.ToString(h.ComputeHash(s)).Replace("-","");}
 [STAThread]static void Main(string[] args){
 try{
 PrepareCores();
 if(args.Length==3&&args[0]=="--model"&&args[2]=="--smoke")home=Path.Combine(Path.GetTempPath(),"TamaSmoke");
 Directory.CreateDirectory(home);string prefs=Path.Combine(home,"archive.txt");if(File.Exists(prefs))archive=File.ReadAllText(prefs);
 if(args.Length==0){Application.EnableVisualStyles();Application.Run(new Library());return;}
 if(args[0]=="--friends"){Application.EnableVisualStyles();Friends.ShowFor(null,null);if(Application.OpenForms.Count>0)Application.Run(Application.OpenForms[0]);return;}
 if(args[0]=="--model"){
 int n=int.Parse(args[1]);
 if(n>=20&&n<=25){
  bool available;using(var gate=new Mutex(true,"PocketTamaColor",out available)){
   if(!available)throw new Exception("Close the other color Tama before starting Meets.");
   int skin=3+Array.IndexOf(translations,n);string rom=LoadCart(english[n-20]);
   Application.EnableVisualStyles();Application.Run(new Portable(skin,rom,home,titles[skin]+" • English",n));}return;}
 if(n>=10){Locate();Environment.SetEnvironmentVariable("POCKET_ZIP",archive);Classic.Main(new[]{(n-10).ToString()});return;}
 if(n==9){Environment.SetEnvironmentVariable("POCKET_V3_ROM",LoadCart("ConnectionV3EN.bin,7F4DA8DC89D3843B42B3BA73B9311989332706978AF5367B5EF041C365A1902F"));Pocket.Main(new string[0]);return;}
 bool own;using(var gate=new Mutex(true,"PocketTamaColor",out own)){if(!own)throw new Exception("An ON or Meets window is already open. Use File > Open ROM or close it before changing models.");
 string cart=LoadCart(colors[n]);
#if PORTABLE
 if(args.Length==3&&args[2]=="portable"){Application.Run(new Portable(n,cart,home,titles[n]));return;}
#endif
 Environment.SetEnvironmentVariable("TG18_HOME",home);Environment.SetEnvironmentVariable("POCKET_ON_IMAGE",cart);pocket_on_run();}return;}
 if(args[0]=="--preview"){Application.EnableVisualStyles();using(var f=new Library())using(var img=new Bitmap(f.Width,f.Height)){f.StartPosition=FormStartPosition.Manual;f.Location=new Point(-4000,-4000);f.ShowInTaskbar=false;f.Show();f.PerformLayout();f.DrawToBitmap(img,new Rectangle(0,0,f.Width,f.Height));img.Save(args[1]);}return;}
 Pocket.Main(args);
 }catch(OperationCanceledException){}catch(Exception ex){if(args.Length==2&&args[0]=="--preview"){File.WriteAllText(args[1]+".error",ex.ToString());return;}MessageBox.Show(ex.Message,"TamaDesk");}}
}
partial class Library {
 static Color Hex(string s){return ColorTranslator.FromHtml("#"+s);}
 static readonly Color Ink=Hex("34315F"),Mint=Hex("AAF0E4"),Cream=Hex("FFFCF3"),Rose=Hex("AC3966"),Pink=Hex("FFDFEA");
 const int W=736,H=674;
 float scale;
 static GraphicsPath Round(float x,float y,float w,float h,float r){
  var p=new GraphicsPath();float d=r*2;
  p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d,y,d,d,270,90);
  p.AddArc(x+w-d,y+h-d,d,d,0,90);p.AddArc(x,y+h-d,d,d,90,90);p.CloseFigure();return p;
 }
 static void Box(Graphics g,Color c,float x,float y,float w,float h,float r){
  using(var b=new SolidBrush(c))using(var path=Round(x,y,w,h,r))g.FillPath(b,path);
 }
 static void LabelAt(Graphics g,string label,float x,float y,float size,Color color,bool center){
  using(var f=new Font("Segoe UI",size,FontStyle.Bold,GraphicsUnit.Pixel))
  using(var brush=new SolidBrush(color))using(var fmt=new StringFormat()){
   fmt.Alignment=center?StringAlignment.Center:StringAlignment.Near;
   fmt.LineAlignment=StringAlignment.Center;fmt.FormatFlags=StringFormatFlags.NoWrap;
   g.DrawString(label,f,brush,x,y,fmt);
  }
 }
 static Bitmap Picture(string name,int size){
  using(var s=Assembly.GetExecutingAssembly().GetManifestResourceStream(name))
  using(var image=Image.FromStream(s)){
   var result=new Bitmap(size,size);
   using(var g=Graphics.FromImage(result)){
    g.InterpolationMode=InterpolationMode.HighQualityBicubic;g.PixelOffsetMode=PixelOffsetMode.Half;
    if(name.StartsWith("skin")){
     var layout=Read("layout")[int.Parse(name.Substring(4))].Trim().Split(',').Select(int.Parse).ToArray();
     int w=(layout[2]-layout[0])*size/(layout[3]-layout[1]);g.TranslateTransform((size-w)/2,0);
     Classic.PaintCase(g,image,layout,w,size);
    }else if(name=="Photo1"){
     // Match the live Bubbles shell crop. The wide product photo includes a chain.
     float unit=size/540f;
     g.TranslateTransform(50*unit,0);g.ScaleTransform(unit,unit);
     using(var path=new GraphicsPath()){Pocket.TraceShell(path);g.SetClip(path);}
     float pixel=253f*4.2039f/520f;
     g.DrawImage(image,new RectangleF(0,0,440,540),
       new RectangleF(450.21f-220*pixel,615.97f-130*4.2039f-10*pixel,440*pixel,540*pixel),GraphicsUnit.Pixel);
    }else g.DrawImage(image,0,0,size,size);
   }
   return result;
  }
 }
 static void Quality(Graphics g){
  g.SmoothingMode=SmoothingMode.AntiAlias;g.InterpolationMode=InterpolationMode.HighQualityBicubic;
  g.TextRenderingHint=TextRenderingHint.AntiAliasGridFit;
 }
 sealed class Pick:Button {
  readonly Bitmap pic;readonly float factor;readonly int id;readonly Color fill;
  bool over,pressed;
  public Pick(int model,string name,string resource,Color tint,float z){
   id=model;Text=AccessibleName=name;factor=z;fill=tint;
   if(resource!=null)pic=Picture(resource,112);
   SetStyle(ControlStyles.UserPaint|ControlStyles.OptimizedDoubleBuffer|ControlStyles.AllPaintingInWmPaint|ControlStyles.Opaque,true);
   FlatStyle=FlatStyle.Flat;FlatAppearance.BorderSize=0;UseVisualStyleBackColor=false;
   BackColor=id<0?Pink:Cream;Cursor=Cursors.Hand;
  }
  protected override void Dispose(bool disposing){if(disposing&&pic!=null)pic.Dispose();base.Dispose(disposing);}
  protected override void OnMouseEnter(EventArgs e){base.OnMouseEnter(e);over=true;Invalidate();}
  protected override void OnMouseLeave(EventArgs e){base.OnMouseLeave(e);over=pressed=false;Invalidate();}
  protected override void OnMouseDown(MouseEventArgs e){base.OnMouseDown(e);pressed=true;Invalidate();}
  protected override void OnMouseUp(MouseEventArgs e){base.OnMouseUp(e);pressed=false;Invalidate();}
  protected override void OnPaint(PaintEventArgs e){
   var g=e.Graphics;g.Clear(BackColor);Quality(g);g.ScaleTransform(factor,factor);
   float w=Width/factor,h=Height/factor;
   bool hot=over||(Focused&&ShowFocusCues);
   float r=id<0?15:17;
   Box(g,hot?Hex("EEAE51"):Hex("DAD6E9"),0,2,w,h-2,r);
   if(pressed)g.TranslateTransform(0,2);
   Box(g,hot?Hex("FFDA79"):fill,0,0,w,h-3,r);
   if(id==-4){LabelAt(g,Text,w/2,(h-3)/2,14,Ink,true);return;}
   if(id==-3){LabelAt(g,"Friends",w/2,(h-3)/2,16,Ink,true);return;}
   if(id<0){
    using(var pen=new Pen(id==-1?Ink:Rose,2.4f)){
     pen.StartCap=pen.EndCap=LineCap.Round;
     if(id==-1)g.DrawLine(pen,10,17,21,17);
     else {g.DrawLine(pen,11,10,21,20);g.DrawLine(pen,21,10,11,20);}
    }
    return;
   }
   float mid=(h-3)/2;
   if(id==9){
    g.DrawImage(pic,12,mid-23,46,46);
    LabelAt(g,Text,66,mid,18,Ink,false);
    LabelAt(g,"39 shells     •     Virtual IR",w-151,mid,15,Ink,true);
   }else if(id>=10){
    g.DrawImage(pic,5,mid-20,40,40);
    LabelAt(g,Text,44,mid,14,Ink,false);
   }else{
    Box(g,Color.White,9,mid-21,42,42,21);
    var clip=g.Save();
    using(var path=new GraphicsPath()){path.AddEllipse(11,mid-19,38,38);g.SetClip(path,CombineMode.Intersect);}
    g.DrawImage(pic,11,mid-19,38,38);g.Restore(clip);
    LabelAt(g,Text,58,mid,17,Ink,false);
   }
  }
 }
 readonly Bitmap mascot=Picture("Mametchi",156);
 protected override void Dispose(bool disposing){if(disposing)mascot.Dispose();base.Dispose(disposing);}
 static void Heading(Graphics g,string name,string detail,int y,int offset){
  LabelAt(g,name,37,y,18,Ink,false);
  LabelAt(g,detail,offset,y+1,13,Rose,false);
 }
 static void Star(Graphics g,int x,int y,Color c){
  Box(g,c,x-7,y-2,14,4,2);Box(g,c,x-2,y-7,4,14,2);
 }
 protected override void OnPaintBackground(PaintEventArgs e){
  var g=e.Graphics;var old=g.Save();Quality(g);g.ScaleTransform(scale,scale);
  g.Clear(Mint);
  using(var b=new SolidBrush(Hex("E8FFF9")))for(int y=4;y<H;y+=16)for(int x=y%32;x<W;x+=32)g.FillEllipse(b,x,y,4,4);
  Box(g,Hex("74C7C6"),16,19,704,644,30);Box(g,Cream,16,13,704,644,30);
  Box(g,Pink,26,23,684,85,24);
  g.DrawImage(mascot,41,19,91,91);
  LabelAt(g,"TamaDesk",140,51,32,Ink,false);
  LabelAt(g,"Choose a Tama to play",142,84,16,Rose,false);
  Star(g,406,51,Hex("EE83AA"));Star(g,430,76,Hex("F7B634"));

  Heading(g,"Tamagotchi ON","English",132,187);
  Heading(g,"Meets","",231,106);
  Heading(g,"Connection","English",390,151);
  Heading(g,"Classic","Experimental",486,114);
  Box(g,Hex("EEE6FC"),36,610,664,33,16);
  LabelAt(g,"Click the Meets language to switch. Right-click a pet for Pi sync.",368,625,15,Ink,true);
  g.Restore(old);
 }
 Point? drag;
 protected override void OnMouseDown(MouseEventArgs e){if(e.Button==MouseButtons.Left&&e.Y<110*scale){drag=e.Location;Capture=true;}base.OnMouseDown(e);}
 protected override void OnMouseMove(MouseEventArgs e){if(drag.HasValue&&Capture)Location=new Point(Left+e.X-drag.Value.X,Top+e.Y-drag.Value.Y);base.OnMouseMove(e);}
 protected override void OnMouseUp(MouseEventArgs e){drag=null;Capture=false;base.OnMouseUp(e);}
 void Tile(int id,string text,int x,int y,int width,int height,string resource,Color tint){
  var button=new Pick(id,text,resource,tint,scale);
  button.Bounds=Rectangle.Round(new RectangleF(x*scale,y*scale,width*scale,height*scale));
  button.TabIndex=id<0?20-id:id;
  button.Click+=delegate{
   if(id==-3)Friends.ShowFor(this,null);else if(id==-1)WindowState=FormWindowState.Minimized;
   else if(id==-2)Close();
   else Process.Start(new ProcessStartInfo(Application.ExecutablePath,"--model "+Version(id)){UseShellExecute=false});
  };
#if PORTABLE
  if(id>=0&&id<9){var menu=new ContextMenuStrip();menu.Items.Add("Open portable pet for Pi sync",null,delegate{Process.Start(Application.ExecutablePath,"--model "+Version(id)+" portable");});TamaMenu.Style(menu,"TamaDesk");button.ContextMenuStrip=menu;}
#endif
  Controls.Add(button);
 }
 Library(){
  Text="TamaDesk";Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
  StartPosition=FormStartPosition.CenterScreen;FormBorderStyle=FormBorderStyle.None;
  DoubleBuffered=true;AutoScaleMode=AutoScaleMode.None;BackColor=Mint;
  var area=Screen.FromPoint(Cursor.Position).WorkingArea;
  scale=Math.Min(1f,Math.Min((area.Height-12f)/H,(area.Width-12f)/W));
  ClientSize=new Size((int)(W*scale),(int)(H*scale));
  using(var outline=Round(0,0,Width,Height,32*scale))Region=new Region(outline);
  string preference=Path.Combine(home,"meets-language.txt");
  englishMeets=!File.Exists(preference)||File.ReadAllText(preference).Trim()=="EN";
  var language=new Pick(-4,englishMeets?"English  ↔":"Japanese  ↔",null,Hex("E9E0FF"),scale);
  language.Bounds=Rectangle.Round(new RectangleF(112*scale,215*scale,124*scale,33*scale));language.BackColor=Cream;
  language.Click+=delegate{englishMeets=!englishMeets;language.Text=language.AccessibleName=englishMeets?"English  ↔":"Japanese  ↔";language.Invalidate();
   try{File.WriteAllText(preference,englishMeets?"EN":"JP");}catch(IOException){}
  };
  Controls.Add(language);
  Tile(-3,"Friends",461,48,128,36,null,Cream);
  Tile(-1,"Minimize",620,49,32,34,null,Cream);Tile(-2,"Close",662,49,32,34,null,Cream);
  for(int i=0;i<9;i++)Tile(i,titles[i],36+i%3*224,i<3?152:251+(i-3)/3*60,216,54,"Toy"+i,i<3?Hex("CCF4ED"):Hex("EFE8FF"));
  Tile(9,"Connection V3",36,409,664,54,"Photo1",Pink);
  for(int i=0;i<10;i++)Tile(10+i,classics[i],36+i%5*134,506+i/5*50,128,46,"skin"+i,Hex("DAF5F2"));
 }
}