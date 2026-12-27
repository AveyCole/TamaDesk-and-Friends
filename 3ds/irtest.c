#include <stdio.h>
#include <stdlib.h>
#include "optical.h"
static uint32_t us;static Optical rx;
static int got;static uint8_t bytes[4096];
static void pocket_pulse(int32_t delta){
 static uint64_t ticks;ticks+=delta;us=ticks/512;
 int b=sample(&rx,us,true);if(b>=0&&got<4096)bytes[got++]=b;
}
#define POCKET_IR
#define main life_main
#include "../life.c"
#undef main
int main(int argc,char **argv){
 if(argc<2)return 1;
 char *a[]={"irtest",argv[1],"b","80"};
 life_main(4,a);
 printf("leaders=%u decoded=%d firmware=%d errors=%u\n",rx.headers,got,S.ir_txn,rx.errors);
 for(int i=0;i<got&&i<12;i++)printf("%02x ",bytes[i]);puts("");
 for(int i=0;i<S.ir_txn&&i<12;i++)printf("%02x ",S.ir_txq[i]);puts("");
 return !got||got!=S.ir_txn||memcmp(bytes,S.ir_txq,got)!=0;
}

