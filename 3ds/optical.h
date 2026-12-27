#pragma once
#include <stdint.h>
#include <stdbool.h>
// The V3 sends an AGC leader, then marks 1214 or 1819 us apart, LSB first.
typedef struct {uint32_t mark,last; unsigned count,headers,errors; uint8_t bits,value; bool seen,locked;} Optical;
static int sample(Optical *s,uint32_t us,bool active){
 if(!active)return -1;
 uint32_t gap=us-s->last;s->last=us;
 if(!s->seen){s->seen=true;s->mark=us;return -1;}
 if(gap<470)return -1;
 uint32_t span=us-s->mark;s->mark=us;
 if(span>=10600&&span<=13400&&gap<3800){
  s->locked=true;s->bits=0;s->value=0;s->headers++;return -1;}
 if(!s->locked)return -1;
 if(span<920||span>2120){if(s->bits)s->errors++;s->locked=false;return -1;}
 s->value=(s->value>>1)|(span>1516?128:0);
 if(++s->bits==8){s->count++;s->bits=0;return s->value;}
 return -1;
}
