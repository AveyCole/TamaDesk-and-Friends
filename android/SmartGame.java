package org.pocketv3;

import android.graphics.*;
import android.os.SystemClock;
import android.view.*;
import android.widget.*;
import java.nio.ShortBuffer;

/** Smart's display is four touch pads. The single physical key wakes the toy. */
public final class SmartGame extends StandaloneGame {
 static { System.loadLibrary("smart"); }
 private static native boolean init(byte[] rom,int id);
 private static native int size();
 private static native boolean snapshot(byte[] data,boolean load);
 private static native int step(int ms,int mask,short[] screen,short[] sound);
 Watch watch;
 final short[] pixels=new short[128*128];
 final ShortBuffer source=ShortBuffer.wrap(pixels);
 boolean accepts(int id){return id==53||id==54;}
 String title(){return model==54?"Smart JP":"Smart EN";}
 String controls(){return "Tap or swipe the screen. Press the center button to wake.";}
 int startCore(byte[] rom){return init(rom,model)?size():0;}
 int snapshotSize(){return size();}
 boolean transfer(byte[] bytes,boolean load){return snapshot(bytes,load);}
 int advance(int ms,int mask){watch.invalidate();return step(ms,mask,pixels,pcm);}
 View makeShell(){
  LinearLayout col=ui.box(true);
  watch=new Watch();col.addView(watch,new LinearLayout.LayoutParams(-1,0,1));
  TextView shake=ui.choice("Shake",Pastel.lilac,()->pulse[5]=SystemClock.uptimeMillis()+600);
  LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,-2);
  p.setMargins(ui.d(16),0,ui.d(16),ui.d(4));col.addView(shake,p);
  return col;
 }
 final class Watch extends View {
  final Bitmap photo=ui.asset("smart.jpg",1);
  final Bitmap panel=Bitmap.createBitmap(128,128,Bitmap.Config.RGB_565);
  final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
  final Path edge=new Path(),window=new Path();
  final RectF device=new RectF(0,0,1200,1200),screen=new RectF(375,390,822,853);
  float left,top,scale;
  Watch(){
   super(SmartGame.this);
   setContentDescription("Smart touch screen and center button");
   edge.moveTo(600,75);edge.cubicTo(360,78,176,282,166,570);
   edge.cubicTo(140,910,340,1126,600,1126);
   edge.cubicTo(874,1126,1052,906,1033,570);
   edge.cubicTo(1017,295,853,75,600,75);edge.close();
   window.addRoundRect(screen,24,24,Path.Direction.CW);
  }
  @Override protected void onSizeChanged(int w,int h,int oldW,int oldH){
   scale=Math.min(w/930f,h/1090f);left=w/2f-600*scale;top=h/2f-600*scale;
  }
  @Override protected void onDraw(Canvas c){
   c.save();c.translate(left,top);c.scale(scale,scale);c.clipPath(edge);
   paint.setFilterBitmap(true);c.drawBitmap(photo,null,device,paint);
   source.rewind();panel.copyPixelsFromBuffer(source);paint.setFilterBitmap(false);
   c.clipPath(window);c.drawBitmap(panel,null,screen,paint);c.restore();
  }
  int key(float x,float y){
   if(Math.abs(x-600)<114&&Math.abs(y-981)<100)return 4;
   if(!screen.contains(x,y))return -1;
   if(y<screen.centerY())return x<screen.centerX()?2:1;
   return x<screen.centerX()?3:0;
  }
  @Override public boolean onTouchEvent(MotionEvent event){
   int action=event.getActionMasked();
   if(action==MotionEvent.ACTION_UP||action==MotionEvent.ACTION_CANCEL){held=0;return true;}
   int next=0;
   for(int i=0;i<event.getPointerCount();i++){
    if(action==MotionEvent.ACTION_POINTER_UP&&event.getActionIndex()==i)continue;
    int k=key((event.getX(i)-left)/scale,(event.getY(i)-top)/scale);
    if(k>=0)next|=1<<k;
   }
   if(next!=held){
    long now=SystemClock.uptimeMillis();
    for(int i=0;i<5;i++){
     if((next&(1<<i))!=0)pulse[i]=now+(i==4?140:90);
     else if(next!=0)pulse[i]=0;
    }
    if((next&16)!=0)performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
    held=next;
   }
   return true;
  }
 }
}
