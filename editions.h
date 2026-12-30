#pragma once
#include <stdint.h>
#define VARIANT_FIRST 51
#define EXTRA_FIRST 68
#define CONSOLE_COUNT 72
#define DESK_COUNT 74
static inline int vintage_slot(int n){
 static const int hw[]={2,1,0,2,2,1,0,1,2,2,2,3,4,5,6,7,8};
 return n>=VARIANT_FIRST&&n<EXTRA_FIRST?hw[n-VARIANT_FIRST]:-1;
}
static inline int edition_bytes(int n){
 static const int lens[]={655360,786432,524288,98304,16777216,16777216};
 if(n>=EXTRA_FIRST&&n<DESK_COUNT)return lens[n-EXTRA_FIRST];
 return vintage_slot(n)<0?0:vintage_slot(n)<3?12288:16384;
}
int edition_boot(int id,const unsigned char *rom,int size,const char *path);
int edition_file(int id,const char *root,const char *name);
int edition_save(void);
void edition_close(void);
int edition_tick(int ms,int keys);
int edition_pcm(int16_t *dst,int count);
const uint16_t *edition_screen(void);
