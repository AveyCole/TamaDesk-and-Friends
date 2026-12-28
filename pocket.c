#include <stddef.h>
#ifdef __TINYC__
#define __builtin_offsetof(t,m) offsetof(t,m)
#endif
#define V3_IRQ_CLD 1
#include "v3cpu.c"
#include "v3lcd.inc"
#ifdef __ANDROID__
#define API
#else
#define API __declspec(dllexport)
#endif
static uint8_t cart[524288];
API int boot(const uint8_t *data,int length){
 if(length!=sizeof cart)return 0;
 memcpy(cart,data,length); v3_init(cart,length); return v3_state_size();
}
API int advance(int ms,int buttons,uint8_t *pixels){
 static const int icons[]={7,8,9,10,11,51,50,49,48,47};
 v3_set_keys(buttons&7);
 if(ms>0 && ms<=1000)v3_run((uint64_t)ms*512000);
 int mode; const uint8_t *v=v3_vram(&mode);
 for(int i=0;i<970;i++){
 int k=i<960?V3_LCD[i/32][i%32]:icons[i-960];
 pixels[i]=mode==2||(mode==1&&((v[k/8]>>(k%8))&1));
 }
 return v3_tone_hz();
}
API int snapshot(uint8_t *data,int length,int load){
 if(length!=v3_state_size())return 0;
 if(load)return v3_state_load(data,length);
 v3_state_save(data);return 1;
}

API int transmit(uint8_t *dst,int max){return max>0&&max<=64?v3_ir_tx(dst,max):0;}
API int receive(const uint8_t *src,int n){if(n<=0||n>64-S.ir_rxn)return 0;v3_ir_rx(src,n);return n;}



#include "v3segments.h"
#include "3ds/v3_lid.h"
// Call from the same thread that advances the machine.
static V3Watch petWatch;
API int careCall(uint64_t now){
 return signal_event(&petWatch,read_signals(),now);
}
API void resetCare(void){memset(&petWatch,0,sizeof petWatch);}
