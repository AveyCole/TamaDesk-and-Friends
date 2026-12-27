#include "fitart.h"
static void draw_fit(u32 *dst,Fit v,int side){
 int l,t,r,b;bounds(v,&l,&t,&r,&b);
 u32 colors[sizeof palette/3];
 for(int i=0;i<(int)(sizeof palette/3);i++)colors[i]=yuv(palette[i][0],palette[i][1],palette[i][2]);
 u32 bg=yuv(52,49,95),line=yuv(161,238,221),gold=yuv(255,210,93),grid=yuv(73,67,119);
 for(int y=0;y<height;y++)for(int x=0;x<width;x+=2){
  int i=(x-width/2)+180,j=y*480/height-152;
  u32 color=0x10801080;
  if(x>=l&&x<r&&y>=t&&y<b){
   color=((x-l)%40<2||(y-t)%40<2)?grid:bg;
   if(x<l+4||y<t+4||x>=r-4||y>=b-4)color=line;
   if((!side&&x<l+54&&y<t+54&&(x<l+10||y<t+10))||
      (side==1&&x>=r-54&&y>=b-54&&(x>=r-10||y>=b-10)))color=gold;
  }
  if(i>=0&&i<359&&j>=0&&j<176){
   const unsigned char *q=cards[side]+360*j+i;
   u32 a=colors[q[0]],z=colors[q[1]];
   color=(a&0xff000000u)|(z&0xff00u)|((((a&0xff00ffu)+(z&0xff00ffu))>>1)&0xff00ffu);
  }
  *dst++=color;
 }
}
