#include "../editions.h"
#include "../library_order.h"
int color_seq(void);
int available(int);
int start_color(int);
int save_color(void);
void end_color(void);
const uint16_t *picture_color(void);
int step_color(int,int);

static u16 tiles[9][3][320*240];
#include "p1icons.h"
extern u8 p1display[520];
static void draw_original(void){
 rect(top,80,0,240,240,LCD);
 for(int k=0;k<512;k++)if(p1display[current==41?(15-k/32)*32+(k%32<16?k%32+16:31-k%32):k])rect(top,88+k%32*7,64+k/32*7,7,7,DARK);
 if((current<35||(current>=51&&current<62)))for(int i=0;i<8;i++)for(int y=0;y<32;y++)for(int x=0;x<40;x++)
 top[(90+(i%4)*60+x)*240+239-((i<4?18:190)+y)]=segment_ink(p1marks[i][y*40+x],p1display[512+i]);
}
static void color_draw(void){
 if(current==16||(current>=33&&current<=41)||vintage_slot(current)>=0){draw_original();memcpy(lower,buttons,sizeof buttons);return;}
 const u16 *pic=picture_color();
 if(!pic)return;
 memcpy(lower,buttons,sizeof buttons);
 for(int y=0;y<240;y++)for(int x=0;x<240;x++)
  top[(x+80)*240+239-y]=pic[(y*128/240)*128+x*128/240];
 for(int i=0;i<3;i++)if(held&(1<<i))rect(lower,40+i*104,146,32,5,DARK);

}
static void library_draw(int cur,int *found){
 int page=cur/8;
 memcpy(lower,tiles[page][0],sizeof tiles[0][0]);
 for(int i=0;i<8;i++){
  int id=page*8+i,variant=id>=CONSOLE_COUNT||!found[id]?2:id==cur;
  if(!variant)continue;
  for(int x=i/4*160;x<i/4*160+160;x++){
   int at=x*240+192-i%4*48;
   memcpy(lower+at,tiles[page][variant]+at,96);
  }
 }
}
static int page_step(int cur,int d){
 int page=(cur/8+d+9)%9;return page*8+cur%8;
}
static int pick_model(void){
 int found[CONSOLE_COUNT],cur=library_order(current);
 for(int i=0;i<CONSOLE_COUNT;i++)found[i]=available(library_order(i));
 for(int i=0;i<CONSOLE_COUNT&&!found[cur];i++)cur=(cur+1)%CONSOLE_COUNT;
 int error=0;
 int armed=0,dirty=1;
 while(aptMainLoop()){
  if(dirty){next_frame();memcpy(top,headers[error?2:!found[cur]],sizeof headers[0]);library_draw(cur,found);present_frame();dirty=0;}
  gspWaitForVBlank();hidScanInput();u32 down=hidKeysDown();
  if(!armed){armed=!hidKeysHeld();continue;}
  if(down)error=0;
  if(down&KEY_X){
   import_screen(1);
   for(int i=0;i<CONSOLE_COUNT;i++)found[i]=available(library_order(i));
   for(int i=0;i<CONSOLE_COUNT&&!found[cur];i++)cur=(cur+1)%CONSOLE_COUNT;
   armed=0;dirty=1;continue;
  }
  if(down&KEY_START){if(start_menu(1,found,cur))return -1;armed=0;dirty=1;continue;}
  if(down&(KEY_L|KEY_R)){cur=page_step(cur,(down&KEY_L)?-1:1);dirty=1;}
  if(down&(KEY_UP|KEY_DOWN|KEY_LEFT|KEY_RIGHT)){
   cur=(cur/8)*8+(cur+((down&KEY_UP)?7:(down&KEY_DOWN)?1:4))%8;dirty=1;
  }
  if(down&KEY_TOUCH){touchPosition t;hidTouchRead(&t);if(t.py>=192){if(t.px<85||t.px>=235)cur=page_step(cur,t.px<85?-1:1);dirty=1;continue;}int pick=cur/8*8+(t.px>=160)*4+t.py/48;if(pick>=CONSOLE_COUNT)continue;cur=pick;down|=KEY_A;dirty=1;}
  if((down&KEY_A)&&found[cur]){
   current=library_order(cur);
   if(current?start_color(current):boot()){
    while(aptMainLoop()){hidScanInput();if(!hidKeysHeld())break;gspWaitForVBlank();}
    return current;
   }
   error=dirty=1;

  }
 }
 return -1;
}


