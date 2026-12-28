package org.pocketv3;
import android.app.*;
import android.content.*;
import android.os.*;
import android.util.AtomicFile;
import android.graphics.Bitmap;
import java.io.*;

public final class LivePet extends Service implements Runnable {
 static volatile int epoch;
 static LivePet current;
 static int games;
 public static int take(){if(current!=null)current.end();return epoch;}
 public static boolean enter(int generation){if(take()!=generation)return false;games++;return true;}
 public static void leave(){games--;}
 static boolean playing(int id){return current!=null&&current.widget==id;}
 Handler timer=new Handler(Looper.getMainLooper());
 int widget=-1,model;
 long last,refresh,saved,fullAt;
 int failures;
 final byte[] priorLCD=new byte[970];
 final int[] priorColor=new int[16384];
 static Bitmap liveFrame(int id){return playing(id)?current.frame:null;}
 void publish(long now){
  if(model>=26)ColorGame.runS1(0,0,color);else if(Library.color(model))ColorGame.picture(color);
  boolean full=frame==null||now>=fullAt;
  boolean changed=Library.color(model)?!java.util.Arrays.equals(color,priorColor):!java.util.Arrays.equals(pixels,priorLCD);
  if(!changed&&!full)return;
  Bitmap next=changed||frame==null?art.render(color,pixels):frame;
  try{
   if(full)TamaWidget.update(this,widget,next);
   else TamaWidget.imageOnly(this,widget,next);
   if(full)fullAt=now+4000;
   frame=next;failures=0;
   if(Library.color(model))System.arraycopy(color,0,priorColor,0,color.length);
   else System.arraycopy(pixels,0,priorLCD,0,pixels.length);
  }catch(RuntimeException ex){
   // A launcher or Binder failure should not stop emulation.
   fullAt=0;refresh=now+Math.min(4000,500L<<Math.min(3,failures++));
   android.util.Log.w("LivePet","Retrying widget frame",ex);
  }
 }
 int[] taps=new int[3],color=new int[16384];
 byte[] pixels=new byte[970],state;
 AtomicFile file;
 LiveArt art;
 Bitmap frame;
 BroadcastReceiver off=new BroadcastReceiver(){public void onReceive(Context c,Intent i){end();}};
 public IBinder onBind(Intent i){return null;}
 public void onCreate(){
  super.onCreate();
  registerReceiver(off,new IntentFilter(Intent.ACTION_SCREEN_OFF));
  getSystemService(NotificationManager.class).createNotificationChannel(new NotificationChannel("pet","Live Tama",NotificationManager.IMPORTANCE_LOW));
 }
 void show(int id){
  PendingIntent pause=PendingIntent.getService(this,0,new Intent(this,LivePet.class).putExtra("widget",id).putExtra("key",4),PendingIntent.FLAG_UPDATE_CURRENT|PendingIntent.FLAG_IMMUTABLE);
  startForeground(942,new Notification.Builder(this,"pet").setSmallIcon(R.drawable.pocket).setContentTitle("My Tama is playing").setContentText("Tap to pause and save").setOngoing(true).setContentIntent(pause).build());
 }
 boolean hasWidget(int id){for(int w:TamaWidget.ids(this))if(w==id)return true;return false;}
 public int onStartCommand(Intent intent,int flags,int n){
  if(intent==null){
   int resume=TamaWidget.prefs(this).getInt("live",-1);
   if(resume<0||!getSystemService(PowerManager.class).isInteractive()||!hasWidget(resume)){
    stopSelf();return START_NOT_STICKY;
   }
   intent=new Intent().putExtra("widget",resume).putExtra("key",3);
  }
  int id=intent.getIntExtra("widget",-1),key=intent.getIntExtra("key",4);
  show(current==null?id:widget);
  try{
   if(key==4||games>0){if(current==null||id==widget)end();return START_NOT_STICKY;}
   if(!playing(id)){
    checkpointAndClear();
    widget=id;model=TamaWidget.prefs(this).getInt("pet"+id,-1);
    if(model<0||model>=Library.COUNT)throw new IOException();
    CareService.claim(model);epoch++;open();current=this;show(id);failures=0;fullAt=0;
    TamaWidget.prefs(this).edit().putInt("live",id).apply();
    last=saved=SystemClock.uptimeMillis();refresh=0;timer.postDelayed(this,16);
   }
   if(key>=0&&key<3){taps[key]=110;refresh=0;fullAt=0;}
  }catch(Exception e){fail(e);}
  return current==this?START_STICKY:START_NOT_STICKY;
 }
 void open()throws Exception{
  art=new LiveArt(this,model);frame=null;taps=new int[3];
  String cart=Library.color(model)?"color"+model:model==9?"cart":"cart"+(model-10);
  File path=getFileStreamPath(cart);
  if(path.length()<1||path.length()>(Library.color(model)?8388608:model==9?524288:16384))throw new IOException();
  byte[] rom=new byte[(int)path.length()];
  try(DataInputStream in=new DataInputStream(new FileInputStream(path))){in.readFully(rom);}
  if(model>=26){
   if(ColorGame.openS1(model-26,rom,getFileStreamPath(cart+".s1").getPath())==0)throw new IOException();
   return;
  }
  String name;
  if(Library.color(model)){
   if(rom.length!=8388608||ColorGame.boot(rom)==0)throw new IOException();
   name=cart+".state";
  }else{
   if(model==9&&rom.length!=524288)throw new IOException();
   int size=model==9?Main.start(rom):org.pocketclassic.Main.start(rom,model-10);
   if(size<=0)throw new IOException();
   state=new byte[size];name=(model==9?Main.ID:LiveArt.row(this,"models.csv",model-10)[1])+".sav";
  }
  file=new AtomicFile(getFileStreamPath(name));
  if(file.getBaseFile().exists()){
   byte[] old=file.readFully();
   if(!Library.color(model)&&old.length!=state.length)throw new IOException();
   if((Library.color(model)?ColorGame.thaw(old):model==9?Main.state(old,1):org.pocketclassic.Main.state(old,1))==0)throw new IOException();
  }
  if(Library.color(model))ColorGame.resumeClock(this,model,file.getBaseFile());
 }
 void save()throws IOException{
  if(model>=26){if(ColorGame.saveS1()==0)throw new IOException();return;}
  if(Library.color(model))state=ColorGame.freeze();else if(model==9)Main.state(state,0);else org.pocketclassic.Main.state(state,0);
  if(state==null||state.length==0)throw new IOException();
  FileOutputStream stream=file.startWrite();
  try{stream.write(state);file.finishWrite(stream);}catch(IOException e){file.failWrite(stream);throw e;}
 }
 public void run(){
  if(current!=this)return;
  try{
   long now=SystemClock.uptimeMillis();
   for(int ms=(int)Math.min(80,now-last);ms>0;){
    int step=Library.color(model)?Math.min(ms,4):1,mask=0;
    for(int j=0;j<3;j++)if(taps[j]>0){mask|=1<<j;taps[j]-=step;}
    if(model>=26)ColorGame.runS1(step,mask,null);else if(Library.color(model))ColorGame.step(step,mask);else if(model==9)Main.tick(1,mask,pixels);else org.pocketclassic.Main.tick(1,mask,pixels);
    ms-=step;
   }
   last=now;
   if(now>=refresh){
    refresh=now+317;
    publish(now);
   }
   if(now-saved>=15000){save();saved=now;}
   timer.postDelayed(this,16);
  }catch(Exception e){fail(e);}
 }
 void fail(Exception e){
  if(current!=this&&model>=0)CareService.away(this,model,false);
  android.util.Log.e("LivePet","Widget stopped",e);
  android.widget.Toast.makeText(this,"Open this Tama in the library to check its ROM and save.",1).show();end();
 }
 void checkpointAndClear(){
  if(current!=this)return;
  timer.removeCallbacks(this);current=null;
  TamaWidget.prefs(this).edit().remove("live").apply();
  boolean ok=true;try{save();}catch(Exception e){ok=false;android.widget.Toast.makeText(this,"Could not save this Tama",1).show();}
  CareService.away(this,model,ok);
  if(frame!=null){final int m=model;final Bitmap snap=frame;TamaWidget.queue.execute(()->TamaWidget.write(getApplicationContext(),m,snap));}
  try{TamaWidget.update(this,widget,frame);}catch(RuntimeException e){android.util.Log.w("LivePet","Final frame",e);}
 }
 void end(){checkpointAndClear();stopForeground(STOP_FOREGROUND_REMOVE);stopSelf();}
 public void onDestroy(){checkpointAndClear();unregisterReceiver(off);super.onDestroy();}
}