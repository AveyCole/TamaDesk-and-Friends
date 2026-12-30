package org.pocketv3;
import android.graphics.*;
import android.view.*;
import android.widget.*;
import android.view.accessibility.AccessibilityNodeInfo;
import java.util.Arrays;

/** Photographs, display rectangles and button coordinates shared with TamaDesk. */
final class ColorShell extends FrameLayout {
 static final int[][] FIT={
  {99,92,78,70,161,168,129,161,18,1,182,199},
  {101,92,79,71,160,167,130,160,16,1,184,199},
  {100,93,79,71,161,168,130,161,17,1,183,199},
  {100,89,73,73,155,162,127,155,22,7,178,194},
  {100,90,74,73,155,162,127,155,20,6,180,194},
  {101,90,72,74,154,160,127,154,26,11,176,189},
  {101,93,79,72,161,168,130,161,18,1,183,199},
  {99,89,73,72,155,162,126,155,20,7,178,194},
  {100,93,79,71,161,168,130,161,17,1,183,199},
  {100,98,85,70,162,168,127,162,15,0,185,200},
  {82,98,85,53,162,168,103,162,14,0,185,200},
  {83,98,85,55,162,168,105,162,14,0,185,200},
  {79,103,88,52,164,170,98,165,21,0,179,200},
  {99,103,82,70,170,176,130,170,15,0,185,200},
  {87,90,92,58,159,167,115,159,15,0,185,200},
  {89,89,94,56,159,167,114,159,15,0,185,200},
  {100,96,72,72,165,172,126,165,20,6,180,195},
  {101,94,75,73,164,171,128,165,18,4,182,198},
  {101,94,74,73,164,170,128,164,18,4,182,196},
  {100,90,73,72,160,167,127,160,20,6,179,195},
  {100,94,74,73,164,171,127,164,20,5,180,195},
  {100,90,73,72,159,165,126,159,19,5,180,195},
  {100,94,74,73,164,170,126,164,22,8,178,193},
  {100,107,72,68,157,162,132,157,20,7,180,193},
  {98,111,75,64,163,169,132,163,12,1,185,199}
 };
 final ColorGame game;
 final WaveGame wave;
 final int[] f;
 final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.FILTER_BITMAP_FLAG);
 final RectF lcd=new RectF();
 final Path path=new Path();
 final float[] x,y;
 float scale,dx,dy;
 ColorShell(ColorGame g){this(g,g,null);}
 ColorShell(WaveGame w){this(w,null,w);}
 private ColorShell(android.app.Activity g,ColorGame color,WaveGame w){
  super(g);game=color;wave=w;int skin=Library.shell(w==null?game.model:49);f=FIT[skin];
  x=new float[]{f[3],f[0],f[6]};y=new float[]{f[4],f[5],f[7]};
  Bitmap photo=new Pastel(g).asset("on"+skin+".img",1);
  BitmapShader shader=new BitmapShader(photo,Shader.TileMode.CLAMP,Shader.TileMode.CLAMP);
  Matrix mat=new Matrix();mat.setScale(200f/photo.getWidth(),200f/photo.getHeight());shader.setLocalMatrix(mat);paint.setShader(shader);
  float h=f[11]-f[9],cx=(f[8]+f[10])/2f,cy=f[9]+h*.56f;
  for(int j=0;j<256;j++){
   double t=j*Math.PI/128;float v=(float)Math.sin(t);
   float u=cx+(float)Math.cos(t)*(f[10]-f[8])*.5f*(1+.052f*v),b=cy+v*h*(v<0?.56f:.44f);
   if(j==0)path.moveTo(u,b);else path.lineTo(u,b);
  }
  path.close();float half=f[2]*.5f+1;
  lcd.set(f[0]-half,f[1]-half,f[0]+half,f[1]+half);
  setWillNotDraw(false);setMotionEventSplittingEnabled(true);
  if(w!=null){w.addButtons(this);return;}
  for(int i=0;i<3;i++){
   final int key=i;Button b=new Button(g);
   b.setBackground(null);b.setStateListAnimator(null);b.setContentDescription("Button "+"ABC".charAt(i));
   b.setOnClickListener(v->game.taps[key]=120);
   b.setOnTouchListener((v,e)->{
    int action=e.getActionMasked();
    if(action==MotionEvent.ACTION_DOWN){game.keys|=1<<key;game.taps[key]=120;v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);}
    else if(action==MotionEvent.ACTION_UP||action==MotionEvent.ACTION_CANCEL)game.keys&=~(1<<key);
    else return true;
    invalidate();return true;
   });
   addView(b,new LayoutParams(1,1));
  }
 }
 @Override protected void onLayout(boolean change,int l,int t,int r,int b){
  scale=Math.min(getWidth()*.95f/(f[10]-f[8]),getHeight()*.96f/(f[11]-f[9]));
  dx=getWidth()*.5f-(f[8]+f[10])*.5f*scale;dy=getHeight()*.5f-(f[9]+f[11])*.5f*scale;
  int radius=Math.round(13*scale);
  for(int i=0;i<3;i++){int px=Math.round(dx+x[i]*scale),py=Math.round(dy+y[i]*scale);getChildAt(i).layout(px-radius,py-radius,px+radius,py+radius);}
 }
 final Paint press=new Paint(Paint.ANTI_ALIAS_FLAG),screen=new Paint();
 @Override protected void onDraw(Canvas c){
  c.save();c.translate(dx,dy);c.scale(scale,scale);c.drawPath(path,paint);
  screen.setFilterBitmap(false);c.drawBitmap(wave==null?game.lcd:wave.lcd,null,lcd,screen);
  press.setColor(0x60462168);for(int i=0;i<3;i++)if(((wave==null?game.keys:wave.held)&(1<<i))!=0)c.drawCircle(x[i],y[i],8,press);
  c.restore();
 }
}