static int calibrate(GXRModeObj *mode){
 Fit anchor=tv;int drag=0,x0=0,y0=0; Fit edit=tv;int old=scale,side=0,dirty=1,repeat=0,error=0,exit_app=0;
 scale=0;picture_mode(mode);
 while(!quit){
  if(dirty){flip^=1;draw_fit(fb[flip],edit,error?2:side);pointer(fb[flip]);VIDEO_SetNextFramebuffer(fb[flip]);VIDEO_Flush();dirty=0;}
  VIDEO_WaitVSync();WPAD_ScanPads();u32 k=WPAD_ButtonsDown(0),held=WPAD_ButtonsHeld(0);
  if(k&WPAD_BUTTON_HOME){exit_app=1;break;}
  if(k&WPAD_BUTTON_B)break;
  if(update_aim())dirty=1;
  if(drag){
   if(!aim.ok||!(held&WPAD_BUTTON_A)){drag=0;continue;}
   edit=drag_fit(anchor,side,aim.x-x0,aim.y-y0);dirty=1;continue;
  }
  if(aim.ok&&(k&WPAD_BUTTON_A)){
   int x=aim.x,y=aim.y;
   if((x<edit.l+112&&y<edit.t+112)||(x>=528-edit.r&&y>=368-edit.b)){
    side=x>=320;anchor=edit;x0=x;y0=y;drag=dirty=1;error=0;continue;
   }
   if(y>=194&&y<240&&x>=150&&x<490){
    side=x>=320;error=0;dirty=1;continue;
   }
   if(y>=272&&y<323&&x>=150&&x<490){
    if(x>=365){k=WPAD_BUTTON_PLUS;}
    else if(x>=261)break;
   }
  }
  if(k&WPAD_BUTTON_A){if(store_fit(edit)){tv=edit;old=0;break;}error=dirty=1;continue;}
  if(k&(WPAD_BUTTON_1|WPAD_BUTTON_2|WPAD_BUTTON_PLUS)){
   if(k&WPAD_BUTTON_PLUS)edit=(Fit){0};
   else side=!!(k&WPAD_BUTTON_2);
   error=0;dirty=1;
  }
  u32 dirs=WPAD_BUTTON_UP|WPAD_BUTTON_DOWN|WPAD_BUTTON_LEFT|WPAD_BUTTON_RIGHT;
  if(!(held&dirs))repeat=0;
  if((k&dirs)||((held&dirs)&&++repeat>=16)){
   repeat=(k&dirs)?0:13;
   move_corner(&edit,side,!!(held&WPAD_BUTTON_RIGHT)-!!(held&WPAD_BUTTON_LEFT),!!(held&WPAD_BUTTON_DOWN)-!!(held&WPAD_BUTTON_UP));
   dirty=1;error=0;
  }
 }
 scale=old;picture_mode(mode);return exit_app||quit;
}

