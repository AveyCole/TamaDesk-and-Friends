package org.pocketv3;
import android.app.*;
import android.content.*;
import android.os.*;
import android.content.pm.PackageManager;
import android.content.pm.ServiceInfo;
import org.json.*;
import okhttp3.*;
import java.util.concurrent.TimeUnit;
import java.lang.ref.WeakReference;

public final class Alerts extends Service {
 static final String[] modes={"Off","Friends","Friends + Plaza"};
 static WeakReference<Friends> visible=new WeakReference<>(null);
 static SharedPreferences prefs(Context c){return c.getSharedPreferences("tamalink",0);}
 static int mode(Context c){return prefs(c).getInt("alerts",0);}
 static void set(Activity a,int n){
  if(n!=0&&Build.VERSION.SDK_INT>=33&&a.checkSelfPermission("android.permission.POST_NOTIFICATIONS")!=PackageManager.PERMISSION_GRANTED){
   a.requestPermissions(new String[]{"android.permission.POST_NOTIFICATIONS"},8220+n);return;
  }
  prefs(a).edit().putInt("alerts",n).apply();
  Intent svc=new Intent(a,Alerts.class);
  if(n==0){a.stopService(svc);a.getSystemService(NotificationManager.class).cancel(945);}
  else a.startForegroundService(svc);
 }
 static void permission(Activity a,int code,int[] results){
  if(code==8221||code==8222)set(a,results.length>0&&results[0]==0?code-8220:0);
 }
 final Handler ui=new Handler(Looper.getMainLooper());
 final OkHttpClient client=Friends.net.newBuilder().readTimeout(35,TimeUnit.SECONDS).build();
 Call active;int generation;String cursor="";
 public IBinder onBind(Intent i){return null;}
 PendingIntent open(){
  Intent i=new Intent(this,Library.class).setAction("org.pocketv3.OPEN_FRIENDS");
  return PendingIntent.getActivity(this,945,i,PendingIntent.FLAG_IMMUTABLE|PendingIntent.FLAG_UPDATE_CURRENT);
 }
 public int onStartCommand(Intent intent,int flags,int id){
  if(mode(this)==0||"off".equals(intent==null?null:intent.getAction())){
   prefs(this).edit().putInt("alerts",0).apply();stopSelf();return START_NOT_STICKY;
  }
  NotificationManager nm=getSystemService(NotificationManager.class);
  nm.createNotificationChannel(new NotificationChannel("chatLive","TamaLink connection",NotificationManager.IMPORTANCE_LOW));
  nm.createNotificationChannel(new NotificationChannel("chatNews","TamaLink alerts",NotificationManager.IMPORTANCE_DEFAULT));
  PendingIntent stop=PendingIntent.getService(this,944,new Intent(this,Alerts.class).setAction("off"),PendingIntent.FLAG_IMMUTABLE);
  Notification n=new Notification.Builder(this,"chatLive").setSmallIcon(R.drawable.pocket).setContentTitle("TamaLink alerts")
    .setContentText(modes[mode(this)]).setOngoing(true).setContentIntent(open()).addAction(0,"Turn off",stop).build();
  if(Build.VERSION.SDK_INT>=34)startForeground(944,n,ServiceInfo.FOREGROUND_SERVICE_TYPE_REMOTE_MESSAGING);
  else startForeground(944,n);
  generation++;if(active!=null)active.cancel();cursor="";listen(generation);return START_STICKY;
 }
 void listen(int g){
  if(g!=generation||mode(this)==0)return;
  try{
   String body=new JSONObject().put("op","watch").put("plaza",mode(this)==2).put("cursor",cursor).toString();
   String root=Friends.server(this);if(root.isEmpty())return;
   active=client.newCall(new Request.Builder().url(root+"/names/").header("Authorization","Bearer "+Friends.key(this,root))
    .post(RequestBody.create(MediaType.parse("application/json"),body)).build());
   active.enqueue(new Callback(){
    public void onFailure(Call call,java.io.IOException e){ui.postDelayed(()->listen(g),10000);}
    public void onResponse(Call call,Response res){
     try(Response r=res){
      JSONObject data=new JSONObject(r.body().string());String next=data.getString("cursor");JSONArray events=data.getJSONArray("events");
      ui.post(()->{
       if(g!=generation||mode(Alerts.this)==0)return;
       cursor=next;
       for(int i=0;i<events.length();i++)notifyEvent(events.optJSONObject(i));
       ui.postDelayed(()->listen(g),250);
      });
     }catch(Exception e){ui.postDelayed(()->listen(g),10000);}
    }
   });
  }catch(Exception e){ui.postDelayed(()->listen(g),10000);}
 }
 void notifyEvent(JSONObject e){
  if(e==null)return;
  String room=e.optString("room"),kind=e.optString("kind");
  Friends f=visible.get();
  if(f!=null&&!f.closed&&f.dialog.getWindow().getDecorView().hasWindowFocus()&&f.selected.equals(room)&&kind.equals("send"))return;
  String title=room.equals("plaza")?"New Tama Plaza message":kind.equals("add")?"Friend request":kind.equals("invite")?"Play invitation":"New private message";
  getSystemService(NotificationManager.class).notify(945,new Notification.Builder(this,"chatNews").setSmallIcon(R.drawable.pocket)
   .setContentTitle(title).setContentText(e.optString("name","Tama friend")).setContentIntent(open()).setAutoCancel(true).setVisibility(Notification.VISIBILITY_PRIVATE).build());
 }
 public void onDestroy(){generation++;ui.removeCallbacksAndMessages(null);if(active!=null)active.cancel();super.onDestroy();}
}
