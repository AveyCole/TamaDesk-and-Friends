#include <time.h>
#include <errno.h>
#include <sys/stat.h>
#include "../wii/color.c"
#include "../v3cpu.h"
typedef uint8_t u8;
typedef uint32_t u32;
#define ROOT "sdmc:/3ds/PocketV3/"
#include "../editions.h"
static int model;
static u8 *cart;static const char *names[]={"ConnectionV3EN","ONFairyEN","ONMagicEN","ONWonderGardenEN","MeetsFairyJP","MeetsMagicJP","MeetsFantasyJP","MeetsPastelJP","MeetsSanrioJP","MeetsSweetsJP","MeetsFairyEN","MeetsMagicEN","MeetsFantasyEnglish","MeetsPastelEN","MeetsSanrioEN","MeetsSweetsEN","P1","PsEN","4U+EN","4UEN","iDEN","iDLE","PlusColorEN","PlusColorHexagonEN","PsJP","4U+JP","4UJP","iDJP","iDLJP","PlusColorJP","iDLPrincessSpacey","iDL15th","iDLoveMelo","P1JP","P2JP","AngelJP","MothraJP","MorinoJP","UminoJP","GenjintchJP","TamaOtchJP","YasashiiJP","M!x20thJP","M!xDreamV1JP","M!xDreamV2JP","M!xGiftJP","M!xMelodyJP","M!xSanrioJP","M!xSpaceyJP","PixWave2","PixParty","P2US","P1OyajitchiEN","P1BillEN","P2V1EN","P2V2EN","P1CardMatchEN","P1GraveCardsEN","P1CardMatchJP","P2V1SlotsEN","P2V2SlotsEN","P2V1SlotsJP","AngelEN","MothraEN","MorinoEN","UminoEN","GenjintchEN","TamaOtchEN","TamaTown-Tama-Go","TamagotchiFriends","UratamaJP","TamagotchiMini2017"};
#include "../wii/session.inc"
int available(int i){
 char path[160];struct stat st;
 snprintf(path,sizeof path,ROOT "%s.bin",names[i]);
 long length=i>=51?edition_bytes(i):i==0?524288:i>=42?8388608:i>=35?16384:(i==16||i>=33)?12288:(i==20||i==29||i==32)?4194304:i==21?8386560:8388608;
 return !stat(path,&st)&&st.st_size==length;
}
int s1_start(int,const char*);int s1_save(void);void s1_close(void);
const uint16_t *s1_pic(void);int s1_tick(int,int);
int p1start(int,const char*);int p1save(void);extern unsigned char p1display[];
int classic_tick(int,int,unsigned char*);
int start_color(int i){
 model=i;
 if(i>=68)return edition_file(i,ROOT,names[i]);
 if(i>=51)return p1start(vintage_slot(i),names[i]);
 if(i>=42)return s1_start(i-26,names[i]);
 if(i==16||i>=33)return p1start(i==16?0:i-32,names[i]);
 if(i>=17)return s1_start(i-17,names[i]);
 if(!load_model())return 0;
 if(i==14)tg18_set_keep_awake(toy,1);
 return 1;
}
int save_color(void){if(model>=68)return edition_save();return (model==16||(model>=33&&model<=41)||vintage_slot(model)>=0)?p1save():((model>=17&&model<=32)||(model>=42&&model<51))?s1_save():savegame();}
void end_color(void){if(model>=68){edition_close();return;}if(((model>=17&&model<=32)||(model>=42&&model<51)))s1_close();else if(model<16)release_model();}
const uint16_t *picture_color(void){if(model>=68)return edition_screen();return ((model>=17&&model<=32)||(model>=42&&model<51))?s1_pic():tg18_picture(toy);}
int step_color(int buttons,int run){
 if(model>=68){if(run)edition_tick(1,buttons);return 0;}
 if((model==16||(model>=33&&model<=41)||vintage_slot(model)>=0))return run?classic_tick(1,buttons,p1display):0;
 if(((model>=17&&model<=32)||(model>=42&&model<51)))return s1_tick(buttons,run);
 if(run){tg18_set_buttons(toy,buttons);tg18_run_us(toy,1000);}
 return tg18_tone_hz(toy);
}

int color_seq(void){return tg18_picture_count(toy);}
