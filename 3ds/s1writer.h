/* Snapshots are encoded on the emulator thread. Only immutable bytes go
   to the writer. Close, explicit save and a new cart all join the writer
   before touching paths or rotating the backup. */
#pragma once
int s1_save(void);
#if defined(_WIN32) || defined(__ANDROID__) || defined(__APPLE__)
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <process.h>
static HANDLE writer;
#else
#include <pthread.h>
static pthread_t writer;
#endif
static struct {
 uint8_t *bytes;
 size_t length,capacity;
 int pending,result;
} job;
static int buffer_write(void *ctx,const void *data,uint32_t len){
 (void)ctx;
 if(!len)return 0;
 if(len>16777216u-job.length)return 1;
 size_t needed=job.length+len;
 if(needed>job.capacity){
  size_t cap=job.capacity?job.capacity:262144u;
  while(cap<needed)cap*=2;
  void *newbuf=realloc(job.bytes,cap);
  if(!newbuf)return 1;
  job.bytes=newbuf;job.capacity=cap;
 }
 memcpy(job.bytes+job.length,data,len);job.length=needed;
 return 0;
}
#ifdef _WIN32
static unsigned __stdcall write_job(void *ctx)
#else
static void *write_job(void *ctx)
#endif
{
 (void)ctx;
 FILE *f=fopen(tmp,"wb");
 job.result=0;
 if(f){
  int ok=fwrite(job.bytes,1,job.length,f)==job.length;
  job.result=!fclose(f)&&ok&&commit_s1();
 }
 free(job.bytes);job.bytes=NULL;job.length=job.capacity=0;
 return 0;
}
int s1_wait(void){
 if(!job.pending)return 1;
#ifdef _WIN32
 WaitForSingleObject(writer,INFINITE);CloseHandle(writer);
#else
 pthread_join(writer,NULL);
#endif
 job.pending=0;return job.result;
}
int s1_autosave(void){
 if(!extended)return s1_save();
 if(!s1_wait())return 0;
 if(!ex_save(buffer_write,NULL)){
  free(job.bytes);job.bytes=NULL;job.length=job.capacity=0;return 0;
 }
#ifdef _WIN32
 writer=(HANDLE)_beginthreadex(NULL,0,write_job,NULL,0,NULL);
 if(!writer)
#else
 if(pthread_create(&writer,NULL,write_job,NULL))
#endif
 {write_job(NULL);return job.result;}
 job.pending=1;
 return 1;
}
#else
int s1_wait(void){return 1;}
int s1_autosave(void){return s1_save();}
#endif
