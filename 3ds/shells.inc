static const int modelPhoto[]={-1,0,2,4,0,2,6,8,10,12,0,2,6,8,10,12,14,16,18,20,22,24,26,28,16,18,20,22,24,26,24,24,22,14,14,-1,-1,-1,-1,-1,-1,-1,30,31,32,33,34,35,36,37,38};
static int lcdBox[4];
static int skin_count(void){return current>=51?0:current>=42?1:current>=35?0:current?2:39;}
static void shell_pref(char*path){if(current)snprintf(path,96,BASE "skin-%02d.cfg",current);else strcpy(path,BASE "skin");}
static void load_shell(int id){
 shells=id!=skin_count();face=id;loaded=0;
 if(!shells)return;
 if(!current){select_skin(id);return;}
 char path[64];snprintf(path,sizeof path,"romfs:/model%d.bin",modelPhoto[current]+id);
 FILE*f=fopen(path,"rb");u8 xy[10];
 if(f){
  if(fread(xy,1,10,f)==10&&fread(skin.rgb,1,sizeof skin.rgb,f)==sizeof skin.rgb&&xy[0]<xy[2]&&xy[1]<xy[3]&&xy[2]<=196&&xy[3]<=240){
   for(int i=0;i<4;i++)lcdBox[i]=xy[i];
   memcpy(skin.keys,xy+4,6);loaded=1;
  }
  fclose(f);
 }
 if(!loaded){shells=0;face=skin_count();}
}
static void restore_shell(void){
 char path[96];shell_pref(path);FILE*f=fopen(path,"rb");int n=current?0:1;
 if(f){int v=fgetc(f);if(v>=0&&v<=skin_count())n=v;fclose(f);}
 load_shell(n);
}
static void choose_shell(int n){
 int count=skin_count()+1;load_shell((n+count)%count);
 char path[96];shell_pref(path);FILE*f=fopen(path,"wb");if(f){fputc(face,f);fclose(f);}
}
static void live_shell(void){
 if(!shells||!loaded)return;
 rect(lower,0,0,320,240,0xffff);
 for(int x=0;x<196;x++)for(int y=0;y<240;y++)lower[(62+x)*240+239-y]=skin.rgb[y][x];
 int w=lcdBox[2]-lcdBox[0],h=lcdBox[3]-lcdBox[1];
 for(int x=0;x<w;x++)for(int y=0;y<h;y++)
 lower[(62+lcdBox[0]+x)*240+239-lcdBox[1]-y]=top[(80+x*240/w)*240+239-y*240/h];
 for(int i=0;i<3;i++)if(held&(1<<i))rect(lower,skin.keys[i*2]+59,skin.keys[2*i+1]-3,7,7,AQUA);
}
