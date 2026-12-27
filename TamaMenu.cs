using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Reflection;
using System.Windows.Forms;

// One skin for native WinForms menus. Windows still handles focus, screen edges,
// keyboard navigation, nested menus, dismissal and accessibility.
sealed class TamaMenu : ToolStripRenderer {
 static readonly Color Ink=Color.FromArgb(52,49,95),Cream=Color.FromArgb(255,252,243),
 Pink=Color.FromArgb(255,221,234),Mint=Color.FromArgb(213,246,240),
 Gold=Color.FromArgb(255,218,121),Rose=Color.FromArgb(160,51,95);
 static readonly Font Normal=new Font("Segoe UI",10,FontStyle.Bold);
 static readonly Font Heading=new Font("Segoe UI",13,FontStyle.Bold);
 static readonly Font Small=new Font("Segoe UI",9,FontStyle.Bold);
 static readonly Bitmap Mascot=Load();
 static Bitmap Load(){
  using(var s=Assembly.GetExecutingAssembly().GetManifestResourceStream("Mametchi"))
  using(var src=Image.FromStream(s))return new Bitmap(src,100,100);
 }
 static GraphicsPath Round(int x,int y,int w,int h,int radius){
  var p=new GraphicsPath();int d=Math.Min(radius*2,Math.Min(w,h));
  p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d,y,d,d,270,90);
  p.AddArc(x+w-d,y+h-d,d,d,0,90);p.AddArc(x,y+h-d,d,d,90,90);p.CloseFigure();return p;
 }
 static void Box(Graphics g,Color c,int x,int y,int w,int h,int r){
  using(var path=Round(x,y,w,h,r))using(var brush=new SolidBrush(c))g.FillPath(brush,path);
 }
 static void TextAt(Graphics g,string text,Font f,Color c,int x,int y,int w,int h,bool right){
  var flags=TextFormatFlags.VerticalCenter|TextFormatFlags.SingleLine|TextFormatFlags.NoPrefix|TextFormatFlags.EndEllipsis|TextFormatFlags.NoPadding;
  TextRenderer.DrawText(g,text,f,new Rectangle(x,y,w,h),c,flags|(right?TextFormatFlags.Right:TextFormatFlags.Left));
 }
 static int Top(ToolStrip m){return m is ContextMenuStrip?34:0;}
 static void Shape(ToolStrip menu){
  int t=Top(menu),w=menu.Width,h=menu.Height;
  if(w<80||h<t+35)return;
  Region shape;
  using(var path=Round(0,t,w,h-t,20))shape=new Region(path);
  if(t!=0){
   // Silhouette follows the actual artwork, including the gap between the ears.
   for(int y=0;y<t;y++){
    int start=-1;
    for(int x=0;x<=100;x++){
     bool solid=x<100&&Mascot.GetPixel(x,y+10).A>85;
     if(solid&&start<0)start=x;
     if(!solid&&start>=0){shape.Union(new Rectangle(w-108+start,y,x-start,1));start=-1;}
    }
   }
  }
  var old=menu.Region;menu.Region=shape;if(old!=null)old.Dispose();
 }
 sealed class Spacer:ToolStripLabel{
  public Spacer(int height){AutoSize=false;Size=new Size(4,height);Margin=Padding.Empty;Enabled=false;}
  protected override void OnPaint(PaintEventArgs e){}
 }
 public static void Style(ToolStripDropDownMenu m,string title){
  bool root=m is ContextMenuStrip;m.SuspendLayout();
  m.Text=title;m.Font=Normal;m.ShowImageMargin=false;m.ShowCheckMargin=false;
  m.BackColor=Cream;m.Renderer=new TamaMenu();m.DropShadowEnabled=false;
  
  int width=root?266:200;
  foreach(ToolStripMenuItem item in m.Items){
   item.Padding=new Padding(8,7,8,7);
   string value=item.Tag as string;
   width=Math.Max(width,TextRenderer.MeasureText(item.Text,Normal).Width+70+
    (value==null?0:TextRenderer.MeasureText(value,Small).Width+12));
   if(item.HasDropDownItems)Style((ToolStripDropDownMenu)item.DropDown,item.Text);
  }
  m.Padding=Padding.Empty;m.MinimumSize=new Size(width,0);
  m.ResumeLayout(true);m.PerformLayout();
  int extra=Math.Max(0,width-m.Items[0].Width);
  foreach(ToolStripMenuItem row in m.Items)row.Padding=new Padding(8,7,8+extra,7);
  m.Items.Insert(0,new Spacer(root?82:6));m.Items.Add(new Spacer(6));
  m.SizeChanged+=delegate{Shape(m);};m.Opened+=delegate{Shape(m);};
  Shape(m);
 }
 protected override void OnRenderToolStripBackground(ToolStripRenderEventArgs e){
  var g=e.Graphics;var m=e.ToolStrip;int w=m.Width,t=Top(m);
  g.SmoothingMode=SmoothingMode.AntiAlias;
  g.Clear(Cream);
  Box(g,Color.FromArgb(238,135,170),0,t,w,m.Height-t,20);
  Box(g,Cream,3,t+3,w-6,m.Height-t-6,17);
  if(t>0){
   Box(g,Pink,9,t+8,w-18,36,15);
   TextAt(g,m.Text,Heading,Ink,23,t+7,w-110,36,false);
   g.InterpolationMode=InterpolationMode.HighQualityBicubic;
   var state=g.Save();g.SetClip(new Rectangle(0,0,w,t+44),CombineMode.Intersect);
   g.DrawImageUnscaled(Mascot,w-108,-10);g.Restore(state);

  }
 }
 protected override void OnRenderToolStripBorder(ToolStripRenderEventArgs e){}
 protected override void OnRenderArrow(ToolStripArrowRenderEventArgs e){}
 protected override void OnRenderItemCheck(ToolStripItemImageRenderEventArgs e){}
 protected override void OnRenderMenuItemBackground(ToolStripItemRenderEventArgs e){}
 protected override void OnRenderItemText(ToolStripItemTextRenderEventArgs e){
  var i=(ToolStripMenuItem)e.Item;var g=e.Graphics;
  int w=i.Width,h=i.Height;
  bool close=i.Text=="Close",hot=i.Selected||i.Pressed;
  g.SmoothingMode=SmoothingMode.AntiAlias;
  Box(g,hot?Gold:close?Pink:i.Checked?Color.FromArgb(231,222,255):Mint,9,2,w-18,h-4,12);
  var color=!i.Enabled?Color.Gray:close?Rose:Ink;
  int end=w-22;
  if(i.HasDropDownItems){
   using(var pen=new Pen(Ink,2)){
    g.DrawLines(pen,new[]{new Point(w-30,h/2-4),new Point(w-26,h/2),new Point(w-30,h/2+4)});
   }
   end-=18;
  }
  var detail=i.Tag as string;
  if(detail!=null){
   int d=TextRenderer.MeasureText(detail,Small).Width;
   TextAt(g,detail,Small,Rose,end-d,0,d,h,true);end-=d+8;
  }
  if(i.Checked){
   using(var pen=new Pen(Rose,2.2f))g.DrawLines(pen,new[]{new Point(18,h/2),new Point(22,h/2+4),new Point(29,h/2-4)});
  }
  int left=i.Owner is ContextMenuStrip?23:36;
  TextAt(g,i.Text,Normal,color,left,0,end-left,h,false);
 }
}

