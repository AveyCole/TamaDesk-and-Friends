package org.pocketv3;

import android.app.Activity;
import android.graphics.*;
import android.media.*;
import android.os.*;
import android.util.AtomicFile;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.security.MessageDigest;
import java.util.Locale;

/** Only the foreground Activity owns the T7 core. All calls run on the UI thread. */
public final class V7Game extends StandaloneGame {
 static { System.loadLibrary("v7"); }
 private static native int open(byte[] rom);
 private static native boolean state(byte[] data, boolean load);
 private static native void frame(int ms,int buttons,byte[] display,short[] sound);
 private static native void icons(int[] rows);
 final byte[] lcd=new byte[1498];
 boolean friends;
 boolean accepts(int id){friends=id==52;return id==51||friends;}
 String title(){return friends?"Tamagotchi Friends":"Tama-Go";}
 String controls(){return "A   Select     B   Confirm     C   Back";}
 int startCore(byte[] rom){return open(rom);}
 boolean transfer(byte[] bytes,boolean load){return state(bytes,load);}
 int advance(int ms,int mask){frame(ms,mask,lcd,pcm);return ms*32;}
 View makeShell(){return new Shell();}
 final class Shell extends FrameLayout {
  final Bitmap photo=ui.asset(friends?"v7friends.jpg":"v7go.jpg",1);
  final Bitmap panel=Bitmap.createBitmap(48,31,Bitmap.Config.ARGB_8888);
  final Bitmap[] art=new Bitmap[10];
  final int[] pixels=new int[1488],tone={0xffd1dabf,0xff909c83,0xff566358,0xff182422};
  final Paint pen=new Paint(Paint.ANTI_ALIAS_FLAG);
  final RectF rect=new RectF();
  final Path edge=new Path();
  final int side=friends?461:1051;
  final int[] centers=friends?new int[]{161,357,228,372,293,357}:new int[]{382,853,522,881,664,853};
  final float left=friends?139:320,top=friends?118:332,width=friends?178:405,height=friends?185:406;
  float scale,x0,y0;
  Shell(){
   super(V7Game.this);setWillNotDraw(false);
   int[] rows=new int[200];icons(rows);
   for(int i=0;i<10;i++){
    Bitmap icon=Bitmap.createBitmap(20,20,Bitmap.Config.ARGB_8888);
    for(int y=0;y<20;y++)for(int x=0;x<20;x++)if((rows[i*20+y]&(0x80000>>x))!=0)icon.setPixel(x,y,tone[3]);
    art[i]=icon;
   }
   if(friends){
    edge.moveTo(230,1);edge.cubicTo(110,1,38,155,38,256);edge.cubicTo(38,360,125,455,231,455);
    edge.cubicTo(337,455,423,360,423,256);edge.cubicTo(423,155,350,1,230,1);
   }else{
    edge.moveTo(526,4);edge.cubicTo(260,0,92,306,94,558);edge.cubicTo(95,880,280,1047,525,1047);
    edge.cubicTo(770,1047,947,880,947,558);edge.cubicTo(947,306,792,0,526,4);
   }
   edge.close();
   addButtons(this);
  }
  @Override protected void onLayout(boolean change,int l,int t,int r,int b){
   scale=Math.min((r-l)*1.1f,b-t)/side;
   x0=(getWidth()-side*scale)/2;y0=(getHeight()-side*scale)/2;
   int radius=Math.round(Math.min(side*scale*.065f,Math.max(side*scale*.056f,24*getResources().getDisplayMetrics().density)));
   for(int i=0;i<3;i++){
    int x=Math.round(x0+scale*centers[i*2]),y=Math.round(y0+scale*centers[i*2+1]);
    getChildAt(i).layout(x-radius,y-radius,x+radius,y+radius);
   }
  }
  @Override protected void onDraw(Canvas c){
   c.save();c.translate(x0,y0);c.scale(scale,scale);c.clipPath(edge);
   pen.setFilterBitmap(true);pen.setColor(Color.WHITE);rect.set(0,0,side,side);
   c.drawBitmap(photo,null,rect,pen);
   pen.setColor(tone[0]);rect.set(left,top,left+width,top+height);
   float round=friends?11:38;c.drawRoundRect(rect,round,round,pen);
   for(int i=0;i<pixels.length;i++)pixels[i]=tone[lcd[i]&3];
   panel.setPixels(pixels,0,48,0,0,48,31);
   float pitch=width/50,mx=left+pitch,my=top+(height-31*pitch)/2;
   rect.set(mx,my,mx+pitch*48,my+pitch*31);
   pen.setFilterBitmap(false);c.drawBitmap(panel,null,rect,pen);
   float d=width*.143f;
   for(int i=0;i<10;i++){
    float x=mx+(i%5+.5f)*pitch*48/5,y=top+(i<5?height*.10f:height*.90f);
    pen.setAlpha(42+71*(lcd[1488+i]&3));rect.set(x-d/2,y-d/2,x+d/2,y+d/2);
    c.drawBitmap(art[i],null,rect,pen);
   }
   c.restore();
  }
 }
}
