/* Wii conversation view, in the same 320x240 coordinates as the pointer. */
typedef struct {char text[56];int mine,width,first,color;} BubbleLine;
static int bubbleText(int x,int y,const char *s,int limit){
 int start=x;
 for(;*s;s++){
  unsigned c=(unsigned char)*s;if(c<32||c>126)c='?';c-=32;
  if(x+nadv[c]>start+limit)break;
  for(int j=0;j<17;j++)for(int i=0;i<16;i++)
   if((nfont[c][j]>>i)&1)nbox(x+i,y+j,1,1,3,0);
  x+=nadv[c];
 }
 return x-start;
}
#include "chatfont.h"
static int chatSize=1;
static int chatHeight(void){static const int h[]={15,17,21,25,29};return h[chatSize];}
static int chatWidth(int index){return chatAdv[chatSize][index];}
static void messageText(int x,int y,const char *s){
 for(;*s;s++){
  int c=*s-32;
  for(int j=0;j<chatHeight();j++)for(int i=0;i<28;i++)
   if((chatFont[chatSize][c][j]>>i)&1)nbox(x+i,y+j,1,1,3,0);
  x+=chatWidth(c);
 }
}
static int cycleColor(void){
 FILE *out=fopen(FBASE "bubble.cfg","wb");if(!out)return 0;
 int next=(bubbleColor+1)%6,ok=fputc('0'+next,out)!=EOF;
 if(fclose(out)||!ok)return 0;
 bubbleColor=next;return 1;
}
static void loadChatSize(void){
 FILE *c=fopen(FBASE "bubble.cfg","rb");
 if(c){int i=fgetc(c)-'0';if(i>=0&&i<6)bubbleColor=i;fclose(c);}
 FILE *f=fopen(FBASE "chat-size.cfg","rb");
 if(f){int n=fgetc(f)-'0';if(n>=0&&n<5)chatSize=n;fclose(f);}
}
static int resizeChat(int delta){
 int n=chatSize+delta;
 if(n<0||n>4)return 0;
 chatSize=n;FILE *f=fopen(FBASE "chat-size.cfg","wb");
 if(f){fputc('0'+n,f);fclose(f);}
 return 1;
}
static int chatWrap(BubbleLine *out,int cap,const char *text,int mine){
 int n=0;
 while(*text&&n<cap){
  while(*text==' ')text++;
  if(!*text)break;
  BubbleLine *l=out+n;int len=0,width=0,space=-1,atSpace=0;
  const char *start=text,*resume=NULL;
  while(*text&&len<55){
   unsigned ch=(unsigned char)*text;
   if(ch<32||ch>126)ch='?';
   if(ch==' '){space=len;atSpace=width;resume=text+1;}
   if(width+chatWidth(ch-32)>204)break;
   l->text[len++]=ch;width+=chatWidth(ch-32);text++;
   while(((unsigned char)*text&192)==128)text++;
  }
  if(*text&&space>0){len=space;width=atSpace;text=resume;}
  if(text==start)break;
  l->text[len]=0;l->width=width;l->mine=mine;l->first=n==0;n++;
 }
 return n;
}
static int chatBubbles(int skip,int plaza){
 static BubbleLine lines[3600];int count=0;cJSON *msg;
 cJSON_ArrayForEach(msg,cJSON_GetObjectItemCaseSensitive(fdata,"messages")){
  int start=count;
  cJSON *tint=cJSON_GetObjectItemCaseSensitive(msg,"color");
  int color=cJSON_IsNumber(tint)&&tint->valueint>=0&&tint->valueint<6?6+tint->valueint:cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(msg,"mine"))?2:1;
  count+=chatWrap(lines+count,3600-count,fstr(msg,"text"),cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(msg,"mine")));
  for(int k=start;k<count;k++)lines[k].color=color;
 }
 nbox(14,41,292,139,5,13);
 nbox(298,52,3,117,0,1);
 if(!count){ftext(90,!fdata&&fbusy?"Opening chat...":plaza?"Welcome to Tama Plaza!":"Say hello!",-1);return 0;}
 int maxSkip=count-1,used=0,lineHeight=chatHeight();
 for(int i=0;i<count;i++){
  int h=lineHeight+(lines[i].first?12:0);if(used+h>138)break;
  used+=h;maxSkip=count-i-1;
 }
 if(skip>maxSkip)skip=maxSkip;
 if(maxSkip){
  int thumb=117*(count-maxSkip)/count;if(thumb<12)thumb=12;
  nbox(298,52+(117-thumb)*(maxSkip-skip)/maxSkip,3,thumb,3,1);
 }
 int last=count-skip,bottom=177;
 while(last>0&&bottom>=51+lineHeight){
  int first=last-1,wide=lines[first].width;
  while(first>0&&!lines[first].first&&bottom-lineHeight*(last-first+1)-8>=43){
   first--;if(lines[first].width>wide)wide=lines[first].width;
  }
  int h=(last-first)*lineHeight+8,w=wide+22,mine=lines[first].mine;
  if(w<36)w=36;
  int x=mine?291-w:26,y=bottom-h;
  nbox(x,y,w,h,lines[first].color,10);
  for(int k=0;k<5;k++)nbox(mine?x+w-3:x-4+k,bottom-7+k,7-k,1,lines[first].color,0);
  for(int i=first;i<last;i++)messageText(x+11,y+4+lineHeight*(i-first),lines[i].text);
  last=first;bottom=y-4;
 }


 return skip;
}
static void chatHeader(const char *label,int plaza,int menu){
 nbox(14,9,292,29,1,13);
 nbox(20,12,29,23,0,10);bubbleText(29,15,"<",15);
 bubbleText(57,15,plaza?"Tama Plaza   /   Public":label,204);
 {
  nbox(264,12,36,23,menu?4:0,10);
  for(int i=0;i<3;i++)nbox(272+8*i,22,4,4,3,1);
 }
}
static int chatOptions(int invite,const char *link,int pos,int confirm){
 int rows=invite<0?2:invite?4:3;
 static const char *colors[]={"Bubble: Rose","Bubble: Peach","Bubble: Lemon","Bubble: Mint","Bubble: Sky","Bubble: Lilac"};
 nbox(40,43,240,rows*32+13,1,15);nbox(43,46,234,rows*32+7,0,13);
 for(int i=0;i<rows;i++){
  const char *s=i==0?"Back to chat":i==1?colors[bubbleColor]:i==rows-1?(confirm?"A again to remove":"Remove friend"):
   *link=='j'?"Join V3":*link=='c'?"Cancel invitation":"Invite to V3";
  int y=52+i*32;if(i==1&&pos==1)nbox(49,y-2,222,31,3,12);
  nbox(52,y,216,27,i==1?6+bubbleColor:i==pos?4:i==rows-1?1:2,10);
  int w=0;for(const char *p=s;*p;p++)w+=nadv[*p-32];bubbleText(160-w/2,y+5,s,208);
 }
 return rows;
}
