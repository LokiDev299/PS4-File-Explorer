#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include "font.h"

#define PATHLEN 1024
#define MAXENT 512
static const char *roots[]={"/app0","/data/PS4FileExplorer"};
typedef struct { char name[256]; int dir; long long size; } Entry;
static Entry entries[MAXENT];
static int count, selected, root, moving, running=1;
static char cwd[PATHLEN], marked[PATHLEN], status[128];
static SDL_Renderer *ren;
static void msg(const char *s){snprintf(status,sizeof status,"%s",s);}
static int join(char *out,size_t cap,const char *a,const char *b){
 int n=snprintf(out,cap,"%s/%s",a,b); return n>=0 && (size_t)n<cap;
}
static int cmp(const void *a,const void *b){
 const Entry *x=a,*y=b;
 if(x->dir!=y->dir) return y->dir-x->dir;
 return strcmp(x->name,y->name);
}
static void refresh(void){
 count=0; selected=0;
 DIR *d=opendir(cwd);
 if(!d){msg("Cannot open directory");return;}
 struct dirent *e;
 while((e=readdir(d)) && count<MAXENT){
  if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;
  char p[PATHLEN]; struct stat st;
  if(!join(p,sizeof p,cwd,e->d_name)||lstat(p,&st)<0)continue;
  if(!S_ISDIR(st.st_mode)&&!S_ISREG(st.st_mode))continue;
  Entry *v=&entries[count++]; snprintf(v->name,sizeof v->name,"%s",e->d_name);
  v->dir=S_ISDIR(st.st_mode);v->size=(long long)st.st_size;
 }
 closedir(d);qsort(entries,count,sizeof entries[0],cmp);
 if(count==MAXENT)msg("Listing limited to 512 entries");
}
static void switchroot(void){
 root=1-root;
 snprintf(cwd,sizeof cwd,"%s",roots[root]);
 msg("");
 if(root==1 && mkdir(cwd,0755)<0 && errno!=EEXIST)msg("Workspace unavailable");
 refresh();
}
static void up(void){
 if(!strcmp(cwd,roots[root]))return;
 char *p=strrchr(cwd,'/'); if(p && p>=cwd+strlen(roots[root])) *p=0;
 refresh();
}
static void enter(void){
 if(count && entries[selected].dir){
  char p[PATHLEN]; if(join(p,sizeof p,cwd,entries[selected].name)){
   snprintf(cwd,sizeof cwd,"%s",p);msg("");refresh();
  }
 }
}
static void mark(int move){
 if(!count || entries[selected].dir){msg("Select a regular file");return;}
 if(move && root!=1){msg("Move only in workspace");return;}
 if(join(marked,sizeof marked,cwd,entries[selected].name)){
  moving=move;msg(move?"Marked for move":"Marked for copy");
 }
}
static void paste(void){
 if(root!=1 || !marked[0]){msg("Select a file and workspace");return;}
 const char *name=strrchr(marked,'/'); if(!name)return; name++;
 char dst[PATHLEN]; struct stat st;
 if(!join(dst,sizeof dst,cwd,name)){msg("Path too long");return;}
 if(lstat(marked,&st)<0||!S_ISREG(st.st_mode)){msg("Source unavailable");return;}
 if(lstat(dst,&st)==0 || errno!=ENOENT){msg("Destination exists");return;}
 if(moving){
  size_t n=strlen(roots[1]);
  if(strncmp(marked,roots[1],n)||marked[n]!='/'){msg("Invalid move");return;}
  if(rename(marked,dst)<0){msg("Move failed");return;}
 } else {
  int in=open(marked,O_RDONLY); if(in<0){msg("Cannot read source");return;}
  int out=open(dst,O_WRONLY|O_CREAT|O_EXCL,0644);
  if(out<0){close(in);msg("Cannot create file");return;}
  char buf[16384]; ssize_t n; int ok=1;
  while((n=read(in,buf,sizeof buf))>0){
   ssize_t pos=0; while(pos<n){ssize_t w=write(out,buf+pos,n-pos);if(w<=0){ok=0;break;}pos+=w;}
   if(!ok)break;
  }
  if(n<0)ok=0;
  close(in); if(close(out)<0)ok=0;
  if(!ok){unlink(dst);msg("Copy failed");return;}
 }
 marked[0]=0;moving=0;msg("Operation complete");refresh();
}
static void color(int r,int g,int b){SDL_SetRenderDrawColor(ren,r,g,b,255);}
static void rect(int x,int y,int w,int h){SDL_Rect a={x,y,w,h};SDL_RenderFillRect(ren,&a);}
static void draw(void){
 color(12,20,36);SDL_RenderClear(ren);
 color(24,38,61);rect(0,0,1280,108);rect(0,630,1280,90);
 color(50,150,255);rect(0,0,8,108);
 color(240,246,255);label(ren,"PS4 FILE EXPLORER",32,18,4,30);
 color(130,192,255);label(ren,cwd,32,68,2,95);
 int start=selected>=10?selected-9:0;
 for(int i=start;i<count && i<start+10;i++){
  int y=120+(i-start)*49;
  if(i==selected){color(31,83,151);rect(24,y,1232,46);color(64,163,255);rect(24,y,5,46);}
  color(entries[i].dir?80:150,entries[i].dir?173:174,255);
  if(entries[i].dir){rect(46,y+13,24,18);rect(46,y+9,12,6);}
  else {rect(49,y+8,17,26);}
  color(235,242,255);label(ren,entries[i].name,88,y+14,2,75);
  char size[48]; if(entries[i].dir)snprintf(size,sizeof size,"DIR");else snprintf(size,sizeof size,"%lld B",entries[i].size);
  color(140,184,230);label(ren,size,1030,y+14,2,18);
 }
 if(!count){color(170,190,220);label(ren,"EMPTY OR UNAVAILABLE",40,150,3,40);}
 color(150,198,255);label(ren,"X OPEN  O BACK  L1 ROOT  SQUARE COPY  TRI MOVE  R1 PASTE",28,646,2,95);
 color(230,235,245);label(ren,status,28,680,2,95);
 SDL_RenderPresent(ren);
}
static void action(int a){
 switch(a){
 case 0: if(selected>0)selected--;break;
 case 1: if(selected+1<count)selected++;break;
 case 2: enter();break;
 case 3: up();break;
 case 4: switchroot();break;
 case 5: mark(0);break;
 case 6: mark(1);break;
 case 7: paste();break;
 case 8: running=0;break;
 }
}
int main(int argc,char **argv){
 (void)argc;(void)argv;
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)<0)return 1;
 SDL_Window *win=SDL_CreateWindow("PS4 File Explorer",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1280,720,0);
 if(!win){SDL_Quit();return 1;}
 ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED);
 if(!ren)ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
 if(!ren){SDL_DestroyWindow(win);SDL_Quit();return 1;}
 SDL_RenderSetLogicalSize(ren,1280,720);
 SDL_GameController *pad=NULL;
 for(int i=0;i<SDL_NumJoysticks();i++)if(SDL_IsGameController(i)){pad=SDL_GameControllerOpen(i);break;}
 snprintf(cwd,sizeof cwd,"%s",roots[0]);refresh();
 while(running){
  SDL_Event e;
  while(SDL_PollEvent(&e)){
   if(e.type==SDL_QUIT)running=0;
   if(e.type==SDL_CONTROLLERDEVICEADDED && !pad && SDL_IsGameController(e.cdevice.which))pad=SDL_GameControllerOpen(e.cdevice.which);
   if(e.type==SDL_CONTROLLERBUTTONDOWN){
    switch(e.cbutton.button){
    case SDL_CONTROLLER_BUTTON_DPAD_UP:action(0);break;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:action(1);break;
    case SDL_CONTROLLER_BUTTON_A:action(2);break;
    case SDL_CONTROLLER_BUTTON_B:action(3);break;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:action(4);break;
    case SDL_CONTROLLER_BUTTON_X:action(5);break;
    case SDL_CONTROLLER_BUTTON_Y:action(6);break;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:action(7);break;
    case SDL_CONTROLLER_BUTTON_START:action(8);break;
    }
   }
   if(e.type==SDL_KEYDOWN && !e.key.repeat){
    switch(e.key.keysym.sym){
    case SDLK_UP:action(0);break;case SDLK_DOWN:action(1);break;
    case SDLK_RETURN:action(2);break;case SDLK_BACKSPACE:action(3);break;
    case SDLK_TAB:action(4);break;case SDLK_c:action(5);break;
    case SDLK_m:action(6);break;case SDLK_v:action(7);break;case SDLK_ESCAPE:action(8);break;
    }
   }
  }
  draw();SDL_Delay(16);
 }
 if(pad)SDL_GameControllerClose(pad);
 SDL_DestroyRenderer(ren);SDL_DestroyWindow(win);SDL_Quit();return 0;
}
