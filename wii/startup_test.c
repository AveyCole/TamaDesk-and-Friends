#include <stdio.h>
#include <assert.h>
#include <stdbool.h>
#include <string.h>
#include <stdint.h>
typedef unsigned char u8;
typedef unsigned short u16;
typedef int s32,lwp_t;
static int nready,starts,joins,dhcp,usbCalls;
static void *(*task)(void*);
int if_config(char *ip,void *a,void *b,bool d,int n){return dhcp;}
static int LWP_CreateThread(int *t,void *(*fn)(void*),void *a,void *s,int n,int p){task=fn;starts++;return 0;}
static void LWP_JoinThread(int t,void *p){joins++;}
#define __sync_synchronize() ((void)0)
#define FB_A 1
#define FB_B 2
#define FB_UP 4
#define FB_DOWN 8
#include "wifi.inc"
#include "usbkeys.inc"
s32 KEYBOARD_Init(keyPressCallback cb){usbCalls++;return 0;}
s32 KEYBOARD_GetEvent(keyboard_event *e){return 0;}
int main(void){
 for(int i=0;i<3600;i++){assert(wifiPoll()==0);kbPoll(0);}
 assert(starts==1&&!joins&&!usbCalls);
 dhcp=-1;task(NULL);assert(wifiPoll()==-1&&!nready&&joins==1);
 dhcp=0;assert(wifiPoll()==0);task(NULL);assert(wifiPoll()==1&&nready&&joins==2);
 assert(wifiPoll()==1&&starts==2&&!usbCalls);
 kbPoll(1);for(int i=0;i<3600;i++)kbPoll(0);
 assert(starts==3&&joins==2&&!usbReady);task(NULL);kbPoll(0);
 assert(usbReady&&usbCalls==1&&joins==3);
 puts("PASS 3600 pending frames, no startup USB, network retry, asynchronous keyboard");
}
