#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#ifndef TROOT
#define TROOT "sdmc:/3ds/PocketV3/"
#endif
int classic_boot(const unsigned char*,int,int);
int classic_tick(int,int,unsigned char*);
int classic_state(unsigned char*,int,int);
static unsigned char snap[8192];
unsigned char p1display[520];
static int bytes;
int p1transfer(unsigned char*p,int len,int load){
 if(!p)return bytes;
 if(len!=bytes)return 0;
 if(!load&&!classic_state(p,len,0))return 0;
#ifdef GEKKO
 extern void flipClassic(unsigned char*);flipClassic(p);
#endif
 return !load||classic_state(p,len,1);
}
static int p1read(const char*path){
 FILE*f=fopen(path,"rb");if(!f)return 0;
 int ok=fread(snap,1,bytes,f)==bytes&&classic_state(snap,bytes,1);fclose(f);return ok;
}
int p1start(void){
 static unsigned char rom[12288];
 FILE*f=fopen(TROOT "P1.bin","rb");if(!f)return 0;
 int ok=fread(rom,1,sizeof rom,f)==sizeof rom;fclose(f);if(!ok)return 0;
 bytes=classic_boot(rom,sizeof rom,0);if(bytes<=0||bytes>sizeof snap)return 0;
 struct stat st;
 if((!stat(TROOT "P1.sav",&st)||!stat(TROOT "P1.bak",&st))&&!p1read(TROOT "P1.sav")&&!p1read(TROOT "P1.bak"))return 0;
 classic_tick(0,0,p1display);return 1;
}
int p1save(void){
 if(!classic_state(snap,bytes,0))return 0;
 FILE*f=fopen(TROOT "P1.new","wb");if(!f)return 0;
 int ok=fwrite(snap,1,bytes,f)==bytes;if(fclose(f)||!ok)return 0;
 struct stat st;
 if(!stat(TROOT "P1.sav",&st)){remove(TROOT "P1.bak");if(rename(TROOT "P1.sav",TROOT "P1.bak"))return 0;}
 if(rename(TROOT "P1.new",TROOT "P1.sav")){rename(TROOT "P1.bak",TROOT "P1.sav");return 0;}return 1;
}
