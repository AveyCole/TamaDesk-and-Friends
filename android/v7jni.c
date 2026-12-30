#include <jni.h>
#include "../v7/bridge.c"

#define API(name) Java_org_pocketv3_V7Game_##name
JNIEXPORT jint JNICALL API(open)(JNIEnv *e,jclass cls,jbyteArray romBytes){
 if(!romBytes)return 0;
 int n=(*e)->GetArrayLength(e,romBytes);
 jbyte *p=(*e)->GetByteArrayElements(e,romBytes,NULL);
 if(!p)return 0;
 int size=v7_open((uint8_t*)p,n);
 (*e)->ReleaseByteArrayElements(e,romBytes,p,JNI_ABORT);
 return size;
}
JNIEXPORT jboolean JNICALL API(state)(JNIEnv *e,jclass cls,jbyteArray bytes,jboolean load){
 if(!bytes)return JNI_FALSE;
 int n=(*e)->GetArrayLength(e,bytes);
 jbyte *p=(*e)->GetByteArrayElements(e,bytes,NULL);
 if(!p)return JNI_FALSE;
 int ok=v7_state((uint8_t*)p,n,load);
 (*e)->ReleaseByteArrayElements(e,bytes,p,load?JNI_ABORT:0);
 return ok?JNI_TRUE:JNI_FALSE;
}
JNIEXPORT void JNICALL API(frame)(JNIEnv *e,jclass cls,jint ms,jint mask,jbyteArray screen,jshortArray audio){
 if(!screen||!audio||ms<0||ms>64||(*e)->GetArrayLength(e,screen)<1498||(*e)->GetArrayLength(e,audio)<ms*32)return;
 uint8_t lcd[1498];
 int16_t pcm[2048];
 if(!v7_frame(ms,mask,lcd,pcm))return;
 (*e)->SetByteArrayRegion(e,screen,0,1498,(jbyte*)lcd);
 if(ms)(*e)->SetShortArrayRegion(e,audio,0,ms*32,pcm);
}
JNIEXPORT void JNICALL API(icons)(JNIEnv *e,jclass cls,jintArray rows){
 if(!rows||(*e)->GetArrayLength(e,rows)<200)return;
 uint32_t data[200];v7_icons(data);
 (*e)->SetIntArrayRegion(e,rows,0,200,(jint*)data);
}
