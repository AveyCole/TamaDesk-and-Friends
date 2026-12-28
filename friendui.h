/* Menu thread owns the UI and game. The worker only touches the current
   request and TLS state until the menu joins it. */
#ifdef GEKKO
#define FV3 (!model)
#define FB_MORE_LABEL "+"
#define FB_MORE WPAD_BUTTON_PLUS
#define FB_UP WPAD_BUTTON_UP
#define FB_DOWN WPAD_BUTTON_DOWN
#define FB_LEFT WPAD_BUTTON_LEFT
#define FB_RIGHT WPAD_BUTTON_RIGHT
#define FB_A WPAD_BUTTON_A
#define FB_B (WPAD_BUTTON_B|WPAD_BUTTON_MINUS)
#include "wii/usbkeys.inc"
static lwp_t fthread;
static unsigned char fstack[98304] __attribute__((aligned(32)));
#else
#define FV3 (!current)
#define FB_MORE_LABEL "X"
#define FB_MORE KEY_X
#define FB_UP KEY_UP
#define FB_DOWN KEY_DOWN
#define FB_LEFT KEY_LEFT
#define FB_RIGHT KEY_RIGHT
#define FB_A KEY_A
#define FB_B (KEY_B|KEY_START)
static Thread fthread;
#endif
static volatile int fdone;
static int fbusy;
static cJSON *fdata;
static char fnick[17],pairedName[80]="Tama friend";
static int bubbleColor=3;
static char fsel[13],fnotice[80],ftyped[121];
static uint64_t fnext;
static void fjob(void *p){fwork();__sync_synchronize();fdone=1;}
#ifdef GEKKO
static void *flwp(void *p){fjob(p);return NULL;}
#endif
static void fjoin(void){
 if(!fbusy)return;
#ifdef GEKKO
 LWP_JoinThread(fthread,NULL);
#else
 threadJoin(fthread,UINT64_MAX);threadFree(fthread);
#endif
 fbusy=0;
}
static void fsubmit(const char *op,const char *to){
 if(fbusy||tl.live)return;
 snprintf(tl.to,sizeof tl.to,"%s",to);snprintf(tl.op,sizeof tl.op,"%s",op);
 /* A physical keyboard can type JSON metacharacters. Drafts never go on sync. */
 char escaped[sizeof ftyped*2];size_t out=0;
 if(!strcmp(op,"send"))for(const char *src=ftyped;*src;src++){
  if(*src=='"'||*src=='\\')escaped[out++]='\\';
  escaped[out++]=*src;
 }
 escaped[out]=0;
 /* Send the profile on sync so new contacts can see it before chatting. */
 snprintf(tl.body,sizeof tl.body,"{\"op\":\"%s\",\"to\":\"%s\",\"name\":\"%s\",\"color\":%d,\"typing\":%s,\"text\":\"%s\"}",!strcmp(op,"typing")?"sync":op,to,fnick,bubbleColor,!strcmp(op,"typing")?"true":"false",escaped);
 tl.result=NULL;fdone=tl.stop=0;fnext=NTIME+3500;
#ifdef GEKKO
 fbusy=LWP_CreateThread(&fthread,flwp,NULL,fstack,sizeof fstack,62)==0;
#else
 fthread=threadCreate(fjob,NULL,98304,0x32,-2,false);fbusy=fthread!=NULL;
#endif
 if(!fbusy)strcpy(fnotice,"Worker unavailable");
}
static int fbegin(void){
#ifdef GEKKO
 if(quit)return 0;
 flip^=1;nfb=fb[flip];display(nfb);
#else
 if(!aptMainLoop())return 0;
 next_frame();game_frame();
#endif
 nbox(8,4,304,232,1,19);nbox(11,7,298,226,0,17);return 1;
}
static int fx,fy;
static int fkeys(void){
 fx=fy=-1;
#ifdef GEKKO
 update_aim();if(aim.ok)pointer(nfb);
 VIDEO_SetNextFramebuffer(nfb);VIDEO_Flush();VIDEO_WaitVSync();WPAD_ScanPads();u32 k=WPAD_ButtonsDown(0);
 if(k&WPAD_BUTTON_HOME)return -1;
 if(aim.ok&&(k&FB_A)){fx=aim.x/2;fy=aim.y/2;}
#else
 present_frame();gspWaitForVBlank();hidScanInput();u32 k=hidKeysDown();
 if(k&KEY_TOUCH){touchPosition t;hidTouchRead(&t);fx=t.px;fy=t.py;k|=FB_A;}
#endif
 return k;
}
#if defined(GEKKO) || defined(__3DS__)
#include "wii/chat_sound.inc"
#endif
static void ftext(int y,const char*s,int bg){
 char line[54];int n=0,w=0;while(*s&&n<53){
  unsigned char ch=*s++;if(ch<32||ch>126)ch='?';
  w+=nadv[ch-32];if(w>244)break;line[n++]=ch;
 }line[n]=0;nlabel(y,line,bg);
}
static const char *fstr(cJSON *obj,const char *key){
 const char *v=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(obj,key));return v?v:"";
}
static int piTyping;
static char linkedCode[13];
static int fkeyboard(int digits){
 int name=digits==2;if(name)digits=0;
 const char *keys=digits?"1234567890":"abcdefghij""klmnopqrst""uvwxyz .!?""1234567890";
 int pos=0,last=digits?1:4;
#if defined(GEKKO) || defined(__3DS__)
 int shift=0,caps=0,changed=0;
 if(!digits)keys="abcdefghijklmnopqrstuvwxyz.,!?1234567890";
#endif
 while(fbegin()){
#if defined(GEKKO) || defined(__3DS__)
  if(!name&&!digits){composing(changed);changed=0;if(fbusy&&fdone&&tl.live)return 0;}
#endif
  ftext(12,name?"Chat name   /   16 letters":piTyping?"Private link code":digits?"Add friend   /   12 digits":"Write a message",1);
  size_t len=strlen(ftyped);ftext(42,ftyped+(len>22?len-22:0),2);
  for(int i=0;i<last*10;i++){
   int x=24+(i%10)*27,y=74+(i/10)*25,c=keys[i]-32;if(!c)c='_' -32;
#if defined(GEKKO) || defined(__3DS__)
   if((caps^shift)&&i<26&&!digits)c-=32;
#endif
   nbox(x,y,25,23,i==pos?4:5,6);
   for(int j=0;j<17;j++)for(int t=0;t<16;t++)if((nfont[c][j]>>t)&1)nbox(x+7+t,y+j+3,1,1,3,0);
  }
#if defined(GEKKO) || defined(__3DS__)
  if(!digits){
   const char *actions[]={"Shift","Space","Caps",name?"Save":"Send"};
   for(int i=0;i<4;i++){
    int x=24+68*i,w=0;
    const char *label=actions[i];
    for(const char *p=label;*p;p++)w+=nadv[*p-32];
    int active=(i==0&&shift)||(i==2&&caps);
    nbox(x,174,65,24,pos==40+i?4:active?1:2,7);
    if(active)nbox(x+19,194,27,2,3,0);
    int left=x+(65-w)/2;
    for(;*label;label++){
     int c=*label-32;
     for(int j=0;j<17;j++)for(int t=0;t<16;t++)if((nfont[c][j]>>t)&1)nbox(left+t,177+j,1,1,3,0);
     left+=nadv[c];
    }
   }
  }else
#endif
  ftext(75+last*25,name?"Save name":piTyping?"Link this device":digits?"Add friend":"Send message",pos/10==last?4:2);
  if(digits&&!piTyping){char own[40];snprintf(own,sizeof own,"My code   %s",linkedCode[0]?linkedCode:tl.mine);ftext(161,own,1);}
#if defined(GEKKO) && !defined(CHAT_TEST)
  kbPoll(0);
  ftext(205,usbReady?"B   Delete or back    USB on":kbPending?"B   Back     USB starting...":kbFailed?"B   Back    +   Retry USB":"B   Delete/back    +   USB",-1);
#else
  ftext(205,"B   Delete or back",-1);
#endif
  int k=fkeys();if(k<0)return -1;
#ifdef GEKKO
#ifndef CHAT_TEST
  if(k&WPAD_BUTTON_PLUS){kbPoll(1);continue;}
#endif
  int usbDone=usbEdit(ftyped,digits,name,&changed);
  if(usbDone>=0)return usbDone;
  len=strlen(ftyped);
#endif
#if defined(GEKKO) || defined(__3DS__)
  if(!digits){
   if(fx>=0){
    k=0;
    if(fx>=24&&fx<294&&fy>=74&&fy<174){pos=(fy-74)/25*10+(fx-24)/27;k=FB_A;}
    if(fx>=24&&fx<296&&fy>=174&&fy<198){pos=40+(fx-24)/68;k=FB_A;}
    if(fy>=205)k=FB_B;
   }
   if(k&FB_B){if(len)ftyped[len-1]=0;else return 0;}
   int row=pos/10,col=pos%10,count=row==4?4:10;
   if(k&FB_LEFT)pos=row*10+(col+count-1)%count;
   else if(k&FB_RIGHT)pos=row*10+(col+1)%count;
   else if(k&(FB_UP|FB_DOWN)){
    int next=(row+((k&FB_UP)?4:1))%5;
    pos=next*10+(next==4?(27*col+13)/68:row==4?(68*col+32)/27:col);
   }else if(k&FB_A){
    if(pos==40)shift=!shift;
    else if(pos==42)caps=!caps;
    else if(pos==43){if(name||len)return 1;}
    else if(len<(name?16:120)){
     char ch=pos==41?' ':keys[pos];
     if(ch>='a'&&ch<='z'){if(shift^caps)ch-=32;shift=0;}
     changed=1;ftyped[len]=ch;ftyped[len+1]=0;
    }
   }
   continue;
  }
#endif
  if(fx>=24&&fx<294&&fy>=74&&fy<74+25*(last+1)){pos=(fy-74)/25*10+(fx-24)/27;k=FB_A;}
  if(fy>=205)k=FB_B;
  if(k&FB_B){if(len)ftyped[len-1]=0;else return 0;}
  if(k&FB_LEFT)pos=pos/10*10+(pos+9)%10;
  if(k&FB_RIGHT)pos=pos/10*10+(pos+1)%10;
  if(k&FB_UP)pos=(pos+10*last)%(10*(last+1));
  if(k&FB_DOWN)pos=(pos+10)%(10*(last+1));
  if(k&FB_A){
   if(pos>=last*10){if(name||(digits?len==12:len>0))return 1;}
   else if(len<(name?16:digits?12:120)){ftyped[len]=keys[pos];if(name&&(!len||ftyped[len-1]==32)&&ftyped[len]>=97&&ftyped[len]<=122)ftyped[len]-=32;ftyped[len+1]=0;if(digits&&len==11)pos=10;}
  }
 }return -1;
}
static int fchat(int skip){
 static char lines[1100][48];int n=0;
 cJSON *msg;
 cJSON_ArrayForEach(msg,cJSON_GetObjectItemCaseSensitive(fdata,"messages")){
  const char *s=fstr(msg,"text");int first=1;
  while(*s&&n<1100){
   char *l=lines[n++];strcpy(l,first?(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(msg,"mine"))?"You: ":""):"  ");first=0;
   int col=strlen(l),w=44;
   while(*s&&col<46){unsigned char ch=*s;if(ch<32||ch>126)ch='?';if((w+=nadv[ch-32])>236)break;l[col++]=ch;s++;}
   l[col]=0;
  }
 }
 if(skip>n-3)skip=n>3?n-3:0;
 for(int i=0;i<3;i++){int j=n-3-skip+i;if(j>=0)ftext(70+18*i,lines[j],-1);}
 if(!n)ftext(86,"No messages yet",-1);
 return skip;
}
#if defined(GEKKO) || defined(__3DS__)
#include "wii/chat.inc"
#endif
/* Only background failures are cleared by a successful refresh. */
static void refreshNotice(char notice[80],int *missed,const char *op,const char *error,int cached){
 int background=!strcmp(op,"sync")||!strcmp(op,"typing");
 if(!background){
  *missed=0;
  if(*error&&!strcmp(op,"send"))snprintf(notice,80,"Send unconfirmed - check chat");
  else snprintf(notice,80,"%s",error);
 }else if(!*error){
  if(*missed)notice[0]=0;
  *missed=0;
 }else if(*missed||!*notice){
  if(*missed<2)(*missed)++;
  if(!cached||*missed>=2)snprintf(notice,80,"%s",error);
 }
}
static int friends_screen(void){
 int missed=0;
#if defined(GEKKO) || defined(__3DS__)
 int more=0,option=0,backPending=0,sendPending=0;
#endif
 int pos=0,skip=0,confirm=0,init=1,ok=0,exitcode=0;
 fnotice[0]=fsel[0]=ftyped[0]=0;
 fnick[0]=0;FILE *nf=fopen(FBASE "friend-name.txt","rb");
 if(nf){size_t n=fread(fnick,1,16,nf);fnick[n]=0;fclose(nf);
 fnick[strspn(fnick,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .!?")]=0;}
 while(fbegin()){
  char line[96];
  snprintf(line,sizeof line,"Friends   %s",*fnick?fnick:fstr(fdata,"name"));ftext(11,line,1);
  if(init){
#ifdef GEKKO
   if(init==1){
    ftext(98,"Loading profile...",2);
    int k=fkeys();if(k<0)return -1;if(k&FB_B)return 0;
    loadChatSize();usbFirst=0;
    if(!fprofile()){snprintf(fnotice,sizeof fnotice,"%s",tl.err[0]?tl.err:"Check SD card");init=0;continue;}
    init=2;
   }else{
    int result=init==3?-1:wifiPoll();
    if(result==1){ok=1;init=0;fsubmit("sync","");continue;}
    if(result<0)init=3;
    ftext(98,init==3?"Wi-Fi unavailable":(NTIME/450)%2?"Connecting to Wi-Fi...":"Connecting to Wi-Fi.",2);
    ftext(155,init==3?"A   Retry     B   Back":"B   Back",-1);
    int k=fkeys();if(k<0)return -1;if(k&FB_B)return 0;
    if(init==3&&(k&FB_A))init=2;
   }
   continue;
#else
   ftext(98,"Opening TamaLink...",2);if(fkeys()<0)return -1;
   loadChatSize();
   ok=fprofile()&&network_init();init=0;
   if(!ok)snprintf(fnotice,sizeof fnotice,"%s",tl.err[0]?tl.err:"Check Wi-Fi");
   else fsubmit("sync","");
   continue;
#endif
  }
  if(fbusy&&fdone){
   fjoin();fnext=NTIME+3000;
   const char *msg=tl.err[0]?tl.err:fstr(tl.result,"error");
   refreshNotice(fnotice,&missed,tl.op,msg,fdata!=NULL);
   if(*msg){cJSON_Delete(tl.result);}
   else{
    if(!strcmp(tl.op,"remove")){fsel[0]=ftyped[0]=0;pos=skip=confirm=0;}
    if(!strcmp(tl.op,"send")||!strcmp(tl.op,"add"))ftyped[0]=0;
#if defined(GEKKO) || defined(__3DS__)
    snprintf(linkedCode,sizeof linkedCode,"%s",fstr(tl.result,"id"));
    chatUpdate();
#else
    cJSON_Delete(fdata);fdata=tl.result;
#endif
   }tl.result=NULL;
   if(tl.live){v3_ir_tx(nbuf,64);nsent=0;paired=1;break;}
  }
#if defined(GEKKO) || defined(__3DS__)
  if(!fbusy&&sendPending){sendPending=0;fsubmit("send",fsel);}
#endif
  cJSON *arr=cJSON_GetObjectItemCaseSensitive(fdata,"friends"),*item;
  int count=cJSON_GetArraySize(arr);if(count==1&&!strcmp(fstr(cJSON_GetArrayItem(arr,0),"id"),"plaza"))count=0;const char *state=NULL,*label="Tama friend";
  cJSON_ArrayForEach(item,arr)if(!strcmp(fstr(item,"id"),fsel)){state=fstr(item,"status");label=fstr(item,"name");snprintf(pairedName,sizeof pairedName,"%s",label);}
  int plaza=!strcmp(fsel,"plaza");if(plaza)state="public";
  if(fsel[0]&&!state&&fbusy)state="loading";if(fsel[0]&&!state){fsel[0]=0;pos=0;}
  int request=state&&!strcmp(state,"request"),sent=state&&!strcmp(state,"sent");
  const char *link=state&&!strcmp(state,"invite")?"join":state&&!strcmp(state,"invited")?"cancel":"invite";
  int rows=!state?count+3:plaza?1:sent?1:request||!FV3?2:3;
#if defined(GEKKO) || defined(__3DS__)
  if(state){
   int canInvite=FV3&&!plaza&&!request&&!sent&&strcmp(state,"loading");
   int options=plaza?2:canInvite?4:3;
   if(option>=options){option=0;confirm=0;}
   chatHeader(label,plaza,more);
   skip=chatBubbles(skip,plaza);
   nbox(23,183,274,26,5,12);
   bubbleText(35,188,sent?"Request sent":request?"Accept request":*ftyped?"Edit message...":"Write a message...",198);
   if(!sent){
    nbox(239,185,55,22,2,10);
    if(request)bubbleText(256,188,"OK",32);
#ifdef GEKKO
    else{
     nbox(251,188,31,16,3,4);nbox(253,190,27,12,2,2);
     for(int row=0;row<2;row++)for(int col=0;col<6;col++)
      nbox(255+4*col+row,191+3*row,3,2,3,0);
     nbox(255,198,3,2,3,0);nbox(260,198,13,2,3,1);nbox(275,198,3,2,3,0);
    }
#else
    else bubbleText(249,188,"A  >",42);
#endif
   }
   if(more)chatOptions(plaza?-1:canInvite,link,option,confirm);
#ifdef GEKKO
   const char *sizeKeys="1 / 2";
#else
   const char *sizeKeys="L / R";
#endif
   char sizeHint[64];snprintf(sizeHint,sizeof sizeHint,"%s   Size %d     %s",sizeKeys,chatSize+1,FB_MORE_LABEL "   More");
   ftext(208,*fnotice?fnotice:more?"A   Choose     B   Back":cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(fdata,"typing"))?"Typing . . .":sizeHint,-1);
   int key=fkeys();if(key<0){exitcode=-1;break;}
#ifdef GEKKO
   if(!more&&(key&(WPAD_BUTTON_1|WPAD_BUTTON_2))){
    resizeChat((key&WPAD_BUTTON_2)?1:-1);continue;
   }
   if(!fbusy&&!backPending&&!sendPending)key=usbNavigate(key,!more&&!request&&!sent);
#else
   if(!more&&!backPending&&(key&(KEY_L|KEY_R))){
    int delta=!!(key&KEY_R)-!!(key&KEY_L);
    if(delta)resizeChat(delta);
    continue;
   }
#endif
   if(fx>=0&&fy>=9&&fy<39){
    if(fx<53)key=FB_B;else if(fx>=260)key=FB_MORE;else key=0;
   }else if(fx>=0&&(key&FB_A)){
    if(more){
     int hit=(fy-52)/32;
     if(fx<52||fx>=268||fy<52||hit>=options||((fy-52)%32)>=27)key=FB_B;
     else{if(option!=hit)confirm=0;option=hit;}
    }else if(fy<183||fy>=209)key=fy<105?FB_UP:FB_DOWN;
   }
   if(key&FB_B){
    if(more){more=confirm=0;continue;}
    backPending=1;
   }
   if(backPending&&!fbusy){
#ifdef GEKKO
    usbFirst=0;if(usbReady)KEYBOARD_FlushEvents();
#endif
    fsel[0]=fnotice[0]=ftyped[0]=0;pos=skip=confirm=more=backPending=0;
    cJSON_Delete(fdata);fdata=NULL;fsubmit("sync","");continue;
   }
   if(key&FB_MORE){more=!more;option=confirm=0;}
   if(more){
    if(key&FB_UP){option=(option+options-1)%options;confirm=0;}
    if(key&FB_DOWN){option=(option+1)%options;confirm=0;}
    if(key&FB_A){
     if(!option){more=confirm=0;continue;}
     if(option==1){if(!cycleColor())strcpy(fnotice,"Could not save color");continue;}
     if(fbusy)continue;
     if(option==options-1){
      if(!confirm){confirm=1;continue;}
      fsubmit("remove",fsel);
     }else fsubmit(link,fsel);
     more=confirm=0;continue;
    }
   }else{
    if(key&(FB_UP|FB_LEFT))skip++;
    if(key&(FB_DOWN|FB_RIGHT))skip=skip?skip-1:0;
    if((key&FB_A)&&!sent&&!fbusy){
     fnotice[0]=0;
     if(request)fsubmit("accept",fsel);
     else{
      int done=fkeyboard(0);if(done<0){exitcode=-1;break;}
      if(done){if(fbusy)sendPending=1;else fsubmit("send",fsel);skip=0;}
     }
     continue;
    }
   }
   if(!fbusy&&NTIME>=fnext)fsubmit("sync",fsel);
   continue;
  }
  more=option=backPending=0;
#endif
  if(pos>=rows)pos=0;
  if(!state){
   int first=pos>4?pos-4:0;
   for(int i=first;i<rows&&i<first+5;i++){
    item=cJSON_GetArrayItem(arr,i-3);
    if(i==2)strcpy(line,"Tama Plaza   /   Public");
    else if(i==1)snprintf(line,sizeof line,"Name   /   %s",*fnick?fnick:"Set chat name");
    else snprintf(line,sizeof line,"%s   %s",i?fstr(item,"name"):"+  Add friend",i?fstr(item,"status"):"");
    ftext(44+(i-first)*30,line,pos==i?4:2);
   }
  }else{
   if(plaza)strcpy(line,"Tama Plaza   /   Public");else snprintf(line,sizeof line,"%s    %s",label,state);ftext(40,line,2);
   skip=fchat(skip);
   if(!sent)ftext(124,request?"Accept request":"Write message",pos==0?4:5);
   if(rows==3)ftext(151,*link=='j'?"Join V3":*link=='c'?"Cancel invite":"Invite to V3",pos==1?4:5);
   if(!plaza)ftext(124+(rows-1)*27,confirm?"A again to remove chat":"Remove friend",pos==rows-1?4:1);
  }
  ftext(204,*fnotice?fnotice:fbusy?"Syncing...":state?"Left / right   History     B   Back":"A   Select      B   Back",-1);
  int k=fkeys();if(k<0){exitcode=-1;break;}
#ifdef GEKKO
  if(!fbusy)k=usbNavigate(k,0);
#endif
  if(k&FB_B){if(!state||fbusy)break;fsel[0]=fnotice[0]=ftyped[0]=0;pos=skip=confirm=0;cJSON_Delete(fdata);fdata=NULL;fsubmit("sync","");continue;}
  if(!ok||fbusy)continue;
  if(fx>=32&&fx<288){
   int idx=-1;
   if(!state&&fy>=44&&fy<194)idx=(pos>4?pos-4:0)+(fy-44)/30;
   if(state&&fy>=124&&fy<205)idx=(fy-124)/27;
   if(idx>=0&&idx<rows){if(pos!=idx)confirm=0;pos=idx;k=FB_A;}
  }
  if(k&FB_UP)pos=(pos+rows-1)%rows;
  if(k&FB_DOWN)pos=(pos+1)%rows;
  if(k&FB_LEFT)skip+=2;
  if(k&FB_RIGHT)skip=skip>2?skip-2:0;
  if(k&&(k&FB_A)==0)confirm=0;
  if(k&FB_A){
   fnotice[0]=0;
   if(!state&&pos==1){
    strcpy(ftyped,fnick);int done=fkeyboard(2);
    if(done<0){exitcode=-1;break;}
    if(done){FILE *file=fopen(FBASE "friend-name.txt","wb");
     int good=file&&fwrite(ftyped,1,strlen(ftyped),file)==strlen(ftyped);if(file&&fclose(file))good=0;
     if(good)strcpy(fnick,ftyped);else strcpy(fnotice,"Could not save name");}
    ftyped[0]=0;
   }else if(!state&&pos>1){if(pos==2)strcpy(fsel,"plaza");else snprintf(fsel,sizeof fsel,"%s",fstr(cJSON_GetArrayItem(arr,pos-3),"id"));cJSON_Delete(fdata);fdata=NULL;pos=skip=0;ftyped[0]=0;fsubmit("sync",fsel);}
   else if(!plaza&&state&&pos==rows-1){if(confirm){fsubmit("remove",fsel);confirm=0;}else confirm=1;}
   else if(request)fsubmit("accept",fsel);
   else if(state&&pos==1)fsubmit(link,fsel);
   else{int done=fkeyboard(!state);if(done<0){exitcode=-1;break;}if(done)fsubmit(state?"send":"add",state?fsel:ftyped);skip=0;}
  }else if(NTIME>=fnext)fsubmit("sync",fsel);
 }
#ifdef GEKKO
 kbPoll(0);
 if(usbReady)KEYBOARD_Deinit();
 usbReady=usbFirst=0;
#endif
 tl.stop=1;fjoin();cJSON_Delete(tl.result);tl.result=NULL;cJSON_Delete(fdata);fdata=NULL;
 if(!paired)fdrop();
 return exitcode;
}
#include "handoff.h"
#include "petwire.h"
#include "pisync.h"
static int nscreen(void){
 if(paired&&!tl.live)return nearby_screen();
#ifdef GEKKO
 loadZone();int zoneError=0;
#endif
 int pos=0;
 while(fbegin()){
  ftext(8,"TamaLink",1);
  if(tl.live){
   if(!fpump()){nstop();return 0;}
   ftext(80,"Friends   /   Paired",2);ftext(118,pairedName,4);ftext(168,"A   Disconnect     B   Play",-1);
  }else{
   ftext(33,"Friends and chat",pos==0?4:2);
   if(FV3||petSlot()>=0){
    if(FV3)ftext(59,"Nearby Tamas",pos==1?4:2);
    ftext(85,"Send save",pos==2?4:2);
    ftext(111,"Receive save",pos==3?4:2);
   }
   ftext(137,"Pi sync and profile",pos==4?4:2);
#ifdef GEKKO
   char zoneLine[64];time_t utc=wiitama_tls_time(NULL);struct tm tm;
   snprintf(zoneLine,sizeof zoneLine,"<  Local UTC%c%02d:%02d  >",wiiZone<0?'-':'+',abs(wiiZone)/60,abs(wiiZone)%60);
   ftext(164,zoneLine,5);
   if(gmtime_r(&utc,&tm))strftime(zoneLine,sizeof zoneLine,"UTC  %Y-%m-%d  %H:%M",&tm);
   else strcpy(zoneLine,"Check Wii clock");
   ftext(188,zoneError?"Cannot save time zone":zoneLine,-1);
   ftext(210,"Left / right   Time zone",-1);
#else
   ftext(173,"A   Select      B   Back",-1);
#endif
  }
  int k=fkeys();if(k<0)return -1;
  if(k&FB_B)return 0;
#ifdef GEKKO
  if(!tl.live&&fy>=164&&fy<188&&fx>=32&&fx<288)k=fx<160?FB_LEFT:FB_RIGHT;
  if(!tl.live&&(k&(FB_LEFT|FB_RIGHT))){
   wiiZone+=(k&FB_LEFT)?-15:15;
   if(wiiZone>840)wiiZone=-720;
   if(wiiZone< -720)wiiZone=840;
   FILE *fp=fopen(FBASE "timezone.cfg","w");zoneError=!fp;
   if(fp){zoneError=fprintf(fp,"%d\n",wiiZone)<0;if(fclose(fp))zoneError=1;}
   continue;
  }
#endif
  if(!tl.live&&fx>=0&&(k&FB_A)){
   if(fx<32||fx>=288||fy<33||fy>=163)continue;
   pos=(fy-33)/26;if(pos==1&&!FV3)continue;if(pos>1&&pos<4&&!FV3&&petSlot()<0)continue;
  }
  if(!tl.live&&(k&(FB_UP|FB_DOWN))){do{pos=(pos+((k&FB_UP)?4:1))%5;}while(!FV3&&(pos==1||(pos>1&&pos<4&&petSlot()<0)));}
  if(!tl.live&&pos==4&&(k&FB_A)){nstop();piScreen();pos=0;continue;}
  if(!tl.live&&!FV3&&pos>=2&&(k&FB_A)){nstop();return petScreen(pos==2);}
  if(!tl.live&&FV3&&pos>=2&&(k&FB_A)){nstop();return hscreen(pos==2);}
  if(k&FB_A){if(tl.live){nstop();return 0;}return pos?nearby_screen():friends_screen();}
 }return -1;
}
