#include "tamalib.h"
#include <string.h>
#ifdef _WIN32
#define API __declspec(dllexport)
#else
#define API
#endif
extern int cpu_kmask_fix,thw_iconseg,thw_direct;
static u12_t program[8192];
static struct {u32_t magic,vt,goal,freq,on;u8_t lcd[520];} hw;
static void *alloc_cb(u32_t n){return 0;}
static void free_cb(void *p){}
static void nop(void){}
static bool_t no_log(log_level_t l){return 0;}
static void logger(log_level_t l,char *fmt,...){}
static void wait_cb(timestamp_t ts){if((int)(ts-hw.vt)>0)hw.vt=ts;}
static timestamp_t now(void){return hw.vt;}
static void dot(u8_t x,u8_t y,bool_t b){if(x<32&&y<16)hw.lcd[32*y+x]=b;}
static void icon(u8_t i,bool_t b){if(i<8)hw.lcd[512+i]=b;}
static void sound(u32_t f){hw.freq=f;}
static void playing(bool_t b){hw.on=b;}
static int handler(void){return 0;}
static hal_t callbacks={alloc_cb,free_cb,nop,no_log,logger,wait_cb,now,nop,dot,icon,sound,playing,handler};
static int save_size;
API int classic_boot(const unsigned char *rom,int len,int model){
 if(len!=12288&&len!=16384)return 0;
 memset(&hw,0,sizeof hw);memset(program,0,sizeof program);
 hw.magic=0x50430000+model;
 for(int i=0;i<len/2;i++)program[i]=((rom[2*i]&15)<<8)|rom[2*i+1];
 tamalib_register_hal(&callbacks);cpu_kmask_fix=1;thw_iconseg=model>=6&&model<=8;thw_direct=model==9;
 tamalib_init(program,0,1000000);
 static u8_t fresh[8192];static int init;if(init)cpu_v1_load(fresh);else{cpu_v1_save(fresh);init=1;}save_size=sizeof hw+cpu_v1_save(fresh);return save_size;
}
API int classic_tick(int ms,int mask,unsigned char *out){
 if(thw_direct)for(int i=0;i<4;i++)cpu_set_input_pin((pin_t)(PIN_K10+i),mask&(16<<i)?PIN_STATE_LOW:PIN_STATE_HIGH);
 for(int i=0;i<4;i++)thw_set_button((button_t)i,(btn_state_t)((mask>>i)&1));
 hw.goal+=1000*ms;
 int stalls=0;
 while((int)(hw.goal-hw.vt)>0){u32_t prev=hw.vt;tamalib_step();if(hw.vt!=prev)stalls=0;else if(++stalls>8){hw.vt+=31;stalls=0;}}
 memcpy(out,hw.lcd,520);return hw.on?hw.freq/10:0;
}
API int classic_state(u8_t *buf,int len,int load){
 if(len!=save_size)return 0;
 if(load){if(memcmp(buf,&hw.magic,4))return 0;memcpy(&hw,buf,sizeof hw);cpu_v1_load(buf+sizeof hw);}
 else {memcpy(buf,&hw,sizeof hw);cpu_v1_save(buf+sizeof hw);}return 1;}

