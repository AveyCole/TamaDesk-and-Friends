#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>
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
static char root[1024],resources[1024],token[80];
static int live;
extern int beginGame(int,unsigned char*,int,const char*);
extern void saveGame(int);
extern int takePixAudio(int16_t*,int);
extern int tickGame(int,int,unsigned char*,int*);
#include "models.h"
static void js(const char*s){B(view,"evaluateJavaScript:completionHandler:",STR(s),0);}
static void sendData(Obj data,const char *fn,int n){
 const char*encoded=data?UTF(A(data,"base64EncodedStringWithOptions:",0)):"";
 size_t size=strlen(encoded)+128;char *s=malloc(size);
 snprintf(s,size,"%s(%d,'%s')",fn,n,encoded);js(s);free(s);
}
static Obj blob(void*p,size_t n){return B(cls("NSData"),"dataWithBytes:length:",p,n);}

static char hostName[101],urlText[160],myCode[13];
static Obj session,wire;
extern int transmit(unsigned char*,int),receive(const unsigned char*,int);
static int chooseHost(const char *host){
 if(*hostName)return !strcmp(host,hostName);
 if(!*host||strlen(host)>100||strspn(host,"abcdefghijklmnopqrstuvwxyz0123456789.-")!=strlen(host)||strstr(host,"..")||!strchr(host,'.'))return 0;
 char key[1200];snprintf(key,sizeof key,"%s/tamalink-%s",root,host);FILE*f=fopen(key,"rb");
 unsigned char raw[32];if(f){if(fread(raw,1,32,f)!=32)return 0;fclose(f);}
 else{arc4random_buf(raw,32);f=fopen(key,"wx");if(!f||fwrite(raw,1,32,f)!=32||fclose(f))return 0;}
 strcpy(token,"Bearer ");for(int i=0;i<32;i++)sprintf(token+7+i*2,"%02x",raw[i]);

 unsigned char h[32];
 typedef unsigned char*(*Hash)(const void*,unsigned,unsigned char*);
 Hash digest=(Hash)dlsym(RTLD_DEFAULT,"CC_SHA256");if(!digest)return 0;
 digest(token+7,64,h);uint64_t id=0;
 for(int i=0;i<7;i++)id=id*256+h[i];
 snprintf(myCode,sizeof myCode,"%012llu",(unsigned long long)(id%1000000000000ULL));
 strcpy(hostName,host);snprintf(urlText,sizeof urlText,"https://%s/names/",host);
 return 1;
}
static void disconnectIR(void){
 if(wire){M(wire,"cancel");M(wire,"release");wire=NULL;}
}
static void listenIR(void){
 Obj current=wire;
 A(current,"receiveMessageWithCompletionHandler:",^(Obj message,Obj err){
  if(wire!=current)return;
  if(err||!message){disconnectIR();js("endedIR()");return;}
  Obj data=M(message,"data");
  if(data&&live){
   int length=(int)(intptr_t)M(data,"length");
   if(length<1||length>64||!receive(M(data,"bytes"),length)){disconnectIR();js("endedIR()");return;}
  }else if(!data&&M(message,"string")&&!strcmp(UTF(M(message,"string")),"ready"))js("readyIR()");
  else{disconnectIR();js("endedIR()");return;}
  listenIR();
 });
}
static void pumpIR(void){
 unsigned char p[64];int n=transmit(p,64);if(n<=0)return;
 Obj current=wire,pack=A(M(cls("NSURLSessionWebSocketMessage"),"alloc"),"initWithData:",blob(p,n));
 B(current,"sendMessage:completionHandler:",pack,^(Obj err){
  if(err&&wire==current){disconnectIR();js("endedIR()");}
 });
 M(pack,"release");
}
static void startIR(void){
 if(!*hostName||wire)return;
 char addr[160];snprintf(addr,sizeof addr,"wss://%s/ir",hostName);
 Obj req=A(cls("NSMutableURLRequest"),"requestWithURL:",A(cls("NSURL"),"URLWithString:",STR(addr)));
 B(req,"setValue:forHTTPHeaderField:",STR(token),STR("Authorization"));
 wire=M(A(session,"webSocketTaskWithRequest:",req),"retain");
 if(!wire){js("endedIR()");return;}
 A(wire,"setMaximumMessageSize:",128);M(wire,"resume");listenIR();
}
static void noRedirect(Obj self,Obj cmd,Obj sessionRef,Obj task,Obj response,Obj request,void (^done)(Obj)){
 done(NULL);
}
static void reply(void*p){sendData(p,"reply",0);if(p)M(p,"release");}
static void watchReply(void*p){sendData(p,"watchReply",0);if(p)M(p,"release");}
static void network(const char *p){
 int watch=*p=='W',syncing=*p=='Y';
 if(!*hostName){if(watch)watchReply(NULL);else reply(NULL);return;}
 char syncURL[160];snprintf(syncURL,sizeof syncURL,"https://%s/profile",hostName);
 Obj url=A(cls("NSURL"),"URLWithString:",STR(syncing?syncURL:urlText));
 Obj req=A(cls("NSMutableURLRequest"),"requestWithURL:",url);
 A(req,"setHTTPMethod:",STR("POST"));A(req,"setHTTPBody:",blob((char*)p+1,strlen(p)-1));
 B(req,"setValue:forHTTPHeaderField:",STR("application/json"),STR("Content-Type"));
 B(req,"setValue:forHTTPHeaderField:",STR(token),STR("Authorization"));
 ((void(*)(Obj,Obj,double))msg)(req,sel("setTimeoutInterval:"),syncing?90.0:watch?35.0:12.0);
 Obj task=B(session,"dataTaskWithRequest:completionHandler:",req,^(Obj data,Obj response,Obj error){
  long status=(long)M(response,"statusCode");
  if(status==403&&!watch){
   char *e="{\"error\":\"Copy your friend code and ask the host to add it.\"}";
   data=blob(e,strlen(e));
  }else if(status!=200||error)data=NULL;
  if(syncing)sendData(data,"piReply",0);else if(watch)watchReply(M(data,"retain"));else reply(M(data,"retain"));
 });
 M(task,"resume");
}
static int valid(Obj data,int n){
 if(!data||n<0||n>=MODEL_COUNT||(intptr_t)M(data,"length")!=sizes[n])return 0;
 unsigned char digest[32];char hex[65];
 typedef unsigned char*(*Hash)(const void*,unsigned,unsigned char*);
 Hash hash=(Hash)dlsym(RTLD_DEFAULT,"CC_SHA256");if(!hash)return 0;
 hash(M(data,"bytes"),sizes[n],digest);for(int i=0;i<32;i++)sprintf(hex+2*i,"%02X",digest[i]);
 return strcmp(hex,hashes[n])==0;
}
#include <minizip/unzip.h>
static int import_bytes(const unsigned char *bytes,unsigned length){
 if(!bytes)return 0;
 typedef unsigned char*(*Hash)(const void*,unsigned,unsigned char*);
 Hash hash=(Hash)dlsym(RTLD_DEFAULT,"CC_SHA256");
 if(!hash)return 0;
 unsigned char digest[32];char hex[65],path[1300];
 hash(bytes,length,digest);
 for(int j=0;j<32;j++)sprintf(hex+j*2,"%02X",digest[j]);
 for(int i=0;i<MODEL_COUNT;i++)if(length==(unsigned)sizes[i]&&!strcmp(hex,hashes[i])){
  snprintf(path,sizeof path,"%s/%s",root,names[i]);
  // Only catalog names become files. Keep any existing, different data intact.
  if(!access(path,F_OK))return valid(A(cls("NSData"),"dataWithContentsOfFile:",STR(path)),i);
  Obj data=B(M(cls("NSData"),"alloc"),"initWithBytes:length:",bytes,length);
  int ok=(int)(intptr_t)B(data,"writeToFile:atomically:",STR(path),1);
  M(data,"release");return ok!=0;
 }
 return 0;
}
static int image_size(unsigned long n){
 for(int i=0;i<MODEL_COUNT;i++)if(n==(unsigned long)sizes[i])return 1;
 return 0;
}
static int import_path(const char *path){
 unsigned char *buf=malloc(16777216);
 if(!buf)return 0;
 int count=0;
 unzFile input=unzOpen(path);
 if(input){
  unsigned long left=512u*1024*1024;
  int entries=0;
  for(int rc=unzGoToFirstFile(input);rc==UNZ_OK&&entries++<4096;rc=unzGoToNextFile(input)){
   unz_file_info e;
   if(unzGetCurrentFileInfo(input,&e,NULL,0,NULL,0,NULL,0)!=UNZ_OK)break;
   unsigned long n=e.uncompressed_size;
   if(!image_size(n)||n>16777216||(e.flag&1))continue;
   if(n>left)break;
   left-=n;
   if(unzOpenCurrentFile(input)!=UNZ_OK)continue;
   unsigned long used=0;
   while(used<n){
    int got=unzReadCurrentFile(input,buf+used,n-used);
    if(got<=0)break;
    used+=got;
   }
   if(unzCloseCurrentFile(input)==UNZ_OK&&used==n)count+=import_bytes(buf,n);
  }
  unzClose(input);
 }else{
  FILE *f=fopen(path,"rb");
  if(f){
   size_t n=fread(buf,1,16777216,f);
   if(image_size(n)&&fgetc(f)==EOF&&!ferror(f))count=import_bytes(buf,n);
   fclose(f);
  }
 }
 free(buf);return count;
}
static Obj rom(int n){
 char path[1300];for(int j=0;j<2;j++){
  snprintf(path,sizeof path,"%s/%s",j?resources:root,names[n]);
  Obj data=A(cls("NSData"),"dataWithContentsOfFile:",STR(path));if(valid(data,n))return data;
 }return NULL;
}
static unsigned long long libraryBits(void){
 unsigned long long bits=0;unsigned extra=0;
 char path[1300],line[64];struct stat st;
 for(int i=0;i<MODEL_COUNT;i++)for(int j=0;j<2;j++){
  snprintf(path,sizeof path,"%s/%s",j?resources:root,names[i]);
  if(!stat(path,&st)&&st.st_size==sizes[i]){
   if(i<51)bits|=1ULL<<i;else extra|=1u<<(i-51);
   break;
  }
 }
 snprintf(line,sizeof line,"window.extraBits=%u",extra);js(line);return bits;
}
static Obj center;
static void permissionUI(void *ok){if(!ok)js("permissionDenied()");}
static void permissionResult(void *block,signed char ok,Obj error){
 dispatch_async_f(dispatch_get_main_queue(),(void*)(intptr_t)ok,permissionUI);
}
static void askAlerts(void){
 if(!center){js("permissionDenied()");return;}
 static struct {unsigned long reserved,size;} descriptor;
 static struct {void *isa;int flags,reserved;void *invoke,*desc;} block;
 descriptor.size=sizeof block;block.isa=dlsym(RTLD_DEFAULT,"_NSConcreteGlobalBlock");
 block.flags=1<<28;block.invoke=permissionResult;block.desc=&descriptor;
 if(!block.isa){js("permissionDenied()");return;}
 B(center,"requestAuthorizationWithOptions:completionHandler:",6,&block);
}
static int validPi(int i,Obj data){
 const unsigned char *p=M(data,"bytes");size_t n=(size_t)M(data,"length");
 if(!p||n<12)return 0;
 if(!i)return n==3088&&!memcmp(p,"3VS1",4)&&p[1789]<7&&p[2933]<4&&p[2958]<=64&&p[2959]<=64&&p[2956]<=8&&p[2953]<8;
 uint32_t h[3];memcpy(h,p,12);
 if(i>=10&&i<20)return n==1198&&h[0]==0x50430000+i-10;
 if(n<168876||h[0]!=0x54313853||h[1]!=1||h[2]!=2776)return 0;
 size_t total=168876;
 for(int k=166828;k<168876;k++){if(p[k]>1)return 0;total+=p[k]*4096;}
 return total==n;
}
extern int careCall(uint64_t);
extern void resetCare(void);
static int activeId=-1,paused,careAlerts,lastKind=-1,catching;
static uint64_t lastTick,lastStore,nextNotice;
static uint64_t milliseconds(void){
 struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);
 return (uint64_t)t.tv_sec*1000+t.tv_nsec/1000000;
}
static void careSignal(uint64_t now){
 if(!careAlerts||activeId||!center||wire)return;
 int kind=careCall(now);
 if(kind<0||kind>3||(kind==lastKind&&now<nextNotice))return;
 lastKind=kind;nextNotice=now+300000;
 const char *calls[]={"Your Tama is calling","Your Tama is hungry","Your Tama is sick","Your Tama hatched or grew"};
 Obj item=NEW("UNMutableNotificationContent");
 A(item,"setTitle:",STR("Connection V3"));A(item,"setBody:",STR(calls[kind]));
 A(item,"setSound:",M(cls("UNNotificationSound"),"defaultSound"));
 Obj req=((Obj(*)(Obj,Obj,Obj,Obj,Obj))msg)(cls("UNNotificationRequest"),sel("requestWithIdentifier:content:trigger:"),STR("TamaCare"),item,NULL);
 B(center,"addNotificationRequest:withCompletionHandler:",req,0);M(item,"release");
}
// WebKit can stop delivering animation frames when the toy is minimized.
// Keep exclusive access to the core on the UI queue, including checkpoints.
static void unattended(void *unused){
 uint64_t now=milliseconds();
 if(live&&!paused&&!wire&&now-lastTick>=160){
  unsigned char buf[32768];int hz;
  uint64_t delta=now-lastTick;
  if(delta>2000)delta=200;
  int n=delta>200?200:(int)delta;
  tickGame(n,0,buf,&hz);lastTick=now-delta+n;catching=1;
  careSignal(now);
  if(now-lastStore>=30000){saveGame(0);lastStore=now;}
 }
 dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW,(live&&!paused?100:800)*1000000LL),dispatch_get_main_queue(),NULL,unattended);
}
static void command(Obj self,Obj cmd,Obj controller,Obj message){
 Obj body=M(message,"body");
 if(!A(body,"isKindOfClass:",cls("NSString")))return;
 const char *s=UTF(body);if(!s||!*s)return;
 int n=atoi(s+1);
 switch(s[0]){
 case 'Y':if(!live&&*hostName&&strlen(s)<12582912)network(s);else js("piReply(0,'')");break;
 case 'G':case 'V':{
  if(live||n<0||n>=26||!rom(n)){js("piError('Close the pet and import the matching ROM first.')");break;}
  char path[1200],bak[1240];snprintf(path,sizeof path,"%s/model%d.sav",root,n);snprintf(bak,sizeof bak,"%s.before-pi",path);
  Obj old=A(cls("NSData"),"dataWithContentsOfFile:",STR(path));
  if(*s=='G'){sendData(validPi(n,old)?old:NULL,"piLocal",n);break;}
  const char *src=strchr(s,',');if(!src)break;
  Obj data=B(M(cls("NSData"),"alloc"),"initWithBase64EncodedString:options:",STR(src+1),0);
  int ok=validPi(n,data)&&(!access(path,F_OK)?old&&B(old,"writeToFile:atomically:",STR(bak),1):1)&&B(data,"writeToFile:atomically:",STR(path),1);
  M(data,"release");js(ok?"piDone('Open the pet to resume.')":"piError('Could not validate or save this pet.')");break;}
 case 'L':{unsigned long long bits=0;bits=libraryBits();char line[64];snprintf(line,64,"library(%llu)",bits);js(line);break;}
 case 'O':{
  Obj panel=M(cls("NSOpenPanel"),"openPanel");
  A(panel,"setAllowsMultipleSelection:",1);A(panel,"setTitle:",STR("Import Tamagotchi ROMs"));
  Obj types=A(cls("NSMutableArray"),"arrayWithObject:",STR("bin"));
  A(types,"addObject:",STR("zip"));A(types,"addObject:",STR("rom"));
  A(panel,"setAllowedFileTypes:",types);
  if((intptr_t)M(panel,"runModal")==1){
   Obj urls=M(panel,"URLs");int count=0;unsigned long long bits=0;
   for(long j=0;j<(long)M(urls,"count");j++){
    Obj url=A(urls,"objectAtIndex:",j);
    count+=import_path(UTF(M(url,"path")));
   }
   bits=libraryBits();
   char line[128];snprintf(line,sizeof line,"library(%llu,'%d supported ROMs imported')",bits,count);js(line);
  }break;}
 case 'I':{
  Obj data=B(M(cls("NSData"),"alloc"),"initWithBase64EncodedString:options:",STR(s+1),0);
  int found=-1;
  for(int i=0;i<MODEL_COUNT;i++)if(valid(data,i)){
   char path[1300];snprintf(path,sizeof path,"%s/%s",root,names[i]);
   if(B(data,"writeToFile:atomically:",STR(path),1))found=i;break;
  }M(data,"release");char line[64];snprintf(line,64,"imported(%d)",found);js(line);break;}
 case 'B':if(n>=0&&n<MODEL_COUNT){
  Obj data=rom(n);live=data&&beginGame(n,M(data,"bytes"),sizes[n],root);
  activeId=n;lastTick=lastStore=milliseconds();catching=paused=0;lastKind=-1;resetCare();
  js(live?"started()":"missing()");}break;
 case 'A':careAlerts=n!=0;if(careAlerts)askAlerts();break;
 case 'Z':paused=n!=0;lastTick=milliseconds();catching=0;break;
 case 'F':{
  int ms,buttons,hz=0;unsigned char buf[32768];
  if(live&&sscanf(s+1,"%d,%d",&ms,&buttons)==2&&ms>0&&ms<=500){
   uint64_t now=milliseconds();
   if(catching){if(now-lastTick<(uint64_t)ms)ms=(int)(now-lastTick);catching=0;}
   lastTick=now;
   int count=tickGame(ms,buttons,buf,&hz);careSignal(now);if(wire)pumpIR();sendData(blob(buf,count),"frame",hz);
   static int16_t samples[4096];
   int got=takePixAudio(samples,ms>128?4096:32*ms);
   if(got>0)sendData(blob(samples,got*2),"pixSound",got);
  }break;}
 case 'S':if(live)saveGame(0);break;
 case 'E':disconnectIR();if(live)saveGame(1);live=0;break;
 case 'W':case 'C':if(strlen(s)<4096)network(s);break;
 case 'H':if(chooseHost(s+1)){
   char call[48];snprintf(call,sizeof call,"hostReady('%s')",myCode);js(call);
  }else js("hostReady('')");break;
 case 'J':startIR();break;
 case 'X':disconnectIR();break;
 case 'U':askAlerts();break;
 case 'N':if(center&&strlen(s)<300){
  Obj item=NEW("UNMutableNotificationContent");
  A(item,"setTitle:",STR("TamaLink"));A(item,"setBody:",STR(s+1));
  A(item,"setSound:",M(cls("UNNotificationSound"),"defaultSound"));
  Obj req=((Obj(*)(Obj,Obj,Obj,Obj,Obj))msg)(cls("UNNotificationRequest"),sel("requestWithIdentifier:content:trigger:"),M(M(cls("NSUUID"),"UUID"),"UUIDString"),item,NULL);
  B(center,"addNotificationRequest:withCompletionHandler:",req,0);M(item,"release");
 }break;
 case 'T':case 'R':{
  static Obj sounds[2];int idx=*s=='R';
  if(!sounds[idx]){
   char path[1200];snprintf(path,sizeof path,"%s/%s.wav",resources,idx?"received":"typingdots");
   sounds[idx]=B(M(cls("NSSound"),"alloc"),"initWithContentsOfFile:byReference:",STR(path),0);
  }M(sounds[idx],"play");break;}
 case 'P':{Obj pb=M(cls("NSPasteboard"),"generalPasteboard");M(pb,"clearContents");B(pb,"setString:forType:",STR(s+1),STR("public.utf8-plain-text"));break;}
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
 if(dlopen("/System/Library/Frameworks/UserNotifications.framework/UserNotifications",RTLD_NOW|RTLD_GLOBAL))
  center=M(cls("UNUserNotificationCenter"),"currentNotificationCenter");
 app=M(cls("NSApplication"),"sharedApplication");A(app,"setActivationPolicy:",0);
 snprintf(resources,sizeof resources,"%s",UTF(M(M(cls("NSBundle"),"mainBundle"),"resourcePath")));
 snprintf(root,sizeof root,"%s/Library/Application Support/TamaDesk",getenv("HOME"));mkdir(root,0700);
 Obj wc=subclass("NSWindow","TamaWindow");method(wc,"canBecomeKeyWindow",yes,"B@:");method(wc,"canBecomeMainWindow",yes,"B@:");reg(wc);
 Obj bc=subclass("NSObject","TamaBridge");method(bc,"userContentController:didReceiveScriptMessage:",command,"v@:@@");method(bc,"applicationWillTerminate:",ending,"v@:@");method(bc,"URLSession:task:willPerformHTTPRedirection:newRequest:completionHandler:",noRedirect,"v@:@@@@@");reg(bc);
 Obj bridge=NEW("TamaBridge");
 session=M(((Obj(*)(Obj,Obj,Obj,Obj,Obj))msg)(cls("NSURLSession"),sel("sessionWithConfiguration:delegate:delegateQueue:"),M(cls("NSURLSessionConfiguration"),"ephemeralSessionConfiguration"),bridge,M(cls("NSOperationQueue"),"mainQueue")),"retain");
 A(app,"setDelegate:",bridge);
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
 A(win,"makeKeyAndOrderFront:",0);A(app,"activateIgnoringOtherApps:",1);unattended(NULL);M(app,"run");M(pool,"drain");return 0;
}
