#include <jni.h>
#define __declspec(x)
#include "../Portable.c"
#define JNI(name) Java_org_pocketv3_ColorGame_##name
JNIEXPORT jint JNICALL JNI(boot)(JNIEnv *env,jclass c,jbyteArray bytes){
 if(!bytes||(*env)->GetArrayLength(env,bytes)!=8388608)return 0;
 jbyte *data=(*env)->GetByteArrayElements(env,bytes,NULL);
 if(!data)return 0;
 int ok=initPet((unsigned char*)data);
 (*env)->ReleaseByteArrayElements(env,bytes,data,JNI_ABORT);
 return ok;
}
JNIEXPORT jint JNICALL JNI(step)(JNIEnv *env,jclass c,jint ms,jint mask){
 if(!toy||ms<=0||ms>1000)return 0;
 tg18_set_buttons(toy,mask);tg18_run_us(toy,ms*1000);
 return tg18_tone_hz(toy);
}
JNIEXPORT void JNICALL JNI(picture)(JNIEnv *env,jclass c,jintArray out){
 if(!toy||!out||(*env)->GetArrayLength(env,out)!=16384)return;
 if(tg18_picture_count(toy))memcpy(frame,tg18_picture(toy),sizeof frame);
 jint *pixels=(*env)->GetIntArrayElements(env,out,NULL);if(!pixels)return;
 for(int i=0;i<16384;i++){unsigned v=frame[i];pixels[i]=0xff000000u|((v&0xf800)<<8)|((v&0x7e0)<<5)|((v&31)<<3);}
 (*env)->ReleaseIntArrayElements(env,out,pixels,0);
}
JNIEXPORT jbyteArray JNICALL JNI(freeze)(JNIEnv *env,jclass c){
 if(!toy)return NULL;
 int size=freezePet(NULL);jbyteArray out=(*env)->NewByteArray(env,size);
 if(!out)return NULL;
 jbyte *data=(*env)->GetByteArrayElements(env,out,NULL);if(!data)return NULL;
 freezePet((unsigned char*)data);
 (*env)->ReleaseByteArrayElements(env,out,data,0);return out;
}
JNIEXPORT jint JNICALL JNI(thaw)(JNIEnv *env,jclass c,jbyteArray bytes){
 if(!toy||!bytes)return 0;
 int size=(*env)->GetArrayLength(env,bytes);
 jbyte *data=(*env)->GetByteArrayElements(env,bytes,NULL);if(!data)return 0;
 int ok=thawPet((unsigned char*)data,size);
 (*env)->ReleaseByteArrayElements(env,bytes,data,JNI_ABORT);return ok;
}
JNIEXPORT void JNICALL JNI(elapse)(JNIEnv *env,jclass c,jlong seconds,jboolean sanrio){
 if(!toy)return;
 tg18_set_keep_awake(toy,sanrio);
 tg18_set_buttons(toy,0);
 if(seconds>0)tg18_advance_offline(toy,seconds);
}
JNIEXPORT jint JNICALL JNI(clockSeconds)(JNIEnv *env,jclass c){
 int parts[6];tg18_get_time(toy,parts);
 return (parts[3]*60+parts[4])*60+parts[5];
}
