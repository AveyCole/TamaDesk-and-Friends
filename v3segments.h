/* Ten independent hardware segments, in left-to-right order on each row. */
#include "v3symbols.h"
static const unsigned char segment_bits[10]={7,8,9,10,11,51,50,49,48,47};
static inline int segment_active(const unsigned char *v,int mode,int i){
 int k=segment_bits[i];
 return mode==2||(mode==1&&((v[k>>3]>>(k&7))&1));
}
static inline unsigned short lcd_ink(int a){
 int r=25-(22*a+127)/255,g=52-(43*a+127)/255,b=19-(13*a+127)/255;
 return (unsigned short)((r<<11)|(g<<5)|b);
}

static inline unsigned short segment_ink(int a,int lit){
 return lcd_ink(lit?a:(a*61+127)/255);
}
/* Match Android and desktop. Keep P1 artwork independent. */
static inline unsigned short v3_ink(int a,int lit){
 return lcd_ink(lit?a:(a*55+127)/255);
}
