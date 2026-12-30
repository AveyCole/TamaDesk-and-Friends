/* Built separately from every Activity. The worker owns its copy of all globals. */
#include <jni.h>
#include <stdint.h>
#define API(n) Java_org_pocketv3_ExtraCare_##n
#define CORE(n) int n##_open(const uint8_t*,int);int n##_state(uint8_t*,int,int)
CORE(v7);
CORE(ura);
CORE(mini);
int watch_open(const uint8_t*,int,int);
int watch_size(void);
int watch_state(uint8_t*,int,int);
int v7_frame(int,int,uint8_t*,int16_t*);
void ura_step(int,int,uint8_t*,int16_t*);
void mini_step(int,int,uint8_t*,int16_t*);
int watch_step(int,int,uint16_t*,int16_t*);

static int (*state)(uint8_t*,int,int);
static int size,slot;
JNIEXPORT jboolean JNICALL API(open)(JNIEnv *e,jclass c,jint id,jbyteArray rom){
 if(!rom)return JNI_FALSE;
 int n=(*e)->GetArrayLength(e,rom);
 jbyte *p=(*e)->GetByteArrayElements(e,rom,NULL);
 if(!p)return JNI_FALSE;
 uint8_t *r=(uint8_t*)p;
 slot=id;
 switch(id){
 case 51:case 52:state=v7_state;size=v7_open(r,n);break;
 case 53:case 54:state=watch_state;size=watch_open(r,n,id)?watch_size():0;break;
 case 55:state=ura_state;size=ura_open(r,n);break;
 case 56:state=mini_state;size=mini_open(r,n);break;
 default:size=0;
 }
 (*e)->ReleaseByteArrayElements(e,rom,p,JNI_ABORT);
 return size>0;
}
JNIEXPORT jint JNICALL API(length)(JNIEnv *e,jclass c){
 return state==watch_state?watch_size():size;
}
JNIEXPORT jboolean JNICALL API(transfer)(JNIEnv *e,jclass c,jbyteArray bytes,jboolean load){
 if(!bytes||!size)return JNI_FALSE;
 int n=(*e)->GetArrayLength(e,bytes);
 jbyte *p=(*e)->GetByteArrayElements(e,bytes,NULL);
 if(!p)return JNI_FALSE;
 int ok=state((uint8_t*)p,n,load);
 (*e)->ReleaseByteArrayElements(e,bytes,p,load?JNI_ABORT:0);
 return ok!=0;
}
JNIEXPORT jint JNICALL API(step)(JNIEnv *e,jclass c,jint ms){
 if(!size||ms<=0||ms>64)return -1;
 uint8_t lcd[1498]={0};
 int16_t pcm[2048]={0};
 int n=ms*32;
 switch(slot){
 case 51:case 52:
  if(!v7_frame(ms,0,lcd,pcm))return -1;
  return lcd[1497]?4:0;
 case 55:ura_step(ms,0,lcd,pcm);return lcd[969]?4:0;
 case 56:mini_step(ms,0,NULL,pcm);break;
 default:n=watch_step(ms,0,NULL,pcm);break;
 }
 if(n<0||n>2048)return -1;
 int lo=32767,hi=-32768;
 for(int i=0;i<n;i++){if(pcm[i]<lo)lo=pcm[i];if(pcm[i]>hi)hi=pcm[i];}
 return hi-lo>=512?5:0;
}
