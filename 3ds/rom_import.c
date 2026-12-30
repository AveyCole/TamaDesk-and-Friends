/* Only the firmware list embedded at build time supplies output paths.
   ZIP member names never become paths. No move or overwrite of user files. */
#include "rom_import.h"
#include <dirent.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdint.h>
#include <sys/stat.h>
#include <mbedtls/sha256.h>
#include <minizip/unzip.h>
#ifdef GEKKO
#define CARD "sd:/"
#define HOME_DIR CARD "apps/PocketTama/"
#define LIST HOME_DIR "models.csv"
#elif defined(__3DS__)
#define CARD "sdmc:/"
#define LIST "romfs:/models.csv"
#else
#define CARD ""
#define LIST "models.csv"
#endif
#ifndef HOME_DIR
#define HOME_DIR CARD "3ds/PocketV3/"
#endif
#define INBOX CARD "TamaROMs/"
#define CACHE HOME_DIR ".tamads-import-v1"
#define COUNT 72
#define BLOCK 65536
#define MAX_ROM_BYTES (512u*1024*1024)

typedef struct {
 char name[64];
 unsigned char hash[32];
} Model;
typedef struct {
 Model model[COUNT];
 ImportStats *stats;
 ImportProgress progress;
 unsigned char *buffer;
 int first,failed;
 size_t capacity;
 unsigned long bytes;
} Scan;
static int catalog(Scan *s){
 FILE *f=fopen(LIST,"rb");
 if(!f)return 0;
 char line[160];int i=0;
 while(i<COUNT&&fgets(line,sizeof line,f)){
  char *comma=strchr(line,',');
  if(!comma)break;
  *comma++=0;
  size_t n=strlen(line);
  if(n<5||n>=64||strcmp(line+n-4,".bin")||strpbrk(line,"/:\\")||strspn(comma,"0123456789ABCDEFabcdef")!=64)break;
  strcpy(s->model[i].name,line);
  for(int j=0;j<32;j++){
   char pair[3]={comma[2*j],comma[2*j+1],0};
   s->model[i].hash[j]=(unsigned char)strtol(pair,NULL,16);
  }
  i++;
 }
 fclose(f);
 return i==COUNT;
}
static int plausible(unsigned long n){
 return n==98304||n==655360||n==786432||n==12288||n==16384||n==524288||n==4194304||n==8386560||n==8388608;
}
static int tick(Scan *s){
 if(s->progress&&!s->progress(s->stats))s->stats->stopped=1;
 return !s->stats->stopped;
}
static void install(Scan *s,const unsigned char *digest,size_t n){
 int id=0;while(id<COUNT&&memcmp(s->model[id].hash,digest,32))id++;
 if(id==COUNT){s->stats->unknown++;return;}
 char dest[128],temp[144];
 snprintf(dest,sizeof dest,HOME_DIR "%s",s->model[id].name);
 struct stat st;
 if(!stat(dest,&st)){
  /* Same-size files are checked independently when visiting HOME_DIR. */
  if(st.st_size==n)s->stats->known++;else s->stats->conflict++;
  return;
 }
 if(errno!=ENOENT){s->stats->errors++;return;}
 snprintf(temp,sizeof temp,"%s.importing",dest);
 // Exclusive creation also protects any partial file left by a power loss.
 int fd=open(temp,O_WRONLY|O_CREAT|O_EXCL,0666);
 if(fd<0){s->stats->errors++;return;}
 FILE *out=fdopen(fd,"wb");
 if(!out){close(fd);remove(temp);s->stats->errors++;return;}
 int ok=fwrite(s->buffer,1,n,out)==n;
 if(fclose(out))ok=0;
 if(!ok||!stat(dest,&st)||errno!=ENOENT||rename(temp,dest)){
  remove(temp);s->stats->errors++;return;
 }
 if(s->first<0)s->first=id;
 s->stats->added++;
}
static void read_one(Scan *s,FILE *file,unzFile zip,unsigned long n,const char *baseName){
 if(!plausible(n)){s->stats->unknown++;return;}
 if(s->bytes>MAX_ROM_BYTES-n){s->stats->errors++;s->failed=1;return;}
 s->bytes+=n;s->stats->checked++;
 if(!tick(s))return;
 if(n>s->capacity){
  free(s->buffer);s->capacity=0;s->buffer=malloc(n);
  if(!s->buffer){s->stats->errors++;return;}
  s->capacity=n;
 }
 if(zip&&unzOpenCurrentFile(zip)!=UNZ_OK){s->stats->errors++;return;}
 mbedtls_sha256_context sha;mbedtls_sha256_init(&sha);
 unsigned char hash[32];
 int ok=mbedtls_sha256_starts(&sha,0)==0;
 for(size_t off=0;ok&&off<n;){
  size_t step=n-off>BLOCK?BLOCK:n-off;
  int got=zip?unzReadCurrentFile(zip,s->buffer+off,step):(int)fread(s->buffer+off,1,step,file);
  if(got<=0||mbedtls_sha256_update(&sha,s->buffer+off,got)){ok=0;break;}
  off+=got;
  if(!tick(s)){ok=0;break;}
 }
 if(zip&&unzCloseCurrentFile(zip)!=UNZ_OK)ok=0;
 if(!zip&&file&&(fgetc(file)!=EOF||ferror(file)))ok=0;
 if(mbedtls_sha256_finish(&sha,hash))ok=0;
 mbedtls_sha256_free(&sha);
 if(s->stats->stopped)return;
 if(!ok){s->stats->errors++;return;}
 if(baseName){
  for(int i=0;i<COUNT;i++){
   if(!strcasecmp(s->model[i].name,baseName)&&memcmp(s->model[i].hash,hash,32)){
    s->stats->conflict++;break;
   }
  }
 }
 install(s,hash,n);
}
static void archive(Scan *s,const char *path){
 unzFile z=unzOpen(path);
 if(!z){s->stats->errors++;return;}
 int rc=unzGoToFirstFile(z),count=0;
 while(rc==UNZ_OK&&!s->failed&&tick(s)){
  unz_file_info entry;
  if(++count>4096||unzGetCurrentFileInfo(z,&entry,NULL,0,NULL,0,NULL,0)!=UNZ_OK){
   s->stats->errors++;break;
  }
  if(entry.uncompressed_size){
   if(entry.flag&1)s->stats->errors++;
   else read_one(s,NULL,z,entry.uncompressed_size,NULL);
  }
  rc=unzGoToNextFile(z);
 }
 if(rc!=UNZ_OK&&rc!=UNZ_END_OF_LIST_OF_FILE)s->stats->errors++;
 unzClose(z);
}
/* Snapshot names before adding files to the same directory. Only user-selected
   locations are visited. No recursive scan of the rest of the SD card. */
