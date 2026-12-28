/* Same discovery packets and unframed IR byte stream as TamaDesk Link.cs. */
#include <stdint.h>
#include <errno.h>
#ifdef GEKKO
#include <fcntl.h>
#include <network.h>
#define NW(f) net_##f
#define NClose net_close
#elif defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#define NW(f) f
#define NClose closesocket
#else
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <fcntl.h>
#define NW(f) f
#define NClose close
#endif
#ifdef _WIN32
typedef intptr_t nfd;
#else
typedef int nfd;
#endif
typedef struct {uint32_t addr,id;uint64_t seen;int skin;} Neighbor;
static Neighbor nearby[12],other;
static nfd beacons=-1,offers=-1,wirefd=-1;
static int nfound,chosen,paired,asking,dialing,nsent;
static uint32_t myid;
static uint64_t advertise,deadline;
static unsigned char nbuf[64];
static int nready;
#ifdef GEKKO
#include "wii/wifi.inc"
#endif
#ifdef __3DS__
static void *socbuf;
#endif
static int network_init(void){
 if(nready)return 1;
#ifdef GEKKO
 if(wifiPending)return wifiPoll()==1;
 char ip[32];
 if(if_config(ip,NULL,NULL,true,5)<0)return 0;
#elif defined(__3DS__)
 socbuf=memalign(0x1000,0x100000);
 if(!socbuf||R_FAILED(socInit(socbuf,0x100000))){free(socbuf);socbuf=NULL;return 0;}
#elif defined(_WIN32)
 WSADATA w;if(WSAStartup(MAKEWORD(2,2),&w))return 0;
#endif
 nready=1;return 1;
}
static void dropfd(nfd *fd){if(*fd>=0)NClose(*fd);*fd=-1;}
#ifdef TAMAFRIENDS
#include "friendnet.h"
#endif
static void nstop(void){
#ifdef TAMAFRIENDS
 if(tl.live)fdrop();
#endif
 dropfd(&wirefd);dropfd(&offers);dropfd(&beacons);
 paired=asking=dialing=nfound=chosen=nsent=0;advertise=0;
}
static void network_exit(void){
 nstop();if(!nready)return;
#ifdef __3DS__
 socExit();free(socbuf);socbuf=NULL;
#elif defined(_WIN32)
 WSACleanup();
#endif
 nready=0;
}
static int nnonblock(nfd s){
#ifdef _WIN32
 u_long yes=1;return ioctlsocket(s,FIONBIO,&yes)==0;
#else
 return NW(fcntl)(s,F_SETFL,O_NONBLOCK)>=0;
#endif
}
static struct sockaddr_in naddr(uint32_t addr,int port){
 struct sockaddr_in a;memset(&a,0,sizeof a);
#ifdef GEKKO
 a.sin_len=sizeof a;
#endif
 a.sin_family=AF_INET;a.sin_port=htons(port);a.sin_addr.s_addr=addr;return a;
}
static int nprivate(uint32_t addr){
 uint32_t a=ntohl(addr);
#ifdef NEAR_TEST
 if(a>>24==127)return 1;
#endif
 return a>>24==10||a>>16==0xc0a8||a>>20==0xac1;
}
static int canio(nfd s,int writeMode){
 if(s<0)return 0;
#ifndef _WIN32
 if(s>=FD_SETSIZE)return -1;
#endif
 fd_set f,e;FD_ZERO(&f);FD_ZERO(&e);FD_SET(s,&f);FD_SET(s,&e);
 struct timeval tv={0,0};
 int r=NW(select)(s+1,writeMode?NULL:&f,writeMode?&f:NULL,&e,&tv);
 /* libogc leaves the input sets untouched on a zero-result poll. */
 if(r<=0)return r<0?-1:0;
 if(FD_ISSET(s,&e))return -1;
 return FD_ISSET(s,&f)?1:0;
}
static int nbrowse(uint32_t id,uint32_t bindip){
 nstop();myid=id;
 if(!network_init())return 0;
 int yes=1;
 beacons=NW(socket)(AF_INET,SOCK_DGRAM,0);
 offers=NW(socket)(AF_INET,SOCK_STREAM,0);
 if(beacons<0||offers<0)goto fail;
 NW(setsockopt)(offers,SOL_SOCKET,SO_REUSEADDR,(void*)&yes,sizeof yes);
 NW(setsockopt)(beacons,SOL_SOCKET,SO_BROADCAST,(void*)&yes,sizeof yes);
 struct sockaddr_in a=naddr(bindip,31833);
 if(NW(bind)(beacons,(struct sockaddr*)&a,sizeof a)<0)goto fail;
 a.sin_port=htons(31832);
 if(NW(bind)(offers,(struct sockaddr*)&a,sizeof a)<0||NW(listen)(offers,1)<0)goto fail;
 if(!nnonblock(beacons)||!nnonblock(offers))goto fail;
 return 1;
fail:nstop();return 0;
}
static void nattach(void){
 int yes=1;NW(setsockopt)(wirefd,IPPROTO_TCP,TCP_NODELAY,(void*)&yes,sizeof yes);
 dropfd(&beacons);dropfd(&offers);asking=dialing=0;paired=1;
 v3_ir_tx(nbuf,64);nsent=0;
}
static void nreject(void){dropfd(&wirefd);asking=dialing=0;}
static void ndial(uint64_t now){
 if(!nfound||asking||dialing||paired)return;
 other=nearby[chosen];wirefd=NW(socket)(AF_INET,SOCK_STREAM,0);
 if(wirefd<0||!nnonblock(wirefd)){nreject();return;}
 struct sockaddr_in a=naddr(other.addr,31832);
 dialing=1;deadline=now+5000;
 if(!NW(connect)(wirefd,(struct sockaddr*)&a,sizeof a))nattach();
}
static void nnotice(const char *s,uint32_t addr,uint64_t now){
 if(memcmp(s,"TamaDesk/V3/",12)||s[20]!='/'||!nprivate(addr))return;
 uint32_t id=0;
 for(int i=12;i<20;i++){
  char c=s[i];int v=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;
  if(v<0)return;
  id=(id<<4)|v;
 }
 if(id==myid||s[21]<'0'||s[21]>'3'||s[22]<'0'||s[22]>'9')return;
 int skin=10*(s[21]-'0')+s[22]-'0';if(skin>=39)return;
 int j=0;while(j<nfound&&nearby[j].id!=id)j++;
 if(j>=12)return;
 if(j==nfound)nfound++;
 nearby[j]=(Neighbor){addr,id,now,skin};
}
static void nscan(uint64_t now,int skin,uint32_t broadcast){
 if(paired||beacons<0)return;
 if(dialing){
  int r=canio(wirefd,1);
  if(r<0||now>deadline){nreject();return;}
  if(r>0){
   int err=0;socklen_t len=sizeof err;
   if(NW(getsockopt)(wirefd,SOL_SOCKET,SO_ERROR,(void*)&err,&len)<0||err)nreject();
   else nattach();
  }
  return;
 }
 if(asking){if(now>deadline)nreject();return;}
 if(now>=advertise){
  advertise=now+1000;
  char msg[32];snprintf(msg,sizeof msg,"TamaDesk/V3/%08lx/%02d",(unsigned long)myid,skin);
  struct sockaddr_in a=naddr(broadcast,31833);
  NW(sendto)(beacons,msg,23,0,(struct sockaddr*)&a,sizeof a);
 }
 for(int i=nfound-1;i>=0;i--)if(now-nearby[i].seen>4500){
  memmove(nearby+i,nearby+i+1,(--nfound-i)*sizeof *nearby);
  if(chosen>i||(chosen==nfound&&chosen))chosen--;
 }
 struct sockaddr_in a;
 for(int i=0;i<12&&canio(beacons,0)==1;i++){
  char msg[32];socklen_t len=sizeof a;
  int n=NW(recvfrom)(beacons,msg,sizeof msg,0,(struct sockaddr*)&a,&len);
  if(n==23&&ntohs(a.sin_port)==31833)nnotice(msg,a.sin_addr.s_addr,now);
 }
 if(canio(offers,0)==1){
  socklen_t len=sizeof a;wirefd=NW(accept)(offers,(struct sockaddr*)&a,&len);
  if(wirefd<0)return;
  if(!nprivate(a.sin_addr.s_addr)||!nnonblock(wirefd)){nreject();return;}
  other=(Neighbor){a.sin_addr.s_addr,0,now,0};
  for(int i=0;i<nfound;i++)if(nearby[i].addr==other.addr)other=nearby[i];
  asking=1;deadline=now+20000;
 }
}
static void npump(void){
#ifdef TAMAFRIENDS
 if(tl.live){if(!fpump())nstop();return;}
#endif
 if(!paired)return;
 if(!nsent)nsent=v3_ir_tx(nbuf,64);
 if(nsent){
  int w=canio(wirefd,1);if(w<0){nstop();return;}
  if(w){int sent=NW(send)(wirefd,(void*)nbuf,nsent,0);
   if(sent<=0){nstop();return;}
   nsent-=sent;memmove(nbuf,nbuf+sent,nsent);
  }
 }
 int r=canio(wirefd,0);if(!r)return;
 unsigned char rxdata[64];
 int n=r<0?-1:NW(recv)(wirefd,(void*)rxdata,64,0);
 if(n<=0)nstop();else v3_ir_rx(rxdata,n);
}
