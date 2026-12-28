package org.pocketv3;

import android.app.*;
import android.appwidget.*;
import android.content.*;
import android.graphics.*;
import android.os.*;
import android.util.AtomicFile;
import android.view.View;
import android.widget.RemoteViews;
import java.io.*;
import java.util.concurrent.*;

public final class TamaWidget extends AppWidgetProvider {
 static final ExecutorService queue=Executors.newSingleThreadExecutor();
 static SharedPreferences prefs(Context c){return c.getSharedPreferences("pet_widgets",0);}
 static int[] ids(Context c){return AppWidgetManager.getInstance(c).getAppWidgetIds(new ComponentName(c,TamaWidget.class));}
 static AtomicFile frame(Context c,int model){return new AtomicFile(new File(c.getFilesDir(),"widget-"+model+".png"));}
 static synchronized void write(Context c,int model,Bitmap b){
  AtomicFile f=frame(c,model);FileOutputStream stream=null;
  try{stream=f.startWrite();if(!b.compress(Bitmap.CompressFormat.PNG,100,stream))throw new IOException();f.finishWrite(stream);}
  catch(IOException ex){f.failWrite(stream);android.util.Log.w("TamaWidget","Snapshot failed",ex);}
 }
 public static void capture(View v,int model){
  if(v==null||v.getWidth()<1||v.getHeight()<1)return;
  Context c=v.getContext().getApplicationContext();
  boolean needed=false;
  for(int widget:ids(c))if(prefs(c).getInt("pet"+widget,-1)==model){needed=true;break;}
  if(!needed)return;
  float scale=Math.min(360f/v.getWidth(),440f/v.getHeight());
  Bitmap b=Bitmap.createBitmap(Math.max(1,Math.round(scale*v.getWidth())),Math.max(1,Math.round(scale*v.getHeight())),Bitmap.Config.ARGB_8888);
  Canvas canvas=new Canvas(b);canvas.scale(scale,scale);v.draw(canvas);
  int left=b.getWidth(),right=-1,top=b.getHeight(),bottom=-1;
  int[] line=new int[b.getWidth()];
  for(int y=0;y<b.getHeight();y++){
   b.getPixels(line,0,line.length,0,y,line.length,1);
   for(int x=0;x<line.length;x++)if((line[x]>>>24)>32){left=Math.min(left,x);right=Math.max(right,x);top=Math.min(top,y);bottom=y;}
  }
  if(right<left||top>bottom)return;
  Bitmap crop=Bitmap.createBitmap(b,left,top,right-left+1,bottom-top+1);
  int epoch=LivePet.epoch;queue.execute(()->{if(epoch!=LivePet.epoch)return;
   write(c,model,crop);
   for(int id:ids(c))if(prefs(c).getInt("pet"+id,-1)==model)new Handler(Looper.getMainLooper()).post(()->{if(epoch==LivePet.epoch&&!LivePet.playing(id)&&prefs(c).getInt("pet"+id,-1)==model)update(c,id,crop);});
  });
 }
 static void imageOnly(Context c,int id,Bitmap bitmap){
  RemoteViews rv=new RemoteViews(c.getPackageName(),R.layout.tama_widget);
  rv.setImageViewBitmap(R.id.toy,bitmap);
  AppWidgetManager.getInstance(c).partiallyUpdateAppWidget(new int[]{id},rv);
 }
 static void update(Context c,int id,Bitmap bitmap){
  if(bitmap==null)bitmap=LivePet.liveFrame(id);
  int model=prefs(c).getInt("pet"+id,-1);
  RemoteViews rv=new RemoteViews(c.getPackageName(),R.layout.tama_widget);
  if(bitmap==null&&model>=0)try(FileInputStream f=frame(c,model).openRead()){bitmap=BitmapFactory.decodeStream(f);}catch(IOException ignored){}
  if(bitmap!=null)rv.setImageViewBitmap(R.id.toy,bitmap);
  rv.setContentDescription(R.id.toy,"Open "+prefs(c).getString("name"+id,"TamaDroid"));
  Intent launch=new Intent(c,Library.class).setAction("org.pocketv3.PLAY."+id)
    .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK|Intent.FLAG_ACTIVITY_CLEAR_TOP).putExtra("openPet",model);
  rv.setOnClickPendingIntent(R.id.toy,PendingIntent.getActivity(c,id,launch,PendingIntent.FLAG_UPDATE_CURRENT|PendingIntent.FLAG_IMMUTABLE));
  int[] keys={R.id.ka,R.id.kb,R.id.kc,R.id.toggle};
  boolean playing=LivePet.playing(id);
  rv.setTextViewText(R.id.toggle,playing?"Ⅱ":"▶");
  rv.setContentDescription(R.id.toggle,playing?"Pause":"Play");
  for(int i=0;i<4;i++){
   int action=i==3&&playing?4:i;
   Intent cmd=new Intent(c,LivePet.class).putExtra("widget",id).putExtra("key",action);
   rv.setOnClickPendingIntent(keys[i],PendingIntent.getForegroundService(c,id*8+action,cmd,PendingIntent.FLAG_UPDATE_CURRENT|PendingIntent.FLAG_IMMUTABLE));
  }
  AppWidgetManager.getInstance(c).updateAppWidget(id,rv);
 }
 @Override public void onUpdate(Context c,AppWidgetManager m,int[] list){for(int id:list)update(c,id,null);}
 @Override public void onDeleted(Context c,int[] list){for(int id:list)if(LivePet.playing(id))LivePet.take();for(int id:list)prefs(c).edit().remove("pet"+id).remove("name"+id).apply();}
 @Override public void onRestored(Context c,int[] old,int[] next){
  SharedPreferences p=prefs(c);
  for(int i=0;i<old.length;i++)p.edit().putInt("pet"+next[i],p.getInt("pet"+old[i],-1)).putString("name"+next[i],p.getString("name"+old[i],"TamaDroid")).apply();
 }
 public static final class Configure extends Library {
  int widget;
  @Override protected void onCreate(Bundle b){
   widget=getIntent().getIntExtra(AppWidgetManager.EXTRA_APPWIDGET_ID,-1);
   setResult(RESULT_CANCELED);
   super.onCreate(b);
   AppWidgetProviderInfo info=AppWidgetManager.getInstance(this).getAppWidgetInfo(widget);
   if(info==null||!new ComponentName(this,TamaWidget.class).equals(info.provider))finish();
  }
  void assign(int model,Bitmap initial,String title){
   if(LivePet.playing(widget))LivePet.take();prefs(this).edit().putInt("pet"+widget,model).putString("name"+widget,title).apply();
   if(!frame(this,model).getBaseFile().exists())write(this,model,initial);
   update(this,widget,null);
   setResult(RESULT_OK,new Intent().putExtra(AppWidgetManager.EXTRA_APPWIDGET_ID,widget));finish();
  }
 }
}