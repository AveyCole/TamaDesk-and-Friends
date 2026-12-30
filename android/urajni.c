#include <jni.h>
#include "../ura.c"
#define API(n) Java_org_pocketv3_UraGame_##n
JNIEXPORT jint JNICALL API(init)(JNIEnv *e,jclass cls,jbyteArray bytes){
 if(!bytes||(*e)->GetArrayLength(e,bytes)!=524288)return 0;
 jbyte *p=(*e)->GetByteArrayElements(e,bytes,NULL);
 if(!p)return 0;
 int n=ura_open((uint8_t*)p,524288);
 (*e)->ReleaseByteArrayElements(e,bytes,p,JNI_ABORT);
 return n;
}
JNIEXPORT jboolean JNICALL API(snapshot)(JNIEnv *e,jclass cls,jbyteArray bytes,jboolean load){
 if(!bytes)return JNI_FALSE;
 int n=(*e)->GetArrayLength(e,bytes);
 jbyte *p=(*e)->GetByteArrayElements(e,bytes,NULL);
 if(!p)return JNI_FALSE;
 int ok=ura_state((uint8_t*)p,n,load);
 (*e)->ReleaseByteArrayElements(e,bytes,p,load?JNI_ABORT:0);
 return ok?JNI_TRUE:JNI_FALSE;
}
JNIEXPORT void JNICALL API(step)(JNIEnv *e,jclass cls,jint ms,jint mask,jbyteArray screen,jshortArray samples){
 if(!screen||!samples||ms<0||ms>64||(*e)->GetArrayLength(e,screen)<970||(*e)->GetArrayLength(e,samples)<ms*32)return;
 uint8_t lcd[970];int16_t pcm[2048];
 ura_step(ms,mask,lcd,pcm);
 (*e)->SetByteArrayRegion(e,screen,0,970,(jbyte*)lcd);
 if(ms)(*e)->SetShortArrayRegion(e,samples,0,ms*32,pcm);
}
