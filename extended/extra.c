#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "pix/pix_machine.h"
int pixpc_start(uint8_t*,int64_t,uint32_t);
void mix_stop(void),mix_draw(uint32_t*);
int mix_begin(uint8_t*,FILE*),mix_step(int),mix_save(int (*)(void*,const void*,uint32_t),void*);

static uint8_t *cart;
static int variant=-1, phase, failed, pictureValid;
static unsigned char changed[2048];
// Host audio is outside the snapshot. The Pix clock produces a fraction
// of a sample each frame. Keep those remainders in the core and buffer
// only completed 32 kHz samples for the frontend.
static int16_t pcm[4096];
static unsigned rd,queued;
int s1_pcm(int16_t *dst,int count){
 if(!dst||count<=0||count>16384||variant<7)return 0;
 int n=queued<(unsigned)count?(int)queued:count;
 for(int i=0;i<n;i++)dst[i]=pcm[(rd+i)&4095];
 rd=(rd+n)&4095;queued-=n;
 memset(dst+n,0,(count-n)*sizeof(*dst));
 return n;
}
static void collect_sound(void){
 int16_t samples[512];int n=pix_audio(samples,512);
 for(int i=0;i<n;i++){
  if(queued==4096){rd=(rd+1)&4095;queued--;}
  pcm[(rd+queued++)&4095]=samples[i]/3;
 }
}

static int read_bytes(void *f,void *data,uint32_t n){return fread(data,1,n,f)!=n;}
void ex_stop(void){
 if(variant>=0&&variant<7)mix_stop();
 rd=queued=0;free(cart);cart=NULL;variant=-1;
}
int ex_start(int id,const unsigned char *data,int size,const char *path,FILE *state){
 ex_stop();
 if(id<0||id>=9||(data&&size!=8388608))return 0;
 cart=malloc(8388608);if(!cart)return 0;
 if(data)memcpy(cart,data,8388608);
 else{
  FILE*f=fopen(path,"rb");
  int ok=f&&fread(cart,1,8388608,f)==8388608;
  if(f)fclose(f);
  if(!ok){ex_stop();return 0;}
 }
 variant=id;phase=failed=pictureValid=0;
 uint32_t tag;
 if(state&&(fread(&tag,4,1,state)!=1||tag!=0x45583100u+id))return 0;
 if(id<7)return mix_begin(cart,state);
 memset(changed,0,sizeof changed);
 if(state){
  if(read_bytes(state,changed,2048))return 0;
  for(int i=0;i<2048;i++)if(changed[i]&&read_bytes(state,cart+i*4096,4096))return 0;
 }
 if(pixpc_start(cart,0,32000)!=0)return 0;
 if(state){
  if(pix_state_load(read_bytes,state))return 0;
  // Legacy saves have no phase. One 75 Hz frame spans 13 1/3 ms.
  uint32_t p;size_t n=fread(&p,1,sizeof p,state);
  if(n==sizeof p){if(p>=1000||p%25)return 0;phase=(int)p;}
  else if(n||ferror(state))return 0;
 }
 return 1;
}
int ex_save(int (*write_bytes)(void*,const void*,uint32_t),void*f){
 if(failed||!cart)return 0;
 uint32_t tag=0x45583100u+variant;
 if(write_bytes(f,&tag,4))return 0;
 if(variant<7)return mix_save(write_bytes,f);
 for(int i=pix_flash_dirty(0);i>=0&&i<2048;i=pix_flash_dirty(i+1))changed[i]=1;
 if(write_bytes(f,changed,2048))return 0;
 for(int i=0;i<2048;i++)if(changed[i]&&write_bytes(f,cart+i*4096,4096))return 0;
 uint32_t p=(uint32_t)phase;
 return pix_state_save(write_bytes,f)==0&&!write_bytes(f,&p,sizeof p);
}
int ex_tick(int buttons){
 if(variant<7)return mix_step(buttons);
 pix_buttons((buttons&5)==5?PIX_SHUTTER:buttons);
 phase+=75;
 if(phase>=1000){
  phase-=1000;
  if(!failed&&pix_frame()!=0)failed=1;
  collect_sound();
 }
 return 0;
}
void ex_draw(uint32_t*out){
 if(variant<7){mix_draw(out);return;}
 static uint16_t px[16384];
 if(!pictureValid||!pix_picture_same()){pix_picture565(px);pictureValid=1;}
 for(int i=0;i<16384;i++){unsigned v=px[i];out[i]=0xff000000u|((v&0xf800)<<8)|((v&0x7e0)<<5)|((v&31)<<3);}
}
