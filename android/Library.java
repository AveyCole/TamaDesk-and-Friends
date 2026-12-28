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
 public void onRequestPermissionsResult(int code,String[] p,int[] g){super.onRequestPermissionsResult(code,p,g);Alerts.permission(this,code,g);}
 String[] names=new String[20],hashes=new String[20],files=new String[20];
 String[] labels={"ON Wonder Garden","ON Magic","ON Fairy","Meets Sweets","Meets Sanrio","Meets Pastel","Meets Magical","Meets Fantasy","Meets Fairy","Connection V3"};
 Button importButton;LinearLayout list;boolean busy;
 void rows(String csv,int from,int count)throws Exception{BufferedReader r=new BufferedReader(new InputStreamReader(getAssets().open(csv)));for(int i=from;i<from+count;i++){String[] line=r.readLine().split(",");names[i]=line[0]+(from==10?".bin":"");hashes[i]=line[1];files[i]=from==10?"cart"+(i-10):"color"+i;}r.close();}
 int dp(int n){return (int)(n*getResources().getDisplayMetrics().density);}
 protected void onCreate(Bundle state){super.onCreate(state);
 try{rows("color.csv",0,9);rows("models.csv",10,10);}catch(Exception e){throw new RuntimeException(e);}
 names[9]="ConnectionV3EN.bin";hashes[9]=Main.ID;files[9]="cart";
 boolean configuring=this instanceof TamaWidget.Configure;
 if(!configuring&&"org.pocketv3.OPEN_FRIENDS".equals(getIntent().getAction())){getIntent().setAction(null);Friends.open(this);}
 int target=getIntent().getIntExtra("openPet",-1);
 getIntent().removeExtra("openPet");
 Pastel ui=new Pastel(this); ScrollView scroll=new ScrollView(this);scroll.setFitsSystemWindows(true);ui.paper(scroll);scroll.setVerticalScrollBarEnabled(false);
 list=ui.box(true);list.setBackground(ui.shape(Pastel.cream,26));list.setPadding(dp(12),dp(12),dp(12),dp(18));
 FrameLayout.LayoutParams frame=new FrameLayout.LayoutParams(-1,-2);frame.setMargins(dp(9),dp(10),dp(9),dp(12));scroll.addView(list,frame);setContentView(scroll);
 list.addView(ui.header(configuring?"My Tama":"TamaDroid Link",configuring?"Pick a home screen pet":"Choose a Tama to play"));
 LinearLayout actions=ui.box(false);ui.add(list,actions,-2,7);
 if(!configuring)ui.split(actions,ui.choice("Local IR",Pastel.mint,()->new Pastel(this).menu("Local infrared","Connection V3",new String[]{"Open Connection V3 and tap its menu","Choose Local infrared on both devices","Use the same Wi-Fi or paired Bluetooth"},(d,i)->{})),-2);
 if(!configuring)ui.split(actions,ui.choice("Friends",Pastel.lilac,()->Friends.open(this)),-2);
 importButton=new Button(this);ui.pill(importButton,Pastel.lilac,15);importButton.setText("＋  Import");importButton.setOnClickListener(v->pick());ui.split(actions,importButton,-2);
 if(!configuring)ui.add(list,ui.choice("Pi sync   •   Link devices and saves",Pastel.pink,()->{if(!busy)new PiSync(this);}),-2,6);
 String[][] bounds=new String[10][];
 try(BufferedReader r=new BufferedReader(new InputStreamReader(getAssets().open("layout.csv")))){for(int k=0;k<10;k++)bounds[k]=r.readLine().split(",");}catch(IOException e){throw new IllegalStateException(e);}
 LinearLayout grid=null;
 String[] classic={"P1","P1 JP","P2 JP","Angel","Mothra","Morino","Umino","Genjintch","TamaOtch","Yasashii"};
 String[][] skins=new String[2][];try(BufferedReader r=new BufferedReader(new InputStreamReader(getAssets().open("skins.csv")))){r.readLine();skins[1]=r.readLine().split(",");}catch(Exception ignored){}
 for(int i=0;i<20;i++){final int j=i;
  int first=i<3?0:i<9?3:i==9?9:10;
  if(i==first){
   LinearLayout group=ui.box(false);group.setPadding(dp(5),0,dp(5),0);
   group.addView(ui.text(i==0?"Tamagotchi ON":i==3?"Meets":i==9?"Connection":"Classic",17,Pastel.ink),new LinearLayout.LayoutParams(0,-2,1));
   group.addView(ui.text(i==3?"Japanese":i==10?"Experimental":"English",12,Pastel.rose));ui.add(list,group,-2,12);
  }
  int columns=i<9?3:i==9?1:2;
  if((i-first)%columns==0){grid=ui.box(false);ui.add(list,grid,-2,2);}
  LinearLayout tile=ui.box(i<9);tile.setGravity(Gravity.CENTER);
  tile.setPadding(dp(4),dp(5),dp(4),dp(5));tile.setBackground(ui.shape(i<3?Pastel.mint:i<9?Pastel.lilac:i==9?Pastel.pink:(i/2)%2==0?0xffffebd2:0xffd8f4ee,16));
  android.graphics.Bitmap img=i==9?ui.preview(1,skins[1]):ui.thumbnail(i,i<9?null:bounds[i-10]);
  int sz=dp(i<9?54:i==9?54:42);tile.addView(ui.photo(img,i==9?14:26),sz,sz);
  String title=i<9?labels[i].substring(labels[i].indexOf(' ')+1):i==9?"Connection V3":classic[i-10];
  TextView name=ui.text(title,i<9?13:i==9?17:14,Pastel.ink);name.setGravity(Gravity.CENTER);name.setMaxLines(2);
  name.setAutoSizeTextTypeUniformWithConfiguration(10,i<9?13:i==9?17:14,1,2);
  if(i<9)tile.addView(name,-1,dp(34));else tile.addView(name,new LinearLayout.LayoutParams(0,dp(35),1));
  if(i==9)tile.addView(ui.text("39 shells  ›  ",12,Pastel.rose));
  ui.split(grid,tile,-2);
  tile.setOnClickListener(v->{if(busy)return;if(!getFileStreamPath(files[j]).exists()||(j<9&&getFileStreamPath(files[j]).length()!=8388608L)){pick();return;}
  if(configuring){((TamaWidget.Configure)this).assign(j,img,j<10?labels[j]:title);return;}
  Intent intent=new Intent(this,j<9?ColorGame.class:j==9?Main.class:org.pocketclassic.Main.class);
  intent.putExtra("model",j);intent.putExtra("title",j<10?labels[j]:names[j]);startActivity(intent);});
  if(!configuring&&state==null&&j==target&&getFileStreamPath(files[j]).exists())tile.post(tile::performClick);
 }
 TextView foot=ui.text(configuring?"Tap your widget to play.":"Each Tama has its own save.",13,Pastel.ink);foot.setGravity(Gravity.CENTER);ui.add(list,foot,32,9);
 }
 void pick(){if(!busy)startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"),1);}
 int read(InputStream f,String name)throws Exception{
 int wanted=name==null?-1:Arrays.asList(names).indexOf(name);
 ByteArrayOutputStream out=new ByteArrayOutputStream();int n,total=0;byte[] buf=new byte[32768];
 while((n=f.read(buf))!=-1){total+=n;if(total>16777216)throw new IOException("Oversize entry");if((name==null||wanted>=0)&&total<=8388608)out.write(buf,0,n);}
 if(out.size()!=total||total==0)return 0;
 byte[] bytes=out.toByteArray();StringBuilder key=new StringBuilder();for(byte b:MessageDigest.getInstance("SHA-256").digest(bytes))key.append(String.format(Locale.US,"%02X",b&255));int i=Arrays.asList(hashes).indexOf(key.toString());if(i<0)return 0;
 try(FileOutputStream o=openFileOutput(files[i]+".new",0)){o.write(bytes);o.getFD().sync();}if(!getFileStreamPath(files[i]+".new").renameTo(getFileStreamPath(files[i])))throw new IOException("Import failed");return 1;}
 protected void onActivityResult(int req,int status,Intent data){if(status!=RESULT_OK||data==null)return;
 busy=true;importButton.setText("Reading…");new Thread(()->{String report;
 try(BufferedInputStream in=new BufferedInputStream(getContentResolver().openInputStream(data.getData()))){
 in.mark(4);int a=in.read(),b=in.read();in.reset();int found=0;
 if(a==80&&b==75){try(ZipInputStream z=new ZipInputStream(in)){ZipEntry e;int entries=0;while((e=z.getNextEntry())!=null&&++entries<=80)found+=read(z,e.getName());}}else found=read(in,null);
 report=found+" compatible ROMs imported";}catch(Exception ex){report=ex.toString();}
 final String text=report;runOnUiThread(()->{busy=false;importButton.setText("＋  Import");Toast.makeText(this,text,Toast.LENGTH_LONG).show();});}).start();}
}
