/* One outstanding DHCP request, even after leaving and reopening Friends.
   Only the UI thread publishes nready. Do not wait for an unfinished worker. */
static lwp_t wifiThread;
static unsigned char wifiStack[32768] __attribute__((aligned(32)));
static volatile int wifiDone;
static int wifiPending,wifiResult;
static void *wifiConfigure(void *unused){
 char ip[32];
 wifiResult=if_config(ip,NULL,NULL,true,5)>=0;
 __sync_synchronize();wifiDone=1;return NULL;
}
static int wifiPoll(void){
 if(nready)return 1;
 if(!wifiPending){
  wifiDone=0;
  if(LWP_CreateThread(&wifiThread,wifiConfigure,NULL,wifiStack,sizeof wifiStack,62)!=0)return -1;
  wifiPending=1;
 }
 if(!wifiDone)return 0;
 LWP_JoinThread(wifiThread,NULL);wifiPending=0;
 nready=wifiResult;
 return nready?1:-1;
}
