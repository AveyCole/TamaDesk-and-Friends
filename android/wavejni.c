/* Pix Wave 1, ARM + SPI. Experimental. All addresses below are guest addresses.
 * The dump is read only. An instance owns its RAM, IRQ state, and its ARM engine. */
#include <unicorn/unicorn.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include <jni.h>

#define PPU 0xd0500000u
#define DMA 0xd0300000u
#define ADC 0xc00c0000u
#define SPI 0xc0080000u
#define ROM_BYTES 8388608
#define MAXOBJ 512
typedef uint32_t U;
typedef struct {int32_t x,y,r,ry,rx,b,l;} Rect;
typedef struct {
 U version,pc,timer,shift,ppu,dma,irqs[64],pending,count,prev;
 uint64_t tick,elapsed;
 uint8_t flash[8192];
 U sleep;
 Rect boxes[MAXOBJ],sprites[MAXOBJ];
 U regs[6][9],status,low[8];
 uint32_t lcd[128*128];
} State;
static const struct {U base,bytes;} map[]={
 {0,0x800000},{0x1e00000,0x200000},{0xff000000,0x4000},{0xf8000000,0x10000},{0xf0000000,0x4000},
 {0xc0000000,0x100000},{0xd0000000,0x10000},{0xd0100000,0x10000},{0xd0200000,0x10000},
 {DMA,0x10000},{PPU,0x10000},{0xd0600000,0x10000},{0xd0800000,0x10000},{0xd0700000,0x10000},{0xd0900000,0x10000},{0xd0400000,0x10000}
};
#define MAPS (sizeof(map)/sizeof(map[0]))
typedef struct {
 uc_engine *uc;
 uc_hook hook;
 uint8_t *rom,*memory[MAPS];
 State s;
 U keys,failed,dirty,held,left[3];
} Device;
static U get(Device *d,U addr){
 U x=0;
 if(uc_mem_read(d->uc,addr,&x,4))d->failed=1;
 return x;
}
static void put(Device *d,U addr,U x){
 if(uc_mem_write(d->uc,addr,&x,4))d->failed=1;
}
static U readreg(Device *d,int r){
 U x=0;
 if(uc_reg_read(d->uc,r,&x))d->failed=1;
 return x;
}
static void setreg(Device *d,int r,U x){
 if(uc_reg_write(d->uc,r,&x))d->failed=1;
}
static void interrupt(State *s,U num){
 for(U i=0;i<s->pending;i++)if(s->irqs[i]==num)return;
 if(s->pending<64)s->irqs[s->pending++]=num;
}
static void io(uc_engine *uc,uc_mem_type type,uint64_t a,int size,int64_t value,void *ptr){
 Device *d=ptr;
 State *s=&d->s;
 U v=value;
 if(type==UC_MEM_READ){
  switch(a){
  case 0xc00000a0:put(d,a,d->keys&8?0:4);break;
  case 0xc0000180:put(d,a,(d->keys&7)<<1);break;
  case 0xd0000028:put(d,a,get(d,a)|0x8000);break;
  case 0xc0090010:{
   U sel=get(d,0xc0090008)>>3,sec=s->elapsed/2000;
   put(d,a,sel==0?sec%60:sel==1?sec/60%60:sel==2?sec/3600%24:sel==3?(sec/86400)&255:sel==4?(sec/86400)>>8:0);
   break;
  }
  case PPU+0x18c:put(d,a,s->ppu);break;
  case 0xd0100028:
   put(d,a,s->pending?s->irqs[0]:0);
   if(s->pending){s->pending--;memmove(s->irqs,s->irqs+1,4*s->pending);}
   break;
  case DMA+0x1fc:put(d,a,s->dma);break;
  case SPI+16:put(d,SPI+12,0);break;
  case 0xc0020070:s->timer=(s->timer+128)&65535;put(d,a,s->timer);break;
  }
  return;
 }
 switch(a){
 case 0xd0000030:if(v==0x5005)uc_emu_stop(uc);break;
 case DMA+0x1fc:s->dma&=~v;break;
 case SPI+8:s->shift=(s->shift<<8)|(v&255);if((s->shift&0xffffefff)==0x207fe000)memset(s->flash+(s->shift&4096),255,4096);put(d,SPI+12,1);break;
 case PPU+0x18c:s->ppu&=~v;break;
 case PPU+0x31c:
  if(s->count<MAXOBJ)uc_mem_read(uc,PPU+0x300,&s->boxes[s->count++],sizeof(Rect));
  break;
 case PPU+0x1c8:{
  U src=get(d,PPU+0x1c0),offset=get(d,PPU+0x1c4);
  if(offset==0x2000&&s->count){
   memcpy(s->sprites,s->boxes,s->count*sizeof(Rect));
   s->prev=s->count;s->count=0;
  }
  if(offset>=0x1000&&offset<0x10000&&v<(0x10000-offset)/4){
   if(uc_mem_read(uc,src,d->memory[10]+offset,(v+1)*4))d->failed=1;
  }else d->failed=1;
  s->ppu|=4;interrupt(s,27);break;
 }
 case PPU+0x1f0:
  if(v==1){s->ppu|=1;interrupt(s,27);d->dirty=1;}
  break;
 }
}
static void destroy(Device *d){
 if(!d)return;
 if(d->uc)uc_close(d->uc);
 for(unsigned i=0;i<MAPS;i++)free(d->memory[i]);
 free(d->rom);free(d);
}
static Device *create(const uint8_t *rom){
 Device *d=calloc(1,sizeof(Device));
 if(!d)return NULL;
 if(uc_open(UC_ARCH_ARM,UC_MODE_ARM,&d->uc)||uc_ctl_set_cpu_model(d->uc,UC_CPU_ARM_926))goto fail;
 for(unsigned i=0;i<MAPS;i++){
  if(posix_memalign((void**)&d->memory[i],16384,map[i].bytes))goto fail;
  memset(d->memory[i],0,map[i].bytes);
  if(uc_mem_map_ptr(d->uc,map[i].base,map[i].bytes,UC_PROT_ALL,d->memory[i]))goto fail;
 }
 d->rom=malloc(ROM_BYTES);
 if(!d->rom)goto fail;
 memcpy(d->rom,rom,ROM_BYTES);
 memcpy(d->s.flash,rom+0x7fe000,8192);
 memcpy(d->memory[0],rom+128,0x350b4);
 put(d,0xd000003c,1);put(d,SPI+12,1);
 d->s.version=0x50315802;
 if(uc_hook_add(d->uc,&d->hook,UC_HOOK_MEM_READ|UC_HOOK_MEM_WRITE,(void*)io,d,0xc0000000,0xdfffffff))goto fail;
 return d;
fail:destroy(d);return NULL;
}
static int run(Device *d,U start,int count){
 uc_err result=uc_emu_start(d->uc,start,0x66004,0,count);
 d->s.pc=readreg(d,UC_ARM_REG_PC);
 if(result)d->failed=result;
 return !d->failed;
}
static int step(Device *d){
 State *s=&d->s;
 // Stop at the ROM's power-save request, then finish restoring interrupt state.
 if(s->sleep){
  s->elapsed++;
  if(!d->keys&&s->elapsed%120000)return 1;
  Device *next=create(d->rom);
  if(!next)return 0;
  memcpy(next->s.flash,s->flash,sizeof s->flash);next->s.elapsed=s->elapsed;
  uc_hook_del(next->uc,next->hook);
  Device temp=*d;*d=*next;*next=temp;
  if(uc_hook_add(d->uc,&d->hook,UC_HOOK_MEM_READ|UC_HOOK_MEM_WRITE,(void*)io,d,0xc0000000,0xdfffffff))d->failed=1;
  destroy(next);
  return 1;
 }
 if(s->pc!=0x1e19358&&!run(d,s->pc,30000))return 0;
 if(s->pc==0x66004){s->sleep=1;return 1;}
 if((get(d,DMA)&1)&&(get(d,DMA+64)&1)){
  for(U i=DMA;i<=DMA+64;i+=64){
   U src=get(d,i+4),dst=get(d,i+8),n=get(d,i+12);
   if(src==SPI+16&&(s->shift>>24)==3){
    U off=s->shift&0xffffff;
    if(off>=ROM_BYTES||n>ROM_BYTES-off||uc_mem_write(d->uc,dst,off>=0x7fe000?s->flash+(off&8191):d->rom+off,n))return 0;
   }else if(dst==SPI+8&&(s->shift>>24)==2){
    U off=s->shift&0xffffff;
    if(off>=0x7fe000&&off<ROM_BYTES&&n<=ROM_BYTES-off&&uc_mem_read(d->uc,src,s->flash+(off&8191),n))return 0;
   }
   put(d,i,get(d,i)&~1u);
  }
  s->dma=3;interrupt(s,24);
 }
 if(s->tick>=10&&!(s->tick&1)){
  interrupt(s,9);interrupt(s,17);
  U ctl=get(d,ADC+4);
  if(ctl&0x40){
   put(d,ADC+4,(ctl&~0x70u)|0x8080);put(d,ADC+8,0xc000);interrupt(s,29);
  }
  if(!(s->tick&15)&&get(d,PPU+0x188)){s->ppu|=0x800;interrupt(s,27);}
 }
 if(s->pc==0x7e578&&!run(d,s->pc+4,28))return 0;
 U ps=readreg(d,UC_ARM_REG_CPSR);
 if(s->pending&&!(ps&128)){
  setreg(d,UC_ARM_REG_CPSR,(ps&~63u)|0x92);
  setreg(d,UC_ARM_REG_SPSR,ps);setreg(d,UC_ARM_REG_LR,s->pc+4);
  s->pc=24;
 }
 s->tick++;s->elapsed++;
 return !d->failed;
}
static void render(Device *d){
 State *s=&d->s;
 U line=get(d,PPU+0x50);
 if(line&&line<0x1ffff00){
  for(int y=0;y<128;y++){
   uint16_t row[128];
   if(uc_mem_read(d->uc,get(d,line+4*y),row,256))return;
   for(int x=0;x<128;x++){
    U c=row[x];
    s->lcd[y*128+x]=0xff000000|((c&0xf800)<<8)|((c&0x7e0)<<5)|((c&31)<<3);
   }
  }
  return;
 }
 for(U i=0;i<s->prev;i++){
  Rect q=s->sprites[i];
  if(q.x < -512||q.x>512||q.y < -512||q.y>512||q.r < -512||q.r>512||q.b < -512||q.b>512)continue;
  int width=q.r-q.x+1,height=q.y-q.b+1;
  if(width<=0||height<=0||width>256||height>256)continue;
  U a=PPU+0x2000+16*i;
  U addr=((get(d,a)&65535)|((get(d,a+8)&255)<<16))*2,attr=get(d,a+4)>>16;
  U bpp=((attr&3)+1)*2;
  if(bpp==6||addr>=0x800000||addr+width*height>0x800000)continue;
  uint8_t *pix=d->memory[0]+addr;
  uint16_t *pal=(uint16_t*)(d->memory[10]+0x1000+32*((attr>>8)&15));
  for(int y=0;y<height;y++){
   int yy=127-q.y+y;
   if((unsigned)yy>=128)continue;
   for(int x=0;x<width;x++){
    int xx=q.x+160+x;
    if((unsigned)xx>=128)continue;
    U pos=(y*width+x)*bpp;
    U col=pal[(pix[pos>>3]>>(8-bpp-(pos&7)))&((1u<<bpp)-1)];
    if(!(col&32768))s->lcd[yy*128+xx]=0xff000000|(((col>>10)&31)*255/31<<16)|(((col>>5)&31)*255/31<<8)|((col&31)*255/31);
   }
  }
 }
}
// Serialize architectural registers only. Never persist host addresses or translation blocks.
static void banks(Device *d,int load){
 static const U modes[]={31,17,18,19,23,27};
 State *s=&d->s;
 if(!load)s->status=readreg(d,UC_ARM_REG_CPSR);
 for(int i=0;i<6;i++){
  setreg(d,UC_ARM_REG_CPSR,0xc0|modes[i]);
  for(int j=0;j<(i?8:7);j++){
   int id=j<5?UC_ARM_REG_R8+j:j==5?UC_ARM_REG_SP:j==6?UC_ARM_REG_LR:UC_ARM_REG_SPSR;
   if(load)setreg(d,id,s->regs[i][j]);else s->regs[i][j]=readreg(d,id);
  }
 }
 setreg(d,UC_ARM_REG_CPSR,s->status);
 for(int j=0;j<8;j++){
  if(load)setreg(d,UC_ARM_REG_R0+j,s->low[j]);else s->low[j]=readreg(d,UC_ARM_REG_R0+j);
 }
}
#define API(n) Java_org_pocketv3_WaveCore_##n
JNIEXPORT jlong JNICALL API(open)(JNIEnv *e,jclass cls,jbyteArray rom){
 if(!rom||(*e)->GetArrayLength(e,rom)!=ROM_BYTES)return 0;
 jbyte *bytes=(*e)->GetByteArrayElements(e,rom,NULL);
 if(!bytes)return 0;
 Device *d=create((uint8_t*)bytes);
 (*e)->ReleaseByteArrayElements(e,rom,bytes,JNI_ABORT);
 return (jlong)(intptr_t)d;
}
JNIEXPORT void JNICALL API(close)(JNIEnv *e,jclass cls,jlong ptr){destroy((Device*)(intptr_t)ptr);}
JNIEXPORT jint JNICALL API(frame)(JNIEnv *e,jclass cls,jlong ptr,jint ms,jint mask,jintArray out){
 Device *d=(Device*)(intptr_t)ptr;
 if(!d||ms<0||ms>64)return -1;
 // The ROM distinguishes taps from swipes by duration. Android may
 // keep a tap down through a slow redraw, so time it in guest ticks.
 for(int i=0;i<3;i++)if((mask&~d->held)&(1u<<i))d->left[i]=80;
 d->held=mask;
 for(int i=0;i<ms*2;i++){
  d->keys=mask&8;
  for(int j=0;j<3;j++)if(d->left[j]){d->keys|=1u<<j;d->left[j]--;}
  if(!step(d))return -1;
 }
 if(d->dirty){render(d);d->dirty=0;}
 if(out&&(*e)->GetArrayLength(e,out)==16384)(*e)->SetIntArrayRegion(e,out,0,16384,(jint*)d->s.lcd);
 return 0;
}
JNIEXPORT jbyteArray JNICALL API(save)(JNIEnv *e,jclass cls,jlong ptr){
 Device *d=(Device*)(intptr_t)ptr;
 if(!d||d->failed)return NULL;
 banks(d,0);
 z_stream z={0};
 if(deflateInit(&z,1)!=Z_OK)return NULL;
 U n=sizeof(State);
 for(U i=0;i<MAPS;i++)n+=map[i].bytes;
 z.avail_out=deflateBound(&z,n);
 uint8_t *buf=malloc(z.avail_out);
 jbyteArray result=NULL;
 if(!buf)goto end;
 z.next_out=buf;
 z.next_in=(Bytef*)&d->s;z.avail_in=sizeof(State);
 if(deflate(&z,Z_NO_FLUSH)!=Z_OK)goto end;
 for(U i=0;i<MAPS;i++){
  z.next_in=d->memory[i];z.avail_in=map[i].bytes;
  if(deflate(&z,Z_NO_FLUSH)!=Z_OK)goto end;
 }
 if(deflate(&z,Z_FINISH)==Z_STREAM_END){
  result=(*e)->NewByteArray(e,z.total_out);
  if(result)(*e)->SetByteArrayRegion(e,result,0,z.total_out,(jbyte*)buf);
 }
end:
 deflateEnd(&z);free(buf);return result;
}
JNIEXPORT jboolean JNICALL API(load)(JNIEnv *e,jclass cls,jlong ptr,jbyteArray data){
 Device *d=(Device*)(intptr_t)ptr;
 if(!d||!data)return 0;
 z_stream z={0};
 if(inflateInit(&z)!=Z_OK)return 0;
 int ok=0;
 z.avail_in=(*e)->GetArrayLength(e,data);
 jbyte *buf=(*e)->GetByteArrayElements(e,data,NULL);
 if(!buf)goto end;
 z.next_in=(uint8_t*)buf;
 z.next_out=(Bytef*)&d->s;z.avail_out=sizeof(State);
 if(inflate(&z,Z_NO_FLUSH)!=Z_OK||z.avail_out)goto end;
 State *s=&d->s;
 if(s->version!=0x50315801||s->pending>64||s->count>MAXOBJ||s->prev>MAXOBJ)goto end;
 for(U i=0;i<MAPS;i++){
  z.next_out=d->memory[i];z.avail_out=map[i].bytes;
  if(inflate(&z,Z_NO_FLUSH)!=(i==MAPS-1?Z_STREAM_END:Z_OK)||z.avail_out)goto end;
 }
 banks(d,1);ok=!d->failed&&!z.avail_in;
end:
 if(buf)(*e)->ReleaseByteArrayElements(e,data,buf,JNI_ABORT);
 inflateEnd(&z);return ok;
}
