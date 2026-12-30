/* Android NDK smoke test. Use a private, local Wave 1 dump only. */
#include <stdio.h>
#include <time.h>
#include "../android/wavejni.c"
static int advance_ms(Device *d,int ms,int keys){
 d->keys=keys;
 for(int i=0;i<ms*2;i++)if(!step(d)){
  fprintf(stderr,"halt at %x, step %llu, error %u\n",d->s.pc,(unsigned long long)d->s.tick,d->failed);return 0;
 }
 render(d);
 return 1;
}
static void screen(Device *d,FILE *f){
 fwrite(d->s.lcd,4,16384,f);
 printf("%llu pc %x sprites %u frame %08lx\n",(unsigned long long)d->s.tick,d->s.pc,d->s.prev,crc32(0,(Bytef*)d->s.lcd,sizeof(d->s.lcd)));
}
int main(int argc,char **argv){
 if(argc!=3)return 1;
 FILE *in=fopen(argv[1],"rb");
 uint8_t *data=malloc(ROM_BYTES);
 if(!in||!data||fread(data,1,ROM_BYTES,in)!=ROM_BYTES||fgetc(in)!=EOF)return 2;
 fclose(in);
 Device *d=create(data);
 free(data);
 if(!d)return 3;
 FILE *out=fopen(argv[2],"wb");
 if(!out)return 4;
 clock_t start=clock();
 if(!advance_ms(d,1700,0))return 5;
 screen(d,out);
 if(!advance_ms(d,32,1)||!advance_ms(d,143,0))return 6;
 screen(d,out);
 if(!advance_ms(d,32,2)||!advance_ms(d,353,0))return 7;
 screen(d,out);
 for(int i=0;i<42;i++){
  if(!advance_ms(d,40,2)||!advance_ms(d,310,0))return 8;
  if(i<12||i%3==2)screen(d,out);
 }
 for(int i=0;i<8;i++){
  if(!advance_ms(d,1500,0))return 9;
  screen(d,out);
 }
 fclose(out);
 printf("CPU %.3f seconds for %.3f simulated seconds\n",(double)(clock()-start)/CLOCKS_PER_SEC,d->s.tick/2000.0);
 destroy(d);
 return 0;
}
