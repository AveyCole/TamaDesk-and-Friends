static int settings(GXRModeObj *mode,int *point){
 int row=0,mouse=0;update_aim();
 while(!quit){
  flip^=1;u32 *dst=fb[flip];
  VIDEO_ClearFrameBuffer(mode,dst,COLOR_BLACK);paint_sides(dst);display(dst);
  cardUI(dst,row,*point);{nfb=dst;nlabel(180,paired?"TamaLink  /  Paired":"TamaLink  /  Friends",row==6?4:2);if(!model)nlabel(207,callBanner?"Care alerts   On":"Care alerts   Off",row==7?4:2);}if(mouse)pointer(dst);
  VIDEO_SetNextFramebuffer(dst);VIDEO_Flush();VIDEO_WaitVSync();
  WPAD_ScanPads();PAD_ScanPads();u32 k=WPAD_ButtonsDown(0);
  if(k&WPAD_BUTTON_HOME)return -1;
  if(k&(WPAD_BUTTON_MINUS|WPAD_BUTTON_B))return 0;
  if(update_aim()&&aim.ok&&aim.x>=140&&aim.x<500&&aim.y>=120&&aim.y<(!model?440:400)){
   mouse=1;row=(aim.y-120)/40;
  }
  int total=model?7:8;
  if(k&WPAD_BUTTON_UP){mouse=0;row=(row+total-1)%total;}
  if(k&WPAD_BUTTON_DOWN){mouse=0;row=(row+1)%total;}
  int step=k&WPAD_BUTTON_LEFT?-1:k&(WPAD_BUTTON_RIGHT|WPAD_BUTTON_A)?1:0;
  if(!step)continue;
  if(row==0){scale=(scale+step+5)%5;picture_mode(mode);}
  if(row==1){if(!scale){scale=2;picture_mode(mode);}cycle_bezel(step);}
  if(row==2)silent=!silent;
  if(row==7)callBanner=!callBanner;
  if(row==3)*point=!*point;
  if(row==4&&(k&WPAD_BUTTON_A)&&calibrate(mode))return -1;
  if(row==6&&(k&WPAD_BUTTON_A)){if(nscreen()<0)return -1;mouse=0;if(paired){paused=0;return 0;}continue;}
  if(row==5&&(k&WPAD_BUTTON_A))return 1;
 }
 return -1;
}
