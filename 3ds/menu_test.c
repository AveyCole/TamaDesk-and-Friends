#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <stdint.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;
typedef struct{int px,py;}touchPosition;
enum{KEY_A=1,KEY_B=2,KEY_UP=4,KEY_DOWN=8,KEY_LEFT=16,KEY_RIGHT=32,KEY_START=64,KEY_TOUCH=128,AQUA=1};
#define BASE "./"
static u16 top[400*240],lower[320*240],buttons[320*240],headers[3][400*240];
static struct{u8 y,w,keys[6];u16 rgb[240][196];}skin;
static int loaded,held,theme,muted,face,current=1,ir_mode,active_low,tx_ok,ntrace,rx,late,saveok,fail,at,shot;
static char *keys;
static void select_skin(int i){
 char path[128];sprintf(path,"%d.bin",i);FILE*f=fopen(path,"rb");assert(f&&fread(&skin,sizeof skin,1,f)==1);fclose(f);face=i;loaded=1;
}
static void rect(u16*p,int x,int y,int w,int h,int c){
 assert(x>=0&&y>=0&&x+w<=(p==top?400:320)&&y+h<=240);
 for(int i=x;i<x+w;i++)for(int j=y;j<y+h;j++)p[i*240+239-j]=c;
}
static void noop(void){}
#define status_icons noop
#define next_frame noop
#define draw_bezel noop
#define draw noop
#define color_draw noop
#define dump noop
#define calibrate noop
#define off noop
#define gspWaitForVBlank noop
#define hidScanInput noop
#define hidTouchRead(t) ((void)0)
#define ir_start() 0
#define aptMainLoop() 1
#define next_theme() (theme=(theme+1)%5)
#define save_game() (saveok=!fail)
static void present_frame(void){
 if(!shot++){FILE*f=fopen("start.raw","wb");fwrite(lower,1,sizeof lower,f);fclose(f);}
}
static int hidKeysDown(void){
 char k=keys[at++];assert(k);return k=='d'?8:k=='a'?1:k=='b'?2:k=='r'?32:k=='s'?64:4;
}
static FILE*hostopen(const char*n,const char*m){return fopen(!strncmp(n,"romfs:",6)?n+7:n,m);}
#define fopen hostopen
#include "start.inc"
static int run(char*s,int lib){keys=s;at=0;return start_menu(lib,NULL,0);}
int main(void){
 assert(load_start());
 for(current=1;current<24;current++){
  for(int i=0;i<2;i++){
   choose_shell(i);assert(loaded&&shells&&face==i);
   held=7;live_shell();held=0;
   for(int j=0;j<3;j++)assert(skin.keys[2*j]<196&&skin.keys[2*j+1]<240);
   restore_shell();assert(face==i&&loaded);
  }
  choose_shell(current%2);
 }
 for(current=1;current<24;current++){restore_shell();assert(loaded&&face==current%2);}
 current=0;
 for(int i=0;i<40;i++){choose_shell(i);assert(shells==(i!=39));}
 current=1;choose_shell(2);
 assert(run("drb",0)==0&&shells&&face==0);
 assert(run("s",0)==0);assert(run("uaab",0)==0);
 assert(run("uua",0)==1);assert(run("uada",0)==2);
 assert(run("a",1)==0);assert(run("da",1)==2);
 fail=1;assert(run("uadabb",0)==0);
 puts("PASS");
}
