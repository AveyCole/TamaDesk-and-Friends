extern int p1transfer(unsigned char*,int,int),p1save(void);
int petSlot(void){
 static const int slots[]={-1,2,1,0,8,6,7,5,4,3,20,21,22,23,24,25,10};
 static const u32 expected[]={0x84939190,0x987698a0,0x2b878668,0xbadebc1f,0xd79c0d4b,0x337b03f5,0x7ab22951,0x945a9f5a,0x87a60319};
 if(model>=33&&model<=41)return model-22;
 if(model<1||model>16)return -1;
 int id=slots[model];return id<9&&expected[id]!=romcrc?-1:id;
}
static void petEndian(u8*p){
#ifdef GEKKO
 extern void flipTG(u8*);flipTG(p);
#endif
}
static int petApply(u8*p,int len){
 if((model==16||model>=33))return p1transfer(p,len,1);
 int n=tg18_state_size(toy),min=n+165888;
 if(len<min)return 0;
 int size=min;
 for(int i=min-2048;i<min;i++){if(p[i]>1)return 0;size+=4096*p[i];}
 if(size!=len)return 0;
 petEndian(p);
 u32 h[3];memcpy(h,p,12);if(h[0]!=0x54313853||h[1]!=1||h[2]+212!=n)return 0;
 char path[180];snprintf(path,sizeof path,ROOT "%s.bin",names[model]);
 FILE*f=fopen(path,"rb");if(!f)return 0;
 int ok=1;
 for(int i=0;i<2048&&ok;i++)if(changed[i]&&!p[min-2048+i])
  ok=!fseek(f,i*4096,SEEK_SET)&&fread(cart+i*4096,1,4096,f)==4096;
 fclose(f);if(!ok||tg18_load_state(toy,p,n)<0)return 0;
 memcpy(t18_sram,p+n,131072);memcpy((void*)tg18_picture(toy),p+n+131072,32768);
 memcpy(changed,p+min-2048,2048);
 for(int i=0;i<2048;i++)if(changed[i]){memcpy(cart+i*4096,p+min,4096);min+=4096;}
 return 1;
}
int petExport(u8**out){
 if((model==16||model>=33)){int size=p1transfer(NULL,0,0);*out=malloc(size);return *out&&p1transfer(*out,size,0)?size:0;}
 int n=tg18_state_size(toy),size=n+165888;
 for(int i=0;i<2048;i++)if(changed[i])size+=4096;
 u8*p=*out=malloc(size);if(!p||tg18_save_state(toy,p,n)<0)return 0;
 memcpy(p+n,t18_sram,131072);n+=131072;memcpy(p+n,tg18_picture(toy),32768);n+=32768;
 memcpy(p+n,changed,2048);n+=2048;
 for(int i=0;i<2048;i++)if(changed[i]){memcpy(p+n,cart+i*4096,4096);n+=4096;}
 petEndian(p);return n;
}
int petImport(u8*p,int len){
 u8*old=NULL;int n=petExport(&old);if(!n){free(old);return 0;}
 char path[180];snprintf(path,sizeof path,ROOT "%s.before-transfer",names[model]);
 FILE*f=fopen(path,"wb");if(!f){free(old);return 0;}
 int ok=fwrite(old,1,n,f)==n;if(fclose(f)||!ok){free(old);return 0;}
 ok=petApply(p,len)&&((model==16||model>=33)?p1save():savegame());
 if(!ok)petApply(old,n);
 free(old);return ok;
}
