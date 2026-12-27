using System;
using System.IO;
using System.Drawing;
using System.Windows.Forms;
using System.Net;
using System.Net.Sockets;
using System.Net.NetworkInformation;
using System.Collections.Generic;
partial class Pocket {
 const int HPort=31839;
 static uint HSum(byte[] data){uint v=0xffffffff;foreach(byte b in data){v^=b;for(int j=0;j<8;j++)v=(v>>1)^((v&1)==1?0xedb88320u:0);}return ~v;}
 static void Put32(byte[] p,int i,uint v){for(int j=3;j>=0;j--){p[i+j]=(byte)v;v>>=8;}}
 static uint Get32(byte[] p,int i){return (uint)IPAddress.NetworkToHostOrder(BitConverter.ToInt32(p,i));}
 static byte[] HPacket(uint token,uint op,uint crc,byte[] state){
  bool part=op>=1&&op<=4;var p=new byte[part?788:16];
  Put32(p,0,0x56335332);Put32(p,4,token);Put32(p,8,op);Put32(p,12,crc);
  if(part)Buffer.BlockCopy(state,((int)op-1)*772,p,16,772);return p;
 }
 static bool HValid(byte[] p){
  return p.Length==3088&&Get32(p,0)==0x33565331&&p[1789]<7&&p[2933]<4&&p[2958]<=64&&p[2959]<=64&&p[2956]<=8&&p[2953]<8;
 }
 static void StoreHandoff(byte[] p){
  if(!HValid(p))throw new InvalidDataException("Incompatible save.");
  byte[] before=State();
  File.WriteAllBytes(save+".before-transfer",before);
  File.WriteAllBytes(save+".transfer",p);
  if(File.Exists(save))File.Replace(save+".transfer",save,save+".bak");else File.Move(save+".transfer",save);
  if(snapshot(p,p.Length,1)==0){File.WriteAllBytes(save,before);throw new IOException("Restore failed.");}
 }
 void Handoff(bool send){
  if(peer!=null||listener!=null||size!=3088){MessageBox.Show("Disconnect infrared and open Connection V3 first.");return;}
  bool resume=pause;pause=true;timer.Stop();
  try{
   Save();if(failed)return;
   var addresses=new List<byte[]>();var masks=new List<byte[]>();var broadcasts=new List<IPEndPoint>();
   foreach(var nic in NetworkInterface.GetAllNetworkInterfaces()){
    if(nic.OperationalStatus!=OperationalStatus.Up||(nic.NetworkInterfaceType!=NetworkInterfaceType.Wireless80211&&nic.NetworkInterfaceType!=NetworkInterfaceType.Ethernet))continue;
    foreach(var u in nic.GetIPProperties().UnicastAddresses){
     if(!Beacon.Private(u.Address)||u.IPv4Mask==null)continue;
     var ip=u.Address.GetAddressBytes();var m=u.IPv4Mask.GetAddressBytes();var b=(byte[])ip.Clone();
     for(int k=0;k<4;k++)b[k]=(byte)(ip[k]|~m[k]);
     if(!Beacon.Private(new IPAddress(b)))continue;
     broadcasts.Add(new IPEndPoint(new IPAddress(b),HPort));addresses.Add(ip);masks.Add(m);
    }
   }
   if(addresses.Count==0)throw new IOException("Connect to a home network.");
   using(var sock=new UdpClient(HPort))
   using(var dialog=new Form())
   using(var poll=new Timer{Interval=65}){
    sock.EnableBroadcast=true;sock.Client.Blocking=false;
    dialog.StartPosition=FormStartPosition.CenterParent;dialog.Icon=Icon;dialog.Text="TamaDesk   /   Connection V3";dialog.FormBorderStyle=FormBorderStyle.FixedDialog;
    dialog.MaximizeBox=dialog.MinimizeBox=false;dialog.ClientSize=new Size(370,218);dialog.BackColor=Color.FloralWhite;
    dialog.ForeColor=Color.MidnightBlue;dialog.Font=new Font("Segoe UI",10,FontStyle.Bold);
    var title=new Label{Text=send?"Send save":"Receive save",BackColor=Color.MistyRose,Bounds=new Rectangle(14,12,342,42),TextAlign=ContentAlignment.MiddleCenter};
    var status=new Label{Bounds=new Rectangle(14,56,342,88),TextAlign=ContentAlignment.MiddleCenter};
    var accept=new Button{Text=send?"Send":"Back up and replace",Enabled=false,BackColor=Color.PaleTurquoise,Bounds=new Rectangle(14,154,177,44)};
    var cancel=new Button{Text="Cancel",DialogResult=DialogResult.Cancel,BackColor=Color.Lavender,Bounds=new Rectangle(202,154,154,44)};
    foreach(Button btn in new[]{accept,cancel}){btn.FlatStyle=FlatStyle.Flat;btn.FlatAppearance.BorderSize=0;
     using(var path=new System.Drawing.Drawing2D.GraphicsPath()){path.AddArc(0,0,44,44,90,180);path.AddArc(btn.Width-44,0,44,44,270,180);path.CloseFigure();btn.Region=new Region(path);}
    }
    dialog.Controls.AddRange(new Control[]{title,status,accept,cancel});dialog.CancelButton=cancel;
    byte[] buf=send?State():new byte[3088];uint token=BitConverter.ToUInt32(Guid.NewGuid().ToByteArray(),0),sum=send?HSum(buf):0;
    IPEndPoint remote=null;int mask=0,phase=0;long end=clock.ElapsedMilliseconds+90000,next=0;
    status.Text=send?"Select Receive on the other device.":"Match code   "+(token%10000).ToString("D4")+"\nChoose Send on the other device.";
    Action<string> finish=msg=>{poll.Stop();accept.Enabled=false;status.Text=msg;cancel.Text="Done";};
    accept.Click+=delegate{
     try{
      accept.Enabled=false;phase=2;next=0;
      if(send){status.Text="Approve on the receiving device.";return;}
      StoreHandoff(buf);resume=false;finish("Received and saved.");
      byte[] ack=HPacket(token,5,sum,buf);for(int i=0;i<5;i++)sock.Send(ack,ack.Length,remote);
     }catch(Exception e){finish(e.Message);}
    };
    poll.Tick+=delegate{
     try{
      long now=clock.ElapsedMilliseconds;if(now>end){finish("Timed out. Check both devices.");return;}
      if(now>=next){
       if(!send&&phase==0){byte[] hello=HPacket(token,0,0,buf);foreach(var target in broadcasts)try{sock.Send(hello,16,target);}catch(SocketException){}}
       if(send&&phase==2)for(uint i=1;i<=4;i++){byte[] chunk=HPacket(token,i,sum,buf);sock.Send(chunk,chunk.Length,remote);}
       next=now+600;
      }
      for(int r=0;r<10&&sock.Available>0;r++){
       IPEndPoint from=null;byte[] p=sock.Receive(ref from);
       if(from.Port!=HPort||!Beacon.Private(from.Address)||p.Length<16||Get32(p,0)!=0x56335332)continue;
       var addr=from.Address.GetAddressBytes();bool local=false;
       for(int i=0;i<addresses.Count;i++){bool match=true;for(int j=0;j<4;j++)if(((addr[j]^addresses[i][j])&masks[i][j])!=0)match=false;if(match)local=true;}
       if(!local)continue;
       uint key=Get32(p,4),op=Get32(p,8),check=Get32(p,12);
       if(send&&phase==0&&op==0&&p.Length==16){
        remote=from;token=key;phase=1;accept.Enabled=true;status.Text="Match code   "+(token%10000).ToString("D4")+"\nSend only if both screens match.";continue;
       }
       if(token!=key||(remote!=null&&!from.Equals(remote)))continue;
       if(send&&phase==2&&op==5&&check==sum){resume=true;finish("Sent. This copy is paused.");return;}
       if(!send&&phase==0&&op>=1&&op<=4&&p.Length==788){
        if(mask==0){sum=check;remote=from;}if(sum!=check)continue;
        Buffer.BlockCopy(p,16,buf,((int)op-1)*772,772);mask|=1<<((int)op-1);
        if(mask==15){if(HSum(buf)!=sum||!HValid(buf)){finish("Invalid save. Nothing changed.");return;}
         phase=1;accept.Enabled=true;status.Text="Incoming V3 save from "+from.Address+"\nReplace this pet and keep a backup?";
        }
       }
      }
     }catch(Exception e){finish(e.Message);}
    };
    poll.Start();dialog.ShowDialog(this);
   }
  }catch(Exception e){MessageBox.Show(e.Message,"TamaDesk");}
  finally{pause=resume;last=clock.ElapsedMilliseconds;timer.Start();}
 }
}
