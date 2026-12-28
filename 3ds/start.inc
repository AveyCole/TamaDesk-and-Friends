static u16 menus[3][320*240],rowsUI[2][62][264*29];
static int shells=1;
static int load_start(void){
 FILE*f=fopen("romfs:/start.rgb","rb");if(!f)return 0;
 int ok=fread(menus,1,sizeof menus,f)==sizeof menus&&fread(rowsUI,1,sizeof rowsUI,f)==sizeof rowsUI;
 fclose(f);return ok;
}
#include "shells.inc"
static void menu_row(int slot,int id,int focus){
 for(int x=0;x<264;x++)memcpy(lower+(28+x)*240+156-slot*29,rowsUI[focus][id]+x*29,58);
}
static void game_frame(void){
 draw_bezel();
 if(current){color_draw();live_shell();}else{draw();if(!shells)memcpy(lower,buttons,sizeof buttons);}
 status_icons();
}
#include "../nearui.h"
#include "lid_menu.inc"
static int start_menu(int library,int *found,int cur){
 int pos=0,confirm=library,dirty=1,saved=0,error=0,first=0;off();
 while(aptMainLoop()){
  int ids[]={0,shells?(current?60:21)+face:20,3+theme,1+muted,saved?19:18,8,9,62,12+ir_mode,15,16+active_low,0};
  int count=confirm?2:current?8:12;
  if(!current&&!confirm){memmove(ids+5,ids+4,7*sizeof *ids);ids[4]=63;}
  if(confirm){ids[0]=10;ids[1]=11;}
  if(pos<first)first=pos;
  if(pos>=first+5)first=pos-4;
  if(dirty){
   next_frame();if(library)memcpy(top,headers[0],sizeof headers[0]);else game_frame();
   if(!library&&!confirm&&pos==1){
    rect(top,80,0,240,240,0x20e7);
    for(int x=0;x<240;x++){
     int sx=shells?40+x:x*320/240;
     memcpy(top+(80+x)*240,lower+sx*240,480);
    }
   }
   memcpy(lower,menus[error?2:confirm],sizeof menus[0]);
   for(int i=0;i<5&&i+first<count;i++){
    int row=first+i,focus=pos==row,bg=focus?4:2;
    if(!confirm&&paused&&row==0)nlabel(56,"Resume",bg);
    else if(ids[row]==63)nlabel(56+i*29,"Lid and lights",bg);
    else if(ids[row]==62)nlabel(56+i*29,paired?"TamaLink  /  Paired":"TamaLink  /  Friends",bg);
    else menu_row(i,ids[row],focus);
   }
   if(!confirm){rect(lower,296,56,3,142,0xd75c);rect(lower,296,56+first*142/count,3,710/count,0xe3b1);}
   present_frame();dirty=0;
  }
  gspWaitForVBlank();hidScanInput();u32 k=hidKeysDown();if(!k)continue;
  dirty=1;error=0;
  if(k&(KEY_START|KEY_B)){if(!confirm||library)return 0;confirm=pos=first=0;continue;}
  if(k&KEY_UP){pos=(pos+count-1)%count;continue;}
  if(k&KEY_DOWN){pos=(pos+1)%count;continue;}
  if(k&KEY_TOUCH){
   touchPosition t;hidTouchRead(&t);
   if(t.py<55||t.py>=200||t.px<28||t.px>=292)continue;
   int index=first+(t.py-55)/29;if(index>=count)continue;
   pos=index;k=t.px<70?KEY_LEFT:KEY_A;
  }
  int d=k&KEY_LEFT?-1:k&(KEY_RIGHT|KEY_A)?1:0;if(!d)continue;
  int id=ids[pos];
  if(id==0&&k&KEY_A){paused=0;return 0;}
  if(id==63){lid_menu();continue;}
  if(id==62){if(k&KEY_A){ir_mode=0;off();nscreen();if(paired){paused=0;return 0;}}continue;}
  if(id>=20){choose_shell(face+d);continue;}
  if(id==1||id==2){muted=!muted;continue;}
  if(id>=3&&id<=7){theme=(theme+d+4)%5;next_theme();continue;}
  if(id>=12&&id<=14){
   if(paired)continue;
   if(!ir_mode){if(ir_start()){memset(&rx,0,sizeof rx);ntrace=0;ir_mode=1;}}
   else if(ir_mode==1&&tx_ok&&d>0)ir_mode=2;
   else{ir_mode=0;off();dump();}continue;
  }
  if(id==16||id==17){active_low^=1;memset(&rx,0,sizeof rx);continue;}
  if(!(k&KEY_A))continue;
  if(id==15){late=0;calibrate();continue;}
  if(id==9){confirm=1;first=pos=0;continue;}
  if(id==10){if(library)return 0;confirm=pos=first=0;continue;}
  if(id==11&&library)return 2;
  if(id==8||id==11||id==18||id==19){
   save_game();if(!saveok){error=1;continue;}saved=1;
   if(id==8||id==11)return id==8?1:2;
  }
 }
 return 2;
}
