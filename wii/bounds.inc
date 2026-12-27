typedef struct {int l,t,r,b;} Fit;
static Fit tv;
static int valid_fit(Fit v){
 return v.l>=0&&v.r>=0&&v.t>=0&&v.b>=0&&v.l<=128&&v.r<=128&&v.t<=96&&v.b<=96&&!(v.l%2)&&!(v.r%2);
}
static void bounds(Fit v,int *l,int *t,int *r,int *b){
 *l=(v.l*width/640)&~1;*r=width-((v.r*width/640)&~1);
 *t=v.t*height/480;*b=height-v.b*height/480;
}
static void move_corner(Fit *v,int side,int dx,int dy){
 Fit a=*v;
 if(side){a.r-=dx*2;a.b-=dy;}else{a.l+=dx*2;a.t+=dy;}
 if(valid_fit(a))*v=a;
}
#define FITFILE ROOT "screen.cfg"
static void load_fit(void){
 FILE *f=fopen(FITFILE,"r");Fit a;
 if(f){if(fscanf(f,"FIT1 %4d %4d %4d %4d",&a.l,&a.t,&a.r,&a.b)==4&&valid_fit(a))tv=a;fclose(f);}
}
static int store_fit(Fit a){
 FILE *f=fopen(FITFILE,"w");if(!f)return 0;
 int ok=fprintf(f,"FIT1 %d %d %d %d\n",a.l,a.t,a.r,a.b)>0;
 return fclose(f)==0&&ok;
}
