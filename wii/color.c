#include "t18/t18soc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t *flash;
static uint8_t changed[2048];
static tg18_t *toy;
uint8_t t18_flash_rd(uint32_t a){return flash[a&0x7fffff];}
void t18_flash_prog(uint32_t a,uint8_t v){a&=0x7fffff;changed[a>>12]=1;flash[a]&=v;}
void t18_flash_erase(uint32_t a,uint32_t n){a&=0x7fffff;if(n>0x800000-a)return;memset(flash+a,255,n);for(uint32_t i=0;i<n;i+=4096)changed[(a+i)>>12]=1;}
static int color_init(uint8_t*cart){
 flash=cart;t18_sram=calloc(1,T18_SRAM_SIZE);toy=calloc(1,tg18_struct_size());if(!toy||!t18_sram)return 0;
 for(int i=0;i<128;i++)t18_fblk[i]=flash+(i<<16);
 tg18_init(toy,flash,0x800000);tg18_set_time(toy,2026,1,1,9,0,0);return 1;
}
#ifdef TESTHOST
int main(int argc,char**argv){
 if(argc!=2)return 1;FILE*f=fopen(argv[1],"rb");uint8_t*r=malloc(0x800000);if(!f||fread(r,1,0x800000,f)!=0x800000||!color_init(r))return 2;fclose(f);
 for(int i=0;i<6000;i++){tg18_set_buttons(toy,i>=4000&&i<4150?2:0);tg18_run_us(toy,1000);
 if(i%1000==999){const uint16_t*px=tg18_picture(toy);unsigned h=0;for(int j=0;j<16384;j++)h=h*31u+px[j];printf("%s %d frames=%d hash=%08x power=%d\n",argv[1],i+1,tg18_picture_count(toy),h,tg18_power(toy));fflush(stdout);}}
 return 0;}
#endif
