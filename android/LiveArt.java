package org.pocketv3;
import android.graphics.*;
import android.content.Context;
import java.io.*;
final class LiveArt {
 int skin,model;
 Bitmap shell,lcd=Bitmap.createBitmap(128,128,Bitmap.Config.ARGB_8888);
 Bitmap[] marks;
 Paint paint=new Paint(3);
 float[] d;
 Path path=new Path();
 RectF screen=new RectF();
 static String[] row(Context ctx,String name,int n)throws IOException{
  try(BufferedReader r=new BufferedReader(new InputStreamReader(ctx.getAssets().open(name)))){
   while(n-->0)r.readLine();return r.readLine().split(",");
  }
 }
 LiveArt(Context ctx,int id)throws Exception{
  boolean color=Library.color(id);id=Library.shell(id);
  model=color?-2:id-10;
  String name="on"+id+".img";
  if(color){
   int[] f=ColorShell.FIT[id];
   float h=f[11]-f[9],cx=(f[8]+f[10])/2f,cy=f[9]+h*.56f;
  for(int j=0;j<256;j++){
   double t=j*Math.PI/128;float v=(float)Math.sin(t);
   float u=cx+(float)Math.cos(t)*(f[10]-f[8])*.5f*(1+.052f*v),b=cy+v*h*(v<0?.56f:.44f);
   if(j==0)path.moveTo(u,b);else path.lineTo(u,b);
  }
  path.close();float half=f[2]*.5f+1;
  screen.set(f[0]-half,f[1]-half,f[0]+half,f[1]+half);
  
  }else{
   skin=ctx.getSharedPreferences("Main",0).getInt("skin",1);
   String[] row=row(ctx,id==9?"skins.csv":"layout.csv",id==9?skin:model);
   if(id==9)d=Main.Marks.geometry(row);
   else {d=new float[row.length];for(int j=0;j<d.length;j++)d[j]=Float.parseFloat(row[j]);}
   name=id==9?(skin<32?(int)d[8]+".img":"Shells2.png"):"classic"+model+".img";
   if(model>=0&&model<3)try(DataInputStream f=new DataInputStream(ctx.getAssets().open("p1.marks"))){
   marks=new Bitmap[8];for(int i=0;i<8;i++){int[] px=new int[1280];for(int j=0;j<1280;j++)px[j]=(f.readUnsignedByte()<<24)|0x21312d;marks[i]=Bitmap.createBitmap(px,40,32,Bitmap.Config.ARGB_8888);}
  }
  }
  try(InputStream stream=ctx.getAssets().open(name)){shell=BitmapFactory.decodeStream(stream);}
  if(shell==null)throw new IOException();
 }
  float y(float v){return 10+(v-d[6])*520/(d[7]-d[6]);}
 Rect source(float x,float y,float w,float h){float k=d[11];float sx=skin<32?d[9]+(x-d[0])*k:x,sy=skin<32?d[10]+(y-d[1])*k:y;return new Rect(Math.round(sx),Math.round(sy),Math.round(sx+w*k),Math.round(sy+h*k));}
 Bitmap render(int[] color,byte[] pixels){
  Bitmap out=Bitmap.createBitmap(312,380,Bitmap.Config.ARGB_8888);
  Canvas c=new Canvas(out);
  if(model< -1){
   c.translate(-34,0);c.scale(1.9f,1.9f);c.clipPath(path);
   c.drawBitmap(shell,null,new RectF(0,0,200,200),paint);
   lcd.setPixels(color,0,128,0,0,128,128);c.drawBitmap(lcd,null,screen,null);
  }else if(model==-1){
   c.scale(312f/440,380f/540);
   Path p=new Path();p.moveTo(220,10);p.cubicTo(342,10,430,170,430,320);p.cubicTo(430,440,334,530,220,530);p.cubicTo(106,530,10,440,10,320);p.cubicTo(10,252,23,193,38,151);p.lineTo(38,54);p.cubicTo(38,12,96,12,98,54);p.lineTo(98,72);p.cubicTo(133,32,177,10,220,10);p.close();c.clipPath(p);
 float k=520/(d[7]-d[6]),w=d[2]*k,cy=y(d[1]);paint.setColor(Color.WHITE);c.drawBitmap(shell,source(d[0]-220/k,d[6]-10/k,440/k,540/k),new RectF(0,0,440,540),paint);
 paint.setColor(0xffced9bf);c.drawRect(220-w/2,cy-w/2,220+w/2,cy+w/2,paint);
 Main.Marks.draw(c,pixels,w,cy);
 paint.setColor(0xff23352f);for(int i=0;i<960;i++)if(pixels[i]!=0){float x=124+i%32*6,v=cy-90+i/32*6;c.drawRect(x,v,x+5.8f,v+5.8f,paint);}
 
  }else{
   boolean running=true;
   float sw=d[2]-d[0],sh=d[3]-d[1],s=Math.min(312/sw,380/sh);
   c.translate((312-sw*s)/2,(380-sh*s)/2);c.scale(s,s);
   float z=shell.getWidth()/200f;
 c.clipPath(org.pocketv3.Pastel.outline(sw,sh,false));
 c.drawBitmap(shell,new Rect(Math.round(d[0]*z),Math.round(d[1]*z),Math.round(d[2]*z),Math.round(d[3]*z)),new RectF(0,0,sw,sh),paint);
 float x=d[4]-d[0],y=d[5]-d[1],w=d[6],h=d[7];paint.setColor(0xffd4ddc2);c.drawRect(x,y,x+w,y+h,paint);paint.setColor(0xff21312d);float k=(w-3)/32;
 if(running){for(int i=0;i<512;i++){int col=i%32,row=i/32,src=model==9?(15-row)*32+(col<16?col+16:31-col):i;
 if(pixels[src]!=0){float u=x+1.5f+col*k,v=y+h/2-8*k+row*k;c.drawRect(u,v,u+k+.08f,v+k+.08f,paint);}}
 if(model<3&&marks!=null)for(int i=0;i<8;i++){
 float size=w*.16f,left=x+w*(i%4+.5f)/4-size/2,top=y+(i<4?1:h-size*.8f-1);
 paint.setAlpha(pixels[512+i]==0?64:255);c.drawBitmap(marks[i],null,new RectF(left,top,left+size,top+size*.8f),paint);paint.setAlpha(255);}}
 
  }
  return out;
 }
}