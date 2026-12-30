/* Connection V3 EN only. Addresses are CPU addresses, not indices into the save.
   Reproduced with normal button input in lid_test.c. No edits to game memory. */
#pragma once
#include <stdint.h>
enum { LID_SLEEP, LID_POCKET, LID_PAUSE };
enum { CALL_PINK, CALL_FOOD, CALL_SICK, CALL_GROW, CALL_CHAT, CALL_LINK, CALL_COUNT };
typedef struct { uint8_t mode, enabled; } LidSettings;
typedef struct { int kind, stage, born; } V3Signals;
typedef struct {
 V3Signals last;
 uint8_t initialized;
 uint64_t remind;
} V3Watch;
static V3Signals read_signals(void){
 int mode;
 const uint8_t *v=v3_vram(&mode), *r=v3_ram();
 int dead=r[0x6c-0x40]&2;
 // $7f briefly changes from 1 to 3 during normal play, even with the
 // same pet and stage. It gates the call icon, not the pet's lifetime.
 int born=(r[0x6f-0x40]&4) && r[0xcf-0x40] && !dead;
 int callScreen=r[0x7f-0x40]==1;
 int kind=-1;
 if(born && callScreen && mode==1 && segment_active(v,mode,9)){
  if(r[0x6c-0x40]&1)kind=CALL_SICK;
  else if((r[0xc8-0x40]&4)&&!r[0xa2-0x40])kind=CALL_FOOD;
  else kind=CALL_PINK;
 }
 return (V3Signals){kind,r[0x98-0x40],born};
}
static int signal_event(V3Watch *watch,V3Signals now,uint64_t ms){
 V3Signals old=watch->last;
 int grown=watch->initialized&&now.born&&(!old.born||now.stage!=old.stage);
 int changed=!watch->initialized||now.kind!=old.kind;
 watch->initialized=1;watch->last=now;
 if(grown){watch->remind=ms+4000;return CALL_GROW;}
 if(now.kind>=0&&(changed||ms>=watch->remind)){
  watch->remind=ms+60000;return now.kind;
 }
 return -1;
}
static uint64_t sleep_gap(uint64_t start,uint64_t now){
 return start&&now>start ? now-start : 0;
}
static void run_unattended(unsigned ms){
 uint8_t discard[64];
 v3_set_keys(0);
 v3_run((uint64_t)ms*512000);
 v3_ir_tx(discard,64);
}
/* 32 samples per channel. Two soft pulses over two seconds. The hardware
   stops after the black final sample, even if the app is suspended. */
static void led_samples(uint8_t out[100],unsigned kind){
 static const uint8_t colors[CALL_COUNT][3]={
  {224,35,110},{236,80,0},{224,0,0},{12,198,42},{12,70,220},{123,20,204}
 };
 out[0]=32;out[1]=0;out[2]=255;out[3]=0;
 for(int i=0;i<32;i++){
  int n=i%16;if(n>7)n=15-n;
  for(int j=0;j<3;j++)out[4+j*32+i]=kind<CALL_COUNT?colors[kind][j]*n/7:0;
 }
}
