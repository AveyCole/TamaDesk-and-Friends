package org.pocketv3;

import android.app.Activity;
import android.graphics.*;
import android.media.*;
import android.os.*;
import android.util.AtomicFile;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.security.MessageDigest;
import java.util.Locale;

/** A single foreground device with an independent local save and a 32 kHz speaker. */
abstract class StandaloneGame extends Activity {
 abstract boolean accepts(int id);
 abstract String title();
 abstract String controls();
 abstract int startCore(byte[] rom);
 boolean transfer(byte[] bytes,boolean load){throw new UnsupportedOperationException();}
 boolean restore(byte[] bytes){return transfer(bytes,true);}
 abstract int advance(int ms,int mask);
 abstract View makeShell();
 int snapshotSize(){return data.length;}
 final short[] pcm=new short[2048];
 final long[] pulse=new long[6];
 int held,model;
 long last,checkpoint;
 boolean muted,running;
 byte[] data;
 AtomicFile save;
 AudioTrack track;
 View shell;
 Pastel ui;

 void addButtons(FrameLayout panel){
   for(int i=0;i<3;i++){
    final int key=i,bit=1<<i;
    Button b=new Button(this);b.setBackground(null);
    b.setContentDescription(new String[]{"A, select","B, confirm","C, back"}[i]);
    b.setOnClickListener(v->pulse[key]=SystemClock.uptimeMillis()+120);
    b.setOnTouchListener((v,event)->{
     switch(event.getActionMasked()){
      case MotionEvent.ACTION_DOWN:held|=bit;pulse[key]=SystemClock.uptimeMillis()+120;
       v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);break;
      case MotionEvent.ACTION_UP:case MotionEvent.ACTION_CANCEL:held&=~bit;break;
     }
     return true;
    });
    panel.addView(b);
   }
  }
 void notice(String text){Toast.makeText(this,text,Toast.LENGTH_LONG).show();}
 static byte[] firmware(android.content.Context context,int model)throws Exception{
   boolean vintage=model>=Library.VINTAGE;
   int length=vintage?(int)context.getFileStreamPath("color"+model).length():model==57?8388608:model==51?655360:model==52?786432:model==55?524288:model==56?98304:16777216;
   if(vintage&&length!=12288&&length!=16384)throw new IOException("Invalid Classic image size");
   String catalog=vintage?"vintage.csv":model==57?"wave1.csv":model<=52?"v7.csv":model<=54?"smart.csv":model==55?"ura.csv":"mini.csv";
   boolean second=model==52||model==54;
   byte[] rom=new byte[length];
   try(DataInputStream stream=new DataInputStream(context.openFileInput("color"+model))){
    stream.readFully(rom);
    if(stream.read()!=-1)throw new IOException();
   }
   StringBuilder hex=new StringBuilder();
   for(byte v:MessageDigest.getInstance("SHA-256").digest(rom))hex.append(String.format(Locale.US,"%02X",v&255));
   try(BufferedReader in=new BufferedReader(new InputStreamReader(context.getAssets().open(catalog)))){
    if(second)in.readLine();
     if(vintage)for(int i=Library.VINTAGE;i<model;i++)in.readLine();
    if(!in.readLine().split(",")[1].equals(hex.toString()))throw new IOException();
   }
   return rom;
 }
 int revision;
 void loadCore()throws Exception{
   byte[] rom=firmware(this,model);
   int size=startCore(rom);
   if(size<=0)throw new IOException();
   save=new AtomicFile(getFileStreamPath("v7-"+model+".sav"));
   data=new byte[size];
   if(save.getBaseFile().exists()||new File(save.getBaseFile()+".bak").exists()){
    if(!restore(save.readFully()))throw new IOException();
   }
   revision=CareService.version(model);
 }
 @Override public void onCreate(Bundle saved){
  super.onCreate(saved);
  model=getIntent().getIntExtra("model",-1);
  if(!accepts(model)){finish();return;}
  CareService.claim(model);
  String name=title();
  try{
   loadCore();
  }catch(Exception err){
   CareService.away(this,model,false);
   notice("Could not load "+name+". Your save was left untouched.");finish();return;
  }
  ui=new Pastel(this);
  LinearLayout root=ui.box(true);
  root.setFitsSystemWindows(true);
  root.addView(ui.header(name,controls()));
  shell=makeShell();
  root.addView(shell,new LinearLayout.LayoutParams(-1,0,1));
  Button bar=new Button(this);
  ui.bar(root,bar);
  bar.setText("Menu");
  muted=getPreferences(0).getBoolean("mute",false);
  if(model==57)bar.setOnClickListener(v->ui.menu(name,controls(),new String[]{"Shutter / wake",CareService.label(model),"Save and return to library"},(d,i)->{
   if(i==0)pulse[3]=SystemClock.uptimeMillis()+150;
   if(i==1)CareService.options(this,model,name);
   if(i==2)finish();
  }));
  else bar.setOnClickListener(v->ui.menu(name,"Saves on this device",new String[]{muted?"Turn sound on":"Mute",CareService.label(model),"Save and return to library"},(d,i)->{
   if(i==1){CareService.options(this,model,title());return;}
   if(i==2){finish();return;}
   muted=!muted;getPreferences(0).edit().putBoolean("mute",muted).apply();audio();
  }));
  setContentView(root);
 }
 byte[] snapshot()throws IOException{
   int needed=snapshotSize();
   if(needed!=data.length)data=new byte[needed];
   if(!transfer(data,false))throw new IOException();
   return data;
 }
 boolean store(){
  FileOutputStream out=null;
  try{
   byte[] data=snapshot();
   if(data==null)throw new IOException();
   out=save.startWrite();out.write(data);save.finishWrite(out);return true;
  }catch(IOException e){
   if(out!=null)save.failWrite(out);
   notice("Could not save. Check free storage.");return false;
  }
 }
 void audio(){
  if(track!=null){track.release();track=null;}
  if(!running||muted)return;
  try{
   int min=AudioTrack.getMinBufferSize(32000,AudioFormat.CHANNEL_OUT_MONO,AudioFormat.ENCODING_PCM_16BIT);
   track=new AudioTrack.Builder().setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).build())
    .setAudioFormat(new AudioFormat.Builder().setEncoding(AudioFormat.ENCODING_PCM_16BIT).setSampleRate(32000)
    .setChannelMask(AudioFormat.CHANNEL_OUT_MONO).build()).setBufferSizeInBytes(Math.max(min,6144)).build();
   track.play();
  }catch(RuntimeException ex){
   if(track!=null){track.release();track=null;}
   notice("Sound unavailable on this device.");
  }
 }
 @Override protected void onResume(){
  super.onResume();if(shell==null)return;
  CareService.claim(model);
  if(revision!=CareService.version(model)){
   try{loadCore();}
   catch(Exception e){
    CareService.away(this,model,false);
    notice("Could not resume. Your last checkpoint was left untouched.");finish();return;
   }
  }
  running=true;audio();last=checkpoint=SystemClock.uptimeMillis();
  advance(0,0);shell.invalidate();shell.postOnAnimation(tick);
 }
 @Override protected void onPause(){
  if(running){
   running=false;shell.removeCallbacks(tick);held=0;
   java.util.Arrays.fill(pulse,0);audio();CareService.away(this,model,store());
  }
  super.onPause();
 }
 final Runnable tick=new Runnable(){
  public void run(){
   if(!running)return;
   long now=SystemClock.uptimeMillis();
   int mask=held;
   for(int i=0;i<pulse.length;i++)if(now<pulse[i])mask|=1<<i;
   int ms=(int)Math.min(64,now-last);
   if(ms>0){
    last=now;int n=advance(ms,mask);
    if(n<0){
     notice("Emulation stopped. Your last checkpoint is unchanged.");
     running=false;audio();CareService.away(StandaloneGame.this,model,false);finish();return;
    }
    if(track!=null&&n>0)track.write(pcm,0,n,AudioTrack.WRITE_NON_BLOCKING);
    shell.invalidate();
   }
   if(now-checkpoint>=30000){store();checkpoint=now;}
   shell.postOnAnimation(this);
  }
 };
}
