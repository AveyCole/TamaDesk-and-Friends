/* Native ROM regression test. Supply your own ConnectionV3EN.bin. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "../v3cpu.c"
#include "../v3segments.h"
#include "v3_lid.h"
static uint8_t rom[524288], baby[8192], initial[8192], normal[8192], restored[8192];
static void press(const char *seq){
 for(;*seq;seq++){
  v3_set_keys(1u<<(*seq-'a'));v3_run(512000u*160);
  run_unattended(400);
 }
}
static void reload(void){assert(v3_state_load(baby,v3_state_size()));}
int main(int argc,char **argv){
 assert(argc==2||argc==3); FILE *f=fopen(argv[1],"rb");
 assert(f&&fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF);fclose(f);
 v3_init(rom,sizeof rom);assert(v3_state_size()<=sizeof baby);
 assert(!sleep_gap(0,100)&&!sleep_gap(100,99)&&sleep_gap(1,7200001)==7200000);
 for(int j=0;j<CALL_COUNT;j++){
  uint8_t rgb[100]={0};
  led_samples(rgb,j);
  assert(rgb[0]==32&&rgb[2]==255);
  assert(!rgb[35]&&!rgb[67]&&!rgb[99]);
  assert(rgb[11]||rgb[43]||rgb[75]);
 }
 run_unattended(5017);press("bbbababb");run_unattended(1200);press("b");
 run_unattended(1000);press("b");run_unattended(800);press("abbbbb");
 run_unattended(2000);
 V3Watch w={0};int green=0;
 for(int i=0;i<850;i++){
  int event=signal_event(&w,read_signals(),100*i);
  if(event==CALL_GROW)green++;else assert(event<0);
  run_unattended(100);
 }
 printf("Hatch signals %d, stage %d\n",green,read_signals().stage);
 assert(green==1);
 press("abbbbb");run_unattended(7000);
 v3_state_save(baby);
 // Optional local fixture for tests/android/Probe.java. Never package a save.
 if(argc==3){
  FILE *out=fopen(argv[2],"wb");assert(out);
  assert(fwrite(baby,1,v3_state_size(),out)==v3_state_size());
  assert(!fclose(out));
 }
 assert(read_signals().kind==CALL_FOOD);
 assert(signal_event(&w,read_signals(),92000)==CALL_FOOD);
 assert(signal_event(&w,read_signals(),93000)==-1);
 assert(signal_event(&w,read_signals(),152000)==CALL_FOOD);
 press("aabbb");run_unattended(12000);
 printf("Meal: %d %d event %d\n",S.ram[0xa1-64],S.ram[0xa2-64],read_signals().kind);
 assert(S.ram[0xa2-64]==1&&read_signals().kind==CALL_PINK);
 reload();press("aababb");run_unattended(12000);
 assert(S.ram[0xa1-64]==1&&read_signals().kind==CALL_FOOD);
 reload();run_unattended(594000);assert(read_signals().kind==CALL_SICK);
 puts("PASS real meal, snack, illness, reminders and LED envelopes");
 reload();v3_state_save(initial);
 for(int i=0;i<120000;i++)run_unattended(1);
 v3_state_save(normal);
 assert(v3_state_load(initial,v3_state_size()));
 for(int i=0;i<480;i++)run_unattended(250);
 v3_state_save(restored);
 if(memcmp(normal,restored,v3_state_size())){
  for(unsigned i=0;i<v3_state_size();i++)if(normal[i]!=restored[i])printf("offset %u %d %d\n",i,normal[i],restored[i]);
 }
 assert(!memcmp(normal,restored,v3_state_size()));
 puts("PASS 120 s catch-up vs 120000 live steps");
 reload();w=(V3Watch){0};green=0;
 int red=0,pink=0,orange=0;
 for(int i=0;i<4*3600;i++){
  int event=signal_event(&w,read_signals(),250*i);
  if(event==CALL_GROW)green++;
  if(event==CALL_FOOD)orange++;
  if(event==CALL_SICK)red++;
  if(event==CALL_PINK)pink++;
  run_unattended(250);
 }
 printf("One simulated hour: growth %d food %d sick %d pink %d\n",green,orange,red,pink);
 assert(green==1&&orange&&red);
 // Android checks every 200 ms and seeds the watch from the loaded
 // checkpoint when a pet changes hands. Sample at that cadence as well
 // as 250 ms above, including restores during transient display states.
 reload();w=(V3Watch){0};green=0;
 int previousStage=read_signals().stage,transients=0;
 for(int i=0;i<45000;i++){
  V3Signals sample=read_signals();
  int event=signal_event(&w,sample,200ull*i);
  if(event==CALL_GROW){
   assert(sample.stage!=previousStage);
   green++;
  }
  previousStage=sample.stage;
  if(v3_ram()[0x7f-0x40]==3){
   transients++;
   v3_state_save(restored);
   assert(v3_state_load(restored,v3_state_size()));
   w=(V3Watch){.initialized=1,.last=read_signals()};
  }
  run_unattended(200);
 }
 printf("Android 150 min: %d growth, %d transient restores\n",green,transients);
 assert(green==1&&transients>0);
 puts("PASS");
}
