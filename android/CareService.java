package org.pocketv3;

import android.app.*;
import android.content.*;
import android.os.*;
import android.util.AtomicFile;
import android.widget.Toast;
import java.io.*;

/** One user-pinned pet. Owned either by an activity/widget, or by the
 * dedicated native machine on the worker, never by both. */
public final class CareService extends Service {
 static {System.loadLibrary("care");}
 static native int begin(int id,byte[] rom,String path);
 static native int restore(byte[] data);
 static native byte[] checkpoint();
 static native int advancePet(int ms,long now);
 static native void dispose();

 static final String LIVE="petCareLive",CALL="petCareCalls";
 static final int STATUS=946,ALERT=947;
 static final int[] revision=new int[Library.LIBRARY_COUNT];
 static CareService instance;
 static int pinned=-1,foreground=-1;
 static String name;
 static boolean enabled(int id){return pinned==id;}
 public static String label(int id){return enabled(id)?"Background play   •   On":"Background play   •   Off";}
 static void toast(Context c,String s){Toast.makeText(c,s,Toast.LENGTH_LONG).show();}
 public static void options(Activity a,int id,String title){
  boolean on=enabled(id);
  boolean blocked=!a.getSystemService(NotificationManager.class).areNotificationsEnabled();
  boolean optimized=!a.getSystemService(PowerManager.class).isIgnoringBatteryOptimizations(a.getPackageName());
  String info=(id==9?"Get hunger, illness, attention and growth alerts.":id>=10&&id<=12?"Get call icon and sound alerts.":(id==51||id==52||id==55)?"Get alerts when the attention icon lights up.":(id==49||id==50||id==57)?"Pix can keep playing, but care alerts are unavailable.":"Sound alerts depend on the ROM’s buzzer and may include other sounds.")+
    " One pet runs at 1× with the screen off. This uses extra battery."+
    (blocked?" Allow notifications to see calls.":"")+
    (optimized?" For longer sessions, open Battery settings, find this app and disable optimization.":"");
  String action=on?"Stop background play":pinned<0?"Start background play":"Switch from "+name;
  new Pastel(a).menu("Background play",info,new String[]{action,"Notification settings","Battery settings"},(d,i)->{
   if(i==0){
    if(on){stop(a);return;}
    if(Build.VERSION.SDK_INT>=33&&a.checkSelfPermission("android.permission.POST_NOTIFICATIONS")!=0)
     a.requestPermissions(new String[]{"android.permission.POST_NOTIFICATIONS"},937);
    start(a,id,title);
   }else if(i==1||i==2){
    try{
     Intent s=i==1?new Intent(android.provider.Settings.ACTION_APP_NOTIFICATION_SETTINGS).putExtra(android.provider.Settings.EXTRA_APP_PACKAGE,a.getPackageName()):
      new Intent(android.provider.Settings.ACTION_IGNORE_BATTERY_OPTIMIZATION_SETTINGS);
     a.startActivity(s);
    }catch(ActivityNotFoundException ex){toast(a,"Open the app’s settings in Android.");}
   }
  });
 }
 static SharedPreferences prefs(Context c){return c.getSharedPreferences("background",0);}
 static void start(Context c,int id,String title){
  if(instance!=null)instance.release();
  c.getSystemService(NotificationManager.class).cancel(ALERT);
  pinned=id;name=title;
  prefs(c).edit().putInt("pet",id).putString("name",title).apply();
  try{
   c.startForegroundService(new Intent(c,CareService.class).setAction("play"));
   toast(c,title+" will keep playing. Tap Stop in the notification to end.");
  }catch(RuntimeException e){stop(c);toast(c,"Couldn’t start background play. Try again with the app open.");}
 }
 static void stop(Context c){
  pinned=-1;prefs(c).edit().clear().apply();
  if(instance!=null){instance.release();instance.stopForeground(STOP_FOREGROUND_REMOVE);instance.stopSelf();}
  c.getSystemService(NotificationManager.class).cancel(ALERT);
 }
 // All ownership changes are serialized on the main looper. Opening the
 // same pet blocks only for the last bounded slice and atomic checkpoint.
 public static void claim(int id){
  foreground=id;
  if(instance!=null&&pinned==id){
   instance.release();instance.nm.cancel(ALERT);instance.status();
  }
 }
 public static void away(Context c,int id,boolean ok){
  if(foreground==id)foreground=-1;
  if(id!=pinned)return;
  if(!ok){stop(c);return;}
  if(instance!=null)instance.launch();
 }
 public static int version(int id){return revision[id];}
 public static boolean busy(){return pinned>=0;}
 public IBinder onBind(Intent intent){return null;}

