#include "v3_lid.h"
static LidSettings lid={LID_SLEEP,(1u<<CALL_COUNT)-1};
static V3Watch watch;
static bool lidPlay, dark, ptmReady, lcdReady, ledReady, pocketArmed, pocketFault, resetInput;
static u64 sleptAt,remaining,checkLid,checkPower,checkCall,lastPulse;
static int pendingLight=-1;
static const char *lid_name(void){
 if(lid.mode==LID_PAUSE)return "Lid   /   Pause";
 if(lid.mode==LID_POCKET)return pocketFault?"Pocket unavailable":"Lid   /   Pocket";
 return "Lid   /   Sleep";
}
static void lid_init(void){
 FILE *f=fopen(BASE "lid.cfg","rb");
 if(f){
  LidSettings s;
  if(fread(&s,1,sizeof s,f)==sizeof s&&s.mode<=LID_PAUSE&&s.enabled<(1u<<CALL_COUNT))lid=s;
  fclose(f);
 }
 ptmReady=R_SUCCEEDED(ptmuInit());
 lcdReady=R_SUCCEEDED(gspLcdInit());
 // On older systems or when the loader denies ptm:sysm, emulation still works.
 ledReady=osGetKernelVersion()>=SYSTEM_VERSION(2,46,0)&&R_SUCCEEDED(ptmSysmInit());
}
static void lid_write(void){
 FILE *f=fopen(BASE "lid.cfg","wb");
 int ok=f&&fwrite(&lid,1,sizeof lid,f)==sizeof lid;
 if(f&&fclose(f))ok=0;
 if(!ok)failed_until=osGetTime()+4000;
}
static int pulse(int kind,int test){
 if(!ledReady||kind<0||kind>=CALL_COUNT)return 0;
 if(!test&&(current||!ready||!(lid.enabled&(1u<<kind))))return 0;
 u32 *cmd=getThreadCommandBuffer();
 cmd[0]=IPC_MakeHeader(0x801,25,0);
 led_samples((uint8_t*)(cmd+1),kind);
 Result result=svcSendSyncRequest(*ptmSysmGetSessionHandle());
 if(R_FAILED(result)||R_FAILED((Result)cmd[1]))return 0;
 lastPulse=osGetTime();return 1;
}
static void care_update(u64 now){
 if(now<checkCall&&checkCall-now<=100)return;
 checkCall=now+100;
 int ev=signal_event(&watch,read_signals(),now);
 if(ev>=0)pendingLight=ev;
 if(pendingLight>=0&&(now<lastPulse||now-lastPulse>=2050)){
  pulse(pendingLight,0);pendingLight=-1;
 }
}
static void backlights(void){
 if(dark){
  if(R_FAILED(GSPLCD_PowerOnBacklight(GSPLCD_SCREEN_BOTH)))GSPLCD_PowerOnAllBacklights();
  dark=false;resetInput=true;
 }
}
static void lid_disarm(void){
 backlights();
 if(pocketArmed){pocketArmed=false;aptSetSleepAllowed(true);}
}
static bool pocket_power(void){
 u8 level=0;bool adapter=false;
 return ptmReady&&lcdReady&&R_SUCCEEDED(PTMU_GetBatteryLevel(&level))&&
   (level>2||(R_SUCCEEDED(PTMU_GetAdapterState(&adapter))&&adapter));
}
static void lid_arm(void){
 lidPlay=!current&&ready&&!paused;
 if(!lidPlay||lid.mode!=LID_POCKET)return;
 pocketFault=!pocket_power();
 if(!pocketFault){
  checkLid=checkPower=0;pocketArmed=true;aptSetSleepAllowed(false);
 }
}
static void lid_poll(u64 now){
 if(!pocketArmed||(now<checkLid&&checkLid-now<=80))return;
 checkLid=now+80;
 u8 shell=1;
 if(R_FAILED(PTMU_GetShellState(&shell))||((now>=checkPower||checkPower-now>15000)&&!pocket_power())){
  pocketFault=true;lid_disarm();return;
 }
 if(now>=checkPower||checkPower-now>15000)checkPower=now+15000;
 if(shell){backlights();return;}
 if(dark)return;
 off();ir_mode=0;if(paired)nstop();
 audio_reset();v3_set_keys(0);resetInput=true;save_game();
 if(!saveok||R_FAILED(GSPLCD_PowerOffBacklight(GSPLCD_SCREEN_BOTH))){
  GSPLCD_PowerOnAllBacklights();
  pocketFault=true;lid_disarm();return;
 }
 dark=true;
}
static void lid_hook(APT_HookType ev,void*arg){
 (void)arg;
 if(ev==APTHOOK_ONSUSPEND||ev==APTHOOK_ONSLEEP){
  off();ir_mode=0;backlights();
  if(lidPlay){
   if(paired)nstop();
   v3_set_keys(0);resetInput=true;
   if(ev==APTHOOK_ONSLEEP&&lid.mode!=LID_PAUSE)sleptAt=osGetTime();
  }
  save_game();
 }else if(ev==APTHOOK_ONWAKEUP&&sleptAt){
  remaining+=sleep_gap(sleptAt,osGetTime());sleptAt=0;
  resetInput=true;
 }else if(ev==APTHOOK_ONRESTORE){resetInput=true;checkLid=0;}
}
static void lid_exit(void){
 lid_disarm();
 if(ledReady)ptmSysmExit();
 if(lcdReady)gspLcdExit();
 if(ptmReady)ptmuExit();
}
