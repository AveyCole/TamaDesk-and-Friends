/* Same pastel panel, touch targets, arrows and Back behavior as Start. */
static void lid_menu(void){
 static const char *const kinds[]={"Attention  /  Pink","Hungry  /  Orange","Illness  /  Red",
  "Hatch + grow  /  Green","Message  /  Blue","Link  /  Purple"};
 int pos=0,first=0,dirty=1,test=0,feedback=0;
 #ifdef TAMAFRIENDS
 const int rows=8;
 #else
 const int rows=7;
 #endif
 while(aptMainLoop()){
  if(pos<first)first=pos;
  if(pos>=first+5)first=pos-4;
  if(dirty){
   next_frame();game_frame();memcpy(lower,menus[0],sizeof menus[0]);
   rect(lower,78,14,195,36,0xff1d);nlabel(19,"Lid and lights",-1);
   for(int i=0;i<5&&first+i<rows;i++){
    int id=first+i;
    char line[52];
    if(!id)snprintf(line,sizeof line,"%s",lid_name());
    else if(id==1)snprintf(line,sizeof line,"%s",!ledReady||feedback<0?"LED unavailable":feedback?kinds[test]:"Test light   /   A");
    else{
     int kind=id-2;
     #ifndef TAMAFRIENDS
     if(kind==CALL_CHAT)kind=CALL_LINK;
     #endif
     snprintf(line,sizeof line,"%s   %s",kinds[kind],lid.enabled&(1<<kind)?"On":"Off");
    }
    nlabel(56+29*i,line,pos==id?4:2);
   }
   rect(lower,296,56,3,142,0xd75c);rect(lower,296,56+first*142/rows,3,710/rows,0xe3b1);
   rect(lower,26,200,268,26,nc[0]);
   nlabel(200,pos==1?"A  Next color      B  Back":pos?"A  Toggle      B  Back":lid.mode==LID_PAUSE?"Time stops with lid shut":lid.mode==LID_SLEEP?"Catches up on wake":pocketFault?"Low power or lid unavailable":"Live  /  Uses more battery",-1);
   present_frame();dirty=0;
  }
  gspWaitForVBlank();hidScanInput();u32 k=hidKeysDown();if(!k)continue;
  dirty=1;
  if(k&(KEY_B|KEY_START))return;
  if(k&(KEY_UP|KEY_DOWN)){pos=(pos+rows+(k&KEY_UP?-1:1))%rows;feedback=0;continue;}
  if(k&KEY_TOUCH){
   touchPosition t;hidTouchRead(&t);
   if(t.py<55||t.py>=200||t.px<28||t.px>=292)continue;
   int index=first+(t.py-55)/29;if(index>=rows)continue;
   if(index!=pos)feedback=0;
   pos=index;k=t.px<70?KEY_LEFT:KEY_A;
  }
  int d=k&KEY_LEFT?-1:k&(KEY_A|KEY_RIGHT)?1:0;if(!d)continue;
  if(!pos){
   lid.mode=(lid.mode+3+d)%3;
   pocketFault=lid.mode==LID_POCKET&&!pocket_power();
  }else if(pos==1){
   if(feedback)test=(test+CALL_COUNT+d)%CALL_COUNT;
   #ifndef TAMAFRIENDS
   if(test==CALL_CHAT)test=(test+CALL_COUNT+d)%CALL_COUNT;
   #endif
   feedback=pulse(test,1)?1:-1;continue;
  }else{
   int kind=pos-2;
   #ifndef TAMAFRIENDS
   if(kind==CALL_CHAT)kind=CALL_LINK;
   #endif
   lid.enabled^=1<<kind;
  }
  lid_write();
 }
}
/* Replay the same ROM with no keys or IR, servicing APT between slices.
   Never resume via a RAM clock edit. B elects to skip the remaining interval. */
static int catch_up(void){
 u64 total=remaining,nextDraw=0,measured=osGetTime();
 int armed=0;
 while(remaining){
  if(!aptMainLoop())return 0;
  u64 now=osGetTime();
  if(now>=measured&&now-measured<1000)remaining+=now-measured;
  measured=now;
  if(total<remaining)total=remaining;
  if(total>=3000&&(now>=nextDraw||nextDraw-now>100)){
   nextDraw=now+100;
   next_frame();game_frame();
   nbox(17,47,286,146,1,20);nbox(20,50,280,140,0,18);
   nlabel(59,"Waking your Tama",1);
   char s[48];snprintf(s,sizeof s,"%lu min %02lu sec left",
     (unsigned long)(remaining/60000),(unsigned long)(remaining/1000%60));
   nlabel(91,s,-1);nbox(39,125,242,10,2,4);
   nbox(39,125,(int)(242*(total-remaining)/total),10,4,4);
   nlabel(145,"B   Skip remaining time",-1);present_frame();
  }
  hidScanInput();if(!(hidKeysHeld()&KEY_B))armed=1;
  if(armed&&(hidKeysDown()&KEY_B)){remaining=0;break;}
  unsigned step=remaining>250?250:(unsigned)remaining;
  run_unattended(step);remaining-=step;
 }
 stable_ms=0;sample_lcd();save_game();checkCall=0;resetInput=true;return 1;
}
