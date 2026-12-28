/* Compare the previous window with the new one, including when the room
   drops older posts. A first sync is history, never a receipt. */
static int chatCue(cJSON *before,cJSON *after){
 cJSON *a=cJSON_GetObjectItemCaseSensitive(before,"messages");
 cJSON *b=cJSON_GetObjectItemCaseSensitive(after,"messages");
 if(!cJSON_IsArray(b))return 0;
 if(cJSON_IsArray(a)){
  int n=cJSON_GetArraySize(a),m=cJSON_GetArraySize(b),k=n<m?n:m;
  for(;k>0;k--){
   int i=0;for(;i<k;i++)if(!cJSON_Compare(cJSON_GetArrayItem(a,n-k+i),cJSON_GetArrayItem(b,i),1))break;
   if(i==k)break;
  }
  for(;k<m;k++)if(cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(b,k),"mine")))return 2;
 }
 return cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(after,"typing"))&&!cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(before,"typing"));
}
#ifndef CHAT_TEST
#include "chat_pcm.h"
#ifdef __3DS__
static const char *fstr(cJSON *,const char *);
#endif
static void chatUpdate(void){
 int cue=chatCue(fdata,tl.result);
#ifdef __3DS__
 cJSON *peers=cJSON_GetObjectItemCaseSensitive(tl.result,"friends"),*peer;
 cJSON_ArrayForEach(peer,peers){
  if(strcmp(fstr(peer,"status"),"invite"))continue;
  cJSON *prior=cJSON_GetObjectItemCaseSensitive(fdata,"friends"),*p;
  int known=0;
  cJSON_ArrayForEach(p,prior)if(!strcmp(fstr(p,"id"),fstr(peer,"id"))&&!strcmp(fstr(p,"status"),"invite"))known=1;
  if(!known){pulse(CALL_LINK,0);break;}
 }
#endif
#ifdef GEKKO
 if(!silent&&cue&&*fsel){
  short *p=cue==2?received:typingdots;
  int size=cue==2?sizeof received:sizeof typingdots;
  DCFlushRange(p,size);ASND_StopVoice(1);
  ASND_SetVoice(1,VOICE_MONO_16BIT,16000,0,p,size,140,140,NULL);
 }
#else
#ifdef __3DS__
 if(cue==2&&*fsel)pulse(CALL_CHAT,0);
#endif
 if(!muted&&pcm&&cue&&*fsel){
  static ndspWaveBuf notification;
  static s16 *buffer;
  if(!buffer)buffer=linearAlloc(sizeof received);
  if(buffer){
   int bytes=cue==2?sizeof received:sizeof typingdots;
   ndspChnWaveBufClear(1);
   ndspChnSetRate(1,16000);ndspChnSetFormat(1,NDSP_FORMAT_MONO_PCM16);
   float mix[12]={0.7f,0.7f};ndspChnSetMix(1,mix);
   memcpy(buffer,cue==2?received:typingdots,bytes);DSP_FlushDataCache(buffer,bytes);
   memset(&notification,0,sizeof notification);notification.data_pcm16=buffer;notification.nsamples=bytes/2;
   ndspChnWaveBufAdd(1,&notification);
  }
 }
#endif
 cJSON_Delete(fdata);fdata=tl.result;tl.result=NULL;
}
static void composing(int changed){
 static uint64_t lastKey,again;
 if(changed)lastKey=NTIME;
 if(fbusy&&fdone&&tl.live)return; if(fbusy&&fdone){
  fjoin();
  if(*tl.err||cJSON_GetObjectItemCaseSensitive(tl.result,"error")){cJSON_Delete(tl.result);tl.result=NULL;}
  else chatUpdate();
 }
 if(!fbusy&&NTIME>=again){
  again=NTIME+2700;
  fsubmit(*ftyped&&lastKey&&NTIME-lastKey<3500?"typing":"sync",fsel);
 }
}
#endif

