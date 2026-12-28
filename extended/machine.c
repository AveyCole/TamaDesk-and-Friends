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

// L27 keeps key handover, per-cartridge code scans and partially rendered
// rows outside Emu. Save those together, never the scratch sprite pointer.
// The scratch array is rebuilt by mix_load_sprites on each slice.
#define MIX_RUNTIME(X) X(mixh) X(l27_key_cyc) X(l27_key_row_cyc) X(l27_keys_raw) \
 X(mix_shown_begun) X(mixjob) X(mixq) X(mixd) X(mixl) X(mixk) X(mixp) X(mixs) \
 X(hle_stall) X(hle_stall_il)
#define COUNT_FIELD(name) +sizeof(name)
static const uint32_t runtime_bytes=0 MIX_RUNTIME(COUNT_FIELD);
static void reset_runtime(void){
 #define CLEAR_FIELD(name) memset(&name,0,sizeof name);
 MIX_RUNTIME(CLEAR_FIELD)
 mixl.head=mixk.head[0]=mixk.head[1]=mixk.head[2]=mixp.find=1;
 mixs.a=mixs.b=mixs.c=mixs.d=1;
}
void mix_stop(void){
 reset_runtime();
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
  if(!ok||m.stopped||!m.l27.on||m.n_pc_hook||!(m.emu_secs>=0.0&&m.emu_secs<1e12))return 0;
  for(int g=0;g<128;g++)if(m.ovl_dirty[g]){
   m.ovl[g]=malloc(65536);
   if(!m.ovl[g]||fread(m.ovl[g],65536,1,f)!=1)return 0;
  }
 }
 // Old saves ended here. Preserve the fractional scheduler target in
 // new ones: the final CPU instruction can overshoot its deadline.
 until=m.emu_secs;
 if(f){
  double t;
  size_t got=fread(&t,1,sizeof t,f);
  if(got==sizeof t){
   if(!(t>=0 && t<=m.emu_secs+1.0 && t>=m.emu_secs-1.0))return 0;
   until=t;
   uint32_t bytes;
   if(fread(&bytes,4,1,f)!=1||bytes!=runtime_bytes)return 0;
   #define READ_FIELD(name) if(fread(&name,sizeof name,1,f)!=1)return 0;
   MIX_RUNTIME(READ_FIELD)
   for(int i=0;i<3;i++)if(mixk.bit[i]>=32)return 0;
   if(mixjob.active&&(mixjob.y1>=255||mixjob.x1>=255||mixjob.y>255||mixjob.idx>65536))return 0;
  }else if(got||ferror(f))return 0;
 }
 // The native routines verify the game's code before taking over.
 // Other instructions continue through the interpreter.
 m.hle=3;
 return !m.stopped;
}
int mix_save(int (*put)(void*,const void*,uint32_t),void *f){
 if(m.stopped)return 0;
 uint32_t n=sizeof m;
 Emu *snap=malloc(n);if(!snap)return 0;memcpy(snap,&m,n);clean(snap);
 int ok=!put(f,&n,4)&&!put(f,snap,n);free(snap);
 for(int g=0;ok&&g<128;g++)if(m.ovl_dirty[g])ok=m.ovl[g]&&!put(f,m.ovl[g],65536);
 if(!ok||put(f,&until,sizeof until)||put(f,&runtime_bytes,4))return 0;
 #define SAVE_FIELD(name) if(put(f,&name,sizeof name))return 0;
 MIX_RUNTIME(SAVE_FIELD)
 return 1;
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
