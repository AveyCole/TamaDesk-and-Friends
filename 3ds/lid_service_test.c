/* Host-side service doubles. Run from a scratch directory containing start.rgb.
   No connection to a 3DS required. */
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "../v3cpu.c"
#include "../v3segments.h"
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;
typedef int APT_HookType,Result;
typedef struct{int px,py;}touchPosition;
#define BASE "./"
enum{APTHOOK_ONSUSPEND,APTHOOK_ONSLEEP,APTHOOK_ONWAKEUP,APTHOOK_ONRESTORE,
 KEY_B=16,KEY_A=32,KEY_TOUCH=64,KEY_UP=128,KEY_DOWN=256,KEY_LEFT=512,KEY_RIGHT=1024,KEY_START=2048};
static int current,ready=1,paused,ir_mode,paired,saveok=1,resetCount,saveCount,lights=1,allow=1,ledCount;
static int hinge=1,battery=5,result;
static u64 fakeNow=123400,failed_until;
static u32 buf[64];
#define R_SUCCEEDED(n) ((n)>=0)
#define R_FAILED(n) ((n)<0)
#define ptmuInit() 0
#define gspLcdInit() 0
#define ptmSysmInit() 0
#define gspLcdExit() ((void)0)
#define ptmuExit() ((void)0)
#define ptmSysmExit() ((void)0)
#define osGetKernelVersion() 3
#define SYSTEM_VERSION(a,b,c) 2
#define getThreadCommandBuffer() buf
#define IPC_MakeHeader(x,y,z) (((x)<<16)|((y)<<6)|(z))
static int mockLED(void){assert(buf[0]==0x08010640&&buf[1]==0xff0020);ledCount++;buf[1]=0;return 0;}
#define svcSendSyncRequest(h) mockLED()
#define osGetTime() fakeNow
#define GSPLCD_PowerOnBacklight(x) (lights=1,0)
#define GSPLCD_PowerOffBacklight(x) (lights=0,0)
#define GSPLCD_PowerOnAllBacklights() (lights=1)
#define aptSetSleepAllowed(x) (allow=(x))
#define PTMU_GetBatteryLevel(x) (*(x)=battery,0)
#define PTMU_GetAdapterState(x) (*(x)=false,0)
#define PTMU_GetShellState(x) (*(x)=hinge,result)
#define nstop() (paired=0)
#define audio_reset() (resetCount++)
#define save_game() (saveCount++)
#define off() ((void)0)
#include "lid.inc"
static u16 lower[320*240],menus[3][320*240];
static int at,stable_ms,skip;
static const int script[]={KEY_A,KEY_DOWN,KEY_A,KEY_DOWN,KEY_A,KEY_DOWN,KEY_DOWN,KEY_DOWN,KEY_DOWN,KEY_DOWN,KEY_B};
static void rect(u16 *fb,int x,int y,int w,int h,int color){
 assert(x>=0&&x+w<=320&&y>=0&&y+h<=240);
 for(int i=x;i<x+w;i++)for(int j=y;j<y+h;j++)fb[i*240+239-j]=color;
}
static void show(void){
 if(at==1||at==8){char path[20];sprintf(path,"lid%d.raw",at);FILE*f=fopen(path,"wb");assert(f);fwrite(lower,1,sizeof lower,f);fclose(f);}
}
#define aptMainLoop() 1
#define next_frame() ((void)0)
#define game_frame() ((void)0)
#define present_frame() show()
#define gspWaitForVBlank() ((void)0)
#define hidScanInput() ((void)0)
#define hidKeysDown() (at<(int)(sizeof script/sizeof script[0]) ? script[at++] : skip)
#define hidKeysHeld() 0
#define hidTouchRead(x) ((void)0)
#define sample_lcd() ((void)0)
#define LID_HOST_TEST
#include "../nearui.h"
#include "lid_menu.inc"
int main(int argc,char**argv){
 static uint8_t rom[524288],a[8192],ref[8192];
 assert(argc==2);FILE *rf=fopen(argv[1],"rb");
 assert(rf&&fread(rom,1,sizeof rom,rf)==sizeof rom);fclose(rf);
 v3_init(rom,sizeof rom);
 FILE *f=fopen("start.rgb","rb");assert(f&&fread(menus,1,sizeof menus,f)==sizeof menus);fclose(f);
 lid_init();lid=(LidSettings){LID_SLEEP,63};
 lid_menu();assert(lid.mode==LID_POCKET&&ledCount==1&&lid.enabled==62);
 lid.mode=0;lid_init();assert(lid.mode==LID_POCKET&&lid.enabled==62);
 pulse(CALL_PINK,0);assert(ledCount==1);
 pulse(CALL_FOOD,0);assert(ledCount==2);
 current=1;lid_arm();assert(!lidPlay&&allow);pulse(CALL_FOOD,0);assert(ledCount==2);
 current=0;lid_arm();assert(lidPlay&&pocketArmed&&!allow);
 hinge=0;ir_mode=paired=1;lid_poll(fakeNow);
 assert(dark&&!lights&&!ir_mode&&!paired&&saveCount==1&&resetInput);
 hinge=1;fakeNow+=200;lid_poll(fakeNow);assert(!dark&&lights);
 hinge=0;fakeNow+=200;lid_poll(fakeNow);assert(dark);
 battery=2;fakeNow+=16000;lid_poll(fakeNow);assert(pocketFault&&lights&&allow&&!pocketArmed);
 lid_hook(APTHOOK_ONSLEEP,0);fakeNow+=9000;lid_hook(APTHOOK_ONWAKEUP,0);
 assert(remaining==9000);remaining=0;
 lid.mode=LID_PAUSE;lid_hook(APTHOOK_ONSLEEP,0);fakeNow+=1000;lid_hook(APTHOOK_ONWAKEUP,0);assert(!remaining);
 lid.mode=LID_SLEEP;lid_hook(APTHOOK_ONSLEEP,0);fakeNow+=5000;lid_hook(APTHOOK_ONWAKEUP,0);
 assert(remaining==5000);lid_hook(APTHOOK_ONWAKEUP,0);assert(remaining==5000);
 v3_state_save(a);run_unattended(5000);v3_state_save(ref);
 assert(v3_state_load(a,v3_state_size()));
 assert(catch_up()&&!remaining);v3_state_save(a);
 assert(!memcmp(a,ref,v3_state_size()));
 care_update(fakeNow);skip=KEY_B;remaining=3600000;assert(catch_up()&&!remaining);
 v3_state_save(a);assert(!memcmp(a,ref,v3_state_size()));
 lid.mode=LID_POCKET;battery=5;lid_arm();result=-1;lid_poll(fakeNow);assert(pocketFault&&lights&&allow);
 lid_exit();puts("PASS menu, saved options, mute lights, model isolation, backlights, failed sensor, low battery, sleep and pause");
}
