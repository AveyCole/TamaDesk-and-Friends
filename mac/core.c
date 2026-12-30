#include "../editions.h"
#define __declspec(x)
#include "../pocket.c"
#include "../wii/color.c"
#include <stdio.h>
int classic_boot(const unsigned char*,int,int);
int classic_tick(int,int,unsigned char*);
int classic_state(unsigned char*,int,int);
int s1_autosave(void),s1_save(void),s1_tick(int,int),s1_open(int,const unsigned char*,int,const char*);
void s1_close(void);
const uint16_t *s1_pic(void);
static int model=-1,sz;
static uint16_t frame[16384];
static char savepath[1200];
static int store(int load){
 if(model<0)return 0;
 if(model>=68)return !load&&edition_save();
 if(model>=26&&model<51)return !load&&s1_save();
 char tmp[1210];snprintf(tmp,sizeof tmp,"%s.tmp",savepath);
 FILE*f=fopen(load?savepath:tmp,load?"rb":"wb");if(!f)return 0;
 int color=model>0&&(model<10||(model>=20&&model<51));
 unsigned char *p=malloc(sz);
 int ok=0;
 if(!p){fclose(f);return 0;}
 if(!load){if(color)tg18_save_state(toy,p,sz);else if(model)classic_state(p,sz,0);else snapshot(p,sz,0);}
 #define IO(a,n) if((load?fread(a,1,n,f):fwrite(a,1,n,f))!=(size_t)(n))goto end
 IO(p,sz);
 if(color){
  IO(t18_sram,T18_SRAM_SIZE);IO(frame,sizeof frame);IO(changed,sizeof changed);
  for(int i=0;i<2048;i++)if(changed[i]){IO(flash+4096*i,4096);}
 }
 ok=!load||(color?tg18_load_state(toy,p,sz)>=0:model?classic_state(p,sz,1):snapshot(p,sz,1));
 end:free(p);if(fclose(f))ok=0;
#ifdef _WIN32
 if(!load&&ok){extern int __stdcall MoveFileExA(const char*,const char*,unsigned long);ok=MoveFileExA(tmp,savepath,1);}
#else
 if(!load&&ok)ok=!rename(tmp,savepath);
#endif
 return ok;
}
int beginGame(int i,unsigned char *data,int size,const char *dir){
 if(i<0||i>=DESK_COUNT||!data)return 0;
 if(model>=0)store(0);if(model>=68)edition_close();else if(model>=26&&model<51)s1_close();
 model=-1;free(toy);free(t18_sram);free(flash);toy=NULL;t18_sram=NULL;flash=NULL;
 if(i>=68){
  snprintf(savepath,sizeof savepath,"%s/model%d.extra",dir,i);
  if(!edition_boot(i,data,size,savepath))return 0;
  model=i;return 1;
 }
 if(i>=26&&i<51){
  snprintf(savepath,sizeof savepath,"%s/model%d.s1",dir,i);
  if(!s1_open(i-26,data,size,savepath))return 0;
  model=i;return 1;
 }
 if(i==0)sz=boot(data,size);
 else if(i>=51)sz=classic_boot(data,size,vintage_slot(i));
 else if(i>=10&&i<20)sz=classic_boot(data,size,i-10);
 else{
  if(size!=8388608)return 0;
  memset(changed,0,sizeof changed);memset(frame,0,sizeof frame);
  unsigned char *copy=malloc(size);if(!copy)return 0;memcpy(copy,data,size);
  if(!color_init(copy))return 0;sz=tg18_state_size(toy);
 }
 if(!sz)return 0;
 model=i;snprintf(savepath,sizeof savepath,"%s/model%d.sav",dir,i);store(1);if(i==24)tg18_set_keep_awake(toy,1);return 1;
}
void saveGame(int close){if(!close&&model>=42&&model<51){s1_autosave();return;}store(0);if(close){if(model>=68)edition_close();else if(model>=26&&model<51)s1_close();model=-1;}}
int tickGame(int ms,int mask,unsigned char *out,int *hz){
 *hz=0;if(model<0)return 0;
 if(model==0){*hz=advance(ms,mask,out);return 970;}
 if(model>=68){
  if(!edition_tick(ms,mask))return 0;
  memcpy(out,edition_screen(),sizeof frame);return sizeof frame;
 }
 if(model>=26&&model<51){
  for(int j=0;j<ms;j++)*hz=s1_tick(mask,1);
  memcpy(out,s1_pic(),sizeof frame);return sizeof frame;
 }
 if(model>=51||(model>=10&&model<20)){*hz=classic_tick(ms,mask,out);return 520;}
 tg18_set_buttons(toy,mask);tg18_run_us(toy,ms*1000);*hz=tg18_tone_hz(toy);
 if(tg18_picture_count(toy))memcpy(frame,tg18_picture(toy),sizeof frame);
 memcpy(out,frame,sizeof frame);return sizeof frame;
}

int s1_pcm(int16_t*,int);
int takePixAudio(int16_t *out,int n){
 if(model>=68)return edition_pcm(out,n);
 return model>=49&&model<51?s1_pcm(out,n):0;
}
