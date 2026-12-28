/* Wii USB HID input. libwiikeyboard owns device discovery and modifier state. */
#include <wiikeyboard/keyboard.h>
static int usbReady,usbFirst;
static int usbRead(void){
 if(usbFirst){int c=usbFirst;usbFirst=0;return c;}
 keyboard_event e;
 while(usbReady&&KEYBOARD_GetEvent(&e)>0){
  if(e.type!=KEYBOARD_PRESSED||(e.modifiers&(MOD_ANYCONTROL|MOD_ANYMETA)))continue;
  int c=e.symbol;
  if(c==KS_KP_Enter)return KS_Return;
  if(c>=KS_KP_0&&c<=KS_KP_9)return '0'+c-KS_KP_0;
  if(c==KS_KP_Decimal)return '.';
  if((c>=32&&c<=126)||c==KS_Escape||c==KS_Return||c==KS_BackSpace||c==KS_Up||c==KS_Down)return c;
 }
 return 0;
}
static int usbNavigate(int key,int compose){
 if(key)return key;
 int c=usbRead();
 if(c==KS_Escape)return FB_B;
 if(c==KS_Up)return FB_UP;
 if(c==KS_Down)return FB_DOWN;
 if(compose&&((c>=32&&c<=126)||c==KS_BackSpace)){usbFirst=c;return FB_A;}
 return c==KS_Return?FB_A:0;
}
static int usbEdit(char *text,int digits,int name,int *changed){
 int c;
 while((c=usbRead())!=0){
  size_t n=strlen(text);
  if(c==KS_Escape){text[0]=0;return 0;}
  if(c==KS_Return){
   if(name||(digits?n==12:n>strspn(text," ")))return 1;
  }else if(c==KS_BackSpace){
   if(n){text[n-1]=0;*changed=1;}
  }else if(c>=32&&c<=126&&n<(name?16:digits?12:120)){
   if(digits&&(c<'0'||c>'9'))continue;
   if(name&&!strchr("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .!?",c))continue;
   text[n]=c;text[n+1]=0;*changed=1;
  }
 }
 return -1;
}
#ifndef CHAT_TEST
/* Never probe a USB disk just because someone opened the Friends screen. */
static lwp_t kbThread;
static unsigned char kbStack[32768] __attribute__((aligned(32)));
static volatile int kbDone;
static int kbPending,kbResult,kbFailed;
static void *kbSetup(void *unused){
 kbResult=KEYBOARD_Init(NULL);
 __sync_synchronize();kbDone=1;return NULL;
}
static void kbPoll(int start){
 if(kbPending&&kbDone){
  LWP_JoinThread(kbThread,NULL);kbPending=0;
  usbReady=kbResult==0;kbFailed=!usbReady;
 }
 if(start&&!usbReady&&!kbPending){
  kbDone=kbFailed=0;
  kbPending=LWP_CreateThread(&kbThread,kbSetup,NULL,kbStack,sizeof kbStack,62)==0;
  kbFailed=!kbPending;
 }
}
#endif
