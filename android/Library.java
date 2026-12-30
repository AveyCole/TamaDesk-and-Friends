package org.pocketv3;
import android.app.*;
import android.content.*;
import android.os.*;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.util.*;
import java.util.zip.*;
import java.security.MessageDigest;
public class Library extends Activity {
 public void onRequestPermissionsResult(int code,String[] p,int[] g){super.onRequestPermissionsResult(code,p,g);Features.permission(this,code,g);}
 // Portable models also have widget and care support.
 public static final int VINTAGE=58;
 static final int COUNT=51, LIBRARY_COUNT=VINTAGE+17;
 int[] vintageShell=new int[LIBRARY_COUNT];
 static final String[] EXTRA={"P\u2019s EN","4U+ EN","4U EN","iD EN","iD L EN","Plus Color EN","Hexagon EN","P\u2019s JP","4U+ JP","4U JP","iD JP","iD L JP","Plus Color JP","Princess Spacy JP","iD L 15th JP","iD Lovely Melody JP","m!x 20th","m!x Dream 1","m!x Dream 2","m!x Gift","m!x Melody","m!x Sanrio","m!x Spacy","Pix Wave 2","Pix Party"};
 static final int[] ART={9,10,11,12,13,14,15,9,10,11,12,13,14,13,13,12,16,17,18,19,20,21,22,23,24};
 // The portable save IDs are identical on Windows, Wii, 3DS and Android.
 static final int[] ENGLISH={25,24,23,21,22,20};
 static boolean color(int id){return id>=0&&(id<9||id>=20&&id<COUNT);}
 static int shell(int id){
  if(id>=26)return ART[id-26];
  for(int i=0;i<ENGLISH.length;i++)if(ENGLISH[i]==id)return 3+i;
  return id;
 }
 String[] names=new String[LIBRARY_COUNT],hashes=new String[LIBRARY_COUNT],files=new String[LIBRARY_COUNT];
 boolean english;
 TextView en,jp;
 final View[] meets=new View[6];
 int version(int id){return english&&id>=3&&id<9?ENGLISH[id-3]:id;}
 String titleFor(int id){if(id>=VINTAGE)return names[id];if(id==57)return "Pix Wave 1";if(id==56)return "Mini 2017";if(id==55)return "Uratama JP";if(id>=53)return id==53?"Smart EN":"Smart JP";if(id>=51)return id==51?"Tama-Go":"Tamagotchi Friends";if(id>=26)return EXTRA[id-26];return color(id)||id==9?labels[shell(id)]+(id>=20?" • English":id>=3&&id<9?" • Japanese":""):names[id].replace(".bin","");}
 void language(boolean useEnglish,boolean remember){
  english=useEnglish;
  if(remember)getSharedPreferences("library",0).edit().putBoolean("english",english).apply();
  Pastel ui=new Pastel(this);
  for(TextView t:new TextView[]{en,jp}){
   boolean active=(t==en)==english;
   t.setSelected(active);t.setBackground(ui.shape(active?Pastel.rose:Pastel.lilac,18));
   t.setTextColor(active?android.graphics.Color.WHITE:Pastel.ink);
  }
  for(int n=0;n<meets.length;n++){
   int id=version(3+n);
   meets[n].setContentDescription(titleFor(id)+(getFileStreamPath(files[id]).isFile()?", installed":", import firmware"));
  }
 }
 String[] labels={"ON Wonder Garden","ON Magic","ON Fairy","Meets Sweets","Meets Sanrio","Meets Pastel","Meets Magical","Meets Fantasy","Meets Fairy","Connection V3"};
 Button importButton;LinearLayout list;boolean busy;
 void rows(String csv,int from,int count)throws Exception{BufferedReader r=new BufferedReader(new InputStreamReader(getAssets().open(csv)));for(int i=from;i<from+count;i++){String[] line=r.readLine().split(",");names[i]=line[0]+(from==10?".bin":"");hashes[i]=line[1];if(from==VINTAGE)vintageShell[i]=Integer.parseInt(line[2]);files[i]=from==10?"cart"+(i-10):"color"+i;}r.close();}
 int dp(int n){return (int)(n*getResources().getDisplayMetrics().density);}
 protected void onCreate(Bundle state){super.onCreate(state);
 try{rows("color.csv",0,9);rows("models.csv",10,10);rows("meets-en.csv",20,6);rows("s1.csv",26,25);rows("v7.csv",51,2);rows("smart.csv",53,2);rows("ura.csv",55,1);rows("mini.csv",56,1);rows("wave1.csv",57,1);
 rows("vintage.csv",VINTAGE,LIBRARY_COUNT-VINTAGE);}catch(Exception e){throw new RuntimeException(e);}
 names[9]="ConnectionV3EN.bin";hashes[9]=Main.ID;files[9]="cart";
 boolean configuring=this instanceof TamaWidget.Configure;
 if(!configuring)Features.launch(this);
 int target=getIntent().getIntExtra("openPet",-1);
 getIntent().removeExtra("openPet");
 boolean hasEN=false,hasJP=false;
 for(int i=3;i<9;i++){hasEN|=getFileStreamPath(files[ENGLISH[i-3]]).exists();hasJP|=getFileStreamPath(files[i]).exists();}
 english=getSharedPreferences("library",0).getBoolean("english",hasEN||!hasJP);
 if(target>=20&&target<26)english=true;
 if(target>=3&&target<9)english=false;
 Pastel ui=new Pastel(this); ScrollView scroll=new ScrollView(this);scroll.setFitsSystemWindows(true);ui.paper(scroll);scroll.setVerticalScrollBarEnabled(false);
 list=ui.box(true);list.setBackground(ui.shape(Pastel.cream,26));list.setPadding(dp(12),dp(12),dp(12),dp(18));
 FrameLayout.LayoutParams frame=new FrameLayout.LayoutParams(-1,-2);frame.setMargins(dp(9),dp(10),dp(9),dp(12));scroll.addView(list,frame);setContentView(scroll);
 list.addView(ui.header(configuring?"My Tama":getApplicationInfo().loadLabel(getPackageManager()).toString(),configuring?"Pick a home screen pet":"Choose a Tama to play"));
 LinearLayout actions=ui.box(false);ui.add(list,actions,-2,7);
 if(!configuring)ui.split(actions,ui.choice("Local IR",Pastel.mint,()->new Pastel(this).menu("Local infrared","Connection V3",new String[]{"Open Connection V3 and tap its menu","Choose Local infrared on both devices","Use the same Wi-Fi or paired Bluetooth"},(d,i)->{})),-2);
 if(!configuring)Features.friends(this,ui,actions);
 importButton=new Button(this);ui.pill(importButton,Pastel.lilac,15);importButton.setText("＋  Import");importButton.setOnClickListener(v->pick());ui.split(actions,importButton,-2);
 if(!configuring)Features.sync(this,ui);
 String[][] bounds=new String[10][];
 try(BufferedReader r=new BufferedReader(new InputStreamReader(getAssets().open("layout.csv")))){for(int k=0;k<10;k++)bounds[k]=r.readLine().split(",");}catch(IOException e){throw new IllegalStateException(e);}
 LinearLayout grid=null;
 String[] classic={"P1","P1 JP","P2 JP","Angel","Mothra","Morino","Umino","Genjintch","TamaOtch","Yasashii"};
 String[][] skins=new String[2][];try(BufferedReader r=new BufferedReader(new InputStreamReader(getAssets().open("skins.csv")))){r.readLine();skins[1]=r.readLine().split(",");}catch(Exception ignored){}
 for(int i=0;i<(configuring?COUNT:LIBRARY_COUNT);i++){if(i>=20&&i<26)continue;final int j=i;
  if(i==42)ui.add(list,ui.text("m!x & Pix   •   Experimental",17,Pastel.ink),-2,14);
  if(i==26)ui.add(list,ui.text("Color   •   English & Japanese",17,Pastel.ink),-2,14);
  if(i==51)ui.add(list,ui.text("Tama-Go & Friends   \u2022   Experimental",17,Pastel.ink),-2,14);
  if(i==53)ui.add(list,ui.text("Smart   \u2022   Experimental",17,Pastel.ink),-2,14);
  if(i==55)ui.add(list,ui.text("Uratama & Mini   \u2022   Experimental",17,Pastel.ink),-2,14);
  if(i==57)ui.add(list,ui.text("Pix Wave 1   •   Test core",17,Pastel.ink),-2,14);
  if(i==VINTAGE)ui.add(list,ui.text("Classic editions   •   Experimental",17,Pastel.ink),-2,14);
  int first=i>=VINTAGE?VINTAGE:i==57?57:i>=55?55:i>=53?53:i>=51?51:i<3?0:i<9?3:i==9?9:10;
  if(i==first&&i<51){
   LinearLayout group=ui.box(false);group.setPadding(dp(5),0,dp(5),0);
   group.addView(ui.text(i==0?"Tamagotchi ON":i==3?"Meets":i==9?"Connection":"Classic",17,Pastel.ink),new LinearLayout.LayoutParams(0,-2,1));
   if(i==3){
    en=ui.choice("English",Pastel.lilac,()->language(true,true));
    jp=ui.choice("Japanese",Pastel.lilac,()->language(false,true));
    for(TextView chip:new TextView[]{en,jp}){
     chip.setTextSize(13);chip.setPadding(dp(12),0,dp(12),0);chip.setMinHeight(dp(42));
     LinearLayout.LayoutParams params=new LinearLayout.LayoutParams(-2,-2);
     params.leftMargin=dp(5);group.addView(chip,params);
    }
   }else group.addView(ui.text(i==10?"Experimental":"English",12,Pastel.rose));
   ui.add(list,group,-2,12);
  }
  int columns=i<9?3:i==9?1:2;
  if((i-first)%columns==0){grid=ui.box(false);ui.add(list,grid,-2,2);}
  LinearLayout tile=ui.box(i<9);tile.setGravity(Gravity.CENTER);
  tile.setPadding(dp(4),dp(5),dp(4),dp(5));tile.setBackground(ui.shape(i<3?Pastel.mint:i<9?Pastel.lilac:i==9?Pastel.pink:(i/2)%2==0?0xffffebd2:0xffd8f4ee,16));
  android.graphics.Bitmap img=i>=VINTAGE?ui.thumbnail(10+vintageShell[i],bounds[vintageShell[i]]):i==57?ui.thumbnail(49,null):i==56?ui.asset("mini.jpg",4):i==55?ui.asset("ura.jpg",2):i>=53?ui.asset("smart.jpg",4):i>=51?ui.asset(i==51?"v7go.jpg":"v7friends.jpg",4):i>=26?ui.thumbnail(i,null):i==9?ui.preview(1,skins[1]):ui.thumbnail(i,i<9?null:bounds[i-10]);
  int sz=dp(i<9?54:i==9?54:42);tile.addView(ui.photo(img,i==9?14:26),sz,sz);
  String title=i>=26?titleFor(i):i<9?labels[i].substring(labels[i].indexOf(' ')+1):i==9?"Connection V3":classic[i-10];
  TextView name=ui.text(title,i<9?13:i==9?17:14,Pastel.ink);name.setGravity(Gravity.CENTER);name.setMaxLines(2);
  name.setAutoSizeTextTypeUniformWithConfiguration(10,i<9?13:i==9?17:14,1,2);
  if(i<9)tile.addView(name,-1,dp(34));else tile.addView(name,new LinearLayout.LayoutParams(0,dp(35),1));
  if(i==9)tile.addView(ui.text("39 shells  ›  ",12,Pastel.rose));
  ui.split(grid,tile,-2);
  if(j>=3&&j<9)meets[j-3]=tile;
  tile.setOnClickListener(v->{
   if(busy)return;
   int id=version(j);
   File file=getFileStreamPath(files[id]);
   if(!file.isFile()||(id<26&&color(id)&&file.length()!=8388608L)){pick();return;}
   if(configuring){((TamaWidget.Configure)this).assign(id,img,id<10||id>=20?titleFor(id):title);return;}
   if(id>=51&&id<VINTAGE){startActivity(new Intent(this,id==57?WaveGame.class:id==56?MiniGame.class:id==55?UraGame.class:id>=53?SmartGame.class:V7Game.class).putExtra("model",id));return;}
   Intent intent=new Intent(this,color(id)?ColorGame.class:id==9?Main.class:org.pocketclassic.Main.class);
   intent.putExtra("model",id);intent.putExtra("title",color(id)?titleFor(id):id==9?labels[id]:names[id]);startActivity(intent);
  });
  if(!configuring&&state==null&&version(j)==target&&getFileStreamPath(files[target]).exists())tile.post(tile::performClick);
 }
 language(english,false);
 TextView foot=ui.text(configuring?"Tap your widget to play.":"Each Tama has its own save.",13,Pastel.ink);foot.setGravity(Gravity.CENTER);ui.add(list,foot,32,9);
 }
 void pick(){if(!busy)startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"),1);}
 // Check bytes rather than ZIP paths. Only install files with known digests.
 int read(InputStream in,byte[] data)throws Exception{
  int total=0,n;
  while(total<data.length&&(n=in.read(data,total,data.length-total))!=-1)total+=n;
  if(total==0||in.read()!=-1)return -1;
  MessageDigest md=MessageDigest.getInstance("SHA-256");md.update(data,0,total);
  StringBuilder hash=new StringBuilder();
  for(byte b:md.digest())hash.append(String.format(Locale.US,"%02X",b&255));
  int id=Arrays.asList(hashes).indexOf(hash.toString());
  if(id<0)return -1;
  File tmp=getFileStreamPath(files[id]+".new");
  try{
   try(FileOutputStream o=new FileOutputStream(tmp)){o.write(data,0,total);o.getFD().sync();}
   if(!tmp.renameTo(getFileStreamPath(files[id])))throw new IOException("Import failed");
  }finally{if(tmp.exists())tmp.delete();}
  return id;
 }
 BitSet importStream(BufferedInputStream in)throws Exception{
  BitSet found=new BitSet(LIBRARY_COUNT);byte[] buffer=new byte[16777216];
  in.mark(4);int a=in.read(),b=in.read();in.reset();
  if(a==80&&b==75){
   try(ZipInputStream zip=new ZipInputStream(in)){
    ZipEntry e;int entries=0;long total=0;
    byte[] drain=new byte[32768];
    while((e=zip.getNextEntry())!=null){
     if(++entries>512)throw new IOException("Too many files. Try a smaller ZIP.");
     if(e.isDirectory())continue;
     if(e.getSize()<=16777216){
      int id=read(zip,buffer);if(id>=0)found.set(id);
     }
     long skipped=0;int n;
     while((n=zip.read(drain))!=-1)if((skipped+=n)+total>536870912L)throw new IOException("Try a smaller ZIP.");
     total+=e.getSize();
     if(total>536870912L)throw new IOException("Try a smaller ZIP.");
    }
   }
  }else{int id=read(in,buffer);if(id>=0)found.set(id);}
  return found;
 }
 void imported(BitSet found,String error){
  busy=false;importButton.setText("＋  Import");
  if(error!=null||found.isEmpty()){
   new Pastel(this).menu("Import help",error!=null?error:"No compatible firmware found. Choose a supported BIN or ZIP. English Meets requires the full patched 8 MB ROM. A patch file alone or a different revision won’t match.",new String[]{"Choose a file"},(d,i)->pick());return;
  }
  boolean enFound=!found.get(20,26).isEmpty(),jpFound=!found.get(3,9).isEmpty();
  if(enFound!=jpFound)language(enFound,true);
  else language(english,false);
  String msg=found.cardinality()==1?titleFor(found.nextSetBit(0))+" imported":found.cardinality()+" compatible ROMs imported";
  Toast.makeText(this,msg,Toast.LENGTH_LONG).show();
 }
 protected void onActivityResult(int req,int status,Intent data){
  if(req!=1||status!=RESULT_OK||data==null||data.getData()==null)return;
  busy=true;importButton.setText("Reading…");
  new Thread(()->{
   try(BufferedInputStream in=new BufferedInputStream(getContentResolver().openInputStream(data.getData()))){
    BitSet ids=importStream(in);runOnUiThread(()->imported(ids,null));
   }catch(Exception ex){runOnUiThread(()->imported(null,"Couldn’t import that file. Choose an unencrypted ZIP or a complete BIN."));}
  }).start();
 }
}
