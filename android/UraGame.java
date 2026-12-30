package org.pocketv3;

import android.graphics.*;
import android.os.SystemClock;
import android.view.*;
import android.widget.*;

public final class UraGame extends StandaloneGame {
 static {System.loadLibrary("ura");}
 static native int init(byte[] rom);
 static native boolean snapshot(byte[] data,boolean load);
 static native void step(int ms,int mask,byte[] lcd,short[] sound);
 final byte[] lcd=new byte[970];
 boolean accepts(int id){return id==55;}
 String title(){return "Uratama JP";}
 String controls(){return "A   Select     B   Confirm     C   Back";}
 int startCore(byte[] rom){return init(rom);}
 boolean transfer(byte[] bytes,boolean load){return snapshot(bytes,load);}
 int advance(int ms,int mask){step(ms,mask,lcd,pcm);return ms*32;}
 View makeShell(){return new Shell();}

 final class Shell extends FrameLayout {
  final Bitmap photo=ui.asset("ura.jpg",1);
  final Bitmap screen=Bitmap.createBitmap(32,30,Bitmap.Config.ARGB_8888);
  final Bitmap[] icons=new Bitmap[10];
  final int[] pixels=new int[960],cx={145,197,249};
  final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
  final Path edge=new Path();
  final RectF rect=new RectF();
  float scale,left,top;
  Shell(){
   super(UraGame.this);setWillNotDraw(false);
   edge.moveTo(110,114);edge.cubicTo(157,60,230,60,280,114);
   edge.cubicTo(339,157,367,275,338,349);
   edge.cubicTo(286,473,109,466,57,349);
   edge.cubicTo(36,305,36,226,64,166);
   edge.lineTo(51,99);edge.lineTo(42,96);edge.lineTo(37,68);
   edge.lineTo(16,53);edge.lineTo(38,38);edge.lineTo(44,11);
   edge.lineTo(69,23);edge.lineTo(99,21);edge.lineTo(92,51);
   edge.lineTo(100,84);edge.lineTo(98,90);edge.close();
   // Use the actual printed symbols from the photograph, with a transparent surround.
   int[] x={124,160,196,230,264,126,160,197,231,266};
   for(int i=0;i<10;i++){
    icons[i]=Bitmap.createBitmap(24,19,Bitmap.Config.ARGB_8888);
    for(int j=0;j<19;j++)for(int k=0;k<24;k++){
     int pixel=photo.getPixel(x[i]-12+k,(i<5?187:331)+j);
     int a=Math.max(0,Math.min(255,(91-Color.red(pixel))*5));
     icons[i].setPixel(k,j,Color.argb(a,15,54,115));
    }
   }
   addButtons(this);
  }
  @Override protected void onLayout(boolean change,int l,int t,int r,int b){
   scale=Math.min(getWidth()/370f,getHeight()/462f);
   left=getWidth()/2f-188*scale;top=getHeight()/2f-225*scale;
   for(int i=0;i<3;i++){
    int x=Math.round(left+cx[i]*scale),y=Math.round(top+(i==1?408:396)*scale);
    int w=Math.round(25*scale);
    getChildAt(i).layout(x-w,y-w,x+w,y+w);
   }
  }
  @Override protected void onDraw(Canvas c){
   c.save();c.translate(left,top);c.scale(scale,scale);c.clipPath(edge);
   paint.setColor(Color.WHITE);paint.setFilterBitmap(true);
   rect.set(0,0,512,452);c.drawBitmap(photo,null,rect,paint);
   paint.setColor(0xffc4d9dd);
   rect.set(109,183,284,355);c.drawRoundRect(rect,12,12,paint);
   for(int i=0;i<960;i++)pixels[i]=lcd[i]==0?0xffc4d9dd:0xff103778;
   screen.setPixels(pixels,0,32,0,0,32,30);paint.setFilterBitmap(false);
   rect.set(131,207,262,330);c.drawBitmap(screen,null,rect,paint);
   paint.setFilterBitmap(true);
   for(int i=0;i<10;i++){
    float x=129+(i%5)*33.6f,y=i<5?197:341;
    paint.setAlpha(lcd[960+i]==0?65:255);rect.set(x-13,y-10,x+13,y+10);
    c.drawBitmap(icons[i],null,rect,paint);
   }
   c.restore();
  }
 }
}
