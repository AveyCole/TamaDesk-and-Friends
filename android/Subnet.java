package org.pocketv3;
import java.net.*;
class Subnet {
 static int bits(InetAddress ip){
  byte[] b=ip.getAddress();if(b.length!=4)throw new IllegalArgumentException();
  return (b[0]<<24)|((b[1]&255)<<16)|((b[2]&255)<<8)|(b[3]&255);
 }
 final InetAddress local,broadcast;final int mask;
 Subnet(InetAddress ip,int prefix)throws Exception{
  if(!(ip instanceof Inet4Address)||!ip.isSiteLocalAddress()||prefix<8||prefix>30)throw new IllegalArgumentException();
  local=ip;mask=-1<<(32-prefix);
  int n=bits(ip)|~mask;
  broadcast=InetAddress.getByAddress(new byte[]{(byte)(n>>>24),(byte)(n>>>16),(byte)(n>>>8),(byte)n});
  if(!broadcast.isSiteLocalAddress()||!address(bits(ip)&mask).isSiteLocalAddress())throw new IllegalArgumentException();
 }
 static InetAddress address(int n)throws Exception{return InetAddress.getByAddress(new byte[]{(byte)(n>>>24),(byte)(n>>>16),(byte)(n>>>8),(byte)n});}
 boolean accepts(InetAddress ip){
  return ip instanceof Inet4Address&&ip.isSiteLocalAddress()&&!ip.equals(local)&&!ip.equals(broadcast)&&
   (bits(ip)&mask)==(bits(local)&mask)&&(bits(ip)&~mask)!=0;
 }
 InetAddress parse(String text)throws Exception{
  String[] fields=text.split("[.]",-1);if(fields.length!=4)throw new IllegalArgumentException();
  byte[] b=new byte[4];int i=0;
  for(String f:fields){
   if(!f.matches("0|[1-9][0-9]{0,2}")||Integer.parseInt(f)>255)throw new IllegalArgumentException();
   b[i++]=(byte)Integer.parseInt(f);
  }
  InetAddress ip=InetAddress.getByAddress(b);if(!accepts(ip))throw new IllegalArgumentException();return ip;
 }
}
