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
static char primary[160],backup[160],pending[160];
int p1start(int id,const char *name){
 static unsigned char rom[16384];
 char cart[160];snprintf(cart,sizeof cart,TROOT "%s.bin",name);
 snprintf(primary,sizeof primary,TROOT "%s.sav",name);
 snprintf(backup,sizeof backup,TROOT "%s.bak",name);
 snprintf(pending,sizeof pending,TROOT "%s.new",name);
 FILE*f=fopen(cart,"rb");if(!f)return 0;
 int len=id<3?12288:16384;
 int ok=fread(rom,1,len,f)==len;fclose(f);if(!ok)return 0;
 bytes=classic_boot(rom,len,id);if(bytes<=0||bytes>sizeof snap)return 0;
 struct stat st;
 if((!stat(primary,&st)||!stat(backup,&st))&&!p1read(primary)&&!p1read(backup))return 0;
 classic_tick(0,0,p1display);return 1;
}
int p1save(void){
 if(!classic_state(snap,bytes,0))return 0;
 FILE*f=fopen(pending,"wb");if(!f)return 0;
 int ok=fwrite(snap,1,bytes,f)==bytes;if(fclose(f)||!ok)return 0;
 struct stat st;
 if(!stat(primary,&st)){remove(backup);if(rename(primary,backup))return 0;}
 if(rename(pending,primary)){rename(backup,primary);return 0;}return 1;
}
