package org.pocketclassic;
import org.pocketv3.CareService;
import org.pocketv3.Library;
import org.pocketv3.FirmwareZip;
import android.app.*;
import android.content.*;
import android.os.*;
import android.graphics.*;
import android.view.*;
import android.widget.*;
import android.media.*;
import android.util.AtomicFile;
import java.io.*;
import java.net.*;
import java.util.*;
import java.util.zip.*;
import java.security.MessageDigest;
import java.util.concurrent.*;
public class Main extends Activity {
 static {System.loadLibrary("classic");}
 public static native int start(byte[] rom,int model);
 public static native int tick(int ms,int mask,byte[] pixels);
 public static native int state(byte[] buf,int load);
 
 String[][] models,layout;int model,edition;
 int pet(int index){return index<10?index+10:Library.VINTAGE+index-10;}
 int hardware(int index){return index<10?index:Integer.parseInt(models[index][2]);}
 String cart(int index){return index<10?"cart"+index:"color"+pet(index);}
 InputStream cartridge(int index)throws Exception{
  try{return openFileInput(cart(index));}
  catch(FileNotFoundException missing){
   try(InputStream asset=getAssets().open("roms/"+pet(index)+".bin")){
    if(!accept(read(asset,16384)))throw new IOException("Invalid bundled firmware");
   }catch(FileNotFoundException absent){throw missing;}
   return openFileInput(cart(index));
  }
 }
 String id; SharedPreferences prefs; Toy toy; Button label; boolean running,active,paused,mute; int speed=1; long then,lastSave;
 byte[] pixels=new byte[520],save,packet=new byte[64];String[][] rows; int skin;
 AudioTrack track;short[] sound=new short[6400];int phase;
 void toast(String s){runOnUiThread(()->Toast.makeText(this,s,Toast.LENGTH_LONG).show());}
 void pick(){Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*");startActivityForResult(i,2);}
 byte[] read(InputStream s,int max)throws Exception{ByteArrayOutputStream b=new ByteArrayOutputStream();byte[] t=new byte[16384];int n;while((n=s.read(t))!=-1){if(b.size()+n>max)throw new IOException("File too large");b.write(t,0,n);}return b.toByteArray();}
 String hash(byte[] rom)throws Exception{StringBuilder h=new StringBuilder();for(byte b:MessageDigest.getInstance("SHA-256").digest(rom))h.append(String.format(Locale.US,"%02X",b&255));return h.toString();}
 String[][] csv(String name)throws Exception{BufferedReader f=new BufferedReader(new InputStreamReader(getAssets().open(name)));String line;ArrayList<String[]> a=new ArrayList<>();while((line=f.readLine())!=null)a.add(line.split(","));f.close();return a.toArray(new String[0][]);}
 void choose(){String[] labels=new String[models.length];for(int i=0;i<labels.length;i++)labels[i]=models[i][0];new org.pocketv3.Pastel(this).menu("Choose a pet","Classic",labels,(d,i)->{try(InputStream f=cartridge(i)){load(read(f,16384),i);}catch(FileNotFoundException e){pick();}catch(Exception e){toast(e.toString());}});}
 boolean accept(byte[] r)throws Exception{String key=hash(r);for(int j=0;j<models.length;j++)if(models[j][1].equals(key)){try(FileOutputStream o=openFileOutput(cart(j),0)){o.write(r);}return true;}return false;}
 protected void onActivityResult(int req,int status,Intent data){if(status!=RESULT_OK||data==null)return;
 label.setText("Loading…");
 new Thread(()->{try(BufferedInputStream f=new BufferedInputStream(getContentResolver().openInputStream(data.getData()))){
 f.mark(4);int a=f.read(),b=f.read();f.reset();if(a==80&&b==75){
  int[] found={0};
  FirmwareZip.scan(f,16384,bytes->{
   if((bytes.length==12288||bytes.length==16384)&&accept(bytes))found[0]++;
   return false;
  });
  if(found[0]==0)throw new IOException("No classic ROMs");
 }
 else if(!accept(read(f,16384)))throw new IOException("Unsupported ROM");
 runOnUiThread(()->{update();choose();});}catch(Exception e){toast(e.toString());runOnUiThread(()->update());}}).start();}
 void load(byte[] rom,int which)throws Exception{
 if(!hash(rom).equals(models[which][1]))throw new IOException("Invalid ROM");
 persist();if(running&&edition!=which)CareService.away(this,pet(edition),!paused&&saveOK);running=false;edition=which;model=hardware(edition);getIntent().putExtra("model",pet(edition));CareService.claim(pet(edition));careVersion=CareService.version(pet(edition));id=models[which][1];toy.change(model);save=new byte[start(rom,model)];prefs.edit().putInt("last",model).apply();AtomicFile file=new AtomicFile(new File(getFilesDir(),id+".sav"));
 if(file.getBaseFile().exists()){byte[] old=file.readFully();if(state(old,1)==0)throw new IOException("Invalid save");}
 running=true;then=SystemClock.uptimeMillis();update();}
 void persist(){saveOK=false;if(!running)return;state(save,0);AtomicFile f=new AtomicFile(new File(getFilesDir(),id+".sav"));FileOutputStream os=null;try{os=f.startWrite();os.write(save);f.finishWrite(os);saveOK=true;if(edition<10)org.pocketv3.TamaWidget.capture(toy,pet(edition));}catch(Exception e){f.failWrite(os);toast("Could not save");}}
 void update(){label.setText(running?"☰   "+models[edition][0]+"    ·    "+(paused?"Paused":speed+"×"):"Open classic ROMs   ·   BIN or ZIP");}
 int careVersion;boolean saveOK;
 int generation;protected void onCreate(Bundle b){super.onCreate(b);generation=org.pocketv3.LivePet.take();prefs=getPreferences(0);int requested=getIntent().getIntExtra("model",10);edition=requested>=Library.VINTAGE?10+requested-Library.VINTAGE:requested-10;mute=prefs.getBoolean("mute",false);
 try{ArrayList<String[]> catalog=new ArrayList<>(Arrays.asList(csv("models.csv")));
 catalog.addAll(Arrays.asList(csv("vintage.csv")));models=catalog.toArray(new String[0][]);model=hardware(edition);layout=csv("layout.csv");}catch(Exception ex){throw new RuntimeException(ex);} LinearLayout box=new LinearLayout(this);box.setOrientation(LinearLayout.VERTICAL);box.setGravity(Gravity.CENTER);box.setFitsSystemWindows(true);
 toy=new Toy();box.addView(toy,new LinearLayout.LayoutParams(-1,0,1));label=new Button(this);label.setAllCaps(false);label.setOnClickListener(v->{if(running)menu();else pick();});new org.pocketv3.Pastel(this).bar(box,label);setContentView(box);update();
 try(InputStream f=cartridge(edition)){load(read(f,16384),edition);}catch(FileNotFoundException e){}catch(Exception e){toast(e.toString());}
 try{track=new AudioTrack(AudioManager.STREAM_MUSIC,32000,AudioFormat.CHANNEL_OUT_MONO,AudioFormat.ENCODING_PCM_16BIT,Math.max(8192,AudioTrack.getMinBufferSize(32000,4,2)),AudioTrack.MODE_STREAM);track.play();}catch(Exception e){track=null;}
 }
 void speedMenu(){new org.pocketv3.Pastel(this).menu("Speed","Playing at "+speed+"×",new String[]{"1×    Normal","2×    Fast","4×    Extra fast"},(d,i)->{speed=1<<i;update();});}
 void menu(){String[] options={"Choose pet",paused?"Resume":"Pause",mute?"Enable sound":"Mute","Speed    "+speed+"×","Open BIN or ZIP","Tap sensor",CareService.label(pet(edition))};
 new org.pocketv3.Pastel(this).menu("Classic",models[edition][0],options,(d,i)->{switch(i){case 0:choose();break;case 1:paused=!paused;break;case 2:mute=!mute;prefs.edit().putBoolean("mute",mute).apply();break;case 3:speedMenu();break;case 4:pick();break;case 6:CareService.options(this,pet(edition),models[edition][0]);break;case 5:toy.taps[3]=120;break;}update();});} protected void onResume(){super.onResume();if(running){CareService.claim(pet(edition));if(careVersion!=CareService.version(pet(edition))){running=false;recreate();return;}}if(!org.pocketv3.LivePet.enter(generation)){running=false;recreate();return;}active=true;then=SystemClock.uptimeMillis();toy.postOnAnimation(toy);}
 protected void onPause(){if(active){org.pocketv3.LivePet.leave();active=false;toy.removeCallbacks(toy);toy.held=0;persist();CareService.away(this,pet(edition),running&&!paused&&saveOK);}super.onPause();}
 protected void onDestroy(){if(track!=null)track.release();super.onDestroy();}
 class Toy extends View implements Runnable {
 Bitmap shell;Paint paint=new Paint(3);float[] d=new float[24];int held;int[] taps=new int[8];float down,scale,ox,oy;boolean swipe;
 
 Bitmap[] marks;
 Toy(){super(Main.this);change(model);
  try(DataInputStream f=new DataInputStream(getAssets().open("p1.marks"))){
   marks=new Bitmap[8];for(int i=0;i<8;i++){int[] px=new int[1280];for(int j=0;j<1280;j++)px[j]=(f.readUnsignedByte()<<24)|0x21312d;marks[i]=Bitmap.createBitmap(px,40,32,Bitmap.Config.ARGB_8888);}
  }catch(IOException ex){marks=null;}
 }
 void change(int i){for(int j=0;j<layout[i].length;j++)d[j]=Float.parseFloat(layout[i][j]);try(InputStream in=getAssets().open("classic"+i+".img")){shell=BitmapFactory.decodeStream(in);}catch(Exception e){toast(e.toString());}invalidate();} public void run(){if(!active)return;long now=SystemClock.uptimeMillis();int dt=(int)Math.min(200,now-then);then=now;
 if(running&&!paused){int count=0;
 for(int i=0;i<dt*speed;i++){int keys=held;for(int j=0;j<8;j++)if(taps[j]>0){keys|=1<<j;taps[j]--;}
 int hz=tick(1,keys,pixels);if(speed==1&&!mute&&track!=null)for(int s=0;s<32;s++){phase=(phase+hz)%32000;sound[count++]=(short)(hz==0?0:phase<16000?2500:-2500);}}
 if(count>0)track.write(sound,0,count,AudioTrack.WRITE_NON_BLOCKING);
 
 if(now-lastSave>15000){lastSave=now;persist();}invalidate();}
 postOnAnimation(this);}
 protected void onDraw(Canvas c){
 float sw=d[2]-d[0],sh=d[3]-d[1];
 scale=Math.min(getWidth()*.92f/sw,getHeight()*.96f/sh);
 ox=(getWidth()-sw*scale)/2;oy=(getHeight()-sh*scale)/2;c.save();c.translate(ox,oy);c.scale(scale,scale);
 float z=shell.getWidth()/200f;
 c.clipPath(org.pocketv3.Pastel.outline(sw,sh,false));
 c.drawBitmap(shell,new Rect(Math.round(d[0]*z),Math.round(d[1]*z),Math.round(d[2]*z),Math.round(d[3]*z)),new RectF(0,0,sw,sh),paint);
 float x=d[4]-d[0],y=d[5]-d[1],w=d[6],h=d[7];paint.setColor(0xffd4ddc2);c.drawRect(x,y,x+w,y+h,paint);paint.setColor(0xff21312d);float k=(w-3)/32;
 if(running){for(int i=0;i<512;i++){int col=i%32,row=i/32,src=model==9?(15-row)*32+(col<16?col+16:31-col):i;
 if(pixels[src]!=0){float u=x+1.5f+col*k,v=y+h/2-8*k+row*k;c.drawRect(u,v,u+k+.08f,v+k+.08f,paint);}}
 if(model<3&&marks!=null)for(int i=0;i<8;i++){
 float size=w*.16f,left=x+w*(i%4+.5f)/4-size/2,top=y+(i<4?1:h-size*.8f-1);
 paint.setAlpha(pixels[512+i]==0?64:255);c.drawBitmap(marks[i],null,new RectF(left,top,left+size,top+size*.8f),paint);paint.setAlpha(255);}}
 c.restore();}
 public boolean onTouchEvent(MotionEvent e){int a=e.getActionMasked();held=0;if(a==MotionEvent.ACTION_UP||a==MotionEvent.ACTION_CANCEL)return true;
 for(int j=0;j<e.getPointerCount();j++){if(a==MotionEvent.ACTION_POINTER_UP&&j==e.getActionIndex())continue;float x=(e.getX(j)-ox)/scale,y=(e.getY(j)-oy)/scale;
 for(int i=0;i<(model==9?8:3);i++)if(Math.abs(x+d[0]-d[8+i*2])<(model<3?6:13)&&Math.abs(y+d[1]-d[9+i*2])<(model<3?9:15)){held|=1<<i;if(a==MotionEvent.ACTION_DOWN||a==MotionEvent.ACTION_POINTER_DOWN)taps[i]=100;}}
 if(a==MotionEvent.ACTION_DOWN&&held==0)taps[3]=120;return true;}
 }}


