package org.pocketv3;

import java.io.IOException;

/** The single worker owns this library, separate from the foreground cores. */
final class ExtraCare {
 static {System.loadLibrary("careextra");}
 static native boolean open(int id,byte[] rom);
 static native boolean transfer(byte[] data,boolean load);
 static native int length();
 static native int step(int ms);

 private byte[] buffer;
 private int sustained;
 byte[] save()throws IOException{
  int n=length();
  if(n<=0)throw new IOException("Invalid background save length");
  if(buffer==null||buffer.length!=n)buffer=new byte[n];
  if(!transfer(buffer,false))throw new IOException("Extra checkpoint failed");
  return buffer;
 }
 int advance(int ms)throws IOException{
  int kind=step(ms);
  if(kind<0)throw new IOException("Background step failed");
  sustained=kind==0?0:Math.min(1000,sustained+ms);
  return sustained>=(kind==4?400:80)?kind:-1;
 }
}
