#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include <string.h>
#include <sys/stat.h>
#include <mbedtls/sha256.h>
#include "optical.h"
static void pocket_pulse(int32_t ticks);
#define POCKET_IR 1
#include "../v3cpu.c"
#include "../v3lcd.inc"
#include "../v3segments.h"
#define BASE "sdmc:/3ds/PocketV3/"
#define LCD 0xCE93
#define DARK 0x1926
#define AQUA 0x667A
static u8 rom[524288],state[8192];
static struct{u8 y,w,keys[6];u16 rgb[240][196];} skin;
static int face=1,paused,muted,ready,saveok,loaded;

static int ir_mode,ir_ok,tx_ok,active_low;
static u32 *shm;
static Result ir_error;
static Optical rx;
static u32 reads,changes,previous,late,packets,pulses,last_active,tx_count,rx_dropped,cal_us;
static u64 due,last_tx;
static unsigned trace[4096],ntrace;
static bool sending;
static uint32_t micro(u64 ticks){return (uint32_t)(ticks*1000ULL/(SYSCLOCK_ARM11/1000));}
static inline u64 period(int us){return ((u64)us*SYSCLOCK_ARM11)/1000000;}
static void off(void){if(ir_ok)IRU_SetIRLEDState(0);sending=false;}
static void dump(void){
 FILE*f=fopen(BASE "ir.csv","w");if(!f)return;
 fprintf(f,"# ir=%08lx reads=%lu edges=%lu headers=%u decoded=%u errors=%u tx_bytes=%lu dropped=%lu pulses=%lu late=%lu calibration_us=%lu\nindex,us,level\n",(unsigned long)ir_error,reads,changes,rx.headers,rx.count,rx.errors,tx_count,rx_dropped,pulses,late,cal_us);
 for(unsigned i=0;i<ntrace;i++)fprintf(f,"%u,%u,%u\n",i,trace[i]>>1,trace[i]&1);
 fclose(f);
}
static int ir_start(void){
 if(ir_ok)return 1;
 if(!shm)shm=memalign(0x1000,0x1000);
 if(!shm){ir_error=-1;return 0;}
 ir_error=iruInit(shm,0x1000);if(R_FAILED(ir_error))return 0;
 ir_ok=1;off();ir_error=IRU_GetIRLEDRecvState(&previous);
 if(R_FAILED(ir_error)){iruExit();ir_ok=0;return 0;}
 previous&=1;active_low=previous;return 1;
}
static void calibrate(void){
 if(!ir_start())return;
 off();int good=0;u64 total=0;
 for(int i=0;i<96;i++){
 u64 start=svcGetSystemTick();
 Result a=IRU_SetIRLEDState(1),b=IRU_SetIRLEDState(0);
 u64 dt=svcGetSystemTick()-start;total+=dt;
 if(R_FAILED(a)||R_FAILED(b)){ir_error=R_FAILED(a)?a:b;break;}
 if(dt<period(24))good++;
 while(svcGetSystemTick()-start<period(52)){}
 }
 off();cal_us=micro(total)/96;tx_ok=(good>=92);ir_mode=1;
}
// Use the ROM's actual port-C pulse intervals. No UART packet framing.
static void pocket_pulse(int32_t ticks){
 if(ir_mode!=2||!tx_ok)return;
 u64 now=svcGetSystemTick();
 if(!sending||ticks>512*4000){due=now;packets++;sending=true;}
 else due+=((u64)ticks*SYSCLOCK_ARM11)/512000000ULL;
 if(now>due+period(18)){late++;due=now;if(late>16){off();tx_ok=0;ir_mode=1;return;}}
 if(due>now+period(4100)){due=now;late++;}
 while(svcGetSystemTick()<due){}
 Result a=IRU_SetIRLEDState(1);
 while(svcGetSystemTick()<due+period(12)){}
 Result b=IRU_SetIRLEDState(0);last_tx=svcGetSystemTick();pulses++;
 if(R_FAILED(a)||R_FAILED(b)){ir_error=R_FAILED(a)?a:b;off();tx_ok=0;ir_mode=1;}
}
static void poll_ir(void){
 if(!ir_mode)return;
 u64 now=svcGetSystemTick();
 if(sending){if(now-last_tx<period(4200))return;sending=false;}
 u32 level=0;Result r=IRU_GetIRLEDRecvState(&level);
 if(R_FAILED(r)){ir_error=r;ir_mode=0;off();return;}
 level&=1;reads++;u32 t=micro(now);
 if(level!=previous){changes++;previous=level;if(ntrace<4096)trace[ntrace++]=(t<<1)|level;}
 if((int)level!=active_low)last_active=t;
 int value=sample(&rx,t,(int)level!=active_low);
 if(value>=0&&ir_mode!=0){u8 byte=value;if(S.ir_rxn<64)v3_ir_rx(&byte,1);else rx_dropped++;}
}
static void select_skin(int n){
 char path[48];face=(n+39)%39;snprintf(path,sizeof path,"romfs:/%d.bin",face);
 FILE*f=fopen(path,"rb");loaded=f&&fread(&skin,1,sizeof skin,f)==sizeof skin;if(f)fclose(f);
}
static int current;int save_color(void);
static void save_game(void){
 if(!ready)return;
 if(current){saveok=save_color();return;}
 v3_state_save(state);u32 n=v3_state_size();saveok=0;
 FILE*f=fopen(BASE "state.tmp","wb");if(!f)return;
 size_t count=fwrite(state,1,n,f);int err=fclose(f);if(count!=n||err)return;
 FILE *prev=fopen(BASE "state.bin","rb");if(prev){fclose(prev);remove(BASE "state.bak");if(rename(BASE "state.bin",BASE "state.bak"))return;}
 saveok=!rename(BASE "state.tmp",BASE "state.bin");

}
static int restore(const char*file){
 FILE*f=fopen(file,"rb");if(!f)return 0;int n=fread(state,1,sizeof state,f);fclose(f);
 return n==v3_state_size()&&v3_state_load(state,n);
}
static int boot(void){
 static const unsigned char expected[32]={0x7f,0x4d,0xa8,0xdc,0x89,0xd3,0x84,0x3b,0x42,0xb3,0xba,0x73,0xb9,0x31,0x19,0x89,0x33,0x27,0x06,0x97,0x8a,0xf5,0x36,0x7b,0x5e,0xf0,0x41,0xc3,0x65,0xa1,0x90,0x2f};
 mkdir("sdmc:/3ds",0777);mkdir(BASE,0777);
 FILE*f=fopen(BASE "ConnectionV3EN.bin","rb");if(!f)return 0;
 int ok=fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF;fclose(f);u8 hash[32];
 if(!ok||mbedtls_sha256(rom,sizeof rom,hash,0)||memcmp(expected,hash,32))return 0;
 v3_init(rom,sizeof rom);if(v3_state_size()>sizeof state)return 0;
 if(!restore(BASE "state.bin"))restore(BASE "state.bak");

 return 1;
}
static void rect(u16*fb,int x,int y,int w,int h,u16 color){
 for(int i=x;i<x+w;i++)for(int j=y;j<y+h;j++)fb[i*240+239-j]=color;
}
static u16*lower;
static int held;
#include "ui.inc"
static int start_menu(int,int*,int);
static void import_screen(int force);
#include "picker.inc"
static struct LcdFrame {int mode;u8 bits[V3_DPRAM];} prev_lcd,complete;
static unsigned stable_ms;
static void sample_lcd(void){
 int mode;const u8 *v=v3_vram(&mode);
 if(mode!=prev_lcd.mode||memcmp(prev_lcd.bits,v,V3_DPRAM)){
  prev_lcd.mode=mode;memcpy(prev_lcd.bits,v,V3_DPRAM);stable_ms=0;
 }else if(stable_ms<3&&++stable_ms==3)complete=prev_lcd;
}
static void draw(void){
 int mode=complete.mode;const u8*v=complete.bits;

 if(loaded){for(int i=0;i<196;i++)for(int j=0;j<240;j++)lower[(62+i)*240+239-j]=skin.rgb[j][i];}
 int y=loaded?skin.y:130,w=loaded?skin.w:110;
 rect(lower,160-w/2,y-w/2,w,w,LCD);rect(top,80,0,240,240,LCD);
 for(int i=0;i<960;i++){
 int k=V3_LCD[i/32][i%32],a=i%32,b=i/32;
 if(mode==2||(mode==1&&(v[k>>3]>>(k&7)&1))){ int x0=a*200/32,y0=b*188/30,x1=a*86/32,y1=b*80/30;
 rect(top,100+x0,26+y0,(a+1)*200/32-x0,(b+1)*188/30-y0,DARK);
 rect(lower,117+x1,y-40+y1,(a+1)*86/32-x1,(b+1)*80/30-y1,DARK);}
 }
 for(int i=0;i<10;i++){
 int on=segment_active(v,mode,i);
 for(int j=0;j<24;j++)for(int x=0;x<30;x++)
  top[(89+i%5*48+x)*240+239-((i<5?1:215)+j)]=v3_ink(mark30[i][j*30+x],on);
 for(int j=0;j<12;j++)for(int x=0;x<15;x++)
  lower[(153+(i%5-2)*21+x)*240+239-(y+(i<5?-53:41)+j)]=v3_ink(mark15[i][j*15+x],on);
 }
 if(loaded)for(int i=0;i<3;i++)if(held&(1<<i))rect(lower,skin.keys[i*2]+59,skin.keys[2*i+1]-3,7,7,AQUA);
}
static ndspWaveBuf waves[5];static s16 *pcm;static int slot,idx,phase;
#include "audio.inc"
static int paired;
static void nstop(void);
#include "lid.inc"
#include "start.inc"
#include "import_ui.inc"
int main(void){
 gfxInitDefault();romfsInit();osSetSpeedupEnable(true);
 gfxSetScreenFormat(GFX_TOP,GSP_RGB565_OES);gfxSetScreenFormat(GFX_BOTTOM,GSP_RGB565_OES);
 gfxSetDoubleBuffering(GFX_TOP,true);gfxSetDoubleBuffering(GFX_BOTTOM,true);
 if(!load_ui()||!load_start()){romfsExit();gfxExit();return 1;}
 mkdir("sdmc:/3ds",0777);mkdir(BASE,0777);mkdir("sdmc:/TamaROMs",0777);
 import_screen(0);
 
 FILE*asset=fopen("romfs:/picker.rgb","rb");
 if(!asset){romfsExit();gfxExit();return 1;}fread(tiles,1,sizeof tiles,asset);fclose(asset);
 lid_init();aptHookCookie cookie;aptHook(&cookie,lid_hook,NULL);
 int dsp=R_SUCCEEDED(ndspInit());if(dsp){pcm=linearAlloc(2560);ndspChnSetRate(0,16000);ndspChnSetFormat(0,NDSP_FORMAT_MONO_PCM16);float mix[12]={1,1};ndspChnSetMix(0,mix);}
 for(;;){
 if(pick_model()<0)break;
 restore_shell();
 stable_ms=0;memset(&complete,0,sizeof complete);ready=1;paused=0;held=0;idx=0;saveok=0;
 watch=(V3Watch){0};remaining=sleptAt=checkLid=checkCall=0;
 pendingLight=-1;resetInput=false;lid_arm();
 int switching=0,lastTone=0;
 u64 last=osGetTime(),saved=last,frame=0,keys_at=0;int latches[3]={0};
 while(aptMainLoop()){
 u64 now=osGetTime();
 if(lidPlay){
  lid_poll(now);
  if(remaining){
   audio_reset();if(!catch_up())break;now=osGetTime();last=saved=now;
  }
 }
 if(resetInput){
  audio_reset();lastTone=held=0;memset(latches,0,sizeof latches);
  keys_at=frame=0;resetInput=false;
 }
 if(ir_mode&&!paused)poll_ir();
 if(!dark&&now!=keys_at){
 keys_at=now;hidScanInput();u32 down=hidKeysDown(),keys=hidKeysHeld();if(down&KEY_START){
  audio_reset();lastTone=0;held=0;memset(latches,0,sizeof latches);
  lidPlay=false;lid_disarm();
  int action=start_menu(0,NULL,0);
  if(action){switching=action==1;break;}
  while(aptMainLoop()){hidScanInput();if(!hidKeysHeld())break;gspWaitForVBlank();}
  lid_arm();last=osGetTime();frame=keys_at=0;continue;
 }
 held=(keys&KEY_Y?1:0)|(keys&KEY_B?2:0)|(keys&KEY_A?4:0);
 if(keys&KEY_TOUCH){touchPosition t;hidTouchRead(&t);if(!loaded||!shells){for(int i=0;i<3;i++)if(t.py>=70&&t.py<166&&t.px>=10+i*104&&t.px<102+i*104)held|=1<<i;}else for(int i=0;i<3;i++)if(abs(t.px-62-skin.keys[2*i])<16&&abs(t.py-skin.keys[2*i+1])<16)held|=1<<i;}
 for(int i=0;i<3;i++)if(held&(1<<i))latches[i]=65;
 }
 if(now<last||now-last>200)last=now;
 if(current>0&&current<16&&now-last>8)last=now-8;
 if(current>=17&&now-last>20)last=now-20;
 while(last<now){last++;int buttons=held;
 for(int i=0;i<3;i++)if(latches[i]>0){buttons|=1<<i;latches[i]--;}
 if(current){lastTone=step_color(buttons,!paused);audio(lastTone);
 if(current<16&&last<now&&osGetTime()-now>=10)break;
 continue;} if(!paused){v3_set_keys(buttons);v3_run(512000);sample_lcd();u8 out[64];if(!paired)tx_count+=v3_ir_tx(out,64);}
 audio(v3_tone_hz());}
 if(lidPlay&&!ir_mode)care_update(now);
 if(!current&&paired&&!paused&&now!=frame){static u64 lastnet;if(now-lastnet>=5){npump();lastnet=now;}}
 if(current>0&&current<16)audio_reserve(lastTone);
 bool busy=ir_mode&&(sending||(uint32_t)(micro(svcGetSystemTick())-last_active)<3500);
 if(!dark&&display_ready()&&(!busy||now-frame>500)&&now-frame>=33){static int seq=-1;static int prev=-1;
 int n=current>0&&current<16?color_seq():-1;
 if(n<0||!frame||n!=seq||held!=prev||now-frame>=250){
 next_frame();game_frame();gfxFlushBuffers();gfxSwapBuffers();frame=now;seq=n;prev=held;}}
 if(!ir_mode){if(now-saved>=(current>=17?180000:current&&current<16?90000:15000)){save_game();saved=osGetTime();last=saved;}if(!current||current>=16||osGetTime()==now)svcSleepThread(dark?8000000:1000000);}
 }
 lidPlay=false;lid_disarm();network_exit();audio_reset();off();if(ir_ok){dump();iruExit();ir_ok=0;}ir_mode=0;tx_ok=0;
 if(!switching)save_game();
 ready=0;if(current)end_color();
 if(!switching)break;
 }
 lid_exit();free(shm);aptUnhook(&cookie);
 if(dsp){ndspChnWaveBufClear(0);ndspExit();if(pcm)linearFree(pcm);}
 romfsExit();gfxExit();return 0;
}







