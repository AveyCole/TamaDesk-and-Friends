// Build with gcc -O2 -fwhole-program tests/pix_sensor.c
// This fixture feeds two known frames into the same scanline interface
// used by the Android phone. No camera or firmware is required.
#define __ANDROID__ 1
#include "../extended/pix/pix_hw.c"
#include <assert.h>
PixState M;
static uint8_t out[CAM_BYTES],source[CAM_BYTES];
int arm_write(uint32_t addr,const uint8_t *p,uint32_t n){
 assert(addr+n<=CAM_BYTES);memcpy(out+addr,p,n);return 0;
}
void arm_irq(int n,int level){(void)n;(void)level;}
int main(void){
 io_set(CAP+0x114,CAM_BYTES);
 memset(source,46,CAM_BYTES);
 pix_phone_camera(source);
 for(int i=0;i<240;i++){
  if(i==117){memset(source,178,CAM_BYTES);pix_phone_camera(source);}
  cap_line();
 }
 for(int i=0;i<CAM_BYTES;i++)assert(out[i]==46);
 M.cap.ptr=0;
 for(int i=0;i<240;i++)cap_line();
 for(int i=0;i<CAM_BYTES;i++)assert(out[i]==178);
 assert(M.cap.frames==2);
 pix_phone_camera(NULL);assert(!M.camera);
 return 0;
}
