/* Private machine for a single background pet. The foreground libraries have
   separate globals. Only the Java owner can transfer a checkpoint between them. */
#include <jni.h>
#include "../pocket.c"
#include "../3ds/v3_lid.h"
#undef API
#define __declspec(x)
#include "../Portable.c"

int classic_boot(const unsigned char*,int,int);
int classic_tick(int,int,unsigned char*);
int classic_state(unsigned char*,int,int);
int s1_open(int,const unsigned char*,int,const char*);
int s1_frame(int,int,uint32_t*);
int s1_save(void);
void s1_close(void);
#define JNI(n) Java_org_pocketv3_CareService_##n
static int slot=-1, size;
static V3Watch watch;
JNIEXPORT jint JNICALL JNI(begin)(JNIEnv *e,jclass c,jint id,jbyteArray data,jstring path){
 int n=(*e)->GetArrayLength(e,data);
 jbyte *p=(*e)->GetByteArrayElements(e,data,NULL);
 if(!p)return 0;
 unsigned char *rom=(unsigned char*)p;
 size=0;slot=-1;
 if(id==9){
  size=boot(rom,n);
  memset(&watch,0,sizeof watch);
 }else if(id>=10&&id<20)size=classic_boot(rom,n,id-10);
 else if(id>=26&&id<51){
  const char *s=(*e)->GetStringUTFChars(e,path,NULL);
  if(s){size=s1_open(id-26,rom,n,s);(*e)->ReleaseStringUTFChars(e,path,s);}
 }else if(id>=0&&id<26&&n==8388608)size=initPet(rom);
 (*e)->ReleaseByteArrayElements(e,data,p,JNI_ABORT);
 if(size>0)slot=id;
 return size;
}
JNIEXPORT jint JNICALL JNI(restore)(JNIEnv *e,jclass c,jbyteArray data){
 int n=(*e)->GetArrayLength(e,data);
 jbyte *p=(*e)->GetByteArrayElements(e,data,NULL);
 if(!p)return 0;
 unsigned char *buf=(unsigned char*)p;
 int ok=slot==9?snapshot(buf,n,1):slot>=10&&slot<20?classic_state(buf,n,1):thawPet(buf,n);
 (*e)->ReleaseByteArrayElements(e,data,p,JNI_ABORT);
 if(ok&&slot==9){watch.last=read_signals();watch.initialized=1;}
 if(ok&&toy)tg18_set_keep_awake(toy,slot==24);
 return ok;
}
JNIEXPORT jbyteArray JNICALL JNI(checkpoint)(JNIEnv *e,jclass c){
 if(slot<0)return NULL;
 if(slot>=26)return s1_save()?(*e)->NewByteArray(e,0):NULL;
 int n=toy?freezePet(NULL):size;
 jbyteArray data=(*e)->NewByteArray(e,n);
 if(!data)return NULL;
 jbyte *p=(*e)->GetByteArrayElements(e,data,NULL);
 if(!p)return NULL;
 unsigned char *buf=(unsigned char*)p;
 int ok=slot==9?snapshot(buf,n,0):toy?freezePet(buf):classic_state(buf,n,0);
 (*e)->ReleaseByteArrayElements(e,data,p,0);
 return ok?data:NULL;
}
JNIEXPORT void JNICALL JNI(dispose)(JNIEnv *e,jclass c){
 s1_close();free(toy);free(t18_sram);free(flash);
 toy=NULL;t18_sram=NULL;flash=NULL;slot=-1;
}
/* -1 quiet, 0..3 V3 signals, 4 hardware call segment, 5 audible tone.
   Never guess hunger or illness from a tone. */
JNIEXPORT jint JNICALL JNI(advancePet)(JNIEnv *e,jclass c,jint ms,jlong now){
 if(ms<=0||ms>250||slot<0)return -1;
 if(slot==9){
  run_unattended(ms);
  return signal_event(&watch,read_signals(),now);
 }
 int sounded=0;
 unsigned char lcd[520];
 for(int i=0;i<ms;){
  int step=ms-i<8?ms-i:8;
  if(slot>=26)sounded|=s1_frame(step,0,NULL)>0;
  else if(toy){
   tg18_set_buttons(toy,0);tg18_run_us(toy,step*1000);
   sounded|=tg18_tone_hz(toy)>0;
   if(tg18_picture_count(toy))memcpy(frame,tg18_picture(toy),sizeof frame);
  }else sounded|=classic_tick(step,0,lcd)>0;
  i+=step;
 }
 if(slot>=10&&slot<=12&&lcd[519]){
  int lit=0;for(int i=512;i<520;i++)lit+=lcd[i]!=0;
  if(lit==1)return 4;
 }
 return sounded?5:-1;
}
