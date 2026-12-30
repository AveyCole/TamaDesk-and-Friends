#define WII_SAVE_SCREEN
#define COUNT_TAMA 72
#include "../editions.h"
static int model;
static u8 *cart;static const char *names[]={"ConnectionV3EN","ONFairyEN","ONMagicEN","ONWonderGardenEN","MeetsFairyJP","MeetsMagicJP","MeetsFantasyJP","MeetsPastelJP","MeetsSanrioJP","MeetsSweetsJP","MeetsFairyEN","MeetsMagicEN","MeetsFantasyEnglish","MeetsPastelEN","MeetsSanrioEN","MeetsSweetsEN","P1","PsEN","4U+EN","4UEN","iDEN","iDLE","PlusColorEN","PlusColorHexagonEN","PsJP","4U+JP","4UJP","iDJP","iDLJP","PlusColorJP","iDLPrincessSpacey","iDL15th","iDLoveMelo","P1JP","P2JP","AngelJP","MothraJP","MorinoJP","UminoJP","GenjintchJP","TamaOtchJP","YasashiiJP","M!x20thJP","M!xDreamV1JP","M!xDreamV2JP","M!xGiftJP","M!xMelodyJP","M!xSanrioJP","M!xSpaceyJP","PixWave2","PixParty","P2US","P1OyajitchiEN","P1BillEN","P2V1EN","P2V2EN","P1CardMatchEN","P1GraveCardsEN","P1CardMatchJP","P2V1SlotsEN","P2V2SlotsEN","P2V1SlotsJP","AngelEN","MothraEN","MorinoEN","UminoEN","GenjintchEN","TamaOtchEN","TamaTown-Tama-Go","TamagotchiFriends","UratamaJP","TamagotchiMini2017"};
#include "../wii/session.inc"
static int has_tama(int i){
 char path[160];struct stat st;
 snprintf(path,sizeof path,ROOT "%s.bin",names[i]);
 long length=i>=51?edition_bytes(i):i==0?524288:i>=42?8388608:i>=35?16384:(i==16||i>=33)?12288:(i==20||i==29||i==32)?4194304:i==21?8386560:8388608;
 return !stat(path,&st)&&st.st_size==length;
}
int s1_start(int,const char*);int s1_save(void);void s1_close(void);
const uint16_t *s1_pic(void);int s1_tick(int,int);
int p1start(int,const char*);int p1save(void);extern unsigned char p1display[];
int classic_tick(int,int,unsigned char*);
static int begin_tama(void){
 int i=model;
 if(i>=68)return edition_file(i,ROOT,names[i]);
 if(i>=51)return p1start(vintage_slot(i),names[i]);
 if(i>=42)return s1_start(i-26,names[i]);
 if(i==16||i>=33)return p1start(i==16?0:i-32,names[i]);
 if(i>=17)return s1_start(i-17,names[i]);
 if(!load_model())return 0;
 // Sanrio EN puts the LCD to sleep before the hatch. Reapply after loading legacy snapshots.
 if(i==14)tg18_set_keep_awake(toy,1);
 return 1;
}
static int save_tama(void){if(model>=68)return edition_save();return (model==16||(model>=33&&model<=41)||vintage_slot(model)>=0)?p1save():((model>=17&&model<=32)||(model>=42&&model<51))?s1_save():savegame();}
static void close_tama(void){if(model>=68){edition_close();return;}if(((model>=17&&model<=32)||(model>=42&&model<51)))s1_close();else if(model<16)release_model();}
static int advance_tama(int ms,int mask){
 if(model>=68){edition_tick(ms,mask);return 0;}
 if((model==16||(model>=33&&model<=41)||vintage_slot(model)>=0))return classic_tick(ms,mask,p1display);
 if(((model>=17&&model<=32)||(model>=42&&model<51))){
  int hz=0;
  for(int i=0;i<ms;i++)hz=s1_tick(mask,1);
  return hz;
 }
 if(model){tg18_set_buttons(toy,mask);tg18_run_us(toy,ms*1000);return (int)tg18_tone_hz(toy);}
 v3_set_keys(mask);v3_run((uint64_t)ms*512000);return (int)v3_tone_hz();
}
