package org.pocketv3;

import java.io.*;
import java.util.Arrays;
import java.util.zip.*;

/** In-game imports only need small images. Drain larger entries without retaining them. */
public final class FirmwareZip {
 private FirmwareZip(){}
 public interface Visitor {boolean accept(byte[] rom)throws Exception;}
 public static void scan(InputStream source,int max,Visitor visitor)throws Exception{
  byte[] scratch=new byte[32768],image=new byte[max];
  long total=0;
  int entries=0;
  try(ZipInputStream input=new ZipInputStream(source)){
   for(ZipEntry e;(e=input.getNextEntry())!=null;){
    if(++entries>512)throw new IOException("Too many ZIP entries");
    int length=0;
    for(int n;(n=input.read(scratch))!=-1;){
     total+=n;
     if(total>536870912L)throw new IOException("ZIP is too large");
     if(length+n<=max)System.arraycopy(scratch,0,image,length,n);
     length+=n;
    }
    if(!e.isDirectory()&&length>0&&length<=max&&visitor.accept(Arrays.copyOf(image,length)))return;
   }
  }
 }
}
