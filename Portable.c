#include "wii/color.c"
#ifdef __TINYC__
int __builtin_popcount(unsigned x){int n=0;while(x){x&=x-1;n++;}return n;}
int __builtin_ctz(unsigned x){int n=0;if(!x)return 32;while(!(x&1)){n++;x>>=1;}return n;}
#endif
#define API __declspec(dllexport) int
static uint16_t frame[16384];
API initPet(unsigned char* src){
 free(toy);free(t18_sram);free(flash);toy=NULL;t18_sram=NULL;flash=NULL;
 memset(changed,0,sizeof changed);memset(frame,0,sizeof frame);
 uint8_t *rom=malloc(8388608);if(!rom)return 0;
 memcpy(rom,src,8388608);return color_init(rom);}
API tickPet(int ms,int buttons,int *out){
 tg18_set_buttons(toy,buttons);tg18_run_us(toy,ms*1000);
 if(tg18_picture_count(toy))memcpy(frame,tg18_picture(toy),sizeof frame);
 for(int i=0;i<16384;i++){unsigned v=frame[i];out[i]=0xff000000u|((v&0xf800)<<8)|((v&0x7e0)<<5)|((v&31)<<3);}
 return tg18_tone_hz(toy);}
API freezePet(unsigned char*buf){
 int n=tg18_state_size(toy);int total=n+T18_SRAM_SIZE+2048+sizeof frame;
 for(int i=0;i<2048;i++)if(changed[i])total+=4096;
 if(!buf)return total;
 tg18_save_state(toy,(uint8_t*)buf,n);
 memcpy(buf+n,t18_sram,T18_SRAM_SIZE);n+=T18_SRAM_SIZE;
 memcpy(buf+n,frame,sizeof frame);n+=sizeof frame;memcpy(buf+n,changed,2048);n+=2048;
 for(int i=0;i<2048;i++)if(changed[i]){memcpy(buf+n,flash+4096*i,4096);n+=4096;}
 return n;}
API thawPet(unsigned char*buf,int len){
 int n=tg18_state_size(toy),min=n+165888;
 if(len<min)return 0;int total=min;
 for(int i=0;i<2048;i++)if(buf[min-2048+i])total+=4096;
 int ok=total==len&&tg18_load_state(toy,(uint8_t*)buf,n)>=0;
 if(ok){memcpy(t18_sram,buf+n,T18_SRAM_SIZE);n+=T18_SRAM_SIZE;memcpy(frame,buf+n,sizeof frame);n+=sizeof frame;
 memcpy(changed,buf+n,2048);n+=2048;
 for(int i=0;i<2048;i++)if(changed[i]){memcpy(flash+4096*i,buf+n,4096);n+=4096;}}
return ok;}
