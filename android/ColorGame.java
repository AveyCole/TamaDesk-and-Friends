package org.pocketv3;
import android.app.*;
import android.os.*;
import android.view.*;
import android.widget.*;
import android.graphics.*;
import android.media.*;
import android.util.AtomicFile;
import java.io.*;
public class ColorGame extends Activity {
 static{System.loadLibrary("color");System.loadLibrary("s1");}
 static native int openS1(int index,byte[] rom,String save);
 static native int runS1(int ms,int buttons,int[] frame);
 static native int saveS1();
 static native void elapse(long seconds,boolean sanrio);
 static native int clockSeconds();
 static boolean realtime(android.content.Context c,int id){
  return c.getSharedPreferences("library",0).getBoolean("realtime"+id,false);
 }
 // Tie the elapsed interval to this specific local checkpoint. A received save
 // starts its own interval when it is written to this device.
 static void resumeClock(android.content.Context c,int id,File save){
  if(id>=26)return;
  long stamp=save.lastModified(),now=System.currentTimeMillis();
  long seconds=stamp>0&&now>stamp&&realtime(c,id)?(now-stamp)/1000:0;
  elapse(seconds,id==24);
 }
 static native int boot(byte[] bytes);
 static native int step(int ms,int keys);
 static native void picture(int[] pixels);
 static native byte[] freeze();
 static native int thaw(byte[] data);
 boolean running,ready,mute;int model,keys,phase;int[] taps=new int[3],pixels=new int[16384];
 Bitmap lcd=Bitmap.createBitmap(128,128,Bitmap.Config.ARGB_8888);ColorShell view;
 AudioTrack player;short[] pcm=new short[2048];AtomicFile file;long last,saved;
 void persist(){saveOK=false;if(!ready)return;FileOutputStream out=null;try{if(model>=26){if(saveS1()==0)throw new IOException();saveOK=true;TamaWidget.capture(view,model);return;}byte[] state=freeze();out=file.startWrite();out.write(state);file.finishWrite(out);saveOK=true;TamaWidget.capture(view,model);}catch(Exception e){file.failWrite(out);Toast.makeText(this,"Save failed",Toast.LENGTH_SHORT).show();}}
 Runnable frame=new Runnable(){public void run(){if(!running||!ready)return;long now=SystemClock.uptimeMillis();int ms=(int)Math.min(64,now-last);last=now;
 int count=0;for(int i=0;i<ms;i+=4){int n=Math.min(4,ms-i);int mask=keys;for(int j=0;j<3;j++)if(taps[j]>0){mask|=1<<j;taps[j]-=n;}
 int hz=model>=26?runS1(n,mask,null):step(n,mask);for(int s=0;s<n*32;s++){phase=(phase+hz)%32000;pcm[count++]=(short)(hz==0||mute?0:phase<16000?2200:-2200);}}
 if(player!=null)player.write(pcm,0,count,AudioTrack.WRITE_NON_BLOCKING);
 if(model>=26)runS1(0,0,pixels);else picture(pixels);lcd.setPixels(pixels,0,128,0,0,128,128);view.invalidate();
 if(now-saved>20000){persist();saved=now;}view.postOnAnimation(this);}};
 int dp(int n){return (int)(n*getResources().getDisplayMetrics().density);}
 int careVersion;boolean saveOK;
 int generation;protected void onCreate(Bundle state){super.onCreate(state);generation=LivePet.take();model=getIntent().getIntExtra("model",2);CareService.claim(model);careVersion=CareService.version(model);
 mute=getSharedPreferences("library",0).getBoolean("mute"+model,false);
 file=new AtomicFile(new File(getFilesDir(),"color"+model+".state"));
 LinearLayout box=new LinearLayout(this);box.setOrientation(LinearLayout.VERTICAL);box.setFitsSystemWindows(true);Pastel ui=new Pastel(this);ui.paper(box);setContentView(box);
 view=new ColorShell(this);box.addView(view,new LinearLayout.LayoutParams(-1,0,1));
 Button bar=new Button(this);ui.bar(box,bar);String title=getIntent().getStringExtra("title");bar.setText("☰   "+title+(mute?"   •   Muted":""));
 bar.setOnClickListener(v->ui.menu(title,model<26?"Real time advances the clock when you return. Care needs can change while you’re away.":"TamaDroid",
  model<26?new String[]{mute?"Enable sound":"Mute","Choose another Tama",CareService.label(model),realtime(this,model)?"Real time • On   /   Pause while away":"Real time • Off   /   Keep time while away"}:new String[]{mute?"Enable sound":"Mute","Choose another Tama",CareService.label(model)},(dialog,item)->{
  if(item==0){mute=!mute;getSharedPreferences("library",0).edit().putBoolean("mute"+model,mute).apply();bar.setText("☰   "+title+(mute?"   •   Muted":""));}
  
  if(item==1)finish();
  if(item==2)CareService.options(this,model,title);
  if(item==3){
   boolean on=!realtime(this,model);
   persist();
   getSharedPreferences("library",0).edit().putBoolean("realtime"+model,on).apply();
   Toast.makeText(this,on?"This Tama keeps time while you’re away":"This Tama pauses while you’re away",Toast.LENGTH_SHORT).show();
  }
 }));
 try(DataInputStream f=new DataInputStream(openFileInput("color"+model))){if(model>=26){
 long len=getFileStreamPath("color"+model).length();
 if(len<1||len>8388608)throw new IOException("Import this ROM again");
 byte[] rom=new byte[(int)len];f.readFully(rom);
 if(openS1(model-26,rom,getFileStreamPath("color"+model+".s1").getPath())==0)throw new IOException("Cannot open ROM or save");
 }else{byte[] rom=new byte[8388608];if(getFileStreamPath("color"+model).length()!=rom.length)throw new IOException("Import this ROM again in the library");f.readFully(rom);if(boot(rom)==0)throw new IOException("Start failed");if(file.getBaseFile().exists()&&thaw(file.readFully())==0)throw new IOException("Invalid save");}ready=true;}catch(Exception e){Toast.makeText(this,e.toString(),Toast.LENGTH_LONG).show();finish();return;}
 try{player=new AudioTrack(AudioManager.STREAM_MUSIC,32000,4,2,Math.max(8192,AudioTrack.getMinBufferSize(32000,4,2)),AudioTrack.MODE_STREAM);player.play();}catch(Exception e){player=null;}}
 protected void onResume(){super.onResume();if(ready){CareService.claim(model);if(careVersion!=CareService.version(model)){ready=false;recreate();return;}}if(!LivePet.enter(generation)){ready=false;recreate();return;}if(ready)resumeClock(this,model,file.getBaseFile());running=true;last=saved=SystemClock.uptimeMillis();view.postOnAnimation(frame);}
 protected void onPause(){if(running){LivePet.leave();running=false;keys=0;view.removeCallbacks(frame);persist();CareService.away(this,model,ready&&saveOK);}super.onPause();}
 protected void onDestroy(){if(player!=null)player.release();super.onDestroy();}
}
