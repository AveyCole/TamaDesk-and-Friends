#ifdef GEKKO
#define FV3 (!model)
#define FB_MORE_LABEL "+"
#define FB_MORE WPAD_BUTTON_PLUS
#define FB_UP WPAD_BUTTON_UP
#define FB_DOWN WPAD_BUTTON_DOWN
#define FB_LEFT WPAD_BUTTON_LEFT
#define FB_RIGHT WPAD_BUTTON_RIGHT
#define FB_A WPAD_BUTTON_A
#define FB_B (WPAD_BUTTON_B|WPAD_BUTTON_MINUS)
#else
#define FV3 (!current)
#define FB_MORE_LABEL "X"
#define FB_MORE KEY_X
#define FB_UP KEY_UP
#define FB_DOWN KEY_DOWN
#define FB_LEFT KEY_LEFT
#define FB_RIGHT KEY_RIGHT
#define FB_A KEY_A
#define FB_B (KEY_B|KEY_START)
#endif
static int fbegin(void){
#ifdef GEKKO
 if(quit)return 0;
 flip^=1;nfb=fb[flip];display(nfb);
#else
 if(!aptMainLoop())return 0;
 next_frame();game_frame();
#endif
 nbox(8,4,304,232,1,19);nbox(11,7,298,226,0,17);return 1;
}
static int fx,fy;
static int fkeys(void){
 fx=fy=-1;
#ifdef GEKKO
 update_aim();if(aim.ok)pointer(nfb);
 VIDEO_SetNextFramebuffer(nfb);VIDEO_Flush();VIDEO_WaitVSync();WPAD_ScanPads();u32 k=WPAD_ButtonsDown(0);
 if(k&WPAD_BUTTON_HOME)return -1;
 if(aim.ok&&(k&FB_A)){fx=aim.x/2;fy=aim.y/2;}
#else
 present_frame();gspWaitForVBlank();hidScanInput();u32 k=hidKeysDown();
 if(k&KEY_TOUCH){touchPosition t;hidTouchRead(&t);fx=t.px;fy=t.py;k|=FB_A;}
#endif
 return k;
}
static void ftext(int y,const char*s,int bg){
 char line[54];int n=0,w=0;while(*s&&n<53){
  unsigned char ch=*s++;if(ch<32||ch>126)ch='?';
  w+=nadv[ch-32];if(w>244)break;line[n++]=ch;
 }line[n]=0;nlabel(y,line,bg);
}
#include "handoff.h"
#include "petwire.h"
static int nscreen(void){
 if(paired)return nearby_screen();
 int first=FV3?0:1,pos=first;
 while(fbegin()){
  ftext(16,"Local Wi-Fi",1);
  if(FV3)ftext(58,"Nearby Tamas",pos==0?4:2);
  if(FV3||petSlot()>=0){
   ftext(90,"Send save",pos==1?4:2);
   ftext(122,"Receive save",pos==2?4:2);
  }else ftext(91,"Start a supported model first",2);
  ftext(182,"B   Back",-1);
  int k=fkeys();if(k<0)return -1;if(k&FB_B)return 0;
  if(!FV3&&petSlot()<0)continue;
  if(fx>=0&&(k&FB_A)){if(fx<32||fx>=288||fy<58+32*first||fy>=150)continue;pos=(fy-58)/32;}
  if(k&FB_UP)pos=pos==first?2:pos-1;
  if(k&FB_DOWN)pos=pos==2?first:pos+1;
  if(k&FB_A){if(!pos)return nearby_screen();nstop();return FV3?hscreen(pos==1):petScreen(pos==1);}
 }
 return -1;
}
