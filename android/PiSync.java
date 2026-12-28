package org.pocketv3;
import android.util.AtomicFile;
import android.util.Base64;
import android.widget.*;
import java.io.*;
import java.util.*;
import java.nio.*;
import org.json.*;
import okhttp3.*;

final class PiSync {
 final Library a;
 final String root;
 final Pastel theme;
 int slot;
 String[] titles=new String[26];
 PiSync(Library app){
  a=app;theme=new Pastel(a);root=Friends.server(a);
  if(root.isEmpty()){Friends.settings(a);return;}
  for(int i=0;i<titles.length;i++)titles[i]=a.titleFor(i);
  call("status",null,r->{
   boolean linked=r.getBoolean("linked");
   String detail=(linked?"Linked to ":"Primary profile ")+r.getString("profile")+"  •  Device "+r.getString("device");
   theme.menu("Pi sync",detail,new String[]{"Save to Pi","Resume from Pi","Restore previous Pi save",linked?"Leave profile":"Link a device",linked?"Back":"Use a link code",linked?"Done":"Disconnect all linked devices"},(d,i)->{
    if(i<3)choose(new String[]{"push","pull","previous"}[i]);
    else if(linked&&i==3||!linked&&i==5)confirm(linked?"Leave this profile?":"Disconnect all linked devices?","Your local saves stay on this device.",()->call("unlink",null,v->notice("Unlinked")));
    else if(!linked&&i==3)call("offer",null,v->theme.menu("Your private link code",v.getString("pin")+"  •  One use within five minutes. Enter on your other device only.",new String[]{"Done"},(x,j)->{}));
    else if(!linked&&i==4){
     EditText pin=new EditText(a);pin.setInputType(2);pin.setHint("12-digit temporary code");
     theme.show("Use a link code","Use the primary device’s profile, chats and Pi saves. Local saves stay separate.",new String[]{"Link this device"},null,-1,pin,(x,j)->{
      try{call("join",new JSONObject().put("pin",pin.getText().toString().trim()),v->notice("Linked to "+v.getString("profile")));}catch(Exception e){notice(e.getMessage());}
     });
    }
   });
  });
 }
 interface Done{void run(JSONObject reply)throws Exception;}
 void notice(String s){Toast.makeText(a,s,Toast.LENGTH_LONG).show();}
 void confirm(String title,String detail,Runnable action){theme.menu(title,detail,new String[]{"Continue","Cancel"},(d,i)->{if(i==0)action.run();});}
 void call(String action,JSONObject data,Done cb){
  if(a.busy)return;
  a.busy=true;
  new Thread(()->{
   try{
    JSONObject o=data==null?new JSONObject():data;
    o.put("action",action).put("slot",slot);
    Request req=new Request.Builder().url(root+"/profile").header("Authorization","Bearer "+Friends.key(a,root))
      .post(RequestBody.create(MediaType.parse("application/json"),o.toString())).build();
    try(Response res=Friends.net.newCall(req).execute()){
     if(!res.isSuccessful())throw new IOException(res.code()==403?"Ask your host to add your device code.":"Check the Pi address and update the server.");
     JSONObject r=new JSONObject(res.body().string());
     if(r.has("error"))throw new IOException(r.getString("error"));
     a.runOnUiThread(()->{
      a.busy=false;if(a.isFinishing()||a.isDestroyed()||!root.equals(Friends.server(a)))return;
      try{cb.run(r);}catch(Exception e){notice(e.getMessage());}
     });
    }
   }catch(Exception e){a.runOnUiThread(()->{a.busy=false;notice("Pi sync • "+e.getMessage());});}
  },"Pi sync").start();
 }
 void choose(String op){
  ArrayList<Integer> ids=new ArrayList<>();ArrayList<String> items=new ArrayList<>();
  for(int j=0;j<titles.length;j++)if(a.getFileStreamPath(a.files[j]).exists()){ids.add(j);items.add(titles[j]);}
  if(ids.isEmpty()){notice("Import your ROM in the library first.");return;}
  theme.menu("Choose a Tama","Only installed models are shown",items.toArray(new String[0]),(x,i)->{
   slot=ids.get(i);
   if(CareService.busy()||LivePet.current!=null||LivePet.games!=0){notice("Stop background play, pause the widget and close the active Tama first.");return;}
   final int generation=LivePet.epoch;
   final File file=a.getFileStreamPath(Library.color(slot)?"color"+slot+".state":a.hashes[slot]+".sav");
   AtomicFile local=new AtomicFile(file);
   call("inspect",null,h->{
    int rev=h.getInt("rev");boolean push="push".equals(op);
    if(!push&&rev<("previous".equals(op)?2:1)){notice("No matching Pi save yet.");return;}
    String detail=rev==0?"Empty Pi slot":"Pi version "+rev+(h.optBoolean("other")?" from another device":"")+" • "+new Date(h.getLong("stamp")*1000);
    confirm((push?"Save to Pi":"previous".equals(op)?"Load previous version":"Resume from Pi")+" • "+titles[slot],detail+(push?". The previous Pi version is kept.":". Your local save will be backed up and replaced."),()->{
     try{
      idle(generation);
      JSONObject q=new JSONObject().put("profile",h.getString("profile")).put("rev",rev);
      if(push){
       if(!file.exists())throw new IOException("Play this Tama first to create a save.");
       q.put("data",Base64.encodeToString(local.readFully(),Base64.NO_WRAP));
      }
      call(op,q,r->{
       if(!push){
        byte[] bytes=Base64.decode(r.getString("data"),Base64.DEFAULT);
        if(!valid(slot,bytes))throw new IOException("Invalid save. Nothing changed.");
        idle(generation);
        if(file.exists())write(new AtomicFile(new File(file+".before-pi")),local.readFully());
        write(local,bytes);LivePet.epoch++;
       }
       notice((push?"Saved to Pi":"Open your Tama to resume")+" • Version "+r.getInt("rev"));
      });
     }catch(Exception e){notice(e.getMessage());}
    });
   });
  });
 }
 static void idle(int generation)throws IOException{
  if(generation!=LivePet.epoch||CareService.busy()||LivePet.current!=null||LivePet.games!=0)throw new IOException("Pet started. Pause it and try again.");
 }
 static void write(AtomicFile f,byte[] data)throws IOException{
  FileOutputStream s=f.startWrite();try{s.write(data);f.finishWrite(s);}catch(IOException e){f.failWrite(s);throw e;}
 }
 static boolean valid(int id,byte[] data){
  if(data.length<12)return false;
  ByteBuffer b=ByteBuffer.wrap(data).order(ByteOrder.LITTLE_ENDIAN);
  if(id==9)return data.length==3088&&b.getInt()==0x31535633&&(data[1789]&255)<7&&(data[2933]&255)<4&&(data[2958]&255)<=64&&(data[2959]&255)<=64&&(data[2956]&255)<=8&&(data[2953]&255)<8;
  if(id>=10&&id<20)return data.length==1198&&b.getInt()==0x50430000+id-10;
  if(data.length<168876||b.getInt()!=0x54313853||b.getInt()!=1||b.getInt()!=2776)return false;
  int n=168876;for(int i=n-2048;i<168876;i++){if(data[i]!=0&&data[i]!=1)return false;n+=4096*data[i];}
  return n==data.length;
 }
}
