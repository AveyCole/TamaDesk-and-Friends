package org.pocketv3;
import java.io.IOException;
final class WaveCore {
 static {System.loadLibrary("wave");}
 private static native long open(byte[] rom);
 private static native boolean load(long handle,byte[] data);
 private static native byte[] save(long handle);
 private static native void close(long handle);
 private static native int frame(long handle,int ms,int mask,int[] pixels);
 private long handle;
 boolean start(byte[] rom){close();handle=open(rom);return handle!=0;}
 boolean restore(byte[] data){return load(handle,data);}
 byte[] snapshot(){return save(handle);}
 void close(){if(handle!=0){close(handle);handle=0;}}
 int play(int ms,int keys,int[] lcd){return frame(handle,ms,keys,lcd);}
 int background(int ms)throws IOException{
  if(play(ms,0,null)<0)throw new IOException("Wave 1 stopped");
  return -1;
 }
}
