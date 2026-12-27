#include <jni.h>
extern int classic_boot(const unsigned char*,int,int);
extern int classic_tick(int,int,unsigned char*);
extern int classic_state(unsigned char*,int,int);
#define JAVA(f) Java_org_pocketclassic_Main_##f
JNIEXPORT jint JNICALL JAVA(start)(JNIEnv *e,jclass c,jbyteArray data,jint id){
 int n=(*e)->GetArrayLength(e,data);jbyte *p=(*e)->GetByteArrayElements(e,data,0);int r=classic_boot((unsigned char*)p,n,id);(*e)->ReleaseByteArrayElements(e,data,p,JNI_ABORT);return r;}
JNIEXPORT jint JNICALL JAVA(tick)(JNIEnv *e,jclass c,jint ms,jint buttons,jbyteArray pixels){
 unsigned char p[520];int hz=classic_tick(ms,buttons,p);(*e)->SetByteArrayRegion(e,pixels,0,520,(jbyte*)p);return hz;}
JNIEXPORT jint JNICALL JAVA(state)(JNIEnv *e,jclass c,jbyteArray data,jint load){
 int n=(*e)->GetArrayLength(e,data);jbyte *p=(*e)->GetByteArrayElements(e,data,0);int r=classic_state((unsigned char*)p,n,load);(*e)->ReleaseByteArrayElements(e,data,p,0);return r;}