 NotificationManager nm;
 PowerManager.WakeLock wake;
 HandlerThread thread;
 Handler work,ui;
 volatile Runner runner;
 public void onCreate(){
  super.onCreate();instance=this;
  nm=getSystemService(NotificationManager.class);
  nm.createNotificationChannel(new NotificationChannel(LIVE,"Background play",NotificationManager.IMPORTANCE_LOW));
  nm.createNotificationChannel(new NotificationChannel(CALL,"Tama care calls",NotificationManager.IMPORTANCE_HIGH));
  wake=getSystemService(PowerManager.class).newWakeLock(PowerManager.PARTIAL_WAKE_LOCK,"TamaDroid:BackgroundPet");
  wake.setReferenceCounted(false);
  thread=new HandlerThread("Background pet",android.os.Process.THREAD_PRIORITY_BACKGROUND);
  thread.start();work=new Handler(thread.getLooper());ui=new Handler(getMainLooper());
 }
 PendingIntent open(){
  Intent i=new Intent(this,Library.class).setAction("org.pocketv3.CARE."+pinned)
    .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK|Intent.FLAG_ACTIVITY_CLEAR_TOP).putExtra("openPet",pinned);
  return PendingIntent.getActivity(this,STATUS,i,PendingIntent.FLAG_UPDATE_CURRENT|PendingIntent.FLAG_IMMUTABLE);
 }
 void status(){
  if(pinned<0)return;
  PendingIntent end=PendingIntent.getService(this,STATUS,new Intent(this,CareService.class).setAction("stop"),PendingIntent.FLAG_IMMUTABLE);
  Notification.Builder n=new Notification.Builder(this,LIVE).setSmallIcon(R.drawable.pocket)
   .setContentTitle(name).setContentText(foreground==pinned?"Background play ready":"Playing in the background   •   1×")
   .setOngoing(true).setOnlyAlertOnce(true).setContentIntent(open()).addAction(0,"Stop",end);
  if(Build.VERSION.SDK_INT>=31)n.setForegroundServiceBehavior(Notification.FOREGROUND_SERVICE_IMMEDIATE);
  startForeground(STATUS,n.build());
 }
 public int onStartCommand(Intent i,int flags,int startId){
  if(i==null&&pinned<0){
   pinned=prefs(this).getInt("pet",-1);name=prefs(this).getString("name","TamaDroid");
  }
  if(pinned<0||pinned>=Library.LIBRARY_COUNT||(i!=null&&"stop".equals(i.getAction()))){stop(this);return START_NOT_STICKY;}
  status();launch();return START_STICKY;
 }
 void launch(){
  if(runner!=null||pinned<0||pinned==foreground)return;
  status();runner=new Runner(pinned);
  wake.acquire();work.post(runner);
 }
 void release(){
  Runner r=runner;runner=null;
  if(r!=null){
   work.removeCallbacks(r);
   synchronized(r){
    if(r.ready){
     try{r.save();revision[r.id]++;}
     catch(IOException ex){toast(this,"Save failed. Reopening the previous checkpoint.");}
    }
    if(r.id<51||r.id>=Library.VINTAGE)dispose();
    if(r.wave!=null)r.wave.close();
   }
  }
  if(wake.isHeld())wake.release();
 }
 public void onDestroy(){
  release();thread.quitSafely();instance=null;pinned=-1;super.onDestroy();
 }
 final class Runner implements Runnable {
  final int id;
  AtomicFile file;
  boolean ready;
  long simulated,saved,started,lastTone;
  int previous=-1;
  long nextAlert,quietSince;
  Runner(int id){this.id=id;started=simulated=saved=SystemClock.elapsedRealtime();}
  ExtraCare extra;
  WaveCore wave;
  void load()throws Exception{
   if(id>=Library.VINTAGE){
    String[] row=LiveArt.row(CareService.this,"vintage.csv",id-Library.VINTAGE);
    int slot=Integer.parseInt(row[2]);
    byte[] data=StandaloneGame.firmware(CareService.this,id);
    if(begin(10+slot,data,"")<=0)throw new IOException("Classic boot");
    file=new AtomicFile(getFileStreamPath(row[1]+".sav"));
    if(restore(file.readFully())==0)throw new IOException("Invalid Classic save");
    ready=true;return;
   }
   if(id>=51){
    file=new AtomicFile(getFileStreamPath("v7-"+id+".sav"));
    if(id==57){
     wave=new WaveCore();
     if(!wave.start(StandaloneGame.firmware(CareService.this,id))||!wave.restore(file.readFully()))throw new IOException("Pix checkpoint");
     ready=true;return;
    }
    extra=new ExtraCare();
    if(!ExtraCare.open(id,StandaloneGame.firmware(CareService.this,id))||
       !ExtraCare.transfer(file.readFully(),true))throw new IOException("Invalid background save");
    ready=true;return;
   }
   String cart=Library.color(id)?"color"+id:id==9?"cart":"cart"+(id-10);
   File rom=getFileStreamPath(cart);
   if(rom.length()<1||rom.length()>8388608)throw new IOException("Missing firmware");
   byte[] data=new byte[(int)rom.length()];
   try(DataInputStream in=new DataInputStream(new FileInputStream(rom))){in.readFully(data);}
   String path=cart+".s1";
   if(id>=26&&!getFileStreamPath(path).isFile())throw new IOException("No checkpoint");
   if(begin(id,data,getFileStreamPath(path).getPath())<=0)throw new IOException("Boot");
   if(id<26){
    String save=Library.color(id)?cart+".state":(id==9?Main.ID:LiveArt.row(CareService.this,"models.csv",id-10)[1])+".sav";
    file=new AtomicFile(getFileStreamPath(save));
    if(restore(file.readFully())==0)throw new IOException("Invalid checkpoint");
   }
   ready=true;
  }
  void save()throws IOException{
   byte[] data=wave!=null?wave.snapshot():extra==null?checkpoint():extra.save();if(data==null)throw new IOException("Checkpoint failed");
   if(id>=26&&id<51)return;
   FileOutputStream stream=file.startWrite();
   try{stream.write(data);file.finishWrite(stream);}catch(IOException e){file.failWrite(stream);throw e;}
  }
  void signal(int kind,long now){
   if(kind<0){
    if(id==9)return;
    if(quietSince==0)quietSince=now;
    if(now-quietSince>15000&&previous!=5)previous=-1;
    return;
   }
   quietSince=0;
   if(kind==5){
    long gap=now-lastTone;lastTone=now;
    if((id==49||id==50)||now-started<10000||gap<5000)return;
   }
   if(kind==previous&&now<nextAlert)return;
   if(kind==5&&previous==4&&now<nextAlert)return;
   previous=kind;nextAlert=now+300000;
   String message=new String[]{"Your Tama is calling","Your Tama is hungry","Your Tama is sick","Your Tama hatched or grew","The attention icon is on","Your Tama made a sound"}[kind];
   ui.post(()->{
    if(runner!=this)return;
    nm.notify(ALERT,new Notification.Builder(CareService.this,CALL).setSmallIcon(R.drawable.pocket)
     .setContentTitle(name).setContentText(message).setAutoCancel(true).setContentIntent(open())
     .setCategory(Notification.CATEGORY_REMINDER).build());
   });
  }
  public synchronized void run(){
   if(runner!=this)return;
   try{
    if(!ready)load();
    long now=SystemClock.elapsedRealtime();
    int ms=(int)Math.min(id==9?200:40,now-simulated);
    if(ms>0){simulated+=ms;signal(wave!=null?wave.background(ms):extra==null?advancePet(ms,simulated):extra.advance(ms),simulated);}
    if(now-saved>=(extra!=null?30000:id>=26?90000:id==9?15000:30000)){save();saved=now;}
    if(runner==this)work.postDelayed(this,Math.max(1,(id==9?200:40)-(SystemClock.elapsedRealtime()-simulated)));
   }catch(Exception e){
    android.util.Log.e("TamaCare","Background play stopped",e);
    ui.post(()->{if(runner==this){stop(CareService.this);toast(CareService.this,"Background play stopped. Check your save and storage.");}});
   }
  }
 }
}
