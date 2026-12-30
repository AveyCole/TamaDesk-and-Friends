/* Frontend adapter for the two T7 cartridges. One active device per
 * process. Keeping the clock and EEPROM bus with the CPU matters when
 * play is suspended mid-byte. No host pointers are serialized. */
#include "core/t7.c"
#include "core/t7_cpu.c"
#include "core/t7_memory.c"
#include "core/t7_eeprom.c"
#include "core/t7_sound.c"
#include "icons.h"
#include "icons_friends.h"
#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif
static uint8_t rom[786432];
static size_t length;
static uint32_t over;
static uint32_t carry;
static int16_t tail[32];
void tama_log(const char *fmt,...){(void)fmt;}
ResHandle resource_get_handle(int id){return id;}
size_t resource_size(ResHandle h){return length;}
const uint8_t *t7_compat_rom_mapped(void){return rom;}
size_t resource_load_byte_range(ResHandle h,size_t offset,uint8_t *out,size_t n){
 if(offset>=length||n>length-offset)return 0;
 memcpy(out,rom+offset,n);return n;
}
const unsigned char* figure_rom_ptr(void){return NULL;}
unsigned figure_rom_length(void){return 0;}
/* The complete EEPROM is checkpointed by the frontend, without a second
 * persistence store that might belong to a different game. */
bool persist_exists(uint32_t key){return false;}
int persist_read_data(uint32_t key,void *buf,size_t n){return -1;}
status_t persist_write_data(uint32_t key,const void *buf,size_t n){return S_SUCCESS;}
status_t persist_delete(uint32_t key){return S_SUCCESS;}

#define EXTRA(X) X(s_flag_c) X(s_flag_v) X(s_flag_i) X(s_flag_d) X(s_nz_n) X(s_nz_z) \
 X(spi_pos) X(spi_cmd0) X(spi_addr_b) X(spi_addr) X(spi_is_read) X(spi_rxfifo) X(spi_rxr) X(spi_rxw) \
 X(carry) X(tail) X(s_video_accumulator) X(s_tbh_accumulator) X(over) \
 X(s_data) X(s_dirty) X(s_state) X(s_output) X(s_last_clk) X(s_last_data) \
 X(s_read) X(s_bits_tx) X(s_address) X(s_addressbyte) X(s_base) X(s_span) \
 X(g_snd_next) X(s_per) X(s_due) X(s_run) X(s_dac) X(s_rend) X(s_pos) \
 X(s_acc) X(s_hp_x) X(s_hp_y) X(s_lp) X(s_last)
#define COUNT(v) +sizeof(v)
enum { STATE_LEN=8+T7_SAVE_SIZE EXTRA(COUNT) };

EXPORT int v7_open(const uint8_t *bytes,int len){
 if(!bytes||(len!=655360&&len!=786432))return 0;
 if(g_initialised)t7_release();
 length=len;
 memcpy(rom,bytes,len);
 #define CLEAR(v) memset(&v,0,sizeof(v));
 EXTRA(CLEAR)
 s_span=g_snd_next=0x7fffffff;
 if(!t7_init()||t7_is_friends()!=(len==786432))return 0;
 t7_snd_config(4000000,32000);
 t7_snd_set_mode(1);
 t7_snd_synth(0);
 t7_snd_capture(1);
 t7_snd_reset();
 return STATE_LEN;
}
EXPORT int v7_state(uint8_t *buf,int n,int load){
 if(!g_initialised||!buf||n!=STATE_LEN)return 0;
 uint32_t magic=0x54370100u+t7_is_friends(),hash=2166136261u,expected;
 uint8_t *p=buf+8+T7_SAVE_SIZE;
 if(!load){
  carry=s_w-s_r;
  if(carry>32)return 0;
  for(unsigned j=0;j<carry;j++)tail[j]=s_ring[(s_r+j)&(RING-1)];
  memcpy(buf,&magic,4);
  if(t7_serialize_state(buf+8,T7_SAVE_SIZE)!=T7_SAVE_SIZE)return 0;
  #define SAVE(v) memcpy(p,&v,sizeof(v));p+=sizeof(v);
  EXTRA(SAVE)
 }
 for(int i=8;i<n;i++)hash=(hash^buf[i])*16777619u;
 if(!load){memcpy(buf+4,&hash,4);return 1;}
 memcpy(&expected,buf+4,4);
 if(memcmp(buf,&magic,4)||hash!=expected)return 0;
 g_rom_bank_id=0xff;
 if(!t7_deserialize_state(buf+8,T7_SAVE_SIZE))return 0;
 t7_snd_reset();
 #define LOAD(v) memcpy(&v,p,sizeof(v));p+=sizeof(v);
 EXTRA(LOAD)
 if(carry>32)return 0;
 s_r=0;s_w=carry;
 memcpy(s_ring,tail,carry*sizeof(int16_t));
 return over<4000&&s_address<4096&&s_bits_tx<=8&&s_video_accumulator<VIDEO_PERIOD_CYCLES&&s_tbh_accumulator<TBH_RATE;
}
EXPORT int v7_frame(int ms,int buttons,uint8_t *out,int16_t *pcm){
 if(!g_initialised||ms<0||ms>64)return 0;
 if(ms){
  t7_set_buttons(buttons&7);
  uint32_t budget=ms*4000u-over;
  over=t7_step_cycles(budget)-budget;
  int16_t muted[64*32];
  t7_snd_pull(pcm?pcm:muted,ms*32,0);
 }
 if(out){t7_get_display(out);t7_get_icons(out+1488);}
 return 1;
}
EXPORT void v7_icons(uint32_t *rows){
 memcpy(rows,t7_is_friends()?g_icons_fr:g_icons,200*sizeof(uint32_t));
}
