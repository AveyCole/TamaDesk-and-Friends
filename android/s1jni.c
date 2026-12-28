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

int s1_autosave(void);
JNIEXPORT jint JNICALL Java_org_pocketv3_ColorGame_autoSaveS1(JNIEnv *env,jclass cls){return s1_autosave();}

void pix_phone_camera(const uint8_t *);
JNIEXPORT void JNICALL Java_org_pocketv3_ColorGame_sensor(JNIEnv *env,jclass cls,jbyteArray data){
 if(!data){pix_phone_camera(NULL);return;}
 if((*env)->GetArrayLength(env,data)!=320*240*2)return;
 jbyte *p=(*env)->GetByteArrayElements(env,data,NULL);
 if(!p)return;
 pix_phone_camera((const uint8_t *)p);
 (*env)->ReleaseByteArrayElements(env,data,p,JNI_ABORT);
}

int s1_pcm(int16_t*,int);
JNIEXPORT void JNICALL Java_org_pocketv3_ColorGame_readPixAudio(JNIEnv *env,jclass cls,jshortArray data,jint n){
 if(!data||n<=0||n>2048||n>(*env)->GetArrayLength(env,data))return;
 int16_t block[2048]={0};
 s1_pcm(block,n);
 (*env)->SetShortArrayRegion(env,data,0,n,block);
}
