using System;
using System.Drawing;
using System.IO;
using System.Net.Http;
using System.Text;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows.Forms;

sealed partial class Friends {
 sealed class PiReply {
  public string profile{get;set;}public string pin{get;set;}public string data{get;set;}
  public int rev{get;set;}public long stamp{get;set;}public bool other{get;set;}
  public string error{get;set;}public bool linked{get;set;}public int others{get;set;}
 }
 sealed class PiPanel:Form {
  int slot;string file,address; Action<byte[]> apply;
  Label note;TextBox pin;bool running;
  static readonly HttpClient client=new HttpClient(new HttpClientHandler{AllowAutoRedirect=false}){Timeout=TimeSpan.FromSeconds(60)};
  public PiPanel(int id,string path,Action<byte[]> restore,string endpoint){
   slot=id;file=path;apply=restore;address=endpoint;
   BackColor=Color.FromArgb(255,250,240);ForeColor=Color.FromArgb(54,47,91);
   Font=new Font("Segoe UI",10);FormBorderStyle=FormBorderStyle.FixedDialog;MaximizeBox=MinimizeBox=false;StartPosition=FormStartPosition.CenterParent;
   Text="TamaLink • Profile and Pi saves";Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
   ClientSize=new Size(442,slot<0?337:437);
   note=new Label{Bounds=new Rectangle(20,13,402,88),TextAlign=ContentAlignment.MiddleCenter,BackColor=Color.FromArgb(255,222,235)};
   Controls.Add(note);
   pin=new TextBox{Bounds=new Rectangle(25,166,177,32),MaxLength=18,TextAlign=HorizontalAlignment.Center};
   Controls.Add(pin);
   AddChoice("Make a link code",20,112,195,"offer");
   AddChoice("Unlink devices",226,112,195,"unlink");
   AddChoice("Enter code to link",226,156,195,"join");
   Controls.Add(new Label{Text="Enter a temporary code from your primary device. Keep it private. Linking shares contacts, chat and Pi saves.",Bounds=new Rectangle(26,211,393,53)});
   if(slot>=0){
    AddChoice("Save to Pi",20,268,195,"push");AddChoice("Resume from Pi",226,268,195,"pull");
    AddChoice("Restore previous Pi version",20,315,401,"previous");
   }
   AddChoice("Done",20,slot<0?272:373,401,"close");
   FormClosing+=(s,e)=>{if(running)e.Cancel=true;};
   Shown+=(s,e)=>RunChoice("status");
  }
  void AddChoice(string text,int x,int y,int w,string op){
   var btn=new Button{Text=text,Bounds=new Rectangle(x,y,w,39),FlatStyle=FlatStyle.Flat,BackColor=op=="close"?Color.MistyRose:Color.FromArgb(188,241,232)};
   btn.FlatAppearance.BorderSize=0;
   using(var g=new System.Drawing.Drawing2D.GraphicsPath()){
    g.AddArc(0,0,22,22,180,90);g.AddArc(w-22,0,22,22,270,90);g.AddArc(w-22,17,22,22,0,90);g.AddArc(0,17,22,22,90,90);g.CloseFigure();btn.Region=new Region(g);
   }
   btn.Click+=(s,e)=>{if(op=="close")Close();else RunChoice(op);};Controls.Add(btn);
  }
  async Task<PiReply> Call(object args){
   var js=new JavaScriptSerializer{MaxJsonLength=12582912};
   using(var req=new HttpRequestMessage(HttpMethod.Post,address.TrimEnd('/')+"/profile")){
    req.Headers.Authorization=new System.Net.Http.Headers.AuthenticationHeaderValue("Bearer",secret);
    req.Content=new StringContent(js.Serialize(args),Encoding.UTF8,"application/json");
    using(var res=await client.SendAsync(req)){
     if((int)res.StatusCode==404)throw new IOException("Update your Pi server to use profiles.");
     res.EnsureSuccessStatusCode();var r=js.Deserialize<PiReply>(await res.Content.ReadAsStringAsync());
     if(!String.IsNullOrEmpty(r.error))throw new IOException(r.error);
     if(r.profile==null||r.profile.Length!=12)throw new IOException("Invalid server response.");
     return r;
    }
   }
  }
  bool Confirm(string msg){return MessageBox.Show(this,msg,"TamaLink",MessageBoxButtons.YesNo,MessageBoxIcon.Question,MessageBoxDefaultButton.Button2)==DialogResult.Yes;}
  async void RunChoice(string op){
   if(running)return;
   running=true;note.Text="Checking your Pi…";
   try{
    if(op=="push"||op=="pull"||op=="previous"){
     var h=await Call(new {action="inspect",slot});
     if(op!="push"&&h.rev<(op=="previous"?2:1))throw new IOException("No matching Pi save yet.");
     string info=h.rev==0?"Empty Pi slot":("Pi version "+h.rev+(h.other?" from another device":"")+" • "+new DateTime(1970,1,1,0,0,0,DateTimeKind.Utc).AddSeconds(h.stamp).ToLocalTime());
     if(!Confirm(info+"\n"+(op=="push"?"Save this pet to the Pi? The Pi keeps the previous version.":"Back up your current pet and load the "+(op=="previous"?"previous":"latest")+" Pi version?"))){note.Text="Nothing changed.";return;}
     byte[] old=File.ReadAllBytes(file);
     var result=await Call(new {action=op,slot,profile=h.profile,rev=h.rev,data=op=="push"?Convert.ToBase64String(old):null});
     if(op!="push"){
      byte[] data=Convert.FromBase64String(result.data);
      if(slot==9?!Pocket.ValidPi(data):!PetWire.Valid(slot,old,data))throw new IOException("Incompatible save.");
      File.WriteAllBytes(file+".pi-new",data);
      File.WriteAllBytes(file+".before-pi",old);
      try{apply(data);File.Replace(file+".pi-new",file,null);}catch{apply(old);throw;}
     }
     note.Text=(op=="push"?"Saved to Pi":"Resumed from Pi")+" • Version "+result.rev;
     return;
    }
    if((op=="unlink"||op=="join")&&!Confirm(op=="join"?"Use the other device’s profile, messages and Pi saves? Your own profile will be available again when unlinked.":"A linked device leaves the profile. A primary device disconnects all linked devices. Continue?")){note.Text="Nothing changed.";return;}
    var r=await Call(new {action=op,pin=pin.Text.Replace("-","").Replace(" ","")});pin.Clear();
    note.Text=op=="offer"?"Private link code  •  "+Pretty(r.pin)+"\nUse once in 5 minutes on your other device.":(r.linked?"Linked profile":"Primary profile • "+r.others+" linked")+"\n"+Pretty(r.profile)+"\nDevice code  "+Pretty(myCode);
   }catch(Exception ex){note.Text=ex.Message;}finally{running=false;}
  }
 }
 public static void Pi(Form owner,int slot,string path,Action<byte[]> apply){
  try{
   Identity();
   if(!File.Exists(serverFile)){MessageBox.Show(owner,"Connect to your server in Friends → My profile first.","TamaLink");return;}
   string address=File.ReadAllText(serverFile).Trim();
   var uri=new Uri(address);if(uri.Scheme!="https"&&!(uri.Scheme=="http"&&uri.IsLoopback))throw new IOException("Use an HTTPS server.");
   using(var panel=new PiPanel(slot,path,apply,address))panel.ShowDialog(owner);
  }catch(Exception e){MessageBox.Show(owner,e.Message,"TamaLink");}
 }
}
partial class Pocket {
 public static bool ValidPi(byte[] p){return HValid(p);}
 void OpenPi(){
  if(peer!=null||listener!=null||size!=3088){MessageBox.Show("Disconnect infrared first.");return;}
  bool resume=pause;pause=true;timer.Stop();
  try{Save();if(!failed)Friends.Pi(this,9,save,data=>{if(snapshot(data,data.Length,1)==0)throw new IOException("Restore failed.");});}
  finally{pause=resume;last=clock.ElapsedMilliseconds;timer.Start();}
 }
}
