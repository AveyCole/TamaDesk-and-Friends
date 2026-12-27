using System;
using System.Drawing;
using System.IO;
partial class Pocket {
 [STAThread] static void PackUnused(){}
 public static void Export(){
 save=Path.GetFullPath("pack.test");
 using(var f=new Pocket()){
 f.timer.Stop();f.ResizeShell(1f);
 for(int n=0;n<Count;n++){
 f.Switch(n);
 using(var bitmap=new Bitmap(196,240))
 using(var g=Graphics.FromImage(bitmap))
 using(var w=new BinaryWriter(File.Create("romfs/"+n+".bin"))){
 g.InterpolationMode=System.Drawing.Drawing2D.InterpolationMode.HighQualityBicubic;
 g.Clear(Color.FromArgb(16,26,43));g.DrawImage(f.shell,0,0,196,240);
 w.Write((byte)Math.Round(f.Y(d[n,1])*240/540));w.Write((byte)Math.Round(d[n,2]*f.K*240/540));
 for(int j=0;j<3;j++){var pt=f.Btn(j);w.Write((byte)(pt.X*196/440));w.Write((byte)(pt.Y*240/540));}
 for(int y=0;y<240;y++)for(int x=0;x<196;x++){var v=bitmap.GetPixel(x,y);int r=v.R,b=v.B,a=v.G;if(r<8&&b<8&&a<8){r=16;a=26;b=43;}w.Write((ushort)((r>>3)<<11|(a>>2)<<5|(b>>3)));}
 }}}
 }}
class Export3DS{[STAThread]public static void Main(){Pocket.Export();}}