typedef struct Input {struct Input *next;int zip,home;char path[];} Input;
static Input *scan_dirs(Scan *s,unsigned char key[32]){
 const char *dirs[]={HOME_DIR,INBOX};
 Input *head=NULL;
 mbedtls_sha256_context sha;mbedtls_sha256_init(&sha);
 mbedtls_sha256_starts(&sha,0);
 mbedtls_sha256_update(&sha,(unsigned char *)s->model,sizeof s->model);
 unsigned count=0;
 for(int i=0;i<2;i++){
  DIR *d=opendir(dirs[i]);
  if(!d){if(!i||errno!=ENOENT)s->stats->errors++;continue;}
  struct dirent *e;
  while((e=readdir(d))){
   const char *name=e->d_name,*ext=strrchr(name,'.');
   if(*name=='.'||(ext&&!strcasecmp(ext,".importing")))continue;
   int zip=ext&&!strcasecmp(ext,".zip");
   if(!i&&!zip&&(!ext||(strcasecmp(ext,".bin")&&strcasecmp(ext,".rom"))))continue;
   size_t n=strlen(dirs[i])+strlen(name)+1;
   Input *p=malloc(sizeof(*p)+n);
   if(!p){s->stats->errors++;break;}
   snprintf(p->path,n,"%s%s",dirs[i],name);
   struct stat st;
   if(stat(p->path,&st)||!S_ISREG(st.st_mode)){free(p);continue;}
   if(++count>1024){free(p);s->stats->errors++;break;}
   mbedtls_sha256_update(&sha,(unsigned char*)p->path,n);
   mbedtls_sha256_update(&sha,(unsigned char*)&st.st_size,sizeof st.st_size);
   mbedtls_sha256_update(&sha,(unsigned char*)&st.st_mtime,sizeof st.st_mtime);
   p->home=!i;p->zip=zip;p->next=head;head=p;
  }
  closedir(d);
 }
 mbedtls_sha256_finish(&sha,key);mbedtls_sha256_free(&sha);
 return head;
}
static void discard(Input *p){while(p){Input *next=p->next;free(p);p=next;}}
int import_roms(int force,ImportStats *stats,ImportProgress progress){
 memset(stats,0,sizeof *stats);
 Scan s={.stats=stats,.progress=progress,.first=-1};
 if(!catalog(&s)){stats->errors++;return -1;}
 unsigned char key[32],last[32];
 Input *list=scan_dirs(&s,key);
 if(!list)return -1;
 FILE *file=fopen(CACHE,"rb");
 if(file){
  int same=fread(last,1,32,file)==32&&!memcmp(last,key,32);
  fclose(file);
  if(!force&&same){discard(list);return -1;}
 }
 for(Input *p=list;p&&!s.failed&&tick(&s);p=p->next){
  if(p->zip){archive(&s,p->path);continue;}
  struct stat st;
  if(stat(p->path,&st)||(file=fopen(p->path,"rb"))==NULL){stats->errors++;continue;}
  read_one(&s,file,NULL,st.st_size,p->home?p->path+strlen(HOME_DIR):NULL);
  fclose(file);
 }
 free(s.buffer);discard(list);
 if(!stats->stopped&&!stats->errors&&!stats->conflict){
  if(stats->added)discard(scan_dirs(&s,key));
  file=fopen(CACHE,"wb");
  if(file){fwrite(key,1,32,file);fclose(file);}
 }
 return s.first;
}
