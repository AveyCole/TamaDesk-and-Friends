package qa.meets;
import android.app.*;
import android.content.*;
import android.os.*;
import android.service.notification.StatusBarNotification;
import java.io.*;
import java.lang.reflect.*;
import java.util.*;
public class Probe extends Instrumentation {
 Context c;Class<?> service;String pkg;
 void check(boolean b,String message){if(!b)throw new AssertionError(message);}
 Object field(Object o,String k)throws Exception{
  Field f=(o==null?service:o.getClass()).getDeclaredField(k);
  f.setAccessible(true);return f.get(o);
 }
 void shell(String cmd)throws Exception{
  try(InputStream in=new ParcelFileDescriptor.AutoCloseInputStream(getUiAutomation().executeShellCommand(cmd))){while(in.read()!=-1){}}
 }
 void copy(String src,String path)throws Exception{
  try(InputStream in=new ParcelFileDescriptor.AutoCloseInputStream(getUiAutomation().executeShellCommand("cat /data/local/tmp/"+src));
      OutputStream out=c.openFileOutput(path,0)){
   byte[] b=new byte[65536];int n;while((n=in.read(b))>0)out.write(b,0,n);
  }
 }
 void open(int id)throws Exception{
  String cls=id==9?"org.pocketv3.Main":id==10?"org.pocketclassic.Main":"org.pocketv3.ColorGame";
  Activity a=startActivitySync(new Intent().setClassName(pkg,cls).putExtra("model",id).putExtra("title","Care test").addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
  waitForIdleSync();Thread.sleep(420);check(!a.isFinishing(),"launch "+id);app=a;
 }
 Activity app;
 void start(int id)throws Exception{
  Method start=service.getDeclaredMethod("start",Context.class,int.class,String.class);start.setAccessible(true);
  runOnMainSync(()->{try{start.invoke(null,c,id,id==9?"Connection V3":"Care test");}catch(Exception e){throw new RuntimeException(e);}});
  Thread.sleep(500);
 }
 Object session()throws Exception{
  Object s=field(null,"instance");check(s!=null,"service missing");
  check(((PowerManager.WakeLock)field(s,"wake")).isHeld(),"wake lock absent");
  Object r=field(s,"runner");check(r!=null,"runner missing");
  check((boolean)field(r,"ready"),"runner failed to load");return r;
 }
 void stop()throws Exception{
  Method stop=service.getDeclaredMethod("stop",Context.class);stop.setAccessible(true);
  runOnMainSync(()->{try{stop.invoke(null,c);}catch(Exception e){throw new RuntimeException(e);}});
  Thread.sleep(400);
 }
 void closeGame()throws Exception{Activity a=app;runOnMainSync(()->a.finish());Thread.sleep(800);}
 public void onCreate(Bundle b){super.onCreate(b);start();}
 public void onStart(){
  Bundle b=new Bundle();
  try{
   c=getTargetContext();pkg=c.getPackageName();service=Class.forName("org.pocketv3.CareService",true,c.getClassLoader());
   copy("ConnectionV3EN.bin","cart");copy("hungry.sav","7F4DA8DC89D3843B42B3BA73B9311989332706978AF5367B5EF041C365A1902F.sav");
   copy("MeetsSanrioEN.bin","color24");copy("P1.bin","cart0");copy("4UEN.bin","color28");
   startActivitySync(new Intent().setClassName(pkg,"org.pocketv3.Library").addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));waitForIdleSync();
   open(9);start(9);
   shell("input keyevent 223");Thread.sleep(3600);
   check(!c.getSystemService(PowerManager.class).isInteractive(),"display still active");
   Object r=session();long start=(Long)field(r,"simulated");
   Thread.sleep(2300);long delta=(Long)field(r,"simulated")-start;
   check(delta>1400&&delta<3600,"locked progress "+delta);
   int count=0;
   for(StatusBarNotification n:c.getSystemService(NotificationManager.class).getActiveNotifications()){
    if(n.getId()==947){
     check(n.getNotification().extras.getString(Notification.EXTRA_TEXT).contains("hungry"),"wrong call");count++;check(n.getNotification().contentIntent!=null,"missing tap action");
    }
   }
   check(count==1,"hunger notification count "+count);
   // Dismiss the call and run through the first illness and several
   // status-screen changes using the same 200 ms background cadence.
   c.getSystemService(NotificationManager.class).cancel(947);
   Method advance=service.getDeclaredMethod("advancePet",int.class,long.class);
   advance.setAccessible(true);
   int illness=0;
   synchronized(r){
    long ms=(Long)field(r,"simulated");
    for(int i=1;i<=6000;i++){
     int alert=(int)advance.invoke(null,200,ms+i*200L);
     check(alert!=3,"false V3 growth after dismissal at "+(i*200)+" ms");
     if(alert==2)illness++;
    }
   }
   check(illness>0,"missing real illness call");
   shell("input keyevent 224");shell("wm dismiss-keyguard");Thread.sleep(1500);
   check(field(field(null,"instance"),"runner")==null,"foreground ownership");
   shell("input keyevent 3");Thread.sleep(1100);session();
   open(24);check((int)field(session(),"id")==9,"switch");closeGame();
   open(9);check(field(field(null,"instance"),"runner")==null,"two V3 writers");
   stop();closeGame();
   for(int id:new int[]{24,10,28}){
    open(id);start(id);closeGame();Thread.sleep(1300);
    check((int)field(session(),"id")==id,"bad id "+id);stop();open(id);closeGame();
   }
   b.putString("result","PASS "+pkg+" locked V3 "+delta+" ms per 2300 ms, hunger alert, dismissed call, 20 simulated minutes without false growth, illness, resume, another game, Sanrio EN, P1 and 4U EN background save/resume");finish(-1,b);
  }catch(Throwable t){try{shell("input keyevent 224");shell("wm dismiss-keyguard");}catch(Exception e){}b.putString("result",android.util.Log.getStackTraceString(t));finish(0,b);}
 }
}
