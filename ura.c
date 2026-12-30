/* Ura Jinsei Enjoi Tamagotchi Plus, Japanese revision.
 * This adapter has its own SPLB32 instance. It never borrows the live V3. */
#include "v3cpu.h"
#include <string.h>
#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif

static uint8_t cartridge[524288];
static uint32_t phase;

EXPORT int ura_open(const uint8_t *rom,int size){
 if(!rom||size!=sizeof cartridge)return 0;
 memcpy(cartridge,rom,sizeof cartridge);
 phase=0;v3_init(cartridge,size);
 return 12+v3_state_size();
}
EXPORT int ura_state(uint8_t *buf,int n,int load){
 if(!buf||n!=12+v3_state_size())return 0;
 uint32_t h=2166136261u;
 if(!load){
  memcpy(buf,"URA1",4);memcpy(buf+8,&phase,4);
  v3_state_save(buf+12);
 }
 for(int i=8;i<n;i++)h=(h^buf[i])*16777619u;
 if(!load){memcpy(buf+4,&h,4);return 1;}
 if(memcmp(buf,"URA1",4)||memcmp(buf+4,&h,4)||!v3_state_load(buf+12,n-12))return 0;
 memcpy(&phase,buf+8,4);
 return phase<32000;
}
static int pixel(const uint8_t *d,int row,int col){
 return (d[16*row+(col>>3)]>>(col&7))&1;
}
EXPORT void ura_step(int ms,int keys,uint8_t *dst,int16_t *samples){
 if(ms<0||ms>64)return;
 if(ms)v3_set_keys(keys&7);
 for(int i=0;i<ms*32;i++){
  v3_run((uint64_t)V3_CLOCK*V3_TICKS/32000);
  uint32_t hz=v3_tone_hz();
  if(hz&&hz<16000){
   phase=(phase+hz)%32000;
   if(samples)samples[i]=phase<16000?4600:-4600;
  }else{
   phase=0;
   if(samples)samples[i]=0;
  }
 }
 int mode;
 const uint8_t *d=v3_vram(&mode);
 // Rows 6..0 then 15..8 form the top half. The lower glass is reversed.
 // The 32 columns start at output 12 and wrap around the 64-output driver.
 for(int y=0;y<30;y++){
  int line=y<15?y:29-y;
  int row=line<7?6-line:22-line;
  for(int x=0;x<32;x++){
   int col=y<15?12+x:(75-x)%64;
   dst[32*y+x]=mode==2||(mode==1&&pixel(d,row,col));
  }
 }
 static const unsigned char icons[]={19,20,21,22,23,63,62,61,60,59};
 for(int i=0;i<10;i++)dst[960+i]=mode==2||(mode==1&&pixel(d,7,icons[i]));
}
