#include <unistd.h>
#include <gccore.h>
#include <ogc/lwp_watchdog.h>
#include <wiiuse/wpad.h>
#include <fat.h>
#include <asndlib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include "color.c"
#include "../v3cpu.h"
#include "../v3lcd.inc"
#define ROOT "sd:/apps/PocketTama/"
#include <errno.h>
#include "models.inc"
#include "../3ds/p1icons.h"
static int scale=0,width,height,flip,silent,paused;
static u32 *fb[2];
static volatile int quit;
static void reset(u32 a,void*b){quit=1;}
static void power(void){quit=1;}
#include <errno.h>

static inline u32 yuv(unsigned r,unsigned g,unsigned b){
 int y=16+(66*r+129*g+25*b+128)/256;
 int cb=128+((-38*(int)r-74*(int)g+112*(int)b+128)>>8);
 int cr=128+((112*(int)r-94*(int)g-18*(int)b+128)>>8);
 return (y<<24)|(cb<<16)|(y<<8)|cr;
}
static u32 lut[65536];static u16 square[128*128];
#include "../v3segments.h"
#include "../3ds/v3_lid.h"
static int callBanner=1;
#include "bounds.inc"
#include "sides.inc"
static void display(u32 *dst){
 const u16 *pic;
 if(model>=68)pic=edition_screen();
 else if(((model>=17&&model<=32)||(model>=42&&model<51)))pic=s1_pic();
 else if(model==16||model>=33){
  for(int i=0;i<16384;i++)square[i]=0xce93;
  for(int i=0;i<512;i++)if(p1display[model==41?(15-i/32)*32+(i%32<16?i%32+16:31-i%32):i]){
   int off=(32+(i/32)*4)*128+(i%32)*4;
   for(int y=0;y<4;y++)for(int x=0;x<4;x++)square[off+y*128+x]=0x1926;
  }
  if(model<35||(model>=51&&model<62))for(int i=0;i<8;i++)for(int y=0;y<16;y++)for(int x=0;x<20;x++){
   const u8 *a=p1marks[i]+80*y+2*x;
   square[((i<4?8:104)+y)*128+6+(i%4)*32+x]=segment_ink((a[0]+a[1]+a[40]+a[41]+2)/4,p1display[512+i]);
  }
  pic=square;
 }else if(model)pic=tg18_picture(toy);else{
 int m;const u8*r=v3_vram(&m);
 for(int i=0;i<16384;i++)square[i]=0xce93;
 for(int i=0;i<960;i++){int k=V3_LCD[i/32][i%32];if(m==2||(m&&((r[k/8]>>(k&7))&1))){
 int off=17*128+16+(i/32)*384+i%32*3;
 for(int j=0;j<3;j++)for(int u=0;u<3;u++)square[off+j*128+u]=0x1926;}}
 for(int i=0;i<10;i++){
 int lit=segment_active(r,m,i);
 for(int row=0;row<16;row++)for(int col=0;col<20;col++)
  square[(i<5?row:112+row)*128+4+i%5*25+col]=v3_ink(mark20[i][row*20+col],lit);}
 pic=square;}
 // Full raster, overscan-safe 4:3, then the three original square sizes.


 int sw=(widths[scale]*width/640)&~3,sh=heights[scale]*height/480;
 int left=(width-sw)/4,top=(height-sh)/2;
 if(!scale){int l,r,b;bounds(tv,&l,&top,&r,&b);left=l/2;sw=r-l;sh=b-top;}
 for(int y=0;y<sh;y++){u32 *p=dst+(top+y)*width/2+left;const u16*src=pic+(128*y/sh)*128;
 for(int x=0;x<sw;x+=2){u32 a=lut[src[128*x/sw]],b=lut[src[128*(x+1)/sw]];
 p[x/2]=(a&0xff000000u)|(b&0xff00u)|((((a&0xff00ffu)+(b&0xff00ffu))>>1)&0xff00ffu);}}
}
static void picture_mode(GXRModeObj *mode){
 mode->viWidth=scale==0?704:640;
 mode->viXOrigin=(720-mode->viWidth)/2;
 VIDEO_Configure(mode);
}
static s16 tone[320] ATTRIBUTE_ALIGN(32);
static int lastHz;
int s1_pcm(int16_t*,int);
static s16 pixBlocks[3][640] ATTRIBUTE_ALIGN(32);
static int pixIndex,pixCount;
static void stopPix(void){
 if((model>=49&&model<51)||model>=68){ASND_StopVoice(1);pixIndex=pixCount=0;}
}
static void pixSound(int ms,int quiet){
 if(quiet){
  s16 discard[32];for(int i=0;i<ms;i++)(model>=68?edition_pcm:s1_pcm)(discard,32);
  stopPix();return;
 }
 // Feed complete, cache-aligned blocks to the Wii mixer.
 while(1){
  s16 *block=pixBlocks[pixIndex];
  if(ASND_TestPointer(1,block)>0)return;
  if(pixCount<640)pixCount+=(model>=68?edition_pcm:s1_pcm)(block+pixCount,640-pixCount);
  if(pixCount<640)return;
  DCFlushRange(block,1280);
  if(ASND_StatusVoice(1)==SND_UNUSED){
   if(ASND_SetVoice(1,VOICE_MONO_16BIT,32000,0,block,1280,150,150,NULL)!=SND_OK)return;
  }else if(ASND_TestVoiceBufferReady(1)!=1||ASND_AddVoice(1,block,1280)!=SND_OK)return;
  pixIndex=(pixIndex+1)%3;pixCount=0;
 }
}
static void sound(int hz){
 if(hz<=0||hz>MAX_PITCH/8)hz=0;
 if(hz==lastHz)return;
 if(!hz)ASND_StopVoice(0);
 else if(lastHz>0)ASND_ChangePitchVoice(0,8*hz);
 else ASND_SetInfiniteVoice(0,VOICE_MONO_16BIT,8*hz,0,tone,640,70,70);
 lastHz=hz;
}
#include "../3ds/rom_import.h"
static int import_progress(const ImportStats *st){
 static int last=-1;
 if(last!=st->checked){
  last=st->checked;
  printf("\x1b[4;5HWiiTama   Checking firmware    %d    \x1b[6;5HAdded %d    B to stop",last,st->added);
 }
 WPAD_ScanPads();PAD_ScanPads();
 return !quit&&!(WPAD_ButtonsDown(0)&WPAD_BUTTON_B)&&!(PAD_ButtonsDown(0)&PAD_BUTTON_B);
}
#include "../library_order.h"
#include "menu.inc"
#include "fit.inc"
#include "pointer.inc"
#include "adjust.inc"
#include "settings.inc"
#include "../nearui.h"
#include "settings_input.inc"
static int menu(GXRModeObj *mode){
 u8 found[COUNT_TAMA]={0};int first=-1;
 for(int i=0;i<COUNT_TAMA;i++)if(has_tama(library_order(i))){found[i]=1;if(first<0)first=i;}
 int cur=model>=0&&model<COUNT_TAMA&&found[library_order(model)]?library_order(model):first,dirty=1;
 while(!quit){
 if(dirty){
  if(first<0){printf("\x1b[2J\x1b[4;5HWiiTama\n\n    Put a ZIP or BIN in sd:/TamaROMs/ and restart\n    HOME to exit\n");fflush(stdout);}
  else {flip^=1;paint_menu(fb[flip],found,cur);pointer(fb[flip]);VIDEO_SetNextFramebuffer(fb[flip]);VIDEO_Flush();VIDEO_WaitVSync();}
  dirty=0;
 }
 WPAD_ScanPads();PAD_ScanPads();u32 k=WPAD_ButtonsDown(0);u16 g=PAD_ButtonsDown(0);
 if(update_aim())dirty=1;
 if((k&WPAD_BUTTON_A)&&aim.ok&&first>=0){
  int x=aim.x,y=aim.y;
  if(x>=78&&x<562&&y>=133&&y<383){
   int id=pick_row(found,cur,y);if(id>=0)return library_order(id);
   k&=~WPAD_BUTTON_A;
  }else if(y>=384&&y<442&&x>=68&&x<570){
   k&=~WPAD_BUTTON_A;
   k|=x<146?WPAD_BUTTON_UP:x<211?WPAD_BUTTON_DOWN:x<309?WPAD_BUTTON_A:x<421?WPAD_BUTTON_PLUS:WPAD_BUTTON_HOME;
  }
 }
 if((k&WPAD_BUTTON_HOME)||(g&PAD_BUTTON_START))return -1;
 if(k&WPAD_BUTTON_PLUS){
  if(calibrate(mode))return -1;
  mode->viWidth=640;mode->viXOrigin=40;VIDEO_Configure(mode);dirty=1;continue;
 }
 if(first>=0){
 if((k&WPAD_BUTTON_A)||(g&PAD_BUTTON_A))return library_order(cur);
 int d=(k&WPAD_BUTTON_DOWN)||(g&PAD_BUTTON_DOWN)?1:(k&WPAD_BUTTON_UP)||(g&PAD_BUTTON_UP)?-1:0;
 if(d){do{cur=(cur+COUNT_TAMA+d)%COUNT_TAMA;}while(!found[cur]);dirty=1;}}
 VIDEO_WaitVSync();}
 return -1;
}
static void notice(int id){
 flip^=1;draw_fit(fb[flip],(Fit){0},id);
 VIDEO_SetNextFramebuffer(fb[flip]);VIDEO_Flush();
 for(int i=0;i<120&&!quit;i++)VIDEO_WaitVSync();
}
int main(void){
 VIDEO_Init();PAD_Init();WPAD_Init();WPAD_SetDataFormat(0,WPAD_FMT_BTNS_ACC_IR);WPAD_SetVRes(0,640,480);SYS_SetResetCallback(reset);SYS_SetPowerCallback(power);
 GXRModeObj mode=*VIDEO_GetPreferredMode(NULL);mode.viWidth=640;mode.viXOrigin=40;
 width=mode.fbWidth;height=mode.xfbHeight;
 for(int i=0;i<2;i++){fb[i]=MEM_K0_TO_K1(SYS_AllocateFramebuffer(&mode));VIDEO_ClearFrameBuffer(&mode,fb[i],COLOR_BLACK);}
 console_init(fb[0],24,24,width-48,height-48,width*2);
 VIDEO_Configure(&mode);VIDEO_SetNextFramebuffer(fb[0]);VIDEO_SetBlack(false);VIDEO_Flush();VIDEO_WaitVSync();
 if(!fatInitDefault()){printf("SD card unavailable\n");sleep(3);return 0;}
 ImportStats imports;import_roms(0,&imports,import_progress);
 load_fit();read_bezel();
 for(int i=0;i<65536;i++)lut[i]=yuv((i>>11)*255/31,((i>>5)&63)*255/63,(i&31)*255/31);
 for(int i=0;i<320;i++)tone[i]=(i&4)?-6500:6500;DCFlushRange(tone,sizeof tone);ASND_Init();ASND_Pause(0);
 int pointplay=0;
 while(!quit){
  mode.viWidth=640;mode.viXOrigin=40;VIDEO_Configure(&mode);
  model=menu(&mode);if(model<0||quit)break;
  while(!quit){WPAD_ScanPads();PAD_ScanPads();
   if(!(WPAD_ButtonsHeld(0)&WPAD_BUTTON_A)&&!(PAD_ButtonsHeld(0)&PAD_BUTTON_A))break;
   VIDEO_WaitVSync();}
  if(quit)break;
  if(!begin_tama()){notice(4);continue;}
  V3Watch calls={0};int kind=-1;u64 bannerUntil=0;
  int switching=0,hz=0;paused=0;
 picture_mode(&mode);int clear=2;u64 last=ticks_to_millisecs(gettime()),saved=last;int pulse[3]={0},pressed=2;
 while(!quit){
 WPAD_ScanPads();PAD_ScanPads();u32 k=WPAD_ButtonsHeld(0),key=WPAD_ButtonsDown(0);u16 pad=PAD_ButtonsHeld(0);
 if((key&WPAD_BUTTON_HOME)||(pad&PAD_BUTTON_START))break;
 if((key&WPAD_BUTTON_MINUS)||(PAD_ButtonsDown(0)&PAD_BUTTON_Y)){
  sound(0);stopPix();
  int result=(key&WPAD_BUTTON_MINUS)?settings(&mode,&pointplay):1;
  if(result<0)break;
  if(result==1){if(save_tama()){switching=1;break;}notice(3);}
  while(!quit){WPAD_ScanPads();if(!WPAD_ButtonsHeld(0))break;VIDEO_WaitVSync();}
  memset(pulse,0,sizeof pulse);clear=2;last=ticks_to_millisecs(gettime());continue;
 }
 if(key&WPAD_BUTTON_B){paused=!paused;clear=2;}
 if(pointplay)update_aim();
 if(key&WPAD_BUTTON_A)pressed=pointplay?aim_button():2;
 int mask=((k&WPAD_BUTTON_1)||(pad&PAD_BUTTON_B)?1:0)|((k&WPAD_BUTTON_A)?pressed:0)|((pad&PAD_BUTTON_A)?2:0)|((k&WPAD_BUTTON_2)||(pad&PAD_BUTTON_X)?4:0);
 if(k&WPAD_BUTTON_LEFT)mask|=1;
 if(k&(WPAD_BUTTON_UP|WPAD_BUTTON_DOWN))mask|=2;
 if(k&WPAD_BUTTON_RIGHT)mask|=4;
 u64 now=ticks_to_millisecs(gettime());int ms=now-last;last=now;if(ms>48)ms=48;
 for(int i=0;i<3;i++){if(mask&(1<<i))pulse[i]=90;if(pulse[i]>0){mask|=1<<i;pulse[i]-=ms;}}
 if(!paused&&ms>0)hz=advance_tama(ms,mask);
 if(!model&&!paused)npump();
 if((model>=49&&model<51)||model>=68)pixSound(ms,paused||silent);else sound(paused||silent?0:hz);
 flip^=1;if(pointplay)clear=2;if(clear){VIDEO_ClearFrameBuffer(&mode,fb[flip],COLOR_BLACK);paint_sides(fb[flip]);clear--;}display(fb[flip]);if(pointplay)pointer(fb[flip]);
 int status=paused?1:(model>0&&model<16&&!tg18_power(toy)?2:0);
 if(!model&&!paused&&callBanner&&!paired){
  int call=signal_event(&calls,read_signals(),now);
  if(call>=0&&call<=3){kind=call;bannerUntil=now+4500;}
  if(kind>=0&&now<bannerUntil){
   static const char *labels[]={"Your Tama is calling","Your Tama is hungry","Your Tama is sick","Your Tama hatched or grew"};
   nfb=fb[flip];nlabel(24,labels[kind],kind==CALL_GROW?2:1);clear=2;
  }
 }
 if(status){statusUI(fb[flip],status);clear=2;}
 VIDEO_SetNextFramebuffer(fb[flip]);VIDEO_Flush();VIDEO_WaitVSync();
 if(!status&&now-saved>(((model>=17&&model<=32)||model>=42)?180000:30000)){save_tama();saved=now;}
 }
 sound(0);stopPix();
 if(!switching)save_tama();
 nstop();close_tama();
 if(!switching)break;
 }
 network_exit();ASND_End();return 0;}








