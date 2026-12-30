#include <jni.h>
#include "../extended/smart_bridge.c"

#define API(n) Java_org_pocketv3_SmartGame_##n
JNIEXPORT jboolean JNICALL API(init)(JNIEnv *e,jclass cls,jbyteArray bytes,jint model){
 if(!bytes)return JNI_FALSE;
 int n=(*e)->GetArrayLength(e,bytes);
 jbyte *p=(*e)->GetByteArrayElements(e,bytes,NULL);
 if(!p)return JNI_FALSE;
 int ok=watch_open((uint8_t*)p,n,model);
 (*e)->ReleaseByteArrayElements(e,bytes,p,JNI_ABORT);
 return ok?JNI_TRUE:JNI_FALSE;
}
JNIEXPORT jint JNICALL API(size)(JNIEnv *e,jclass cls){return watch_size();}
JNIEXPORT jboolean JNICALL API(snapshot)(JNIEnv *e,jclass cls,jbyteArray bytes,jboolean load){
 if(!bytes)return JNI_FALSE;
 int n=(*e)->GetArrayLength(e,bytes);
 jbyte *p=(*e)->GetByteArrayElements(e,bytes,NULL);
 if(!p)return JNI_FALSE;
 int ok=watch_state((uint8_t*)p,n,load);
 (*e)->ReleaseByteArrayElements(e,bytes,p,load?JNI_ABORT:0);
 return ok?JNI_TRUE:JNI_FALSE;
}
JNIEXPORT jint JNICALL API(step)(JNIEnv *e,jclass cls,jint ms,jint keys,jshortArray pixels,jshortArray samples){
 static uint16_t frame[128*128];
 static int16_t pcm[2048];
 if(!pixels||!samples||(*e)->GetArrayLength(e,pixels)<16384||(*e)->GetArrayLength(e,samples)<2048)return 0;
 int n=watch_step(ms,keys,frame,pcm);
 if(n<0)return 0;
 (*e)->SetShortArrayRegion(e,pixels,0,16384,(jshort*)frame);
 if(n)(*e)->SetShortArrayRegion(e,samples,0,n,pcm);
 return n;
}
