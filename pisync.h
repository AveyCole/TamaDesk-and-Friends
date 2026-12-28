/* The emulator stays stopped in the TamaLink menu. Keep TLS off the render thread. */
static int piPrompt(const char *title,const char *message,int confirm){
 while(fbegin()){
  ftext(42,title,1);ftext(102,message,2);
  ftext(169,confirm?"A  Confirm    B  Cancel":"A or B   Back",confirm?4:1);
  int k=fkeys();if(k<0||(k&FB_B))return 0;
  if((k&FB_A)&&(fx<0||(fy>=165&&fy<=199)))return 1;
 }
 return 0;
}
static cJSON *piRequest(const char *body){
 if(fbusy||tl.live)return NULL;
 piBody=body;tl.result=NULL;tl.stop=fdone=0;tl.err[0]=0;
#ifdef GEKKO
 fbusy=LWP_CreateThread(&fthread,flwp,NULL,fstack,sizeof fstack,62)==0;
#else
 fthread=threadCreate(fjob,NULL,98304,0x32,-2,false);fbusy=fthread!=NULL;
#endif
 while(fbusy&&!fdone){
  if(!fbegin()){tl.stop=1;break;}
  ftext(92,(NTIME/420)%2?"Checking your Pi...":"Checking your Pi.",1);
  ftext(154,"Keep the console on",2);if(fkeys()<0){tl.stop=1;break;}
 }
 fjoin();piBody=NULL;fdrop();
 cJSON *r=tl.result;tl.result=NULL;
 const char *err=fstr(r,"error");
 if(!r||*err||strlen(fstr(r,"profile"))!=12){
  piPrompt("Pi sync",*err?err:tl.err[0]?tl.err:"Update or check server",0);
  cJSON_Delete(r);return NULL;
 }
 return r;
}
static void piSave(int mode){
 int slot=FV3?9:petSlot();
 if(slot<0){piPrompt("Pi sync","Unsupported model",0);return;}
#ifdef GEKKO
 if(FV3&&romcrc!=0x301f0e87){piPrompt("Pi sync","Check the V3 ROM",0);return;}
#endif
 char line[160],ask[70],owner[13];
 snprintf(line,sizeof line,"{\"action\":\"inspect\",\"slot\":%d}",slot);
 cJSON *r=piRequest(line);if(!r)return;
 int rev=(int)cJSON_GetNumberValue(cJSON_GetObjectItemCaseSensitive(r,"rev"));
 snprintf(owner,sizeof owner,"%s",fstr(r,"profile"));
 int other=cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(r,"other"));
 cJSON_Delete(r);
 if(mode&&rev<mode){piPrompt("Pi sync","No matching Pi save yet",0);return;}
 snprintf(ask,sizeof ask,"%s v%d%s",mode?"Load":"Replace",mode==2?rev-1:rev,other?" / other device":" on Pi");
 if(!piPrompt(mode?"Back up and replace pet?":"Save this pet to Pi?",rev?ask:"New save on Pi",1))return;
 snprintf(line,sizeof line,"{\"slot\":%d,\"profile\":\"%s\",\"rev\":%d,\"action\":\"%s\"%s",slot,owner,rev,mode==2?"previous":mode?"pull":"push",mode?"}":",\"data\":\"");
 if(!mode){
  unsigned char *p=NULL;int len=0;
  if(FV3){
   v3_state_save(hbuf);
#ifdef GEKKO
   hflip(hbuf);
#endif
   if(hvalid(hbuf)){p=hbuf;len=HS;}
  }else len=petExport(&p);
  size_t cap=((len+2)/3)*4+4,used=0,n=strlen(line);
  char *body=len>0?malloc(cap+n):NULL;
  int good=body&&p&&mbedtls_base64_encode((unsigned char*)body+n,cap,&used,p,len)==0;
  if(p!=hbuf)free(p);
  if(!good){free(body);piPrompt("Save failed","Check model or memory",0);return;}
  memcpy(body,line,n);strcpy(body+n+used,"\"}");
  r=piRequest(body);free(body);
  if(r){cJSON_Delete(r);piPrompt("Pi sync","Saved to Pi",0);}
 }else{
  r=piRequest(line);if(!r)return;
  const char *encoded=fstr(r,"data");size_t n=strlen(encoded),len=0;
  unsigned char *p=n?malloc(n):NULL;
  int ok=p&&!mbedtls_base64_decode(p,n,&len,(const unsigned char*)encoded,n);
  cJSON_Delete(r);
  if(ok&&FV3){ok=len==HS;if(ok){memcpy(hbuf,p,HS);ok=hload();}}
  else if(ok)ok=len>0&&petImport(p,len);
  free(p);piPrompt("Pi sync",ok?"Pet restored":"Could not load save",0);
 }
}
static void piScreen(void){
 if(!fprofile()){piPrompt("Pi sync",tl.err,0);return;}
#ifdef GEKKO
 for(;;){
  int state=wifiPoll();if(state==1)break;
  if(state<0){piPrompt("Pi sync","Wi-Fi unavailable",0);return;}
  if(!fbegin())return;
  ftext(88,"Connecting to Wi-Fi...",1);int k=fkeys();if(k<0||(k&FB_B))return;
 }
#else
 if(!network_init()){piPrompt("Pi sync","Wi-Fi unavailable",0);return;}
#endif
 int pos=0;
 while(1){
  cJSON *r=piRequest("{\"action\":\"status\"}");if(!r)return;
  int linked=cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(r,"linked"));
  snprintf(linkedCode,sizeof linkedCode,"%s",fstr(r,"profile"));cJSON_Delete(r);
  const char *options[]={"Save to Pi","Resume from Pi","Previous Pi save","Make a link code","Enter link code",linked?"Leave profile":"Unlink all devices"};
  if(linked&&(pos==3||pos==4))pos=0;
  while(1){
   if(!fbegin())return;
   char line[50];snprintf(line,sizeof line,"%s  %s",linked?"Linked":"Profile",linkedCode);
   ftext(10,line,1);
   for(int i=0;i<6;i++)if(!linked||i<3||i==5)ftext(39+27*i,options[i],pos==i?4:2);
   ftext(205,"A   Choose    B   Back",-1);
   int k=fkeys();if(k<0||(k&FB_B))return;
   if(k&(FB_UP|FB_DOWN)){do{pos=(pos+((k&FB_UP)?5:1))%6;}while(linked&&(pos==3||pos==4));}
   if(!(k&FB_A))continue;
   if(fx>=0){if(fy<39||fy>=201)continue;int row=(fy-39)/27;if(linked&&(row==3||row==4))continue;pos=row;}
   if(pos<3){piSave(pos);continue;}
   if(pos==3){
    r=piRequest("{\"action\":\"offer\"}");
    if(r){piPrompt("Private code / 5 min",fstr(r,"pin"),0);cJSON_Delete(r);}
    continue;
   }
   if(pos==4){
    ftyped[0]=0;piTyping=1;int done=fkeyboard(1);piTyping=0;
    if(done!=1||strlen(ftyped)!=12||strspn(ftyped,"0123456789")!=12)continue;
    if(!piPrompt("Use other profile?","Shares chats and saves",1))continue;
    snprintf(line,sizeof line,"{\"action\":\"join\",\"pin\":\"%s\"}",ftyped);ftyped[0]=0;
    r=piRequest(line);
   }else{
    if(!piPrompt(options[pos],"Keep separate profiles?",1))continue;
    r=piRequest("{\"action\":\"unlink\"}");
   }
   cJSON_Delete(r);pos=0;break;
  }
 }
}
