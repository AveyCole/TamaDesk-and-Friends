package org.pocketv3;

import android.app.*;
import android.content.*;
import android.content.res.ColorStateList;
import android.graphics.*;
import android.graphics.drawable.*;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.util.*;

public final class Pastel {
 public static final int ink=0xff39345f,pink=0xffffdce8,mint=0xffc6f2e9,cream=0xfffffbef,lilac=0xffebe4ff,rose=0xffae3266,lemon=0xffffedbf;
 public final Activity a;
 public Pastel(Activity a){this.a=a;}
 public int d(int n){return Math.round(a.getResources().getDisplayMetrics().density*n);}
 public GradientDrawable shape(int color,int radius){
  GradientDrawable g=new GradientDrawable();g.setColor(color);g.setCornerRadius(d(radius));return g;
 }
 public void pill(TextView t,int color,int size){
  t.setBackgroundTintList(null);t.setStateListAnimator(null);t.setElevation(0);t.setAllCaps(false);
  t.setBackground(new RippleDrawable(ColorStateList.valueOf(0x287653a8),shape(color,18),null));
  t.setTextColor(ink);t.setTextSize(size);t.setTypeface(Typeface.create("sans-serif-medium",Typeface.BOLD));t.setGravity(Gravity.CENTER);
  t.setPadding(d(8),d(7),d(8),d(7));t.setMinHeight(d(46));t.setMinWidth(0);
 }
 public TextView text(String s,int size,int color){
  TextView t=new TextView(a);t.setText(s);t.setTextColor(color);t.setTextSize(size);t.setTypeface(Typeface.create("sans-serif-medium",Typeface.BOLD));t.setGravity(Gravity.CENTER_VERTICAL);return t;
 }
 public LinearLayout box(boolean vertical){
  LinearLayout l=new LinearLayout(a);l.setOrientation(vertical?1:0);l.setGravity(Gravity.CENTER_VERTICAL);return l;
 }
 public void add(LinearLayout l,View v,int h,int gap){
  LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,h<0?h:d(h));p.topMargin=d(gap);l.addView(v,p);
 }
 public void split(LinearLayout l,View v,int h){
  LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(0,h<0?h:d(h),1);p.setMargins(d(3),d(3),d(3),d(3));l.addView(v,p);
 }
 public void paper(View v){
  v.setBackground(new Drawable(){
   final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
   public void draw(Canvas c){
    c.drawColor(0xffb0ede4);p.setColor(0xffeffff9);
    for(int y=d(6),r=0;y<getBounds().height();y+=d(16),r++)
     for(int x=d((r%2)*8+4);x<getBounds().width();x+=d(16))c.drawCircle(x,y,d(1),p);
   }
   public void setAlpha(int a){}public void setColorFilter(ColorFilter f){}public int getOpacity(){return PixelFormat.OPAQUE;}
  });
  Window w=a.getWindow();w.getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR|View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR);
  w.setStatusBarColor(0xffb0ede4);w.setNavigationBarColor(0xffb0ede4);
 }
 public Bitmap asset(String path,int sample){
  try(InputStream in=a.getAssets().open(path)){BitmapFactory.Options o=new BitmapFactory.Options();o.inSampleSize=sample;return BitmapFactory.decodeStream(in,null,o);}catch(IOException e){return null;}
 }
 public ImageView photo(Bitmap bitmap,int radius){
  ImageView v=new ImageView(a);v.setImageBitmap(bitmap);v.setScaleType(ImageView.ScaleType.FIT_CENTER);
  v.setBackground(null);return v;
 }
 public static Path outline(float w,float h,boolean antenna){
  Path p=new Path();
  if(antenna){
   p.moveTo(50,1);p.cubicTo(77,1,98,32,98,60);p.cubicTo(98,82,76,99,50,99);p.cubicTo(24,99,2,82,2,60);
   p.cubicTo(2,47,5,35,9,27);p.lineTo(9,9);p.cubicTo(9,1,22,1,22,9);p.lineTo(22,14);p.cubicTo(31,5,40,1,50,1);
  }else{
   p.moveTo(50,1);p.cubicTo(77,1,99,27,99,56);p.cubicTo(99,84,78,99,50,99);
   p.cubicTo(22,99,1,84,1,56);p.cubicTo(1,27,23,1,50,1);
  }
  p.close();Matrix mat=new Matrix();mat.setScale(w/100,h/100);p.transform(mat);return p;
 }
 public Bitmap cut(Bitmap b,RectF crop,boolean antenna){
  int w=108,h=132;
  Bitmap out=Bitmap.createBitmap(w,h,Bitmap.Config.ARGB_8888);
  Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.FILTER_BITMAP_FLAG);
  BitmapShader shader=new BitmapShader(b,Shader.TileMode.CLAMP,Shader.TileMode.CLAMP);
  Matrix m=new Matrix();m.setRectToRect(crop,new RectF(0,0,w,h),Matrix.ScaleToFit.FILL);shader.setLocalMatrix(m);paint.setShader(shader);
  new Canvas(out).drawPath(outline(w,h,antenna),paint);
  // Remove only nearly white pixels connected to the outside of the silhouette.
  int[] px=new int[w*h],queue=new int[w*h];out.getPixels(px,0,w,0,0,w,h);
  int tail=0;for(int i=0;i<px.length;i++)if((px[i]>>>24)==0)queue[tail++]=i;
  int[] steps={1,-1,w,-w};
  for(int q=0;q<tail;q++)for(int step:steps){
   int i=queue[q]+step;if(i<0||i>=px.length)continue;int v=px[i];
   if((v>>>24)!=0&&Color.red(v)>247&&Color.green(v)>247&&Color.blue(v)>247){px[i]=0;queue[tail++]=i;}
  }
  out.setPixels(px,0,w,0,0,w,h);return out;
 }
 public Bitmap thumbnail(int i,String[] bounds){
  Bitmap b=asset(i>=26?"on"+Library.shell(i)+".img":i<9?"on"+i+".img":"classic"+(i-10)+".img",i<13?4:1);
  if(b==null)return null;
  float z=b.getWidth()/(i<9?132f:200f);
  int[] box=i>=26?ColorShell.FIT[Library.shell(i)]:null;
  RectF r=i>=26?new RectF(box[8],box[9],box[10],box[11]):i<9?(i==5?new RectF(16,6,116,126):i==3||i==4||i==7?new RectF(13,4,118,129):new RectF(10,0,122,132)):
    new RectF(Float.parseFloat(bounds[0]),Float.parseFloat(bounds[1]),Float.parseFloat(bounds[2]),Float.parseFloat(bounds[3]));
  return cut(b,new RectF(r.left*z,r.top*z,r.right*z,r.bottom*z),false);
 }
 public LinearLayout header(String title,String sub){
  LinearLayout h=box(false);h.setBackground(shape(pink,22));h.setPadding(d(9),d(7),d(8),d(7));
  ImageView art=photo(asset("mametchi.png",2),0);art.setBackground(null);art.setClipToOutline(false);
  h.addView(art,d(58),d(62));
  LinearLayout words=box(true);words.setPadding(d(6),0,0,0);
  words.addView(text(title,22,ink));if(!sub.isEmpty())words.addView(text(sub,13,rose));
  h.addView(words,new LinearLayout.LayoutParams(0,-2,1));
  TextView stars=text("✦",23,0xffe879a4);stars.setPadding(0,0,d(7),0);h.addView(stars);return h;
 }
 public void bar(LinearLayout box,Button b){
  paper(box);pill(b,pink,17);
  LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,d(56));p.setMargins(d(16),d(6),d(16),d(14));box.addView(b,p);
 }
 public TextView choice(String s,int color,Runnable fn){
  TextView t=text(s,16,ink);pill(t,color,16);t.setOnClickListener(v->fn.run());return t;
 }
 public Bitmap preview(int i,String[] row){
  float top=Float.parseFloat(row[6]),bottom=Float.parseFloat(row[7]);
  int sample=i<32?4:1;
  Bitmap b=asset(i<32?((int)Float.parseFloat(row[8]))+".img":"Shells2.png",sample);
  if(b==null)return null;
  float k=Float.parseFloat(row[11])/sample;
  float x=i<32?Float.parseFloat(row[9])/sample:Float.parseFloat(row[0]);
  float y=i<32?Float.parseFloat(row[10])/sample+(top-Float.parseFloat(row[1]))*k:top;
  int h=(int)((bottom-top)*k),w=Math.round(h*.82f);
  int left=Math.max(0,Math.round(x-w/2f)),t=Math.max(0,Math.round(y));
  Bitmap crop=Bitmap.createBitmap(b,left,t,Math.min(w,b.getWidth()-left),Math.min(h,b.getHeight()-t));
  return cut(crop,new RectF(0,0,crop.getWidth(),crop.getHeight()),true);
 }
 public void show(String title,String sub,String[] names,String[][] skins,int selected,EditText field,DialogInterface.OnClickListener click){
  Dialog dialog=new Dialog(a);dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);
  LinearLayout card=box(true);GradientDrawable bg=shape(cream,29);bg.setStroke(d(4),mint);card.setBackground(bg);
  card.setPadding(d(14),d(14),d(14),d(14));card.addView(header(title,sub));
  if(field!=null){field.setBackground(shape(Color.WHITE,15));field.setPadding(d(15),d(12),d(15),d(12));field.setTextColor(ink);field.setHintTextColor(0xff766d86);field.setSingleLine();add(card,field,-2,9);}
  ScrollView sc=new ScrollView(a);sc.setVerticalScrollBarEnabled(false);LinearLayout items=box(true);sc.addView(items);
  LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2,1);card.addView(sc,lp);
  int[] colors={mint,lilac,pink,lemon};
  LinearLayout row=null;
  for(int i=0;i<names.length;i++){
   final int n=i;
   Runnable act=()->{dialog.dismiss();click.onClick(dialog,n);};
   if(skins==null){
    TextView t=choice(names[i],colors[(i+i/4)%4],act);
    t.setGravity(Gravity.CENTER_VERTICAL);t.setPadding(d(18),d(8),d(14),d(8));
    if(names.length>=6){
     if(i%2==0){row=box(false);add(items,row,-2,i==0?6:1);}
     t.setGravity(Gravity.CENTER);t.setPadding(d(6),d(6),d(6),d(6));t.setMaxLines(2);
     t.setAutoSizeTextTypeUniformWithConfiguration(12,16,1,2);split(row,t,58);
    }else add(items,t,-2,6);
   }else{
    if(i%3==0){row=box(false);add(items,row,-2,i==0?6:0);}
    LinearLayout tile=box(true);tile.setGravity(Gravity.CENTER);tile.setPadding(d(2),d(6),d(2),d(4));
    GradientDrawable tilebg=shape(i==selected?pink:colors[(i/3)%4],16);
    if(i==selected)tilebg.setStroke(d(2),0xffed709c);
    tile.setBackground(tilebg);tile.setOnClickListener(v->act.run());
    tile.addView(photo(preview(i,skins[i]),12),d(54),d(66));
    TextView label=text(names[i],12,ink);label.setGravity(Gravity.CENTER);label.setMaxLines(2);tile.addView(label,-1,d(36));split(row,tile,-2);
   }
  }
  add(card,choice("Back",pink,dialog::dismiss),-2,8);
  dialog.setContentView(card);dialog.show();Window w=dialog.getWindow();w.setBackgroundDrawableResource(android.R.color.transparent);
  w.setDimAmount(.34f);w.setLayout(Math.min(d(410),a.getResources().getDisplayMetrics().widthPixels-d(24)),-2);
  w.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
  if(skins!=null&&selected>2)sc.post(()->sc.scrollTo(0,items.getChildAt(selected/3).getTop()));
 }
 public void menu(String title,String sub,String[] labels,DialogInterface.OnClickListener fn){show(title,sub,labels,null,-1,null,fn);}
}