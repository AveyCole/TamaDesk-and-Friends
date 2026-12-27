/* V3S2: explicit trusted-LAN handoff. Network-order header, little-endian state.
   kind 0 = receiver ready, 1..4 = 772-byte parts, 5 = stored. */
#define HS 3088
#define HP 31839
static uint32_t hcrc(const unsigned char *p){
 uint32_t v=~0u;for(int i=0;i<HS;i++){v^=p[i];for(int j=0;j<8;j++)v=(v>>1)^((0u-(v&1))&0xedb88320u);}return ~v;
}
static void hflip(unsigned char *p){
 static const int spans[][3]={{0,14,4},{1784,1,4},{1832,5,8},{1872,5,4},{1892,2,2},{2932,1,2},{2936,4,4}};
 for(unsigned i=0;i<sizeof spans/sizeof *spans;i++){
  int w=spans[i][2];
  for(int j=0;j<spans[i][1];j++){
   unsigned char *a=p+spans[i][0]+w*j;
   for(int k=0;k<w/2;k++){unsigned char t=a[k];a[k]=a[w-1-k];a[w-1-k]=t;}
  }
 }
}
static int hvalid(const unsigned char *p){
 return !memcmp(p,"3VS1",4)&&p[1789]<7&&p[2933]<4&&p[2958]<=64&&p[2959]<=64&&p[2956]<=8&&p[2953]<8;
}
#ifndef HANDOFF_TEST
static unsigned char hbuf[HS],hprev[HS];
static int hsave(void){
#ifdef GEKKO
 return savegame();
#else
 save_game();return saveok;
#endif
}
static int hload(void){
 if(!hvalid(hbuf))return 0;
 v3_state_save(hprev);
#ifdef GEKKO
 if(romcrc!=0x301f0e87)return 0;
 const char *path=ROOT "V3-before-transfer.bin";
 hflip(hbuf);
#else
 const char *path=BASE "V3-before-transfer.bin";
#endif
 FILE *fp=fopen(path,"wb");if(!fp)return 0;
 int ok=fwrite(hprev,1,HS,fp)==HS;if(fclose(fp)||!ok)return 0;
 if(!v3_state_load(hbuf,HS)||!hsave()){v3_state_load(hprev,HS);return 0;}
 paused=0;return 1;
}
static void hpacket(nfd fd,uint32_t addr,uint32_t nonce,int kind,uint32_t sum){
 uint32_t packet[197]={htonl(0x56335332),htonl(nonce),htonl(kind),htonl(sum)};
 int data=kind>0&&kind<=4;
 if(data)memcpy(packet+4,hbuf+(kind-1)*772,772);
 struct sockaddr_in a=naddr(addr,HP);
 NW(sendto)(fd,packet,data?788:16,0,(struct sockaddr*)&a,sizeof a);
}
static int hscreen(int sending){
 nfd fd=-1;int phase=0,mask=0,result=0;
 uint64_t end=NTIME+90000,next=0;
 uint32_t token=(uint32_t)NTIME*2654435761u+1,ip=0,sum=0;
 const char *done=NULL;
 if(v3_state_size()!=HS)done="Incompatible save";
#ifdef GEKKO
 if(romcrc!=0x301f0e87)done="Use Connection V3 EN";
#endif
 if(!done&&sending){
  if(!hsave())done="Save failed";
  v3_state_save(hbuf);
#ifdef GEKKO
  hflip(hbuf);
#endif
  sum=hcrc(hbuf);
 }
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
    if(!sending&&phase==0)hpacket(fd,0xffffffffu,token,0,0);
    if(sending&&phase==2)for(int i=1;i<=4;i++)hpacket(fd,ip,token,i,sum);
    next=now+600;
   }
   for(int turn=0;turn<6&&canio(fd,0)==1;turn++){
    uint32_t buf[200];struct sockaddr_in a;socklen_t len=sizeof a;
    int n=NW(recvfrom)(fd,buf,sizeof buf,0,(struct sockaddr*)&a,&len);
    if(n<16||ntohl(buf[0])!=0x56335332||a.sin_port!=htons(HP)||!nprivate(a.sin_addr.s_addr))continue;
    uint32_t key=ntohl(buf[1]),op=ntohl(buf[2]),check=ntohl(buf[3]);
    if(sending&&phase==0&&!op&&n==16){token=key;ip=a.sin_addr.s_addr;phase=1;continue;}
    if(key!=token||(ip&&ip!=a.sin_addr.s_addr))continue;
    if(sending&&phase==2&&n==16&&op==5&&check==sum){done="Sent. Source paused.";paused=1;break;}
    if(!sending&&phase==0&&n==788&&op>=1&&op<=4){
     if(!mask){ip=a.sin_addr.s_addr;sum=check;}
     if(sum!=check)continue;
     memcpy(hbuf+772*(op-1),buf+4,772);mask|=1<<(op-1);
     if(mask==15){if(hcrc(hbuf)!=sum||!hvalid(hbuf))done="Invalid save";else phase=1;break;}
    }
   }
  }
  char line[42];snprintf(line,sizeof line,"Match code   %04lu",(unsigned long)(token%10000));
  ftext(24,sending?"Send V3 save":"Receive V3 save",1);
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
   else if(hload()){for(int j=0;j<5;j++)hpacket(fd,ip,token,5,sum);done="Received and saved";}
   else done="Could not import save";
  }
 }
 dropfd(&fd);return result;
}
#endif
