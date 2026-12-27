#include <sys/stat.h>
#include <time.h>
#include <assert.h>
#include <errno.h>
#include "color.c"
#include "../v3cpu.h"
typedef uint32_t u32;
typedef uint8_t u8;
#define ROOT "./"
static int model;
static u8*cart;static const char *names[]={"ConnectionV3EN","ONFairyEN","ONMagicEN","ONWonderGardenEN","MeetsFairyJP","MeetsMagicJP","MeetsFantasyJP","MeetsPastelJP","MeetsSanrioJP","MeetsSweetsJP"};
#include "session.inc"
int main(){
 unsigned hash=0;
 for(int pass=0;pass<3;pass++)for(int j=0;j<10;j++){
  model=(j*7)%10;
  assert(load_model());
  if(model){
   if(pass)assert(t18_sram[0]==model+pass&&changed[model]&&cart[4096*model]==model);
   for(int k=0;k<100;k++)tg18_run_us(toy,1000);
   t18_sram[0]=model+pass+1;
   changed[model]=1;cart[4096*model]=model;
  }else{
   u8 *v=malloc(v3_state_size());
   if(pass){v3_state_save(v);assert(hash==crc(v,v3_state_size()));}
   v3_run(51200000ULL);v3_state_save(v);hash=crc(v,v3_state_size());free(v);
  }
  char path[168];strcpy(path,tmp);strcpy(tmp,"missing/test.new");
  assert(!savegame()&&cart);strcpy(tmp,path);
  assert(savegame());release_model();assert(!cart&&!toy&&!flash&&!t18_sram);
  for(int i=0;i<2048;i++)assert(!changed[i]);
  printf("OK %d %d\n",pass,model);fflush(stdout);
 }
 return 0;
}
