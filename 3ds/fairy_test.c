#include "color.c"
#include <time.h>
int main(int argc,char**argv){
 FILE*f=fopen(argv[1],"rb");uint8_t*r=malloc(0x800000);if(!f||fread(r,1,0x800000,f)!=0x800000||!color_init(r))return 2;fclose(f);
 for(int k=4;k<=8;k+=2){
 tg18_init(toy,flash,0x800000);tg18_set_cpu_k(toy,k);tg18_set_time(toy,2026,1,1,9,0,0);
 clock_t begin=clock();
 for(int i=0;i<24000;i++){
 int b=i<4000?0:((i%1000)<140?(i/1000%3==0?1:2):0);
 tg18_set_buttons(toy,b);tg18_run_us(toy,1000);
 if(i%1000==999){const uint16_t*px=tg18_picture(toy);unsigned h=0;for(int j=0;j<16384;j++)h=h*31u+px[j];printf("%d %d %d %08x %ld\n",k,i+1,tg18_picture_count(toy),h,(long)(clock()-begin));fflush(stdout);}}
 }
}
