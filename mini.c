/* Tamagotchi Mini 2017. Experimental timing from the ROM's IRQ handler.
 * This model has a separate program and data window, 16x16 LCD and no
 * external EEPROM. Reuse the 6502 instruction handlers, with different I/O. */
#include <stdint.h>
#include <string.h>
#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif
static int A,X,Y,SP,PC,NF,VF,BF,DF,IF,ZF,CF;
#include "mini_alu.inc"
static uint8_t cart[98304];
typedef struct {
 uint8_t m[2048];
 uint32_t keys,frame,timer,phase,halted;
 int32_t budget;
} Core;
static Core cpu;
static inline int RD(int a){
 a&=65535;
 if(a>=2048)return cart[a];
 if(a==4)return cpu.keys;
 if(a==0x24)return 0; // Battery sense input stays low on a good battery.
 if(a==13)return cpu.timer;
 return cpu.m[a];
}
static inline void WR(int a,int v){
 a&=65535;
 if(a>=2048)return;
 if(a==24)cpu.timer&=~v;
 else if(a==9)cpu.halted=1;
 else cpu.m[a]=v;
}
static void irq_enter(void){
 WR(256+SP,PC>>8);SP=(SP-1)&255;
 WR(256+SP,PC);SP=(SP-1)&255;
 WR(256+SP,get_ps());SP=(SP-1)&255;
 IF=1;PC=cart[0x7ffe]|(cart[0x7fff]<<8);
}
#include "v3ops.inc"
static void reset(void){
 SP=255;IF=1;PC=cart[0x7ffc]|(cart[0x7ffd]<<8);
}
EXPORT int mini_open(const uint8_t *d,int n){
 if(n!=sizeof cart||!d)return 0;
 memcpy(cart,d,n);memset(&cpu,0,sizeof cpu);
 A=X=Y=0;set_ps(0);reset();return 4*9+sizeof cpu;
}
#ifdef MINI_DIAGNOSTICS
EXPORT uint8_t *mini_ram(void){return cpu.m;}
EXPORT int mini_pc(void){return PC;}
#endif
EXPORT int mini_state(uint8_t *buf,int n,int load){
 uint32_t header[]={0x4d4e4901u,0,A,X,Y,SP,PC,get_ps(),sizeof cpu};
 if(!buf||n!=sizeof header+sizeof cpu)return 0;
 if(!load){memcpy(buf,header,sizeof header);memcpy(buf+sizeof header,&cpu,sizeof cpu);}
 uint32_t hash=2166136261u;
 for(int i=8;i<n;i++)hash=(hash^buf[i])*16777619u;
 if(!load){memcpy(buf+4,&hash,4);return 1;}
 memcpy(header,buf,sizeof header);
 if(header[0]!=0x4d4e4901u||header[1]!=hash||header[8]!=sizeof cpu||header[6]>65535)return 0;
 for(int i=2;i<=7;i++)if(i!=6&&header[i]>255)return 0;
 Core restored;memcpy(&restored,buf+sizeof header,sizeof restored);
 if(restored.budget>0||restored.budget < -32||restored.frame>=16000||restored.phase>=32000)return 0;
 cpu=restored;A=header[2];X=header[3];Y=header[4];SP=header[5];PC=header[6];set_ps(header[7]);
 return 1;
}
EXPORT void mini_step(int ms,int keys,uint8_t *out,int16_t *samples){
 if(ms<0||ms>64)return;
 if(cpu.halted&&(keys!=cpu.keys)){cpu.halted=0;cpu.m[8]=1;reset();}
 cpu.keys=keys&7;
 for(int i=0;i<ms*32;i++){
  // The slow IRQ advances the time every 120 ticks per minute. The
  // fast IRQ drives melodies, button debounce and animation counters.
  if(++cpu.frame%250==0)cpu.timer|=4;
  if(cpu.frame>=16000){cpu.timer|=8;cpu.frame=0;if(cpu.halted){cpu.halted=0;cpu.m[8]=2;reset();}}
  cpu.budget+=32; // Assumed 1.024 MHz. Wall time comes from the timer, not this estimate.
  while(cpu.budget>0&&!cpu.halted){
   if(!IF&&(cpu.timer&cpu.m[13])){irq_enter();cpu.budget-=7;}
   int op=RD(PC);PC=(PC+1)&65535;
   cpu.budget-=v3_op[op]();
  }
  if(cpu.halted)cpu.budget=0;
  int div=256-cpu.m[18];
  int hz=(cpu.m[27]&128)&&cpu.m[17]?16384/div:0;
  cpu.phase=hz?(cpu.phase+hz)%32000:0;
  if(samples)samples[i]=hz?(cpu.phase<16000?4600:-4600):0;
 }
 if(out)for(int y=0;y<16;y++)for(int x=0;x<16;x++)
  out[y*16+x]=(cpu.m[0x300+8*(15-y)+x/8]>>(x&7))&1;
}
