#include "prefix.h"
#include "mix/unity.c"
#include "mix/device.c"
#define sext mix_disasm_sext
#include "mix/disasm.c"
#undef sext
#include "mix/pn512.c"
#include "mix/nfcpeer.c"
#include <stdio.h>
static Emu m;
static double until;
// Isolated transport. This device has no attached IR or NFC peer.
uint64_t link_now_us(void){return (uint64_t)(m.emu_secs*1e6);}
void link_set_tx_byte_us(Link *l,unsigned us){}
void link_tx(Link*l,int from,uint8_t b){}
int link_rx_pending(Link*l,int core){return 0;}
int link_rx(Link*l,int core){return -1;}
void link_reset(Link*l){}
void link_close(Link*l){}
void link_ir_pc_sample(Emu*e){}
int link_auto_begin(Link*l,int port){return 0;}
int link_auto_poll(Link*l){return 0;}
int link_nfc_rx(Link*l,uint8_t *out,int max){return 0;}
void link_nfc_tx(Link*l,const uint8_t *p,int len){}

void mix_stop(void){
 for(int g=0;g<128;g++)free(m.ovl[g]);
 memset(&m,0,sizeof m);
}
static void clean(Emu *e){
 e->rom=NULL;e->tracef=NULL;e->link=NULL;e->nfc_peer=NULL;e->nfc_vpeer=NULL;
 memset(&e->auto_link_storage,0,sizeof e->auto_link_storage);
 memset(&e->dev,0,sizeof e->dev);memset(e->ovl,0,sizeof e->ovl);
 memset(e->pc_hook_name,0,sizeof e->pc_hook_name);
 e->auto_link=false;e->trace=false;
}
int mix_begin(uint8_t *rom,FILE *f){
 mix_stop();
 m.dev=*device_find("mix");m.cmu.osc3_hz=m.dev.osc3_hz;
 m.auto_touch=1;m.rom=rom;cpu_reset(&m);
 if(f){
  uint32_t n;
  if(fread(&n,4,1,f)!=1||n!=sizeof m)return 0;
  int ok=fread(&m,1,n,f)==n;clean(&m);m.dev=*device_find("mix");m.rom=rom;
  if(!ok||m.stopped||!m.l27.on)return 0;
  for(int g=0;g<128;g++)if(m.ovl_dirty[g]){
   m.ovl[g]=malloc(65536);
   if(!m.ovl[g]||fread(m.ovl[g],65536,1,f)!=1)return 0;
  }
 }
 until=m.emu_secs;return !m.stopped;
}
int mix_save(FILE *f){
 if(m.stopped)return 0;
 uint32_t n=sizeof m;
 Emu *snap=malloc(n);if(!snap)return 0;memcpy(snap,&m,n);clean(snap);
 int ok=fwrite(&n,4,1,f)==1&&fwrite(snap,1,n,f)==n;free(snap);
 for(int g=0;ok&&g<128;g++)if(m.ovl_dirty[g])ok=m.ovl[g]&&fwrite(m.ovl[g],65536,1,f)==1;
 return ok;
}
int mix_step(int mask){
 until+=0.001;periph_buttons(&m,mask);
 for(int i=0;i<120000&&m.emu_secs<until&&!m.stopped;i++){
  cpu_step(&m);
  if(m.cycles-m.last_tick>=256){periph_tick(&m,m.cycles-m.last_tick);m.last_tick=m.cycles;}
 }
 return m.tone_on?(int)m.tone_freq:0;
}
void mix_draw(uint32_t *out){int w,h;lcd_render(&m,out,&w,&h);}
