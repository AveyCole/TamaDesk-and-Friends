#include "s1/emu.h"
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#ifndef TROOT
#define TROOT "sdmc:/3ds/PocketV3/"
#endif
// The 8 MiB iDJP dump boots at 0x024CA942 in the iD L address space.
static const char *ids[]={"ps","4u","4u-plain","id","idl","plus-color","plus-color-hexa","ps","4u","4u-plain","idl","idl","plus-color","idl","idl","id-melody"};
static const int lengths[]={8388608,8388608,8388608,4194304,8386560,8388608,8388608,8388608,8388608,8388608,8388608,8388608,4194304,8388608,8388608,4194304};
static Emu core;
int ex_start(int,const unsigned char*,int,const char*,FILE*),ex_save(int (*)(void*,const void*,uint32_t),void*),ex_tick(int);
void ex_stop(void),ex_draw(uint32_t*);
static int extended,fromBackup;
int s1_wait(void);
extern unsigned char ds_pages[2048];
static char file[1300],bak[1310],tmp[1310];
static double target;
static int resume_s1(const char *path){
 FILE *fp=fopen(path,"rb");if(!fp)return 0;
 unsigned n=0;int ok=fread(&n,4,1,fp)==1&&n>sizeof core&&n<sizeof core+256;
 uint8_t *buf=ok?malloc(n):NULL;
 ok=buf&&fread(buf,1,n,fp)==n&&fread(ds_pages,1,2048,fp)==2048;
 for(int i=0;ok&&i<core.dev.rom_size/4096;i++)if(ds_pages[i])ok=fread(core.rom+i*4096,1,4096,fp)==4096;
 if(ok)ok=state_decode(&core,buf,n,"TamaDS-S1-1",NULL,0)==STATE_LOADED;
 if(ok){
  double t;target=core.emu_secs;
  size_t count=fread(&t,1,sizeof t,fp);
  if(count==sizeof t){
   ok=t>=0&&t>=target-1.0&&t<=target+1.0;
   if(ok)target=t;
  }else if(count||ferror(fp))ok=0;
 }
 free(buf);fclose(fp);return ok;
}
void s1_close(void){s1_wait();if(extended)ex_stop();extended=0;free(core.rom);core.rom=NULL;}
// A zero-byte file cannot contain a checkpoint. Only treat the slot
// as empty if every candidate is missing or verifiably empty.
static int empty_file(const char *name){
 struct stat st;
 if(stat(name,&st))return errno==ENOENT;
 return S_ISREG(st.st_mode)&&st.st_size==0;
}
static int s1_boot(int idx,const unsigned char *data,int size,const char *path,const char *save){
 if(idx<0||idx>=25||(data&&size!=(idx>=16?8388608:lengths[idx]))||!save||strlen(save)>=sizeof file)return 0;
 s1_close();
 fromBackup=0;
 strcpy(file,save);
 snprintf(bak,sizeof bak,"%s.bak",file);snprintf(tmp,sizeof tmp,"%s.new",file);
 int fresh=empty_file(file)&&empty_file(bak);
 if(fresh&&!empty_file(tmp)){
  // A write interrupted just before promotion may be the only copy.
  // Keep it for inspection if it does not decode.
  struct stat st;
  if(!stat(file,&st)&&remove(file))return 0;
  if(rename(tmp,file))return 0;
  fresh=0;
 }
 if(idx>=16){
  for(int attempt=0;attempt<2;attempt++){
   struct stat st;const char *state=attempt?bak:file;
   int exists=!fresh&&!stat(state,&st);
   if(attempt&&!exists)break;
   if(!fresh&&!attempt&&!exists&&!stat(bak,&st))continue;
   FILE *fp=exists?fopen(state,"rb"):NULL;
   if(exists&&!fp)continue;
   extended=ex_start(idx-16,data,size,path,fp);
   if(fp)fclose(fp);
   if(extended){fromBackup=attempt;return 1;}
   ex_stop();
  }
  return 0;
 }
 for(int attempt=0;attempt<2;attempt++){
 memset(&core,0,sizeof core);memset(ds_pages,0,2048);
 core.dev=*device_find(ids[idx]);core.cmu.osc3_hz=core.dev.osc3_hz;core.auto_touch=true;
 core.rom=calloc(1,core.dev.rom_size);
 if(!core.rom)return 0;
 int n=lengths[idx]<core.dev.rom_size?lengths[idx]:core.dev.rom_size;
 if(data)memcpy(core.rom,data,n);
 else{
  FILE*f=fopen(path,"rb");
  int ok=f&&fread(core.rom,1,n,f)==n;
  if(f)fclose(f);
  if(!ok){s1_close();return 0;}
 }
 cpu_reset(&core);
 if(fresh){target=core.emu_secs;return 1;}
 if(resume_s1(attempt?bak:file)){fromBackup=attempt;return 1;}
 s1_close();
 }
 return 0;
}
int s1_open(int idx,const unsigned char *data,int size,const char *save){
 return data&&s1_boot(idx,data,size,NULL,save);
}
int s1_start(int idx,const char *name){
 char path[160],save[160];
 snprintf(path,sizeof path,TROOT "%s.bin",name);
 snprintf(save,sizeof save,TROOT "%s.s1",name);
 return s1_boot(idx,NULL,0,path,save);
}
static int commit_s1(void){
 struct stat st;int exists=!stat(file,&st);
 if(exists&&fromBackup){
  // Never rotate a rejected primary over the last readable checkpoint.
  char bad[1320];snprintf(bad,sizeof bad,"%s.bad",file);
  for(int i=1;i<=100&&!stat(bad,&st);i++)snprintf(bad,sizeof bad,"%s.bad-%d",file,i);
  if(!stat(bad,&st)||rename(file,bad))return 0;
  exists=0;
 }
 if(exists){remove(bak);if(rename(file,bak))return 0;}
 if(rename(tmp,file)){if(exists)rename(bak,file);return 0;}fromBackup=0;return 1;
}
static int disk_write(void*f,const void*p,uint32_t n){return fwrite(p,1,n,(FILE*)f)!=n;}
#include "s1writer.h"
int s1_save(void){
 s1_wait();
 if(extended){
  FILE*f=fopen(tmp,"wb");if(!f)return 0;
  int ok=ex_save(disk_write,f);
  return !fclose(f)&&ok&&commit_s1();
 }
 if(core.stopped||!core.rom)return 0;
 uint8_t *buf=NULL;size_t n=0;
 if(!state_encode(&core,"TamaDS-S1-1",&buf,&n,NULL,0))return 0;
 FILE *f=fopen(tmp,"wb");if(!f){free(buf);return 0;}
 unsigned len=n;
 int ok=fwrite(&len,4,1,f)==1&&fwrite(buf,1,n,f)==n&&fwrite(ds_pages,1,2048,f)==2048;
 free(buf);
 for(int i=0;ok&&i<core.dev.rom_size/4096;i++)if(ds_pages[i])ok=fwrite(core.rom+4096*i,1,4096,f)==4096;
 if(ok)ok=fwrite(&target,1,sizeof target,f)==sizeof target;
 if(fclose(f)||!ok)return 0;
 return commit_s1();
}
int s1_tick(int buttons,int run){
 if(extended)return run?ex_tick(buttons):0;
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
 if(extended)ex_draw(pixels);else lcd_render(&core,pixels,&w,&h);
 for(int i=0;i<16384;i++){uint32_t x=pixels[i];out[i]=((x>>8)&0xf800)|((x>>5)&0x7e0)|((x>>3)&31);}
 return out;
}

int s1_frame(int ms,int buttons,uint32_t *out){
 int hz=0;
 if(!extended&&!core.rom)return 0;
 for(int i=0;i<ms;i++)hz=s1_tick(buttons,1);
 if(out){int w,h;if(extended)ex_draw(out);else lcd_render(&core,out,&w,&h);for(int i=0;i<16384;i++)out[i]|=0xff000000;}
 return hz;
}
