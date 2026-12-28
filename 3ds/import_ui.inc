#include "rom_import.h"
static u64 import_refresh;
static void import_panel(const ImportStats *s,int done){
 char line[64];
 next_frame();
 memcpy(top,headers[1],sizeof headers[1]);
 nbox(0,0,320,240,2,0);
 nbox(9,9,302,222,0,18);
 nlabel(19,!done?"Checking firmware...":s->stopped?"Import stopped":s->added?"New Tamas added":"Firmware check",1);
 snprintf(line,sizeof line,"Added %d     Already here %d",s->added,s->known);
 nlabel(53,line,-1);
 snprintf(line,sizeof line,"Skipped %d     Errors %d",s->unknown,s->errors);
 nlabel(79,line,-1);
 const char *detail=!done?"Keep the SD card inserted.":s->conflict?"Name conflict. Check PocketV3.":s->errors?"Check ZIP and free space.":s->unknown?"Skipped files did not match.":"Original files kept.";
 nlabel(109,detail,-1);
 if(!done)snprintf(line,sizeof line,"Checking file %d",s->checked);
 else snprintf(line,sizeof line,"%s",s->known||s->added?"L / R to browse models":"Put a BIN or ZIP in /TamaROMs/");
 nlabel(137,line,-1);
 nlabel(182,done?"A    Open library":"B    Stop",2);
 present_frame();
}
static int import_progress(const ImportStats *stats){
 u64 now=osGetTime();
 if(now<import_refresh)return 1;
 if(!aptMainLoop())return 0;
 hidScanInput();
 if(hidKeysDown()&KEY_B)return 0;
 import_panel(stats,0);import_refresh=now+140;
 return 1;
}
static void import_screen(int force){
 import_refresh=0;
 ImportStats s;
 import_roms(force,&s,import_progress);
 if(!force&&!s.added&&!s.errors&&!s.unknown&&!s.conflict&&!s.stopped)return;
 import_panel(&s,1);
 while(aptMainLoop()){
  gspWaitForVBlank();hidScanInput();
  if(hidKeysDown()&(KEY_TOUCH|KEY_A|KEY_B))break;
 }
}
