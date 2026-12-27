static char file[160],backup[168],tmp[168];
static u32 crc(const u8*data,int n){u32 c=~0u;for(int i=0;i<n;i++){c^=data[i];for(int j=0;j<8;j++)c=(c>>1)^((0-(c&1))&0xedb88320u);}return ~c;}
static u32 romcrc;
static int savegame(void){
 FILE*f=fopen(tmp,"wb");if(!f)return 0;
 u32 n=model?tg18_state_size(toy):v3_state_size();
 u8*b=malloc(n);if(!b){fclose(f);return 0;}
 if(model){if(tg18_save_state(toy,b,n)<0){free(b);fclose(f);return 0;}}else v3_state_save(b);
 u32 head[3]={0x50575431,romcrc,n};int ok=fwrite(head,4,3,f)==3&&fwrite(b,1,n,f)==n;free(b);
 if(model){ok&=fwrite(t18_sram,1,T18_SRAM_SIZE,f)==T18_SRAM_SIZE;
 ok&=fwrite(changed,1,2048,f)==2048;
 for(int i=0;i<2048;i++)if(changed[i])ok&=fwrite(cart+4096*i,1,4096,f)==4096;

 }
#ifdef WII_SAVE_SCREEN
 if(model)ok&=fwrite(tg18_picture(toy),2,16384,f)==16384;
#endif
 if(fclose(f)||!ok)return 0;
 struct stat st;int exists=stat(file,&st)==0;
 if(exists){
  if(remove(backup)&&errno!=ENOENT)return 0;
  if(rename(file,backup))return 0;
 }
 if(rename(tmp,file)){if(exists)rename(backup,file);return 0;}
 return 1;
}
static int restore(const char*path){
 FILE*f=fopen(path,"rb");if(!f)return 0;
 u32 h[3];u32 n=model?tg18_state_size(toy):v3_state_size();
 if(fread(h,4,3,f)!=3||h[0]!=0x50575431||h[1]!=romcrc||h[2]!=n){fclose(f);return 0;}
 u8*data=malloc(n);int ok=data&&fread(data,1,n,f)==n;
 if(model&&ok){
 u8 flags[2048];long at=ftell(f);fseek(f,T18_SRAM_SIZE,SEEK_CUR);
 ok=fread(flags,1,2048,f)==2048;long want=ftell(f);
 if(ok)for(int i=0;i<2048;i++)if(flags[i])want+=4096;
 fseek(f,0,SEEK_END);
#ifdef WII_SAVE_SCREEN
 int lcd=ftell(f)==want+32768;if(lcd)want+=32768;
#endif
 if(!ok||want!=ftell(f)){free(data);fclose(f);return 0;}
 fseek(f,at,SEEK_SET);ok=tg18_load_state(toy,data,n)>=0;
 if(ok){ok=fread(t18_sram,1,T18_SRAM_SIZE,f)==T18_SRAM_SIZE;fseek(f,2048,SEEK_CUR);memcpy(changed,flags,2048);
 for(int i=0;i<2048;i++)if(flags[i])ok&=fread(cart+4096*i,1,4096,f)==4096;
#ifdef WII_SAVE_SCREEN
 if(lcd){extern uint16_t *wii_lcd(tg18_t*);ok&=fread(wii_lcd(toy),2,16384,f)==16384;}
#endif
 }
 }else if(ok)ok=v3_state_load(data,n);free(data);fclose(f);return ok;
}
static void release_model(void){
 free(toy);toy=NULL;free(t18_sram);t18_sram=NULL;
 for(int i=0;i<128;i++)t18_fblk[i]=NULL;
 flash=NULL;memset(changed,0,sizeof changed);
 free(cart);cart=NULL;
}
static int load_model(void){
 snprintf(file,sizeof file,ROOT "%s.bin",names[model]);FILE*f=fopen(file,"rb");int len=model?8388608:524288;cart=malloc(len);
 if(!cart||!f||fread(cart,1,len,f)!=len){if(f)fclose(f);release_model();return 0;}fclose(f);
 romcrc=crc(cart,len);
 if(model){if(memcmp(cart,"SPII",4)||!color_init(cart)){release_model();return 0;}time_t now=time(NULL);struct tm*t=localtime(&now);if(t)tg18_set_time(toy,t->tm_year+1900,t->tm_mon+1,t->tm_mday,t->tm_hour,t->tm_min,t->tm_sec);}
 else v3_init(cart,len);
 snprintf(file,sizeof file,ROOT "%s.sav",names[model]);snprintf(tmp,sizeof tmp,"%s.new",file);snprintf(backup,sizeof backup,"%s.bak",file);
 if(!restore(file))restore(backup);
 return 1;
}

#include "../petstate.inc"
