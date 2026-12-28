package org.pocketv3;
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
 public void onRequestPermissionsResult(int code,String[] names,int[] grants){
  super.onRequestPermissionsResult(code,names,grants);Alerts.permission(this,code,grants);if(code==814){if(grants.length>0&&grants[0]==0)bluetooth();else toast("Allow nearby devices to use Bluetooth");}
 }

 static {System.loadLibrary("pocket");}
 // Same 30x24 transparent LCD masks as TamaDesk, sampled from photos/7.img.
 static final class Marks {
  // skins.csv ends with a display label, never a thirteenth coordinate.
  static float[] geometry(String[] row){
   float[] values=new float[12];
   for(int j=0;j<values.length;j++)values[j]=Float.parseFloat(row[j]);
   return values;
  }
  static final Bitmap[] images=new Bitmap[10];
  static final Paint ink=new Paint(Paint.FILTER_BITMAP_FLAG);
  static final RectF dst=new RectF();
  static {
   byte[] alpha=android.util.Base64.decode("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AAAAAACj////pQ4AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABC+v//agAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAASdLZIQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAsFAAAAAAAFAAAAAAAAAAAAAAAAAAAAAAAAAAA81/rwzooeAAALAAAAAAAAAAAAAAAAAAAAAAAAAAAANWWg9v/rTQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAJ7P/8TMAAAAAAAAAAAAAAAAAAAAAAAAAAABdaVQQAACX/7YAAAAAAAAAAAAAAAAAAAAAAAAAADeVsPb3lA0At/8sAAAAAAAAAAAAAAAAAAAAAAAAAAAAABmW/7sAKPd3AAAAAAAAAAAAAAAAAAAAAAAAAEViNgAAY/9oAJqYAAAAAAAAAAAAFzYMAAAAAAAAAI+z+7kfAIy/AD6AAAAAAAAAAAqi/f/6qSAAAAAAAAAALcPLAAZ5AAAAAAAAAAAAAKv//////8IAAAAAAQAAAAvPXgAAAAAAAAAAAAAAP/////////8jAE7W/OeNGABBSwAAAAAAAAAAAAAAkP////////9ZPvf+///9zgEAAAAAAAAAAAAAAAAAp//////////j6P///////2MAAAAAAAAAAAAAAAAAoP///////////////////3wAAAAAAAAAAAAAAAAAb////////////////////2gAAAAAAAAAAAAAAAAAE+3/////////////////9RcAAAAAAAAAAAAAAAAAAH/////////////////+igAAAAAAAAAAAAAAAAAAAADJ//////////////68AAAAAAAAAAAAAAAAAAAAAAAr5P///////////bQOAAAAAAAAAAAAAAAAAAAAAAAAPur+///////9jAAAAAAAAAAAAAAAAAAAAAAAAAAAADfh/f7+/9REAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAs1P3DcQEAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAvPgAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAHT35gAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAYsP/aMwAAAAAAAAAAAAAAAAAAAAcAAAAAAAAAAELb/6QSAAAAAAAAAAAAAAAAMInD/P/8y5Q6AAAAgv/gUwAAAAAAAAAAAAAAAA6a/v////////+2AAA4/54bAAAAAAAAAAAAAAAADMT//////////88iAAAANQAAABpll8b8RgAAAAAAif//////////xBkAAAAAADmV0P///+mqJgAAAAAN6v////////+1DAAAAAAAAJf/4KJ1MwAAAAAAAAA6/////////6kAAAAAAAAAAAgjAAAAAAAAAAAAAABL////////sAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA1////////74goAAAAAAAAABUAAAAAAAAAAAAAAAAJ5///////////zJFeDQAAAOn7vZZkFQAAAAAAAAAAkv///////////////78AAEKSz////2YAAAAAAAAAFtj//////////////6oAAAAAABtkhisAAAAAAAAAACzQ////////////xhwAAAAAAAAAAAAAAAAAAAAAAAAOfOL//////+R8AAAAAAAAAAAAAAAAAAAAAAAAAAAAAARJg52WXQgAAAAAAAAAAAAAAAAAAAAAAAADAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAADlJpVQ4AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAB+c+f////OEAAAAAAAAAAAAAAAAAAAAAAAAAAAAF9n/nVczV7v/lwAAAAAAAAAAAAAAAAAAAAAAAAAAeP9ZAAAAAACu/RkAAAAAAAAAAAAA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",0);
   int[] argb=new int[720];
   for(int j=0;j<10;j++){
    for(int i=0;i<720;i++)argb[i]=((alpha[j*720+i]&255)<<24)|0x202828;
    images[j]=Bitmap.createBitmap(argb,30,24,Bitmap.Config.ARGB_8888);
   }
  }
  static void draw(Canvas canvas,byte[] lcd,float w,float center){
   float band=w*.5f-90,h=Math.min(30f,band-4f),halfW=h*.625f;
   for(int j=0;j<10;j++){
    float x=220+(j%5-2)*w/5,y=center+(j<5?-1:1)*(90+band*.5f);
    dst.set(x-halfW,y-h*.5f,x+halfW,y+h*.5f);
    ink.setAlpha(lcd[960+j]==0?55:255);
    canvas.drawBitmap(images[j],null,dst,ink);
   }
  }
 }
 public static native int start(byte[] rom);
 public static native int tick(int ms,int mask,byte[] pixels);
 public static native int state(byte[] buf,int load);
 public static native int wire(byte[] buf,int len);
 static final String ID="7F4DA8DC89D3843B42B3BA73B9311989332706978AF5367B5EF041C365A1902F";
 String id=ID; SharedPreferences prefs; Toy toy; Button label; boolean running,active,paused,mute; int speed=1; long then,lastSave;
 byte[] pixels=new byte[970],save,packet=new byte[64];String[][] rows; int skin;
 AudioTrack track;short[] sound=new short[6400];int phase;
 volatile LocalIR link;volatile okhttp3.WebSocket remote;volatile int epoch;
 BlockingQueue<byte[]> incoming=new ArrayBlockingQueue<>(64),outgoing=new ArrayBlockingQueue<>(64);
 void toast(String s){runOnUiThread(()->Toast.makeText(this,s,Toast.LENGTH_LONG).show());}
 void pick(){Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*");startActivityForResult(i,2);}
 byte[] read(InputStream s,int max)throws Exception{ByteArrayOutputStream b=new ByteArrayOutputStream();byte[] t=new byte[16384];int n;while((n=s.read(t))!=-1){if(b.size()+n>max)throw new IOException("File too large");b.write(t,0,n);}return b.toByteArray();}
 String hash(byte[] rom)throws Exception{StringBuilder h=new StringBuilder();for(byte b:MessageDigest.getInstance("SHA-256").digest(rom))h.append(String.format(Locale.US,"%02X",b&255));return h.toString();}
 protected void onActivityResult(int req,int status,Intent data){
 if(status!=RESULT_OK||data==null)return;
 label.setText("Reading ROM…");
 new Thread(()->{try(BufferedInputStream f=new BufferedInputStream(getContentResolver().openInputStream(data.getData()))){
 f.mark(4);int a=f.read(),b=f.read();f.reset();byte[] rom=null;
 if(a==80&&b==75){ZipInputStream z=new ZipInputStream(f);ZipEntry e;int entries=0;
 while((e=z.getNextEntry())!=null&&++entries<120){if(e.getName().equalsIgnoreCase("ConnectionV3EN.bin")){rom=read(z,524288);break;}read(z,16777216);}}
 else rom=read(f,524288);
 if(rom==null||!hash(rom).equals(ID))throw new IOException("Select ConnectionV3EN.bin or tamaroms.zip");
 final byte[] r=rom;runOnUiThread(()->{try{persist();try(FileOutputStream o=openFileOutput("cart",0)){o.write(r);}load(r);}catch(Exception ex){toast(ex.toString());}});
 }catch(Exception ex){toast(ex.getMessage());runOnUiThread(()->update());}}).start();}
 void load(byte[] rom)throws Exception{
 if(!hash(rom).equals(ID))throw new IOException("Unrecognized cartridge");
 CareService.claim(9);careVersion=CareService.version(9);save=new byte[start(rom)];AtomicFile file=new AtomicFile(new File(getFilesDir(),id+".sav"));
 if(file.getBaseFile().exists()){byte[] old=file.readFully();if(state(old,1)==0)throw new IOException("Invalid save");}
 running=true;then=SystemClock.uptimeMillis();update();}
 void persist(){saveOK=false;if(!running)return;state(save,0);AtomicFile f=new AtomicFile(new File(getFilesDir(),id+".sav"));FileOutputStream os=null;try{os=f.startWrite();os.write(save);f.finishWrite(os);saveOK=true;org.pocketv3.TamaWidget.capture(toy,9);}catch(Exception e){f.failWrite(os);toast("Could not save");}}
 void update(){label.setText(running?"☰   "+rows[skin][12]+"    ·    "+(paused?"Paused":speed+"×")+(remote!=null?"    TamaLink":link==null?"":link.ready?"    IR":"    Pairing…"):"Open ROM   ·   BIN or ZIP");}
 int careVersion;boolean saveOK;
 int generation;protected void onCreate(Bundle b){super.onCreate(b);generation=org.pocketv3.LivePet.take();
 prefs=getPreferences(0);skin=prefs.getInt("skin",1);mute=prefs.getBoolean("mute",false);
 try{BufferedReader r=new BufferedReader(new InputStreamReader(getAssets().open("skins.csv")));ArrayList<String[]> a=new ArrayList<>();String line;while((line=r.readLine())!=null)a.add(line.split(","));rows=a.toArray(new String[0][]);r.close();}catch(Exception ex){throw new RuntimeException(ex);}
 LinearLayout box=new LinearLayout(this);box.setOrientation(LinearLayout.VERTICAL);box.setGravity(Gravity.CENTER);box.setFitsSystemWindows(true);
 toy=new Toy();box.addView(toy,new LinearLayout.LayoutParams(-1,0,1));label=new Button(this);label.setAllCaps(false);label.setOnClickListener(v->{if(running)menu();else pick();});new org.pocketv3.Pastel(this).bar(box,label);setContentView(box);update();
 try(FileInputStream f=openFileInput("cart")){load(read(f,524288));}catch(FileNotFoundException e){}catch(Exception e){toast(e.toString());}
 try{track=new AudioTrack(AudioManager.STREAM_MUSIC,32000,AudioFormat.CHANNEL_OUT_MONO,AudioFormat.ENCODING_PCM_16BIT,Math.max(8192,AudioTrack.getMinBufferSize(32000,4,2)),AudioTrack.MODE_STREAM);track.play();}catch(Exception e){track=null;}
 }
 void speedMenu(){new org.pocketv3.Pastel(this).menu("Speed","Playing at "+speed+"×",new String[]{"1×    Normal","2×    Fast","4×    Extra fast"},(d,i)->{speed=1<<i;update();});}
 void menu(){String[] opts={"Choose shell",paused?"Resume":"Pause",mute?"Enable sound":"Mute","Speed    "+speed+"×",link!=null||remote!=null?"Disconnect IR":"Local infrared","Open BIN or ZIP","Controls","Friends",CareService.label(9)};
 new Pastel(this).menu("Connection V3",rows[skin][12],opts,(d,i)->{switch(i){
 case 0:String[] names=new String[rows.length];for(int j=0;j<names.length;j++)names[j]=rows[j][12];new Pastel(this).show("Shells","Choose your favorite",names,rows,skin,null,(dialog,k)->toy.change(k));break;
 case 1:paused=!paused;break;case 2:mute=!mute;prefs.edit().putBoolean("mute",mute).apply();break;
 case 3:if(link!=null||remote!=null){toast("IR uses normal speed");break;}speedMenu();break;
 case 7:Friends.open(this);break;
 case 4:if(link!=null||remote!=null)closeIR();else network();break;
 
 case 5:pick();break;
 case 8:CareService.options(this,9,"Connection V3");break;
 case 6:new Pastel(this).menu("Controls","Connection V3",new String[]{"A    Move to the next icon","B    Confirm or set the clock","C    Go back","Swipe to change shells"},(dlg,k)->{});break;}update();});}
 void closeIR(){epoch++;if(remote!=null){remote.cancel();remote=null;}
  LocalIR old=link;link=null;if(old!=null)old.cancel();
  incoming.clear();outgoing.clear();
 }
 void network(){
  if(!running){toast("Open a Connection V3 ROM first");return;}
  new Pastel(this).menu("Local infrared","Connection V3  •  Local only",new String[]{"Host on Wi-Fi","Find nearby Tamas","Join by Wi-Fi address","Paired Bluetooth devices"},(d,i)->{
   if(i==3){bluetooth();return;}
   try{
    LocalIR.Lan lan=new LocalIR.Lan(this);
    if(i==0)new LocalIR(this).wifi(lan,null);
    if(i==1)new LocalIR(this).find(lan);
    if(i==2){EditText field=new EditText(this);field.setHint("Host IPv4 address");
     new Pastel(this).show("Join on Wi-Fi","Your address  "+lan.local.getHostAddress(),new String[]{"Join"},null,-1,field,(dlg,k)->new LocalIR(this).wifi(lan,field.getText().toString().trim()));}
   }catch(Exception e){toast("Connect to a private Wi-Fi network first");}
  });
 }
 void bluetooth(){
  if(Build.VERSION.SDK_INT>=31&&checkSelfPermission("android.permission.BLUETOOTH_CONNECT")!=0){
   requestPermissions(new String[]{"android.permission.BLUETOOTH_CONNECT"},814);return;
  }
  LocalIR.bluetooth(this);
 }
 protected void onResume(){super.onResume();if(running){CareService.claim(9);if(careVersion!=CareService.version(9)){running=false;recreate();return;}}if(!org.pocketv3.LivePet.enter(generation)){running=false;recreate();return;}active=true;then=SystemClock.uptimeMillis();toy.postOnAnimation(toy);}
 protected void onPause(){if(active){org.pocketv3.LivePet.leave();active=false;toy.removeCallbacks(toy);toy.held=0;if(CareService.enabled(9))closeIR();persist();CareService.away(this,9,running&&!paused&&saveOK);}super.onPause();}
 protected void onDestroy(){closeIR();if(track!=null)track.release();super.onDestroy();}
 class Toy extends View implements Runnable {
 Bitmap shell;Paint paint=new Paint(3);float[] d=new float[12];int held;int[] taps=new int[3];float down,scale,ox,oy;boolean swipe;
 Toy(){super(Main.this);change(skin);}
 float y(float v){return 10+(v-d[6])*520/(d[7]-d[6]);}
 void change(int i){skin=(i+rows.length)%rows.length;d=Marks.geometry(rows[skin]);
 try(InputStream in=getAssets().open(skin<32?(int)d[8]+".img":"Shells2.png")){shell=BitmapFactory.decodeStream(in);}catch(Exception ex){toast(ex.toString());}
 prefs.edit().putInt("skin",skin).apply();if(label!=null)update();invalidate();}
 Rect source(float x,float y,float w,float h){float k=d[11];float sx=skin<32?d[9]+(x-d[0])*k:x,sy=skin<32?d[10]+(y-d[1])*k:y;return new Rect(Math.round(sx),Math.round(sy),Math.round(sx+w*k),Math.round(sy+h*k));}
 public void run(){if(!active)return;long now=SystemClock.uptimeMillis();int dt=(int)Math.min(200,now-then);then=now;
 if(running&&!paused){int count=0;byte[] msg=incoming.poll();if(msg!=null)wire(msg,msg.length);
 for(int i=0;i<dt*speed;i++){int keys=held;for(int j=0;j<3;j++)if(taps[j]>0){keys|=1<<j;taps[j]--;}
 int hz=tick(1,keys,pixels);if(speed==1&&!mute&&track!=null)for(int s=0;s<32;s++){phase=(phase+hz)%32000;sound[count++]=(short)(hz==0?0:phase<16000?2500:-2500);}}
 if(count>0)track.write(sound,0,count,AudioTrack.WRITE_NON_BLOCKING);
 int n=wire(packet,0);if(n>0&&remote!=null){if(!remote.send(okio.ByteString.of(packet,0,n)))closeIR();}else if(n>0&&link!=null&&link.ready&&!outgoing.offer(Arrays.copyOf(packet,n))){closeIR();update();toast("IR queue full");}
 if(now-lastSave>15000){lastSave=now;persist();}invalidate();}
 postOnAnimation(this);}
 protected void onDraw(Canvas c){scale=Math.min(getWidth()/448f,getHeight()/550f);ox=(getWidth()-440*scale)/2;oy=(getHeight()-540*scale)/2;c.save();c.translate(ox,oy);c.scale(scale,scale);
 Path p=new Path();p.moveTo(220,10);p.cubicTo(342,10,430,170,430,320);p.cubicTo(430,440,334,530,220,530);p.cubicTo(106,530,10,440,10,320);p.cubicTo(10,252,23,193,38,151);p.lineTo(38,54);p.cubicTo(38,12,96,12,98,54);p.lineTo(98,72);p.cubicTo(133,32,177,10,220,10);p.close();c.clipPath(p);
 float k=520/(d[7]-d[6]),w=d[2]*k,cy=y(d[1]);paint.setColor(Color.WHITE);c.drawBitmap(shell,source(d[0]-220/k,d[6]-10/k,440/k,540/k),new RectF(0,0,440,540),paint);
 paint.setColor(0xffced9bf);c.drawRect(220-w/2,cy-w/2,220+w/2,cy+w/2,paint);
 Main.Marks.draw(c,pixels,w,cy);
 paint.setColor(0xff23352f);for(int i=0;i<960;i++)if(pixels[i]!=0){float x=124+i%32*6,v=cy-90+i/32*6;c.drawRect(x,v,x+5.8f,v+5.8f,paint);}
 if(!running||paused){paint.setTextAlign(Paint.Align.CENTER);paint.setTextSize(20);c.drawText(running?"Paused":"Open ROM",220,cy+6,paint);}
 for(int i=0;i<3;i++)if((held&(1<<i))!=0){paint.setColor(0x55000000);c.drawCircle(220+(d[3]-d[0]+(i-1)*d[5])*k,y(d[4]-(i==1?0:9)),18,paint);}c.restore();}
 public boolean onTouchEvent(MotionEvent e){int action=e.getActionMasked();if(action==MotionEvent.ACTION_DOWN){down=e.getX();swipe=(e.getY()-oy)/scale<425;}
 if(action==MotionEvent.ACTION_UP&&swipe&&Math.abs(down-e.getX())>80*scale)change(skin+(down>e.getX()?1:-1));
 held=0;if(action==MotionEvent.ACTION_UP||action==MotionEvent.ACTION_CANCEL)return true;
 for(int j=0;j<e.getPointerCount();j++){if(action==MotionEvent.ACTION_POINTER_UP&&j==e.getActionIndex())continue;float x=(e.getX(j)-ox)/scale,v=(e.getY(j)-oy)/scale;
 for(int i=0;i<3;i++)if(Math.abs(x-220-(d[3]-d[0]+(i-1)*d[5])*520/(d[7]-d[6]))<32&&Math.abs(v-y(d[4]-(i==1?0:9)))<35){held|=1<<i;if(action==MotionEvent.ACTION_DOWN||action==MotionEvent.ACTION_POINTER_DOWN)taps[i]=80;}}
 return true;}
 }
}
