package org.pocketv3;

import android.graphics.*;
import android.os.SystemClock;
import android.view.*;
import android.widget.*;

public final class MiniGame extends StandaloneGame {
 static {System.loadLibrary("mini");}
 static native int init(byte[] rom);
 static native boolean snapshot(byte[] data,boolean load);
 static native void step(int ms,int mask,byte[] lcd,short[] sound);
 final byte[] lcd=new byte[256];
 boolean accepts(int id){return id==56;}
 String title(){return "Mini 2017";}
 String controls(){return "A   Select     B   Confirm     C   Back";}
 int startCore(byte[] rom){return init(rom);}
 boolean transfer(byte[] bytes,boolean load){return snapshot(bytes,load);}
 int advance(int ms,int mask){step(ms,mask,lcd,pcm);return ms*32;}
 View makeShell(){return new Shell();}

 final class Shell extends FrameLayout {
  final Bitmap photo=ui.asset("mini.jpg",1);
  final Bitmap panel=Bitmap.createBitmap(16,16,Bitmap.Config.ARGB_8888);
  final int[] pixels=new int[256],cx={278,371,465};
  final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
  final Path edge=new Path();
  final RectF rect=new RectF();
  float scale,left,top;
  Shell(){
   super(MiniGame.this);setWillNotDraw(false);
   edge.moveTo(327,65);edge.cubicTo(179,96,82,277,82,451);
   edge.cubicTo(82,613,210,746,372,746);
   edge.cubicTo(532,746,660,617,660,451);
   edge.cubicTo(660,277,565,96,422,65);
   edge.cubicTo(421,-15,327,-15,327,65);edge.close();
   addButtons(this);
  }
  @Override protected void onLayout(boolean change,int l,int t,int r,int b){
   scale=Math.min(getWidth()/640f,getHeight()/780f);
   left=getWidth()/2f-372*scale;top=getHeight()/2f-375*scale;
   for(int i=0;i<3;i++){
    int x=Math.round(left+cx[i]*scale),y=Math.round(top+(i==1?676:652)*scale);
    int w=Math.round(45*scale);
    getChildAt(i).layout(x-w,y-w,x+w,y+w);
   }
  }
  @Override protected void onDraw(Canvas c){
   c.save();c.translate(left,top);c.scale(scale,scale);c.clipPath(edge);
   paint.setColor(Color.WHITE);paint.setFilterBitmap(true);
   rect.set(0,0,750,750);c.drawBitmap(photo,null,rect,paint);
   paint.setColor(0xffdee4c3);rect.set(235,291,512,551);
   c.drawRoundRect(rect,16,16,paint);
   for(int i=0;i<256;i++)pixels[i]=lcd[i]==0?0xffdee4c3:0xff252837;
   panel.setPixels(pixels,0,16,0,0,16,16);paint.setFilterBitmap(false);
   rect.set(252,300,494,542);c.drawBitmap(panel,null,rect,paint);
   c.restore();
  }
 }
}
