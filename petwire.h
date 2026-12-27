extern int petSlot(void),petExport(unsigned char**),petImport(unsigned char*,int);
static unsigned char *petData;
static int petLen;
static uint32_t petMagic;
static uint32_t petSum(const unsigned char *p){
 uint32_t v=~0u;for(int i=0;i<petLen;i++){v^=p[i];for(int j=0;j<8;j++)v=(v>>1)^((0u-(v&1))&0xedb88320u);}return ~v;
}
static void petPacket(nfd fd,uint32_t addr,uint32_t nonce,int kind,uint32_t sum){
 uint32_t packet[261]={htonl(petMagic),htonl(nonce),htonl(kind),htonl(sum)};
 int n=16;if(kind>0){
  int off=(kind-1)*1024,size=petLen-off;if(size>1024)size=1024;
  packet[4]=htonl(petLen);memcpy(packet+5,petData+off,size);n=20+size;}
 struct sockaddr_in a=naddr(addr,HP);NW(sendto)(fd,packet,n,0,(struct sockaddr*)&a,sizeof a);
}
static int petScreen(int sending){
 nfd fd=-1;int phase=0,mask=0,result=0;
 uint64_t end=NTIME+90000,next=0;
 uint32_t token=(uint32_t)NTIME*2654435761u+1,ip=0,sum=0;
 const char *done=NULL;
 int cursor=0,id=petSlot();petData=NULL;petLen=0;petMagic=0x544d3200+id;
 if(id<0)done="Check model and ROM";
 else if(sending){petLen=petExport(&petData);if(!petLen)done="Save failed";else sum=petSum(petData);}
 while(fbegin()){
  uint64_t now=NTIME;
  if(!done&&now>end)done="Timed out. Check both.";
  if(!done&&fd<0){
#ifdef GEKKO
   int init=wifiPoll();
#else
   int init=network_init()?1:-1;
#endif
   if(init<0)done="Wi-Fi unavailable";
   if(init==1){
    int yes=1;struct sockaddr_in a=naddr(0,HP);fd=NW(socket)(AF_INET,SOCK_DGRAM,0);
    if(fd<0||!nnonblock(fd)||NW(setsockopt)(fd,SOL_SOCKET,SO_BROADCAST,(void*)&yes,sizeof yes)<0||NW(bind)(fd,(struct sockaddr*)&a,sizeof a)<0)done="Cannot open Wi-Fi";
   }
  }
  if(!done&&fd>=0){
   if(now>=next){
    if(!sending&&!phase){if(!mask)petPacket(fd,0xffffffffu,token,0,0);else petPacket(fd,ip,token,-2-mask,sum);}
    if(sending&&phase==2)for(int i=cursor;i<cursor+8&&i*1024<petLen;i++)petPacket(fd,ip,token,i+1,sum);
    next=now+240;
   }
   for(int turn=0;turn<6&&canio(fd,0)==1;turn++){
    uint32_t buf[261];struct sockaddr_in a;socklen_t len=sizeof a;
    int n=NW(recvfrom)(fd,buf,sizeof buf,0,(struct sockaddr*)&a,&len);
    if(n<16||ntohl(buf[0])!=petMagic||a.sin_port!=htons(HP)||!nprivate(a.sin_addr.s_addr))continue;
    uint32_t key=ntohl(buf[1]),op=ntohl(buf[2]),check=ntohl(buf[3]);
    if(sending&&phase==0&&!op&&n==16){token=key;ip=a.sin_addr.s_addr;phase=1;continue;}
    if(key!=token||(ip&&ip!=a.sin_addr.s_addr))continue;
    int num=(int)op;
    if(sending&&phase==2&&n==16&&check==sum){
     if(num==-1){done="Sent. Source paused.";paused=1;break;}
     if(num<=-2&&num>=-9000&&-2-num>cursor&&(-2-num)*1024<petLen){cursor=-2-num;next=0;}
    }
    if(!sending&&!phase&&n>20&&num==mask+1){
     int size=ntohl(buf[4]),off=mask*1024;
     if(size<16||size>9000000||off>=size||n!=20+(size-off>1024?1024:size-off))continue;
     if(!mask){petData=malloc(size);if(!petData){done="Out of memory";break;}petLen=size;ip=a.sin_addr.s_addr;sum=check;}
     if(check!=sum||size!=petLen)continue;
     memcpy(petData+off,buf+5,n-20);mask++;
     if(mask*1024>=size){if(petSum(petData)!=sum)done="Invalid save";else phase=1;break;}
     if(!(mask%8))next=0;
    }
   }
  }
  char line[42];snprintf(line,sizeof line,"Match code   %04lu",(unsigned long)(token%10000));
  ftext(24,sending?"Send save":"Receive save",1);
  ftext(66,done?done:fd<0?"Connecting to Wi-Fi":sending&&!phase?"Select Receive nearby":line,2);
  if(!done&&phase==1){
   ftext(101,sending?"Check the other screen":"Back up and replace?", -1);
   ftext(135,sending?"A   Send to this device":"A   Replace and play",4);
  }else if(!done)ftext(112,phase==2?"Waiting for approval":"Same Wi-Fi only",-1);
  ftext(184,done?"A   Done":"B   Cancel",5);
  int k=fkeys();if(k<0){result=-1;break;}
  if(fx>=0&&(k&FB_A)){if(fy>=184)k=done?FB_A:FB_B;else if(fy<135||fy>=161)k=0;}
  if((k&FB_B)||(done&&(k&FB_A)))break;
  if(!done&&phase==1&&(k&FB_A)){
   if(sending){phase=2;next=0;}
   else if(petImport(petData,petLen)){for(int j=0;j<5;j++)petPacket(fd,ip,token,-1,sum);paused=0;done="Received and saved";}
   else done="Could not import save";
  }
 }
 free(petData);petData=NULL;dropfd(&fd);return result;
}
