#include <assert.h>
#include <stdio.h>
#include <string.h>
enum{NDSP_WBUF_QUEUED=1,NDSP_WBUF_PLAYING=2};
typedef struct{int status,nsamples;short*data_vaddr;}ndspWaveBuf;
static ndspWaveBuf waves[5];static short samples[1280],*pcm=samples;
static int slot,idx,phase,paused,muted;
#define ndspChnWaveBufClear(n) ((void)0)
#define DSP_FlushDataCache(p,n) ((void)0)
static void ndspChnWaveBufAdd(int n,ndspWaveBuf*w){
 assert(!w->status&&w->nsamples==256);w->status=1;
 for(int i=0;i<256;i++)assert(w->data_vaddr[i]>=-2880&&w->data_vaddr[i]<=2880);
}
#include "audio.inc"
int main(void){
 int read=0;
 for(int ms=0;ms<60000;ms++){
  int hz=ms%250<160?880:0;
  if(ms%11==0){audio(hz);audio_reserve(hz);}
  if(ms%16==15){assert(waves[read].status);waves[read].status=0;read=(read+1)%5;}
 }
 audio_reset();assert(!gain&&!idx&&!phase);
 puts("PASS 60 seconds, 11ms guest intervals and 16ms playback blocks");
}
