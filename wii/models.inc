#define WII_SAVE_SCREEN
#define COUNT_TAMA 24
static int model;
static u8 *cart;static const char *names[]={"ConnectionV3EN","ONFairyEN","ONMagicEN","ONWonderGardenEN","MeetsFairyJP","MeetsMagicJP","MeetsFantasyJP","MeetsPastelJP","MeetsSanrioJP","MeetsSweetsJP","MeetsFairyEN","MeetsMagicEN","MeetsFantasyEnglish","MeetsPastelEN","MeetsSanrioEN","MeetsSweetsEN","P1","PsEN","4U+EN","4UEN","iDEN","iDLE","PlusColorEN","PlusColorHexagonEN"};
#include "../wii/session.inc"
static int has_tama(int i){
 char path[160];struct stat st;
 snprintf(path,sizeof path,ROOT "%s.bin",names[i]);
 long length=i==0?524288:i==16?12288:i==20?4194304:i==21?8386560:8388608;
 return !stat(path,&st)&&st.st_size==length;
}
int s1_start(int,const char*);int s1_save(void);void s1_close(void);
const uint16_t *s1_pic(void);int s1_tick(int,int);
int p1start(void);int p1save(void);extern unsigned char p1display[];
int classic_tick(int,int,unsigned char*);
static int begin_tama(void){
 int i=model;
 if(i==16)return p1start();
 if(i>=17)return s1_start(i-17,names[i]);
 if(!load_model())return 0;
 // Sanrio EN puts the LCD to sleep before the hatch. Reapply after loading legacy snapshots.
 if(i==14)tg18_set_keep_awake(toy,1);
 return 1;
}
static int save_tama(void){return model==16?p1save():model>=17?s1_save():savegame();}
static void close_tama(void){if(model>=17)s1_close();else if(model!=16)release_model();}
static int advance_tama(int ms,int mask){
 if(model==16)return classic_tick(ms,mask,p1display);
 if(model>=17){
  int hz=0;
  for(int i=0;i<ms;i++)hz=s1_tick(mask,1);
  return hz;
 }
 if(model){tg18_set_buttons(toy,mask);tg18_run_us(toy,ms*1000);return (int)tg18_tone_hz(toy);}
 v3_set_keys(mask);v3_run((uint64_t)ms*512000);return (int)v3_tone_hz();
}
