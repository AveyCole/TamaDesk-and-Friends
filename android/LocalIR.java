package org.pocketv3;
import android.bluetooth.*;
import android.net.*;
import android.os.SystemClock;
import java.io.*;
import java.net.*;
import java.util.*;
import java.util.concurrent.TimeUnit;
final class LocalIR {
 static final UUID SERVICE=UUID.fromString("17db7dac-b7fc-4053-8f96-e8c381174722");
 static class Lan extends Subnet {
  final Network wifi;
  Lan(Main a)throws Exception{this(a.getSystemService(ConnectivityManager.class));}
  Lan(ConnectivityManager c)throws Exception{this(c,c.getActiveNetwork());}
  Lan(ConnectivityManager c,Network n)throws Exception{this(n,addressFor(c,n));}
  Lan(Network n,LinkAddress addr)throws Exception{super(addr.getAddress(),addr.getPrefixLength());wifi=n;}
  static LinkAddress addressFor(ConnectivityManager c,Network n)throws IOException{
   NetworkCapabilities caps=c.getNetworkCapabilities(n);
   LinkProperties p=c.getLinkProperties(n);
   if(caps!=null&&caps.hasTransport(NetworkCapabilities.TRANSPORT_WIFI)&&caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_NOT_VPN)&&p!=null)
    for(LinkAddress a:p.getLinkAddresses())if(a.getAddress() instanceof Inet4Address&&a.getAddress().isSiteLocalAddress())return a;
   throw new IOException();
  }
 }
 final Main a;
 volatile boolean ready,closed;
 final ArrayList<Closeable> handles=new ArrayList<>();
 LocalIR(Main game){a=game;game.closeIR();game.link=this;game.update();}
 synchronized <T extends Closeable>T hold(T h)throws IOException{
  if(closed){h.close();throw new IOException();}handles.add(h);return h;
 }
 synchronized void cancel(){
  closed=true;ready=false;
  for(Closeable h:handles)try{h.close();}catch(Exception ignored){}
  handles.clear();
 }
 void finish(String message,Runnable next){
  cancel();
  a.runOnUiThread(()->{if(a.link!=this)return;a.closeIR();a.update();
   if(!a.isFinishing()&&!a.isDestroyed()){if(message!=null)a.toast(message);if(next!=null)next.run();}
  });
 }
 void find(Lan lan){
  a.toast("Looking for nearby Tamas…");
  new Thread(()->{
   Set<String> results=new LinkedHashSet<>();
   try{
    DatagramSocket udp=hold(new DatagramSocket(null));udp.setReuseAddress(true);
    lan.wifi.bindSocket(udp);udp.bind(new InetSocketAddress(31833));udp.setSoTimeout(350);
    long end=SystemClock.elapsedRealtime()+3400;
    while(!closed&&results.size()<24&&SystemClock.elapsedRealtime()<end){
     DatagramPacket p=new DatagramPacket(new byte[64],64);
     try{udp.receive(p);}catch(SocketTimeoutException ignored){continue;}
     if(p.getPort()==31833&&lan.accepts(p.getAddress())&&p.getLength()==23&&
        new String(p.getData(),0,23,"US-ASCII").matches("TamaDesk/V3/[0-9a-fA-F]{8}/[0-9]{2}"))results.add(p.getAddress().getHostAddress());
    }
   }catch(Exception e){finish("Search unavailable. Try joining by Wi-Fi address.",null);return;}
   String[] hosts=results.toArray(new String[0]);
   if(hosts.length==0)finish("No hosts found. Try joining by Wi-Fi address.",null);
   else finish(null,()->new Pastel(a).menu("Nearby Tamas","Select a local host",hosts,(d,i)->new LocalIR(a).wifi(lan,hosts[i])));
  }).start();
 }
 void advertise(Lan lan){
  new Thread(()->{
   try(DatagramSocket udp=hold(new DatagramSocket(null))){
    udp.setReuseAddress(true);udp.setBroadcast(true);lan.wifi.bindSocket(udp);
    udp.bind(new InetSocketAddress(lan.local,31833));
    byte[] msg=String.format(Locale.US,"TamaDesk/V3/%s/%02d",UUID.randomUUID().toString().substring(0,8),a.skin).getBytes("US-ASCII");
    while(!ready&&!closed){udp.send(new DatagramPacket(msg,msg.length,lan.broadcast,31833));Thread.sleep(900);}
   }catch(Exception ignored){}
  }).start();
 }
 void wifi(Lan lan,String ip){
  new Thread(()->{
   try{
    Socket s;
    if(ip==null){
     ServerSocket server=hold(new ServerSocket());server.setReuseAddress(true);
     server.bind(new InetSocketAddress(lan.local,31832),1);server.setSoTimeout(120000);
     advertise(lan);a.toast("Hosting for 2 minutes at "+lan.local.getHostAddress());
     s=hold(server.accept());server.close();
     if(!lan.accepts(s.getInetAddress()))throw new IOException();
    }else{
     InetAddress host=lan.parse(ip);s=hold(new Socket());lan.wifi.bindSocket(s);
     s.bind(new InetSocketAddress(lan.local,0));s.connect(new InetSocketAddress(host,31832),5000);
    }
    s.setTcpNoDelay(true);pump(s.getInputStream(),s.getOutputStream());
   }catch(IllegalArgumentException e){finish("Enter another device’s IPv4 address on this Wi-Fi",null);return;}
   catch(Exception ignored){}
   finish(ready?"IR disconnected":"Wi-Fi pairing failed or timed out",null);
  }).start();
 }
 static void bluetooth(Main a){
  try{
   BluetoothAdapter bt=a.getSystemService(BluetoothManager.class).getAdapter();
   if(bt==null||!bt.isEnabled()){a.toast("Enable Bluetooth and pair the phones in Settings");return;}
   List<BluetoothDevice> devices=new ArrayList<>(bt.getBondedDevices());
   ArrayList<String> choices=new ArrayList<>();choices.add("Host a Bluetooth session");
   for(BluetoothDevice dev:devices)choices.add("Join  •  "+(dev.getName()==null?dev.getAddress():dev.getName()));
   new Pastel(a).menu("Bluetooth IR","Pair both phones in Settings first",choices.toArray(new String[0]),(d,i)->new LocalIR(a).radio(bt,i==0?null:devices.get(i-1)));
  }catch(Exception e){a.toast("Bluetooth unavailable");}
 }
 void radio(BluetoothAdapter bt,BluetoothDevice device){
  new Thread(()->{
   try{
    BluetoothSocket s;
    if(device==null){
     Set<BluetoothDevice> paired=bt.getBondedDevices();
     BluetoothServerSocket host=hold(bt.listenUsingRfcommWithServiceRecord("TamaDroid Local IR",SERVICE));
     a.toast("Waiting for a paired phone for 2 minutes");
     s=hold(host.accept(120000));host.close();if(!paired.contains(s.getRemoteDevice()))throw new IOException();
    }else{s=hold(device.createRfcommSocketToServiceRecord(SERVICE));s.connect();}
    pump(s.getInputStream(),s.getOutputStream());
   }catch(Exception ignored){}
   finish(ready?"IR disconnected":"Bluetooth pairing failed. Check the host phone.",null);
  }).start();
 }
 void pump(InputStream in,OutputStream out)throws Exception{
  if(closed)return;ready=true;
  a.runOnUiThread(()->{if(a.link==this){a.speed=1;a.paused=false;a.update();a.toast("Local IR paired");}});
  Thread sender=new Thread(()->{
   try{while(!closed){byte[] v=a.outgoing.poll(200,TimeUnit.MILLISECONDS);if(v!=null&&!closed)out.write(v);}}
   catch(Exception e){try{in.close();}catch(Exception ignored){}}
  });sender.start();
  try{
   byte[] buf=new byte[64];int n;
   while(!closed&&(n=in.read(buf))>0)synchronized(this){if(closed||!a.incoming.offer(Arrays.copyOf(buf,n)))break;}
  }finally{sender.interrupt();}
 }
}
