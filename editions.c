/* Single-active-device adapters. Save filenames belong to specific firmware
 * revisions. The console IDs below never double as portable transfer IDs. */
#include "editions.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include "v3segments.h"
#define CORE(n) int n##_open(const uint8_t*,int); int n##_state(uint8_t*,int,int)
CORE(v7); CORE(ura); CORE(mini);
int v7_frame(int,int,uint8_t*,int16_t*);
void v7_icons(uint32_t*);
void ura_step(int,int,uint8_t*,int16_t*);
void mini_step(int,int,uint8_t*,int16_t*);
#ifdef TAMA_SMART
int watch_open(const uint8_t*,int,int);
int watch_size(void);
int watch_step(int,int,uint16_t*,int16_t*);
int watch_state(uint8_t*,int,int);
#endif
static int active=-1,bytes,dirty;
static int (*state)(uint8_t*,int,int);
static char primary[1300],backup[1312],pending[1312];
static uint8_t lcd[1498];
static uint32_t icons[200];
static uint16_t pixels[128*128];
static int16_t audio[8192];
static unsigned rd,wr;
static int length(void){
#ifdef TAMA_SMART
 if(active>=72)return watch_size();
#endif
 return bytes;
}
void edition_close(void){active=-1;rd=wr=0;state=NULL;}
static int restore(const char *name){
 FILE *fp=fopen(name,"rb");if(!fp)return 0;
 int ok=0;
 if(fseek(fp,0,SEEK_END)==0){
  long n=ftell(fp);rewind(fp);
  if(n>0&&n<=24*1024*1024&&(active>=72||n==bytes)){
   uint8_t *p=malloc(n);
   if(p){ok=fread(p,1,n,fp)==(size_t)n&&state(p,n,1);free(p);}
  }
 }
 fclose(fp);return ok;
}
int edition_save(void){
 if(active<0)return 0;
 int n=length();if(n<=0||n>24*1024*1024)return 0;
 uint8_t *p=malloc(n);if(!p)return 0;
 if(!state(p,n,0)){free(p);return 0;}
 FILE *f=fopen(pending,"wb");if(!f){free(p);return 0;}
 int ok=fwrite(p,1,n,f)==(size_t)n;free(p);if(fclose(f)||!ok)return 0;
 struct stat st;int prior=!stat(primary,&st);
 if(prior){
  if(remove(backup)&&errno!=ENOENT)return 0;
  if(rename(primary,backup))return 0;
 }
 if(rename(pending,primary)){if(prior)rename(backup,primary);return 0;}
 return 1;
}
int edition_boot(int id,const uint8_t *rom,int n,const char *path){
 edition_close();
 if(id<68||id>=DESK_COUNT||!rom||edition_bytes(id)!=n||!path||strlen(path)>=sizeof primary)return 0;
 strcpy(primary,path);snprintf(backup,sizeof backup,"%s.bak",path);snprintf(pending,sizeof pending,"%s.tmp",path);
 switch(id){
 case 68:case 69:state=v7_state;bytes=v7_open(rom,n);if(bytes>0)v7_icons(icons);break;
 case 70:state=ura_state;bytes=ura_open(rom,n);break;
 case 71:state=mini_state;bytes=mini_open(rom,n);break;
#ifdef TAMA_SMART
 case 72:case 73:state=watch_state;bytes=watch_open(rom,n,id-19)?watch_size():0;break;
#endif
 default:return 0;
 }
 if(bytes<=0)return 0;
 active=id;dirty=1;memset(lcd,0,sizeof lcd);memset(pixels,0,sizeof pixels);
 struct stat st;
 if(!stat(primary,&st)){
  if(!restore(primary)){edition_close();return 0;}
 }else if(!stat(backup,&st)&&!restore(backup)){edition_close();return 0;}
 return 1;
}
int edition_file(int id,const char *root,const char *name){
 char path[1300];int n=edition_bytes(id);if(n<=0||id<68)return 0;
 if(snprintf(path,sizeof path,"%s%s.bin",root,name)>=(int)sizeof path)return 0;
 FILE *f=fopen(path,"rb");if(!f)return 0;
 uint8_t *rom=malloc(n);int ok=rom&&fread(rom,1,n,f)==(size_t)n&&fgetc(f)==EOF;
 fclose(f);snprintf(path,sizeof path,"%s%s.sav",root,name);
 ok=ok&&edition_boot(id,rom,n,path);free(rom);return ok;
}
int edition_tick(int ms,int keys){
 if(active<0)return 0;
 while(ms>0){
  int step=ms>32?32:ms;ms-=step;
  int n=step*32;int16_t samples[2048]={0};
  if(active<=69){if(!v7_frame(step,keys,lcd,samples))return 0;}
  else if(active==70)ura_step(step,keys,lcd,samples);
  else if(active==71)mini_step(step,keys,lcd,samples);
#ifdef TAMA_SMART
  else n=watch_step(step,keys,pixels,samples);
#endif
  if(n<0||n>2048)return 0;
  for(int i=0;i<n;i++){audio[wr++&8191]=samples[i];if(wr-rd>8192)rd++;}
  dirty=1;
 }
 return 1;
}
int edition_pcm(int16_t *out,int count){
 int i=0;while(i<count&&rd!=wr)out[i++]=audio[rd++&8191];return i;
}
const uint16_t *edition_screen(void){
 if(active<0)return NULL;
 if(!dirty||active>=72)return pixels;
 dirty=0;
 const uint16_t palette[]={0xcede,0x9490,0x538b,0x1944};
 int v=active<=69,mini=active==71;
 int w=v?48:mini?16:32,h=v?31:mini?16:30,scale=v?2:mini?8:3;
 for(int i=0;i<16384;i++)pixels[i]=0xce93;
 for(int y=0;y<h*scale;y++)for(int x=0;x<w*scale;x++){
  int val=lcd[(y/scale)*w+x/scale];
  pixels[((128-h*scale)/2+y)*128+(128-w*scale)/2+x]=v?palette[val&3]:(val?0x1926:0xce93);
 }
 if(!mini)for(int i=0;i<10;i++){
  int val=lcd[(v?1488:960)+i];
  int ht=v?20:16;
  for(int y=0;y<ht;y++)for(int x=0;x<20;x++){
   int at=(i<5?y+1:127-ht+y)*128+4+i%5*25+x;
   if(v){if(icons[20*i+y]&(0x80000>>x))pixels[at]=val?palette[val&3]:0xad72;}
   else pixels[at]=v3_ink(mark20[i][y*20+x],val);
  }
 }
 return pixels;
}
