typedef struct {int x,y,ok;} Aim;
static Aim aim;
static int update_aim(void){
 struct ir_t ir={0};WPAD_IR(0,&ir);
 Aim next={0};
 if(ir.valid&&ir.x>=0&&ir.y>=0&&ir.x<640&&ir.y<480)
  next=(Aim){(int)ir.x,(int)ir.y,1};
 int changed=next.ok!=aim.ok||next.x!=aim.x||next.y!=aim.y;
 aim=next;return changed;
}
static void pointer(u32 *dst){
 if(!aim.ok)return;
 int x=aim.x*width/640,y=aim.y*height/480;
 for(int j=-12;j<=12;j++)for(int i=-12;i<=12;i+=2){
  int a=x+i,b=y+j,d=i*i+j*j;
  if(a<0||a>=width||b<0||b>=height||d>144||(d<36&&d>9))continue;
  dst[b*width/2+a/2]=d>96?yuv(49,29,72):d<10?yuv(255,60,115):yuv(255,251,200);
 }
}
static int limit(int x,int hi){return x<0?0:x>hi?hi:x;}
static Fit drag_fit(Fit v,int side,int dx,int dy){
 if(side){v.r=limit(v.r-dx,128)&~1;v.b=limit(v.b-dy,96);}
 else{v.l=limit(v.l+dx,128)&~1;v.t=limit(v.t+dy,96);}
 return v;
}
static int pick_row(const u8 *found,int cur,int y){
 if(y<133||y>=383)return -1;
 int n=0,ids[COUNT_TAMA],pos=0;
 for(int i=0;i<COUNT_TAMA;i++)if(found[i]){if(cur==i)pos=n;ids[n++]=i;}
 int at=limit(pos-2,n>5?n-5:0)+(y-133)/50;
 return at<n?ids[at]:-1;
}
static int aim_button(void){
 if(!aim.ok)return 2;
 int x=aim.x,lo=0,hi=640;
 if(!scale){lo=tv.l;hi-=tv.r;}
 else{int w[]={640,576,432,384,320};lo=(640-w[scale])/2;hi=640-lo;}
 return x<lo+(hi-lo)/3?1:x>=hi-(hi-lo)/3?4:2;
}

