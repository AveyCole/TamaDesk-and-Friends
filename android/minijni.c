#include <jni.h>
#include "../mini.c"
#define API(n) Java_org_pocketv3_MiniGame_##n
JNIEXPORT jint JNICALL API(init)(JNIEnv *e,jclass cls,jbyteArray bytes){
 if(!bytes||(*e)->GetArrayLength(e,bytes)!=98304)return 0;
 jbyte *p=(*e)->GetByteArrayElements(e,bytes,NULL);
 if(!p)return 0;
 int n=mini_open((uint8_t*)p,98304);
 (*e)->ReleaseByteArrayElements(e,bytes,p,JNI_ABORT);
 return n;
}
JNIEXPORT jboolean JNICALL API(snapshot)(JNIEnv *e,jclass cls,jbyteArray bytes,jboolean load){
 if(!bytes)return JNI_FALSE;
 int n=(*e)->GetArrayLength(e,bytes);
 jbyte *p=(*e)->GetByteArrayElements(e,bytes,NULL);
 if(!p)return JNI_FALSE;
 int ok=mini_state((uint8_t*)p,n,load);
 (*e)->ReleaseByteArrayElements(e,bytes,p,load?JNI_ABORT:0);
 return ok?JNI_TRUE:JNI_FALSE;
}
JNIEXPORT void JNICALL API(step)(JNIEnv *e,jclass cls,jint ms,jint mask,jbyteArray screen,jshortArray samples){
 if(!screen||!samples||ms<0||ms>64||(*e)->GetArrayLength(e,screen)<256||(*e)->GetArrayLength(e,samples)<ms*32)return;
 uint8_t lcd[256];int16_t pcm[2048];
 mini_step(ms,mask,lcd,pcm);
 (*e)->SetByteArrayRegion(e,screen,0,256,(jbyte*)lcd);
 if(ms)(*e)->SetShortArrayRegion(e,samples,0,ms*32,pcm);
}
