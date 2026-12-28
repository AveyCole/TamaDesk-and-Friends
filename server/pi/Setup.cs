using System;
using System.IO;
using System.Linq;
using System.Windows.Forms;
using System.Web.Script.Serialization;
using System.Diagnostics;
using System.Security.Cryptography;
using System.Drawing;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;

class Setup:Form {
 static string home=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"TamaLinkPi");
 static string key=Path.Combine(home,"owner"), known=Path.Combine(home,"known");
 static JavaScriptSerializer json=new JavaScriptSerializer();
 static Color ink=Color.FromArgb(54,47,91),mint=Color.FromArgb(172,239,224),pink=Color.FromArgb(255,206,226);
 Label status;TextBox codes,url,hostname;Timer timer=new Timer();string approve="";bool busy,loaded;
 static string Q(string s){return "\""+s+"\"";}
 static string Run(string exe,string args,string input){
  string path=Path.Combine(Environment.SystemDirectory,"OpenSSH",exe+".exe");
  if(!File.Exists(path))throw new Exception("Install OpenSSH Client in Windows Optional features.");
  var start=new ProcessStartInfo(path,args){UseShellExecute=false,CreateNoWindow=true,RedirectStandardOutput=true,RedirectStandardError=true,RedirectStandardInput=true};
  using(var p=Process.Start(start)){
   if(input!=null)p.StandardInput.WriteLine(input);p.StandardInput.Close();
   var output=p.StandardOutput.ReadToEndAsync();var error=p.StandardError.ReadToEndAsync();
   if(!p.WaitForExit(17000)){p.Kill();throw new Exception("No reply yet. Check Wi-Fi or try the Pi's IP address.");}
   if(p.ExitCode!=0){
    string e=error.Result;
    if(e.Contains("IDENTIFICATION HAS CHANGED"))throw new Exception("Pi identity changed. Check the card and network before pairing again.");
    if(e.Contains("Permission denied"))throw new Exception("This PC isn't paired. Set up the card from this PC.");
    throw new Exception(exe=="ssh"?"Waiting for the Pi. Allow 5 minutes, then check Wi-Fi or use its IP address.":"Could not create the owner key. Check OpenSSH Client.");
   }
   return output.Result.Trim();
  }
 }
 static string OwnerKey(){
  Directory.CreateDirectory(home);
  if(!File.Exists(key))Run("ssh-keygen","-q -t ed25519 -N \"\" -C TamaLink -f "+Q(key),null);
  var pub=File.ReadAllText(key+".pub").Split(' ');
  return pub[0]+" "+pub[1];
 }
 static string[] Codes(string s){
  var v=Regex.Split(s.Trim(),@"[\r\n,;]+").Select(x=>x.Replace("-","").Replace(" ","")).Where(x=>x!="").Distinct().ToArray();
  if(v.Length>200||v.Any(x=>!Regex.IsMatch(x,"^[0-9]{12}$")))throw new Exception("Enter one 12-digit friend code per line. Dashes are fine.");
  return v;
 }
 static void Card(string folder,string wifi,string password,string country,string[] ids){
  if(!File.ReadAllText(Path.Combine(folder,"TAMALINK.TXT")).StartsWith("TamaLink Pi 1"))throw new Exception("Check the card.");
  if(wifi!=""&&(!Regex.IsMatch(country,"^[A-Z]{2}$")||Encoding.UTF8.GetByteCount(wifi)>32||!Regex.IsMatch(password,@"^[ -~]{8,63}$")))
   throw new Exception("Check country, network name and Wi-Fi password (8–63 ordinary characters).");
  string data=json.Serialize(new {wifi,password,country,codes=ids,@public=OwnerKey()});
  using(var f=new FileStream(Path.Combine(folder,"tamalink.json"),FileMode.Create,FileAccess.Write)){
   byte[] raw=Encoding.UTF8.GetBytes(data);f.Write(raw,0,raw.Length);f.Flush(true);
  }
 }
 static string ConsoleCode(string folder,string host){
  host=Regex.Replace(host.Trim().ToLowerInvariant(),@"^https://","").TrimEnd('/');
  if(host.Length>100||!Regex.IsMatch(host,@"^([a-z0-9][a-z0-9-]*\.)+[a-z]{2,}$"))throw new Exception("Paste the host's HTTPS address, without any extra path.");
  string path=Path.Combine(folder,"link-"+host+".dat");
  if(!File.Exists(path)){
   byte[] seed=new byte[64];using(var r=RandomNumberGenerator.Create())r.GetBytes(seed);
   using(var f=new FileStream(path,FileMode.CreateNew,FileAccess.Write))f.Write(seed,0,64);
  }
  byte[] raw=File.ReadAllBytes(path);
  if(raw.Length!=64)throw new Exception("Console identity damaged. Restore the SD card backup.");
  string secret=BitConverter.ToString(raw,0,32).Replace("-","").ToLowerInvariant();
  ulong id=0;
  using(var sha=SHA256.Create())foreach(byte b in sha.ComputeHash(Encoding.ASCII.GetBytes(secret)).Take(7))id=id*256+b;
  File.WriteAllText(Path.Combine(folder,"server.txt"),host+"\n",Encoding.ASCII);
  return (id%1000000000000UL).ToString("D12");
 }
 class Reply {public string[] codes{get;set;} public string state{get;set;} public string url{get;set;} public string approve{get;set;}}
 async void Ask(string action){
  if(busy){if(action!="status")status.Text="Checking the Pi. Try again in a moment.";return;}
  busy=true;var dest=hostname;
  try{
   string host=dest.Text.Trim();
   if(!Regex.IsMatch(host,@"^[a-zA-Z0-9][a-zA-Z0-9.-]{0,120}$"))throw new Exception("Enter tamalink.local or the Pi's local IP address.");
   if(!File.Exists(key))throw new Exception("Set up a Pi card on this PC first.");
   if(action=="save"&&!loaded)throw new Exception("Wait for the existing guest list to load first.");
   string request=json.Serialize(new {action,codes=action=="save"?Codes(codes.Text):new string[0]});
   string reply=await Task.Run(()=>Run("ssh","-F NUL -o BatchMode=yes -o IdentitiesOnly=yes -o StrictHostKeyChecking=accept-new -o ConnectTimeout=5 -o UserKnownHostsFile="+Q(known.Replace('\\','/'))+" -i "+Q(key)+" pi@"+host+" manage",request));
   if(dest.IsDisposed||dest.Text.Trim()!=host)return;
   var r=json.Deserialize<Reply>(reply.Split('\n').Last());
   if(!loaded||action=="save"){codes.Lines=r.codes;loaded=true;codes.Enabled=true;}
   approve=r.approve??"";url.Text=r.url??"";
   status.Text=action=="save"?"Guest list saved. Changes apply on the next request.":url.Text!=""?"Funnel is on. Share only the address above. DNS can take 10 minutes.":approve!=""?"Choose Approve to finish this step in your browser. Check again for a second approval.":r.state=="failed"?"Approval timed out or failed. Check the Pi's internet and choose Go online again.":r.state=="activating"?"Waiting for Tailscale. Leave this window open.":"Pi connected. Choose Go online to get your server address.";
  }catch(Exception ex){if(!dest.IsDisposed)status.Text=ex.Message;}
  finally{busy=false;}
 }
 Label L(string text,int y,int h=28,int x=28,int w=484){
  var l=new Label{Text=text,Bounds=new Rectangle(x,y,w,h)};Controls.Add(l);return l;
 }
 TextBox T(int y,int w=484,int x=28,int h=31){
  var t=new TextBox{BorderStyle=BorderStyle.FixedSingle,Multiline=h>31,Bounds=new Rectangle(x,y,w,h),ForeColor=ink};
  if(h>31)t.ScrollBars=ScrollBars.Vertical;Controls.Add(t);return t;
 }
 Button B(string text,int y,Action action,int x=28,int w=484,bool pale=false){
  var b=new Button{Text=text,Bounds=new Rectangle(x,y,w,45),BackColor=pale?pink:mint,FlatStyle=FlatStyle.Flat,Cursor=Cursors.Hand};
  b.FlatAppearance.BorderSize=0;
  var path=new System.Drawing.Drawing2D.GraphicsPath();int d=24;
  path.AddArc(0,0,d,d,180,90);path.AddArc(w-d,0,d,d,270,90);path.AddArc(w-d,45-d,d,d,0,90);path.AddArc(0,45-d,d,d,90,90);path.CloseFigure();b.Region=new Region(path);path.Dispose();
  b.Click+=(s,e)=>{try{action();}catch(Exception ex){status.Text=ex.Message;}};
  Controls.Add(b);return b;
 }
 void Screen(string id,string title){
  timer.Stop();loaded=false;approve="";
  while(Controls.Count>0)Controls[0].Dispose();
  Controls.Add(new PictureBox{Image=Image.FromStream(typeof(Setup).Assembly.GetManifestResourceStream("Mascot")),SizeMode=PictureBoxSizeMode.Zoom,Bounds=new Rectangle(26,17,54,54)});
  L(title,21,48,92,410).Font=new Font("Segoe UI",19,FontStyle.Bold);
  status=L("",471,82);status.ForeColor=Color.FromArgb(145,48,99);
  if(id!="home")B("Back to setup",558,Home,28,484,true);
 }
 void Home(){
  Screen("home","TamaLink Setup");
  L("One Pi for all your Tamas",93,42).Font=new Font("Segoe UI",15,FontStyle.Bold);
  L("Hosting for the first time? Flash a spare card with the Pi image, then put it back into this PC.",145,64);
  B("1    Set up a Pi card",218,Prepare);
  B("2    Connect to the Pi and manage guests",276,Server);
  L("Joining on a console? Install the Link build on the console card first. Have the host’s address ready.",348,60);
  B("Set up a Wii or 3DS card",415,ConsolePage);
  B("Open the illustrated guide",558,()=>Process.Start("https://aveycole.github.io/TamaDesk-and-Friends/host.html"),28,484,true);
 }
 void Prepare(){
  Screen("card","Set up a Pi card");
  L("Wi-Fi name   •   Leave blank for an Ethernet cable",91);var wifi=T(119);
  L("Wi-Fi password",164);var pass=T(192,350);pass.UseSystemPasswordChar=true;
  L("Country",164,27,397,115);var cc=T(192,115,397);cc.Text=System.Globalization.RegionInfo.CurrentRegion.TwoLetterISORegionName;
  L("Friend codes   •   Optional, one per line",239);var ids=T(267,484,28,76);
  L("Keep this card private. The Pi removes the setup file after it imports your Wi-Fi and owner settings.",353,60);
  B("Save settings to the flashed card",416,()=>{
   var disks=DriveInfo.GetDrives().Where(d=>File.Exists(d.Name+"TAMALINK.TXT")).ToArray();
   if(disks.Length!=1)throw new Exception("Insert exactly one flashed TamaLink Pi card and try again.");
   if(MessageBox.Show("Save setup on "+disks[0].Name+" and pair this PC? Existing guests are preserved.","Check card",MessageBoxButtons.OKCancel)!=DialogResult.OK)return;
   Card(disks[0].Name,wifi.Text,wifi.Text==""?"":pass.Text,cc.Text.Trim().ToUpperInvariant(),Codes(ids.Text));
   pass.Clear();Server();status.Text="Eject the card, put it in the Pi and power on. Waiting for first boot…";
  });
 }
 void Server(){
  Screen("server","Your Pi");
  L("Pi on this Wi-Fi",82);hostname=T(110,292);hostname.Text="tamalink.local";
  hostname.TextChanged+=(s,e)=>{loaded=false;codes.Enabled=false;codes.Clear();approve="";url.Clear();};
  B("Check now",101,()=>Ask("status"),333,179);
  B("Go online",158,()=>Ask("start"),28,153);
  B("Approve",158,()=>{if(!approve.StartsWith("https://login.tailscale.com/"))throw new Exception("No approval link yet. Choose Go online and wait for the prompt.");Process.Start(approve);},190,154,true);
  B("Go offline",158,()=>{if(MessageBox.Show("Turn off public access?","TamaLink",MessageBoxButtons.YesNo)==DialogResult.Yes)Ask("stop");},353,159,true);
  L("Share this server address with your guests",218);url=T(248,372);url.ReadOnly=true;
  B("Copy",239,()=>{if(url.Text!="")Clipboard.SetText(url.Text);},412,100);
  L("Guest codes   •   One per device, including your own",304);
  codes=T(334,484,28,74);codes.Enabled=false;
  B("Save guest list",417,()=>Ask("save"));
  status.Text="Looking for your Pi…";timer.Start();Ask("status");
 }
 void ConsolePage(){
  Screen("console","Connect a console");
  L("Paste the host's server address",101);var addr=T(132);
  L("Select the drive containing your Wii or 3DS app. This creates a separate friend code for each system.",186,64);
  var disk=new ComboBox{DropDownStyle=ComboBoxStyle.DropDownList,Bounds=new Rectangle(28,256,484,30)};
  Controls.Add(disk);
  foreach(var d in DriveInfo.GetDrives())foreach(string dir in new[]{@"apps\PocketTama",@"3ds\PocketV3"})
   if(Directory.Exists(d.Name+dir))disk.Items.Add(d.Name+dir);
  if(disk.Items.Count>0)disk.SelectedIndex=0;
  var mine=T(392);mine.ReadOnly=true;
  B("Set server and show my friend code",309,()=>{
   if(disk.SelectedIndex<0)throw new Exception("Insert your console card, then reopen this screen.");
   mine.Text=ConsoleCode(disk.Text,addr.Text);
   status.Text="Send the code to your host. Keep your SD card files private. Once invited, open TamaLink on your console.";
  });
 }
 Setup(){
  Text="TamaLink Setup";StartPosition=FormStartPosition.CenterScreen;FormBorderStyle=FormBorderStyle.FixedSingle;MaximizeBox=false;
  Icon=Icon.ExtractAssociatedIcon(typeof(Setup).Assembly.Location);BackColor=Color.FromArgb(255,249,239);ForeColor=ink;
  Font=new Font("Segoe UI",11);ClientSize=new Size(540,627);timer.Interval=7000;timer.Tick+=(s,e)=>Ask("status");Home();
 }
 [STAThread]static void Main(){
  Application.EnableVisualStyles();Application.Run(new Setup());
 }
}

