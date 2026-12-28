using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using System.IO;
using System.Reflection;
partial class Pocket {
 static Image Sheet(int n){return Image.FromStream(Assembly.GetExecutingAssembly().GetManifestResourceStream("Shells"+n+".png"));}
 static Image[] sheets={Sheet(1),Sheet(2)};
 // Coordinates measured on each supplied sheet, in pixels. Centre of screen, width, centre button, button spacing, top, bottom.
 static int[,] d={
 {106,146,119,106,244,35,15,268},{317,146,117,317,244,35,16,269},{539,146,118,539,244,36,16,269},{756,146,119,756,244,35,16,269},{972,146,119,972,244,35,16,269},
 {118,416,121,118,515,35,286,539},{390,416,117,391,513,35,287,537},{660,416,117,661,513,35,287,537},{931,416,121,931,513,35,287,538},
 {122,686,119,122,782,35,556,807},{330,686,118,330,783,36,555,808},{539,686,117,539,783,36,556,808},{753,686,119,754,783,36,556,808},{974,684,117,974,780,36,554,805},
 {113,955,119,114,1055,36,826,1079},{322,955,115,321,1052,36,827,1077},{538,955,118,538,1054,36,826,1079},{754,955,119,754,1054,36,825,1078},{966,961,111,966,1056,34,839,1079},
 {102,152,113,103,245,34,27,268},{320,152,111,321,244,33,27,268},{534,152,111,533,245,34,27,268},{752,152,112,751,245,34,27,268},{968,152,113,968,245,34,27,268},
 {104,422,112,105,515,34,298,539},{320,422,112,320,515,34,297,539},{534,422,111,535,515,34,298,539},{752,423,111,752,517,34,299,540},{970,409,120,970,508,36,277,533},
 {109,679,123,110,778,37,546,806},{330,681,121,331,780,37,546,806},{539,678,122,539,778,37,545,806},{757,680,120,757,778,36,546,806},{970,678,117,971,775,35,548,804},
 {108,959,116,108,1054,35,830,1077},{325,958,117,325,1053,35,825,1075},{539,958,117,539,1054,35,828,1076},{754,958,116,754,1054,35,829,1077},{964,961,109,964,1052,32,839,1074}};
 static double[,] hd={
{2,448.25,619.61,4.2067}, // 22
{1,450.21,615.97,4.2039}, // 18
{3,452.46,616.53,4.2095}, // 22
{4,454.56,613.25,4.1854}, // 24
{5,457.14,616.26,4.2058}, // 24
{6,453.78,615.42,4.2058}, // 21
{7,606.28,737.80,5.0354}, // 29
{8,606.62,738.48,5.0422}, // 27
{9,612.73,737.45,5.0424}, // 25
{10,617.47,737.79,5.0390}, // 29
{11,259.84,287.64,1.9639}, // 25
{12,266.62,290.36,1.9824}, // 28
{13,262.64,290.36,1.9824}, // 26
{14,272.46,286.24,1.9823}, // 25
{15,434.54,605.57,4.1539}, // 22
{16,357.92,488.65,3.3650}, // 24
{17,442.38,603.68,4.1456}, // 23
{18,444.20,607.19,4.1678}, // 17
{19,216.26,319.11,2.1056}, // 21
{20,216.26,321.28,2.1072}, // 22
{21,220.24,321.28,2.1072}, // 22
{22,216.41,321.43,2.1072}, // 24
{23,458.34,669.40,4.3854}, // 18
{24,458.65,669.09,4.3792}, // 17
{25,458.47,669.66,4.3952}, // 25
{26,458.93,669.59,4.3887}, // 24
{27,304.00,452.69,2.9705}, // 21
{28,311.34,457.66,2.9833}, // 21
{29,353.52,368.99,2.6498}, // 29
{30,351.45,366.15,2.6210}, // 52
{31,350.22,371.96,2.6301}, // 24
{32,352.00,362.82,2.6245}, // 32
};
 Image photo;
 RectangleF Source(float x,float y,float w,float h){
 if(skin>=32)return new RectangleF(x,y,w,h);
 float s=(float)hd[skin,3];
 return new RectangleF((float)hd[skin,1]+(x-d[skin,0])*s,(float)hd[skin,2]+(y-d[skin,1])*s,w*s,h*s);}
 static int Count=d.GetLength(0);
 int skin; Bitmap shell; float zoom=1;
void ResizeShell(float factor){
 var area=Screen.FromControl(this).WorkingArea;
 zoom=Math.Min(factor,Math.Min((area.Height-10)/540f,(area.Width-10)/440f));
 ClientSize=new Size((int)(440*zoom),(int)(540*zoom));
 if(Visible){Top=Math.Max(area.Top,Math.Min(Top,area.Bottom-Height));Left=Math.Max(area.Left,Math.Min(Left,area.Right-Width));}
 Switch(skin);
}
 string prefs {get{return Path.Combine(Path.GetDirectoryName(save),second?"shell2.txt":"shell.txt");}}
 static string[] names={"Neon stripes","Bubbles","Ice pops","Rainbow","Graffiti","Love","Blue glitter","Aqua","Daisies","Heart glitter","Strawberry","Music","Candy","Galaxy","Black stars","Sunburst","Pastel","Hot pink","Clover","Peach","Clouds","Blue hearts","Citrus","Bows","Moon","Cow print","Red swirl","Star","Cherries","Planets","Sky","Hibiscus","Anniversary","City","Blue friends","Forest","Sky friends","Pink friends","Pink glitter"};
 internal static void TraceShell(GraphicsPath path){
 path.StartFigure();path.AddBezier(220,10,342,10,430,170,430,320);
 path.AddBezier(430,320,430,440,334,530,220,530);
 path.AddBezier(220,530,106,530,10,440,10,320);
 path.AddBezier(10,320,10,252,23,193,38,151);
 path.AddLine(38,151,38,54);path.AddBezier(38,54,38,12,96,12,98,54);
 path.AddLine(98,54,98,72);path.AddBezier(98,72,133,32,177,10,220,10);path.CloseFigure();
 }
 void Switch(int n){
 if(photo!=null&&skin<32)photo.Dispose();
 skin=(n+Count)%Count;
 photo=skin<32?Image.FromStream(Assembly.GetExecutingAssembly().GetManifestResourceStream("Photo"+(int)hd[skin,0])):sheets[1]; if(shell!=null)shell.Dispose();
 shell=new Bitmap(ClientSize.Width,ClientSize.Height);
 using(var g=Graphics.FromImage(shell)){g.Clear(BackColor);g.ScaleTransform(zoom,zoom);g.PixelOffsetMode=PixelOffsetMode.HighQuality;g.InterpolationMode=InterpolationMode.HighQualityBicubic;
 int w=d[skin,7]-d[skin,6],x=d[skin,0],top=d[skin,6];
 using(var path=new GraphicsPath()){
 TraceShell(path);g.SetClip(path);
 g.DrawImage(photo,new RectangleF(0,0,440,540),Source(x-w*220f/520,top-w*10f/520,w*440f/520,w*540f/520),GraphicsUnit.Pixel);}
 }
 Text="TamaDesk  /  "+names[skin]; Invalidate();
 }
 float K{get{return 520f/(d[skin,7]-d[skin,6]);}}
 float Y(int y){return 10+(y-d[skin,6])*K;}
 PointF Btn(int i){return new PointF(220+(d[skin,3]-d[skin,0]+(i-1)*d[skin,5])*K,Y(d[skin,4])-(i==1?0:9*K));}
 ContextMenuStrip MakeMenu(){
 var menu=new ContextMenuStrip();IRMenu(menu);
 var transfers=new ToolStripMenuItem("Save transfer");menu.Items.Add(transfers);
#if PORTABLE
 menu.Items.Add("Pi sync",null,delegate{OpenPi();});
#endif
 menu.Items.Add("Friends",null,delegate{OpenFriends();});
 transfers.DropDownItems.Add("Send save",null,delegate{Handoff(true);});
 transfers.DropDownItems.Add("Receive save",null,delegate{Handoff(false);});
 var list=new ToolStripMenuItem("Shells");menu.Items.Add(list);
 var sizeMenu=new ToolStripMenuItem("Size");list.DropDownItems.Add(sizeMenu);
 list.DropDownItems.Add("Next shell",null,delegate{Switch(skin+1);}).Tag="→";
 foreach(int percent in new[]{75,100,125,150}){int v=percent;var option=new ToolStripMenuItem(v+"%",null,delegate{ResizeShell(v/100f);});option.Checked=Math.Abs(zoom-v/100f)<0.005f;sizeMenu.DropDownItems.Add(option);}
 for(int i=0;i<Count;i++){
  int id=i;
  var item=new ToolStripMenuItem((i+1)+"   "+names[i],null,delegate{Switch(id);});
  item.Checked=i==skin;
  list.DropDownItems.Add(item);
 }
 menu.Items.Add(pause?"Resume":"Pause",null,delegate{Toggle(0);}).Tag="Space";
 var rate=new ToolStripMenuItem("Speed");menu.Items.Add(rate);
 rate.Tag=Rate(clock.ElapsedMilliseconds)!=speed?"1× IR  /  "+speed+"×":speed+"×";
 foreach(int value in new[]{1,2,4}){
  int multiplier=value;
  var entry=new ToolStripMenuItem(multiplier+"×",null,delegate{speed=multiplier;});
  entry.Checked=speed==multiplier;rate.DropDownItems.Add(entry);
 }
 menu.Items.Add(mute?"Enable sound":"Mute",null,delegate{Toggle(2);});
 menu.Items.Add(care?"Care alerts    On":"Care alerts    Off",null,delegate{SetCare(!care);});
 menu.Items.Add("Minimize",null,delegate{WindowState=FormWindowState.Minimized;});
 menu.Items.Add("Close",null,delegate{Close();});TamaMenu.Style(menu,"TamaDesk");return menu;}
 void MenuAt(Point pos){
  var menu=MakeMenu();
  menu.Closed+=delegate{if(IsHandleCreated)BeginInvoke(new Action(menu.Dispose));else menu.Dispose();};
  menu.Show(this,pos);
 }
 Point drag;bool moving;
 protected override void OnMouseDown(MouseEventArgs e){
 if(e.Button==MouseButtons.Right){MenuAt(e.Location);return;}
 for(int i=0;i<3;i++){var p=Btn(i);if(Math.Abs(e.X/zoom-p.X)<29&&Math.Abs(e.Y/zoom-p.Y)<29){mouse=1<<i;Tap(i);Capture=true;return;}}
 drag=e.Location;moving=true;Capture=true;}
 protected override void OnMouseMove(MouseEventArgs e){if(moving&&Capture){Left+=e.X-drag.X;Top+=e.Y-drag.Y;}}
 protected override void OnMouseUp(MouseEventArgs e){moving=false;mouse=0;Capture=false;}
 protected override void OnMouseWheel(MouseEventArgs e){Switch(skin+Math.Sign(e.Delta));}
 // Reuse the original photographed LCD segment masks from the console ports.
 // Lazy initialization also lets the 3DS shell exporter use this class without the Windows resource.
 static class Symbols {
  internal static readonly Bitmap[,] Images=new Bitmap[10,2];
  static Symbols(){
   using(var reader=new StreamReader(Assembly.GetExecutingAssembly().GetManifestResourceStream("LcdSymbols"))){
    string line;
    do {line=reader.ReadLine();if(line==null)throw new InvalidDataException("Missing mark30");}
    while(!line.Contains("mark30[10][720]"));
    for(int i=0;i<10;i++){
     if(reader.ReadLine().Trim()!="{")throw new InvalidDataException("Invalid LCD symbol");
     var dim=Images[i,0]=new Bitmap(30,24);
     var lit=Images[i,1]=new Bitmap(30,24);
     for(int y=0;y<24;y++){
      var row=reader.ReadLine().Split(',');
      for(int x=0;x<30;x++){
       int a=byte.Parse(row[x]);
       dim.SetPixel(x,y,Color.FromArgb((a*55+127)/255,32,40,40));
       lit.SetPixel(x,y,Color.FromArgb(a,32,40,40));
      }
     }
     if(reader.ReadLine().Trim()!="},")throw new InvalidDataException("Incomplete LCD symbol");
    }
   }
  }
 }
 protected override void OnPaint(PaintEventArgs e){
 if(shell==null)return;Graphics g=e.Graphics;g.DrawImageUnscaled(shell,0,0);g.ScaleTransform(zoom,zoom);
 float cy=Y(d[skin,1]),w=d[skin,2]*K;
 var area=new RectangleF(220-w/2,cy-w/2,w,w);
 using(var face=new LinearGradientBrush(area,Color.FromArgb(192,206,182),Color.FromArgb(224,230,203),65f)){
 g.FillRectangle(face,area);}
 using(var ink=new SolidBrush(Color.FromArgb(32,40,40)))
 using(var off=new SolidBrush(Color.FromArgb(23,111,123,99))){
 // Use shared device-pixel edges, even at fractional zoom and LCD offsets.
 var transform=g.Save();
 g.ResetTransform();
 int top=(int)Math.Round((cy-90)*zoom);
 for(int row=0;row<30;row++){
  int bottom=(int)Math.Round((cy-90+(row+1)*6)*zoom);
  int left=(int)Math.Round(124*zoom);
  for(int col=0;col<32;){
   bool dark=lcd[row*32+col]>0;
   do{col++;}while(col<32&&(lcd[row*32+col]>0)==dark);
   int right=(int)Math.Round((124+col*6)*zoom);
   g.FillRectangle(dark?ink:off,left,top,right-left,bottom-top);
   left=right;
  }
  top=bottom;
 }
 g.Restore(transform);
 // Keep a clear gutter around the 192 x 180 dot matrix at every shell size.
 float band=w/2-90, h=Math.Min(30f,band-4), iconW=h*1.25f;
 var oldInterpolation=g.InterpolationMode;
 var oldPixelOffset=g.PixelOffsetMode;
 g.InterpolationMode=InterpolationMode.HighQualityBicubic;
 g.PixelOffsetMode=PixelOffsetMode.Half;
 for(int i=0;i<10;i++){
  float x=220+(i%5-2)*w/5,y=cy+(i<5?-1:1)*(90+band/2);
  g.DrawImage(Symbols.Images[i,lcd[960+i]>0?1:0],new RectangleF(x-iconW/2,y-h/2,iconW,h));
 }
 g.InterpolationMode=oldInterpolation;
 g.PixelOffsetMode=oldPixelOffset;
 if(pause){g.FillRectangle(ink,201,cy-21,13,42);g.FillRectangle(ink,226,cy-21,13,42);}}
 for(int i=0;i<3;i++)if(((keys|mouse)&(1<<i))!=0){var point=Btn(i);using(var shade=new SolidBrush(Color.FromArgb(105,0,0,0)))g.FillEllipse(shade,point.X-16,point.Y-16,32,32);}
 }
}


