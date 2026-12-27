#include "menu.h"
static void paint_menu(u32 *dst,const u8 *found,int cur){
 int ids[COUNT_TAMA],n=0,pos=0;
 for(int i=0;i<COUNT_TAMA;i++)if(found[i]){if(i==cur)pos=n;ids[n++]=i;}
 int start=pos-2;
 if(start>n-5)start=n-5;
 if(start<0)start=0;
 u32 colors[sizeof palette/3];
 for(int i=0;i<(int)(sizeof palette/3);i++)colors[i]=yuv(palette[i][0],palette[i][1],palette[i][2]);
 for(int y=0;y<height;y++){
  int v=y*480/height,row=(v-133)/50;
  const u8 *line=art+v*640,*label=NULL;
  if(v>=133&&row<5&&start+row<n){
   int id=ids[start+row];
   label=art+640*480+((id+(id==cur?COUNT_TAMA:0))*50+(v-133)%50)*484;
  }
  for(int x=0;x<width;x+=2){
   int i=x*640/width,j=(x+1)*640/width;
   u32 a=colors[label&&i>=78&&i<562?label[i-78]:line[i]];
   u32 b=colors[label&&j>=78&&j<562?label[j-78]:line[j]];
   *dst++=(a&0xff000000u)|(b&0xff00u)|((((a&0xff00ffu)+(b&0xff00ffu))>>1)&0xff00ffu);
  }
 }
}

