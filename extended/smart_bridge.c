/* Tamagotchi Smart. Run from a private copy of a known 16 MiB firmware.
 * Only sectors programmed by the toy are stored alongside the state. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
enum { SMART_BYTES=16777216, SECTOR=4096, PAGES=SMART_BYTES/SECTOR };
static uint8_t changed[PAGES];
#define FL_RD(w) flash[(w)]
#define FL_WR(w,v) do { unsigned idx_=(w); if(idx_<SMART_BYTES/2){changed[idx_/(SECTOR/2)]=1;flash[idx_]=(v);} } while(0)
#include "smart/smart_lib.c"

static unsigned variant;
static uint64_t deadline;
static uint16_t visible[128*128];

EXPORT int watch_open(const uint8_t *src,int size,int id){
 if(!src||size!=SMART_BYTES||(id!=53&&id!=54)||memcmp(src,"GP-SPIF-HEADER--",16))return 0;
 if(!flash)flash=malloc(SMART_BYTES);
 if(!cd)cd=calloc(1,sizeof *cd);
 if(!aring)aring=malloc(AUDIO_RING*sizeof *aring);
 if(!flash||!cd||!aring)return 0;
 memcpy(flash,src,size);flash_words=size/2;
 memset(changed,0,sizeof changed);
 memset(visible,0,sizeof visible);
 memset(cd,0,sizeof *cd);
 #define RESET_PART(p,n) memset(p,0,n);
 SM_STATE_PARTS(RESET_PART)
 #undef RESET_PART
 sbus_reg[1]=1;
 aw=ar=0;adc_next=adc_period=0;
 lcd_rd_on=lcd_rd_phase=lcd_rd_pos=0;
 memset(lcd_gram,0,sizeof lcd_gram);
 snap_want=snap_ready=0;
 deadline=0;variant=id;
 sm_set_audio_rate(32000);
 if(sm_boot(48000000))return 0;
 // The upstream shortcuts target addresses from the English 1.4 firmware.
 // Different routines occupy those addresses in the Japanese edition.
 if(id==54){
  LC.hook=NULL;
  memset(LC.hookmask,0,sizeof LC.hookmask);
  memset(LC.hookhi,0,sizeof LC.hookhi);
 }
 sm_frame_snap_request();
 return 1;
}
EXPORT int watch_step(int ms,int mask,uint16_t *display,int16_t *audio){
 if(!variant||ms<0||ms>64)return -1;
 int n=0;
 if(ms){
  sm_input(mask&31);sm_shake(!!(mask&32));
  deadline+=(uint64_t)ms*48000u;
  sm_run(deadline);
  int16_t scratch[2048];
  n=sm_audio_pop(audio?audio:scratch,2048);
  if(sm_frame_snap_ready()){
   sm_picture565_snap(visible);sm_frame_snap_request();
  }
 }
 if(display)memcpy(display,visible,sizeof visible);
 return n;
}
static uint32_t check_bytes(const uint8_t *p,int n){
 uint32_t v=2166136261u;
 while(n-->0)v=(v^*p++)*16777619u;
 return v;
}
#define EXTRAS(X) X(deadline) X(visible) X(lcd_gram) X(lcd_rd_on) X(lcd_rd_phase) X(lcd_rd_pos) X(adc_next)
#define SIZE_OF(v) +sizeof(v)
static int base_size(void){return 8+sm_state_size()+PAGES EXTRAS(SIZE_OF);}
EXPORT int watch_size(void){
 int n=base_size();
 for(int i=0;i<PAGES;i++)if(changed[i])n+=SECTOR;
 return n;
}
// Restore only immediately after watch_open has supplied the original flash.
EXPORT int watch_state(uint8_t *data,int size,int load){
 if(!variant||!data||size<base_size()||size>base_size()+SMART_BYTES)return 0;
 uint32_t version=0x534D0100u+variant,hash;
 uint8_t *p=data+8+sm_state_size();
 if(load){
  memcpy(&hash,data+4,4);
  if(memcmp(data,&version,4)||hash!=check_bytes(data+8,size-8))return 0;
  int n=base_size();
  const uint8_t *map=data+base_size()-PAGES;
  for(int i=0;i<PAGES;i++){
   if(map[i]>1)return 0;
   if(map[i])n+=SECTOR;
  }
  if(n!=size||sm_state_load(data+8,sm_state_size()))return 0;
  #define LOAD_EXTRA(v) memcpy(&v,p,sizeof(v));p+=sizeof(v);
  EXTRAS(LOAD_EXTRA)
  memcpy(changed,p,PAGES);p+=PAGES;
  for(int i=0;i<PAGES;i++)if(changed[i]){
   memcpy((uint8_t*)flash+i*SECTOR,p,SECTOR);p+=SECTOR;
  }
  return 1;
 }
 if(size!=watch_size())return 0;
 memcpy(data,&version,4);
 sm_state_save(data+8);
 #define STORE_EXTRA(v) memcpy(p,&v,sizeof(v));p+=sizeof(v);
 EXTRAS(STORE_EXTRA)
 memcpy(p,changed,PAGES);p+=PAGES;
 for(int i=0;i<PAGES;i++)if(changed[i]){
  memcpy(p,(uint8_t*)flash+i*SECTOR,SECTOR);p+=SECTOR;
 }
 hash=check_bytes(data+8,size-8);memcpy(data+4,&hash,4);
 return 1;
}
