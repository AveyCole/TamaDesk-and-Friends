static u16 *top;
static u16 headers[3][400*240],buttons[320*240],badges[8][58*22];
static u64 failed_until;
static bool display_ready(void){
 return !gspIsPresentPending(GFX_TOP)&&!gspIsPresentPending(GFX_BOTTOM);
}
static void next_frame(void){
 while(!display_ready())gspWaitForVBlank();
 top=(u16*)gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
 lower=(u16*)gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);
 rect(top,0,0,400,240,0x20e7);
 rect(lower,0,0,320,240,0x20e7);
}
static void present_frame(void){
 gfxFlushBuffers();gfxSwapBuffers();
 // Do not block infrared polling. The next draw checks both display queues.
 if(!ir_mode)gspWaitForVBlank();
}
static void badge(int id,int x,int y){
 for(int i=0;i<58;i++)memcpy(lower+(x+i)*240+218-y,badges[id]+i*22,44);
}
static void status_icons(void){
 if(paused)badge(0,2,4);
 if(muted)badge(1,260,4);
 if(ir_mode){badge(ir_mode==2?3:2,2,210);badge(tx_ok?4:7,260,210);}
 if(ir_error)badge(6,2,180);
 if(osGetTime()<failed_until)badge(5,260,180);
}
static u16 bezel[4][2][80*240];
static int theme;
static void next_theme(void){
 theme=(theme+1)%5;
 FILE *f=fopen(BASE "theme.cfg","wb");if(f){fputc(theme,f);fclose(f);}
}
static void draw_bezel(void){
 if(theme>=4)return;
 memcpy(top,bezel[theme][0],sizeof bezel[0][0]);
 memcpy(top+320*240,bezel[theme][1],sizeof bezel[0][1]);
}
static int load_ui(void){
 const char *paths[]={"romfs:/bezel.rgb","romfs:/bezel1.rgb","romfs:/bezel2.rgb","romfs:/bezel3.rgb"};
 for(int i=0;i<4;i++){
  FILE *art=fopen(paths[i],"rb");if(!art)return 0;
  int ok=fread(bezel[i],1,sizeof bezel[i],art)==sizeof bezel[i];fclose(art);if(!ok)return 0;
 }
 FILE *cfg=fopen(BASE "theme.cfg","rb");if(cfg){int n=fgetc(cfg);if(n>=0&&n<=4)theme=n;fclose(cfg);}
 FILE*f=fopen("romfs:/ui.rgb","rb");if(!f)return 0;
 int ok=fread(headers,1,sizeof headers,f)==sizeof headers&&fread(buttons,1,sizeof buttons,f)==sizeof buttons&&fread(badges,1,sizeof badges,f)==sizeof badges;
 fclose(f);return ok;
}


