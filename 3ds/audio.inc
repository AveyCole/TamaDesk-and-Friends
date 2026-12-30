int s1_pcm(int16_t*,int);
static int gain,previousHz,level;
static void audio(int hz){
 int16_t samples[32]={0};
 if(((current>=49&&current<51)||current>=68)&&!paused)(current>=68?edition_pcm:s1_pcm)(samples,32);
 if(!pcm)return;
 ndspWaveBuf*w=waves+slot;
 if(w->status==NDSP_WBUF_QUEUED||w->status==NDSP_WBUF_PLAYING)return;
 int on=hz>0&&hz<7900&&!muted&&!paused;
 if(on)previousHz=hz;
 for(int j=0;j<16;j++){
  if(((current>=49&&current<51)||current>=68)){
   pcm[256*slot+idx++]=muted||paused?0:(samples[j*2]+samples[j*2+1])/2;
   continue;
  }
  phase+=previousHz;if(phase>=16000)phase-=16000;
  if(on&&gain<32)gain++;else if(!on&&gain>0)gain--;
  int amplitude=gain*90;
  level=((phase<8000?amplitude:-amplitude)+level)/2;
  pcm[256*slot+idx++]=level;
 }
 if(idx==256){
  w->data_vaddr=pcm+slot*256;w->nsamples=256;
  DSP_FlushDataCache(w->data_vaddr,512);ndspChnWaveBufAdd(0,w);
  idx=0;slot=(slot+1)%5;
 }
}
static void audio_reset(void){
 if(pcm){ndspChnWaveBufClear(0);memset(waves,0,sizeof waves);}
 phase=level=gain=idx=slot=previousHz=0;
}
static void audio_reserve(int hz){
 if(!pcm)return;
 int queued=0;
 for(int i=0;i<5;i++)if(waves[i].status==NDSP_WBUF_QUEUED||waves[i].status==NDSP_WBUF_PLAYING)queued++;
 // Extend the current buzzer state only when less than two blocks remain.
 int needed=(2-queued)*16-idx/16;
 for(int i=0;i<needed;i++)audio(hz);
}
