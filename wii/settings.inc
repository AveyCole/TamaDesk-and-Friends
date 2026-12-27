#include "settings.h"
static u32 mixUI(u32 bg,u32 fg){
 const u32 m=0x00ff00ff;
 return ((((bg&m)+7*(fg&m))>>3)&m)|(((((bg>>8)&m)+7*((fg>>8)&m))>>3)&m)<<8;
}
static void cardUI(u32 *dst,int row,int point){
 int slots[]={scale,5+(scale?bezel_on:5),11+silent,13+point,15,16};
 u32 normal[256],active[256];
 for(int i=0;i<sizeof colorsUI/3;i++){
  const u8 *p=colorsUI[i];
  normal[i]=yuv(p[0],p[1],p[2]);
  active[i]=p[0]==212&&p[1]==243?yuv(255,207,91):normal[i];
 }
 for(int y=0;y<height;y++){
  int v=y*480/height-52;if(v<0||v>=376)continue;
  for(int x=0;x<width;x+=2){
   int u=x*640/width-120;if(u<0||u>=400)continue;
   int n=v>=68&&v<308&&u>=20&&u<380?(v-68)/40:-1;
   int id=n<0?settingsArt[v][u]:settingsArt[376+40*slots[n]+(v-68)%40][u-20];
   if(id==settingsArt[0][0])continue;
   u32 *at=dst+(y*width+x)/2;
   *at=mixUI(*at,n==row?active[id]:normal[id]);
  }
 }
}

#include "status.h"
static void statusUI(u32 *dst,int status){
 for(int y=0;y<34;y++)for(int x=0;x<256;x+=2){
  const unsigned short *p=status_pixels[status-1][y]+x;
  if(!p[0]||!p[1])continue;
  u32 a=lut[p[0]],b=lut[p[1]];
  dst[(height/4+y)*width/2+(width-256)/4+x/2]=(a&0xff000000u)|(b&0xff00u)|((((a&0xff00ffu)+(b&0xff00ffu))>>1)&0xff00ffu);
 }
}
