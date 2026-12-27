#include "s1/emu.h"
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#ifndef TROOT
#define TROOT "sdmc:/3ds/PocketV3/"
#endif
static const char *ids[]={"ps","4u","4u-plain","id","idl","plus-color","plus-color-hexa"};
static Emu core;
extern unsigned char ds_pages[2048];
static char file[160],bak[170],tmp[170];
static double target;
static int resume_s1(const char *path){
 FILE *fp=fopen(path,"rb");if(!fp)return 0;
 unsigned n=0;int ok=fread(&n,4,1,fp)==1&&n>sizeof core&&n<sizeof core+256;
 uint8_t *buf=ok?malloc(n):NULL;
 ok=buf&&fread(buf,1,n,fp)==n&&fread(ds_pages,1,2048,fp)==2048;
 for(int i=0;ok&&i<core.dev.rom_size/4096;i++)if(ds_pages[i])ok=fread(core.rom+i*4096,1,4096,fp)==4096;
 if(ok)ok=state_decode(&core,buf,n,"TamaDS-S1-1",NULL,0)==STATE_LOADED;
 free(buf);fclose(fp);return ok;
}
void s1_close(void){free(core.rom);core.rom=NULL;}
int s1_start(int idx,const char *name){
 snprintf(file,sizeof file,TROOT "%s.s1",name);
 snprintf(bak,sizeof bak,"%s.bak",file);snprintf(tmp,sizeof tmp,"%s.new",file);
 char path[160];snprintf(path,sizeof path,TROOT "%s.bin",name);
 for(int attempt=0;attempt<2;attempt++){
 memset(&core,0,sizeof core);memset(ds_pages,0,2048);
 core.dev=*device_find(ids[idx]);core.cmu.osc3_hz=core.dev.osc3_hz;core.auto_touch=true;
 FILE*f=fopen(path,"rb");if(!f)return 0;
 core.rom=calloc(1,core.dev.rom_size);
 int ok=core.rom&&fread(core.rom,1,core.dev.rom_size,f)>=(core.dev.rom_size-(idx==4?2048:0));
 fclose(f);if(!ok){s1_close();return 0;}
 cpu_reset(&core);
 struct stat st;
 if(stat(file,&st)&&stat(bak,&st)){target=core.emu_secs;return 1;}
 if(resume_s1(attempt?bak:file)){target=core.emu_secs;return 1;}
 s1_close();
 }
 return 0;
}
int s1_save(void){
 if(core.stopped||!core.rom)return 0;
 uint8_t *buf=NULL;size_t n=0;
 if(!state_encode(&core,"TamaDS-S1-1",&buf,&n,NULL,0))return 0;
 FILE *f=fopen(tmp,"wb");if(!f){free(buf);return 0;}
 unsigned len=n;
 int ok=fwrite(&len,4,1,f)==1&&fwrite(buf,1,n,f)==n&&fwrite(ds_pages,1,2048,f)==2048;
 free(buf);
 for(int i=0;ok&&i<core.dev.rom_size/4096;i++)if(ds_pages[i])ok=fwrite(core.rom+4096*i,1,4096,f)==4096;
 if(fclose(f)||!ok)return 0;
 struct stat st;int exists=!stat(file,&st);
 if(exists){remove(bak);if(rename(file,bak))return 0;}
 if(rename(tmp,file)){if(exists)rename(bak,file);return 0;}return 1;
}
int s1_tick(int buttons,int run){
 if(!run||core.stopped)return 0;
 target+=0.001;int guard=120000;
 periph_buttons(&core,buttons);
 while(core.emu_secs<target&&!core.stopped&&guard-->0){
  cpu_step(&core);
  if(core.cycles-core.last_tick>=256){
   periph_tick(&core,core.cycles-core.last_tick);core.last_tick=core.cycles;
  }
 }
 return core.tone_on?(int)core.tone_freq:0;
}
const uint16_t *s1_pic(void){
 static uint32_t pixels[16384];static uint16_t out[16384];int w,h;
 lcd_render(&core,pixels,&w,&h);
 for(int i=0;i<16384;i++){uint32_t x=pixels[i];out[i]=((x>>8)&0xf800)|((x>>5)&0x7e0)|((x>>3)&31);}
 return out;
}
