using System;
using System.IO;
using System.Drawing;
using System.Windows.Forms;
using System.Net;
using System.Net.Sockets;
using System.Net.NetworkInformation;
using System.Collections.Generic;
static class PetWire {
 const int HPort=31839;
 static uint HSum(byte[] data){uint v=0xffffffff;foreach(byte b in data){v^=b;for(int j=0;j<8;j++)v=(v>>1)^((v&1)==1?0xedb88320u:0);}return ~v;}
 static void Put32(byte[] p,int i,uint v){for(int j=3;j>=0;j--){p[i+j]=(byte)v;v>>=8;}}
 static uint Get32(byte[] p,int i){return (uint)IPAddress.NetworkToHostOrder(BitConverter.ToInt32(p,i));}
 static byte[] Packet(uint magic,uint token,int op,uint crc,byte[] data){
 int offset=(op-1)*1024,n=op>0?Math.Min(1024,data.Length-offset):0;
 var p=new byte[n==0?16:n+20];Put32(p,0,magic);Put32(p,4,token);Put32(p,8,(uint)op);Put32(p,12,crc);
 if(n>0){Put32(p,16,(uint)data.Length);Buffer.BlockCopy(data,offset,p,20,n);}return p;}
 public static bool Valid(int id,byte[] old,byte[] buf){
 if(id>=10&&id<20)return old.Length==buf.Length&&BitConverter.ToInt32(buf,0)==0x50430000+id-10;
 int n=166100+BitConverter.ToInt32(old,8);if(buf.Length<n)return false;
 for(int i=0;i<12;i++)if(old[i]!=buf[i])return false;
 int total=n;for(int i=n-2048;i<n;i++){if(buf[i]>1)return false;total+=4096*buf[i];}return total==buf.Length;}
 public static bool Run(Form owner,int id,bool send,string file,Action<byte[]> restore,bool resume){
 var clock=System.Diagnostics.Stopwatch.StartNew();uint magic=0x544d3200+(uint)id;
 try{var old=File.ReadAllBytes(file);int cursor=0;
   var addresses=new List<byte[]>();var masks=new List<byte[]>();var broadcasts=new List<IPEndPoint>();
   foreach(var nic in NetworkInterface.GetAllNetworkInterfaces()){
    if(nic.OperationalStatus!=OperationalStatus.Up||(nic.NetworkInterfaceType!=NetworkInterfaceType.Wireless80211&&nic.NetworkInterfaceType!=NetworkInterfaceType.Ethernet))continue;
    foreach(var u in nic.GetIPProperties().UnicastAddresses){
     if(!Pocket.Beacon.Private(u.Address)||u.IPv4Mask==null)continue;
     var ip=u.Address.GetAddressBytes();var m=u.IPv4Mask.GetAddressBytes();var b=(byte[])ip.Clone();
     for(int k=0;k<4;k++)b[k]=(byte)(ip[k]|~m[k]);
     if(!Pocket.Beacon.Private(new IPAddress(b)))continue;
     broadcasts.Add(new IPEndPoint(new IPAddress(b),HPort));addresses.Add(ip);masks.Add(m);
    }
   }
   if(addresses.Count==0)throw new IOException("Connect to a home network.");
   using(var sock=new UdpClient(HPort))
   using(var dialog=new Form())
   using(var poll=new Timer{Interval=16}){
    sock.EnableBroadcast=true;sock.Client.Blocking=false;
    dialog.StartPosition=FormStartPosition.CenterParent;dialog.Icon=owner.Icon;dialog.Text="TamaDesk   /   Local Wi-Fi";dialog.FormBorderStyle=FormBorderStyle.FixedDialog;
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
    byte[] buf=old;uint token=BitConverter.ToUInt32(Guid.NewGuid().ToByteArray(),0),sum=send?HSum(buf):0;
    IPEndPoint remote=null;int mask=0,phase=0;long end=clock.ElapsedMilliseconds+90000,next=0;
    status.Text=send?"Select Receive on the other device.":"Match code   "+(token%10000).ToString("D4")+"\nChoose Send on the other device.";
    Action<string> finish=msg=>{poll.Stop();accept.Enabled=false;status.Text=msg;cancel.Text="Done";};
    accept.Click+=delegate{
     try{
      accept.Enabled=false;phase=2;next=0;
      if(send){status.Text="Approve on the receiving device.";return;}
      File.WriteAllBytes(file+".before-transfer",old);
      File.WriteAllBytes(file+".transfer",buf);
      try{restore(buf);File.Replace(file+".transfer",file,file+".bak");}catch{restore(old);throw;}resume=false;finish("Received and saved.");
      byte[] ack=Packet(magic,token,-1,sum,buf);for(int i=0;i<5;i++)sock.Send(ack,ack.Length,remote);
     }catch(Exception e){finish(e.Message);}
    };
    poll.Tick+=delegate{
     try{
      long now=clock.ElapsedMilliseconds;if(now>end){finish("Timed out. Check both devices.");return;}
      if(now>=next){
       if(!send&&phase==0&&mask==0){byte[] hello=Packet(magic,token,0,0,buf);foreach(var target in broadcasts)try{sock.Send(hello,16,target);}catch(SocketException){}}
       if(send&&phase==2)for(int i=cursor;i<cursor+8&&i*1024<buf.Length;i++){byte[] chunk=Packet(magic,token,i+1,sum,buf);sock.Send(chunk,chunk.Length,remote);}
       if(!send&&phase==0&&mask>0){var req=Packet(magic,token,-2-mask,sum,buf);sock.Send(req,16,remote);}next=now+240;
      }
      for(int r=0;r<10&&sock.Available>0;r++){
       IPEndPoint from=null;byte[] p=sock.Receive(ref from);
       if(from.Port!=HPort||!Pocket.Beacon.Private(from.Address)||p.Length<16||Get32(p,0)!=magic)continue;
       var addr=from.Address.GetAddressBytes();bool local=false;
       for(int i=0;i<addresses.Count;i++){bool match=true;for(int j=0;j<4;j++)if(((addr[j]^addresses[i][j])&masks[i][j])!=0)match=false;if(match)local=true;}
       if(!local)continue;
       uint key=Get32(p,4),op=Get32(p,8),check=Get32(p,12);
       if(send&&phase==0&&op==0&&p.Length==16){
        remote=from;token=key;phase=1;accept.Enabled=true;status.Text="Match code   "+(token%10000).ToString("D4")+"\nSend only if both screens match.";continue;
       }
       if(token!=key||(remote!=null&&!from.Equals(remote)))continue;
       int num=(int)op;
       if(send&&phase==2&&check==sum&&p.Length==16){
        if(num==-1){resume=true;finish("Sent. This copy is paused.");return;}
        if(num<=-2&&num>=-9000&&-2-num>cursor&&(-2-num)*1024<buf.Length){cursor=-2-num;next=0;}
       }
       if(!send&&phase==0&&num==mask+1&&p.Length>20){
        int len=(int)Get32(p,16),off=mask*1024;
        if(len<16||len>9000000||off>=len||p.Length!=20+Math.Min(len-off,1024))continue;
        if(mask==0){remote=from;sum=check;buf=new byte[len];}
        if(len!=buf.Length||check!=sum)continue;
        Buffer.BlockCopy(p,20,buf,off,p.Length-20);mask++;
        if(mask*1024>=len){if(HSum(buf)!=sum||!Valid(id,old,buf)){finish("Invalid save. Nothing changed.");return;}
         phase=1;accept.Enabled=true;status.Text="Incoming save from "+from.Address+"\nReplace this pet and keep a backup?";
        }else if(mask%8==0)next=0;
       }
      }
     }catch(Exception e){finish(e.Message);}
    };
    poll.Start();dialog.ShowDialog(owner);
   }
  }catch(Exception e){MessageBox.Show(e.Message,"TamaDesk");}
  return resume;
 }
}
