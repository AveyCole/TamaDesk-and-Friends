#include "sides.h"
static int bezel_on;
static const int widths[]={640,576,432,384,320};
static const int heights[]={480,432,432,384,320};
static void read_bezel(void){
 FILE *f=fopen(ROOT "bezel.cfg","rb");
 if(f){int c=fgetc(f);bezel_on=c>='1'&&c<='4'?c-'0':0;fclose(f);}
}
static void cycle_bezel(int step){
 if(!scale)return;
 bezel_on=(bezel_on+step+5)%5;
 FILE *f=fopen(ROOT "bezel.cfg","wb");
 if(f){fputc('0'+bezel_on,f);fclose(f);}
}
static void paint_sides(u32 *dst){
 if(!scale||!bezel_on)return;
 const unsigned short (*sides)[240][80]=themes[bezel_on-1];
 int margin=(width-((widths[scale]*width/640)&~3))/2;
 int w=margin-4;
 if(w>144)w=144;
 if(w<=0)return;
 int h=w*3*height/480;
 int pad=((margin-w)/2)&~1;
 u32 pink=lut[sides[0][0][0]];
 for(int y=0;y<height;y++){
  u32 *line=dst+y*width/2;
  int top=(height-h)/2;
  int inset=(height-heights[scale]*height/480)/2;
  if(y<inset||y>=inset+heights[scale]*height/480)for(int x=margin/2;x<(width-margin)/2;x++)line[x]=pink;
  if(y<top||y>=top+h){
   for(int x=0;x<width/2;x++)line[x]=pink;
   continue;
  }
  int sy=(y-top)*240/h;
  for(int side=0;side<2;side++){
   u32 *q=line+(side?(width-margin)/2:0);
   for(int x=0;x<margin;x+=2){
    int i=x-pad;
    if(i<0||i>=w){q[x/2]=pink;continue;}
    u32 a=lut[sides[side][sy][80*i/w]],b=lut[sides[side][sy][80*(i+1)/w]];
    q[x/2]=(a&0xff000000u)|(b&0xff00u)|((((a&0xff00ffu)+(b&0xff00ffu))>>1)&0xff00ffu);
   }
  }
 }
}



static void toggle_bezel(void){cycle_bezel(1);}
