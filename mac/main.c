#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dlfcn.h>
#include <pthread.h>
#include <dispatch/dispatch.h>
typedef void *Obj;
typedef struct {double x,y,w,h;} Rect;
static Obj (*cls)(const char*),(*sel)(const char*);
static void *msg;
#define M(o,s) ((Obj(*)(Obj,Obj))msg)(o,sel(s))
#define A(o,s,v) ((Obj(*)(Obj,Obj,Obj))msg)(o,sel(s),(Obj)(v))
#define B(o,s,v,w) ((Obj(*)(Obj,Obj,Obj,Obj))msg)(o,sel(s),(Obj)(v),(Obj)(w))
#define STR(s) A(cls("NSString"),"stringWithUTF8String:",s)
#define UTF(o) ((const char*)M(o,"UTF8String"))
#define NEW(c) M(M(cls(c),"alloc"),"init")
static Obj app,view,win;
static char root[1024],resources[1024];
static int live;
extern int beginGame(int,unsigned char*,int,const char*);
extern void saveGame(int);
extern int tickGame(int,int,unsigned char*,int*);
#include "models.h"
static void js(const char*s){B(view,"evaluateJavaScript:completionHandler:",STR(s),0);}
static void sendData(Obj data,const char *fn,int n){
 const char*encoded=data?UTF(A(data,"base64EncodedStringWithOptions:",0)):"";
 size_t size=strlen(encoded)+128;char *s=malloc(size);
 snprintf(s,size,"%s(%d,'%s')",fn,n,encoded);js(s);free(s);
}
static Obj blob(void*p,size_t n){return B(cls("NSData"),"dataWithBytes:length:",p,n);}
static int valid(Obj data,int n){
 if(!data||n<0||n>=20||(intptr_t)M(data,"length")!=sizes[n])return 0;
 unsigned char digest[32];char hex[65];
 typedef unsigned char*(*Hash)(const void*,unsigned,unsigned char*);
 Hash hash=(Hash)dlsym(RTLD_DEFAULT,"CC_SHA256");if(!hash)return 0;
 hash(M(data,"bytes"),sizes[n],digest);for(int i=0;i<32;i++)sprintf(hex+2*i,"%02X",digest[i]);
 return strcmp(hex,hashes[n])==0;
}
static Obj rom(int n){
 char path[1300];for(int j=0;j<2;j++){
  snprintf(path,sizeof path,"%s/%s",j?resources:root,names[n]);
  Obj data=A(cls("NSData"),"dataWithContentsOfFile:",STR(path));if(valid(data,n))return data;
 }return NULL;
}
static void command(Obj self,Obj cmd,Obj controller,Obj message){
 Obj body=M(message,"body");
 if(!A(body,"isKindOfClass:",cls("NSString")))return;
 const char *s=UTF(body);if(!s||!*s)return;
 int n=atoi(s+1);
 switch(s[0]){
 case 'L':{int bits=0;for(int i=0;i<20;i++)if(rom(i))bits|=1<<i;char line[64];snprintf(line,64,"library(%d)",bits);js(line);break;}
 case 'O':{
  Obj panel=M(cls("NSOpenPanel"),"openPanel");
  A(panel,"setAllowsMultipleSelection:",1);A(panel,"setTitle:",STR("Import Tamagotchi ROMs"));
  A(panel,"setAllowedFileTypes:",A(cls("NSArray"),"arrayWithObject:",STR("bin")));
  if((intptr_t)M(panel,"runModal")==1){
   Obj urls=M(panel,"URLs");int count=0,bits=0;
   for(long j=0;j<(long)M(urls,"count");j++){
    Obj url=A(urls,"objectAtIndex:",j);
    Obj data=A(cls("NSData"),"dataWithContentsOfURL:",url);
    for(int i=0;i<20;i++)if(valid(data,i)){
     char path[1300];snprintf(path,sizeof path,"%s/%s",root,names[i]);
     if(B(data,"writeToFile:atomically:",STR(path),1))count++;break;
    }
   }
   for(int i=0;i<20;i++)if(rom(i))bits|=1<<i;
   char line[128];snprintf(line,sizeof line,"library(%d,'%d supported ROMs imported')",bits,count);js(line);
  }break;}
 case 'I':{
  Obj data=B(M(cls("NSData"),"alloc"),"initWithBase64EncodedString:options:",STR(s+1),0);
  int found=-1;
  for(int i=0;i<20;i++)if(valid(data,i)){
   char path[1300];snprintf(path,sizeof path,"%s/%s",root,names[i]);
   if(B(data,"writeToFile:atomically:",STR(path),1))found=i;break;
  }M(data,"release");char line[64];snprintf(line,64,"imported(%d)",found);js(line);break;}
 case 'B':if(n>=0&&n<20){
  Obj data=rom(n);live=data&&beginGame(n,M(data,"bytes"),sizes[n],root);
  js(live?"started()":"missing()");}break;
 case 'F':{
  int ms,buttons,hz=0;unsigned char buf[32768];
  if(live&&sscanf(s+1,"%d,%d",&ms,&buttons)==2&&ms>0&&ms<=500){
   int count=tickGame(ms,buttons,buf,&hz);sendData(blob(buf,count),"frame",hz);
  }break;}
 case 'S':if(live)saveGame(0);break;
 case 'E':if(live)saveGame(1);live=0;break;
 case 'D':A(win,"performWindowDragWithEvent:",M(app,"currentEvent"));break;
 case 'M':A(win,"miniaturize:",0);break;
 case 'Q':if(live)saveGame(1);live=0;A(app,"terminate:",0);break;
 }
}
static signed char yes(Obj a,Obj b){return 1;}
static void ending(Obj a,Obj b,Obj notification){if(live)saveGame(1);live=0;}
static Obj subclass(const char*parent,const char*name){
 Obj (*make)(Obj,const char*,size_t)=dlsym(RTLD_DEFAULT,"objc_allocateClassPair");
 return make(cls(parent),name,0);
}
static void method(Obj c,const char*name,void *imp,const char*types){
 int (*add)(Obj,Obj,void*,const char*)=dlsym(RTLD_DEFAULT,"class_addMethod");add(c,sel(name),imp,types);
}
int main(void){
 umask(077);
 if(!dlopen("/System/Library/Frameworks/AppKit.framework/AppKit",RTLD_NOW|RTLD_GLOBAL)||
 !dlopen("/System/Library/Frameworks/WebKit.framework/WebKit",RTLD_NOW|RTLD_GLOBAL))return 1;
 cls=dlsym(RTLD_DEFAULT,"objc_getClass");sel=dlsym(RTLD_DEFAULT,"sel_registerName");msg=dlsym(RTLD_DEFAULT,"objc_msgSend");
 void (*reg)(Obj)=dlsym(RTLD_DEFAULT,"objc_registerClassPair");
 Obj pool=NEW("NSAutoreleasePool");
 app=M(cls("NSApplication"),"sharedApplication");A(app,"setActivationPolicy:",0);
 snprintf(resources,sizeof resources,"%s",UTF(M(M(cls("NSBundle"),"mainBundle"),"resourcePath")));
 snprintf(root,sizeof root,"%s/Library/Application Support/TamaDesk",getenv("HOME"));mkdir(root,0700);
 Obj wc=subclass("NSWindow","TamaWindow");method(wc,"canBecomeKeyWindow",yes,"B@:");method(wc,"canBecomeMainWindow",yes,"B@:");reg(wc);
 Obj bc=subclass("NSObject","TamaBridge");method(bc,"userContentController:didReceiveScriptMessage:",command,"v@:@@");method(bc,"applicationWillTerminate:",ending,"v@:@");reg(bc);
 Obj bridge=NEW("TamaBridge");A(app,"setDelegate:",bridge);
 Rect rect={0,0,744,680};
 win=((Obj(*)(Obj,Obj,Rect,long,long,int))msg)(M(wc,"alloc"),sel("initWithContentRect:styleMask:backing:defer:"),rect,4,2,0);
 A(win,"setTitle:",STR("TamaDesk"));A(win,"setOpaque:",0);A(win,"setBackgroundColor:",M(cls("NSColor"),"clearColor"));A(win,"setHasShadow:",0);
 Obj cfg=NEW("WKWebViewConfiguration");
 B(M(cfg,"userContentController"),"addScriptMessageHandler:name:",bridge,STR("tama"));
 view=((Obj(*)(Obj,Obj,Rect,Obj))msg)(M(cls("WKWebView"),"alloc"),sel("initWithFrame:configuration:"),rect,cfg);
 B(view,"setValue:forKey:",A(cls("NSNumber"),"numberWithBool:",0),STR("drawsBackground"));
 A(win,"setContentView:",view);M(win,"center");
 Obj dir=A(cls("NSURL"),"fileURLWithPath:",STR(resources));
 B(view,"loadFileURL:allowingReadAccessToURL:",A(dir,"URLByAppendingPathComponent:",STR("index.html")),dir);
 A(win,"makeKeyAndOrderFront:",0);A(app,"activateIgnoringOtherApps:",1);M(app,"run");M(pool,"drain");return 0;
}