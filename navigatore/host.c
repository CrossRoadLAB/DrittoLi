#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char DIRN[200];static unsigned T=1000;
static int WN;extern int printf(const char*,...);
#define WARNW(s,w) (WN++,printf("LARGO lingua %d: %d celle in %d px\n",lang,cells(s),w))
#include "core.c"
#include "ui.c"
static FILE*fs_[32];
void*p_alloc(u32 n){return malloc(n);}void p_free(void*p){free(p);}
int p_open(const char*n){char b[300];sprintf(b,"%s/%s",DIRN,n);for(char*q=b;*q;q++)if(*q==92)*q=47;for(int i=0;i<32;i++)if(!fs_[i]){fs_[i]=fopen(b,"rb");return fs_[i]?i:-1;}return -1;}
static long nrd,brd;int p_read(int h,u32 o,void*b,u32 n){nrd++;brd+=n;fseek(fs_[h],o,0);return fread(b,1,n,fs_[h]);}u32 p_size(int h){return 0;}
void p_close(int h){fclose(fs_[h]);fs_[h]=0;}u32 p_ms(void){return T;}void p_present(void){}void p_part(int x,int y,int w,int h){}
int p_save(const char*n,const void*b,u32 c){return 1;}int p_load(const char*n,void*b,u32 c){if(strcmp(n,"PERCORSI.BIN"))return 0;int h=p_open(n);if(h<0)return 0;int k=p_read(h,0,b,c);p_close(h);return k;}
static u32 U=1041380000u;static int nb;u32 p_utc(void){return U+T/1000;}void p_setutc(u32 t){U=t-T/1000;}void p_bright(int l){}void p_vol(int v){}void p_info(int k,char*b){strcpy(b,k?"49 MB":"Windows CE 5.00");}void p_gps(void){}static int VOX;int p_say(const char*const*f,int n){if(VOX&&n){int d=navOn&&nMv<R_[0].nm?(int)(R_[0].m[nMv].d-nAlong):-1;printf("[%3d km/h, svolta a %5d m] ",gKmh,d);for(int i=0;i<n;i++)printf("%s ",f[i]);printf("\n");}return 1;}void p_beep(int k){nb++;}void p_action(int a){printf("azione %d\n",a);}int p_usb(void){return 0;}
static void shot(const char*f){ui_draw();char b[200];sprintf(b,"shots/%s.ppm",f);FILE*o=fopen(b,"wb");fprintf(o,"P6 320 240 255\n");for(int i=0;i<SW*SH;i++){u16 c=fb[i];fputc((c>>11)*255/31,o);fputc((c>>5&63)*255/63,o);fputc((c&31)*255/31,o);}fclose(o);}
static void tap(int x,int y){ui_down(x,y);ui_up(x,y);T+=200;}
static void type(const char*s){for(;*s;s++){if(*s==' '){tap(90,220);continue;}for(int r=0;r<3;r++){const char*k=KR[0][r];for(int i=0;k[i];i++)if(k[i]==*s)tap(i*32+16+(r==2?32:0),120+r*33);}}for(int i=0;i<4||ss.st;i++){T+=200;ui_tick();}}
#include "scen.c"
