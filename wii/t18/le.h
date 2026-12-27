#ifndef POCKET_LE
#define POCKET_LE
#include <stdint.h>
static inline uint32_t getle(const uint8_t *p,unsigned n){
 uint32_t x=p[0];if(n>1)x|=(uint32_t)p[1]<<8;if(n==4)x|=(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;return x;
}
static inline void putle(uint8_t *p,uint32_t x,unsigned n){
 for(unsigned i=0;i<n;i++)p[i]=x>>(8*i);
}
#endif
