#include "nearfont.h"
static const uint16_t nc[]={0xffde,0xfeb9,0xc7be,0x3210,0xfe0d,0xf79e,0xfe5b,0xfeb6,0xff73,0xaf7a,0xbf1f,0xde5f};
#ifdef GEKKO
static u32 *nfb;
#define NTIME ticks_to_millisecs(gettime())
#define NSKIN 0
#else
#define NTIME osGetTime()
#define NSKIN (face>=0&&face<39?face:1)
#endif
#define TAMAFRIENDS
#ifndef LID_HOST_TEST
#include "nearby.h"
#endif
static void nbox(int x,int y,int w,int h,int color,int radius){
 for(int j=0;j<h;j++){
  int edge=j<h-1-j?j:h-1-j,pad=0;
  while(pad<radius&&edge<radius&&(radius-pad)*(radius-pad)+(radius-edge)*(radius-edge)>radius*radius)pad++;
  if(w<=2*pad)continue;
#ifdef GEKKO
  int ay=(y+j)*height/240,by=(y+j+1)*height/240;
  for(int r=ay;r<by;r++)for(int col=x+pad;col<x+w-pad;col++)nfb[r*(width/2)+col*width/640]=lut[nc[color]];
#else
  rect(lower,x+pad,y+j,w-2*pad,1,nc[color]);
#endif
 }
}
static void nlabel(int y,const char *s,int bg){
 int w=0;
 for(const char*p=s;*p;p++)w+=nadv[*p-32];
 int x=160-w/2;
 if(bg>=0)nbox(32,y,256,26,bg,10);
 for(;*s;s++){
  int c=*s-32;
  for(int j=0;j<17;j++)for(int i=0;i<16;i++)if((nfont[c][j]>>i)&1&&x+i>=0&&x+i<320)nbox(x+i,y+j+4,1,1,3,0);
  x+=nadv[c];
 }
}
#ifndef LID_HOST_TEST
static int nearby_screen(void){
 int init=!paired,ok=1;
 char label[64];
 for(;;){
#ifdef GEKKO
  if(quit)break;
  flip^=1;nfb=fb[flip];display(nfb);
#else
  if(!aptMainLoop())break;
  next_frame();game_frame();
#endif
  uint64_t now=NTIME;
  if(!init&&ok&&!paired){
#ifdef __3DS__
   int before=asking;
#endif
   nscan(now,NSKIN,0xffffffffu);
#ifdef __3DS__
   if(asking&&!before)pulse(CALL_LINK,0);
#endif
  }
  nbox(17,17,286,206,1,21);nbox(20,20,280,200,0,18);
  nlabel(27,"Nearby Tamas",1);
  if(init)nlabel(100,"Starting Wi-Fi...",2);
  else if(!ok){nlabel(87,"Network unavailable",1);nlabel(132,"Check Wi-Fi and retry",-1);}
  else{
   snprintf(label,sizeof label,"Your ID    %08lX",(unsigned long)myid);nlabel(57,label,-1);
   if(asking||dialing||paired){
    nlabel(88,asking?"Allow this pet to pair?":paired?"Paired":"Connecting...",2);
    if(other.id)snprintf(label,sizeof label,"Connection V3    %08lX",(unsigned long)other.id);
    else snprintf(label,sizeof label,"Local pet    %s",inet_ntoa(((struct in_addr){.s_addr=other.addr})));
    nlabel(121,label,4);
    nlabel(163,asking?"A  Accept     B  Decline":paired?"A  Disconnect     B  Play":"B  Cancel",-1);
   }else if(!nfound){nlabel(92,"Looking for pets...",2);nlabel(128,"Open Nearby Tamas",-1);nlabel(146,"on the other device too",-1);}
   else{
    int first=chosen>=3?chosen-2:0;
    for(int i=first;i<nfound&&i<first+3;i++){
     snprintf(label,sizeof label,"V3    %08lX     Shell %02d",(unsigned long)nearby[i].id,nearby[i].skin+1);
     nlabel(85+(i-first)*30,label,i==chosen?4:2);
    }
   }
  }
  if(!paired&&!asking&&!dialing)nlabel(185,nfound?"Up / Down    A  Pair    B  Back":"B  Back",-1);
#ifdef GEKKO
  VIDEO_SetNextFramebuffer(nfb);VIDEO_Flush();VIDEO_WaitVSync();WPAD_ScanPads();u32 k=WPAD_ButtonsDown(0);
  if(k&WPAD_BUTTON_HOME){nstop();return -1;}
  int yes=k&WPAD_BUTTON_A,no=k&(WPAD_BUTTON_B|WPAD_BUTTON_MINUS),up=k&WPAD_BUTTON_UP,down=k&WPAD_BUTTON_DOWN;
#else
  present_frame();gspWaitForVBlank();hidScanInput();u32 k=hidKeysDown();
  int yes=k&KEY_A,no=k&(KEY_B|KEY_START),up=k&KEY_UP,down=k&KEY_DOWN;
#endif
  if(no){if(asking){nreject();continue;}break;}
  if(init){
#ifdef GEKKO
   uint32_t seed=(uint32_t)gettime();
#else
   uint32_t seed=(uint32_t)svcGetSystemTick();
#endif
   ok=nbrowse(seed,0);init=0;continue;
  }
  if(!ok)continue;
  if(paired){if(yes){nstop();break;}continue;}
  if(asking){if(yes)nattach();continue;}
  if(nfound&&!dialing){
   if(up)chosen=(chosen+nfound-1)%nfound;
   if(down)chosen=(chosen+1)%nfound;
   if(yes)ndial(now);
  }
 }
 if(!paired)nstop();
 return 0;
}

#include "friendui.h"
#endif
