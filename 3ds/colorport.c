#include <time.h>
#include <errno.h>
#include <sys/stat.h>
#include "../wii/color.c"
#include "../v3cpu.h"
typedef uint8_t u8;
typedef uint32_t u32;
#define ROOT "sdmc:/3ds/PocketV3/"
static int model;
static u8 *cart;static const char *names[]={"ConnectionV3EN","ONFairyEN","ONMagicEN","ONWonderGardenEN","MeetsFairyJP","MeetsMagicJP","MeetsFantasyJP","MeetsPastelJP","MeetsSanrioJP","MeetsSweetsJP","MeetsFairyEN","MeetsMagicEN","MeetsFantasyEnglish","MeetsPastelEN","MeetsSanrioEN","MeetsSweetsEN","P1","PsEN","4U+EN","4UEN","iDEN","iDLE","PlusColorEN","PlusColorHexagonEN"};
#include "../wii/session.inc"
int available(int i){
 char path[160];struct stat st;
 snprintf(path,sizeof path,ROOT "%s.bin",names[i]);
 long length=i==0?524288:i==16?12288:i==20?4194304:i==21?8386560:8388608;
 return !stat(path,&st)&&st.st_size==length;
}
int s1_start(int,const char*);int s1_save(void);void s1_close(void);
const uint16_t *s1_pic(void);int s1_tick(int,int);
int p1start(void);int p1save(void);extern unsigned char p1display[];
int classic_tick(int,int,unsigned char*);
int start_color(int i){
 model=i;
 if(i==16)return p1start();
 if(i>=17)return s1_start(i-17,names[i]);
 return load_model();
}
int save_color(void){return model==16?p1save():model>=17?s1_save():savegame();}
void end_color(void){if(model>=17)s1_close();else if(model!=16)release_model();}
const uint16_t *picture_color(void){return model>=17?s1_pic():tg18_picture(toy);}
int step_color(int buttons,int run){
 if(model==16)return run?classic_tick(1,buttons,p1display):0;
 if(model>=17)return s1_tick(buttons,run);
 if(run){tg18_set_buttons(toy,buttons);tg18_run_us(toy,1000);}
 return tg18_tone_hz(toy);
}

int color_seq(void){return tg18_picture_count(toy);}
