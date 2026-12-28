package org.pocketv3;
import android.app.*;
import android.os.*;
import android.graphics.drawable.*;
import android.widget.*;
import android.view.*;
import android.content.*;
import java.util.*;
import java.security.*;
import java.io.*;
import java.util.concurrent.*;
import okhttp3.*;
import okio.ByteString;
import org.json.*;

final class Friends {
 static final int[] guestColors={0xffffcade,0xffffd5b0,0xffffed99,0xffacecd6,0xffb8e1ff,0xffddcbff};
 int misses;
 final String ROOT;
 static String server(Context c){return Alerts.prefs(c).getString("server","");}
 static void open(Activity a){
  if(server(a).isEmpty())settings(a);else new Friends(a);
 }
 static void settings(Activity a){
  EditText url=new EditText(a);url.setSingleLine();url.setText(server(a));url.setHint("https://…ts.net");
  new Pastel(a).show("TamaLink","Only join a host you trust. Each server gets a different friend code.",new String[]{"Join server","Use local play only"},null,-1,url,(dialog,i)->{
   String root=url.getText().toString().trim().toLowerCase(Locale.US).replaceFirst("/$","");
   if(i==0&&!root.matches("https://(?=.{3,100}$)([a-z0-9][a-z0-9-]*[.])+[a-z]{2,}")){
    Toast.makeText(a,"Paste the full HTTPS address from the host",Toast.LENGTH_LONG).show();return;
   }
   Alerts.set(a,0);
   Alerts.prefs(a).edit().putString("server",i==0?root:"").apply();
   if(i==0)new Friends(a);
  });
 }
 static final OkHttpClient net=new OkHttpClient.Builder().followRedirects(false).retryOnConnectionFailure(false).pingInterval(12,TimeUnit.SECONDS).build();
 static synchronized String key(Context c,String root){
  SharedPreferences p=c.getSharedPreferences("tamalink",0);
  String k=p.getString("key/"+root,null);
  if(k==null){byte[] r=new byte[32];new SecureRandom().nextBytes(r);k=ByteString.of(r).hex();
   if(!p.edit().putString("key/"+root,k).commit())throw new IllegalStateException("Could not save identity");}
  return k;
 }
 static String id(String k){return String.format(Locale.US,"%012d",Long.parseLong(ByteString.encodeUtf8(k).sha256().hex().substring(0,14),16)%1000000000000L);}
 String activeCode; String displayName,friendName="Tama friend";
 void editName(){
  EditText e=new EditText(a);e.setHint("Your display name");e.setText(displayName);e.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(16)});
  new Pastel(a).show("Chat name","Up to 16 characters",new String[]{"Save name"},null,-1,e,(dialog,i)->{
   String n=e.getText().toString().replace("[","").replace("]","").trim();
   a.getSharedPreferences("tamalink",0).edit().putString("name",n).apply();displayName=n;nameLabel.setText(n.isEmpty()?"Set chat name":n+"   •   Edit");
  });
 }
 final android.media.SoundPool sounds=new android.media.SoundPool.Builder().setMaxStreams(1)
  .setAudioAttributes(new android.media.AudioAttributes.Builder().setUsage(android.media.AudioAttributes.USAGE_ASSISTANCE_SONIFICATION).build()).build();
 int dots,chime;
 long edited;
 boolean incomingTyping;
 JSONArray history;
 void cues(JSONObject j){
  JSONArray cur=j.optJSONArray("messages");if(cur==null||selected.isEmpty())return;
  boolean typing=j.optBoolean("typing"),arrived=false;
  if(history!=null){
   int overlap=Math.min(history.length(),cur.length());
   outer:for(;overlap>0;overlap--){
    for(int i=0;i<overlap;i++)if(!history.optJSONObject(history.length()-overlap+i).toString().equals(cur.optJSONObject(i).toString()))continue outer;
    break;
   }
   for(int i=overlap;i<cur.length();i++)if(!cur.optJSONObject(i).optBoolean("mine"))arrived=true;
  }
  if((arrived||typing&&!incomingTyping)&&dialog.isShowing()&&(game==null||!game.mute))
   sounds.play(arrived?chime:dots,0.7f,0.7f,1,0,1);
  incomingTyping=typing;history=cur;
 }
 TextView nameLabel;
 final Activity a;final Main game;final String secret;
 final Dialog dialog;final Handler ui=new Handler(Looper.getMainLooper());
 LinearLayout panel,list;TextView status;EditText entry;ScrollView scroll;
 String selected="",last="";boolean busy,closed,joining,refreshing;Runnable deferred;TextView submit;int mint=0xffccf4ec,pink=0xffffdbe8,purple=0xff37315f;
 WebSocket pending;
 LinearLayout head,compact,composer;
 TextView copyCode,back,topic;
 String contactState="";
 boolean publicRoom(){return "plaza".equals(selected);}
 int fontIndex;
 final int[] sizes={13,16,19,22,26};
 int bubbleColor(){return Alerts.prefs(a).getInt("bubbleColor",3);}
 void colorMenu(){
  String[] labels={"Rose","Peach","Lemon","Mint","Sky","Lilac"};
  labels[bubbleColor()]+="   ✓";
  new Pastel(a).menu("Bubble color","For new messages",labels,(d,i)->Alerts.prefs(a).edit().putInt("bubbleColor",i).apply());
 }
 void sizeMenu(){
  String[] labels={"Small","Standard","Medium","Large","Extra large"};
  labels[fontIndex]+="   ✓";
  new Pastel(a).menu("Bubble size","For all conversations",labels,(d,i)->{
   fontIndex=i;Alerts.prefs(a).edit().putInt("bubbleSize",i).apply();
   boolean end=!scroll.canScrollVertically(1);
   for(int n=0;n<list.getChildCount();n++)if("message".equals(list.getChildAt(n).getTag()))scale((TextView)list.getChildAt(n));
   if(end)scroll.post(()->scroll.scrollTo(0,list.getHeight()));
  });
 }
 void scale(TextView t){
  t.setTag("message");t.setTextSize(sizes[fontIndex]);int pad=dp(8+fontIndex);
  t.setPadding(dp(11+fontIndex),pad,dp(11+fontIndex),pad);
 }
 void alertsMenu(){
  String[] opts=Alerts.modes.clone();opts[Alerts.mode(a)]+="   ✓";
  new Pastel(a).menu("Chat alerts","Messages, friend requests and play invites. Uses a background connection.",opts,(d,i)->Alerts.set(a,i));
 }
 void options(){
  final String dest=selected;
  Pastel ui=new Pastel(a);
  if(publicRoom()){
   ui.menu("Tama Plaza","Public • 60 posts, up to 24 hours",new String[]{"Bubble size","Chat alerts","Edit chat name","Bubble color"},(d,i)->{if(i==0)sizeMenu();else if(i==1)alertsMenu();else if(i==2)editName();else colorMenu();});return;
  }
  String op=contactState.equals("invite")?"join":contactState.equals("invited")?"cancel":"invite";
  String link=game==null?"Open Friends in V3 to link":op.equals("join")?"Join V3":op.equals("cancel")?"Cancel invitation":"Invite to V3";
  ui.menu("Friend details",friendName,new String[]{"Copy friend code","Copy my code",link,"Bubble size","Chat alerts","Bubble color","Remove friend"},(d,i)->{
   if(!dest.equals(selected))return;
   if(i<2){((ClipboardManager)a.getSystemService("clipboard")).setPrimaryClip(ClipData.newPlainText("Friend code",i==0?dest:id(secret)));return;}
   if(i==2){if(game!=null&&!contactState.equals("sent")&&!contactState.equals("request"))request(op,dest,"");return;}
   if(i==3){sizeMenu();return;}if(i==4){alertsMenu();return;}if(i==5){colorMenu();return;}
   ui.menu("Remove friend?","This clears your shared chat",new String[]{"Remove friend and chat"},(x,y)->{if(dest.equals(selected))request("remove",dest,"");});
  });
 }
 void layoutChat(){
  boolean inbox=selected.isEmpty();
  head.setVisibility(inbox?View.VISIBLE:View.GONE);copyCode.setVisibility(inbox?View.VISIBLE:View.GONE);
  compact.setVisibility(inbox?View.GONE:View.VISIBLE);back.setVisibility(inbox?View.VISIBLE:View.GONE);
  topic.setText(incomingTyping?(publicRoom()?"Someone is typing…":friendName+" •••"):publicRoom()?"Tama Plaza • Public":friendName);
  status.setVisibility(inbox?View.VISIBLE:View.GONE);
 }
 void notice(String message){status.setText(message);status.setVisibility(View.VISIBLE);}

 int dp(int n){return Math.round(n*a.getResources().getDisplayMetrics().density);}
 void style(TextView t,int color){GradientDrawable g=new GradientDrawable();g.setColor(color);g.setCornerRadius(dp(18));t.setBackground(g);t.setTextColor(purple);t.setPadding(dp(12),dp(9),dp(12),dp(9));}
 TextView row(LinearLayout l,String s,int color,Runnable action){
  TextView t=new TextView(a);t.setText(s);t.setTextSize(16);style(t,color);
  if(action!=null){t.setMinHeight(dp(45));t.setGravity(17);t.setTypeface(null,1);t.setOnClickListener(v->action.run());}
  LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,-2);p.bottomMargin=dp(9);l.addView(t,p);return t;
 }
 Friends(Activity activity){
  a=activity;game=a instanceof Main?(Main)a:null;ROOT=server(a);secret=key(a,ROOT);
  fontIndex=Alerts.prefs(a).getInt("bubbleSize",1);Alerts.visible=new java.lang.ref.WeakReference<>(this);
  dots=sounds.load(a,R.raw.typingdots,1);chime=sounds.load(a,R.raw.received,1);
  dialog=new Dialog(a);dialog.requestWindowFeature(1);
  panel=new LinearLayout(a);panel.setOrientation(1);panel.setPadding(dp(14),dp(16),dp(14),dp(14));
  GradientDrawable g=new GradientDrawable();g.setColor(0xfffffaf0);g.setCornerRadius(dp(25));panel.setBackground(g);
  Pastel theme=new Pastel(a);displayName=a.getSharedPreferences("tamalink",0).getString("name","");
  head=theme.header("Friends","");panel.addView(head);((LinearLayout.LayoutParams)head.getLayoutParams()).bottomMargin=dp(10);
  LinearLayout words=(LinearLayout)head.getChildAt(1);nameLabel=theme.text(displayName.isEmpty()?"Set chat name":displayName+"   •   Edit",14,Pastel.rose);words.addView(nameLabel);
  head.setOnClickListener(v->new Pastel(a).menu("Friends","Your preferences",new String[]{"Edit chat name","Bubble size","Chat alerts","Bubble color","Change server"},(d,i)->{if(i==4){dialog.dismiss();settings(a);return;}if(i==0)editName();else if(i==1)sizeMenu();else if(i==2)alertsMenu();else colorMenu();}));activeCode=id(secret);
  copyCode=row(panel,"Copy my friend code",pink,()->{((ClipboardManager)a.getSystemService("clipboard")).setPrimaryClip(ClipData.newPlainText("Friend code",activeCode));});
  compact=theme.box(false);compact.setBackground(theme.shape(pink,18));theme.add(panel,compact,48,0);
  TextView prev=theme.choice("‹",pink,()->choose(""));prev.setTextSize(23);prev.setContentDescription("Back to friends");compact.addView(prev,dp(48),-1);
  topic=theme.text("",16,purple);topic.setGravity(17);compact.addView(topic,new LinearLayout.LayoutParams(0,-1,1));
  TextView more=theme.choice("•••",pink,this::options);more.setContentDescription("Chat options");compact.addView(more,dp(52),-1);
  status=row(panel,"Connecting…",0xffefe9ff,null);
  FrameLayout window=new FrameLayout(a);
  GradientDrawable frame=theme.shape(0xffffffff,22);
  frame.setStroke(dp(2),0xffd9d2f4);window.setBackground(frame);
  window.setPadding(dp(11),dp(12),dp(8),dp(12));
  LinearLayout.LayoutParams area=new LinearLayout.LayoutParams(-1,0,1);
  area.topMargin=dp(10);panel.addView(window,area);
  scroll=new ScrollView(a){
   final android.graphics.Paint ink=new android.graphics.Paint(1);
   protected void dispatchDraw(android.graphics.Canvas c){
    super.dispatchDraw(c);
    int h=getHeight();if(h<=0)return;
    int total=Math.max(h,computeVerticalScrollRange());
    float x=getWidth()-dp(5),y=getScrollY(),w=dp(5);
    ink.setColor(0xffeeeafa);c.drawRoundRect(x,y,x+w,y+h,w,w,ink);
    float size=Math.min(h,Math.max(dp(24),h*((float)h/total)));
    float top=y+(h-size)*Math.max(0,Math.min(1,y/Math.max(1,total-h)));
    ink.setColor(total>h?0xffad95df:0xffded6f4);
    c.drawRoundRect(x,top,x+w,top+size,w,w,ink);
   }
  };
  scroll.setVerticalScrollBarEnabled(false);
  list=new LinearLayout(a);list.setOrientation(1);list.setPadding(0,0,dp(13),0);
  scroll.addView(list);window.addView(scroll);
  entry=new EditText(a);entry.setSingleLine();entry.setImeOptions(android.view.inputmethod.EditorInfo.IME_ACTION_SEND);entry.setOnEditorActionListener((v,action,event)->{if(action==android.view.inputmethod.EditorInfo.IME_ACTION_SEND||event!=null&&event.getKeyCode()==KeyEvent.KEYCODE_ENTER){if(event==null||event.getAction()==KeyEvent.ACTION_DOWN&&event.getRepeatCount()==0)submit.performClick();return true;}return false;});entry.setHintTextColor(0xff746593);style(entry,0xffffffff);composer=theme.box(false);theme.add(panel,composer,-2,10);composer.setGravity(Gravity.CENTER_VERTICAL);composer.addView(entry,new LinearLayout.LayoutParams(0,-2,1));
  submit=row(panel,"Add friend",mint,()->{
   String s=entry.getText().toString().trim();
   ((android.view.inputmethod.InputMethodManager)a.getSystemService(Context.INPUT_METHOD_SERVICE)).hideSoftInputFromWindow(entry.getWindowToken(),0);
   if(selected.isEmpty()){s=s.replaceAll("[ -]","");if(!s.matches("[0-9]{12}")){notice("Enter a 12-digit code");return;}request("add",s,"");}
   else if(!s.isEmpty())request("send",selected,s);
  });
  panel.removeView(submit);composer.addView(submit,dp(86),dp(48));((LinearLayout.LayoutParams)submit.getLayoutParams()).leftMargin=dp(9);
  back=row(panel,"Back",pink,()->{if(selected.isEmpty())dialog.dismiss();else choose("");});
  ((LinearLayout.LayoutParams)back.getLayoutParams()).topMargin=dp(10);
  entry.addTextChangedListener(new android.text.TextWatcher(){
   public void beforeTextChanged(CharSequence s,int start,int count,int after){}
   public void afterTextChanged(android.text.Editable e){}
   public void onTextChanged(CharSequence s,int start,int before,int count){
    if(selected.isEmpty()||s.length()==0){edited=0;return;}
    long now=SystemClock.elapsedRealtime();boolean startTyping=now-edited>3500;edited=now;
    if(startTyping&&!busy&&!closed&&!joining)request("sync",selected,"");
   }
  });
  dialog.setContentView(panel);dialog.setOnDismissListener(d->{closed=true;sounds.release();ui.removeCallbacksAndMessages(null);if(pending!=null)pending.cancel();});
  dialog.show();Window w=dialog.getWindow();w.setBackgroundDrawableResource(android.R.color.transparent);w.setLayout(-1,-1);w.setSoftInputMode(16);
  dialog.setOnKeyListener((d,key,event)->{if(key!=KeyEvent.KEYCODE_BACK||selected.isEmpty())return false;if(event.getAction()==KeyEvent.ACTION_UP)choose("");return true;});
  choose("");ui.postDelayed(new Runnable(){public void run(){if(!closed){if(!busy&&!joining)request("sync",selected,"");ui.postDelayed(this,3000);}}},3000);
 }
 void finished(){
  busy=refreshing=false;
  if(deferred!=null){Runnable next=deferred;deferred=null;if(!closed)ui.post(next);}
 }
 void choose(String code){if(closed||joining)return;if(busy){if(refreshing)deferred=()->choose(code);return;}
 submit.setText(code.isEmpty()?"Add":"Send");scroll.scrollTo(0,0);history=null;incomingTyping=false;edited=0;selected=code;friendName="Tama friend";contactState="";layoutChat();last="";submit.setVisibility(View.VISIBLE);entry.setVisibility(View.VISIBLE);list.removeAllViews();entry.setText("");entry.setInputType(code.isEmpty()?2:1);entry.setHint(code.isEmpty()?"Friend code":"Write a message");request("sync",code,"");}
 Request.Builder auth(String path){return new Request.Builder().url(ROOT+path).header("Authorization","Bearer "+secret);}
 void request(String op,String to,String text){
  if(closed||joining)return;
  if(busy){
   if(refreshing&&!op.equals("sync")&&deferred==null)deferred=()->{if(to.equals(selected)||op.equals("add"))request(op,to,text);};
   else if(!op.equals("sync"))notice("Sending…");
   return;
  }
  busy=true;refreshing=op.equals("sync");
  try{
   String body=text;
   if(body.length()>240){finished();notice("Please shorten your message");return;}
   String json=new JSONObject().put("op",op).put("to",to).put("name",displayName).put("color",bubbleColor()).put("typing",edited>0&&SystemClock.elapsedRealtime()-edited<3500&&op.equals("sync")).put("text",body).toString();
   net.newCall(auth("/names/").post(RequestBody.create(MediaType.parse("application/json"),json)).build()).enqueue(new Callback(){
    public void onFailure(Call call,IOException e){ui.post(()->{finished();if(!op.equals("sync")||++misses>=2||last.isEmpty())notice(op.equals("send")?"Send unconfirmed • check chat":"Offline • retrying");});}
    public void onResponse(Call call,Response r){
     try(Response res=r){if(res.code()==403){ui.post(()->{finished();notice("Copy your code above and ask the host to add it.");});return;}if(!res.isSuccessful())throw new IOException();JSONObject j=new JSONObject(res.body().string());
      ui.post(()->{finished();if(closed)return;
       if(j.has("error")){notice(j.optString("error"));return;}
       if(op.equals("add")||(op.equals("send")&&entry.getText().toString().trim().equals(text)))entry.setText("");
       if(op.equals("remove")){choose("");return;}
       misses=0;render(j);
      });
     }catch(Exception e){onFailure(call,new IOException(e));}
    }
   });
  }catch(Exception e){finished();notice("Could not send");}
 }
 int guestColor(int i){return i>=0&&i<guestColors.length?guestColors[i]:pink;}
 void render(JSONObject j){
  activeCode=j.optString("id",activeCode);if(j.optBoolean("linked"))nameLabel.setText(j.optString("name")+"   •   Linked");
  cues(j);layoutChat();if(selected.isEmpty()){notice("Your friends");if(displayName.isEmpty())nameLabel.setText(j.optString("name","Set chat name")+"   •   Edit");}
  if(j.optBoolean("ready")&&game!=null&&!selected.isEmpty()){pair();return;}
  if(j.toString().equals(last))return;
  boolean follow=last.isEmpty()||list.getHeight()-scroll.getHeight()-scroll.getScrollY()<=dp(24);
  int position=scroll.getScrollY();
  last=j.toString();list.removeAllViews();
  if(selected.isEmpty())row(list,"Tama Plaza   •   Public chat",mint,()->choose("plaza"));
  JSONArray f=j.optJSONArray("friends");String state="";
  for(int i=0;i<f.length();i++){
   JSONObject o=f.optJSONObject(i);String id=o.optString("id"),s=o.optString("status");
   if(selected.isEmpty())row(list,o.optString("name","Tama friend")+(s.equals("friends")?"":"   •   "+s),s.equals("request")?pink:mint,()->choose(id));
   if(selected.equals(id)){state=s;friendName=o.optString("name","Tama friend");layoutChat();}
  }
  if(selected.isEmpty()){submit.setVisibility(View.VISIBLE);entry.setVisibility(View.VISIBLE);if(f.length()==0)row(list,"Share your code or add a friend below.",pink,null);return;}
  if(state.isEmpty()){choose("");return;}
  int show=state.equals("request")||state.equals("sent")?View.GONE:View.VISIBLE;
  submit.setVisibility(show);entry.setVisibility(show);
  if(state.equals("request"))row(list,"Accept request",mint,()->request("accept",selected,""));
  else if(state.equals("sent"))row(list,"Request sent",mint,null);
  else if(state.equals("invite")&&game!=null)row(list,"Join V3 invitation",mint,()->request("join",selected,""));
  contactState=state;
  JSONArray m=j.optJSONArray("messages");for(int i=0;i<m.length();i++){JSONObject o=m.optJSONObject(i);boolean own=o.optBoolean("mine");TextView bubble=row(list,o.optString("text"),own&&!o.has("color")?mint:guestColor(o.optInt("color",-1)),null);
   scale(bubble);LinearLayout.LayoutParams params=(LinearLayout.LayoutParams)bubble.getLayoutParams();
   params.width=-2;params.gravity=own?Gravity.END:Gravity.START;bubble.setMaxWidth((int)(a.getResources().getDisplayMetrics().widthPixels*.73));bubble.setLayoutParams(params);}
  if(m.length()==0&&!publicRoom()&&show==View.VISIBLE)row(list,"Send a message to start chatting.",0xffefe9ff,null);if(m.length()==0&&publicRoom())row(list,"Everyone on this server can read and post here.",0xffefe9ff,null);scroll.post(()->scroll.scrollTo(0,follow?list.getHeight():position));
 }
 void pair(){
  joining=true;notice("Waiting for your friend…");game.closeIR();final int seq=game.epoch;
  pending=net.newWebSocket(auth("/ir").build(),new WebSocketListener(){
   void end(WebSocket s){s.cancel();a.runOnUiThread(()->{if(game.epoch==seq){game.closeIR();game.update();game.toast("TamaLink ended");}joining=false;pending=null;});}
   public void onMessage(WebSocket s,String msg){if(!"ready".equals(msg)){end(s);return;}
    a.runOnUiThread(()->{if(closed||seq!=game.epoch){s.cancel();return;}
     game.remote=s;pending=null;game.paused=false;game.speed=1;game.update();dialog.dismiss();game.toast("Paired • use the V3 connection menu");
    });}
   public void onMessage(WebSocket s,ByteString bytes){if(seq!=game.epoch||bytes.size()>64||!game.incoming.offer(bytes.toByteArray()))end(s);}
   public void onFailure(WebSocket s,Throwable t,Response r){end(s);}
   public void onClosing(WebSocket s,int code,String reason){end(s);}
  });
 }
}