#include <jni.h>
#include <stdint.h>
int s1_open(int,const unsigned char*,int,const char*);
int s1_frame(int,int,uint32_t*);
int s1_save(void);
JNIEXPORT jint JNICALL Java_org_pocketv3_ColorGame_openS1(JNIEnv *env,jclass cls,jint id,jbyteArray bytes,jstring file){
 if(!bytes||!file)return 0;
 int n=(*env)->GetArrayLength(env,bytes);
 const char *path=(*env)->GetStringUTFChars(env,file,NULL);
 if(!path)return 0;
 jbyte *rom=(*env)->GetByteArrayElements(env,bytes,NULL);
 int ok=rom&&s1_open(id,(const unsigned char*)rom,n,path);
 if(rom)(*env)->ReleaseByteArrayElements(env,bytes,rom,JNI_ABORT);
 (*env)->ReleaseStringUTFChars(env,file,path);
 return ok;
}
JNIEXPORT jint JNICALL Java_org_pocketv3_ColorGame_runS1(JNIEnv *env,jclass cls,jint ms,jint keys,jintArray frame){
 if(!frame)return s1_frame(ms,keys,NULL);
 if((*env)->GetArrayLength(env,frame)!=16384)return 0;
 jint *pixels=(*env)->GetIntArrayElements(env,frame,NULL);
 if(!pixels)return 0;
 int hz=s1_frame(ms,keys,(uint32_t*)pixels);
 (*env)->ReleaseIntArrayElements(env,frame,pixels,0);return hz;
}
JNIEXPORT jint JNICALL Java_org_pocketv3_ColorGame_saveS1(JNIEnv *env,jclass cls){return s1_save();}
