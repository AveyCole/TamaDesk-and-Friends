using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using System.Security.Cryptography;
using System.Net;
using System.Net.Http;
using System.Net.Sockets;
using System.Net.WebSockets;
using System.Threading;
using System.Threading.Tasks;
using System.Web.Script.Serialization;

partial class Pocket {
 void OpenFriends(){
  Friends.ShowFor(this,delegate(TcpClient client){
   if(peer!=null||listener!=null){client.Close();throw new IOException("Disconnect local IR first.");}
   Attach(client);
  });
 }
}
sealed partial class Friends:Form {
 static readonly string home=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"TamaDeskLocal-Link");
 static readonly string keyFile=Path.Combine(home,"identity.dat"),serverFile=Path.Combine(home,"server.txt");
 static string secret,myCode;
 public static void Identity(){
  if(secret!=null)return;
  Directory.CreateDirectory(home);
  byte[] key;
  if(!File.Exists(keyFile)){
   key=new byte[32];using(var rng=RandomNumberGenerator.Create())rng.GetBytes(key);
   string tmp=keyFile+"."+Guid.NewGuid().ToString("N");
   File.WriteAllBytes(tmp,ProtectedData.Protect(key,null,DataProtectionScope.CurrentUser));
   try{File.Move(tmp,keyFile);}catch(IOException){if(!File.Exists(keyFile))throw;File.Delete(tmp);}
  }
  key=ProtectedData.Unprotect(File.ReadAllBytes(keyFile),null,DataProtectionScope.CurrentUser);
  if(key.Length!=32)throw new InvalidDataException("Invalid identity. Restore your TamaLink account file.");
  secret=BitConverter.ToString(key).Replace("-","").ToLowerInvariant();
  using(var sha=SHA256.Create()){
   byte[] id=sha.ComputeHash(Encoding.ASCII.GetBytes(secret));long x=0;
   for(int i=0;i<7;i++)x=x*256+id[i];myCode=(x%1000000000000L).ToString("D12");
  }
  StartAlerts();
 }
 static string Pretty(string s){return s.Substring(0,4)+"-"+s.Substring(4,4)+"-"+s.Substring(8);}
 public static void ShowFor(Form owner,Action<TcpClient> accept){
  try{Identity();var f=Application.OpenForms.OfType<Friends>().FirstOrDefault();if(f!=null){f.Activate();return;}
   new Friends(accept).Show(owner);
  }catch(Exception e){MessageBox.Show(e.Message,"TamaDeskLocal-Link");}
 }
 public class Contact {public string name{get;set;}public string id{get;set;}public string status{get;set;} public override string ToString(){return id=="plaza"?"Tama Plaza    •    Public":(name??"Tama friend")+(status=="friends"?"":status=="online"?"    • Online":status=="request"?"    • Wants to be friends":status=="sent"?"    • Pending":"    • Play invite");}}
 int missedUpdates,bubbleColor=3;
 static readonly Color[] GuestColors={Color.FromArgb(0xff,0xca,0xde),Color.FromArgb(0xff,0xd5,0xb0),Color.FromArgb(0xff,0xed,0x99),Color.FromArgb(0xac,0xec,0xd6),Color.FromArgb(0xb8,0xe1,0xff),Color.FromArgb(0xdd,0xcb,0xff)};
 public class Note {public int? color{get;set;}public bool mine{get;set;}public string text{get;set;}}
 public class Reply {public bool linked{get;set;}public bool typing{get;set;}public string name{get;set;}public string id{get;set;}public string error{get;set;}public Contact[] friends{get;set;}public Note[] messages{get;set;}public bool ready{get;set;}}
 readonly Action<TcpClient> accept;
 readonly Color ink=Color.FromArgb(52,49,95),pink=Color.FromArgb(255,221,234),mint=Color.FromArgb(203,246,237),cream=Color.FromArgb(255,252,243),lilac=Color.FromArgb(236,231,255);
 HttpClient http=new HttpClient(new HttpClientHandler{AllowAutoRedirect=false}){Timeout=TimeSpan.FromSeconds(12)};

 static readonly string sizeFile=Path.Combine(home,"chat-size.txt"),alertFile=Path.Combine(home,"alerts.txt");
 static readonly string[] alertNames={"Alerts off","Friends","All chats"};
 static int ReadChoice(string path,int fallback,int max){
  int n;return File.Exists(path)&&int.TryParse(File.ReadAllText(path),out n)&&n>=0&&n<=max?n:fallback;
 }
 public class Push{public string kind{get;set;}public string room{get;set;}public string name{get;set;}}
 public class AlertBatch{public string cursor{get;set;}public Push[] events{get;set;}}
 static NotifyIcon tray;
 static HttpClient listenerClient;
 static int mode,epoch;
 static System.Windows.Forms.Timer kickoff;
 static void StartAlerts(){
  mode=ReadChoice(alertFile,0,2);
  kickoff=new System.Windows.Forms.Timer{Interval=500};
  kickoff.Tick+=delegate{kickoff.Stop();RestartAlerts();};
  Application.ApplicationExit+=delegate{mode=0;RestartAlerts();kickoff.Dispose();};
  if(mode>0)kickoff.Start();
 }
 static void RestartAlerts(){
  ++epoch;
  if(listenerClient!=null){listenerClient.Dispose();listenerClient=null;}
  
  if(tray!=null){tray.Visible=false;tray.Dispose();tray=null;}
  if(mode==0||!File.Exists(serverFile))return;
  string url=File.ReadAllText(serverFile).Trim();Uri u;
  if(!Uri.TryCreate(url,UriKind.Absolute,out u)||u.Scheme!="https")return;
  ServicePointManager.SecurityProtocol=SecurityProtocolType.Tls12;
  try{
   listenerClient=new HttpClient(new HttpClientHandler{AllowAutoRedirect=false}){Timeout=TimeSpan.FromSeconds(35)};
   tray=new NotifyIcon{Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath),Text="TamaLink",Visible=true};
   tray.BalloonTipClicked+=delegate{ShowFor(null,null);};tray.DoubleClick+=delegate{ShowFor(null,null);};
   Listen(epoch,url,listenerClient);
  }catch(Exception){}
 }
 static async void Listen(int id,string url,HttpClient client){
  var js=new JavaScriptSerializer();string cursor="";
  while(id==epoch){
   try{
    using(var req=new HttpRequestMessage(HttpMethod.Post,url+"/names/")){
     req.Headers.Authorization=new System.Net.Http.Headers.AuthenticationHeaderValue("Bearer",secret);
     req.Content=new StringContent(js.Serialize(new {op="watch",cursor=cursor,plaza=mode==2}),Encoding.UTF8,"application/json");
     using(var res=await client.SendAsync(req)){
      res.EnsureSuccessStatusCode();var data=js.Deserialize<AlertBatch>(await res.Content.ReadAsStringAsync());
      if(epoch!=id)return;
      if(data==null||data.events==null||String.IsNullOrEmpty(data.cursor))throw new IOException();
      cursor=data.cursor;
      foreach(var ev in data.events){
       var open=Application.OpenForms.OfType<Friends>().FirstOrDefault();
       if(open!=null&&open.ContainsFocus&&open.selected==ev.room&&ev.kind=="send")continue;
       string title=ev.room=="plaza"?"New Tama Plaza message":ev.kind=="invite"?"Play invitation":ev.kind=="add"?"Friend request":"New private message";
       tray.ShowBalloonTip(5000,title,ev.name??"Tama friend",ToolTipIcon.None);
      }
     }
    }
    await Task.Delay(250);continue;
   }catch(Exception){if(epoch!=id)return;}
   await Task.Delay(10000);
  }
 }
 readonly System.Windows.Forms.Timer refresh=new System.Windows.Forms.Timer{Interval=3000};
 Button copyProfile;string profileCode;
 TextBox host,code,input,nick;string nickname="";Label status,heading;Button profile,addFriend;Panel settings,adding;ListBox list;Conversation chat;
 DateTime edited=DateTime.MinValue;bool typing,queueSend;string queuedRoom,queuedText;
 readonly System.Media.SoundPlayer dots=new System.Media.SoundPlayer(typeof(Friends).Assembly.GetManifestResourceStream("typingdots.wav"));
 readonly System.Media.SoundPlayer bell=new System.Media.SoundPlayer(typeof(Friends).Assembly.GetManifestResourceStream("received.wav"));
 sealed class Conversation:Control {
  Friends f;Note[] history;int offset,total,drag=-1;
  const TextFormatFlags flags=TextFormatFlags.WordBreak|TextFormatFlags.NoPrefix|TextFormatFlags.TextBoxControl;
  public Conversation(Friends owner){f=owner;DoubleBuffered=true;TabStop=true;}
  int sizeIndex;
  Font custom;
  public void ResizeBubbles(int delta){
   bool follow=offset>=Limit-16;int old=Limit;
   int index=delta==0?ReadChoice(sizeFile,1,4):Math.Max(0,Math.Min(4,sizeIndex+delta));
   if(delta!=0)File.WriteAllText(sizeFile,index.ToString());
   sizeIndex=index;var previous=custom;custom=new Font("Segoe UI",new float[]{9,10,12,14,17}[index],FontStyle.Bold);
   Font=custom;if(previous!=null)previous.Dispose();
   if(history!=null)total=history.Sum(n=>Measure(n).Height+26);
   MoveTo(follow?Limit:(int)((long)offset*Limit/Math.Max(1,old)));
  }
  protected override void Dispose(bool disposing){if(disposing&&custom!=null){custom.Dispose();custom=null;}base.Dispose(disposing);}
  int Limit{get{return Math.Max(0,total-Height+22);}}
  int Thumb{get{return Math.Max(27,(Height-32)*(Height-22)/Math.Max(total,Height-22));}}
  void MoveTo(int y){offset=Math.Min(Limit,Math.Max(0,y));Invalidate();}
  protected override void OnMouseWheel(MouseEventArgs e){MoveTo(offset-e.Delta/2);}
  protected override void OnMouseDown(MouseEventArgs e){
   Focus();if(e.X<Width-23)return;
   int top=16+offset*(Height-32-Thumb)/Math.Max(1,Limit);
   drag=e.Y>=top&&e.Y<top+Thumb?e.Y-top:Thumb/2;Capture=true;OnMouseMove(e);
  }
  protected override void OnMouseUp(MouseEventArgs e){Capture=false;drag=-1;}
  protected override void OnMouseMove(MouseEventArgs e){if(drag>=0&&Capture)MoveTo((e.Y-16-drag)*Limit/Math.Max(1,Height-32-Thumb));}
  public void ResetRoom(){history=null;offset=total=0;f.typing=false;Invalidate();}
  Size Measure(Note n){return TextRenderer.MeasureText(n.text,Font,new Size(274,10000),flags);}
  public void UpdateRoom(Note[] notes,bool composing){
   bool follow=history==null||offset>=Limit-16,received=false;
   if(history!=null){
    int k=Math.Min(history.Length,notes.Length);
    for(;k>0;k--){int i=0;for(;i<k;i++){var a=history[history.Length-k+i];var b=notes[i];if(a.mine!=b.mine||a.text!=b.text)break;}if(i==k)break;}
    received=notes.Skip(k).Any(n=>!n.mine);
   }
   if(received||composing&&!f.typing)try{(received?f.bell:f.dots).Play();}catch(InvalidOperationException){}
   f.typing=composing;history=notes;total=notes.Sum(n=>Measure(n).Height+26);
   MoveTo(follow?Limit:offset);
  }
  static void Pill(Graphics g,int x,int y,int w,int h,Color color,int r){
   using(var path=Round(w,h,r))using(var brush=new SolidBrush(color)){g.TranslateTransform(x,y);g.FillPath(brush,path);g.TranslateTransform(-x,-y);}
  }
  protected override void OnPaint(PaintEventArgs e){
   var g=e.Graphics;g.SmoothingMode=SmoothingMode.AntiAlias;
   Pill(g,2,2,Width-4,Height-4,Color.White,17);
   Pill(g,Width-14,16,5,Height-32,f.lilac,2);
   if(Limit>0)Pill(g,Width-14,16+offset*(Height-32-Thumb)/Limit,5,Thumb,Color.FromArgb(169,146,217),2);
   g.SetClip(new Rectangle(10,10,Width-30,Height-20));int y=12-offset;
   if(history==null||history.Length==0)TextRenderer.DrawText(g,history==null?"Choose a conversation":"Say hello!",Font,new Rectangle(20,15,Width-40,Height-30),f.ink,TextFormatFlags.HorizontalCenter|TextFormatFlags.VerticalCenter);
   if(history!=null)foreach(var n in history){
    Size size=Measure(n);int w=Math.Min(312,size.Width+26),h=size.Height+16,x=n.mine?Width-25-w:13;
    if(y+h>10&&y<Height-10){
     Pill(g,x,y,w,h,n.color>=0&&n.color<GuestColors.Length?GuestColors[n.color.Value]:n.mine?f.mint:f.pink,14);
     TextRenderer.DrawText(g,n.text,Font,new Rectangle(x+13,y+8,w-26,h-16),f.ink,flags|TextFormatFlags.PreserveGraphicsClipping);
    }y+=h+10;
   }
  }
 }
 Button agree,remove,invite,send;
 string address="",selected="",opening="",lastList="";bool busy,rebuild;
 static GraphicsPath Round(int w,int h,int r){
  var p=new GraphicsPath();int d=r*2;p.AddArc(0,0,d,d,180,90);p.AddArc(w-d,0,d,d,270,90);p.AddArc(w-d,h-d,d,d,0,90);p.AddArc(0,h-d,d,d,90,90);p.CloseFigure();return p;
 }
 T Add<T>(T c,int x,int y,int w,int h,Color bg,int radius) where T:Control{
  c.Bounds=new Rectangle(x,y,w,h);c.BackColor=bg;c.ForeColor=ink;
  if(radius>0)using(var p=Round(w,h,radius))c.Region=new Region(p);Controls.Add(c);return c;
 }
 Button Btn(string text,int x,int y,int w,Color bg,Action a){
  var b=Add(new Button{Text=text,FlatStyle=FlatStyle.Flat,Cursor=Cursors.Hand},x,y,w,34,bg,14);
  b.FlatAppearance.BorderSize=0;b.FlatAppearance.MouseOverBackColor=Color.FromArgb(255,220,133);b.Click+=delegate{a();};return b;
 }
 TextBox Box(int x,int y,int w,int max){
  var panel=Add(new Panel(),x,y,w,34,Color.White,13);
  var t=new TextBox{BorderStyle=BorderStyle.None,ForeColor=ink,MaxLength=max,Bounds=new Rectangle(10,7,w-20,23)};
  panel.Controls.Add(t);return t;
 }
 Point origin;
 Friends(Action<TcpClient> connect){
  if(!(SynchronizationContext.Current is WindowsFormsSynchronizationContext))SynchronizationContext.SetSynchronizationContext(new WindowsFormsSynchronizationContext());
  accept=connect;Text="TamaLink Friends";Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
  FormBorderStyle=FormBorderStyle.None;StartPosition=FormStartPosition.CenterScreen;ClientSize=new Size(706,542);
  BackColor=cream;Font=new Font("Segoe UI",10,FontStyle.Bold);DoubleBuffered=true;
  using(var p=Round(706,542,28))Region=new Region(p);
  var bar=Add(new Panel(),12,12,682,64,pink,22);
  bar.Paint+=delegate(object o,PaintEventArgs e){
   using(var f=new Font("Segoe UI",17,FontStyle.Bold))
    TextRenderer.DrawText(e.Graphics,"TamaLink   /   Friends",f,new Point(17,15),ink);
  };
  bar.MouseDown+=delegate(object o,MouseEventArgs e){origin=e.Location;};
  bar.MouseMove+=delegate(object o,MouseEventArgs e){if(e.Button==MouseButtons.Left)Location=new Point(Left+e.X-origin.X,Top+e.Y-origin.Y);};
  profile=Btn("My profile",344,15,202,cream,delegate{adding.Hide();settings.Visible=!settings.Visible;settings.BringToFront();});
  bar.Controls.Add(profile);
  Button alerts=null;
  alerts=Btn(alertNames[mode],221,15,116,cream,delegate{
   mode=(mode+1)%3;File.WriteAllText(alertFile,mode.ToString());alerts.Text=alertNames[mode];RestartAlerts();
   status.Text=mode==0?"Notifications off":mode==1?"Private messages, friend requests and play invites":"Friends and Tama Plaza notifications";
  });bar.Controls.Add(alerts);
  bar.Controls.Add(Btn("×",619,15,42,cream,Close));
  using(var s=GetType().Assembly.GetManifestResourceStream("Mametchi"))
   if(s!=null)using(var img=Image.FromStream(s))bar.Controls.Add(Add(new PictureBox{Image=new Bitmap(img,60,60),SizeMode=PictureBoxSizeMode.Zoom},553,2,60,60,pink,0));
  settings=Add(new Panel(),264,82,418,212,lilac,20);
  adding=Add(new Panel(),24,130,320,154,lilac,20);
  settings.Hide();adding.Hide();
  var nickPath=keyFile+".name";
  if(File.Exists(nickPath))nickname=File.ReadAllText(nickPath).Trim();
  if(nickname.Length>0)profile.Text=nickname+"   •   Edit";
  settings.Controls.Add(Add(new Label{Text="Display name",TextAlign=ContentAlignment.MiddleLeft},16,12,117,34,lilac,0));
  nick=Box(135,12,164,16);nick.Text=nickname;settings.Controls.Add(nick.Parent);
  settings.Controls.Add(Btn("Save",305,12,96,pink,delegate{
   var n=nick.Text.Trim();
   if(n.IndexOfAny(new[]{'[',']','\r','\n'})>=0){status.Text="Choose a name without brackets";return;}
   try{File.WriteAllText(nickPath,n);nickname=n;settings.Hide();profile.Text=(n==""?"My profile":n)+"   •   Edit";Run("sync");}catch(IOException){status.Text="Could not save name";}
  }));
  settings.Controls.Add(Add(new Label{Text="TamaLink server",TextAlign=ContentAlignment.MiddleLeft},16,53,230,23,lilac,0));
  host=Box(16,80,283,230);settings.Controls.Add(host.Parent);
  if(File.Exists(serverFile))host.Text=File.ReadAllText(serverFile).Trim();
  settings.Controls.Add(Btn("Connect",305,80,96,mint,delegate{settings.Hide();Connect();}));
  string colorFile=Path.Combine(home,"bubble-color.txt");
  int chosen;if(File.Exists(colorFile)&&int.TryParse(File.ReadAllText(colorFile),out chosen)&&chosen>=0&&chosen<6)bubbleColor=chosen;
  string[] names={"Rose","Peach","Lemon","Mint","Sky","Lilac"};
  Button tint=null;
  tint=Btn("Bubble color   •   "+names[bubbleColor],16,124,385,GuestColors[bubbleColor],delegate{
   int next=(bubbleColor+1)%6;
   try{File.WriteAllText(colorFile,next.ToString());bubbleColor=next;tint.BackColor=GuestColors[next];tint.Text="Bubble color   •   "+names[next];}
   catch(IOException){status.Text="Could not save color";}
  });settings.Controls.Add(tint);
  settings.Controls.Add(Btn("Link devices",16,166,220,mint,delegate{Pi(this,-1,null,null);settings.Hide();Run("sync");}));
  settings.Controls.Add(Btn("Done",266,166,135,cream,delegate{settings.Hide();}));
  addFriend=Btn("+   Add a friend",24,88,234,mint,delegate{settings.Hide();adding.Visible=!adding.Visible;adding.BringToFront();if(adding.Visible)code.Focus();});
  adding.Controls.Add(Add(new Label{Text="Enter a friend code",TextAlign=ContentAlignment.MiddleLeft},15,8,215,24,lilac,0));
  adding.Controls.Add(Btn("×",262,5,42,cream,delegate{adding.Hide();code.Clear();}));
  code=Box(15,43,192,20);adding.Controls.Add(code.Parent);
  adding.Controls.Add(Btn("Add",213,43,90,pink,delegate{Run("add");}));
  adding.Controls.Add(copyProfile=Btn("Copy my code    "+Pretty(myCode),15,93,288,cream,delegate{try{Clipboard.SetText(Pretty(profileCode??myCode));status.Text="Friend code copied";}catch{status.Text="Clipboard unavailable";}}));
  list=Add(new ListBox{BorderStyle=BorderStyle.None,IntegralHeight=false,Font=new Font("Segoe UI",9,FontStyle.Bold)},24,134,234,271,lilac,10);
  list.DrawMode=DrawMode.OwnerDrawFixed;list.ItemHeight=35;
  list.DrawItem+=delegate(object o,DrawItemEventArgs e){
   if(e.Index<0||e.Index>=list.Items.Count)return;
   var b=e.Bounds;
   using(var fill=new SolidBrush((e.State&DrawItemState.Selected)!=0?Color.FromArgb(255,222,143):lilac))e.Graphics.FillRectangle(fill,b);
   TextRenderer.DrawText(e.Graphics,list.Items[e.Index].ToString(),list.Font,new Rectangle(b.X+8,b.Y,b.Width-10,b.Height),ink,TextFormatFlags.Left|TextFormatFlags.VerticalCenter|TextFormatFlags.EndEllipsis);
  };
  list.SelectedIndexChanged+=delegate{if(rebuild)return;remove.Text="Remove";selected=list.SelectedItem==null?"":((Contact)list.SelectedItem).id;input.Clear();chat.ResetRoom();edited=DateTime.MinValue;ControlsFor("");Run("sync");};
  agree=Btn("Accept",23,414,110,mint,delegate{Run("accept");});
  remove=Btn("Remove",141,414,117,pink,delegate{if(remove.Text=="Confirm"){remove.Text="Remove";Run("remove");}else{remove.Text="Confirm";status.Text="Tap Confirm to remove this friend and shared history.";}});
  invite=Btn("Invite to IR",23,457,235,lilac,delegate{Run(invite.Tag as string);});
  heading=Add(new Label{Text="Pick a friend or visit Tama Plaza",TextAlign=ContentAlignment.MiddleLeft ,Padding=new Padding(12,0,0,0),AutoEllipsis=true},274,88,308,36,pink,16);
  list.SelectedIndexChanged+=delegate{heading.Text=selected=="plaza"?"Tama Plaza   •   Everyone on this server":"Friend chat";};
  chat=Add(new Conversation(this),274,134,404,312,Color.FromArgb(217,210,244),19);
  chat.ResizeBubbles(0);
  Btn("A−",589,89,42,lilac,delegate{chat.ResizeBubbles(-1);}).AccessibleName="Smaller chat bubbles";
  Btn("A+",636,89,42,lilac,delegate{chat.ResizeBubbles(1);}).AccessibleName="Larger chat bubbles";
  input=Box(274,457,313,240);send=Btn("Send",592,457,86,mint,delegate{Run("send");});
  input.TextChanged+=delegate{
   if(input.TextLength==0){edited=DateTime.MinValue;return;}
   bool start=(DateTime.UtcNow-edited).TotalSeconds>3.5;edited=DateTime.UtcNow;
   if(start&&!busy&&input.Enabled)Run("sync");
  };
  input.KeyDown+=delegate(object o,KeyEventArgs e){if(e.KeyCode==Keys.Enter){e.SuppressKeyPress=true;send.PerformClick();}};
  status=Add(new Label{Text="Open My profile to connect",TextAlign=ContentAlignment.MiddleLeft,AutoEllipsis=true},26,499,653,33,cream,0);
  ControlsFor("");refresh.Tick+=delegate{Run("sync");};
  Shown+=delegate{if(File.Exists(serverFile))Connect();};
  FormClosed+=delegate{dots.Dispose();bell.Dispose();refresh.Dispose();http.Dispose();};
 }
 void ControlsFor(string state){
  bool active=state=="friends"||state=="online"||state=="invite"||state=="invited";
  input.Enabled=send.Enabled=active||state=="public";agree.Enabled=state=="request";remove.Enabled=state!=""&&state!="public";
  agree.Visible=agree.Enabled;remove.Visible=remove.Enabled;invite.Visible=active&&accept!=null;
  invite.Enabled=active&&accept!=null;invite.Tag=state=="invite"?"join":state=="invited"?"cancel":"invite";
  invite.Text=accept==null?"Open Friends in V3 for IR":state=="invite"?"Accept IR invitation":state=="invited"?"Cancel invitation":"Invite to IR";
 }
 void Connect(){
  if(busy)return;
  Uri u;var raw=host.Text.Trim();if(!raw.Contains("://"))raw="https://"+raw;
  if(!Uri.TryCreate(raw,UriKind.Absolute,out u)||u.UserInfo!=""||u.AbsolutePath!="/"||u.Query!=""||u.Fragment!=""||
    !(u.Scheme=="https"||u.Scheme=="http"&&u.IsLoopback)){
   status.Text="Enter the HTTPS address of your own server.";return;
  }
  var next=u.GetLeftPart(UriPartial.Authority);
  if(File.Exists(serverFile)&&!String.Equals(next,File.ReadAllText(serverFile).Trim(),StringComparison.OrdinalIgnoreCase)){
   status.Text="This profile is linked to another server.";return;
  }
    if(next!=address){
   http.Dispose();
   var handler=new HttpClientHandler{AllowAutoRedirect=false};
   http=new HttpClient(handler){Timeout=TimeSpan.FromSeconds(12)};
  }
  address=next;host.Text=address;ServicePointManager.SecurityProtocol=SecurityProtocolType.Tls12;
  refresh.Start();Run("sync");
 }
 async void Run(string op){
  if(IsDisposed)return;
  if(InvokeRequired){BeginInvoke(new Action<string>(Run),op);return;}
  if(!(SynchronizationContext.Current is WindowsFormsSynchronizationContext))SynchronizationContext.SetSynchronizationContext(new WindowsFormsSynchronizationContext());
  if(busy){if(op=="send"){queueSend=true;queuedRoom=selected;queuedText=input.Text;return;}if(op!="sync")status.Text="Finishing a request. Please try again.";return;}
  if(address==""){status.Text="Connect to your Pi first.";return;}
  var dest=op=="add"?code.Text.Replace("-","").Replace(" ",""):selected;
  if(op=="add"&&(dest.Length!=12||!dest.All(char.IsDigit))){status.Text="Enter all 12 digits.";return;}
  string draft=input.Text;
  string message=draft.Trim();
  if(op=="send"&&dest=="")return;
  if(op=="send"&&(draft.Trim().Length==0||message.Length>240)){status.Text="Enter a message up to "+(240-message.Length+draft.Trim().Length)+" characters";return;}
  busy=true;
  try{
   var js=new JavaScriptSerializer();
   var req=new HttpRequestMessage(HttpMethod.Post,address+"/names/");
   req.Headers.Authorization=new System.Net.Http.Headers.AuthenticationHeaderValue("Bearer",secret);
   req.Content=new StringContent(js.Serialize(new {op=op,typing=op=="sync"&&(DateTime.UtcNow-edited).TotalSeconds<3.5,to=dest,name=nickname,color=bubbleColor,text=op=="send"?message:""}),Encoding.UTF8,"application/json");
   Reply r;
   using(req)using(var res=await http.SendAsync(req)){
    res.EnsureSuccessStatusCode();r=js.Deserialize<Reply>(await res.Content.ReadAsStringAsync());
   }
   if(IsDisposed)return;
   missedUpdates=0;if(r.error!=null){status.Text=r.error;return;}
   if((r.id!=myCode&&!r.linked)||r.friends==null||String.IsNullOrEmpty(r.id)||r.id.Length!=12)throw new IOException("Server identity mismatch");
   profileCode=r.id;copyProfile.Text="Copy my code    "+Pretty(r.id);if(r.linked)profile.Text=r.name+"   •   Linked";
   if(!File.Exists(serverFile)||File.ReadAllText(serverFile)!=address)File.WriteAllText(serverFile,address);
   if(mode>0&&listenerClient==null)RestartAlerts();
   if(op=="send"&&input.Text==draft)input.Clear();
   if(op=="add"){adding.Hide();code.Clear();selected=dest;}
   if(dest=="plaza"){
    if(selected!=dest)return;
    r.friends=list.Items.Cast<Contact>().ToArray();
   }else r.friends=(new[]{new Contact{id="plaza",status="public"}}).Concat(r.friends).ToArray();
   var signature=js.Serialize(r.friends);
   if(signature!=lastList){
    lastList=signature;rebuild=true;list.Items.Clear();
    foreach(var f in r.friends){list.Items.Add(f);if(f.id==selected)list.SelectedItem=f;}
    rebuild=false;
   }
   profile.Text=(r.name??"My profile")+"   •   Edit";
   var current=r.friends.FirstOrDefault(a=>a.id==selected);
   heading.Text=current==null?"Pick a friend or visit Tama Plaza":selected=="plaza"?"Tama Plaza    •    Public chat":current.name;ControlsFor(current==null?"":current.status);
   if(current==null){selected="";chat.ResetRoom();edited=DateTime.MinValue;}
   status.Text=selected=="plaza"?"Everyone in Tama Plaza can read these messages.":op=="add"?"Friend request sent":current==null?"Choose a chat to say hello!":"Chatting with "+current.name;
   if(selected!=dest)return;
   if(r.ready&&accept!=null&&opening==dest){opening="";await Link();return;}
   if(op=="invite"||op=="join")opening=dest;
   if(op=="cancel"||op=="remove")opening="";
   if(r.ready&&accept!=null&&opening==dest){opening="";await Link();return;}
   if(current!=null){
    chat.UpdateRoom(r.messages??new Note[0],r.typing);
    if(r.typing)heading.Text=selected=="plaza"?"Tama Plaza    •    Someone is typing…":current.name+"    •    Typing…";
   }
  }catch(Exception ex){if(!IsDisposed&&(op!="sync"||++missedUpdates>=2))status.Text=op=="send"?"Send unconfirmed - check chat":"Connection issue   /   "+ex.Message;}
  finally{busy=false;if(queueSend&&!IsDisposed){queueSend=false;if(selected==queuedRoom&&input.Text==queuedText&&input.TextLength>0)Run("send");}}
 }
 async Task Link(){
  var ws=new ClientWebSocket();ws.Options.SetRequestHeader("Authorization","Bearer "+secret);
  var timeout=new CancellationTokenSource(35000);
  try{
   status.Text="Waiting for your friend…";
   await ws.ConnectAsync(new Uri((address.StartsWith("https:")?"wss":"ws")+address.Substring(address.IndexOf(':'))+"/ir"),timeout.Token);
   byte[] ready=new byte[64];var msg=await ws.ReceiveAsync(new ArraySegment<byte>(ready),timeout.Token);
   if(msg.MessageType!=WebSocketMessageType.Text||Encoding.ASCII.GetString(ready,0,msg.Count)!="ready"||IsDisposed)throw new IOException("Pairing expired.");
   var local=new TcpListener(IPAddress.Loopback,0);local.Start();
   try{
    var client=new TcpClient();client.Connect((IPEndPoint)local.LocalEndpoint);
    var remote=local.AcceptTcpClient();remote.NoDelay=true;
    if(!remote.Client.RemoteEndPoint.Equals(client.Client.LocalEndPoint)){client.Close();remote.Close();throw new IOException("Pairing failed");}
    accept(client);Relay(ws,remote);
    status.Text="IR paired. Use the V3 connection menu on both pets.";
   }finally{local.Stop();}
  }catch{ws.Dispose();throw;}finally{timeout.Dispose();}
 }
 static async void Relay(ClientWebSocket ws,TcpClient c){
  using(ws)using(c)try{
   var stream=c.GetStream();
   var a=Task.Run(async delegate{
    var buf=new byte[64];int n;while((n=await stream.ReadAsync(buf,0,64))>0)await ws.SendAsync(new ArraySegment<byte>(buf,0,n),WebSocketMessageType.Binary,true,CancellationToken.None);
   });
   var b=Task.Run(async delegate{
    var buf=new byte[64];while(true){var r=await ws.ReceiveAsync(new ArraySegment<byte>(buf),CancellationToken.None);if(r.MessageType!=WebSocketMessageType.Binary)break;await stream.WriteAsync(buf,0,r.Count);}
   });
   await Task.WhenAny(a,b);ws.Abort();c.Close();await Task.WhenAll(a,b);
  }catch(Exception){}
 }
}