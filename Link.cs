using System.Collections.Generic;
using System.Net.NetworkInformation;
using System;
using System.Net;
using System.Net.Sockets;
using System.Windows.Forms;
using System.IO;
using System.Runtime.InteropServices;
using System.Diagnostics;
partial class Pocket {
 [DllImport("PocketCore.dll")] static extern int transmit([Out] byte[] data,int n);
 [DllImport("PocketCore.dll")] static extern int receive(byte[] data,int n);
 static bool second,autoJoin;
 const int Port=31832;
 TcpListener listener;TcpClient peer;
 byte[] wire=new byte[64]; int sent,received;
 string LinkStatus(){return peer!=null?"IR paired    "+sent+" sent / "+received+" received":listener!=null?"IR waiting for partner":"IR disconnected";}
 void Disconnect(){StopDiscovery();if(listener!=null)listener.Stop();if(peer!=null)peer.Close();peer=null;listener=null;irUntil=0;}
 void Attach(TcpClient client){StopDiscovery();peer=client;peer.NoDelay=true;peer.SendTimeout=100;peer.ReceiveTimeout=100;sent=received=0;irUntil=0;pause=false;transmit(wire,64);}
 void Host(bool local){
 try{Disconnect();listener=new TcpListener(local?IPAddress.Loopback:IPAddress.Any,Port);listener.Start(1);
 if(!local){try{discovery=new Beacon();}catch(SocketException){}catch(IOException){}}
 if(local){var bounds=Screen.FromControl(this).WorkingArea;Left=Math.Max(bounds.Left,bounds.Left+bounds.Width/2-Width);var launch=new ProcessStartInfo(Application.ExecutablePath,"--partner");launch.UseShellExecute=false;launch.EnvironmentVariables["POCKET_V3_ROM"]=romPath;Process.Start(launch);}
 }catch(Exception ex){Disconnect();MessageBox.Show(ex.Message);}}
 void Join(string ip){
 try{Disconnect();var addr=IPAddress.Parse(ip);var a=addr.GetAddressBytes();
 if(a.Length!=4||!(a[0]==127||a[0]==10||a[0]==192&&a[1]==168||a[0]==172&&a[1]>=16&&a[1]<32))throw new Exception("Enter a private IPv4 address.");
 var client=new TcpClient();var pending=client.BeginConnect(addr,Port,null,null);if(!pending.AsyncWaitHandle.WaitOne(3000)){client.Close();throw new Exception("Host did not respond.");}client.EndConnect(pending);Attach(client);
 }catch(Exception ex){Disconnect();MessageBox.Show(ex.Message,"IR connection");}}
 // Advertise only the shell number and a per-session ID. Always use the
 // datagram source as the endpoint, never an address supplied in a message.
 internal sealed class Beacon : IDisposable {
  public const int Channel=31833;
  public readonly string Id=Guid.NewGuid().ToString("N").Substring(0,8);
  readonly UdpClient socket;
  readonly bool loopbackOnly;
  readonly List<IPEndPoint> targets=new List<IPEndPoint>();
  public readonly Dictionary<string,PetInfo> Pets=new Dictionary<string,PetInfo>();
  public class PetInfo {
   public string Key,Title;public IPAddress Address;public long Seen;
   public override string ToString(){return Title;}
  }
  public static bool Private(IPAddress ip){
   byte[] a=ip.GetAddressBytes();
   return a.Length==4&&(a[0]==10||a[0]==192&&a[1]==168||a[0]==172&&a[1]>=16&&a[1]<32);
  }
  public Beacon():this(IPAddress.Any){
   try{
    foreach(var adapter in NetworkInterface.GetAllNetworkInterfaces()){
     if(adapter.OperationalStatus!=OperationalStatus.Up)continue;
     foreach(var u in adapter.GetIPProperties().UnicastAddresses){
      if(!Private(u.Address)||u.IPv4Mask==null)continue;
      byte[] b=u.Address.GetAddressBytes(),m=u.IPv4Mask.GetAddressBytes();
      if(m[3]>=254)continue;
      for(int j=0;j<4;j++)b[j]=(byte)(b[j]|(~m[j]&255));
      var ip=new IPAddress(b);
      if(Private(ip))targets.Add(new IPEndPoint(ip,Channel));
     }
    }
    if(targets.Count==0)throw new IOException("Connect to a local IPv4 network to find Tamas.");
   }catch{Dispose();throw;}
  }
  public Beacon(IPAddress bind){
   loopbackOnly=IPAddress.IsLoopback(bind);
   socket=new UdpClient(new IPEndPoint(bind,Channel));
   socket.EnableBroadcast=true;socket.Client.Blocking=false;
  }
  public void Dispose(){socket.Close();}
  public void Send(int skin,IPEndPoint target){
   byte[] data=System.Text.Encoding.ASCII.GetBytes("TamaDesk/V3/"+Id+"/"+skin.ToString("D2"));
   socket.Send(data,data.Length,target);
  }
  long next;
  public void Tick(long now,int skin){
   if(now>=next){
    next=now+1000;
    foreach(var target in targets)try{Send(skin,target);}catch(SocketException){}
   }
   foreach(var key in new List<string>(Pets.Keys))if(now-Pets[key].Seen>4500)Pets.Remove(key);
   for(int i=0;i<16&&socket.Client.Poll(0,SelectMode.SelectRead);i++){
    IPEndPoint from=null;
    try{
     byte[] packet=socket.Receive(ref from);
     if(from.Port==Channel&&(loopbackOnly?IPAddress.IsLoopback(from.Address):Private(from.Address)))Read(packet,from.Address,now);
    }catch(SocketException){break;}
   }
  }
  public void Read(byte[] packet,IPAddress address,long now){
   if(packet.Length!=23)return;
   var a=System.Text.Encoding.ASCII.GetString(packet).Split('/');
   int n;uint key;
   if(a.Length!=4||a[0]!="TamaDesk"||a[1]!="V3"||a[2].Length!=8||a[2]==Id||
      !uint.TryParse(a[2],System.Globalization.NumberStyles.AllowHexSpecifier,null,out key)||
      !int.TryParse(a[3],out n)||n<0||n>=names.Length)return;
   PetInfo pet;
   if(!Pets.TryGetValue(a[2],out pet)){
    if(Pets.Count>=32)return;
    Pets[a[2]]=pet=new PetInfo{Key=a[2]};
   }
   pet.Address=address;pet.Title=names[n]+"   /   "+a[2].ToUpperInvariant();pet.Seen=now;
  }
 }
 Beacon discovery;
 bool approving;
 void StopDiscovery(){if(discovery!=null){discovery.Dispose();discovery=null;}}
 void Nearby(){
  try{
   if(listener==null){listener=new TcpListener(IPAddress.Any,Port);listener.Start(1);}
   discovery=new Beacon();
   using(var dialog=new Form())
   using(var poll=new Timer{Interval=250}){
    var ink=System.Drawing.Color.FromArgb(52,49,95);
    dialog.Text="TamaDesk   /   Nearby Tamas";dialog.Icon=Icon;dialog.StartPosition=FormStartPosition.CenterParent;
    dialog.FormBorderStyle=FormBorderStyle.FixedDialog;dialog.MaximizeBox=dialog.MinimizeBox=false;
    dialog.BackColor=System.Drawing.Color.FromArgb(255,252,243);dialog.ForeColor=ink;
    dialog.Font=new System.Drawing.Font("Segoe UI",10,System.Drawing.FontStyle.Bold);
    dialog.ClientSize=new System.Drawing.Size(384,307);
    var title=new Label{Text="You    /    "+names[skin]+"    "+discovery.Id.ToUpperInvariant(),TextAlign=System.Drawing.ContentAlignment.MiddleCenter,Bounds=new System.Drawing.Rectangle(12,10,360,42),BackColor=System.Drawing.Color.FromArgb(255,221,234)};
    var hint=new Label{Text="Open Nearby Tamas on the other PC.",Bounds=new System.Drawing.Rectangle(19,62,350,26)};
    var list=new ListBox{Bounds=new System.Drawing.Rectangle(18,91,348,146),ForeColor=ink,BorderStyle=BorderStyle.None,BackColor=System.Drawing.Color.FromArgb(223,248,242)};
    var pair=new Button{Text="Pair",Enabled=false,Bounds=new System.Drawing.Rectangle(18,249,169,42),BackColor=System.Drawing.Color.FromArgb(255,221,234),FlatStyle=FlatStyle.Flat};
    var cancel=new Button{Text="Close",DialogResult=DialogResult.Cancel,Bounds=new System.Drawing.Rectangle(197,249,169,42),BackColor=System.Drawing.Color.Lavender,FlatStyle=FlatStyle.Flat};
    pair.FlatAppearance.BorderSize=cancel.FlatAppearance.BorderSize=0;
    foreach(Button btn in new[]{pair,cancel}){
     using(var path=new System.Drawing.Drawing2D.GraphicsPath()){
      path.AddArc(0,0,42,42,90,180);path.AddArc(127,0,42,42,270,180);path.CloseFigure();
      btn.Region=new System.Drawing.Region(path);
     }
    }
    dialog.Controls.AddRange(new Control[]{title,hint,list,pair,cancel});dialog.CancelButton=cancel;
    string chosen=null;
    list.SelectedIndexChanged+=delegate{pair.Enabled=list.SelectedIndex>=0;};
    pair.Click+=delegate{
     var item=list.SelectedItem as Beacon.PetInfo;
     if(item==null||discovery==null||!discovery.Pets.ContainsKey(item.Key))return;
     chosen=item.Address.ToString();dialog.Close();
    };
    poll.Tick+=delegate{
     if(discovery==null||listener==null){dialog.Close();return;}
     var pets=discovery.Pets;
     for(int i=list.Items.Count-1;i>=0;i--)if(!pets.ContainsKey(((Beacon.PetInfo)list.Items[i]).Key))list.Items.RemoveAt(i);
     foreach(var pet in pets.Values)if(!list.Items.Contains(pet))list.Items.Add(pet);
     hint.Text=pets.Count==0?"Open Nearby Tamas on the other PC.":"Choose a pet. Only one side needs to pair.";
    };
    poll.Start();dialog.ShowDialog(this);poll.Stop();
    if(peer==null){Disconnect();if(chosen!=null)Join(chosen);}
   }
  }catch(Exception e){Disconnect();MessageBox.Show(e.Message,"Nearby Tamas");}
 }
 void IRMenu(ContextMenuStrip menu){
 var ir=new ToolStripMenuItem("Infrared");ir.Tag=peer!=null?"Paired":listener!=null?"Waiting":"Off";ir.ToolTipText=LinkStatus();menu.Items.Add(ir);
 if(peer!=null||listener!=null){ir.DropDownItems.Add("Disconnect",null,delegate{Disconnect();});return;}
 ir.DropDownItems.Add("Nearby Tamas",null,delegate{Nearby();});
 if(!second)ir.DropDownItems.Add("Open paired second pet",null,delegate{Host(true);});
 ir.DropDownItems.Add("Host on local network",null,delegate{Host(false);});
 ir.DropDownItems.Add("Join by IPv4 address",null,delegate{
 string ip=Microsoft.VisualBasic.Interaction.InputBox("Host's private IPv4 address (TCP 31832)","Pair infrared","127.0.0.1", -1,-1);if(ip.Length>0)Join(ip);});
 }
 void Pump(){
 if(approving)return;
 try{
 if(discovery!=null)discovery.Tick(clock.ElapsedMilliseconds,skin);
 if(listener!=null&&listener.Pending()){
 var client=listener.AcceptTcpClient();var remote=(IPEndPoint)client.Client.RemoteEndPoint;
 if(!IPAddress.IsLoopback(remote.Address)){
  if(!Beacon.Private(remote.Address)){client.Close();return;}
  approving=true;
  try{
   string who=remote.Address.ToString();
   if(discovery!=null)foreach(var p in discovery.Pets.Values)if(p.Address.Equals(remote.Address))who=p.Title+" ("+who+")";
   if(MessageBox.Show(Form.ActiveForm,"Allow IR pairing with "+who+"?","TamaDesk",MessageBoxButtons.YesNo)!=DialogResult.Yes){client.Close();return;}
  }finally{approving=false;}
 }
 listener.Stop();listener=null;Attach(client);}
 int n=transmit(wire,64);
 if(peer==null)return;
 var stream=peer.GetStream();if(n>0){stream.Write(wire,0,n);sent+=n;irUntil=clock.ElapsedMilliseconds+2500;}
 if(peer.Client.Poll(0,SelectMode.SelectRead)&&peer.Available==0){Disconnect();return;}
 if(!pause&&peer.Available>0){int len=stream.Read(wire,0,Math.Min(64,peer.Available));if(receive(wire,len)!=len)throw new IOException("IR queue full");received+=len;irUntil=clock.ElapsedMilliseconds+2500;}
 }catch(Exception){Disconnect();}}
 static string romPath;
}

