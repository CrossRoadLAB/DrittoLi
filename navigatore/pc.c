/* Per compilarlo: clang --target=wasm32 -O2 -nostdlib -ffreestanding -fno-builtin -fwrapv -w -Wl,--no-entry -Wl,-z,stack-size=262144 -Wl,--initial-memory=16777216 -Wl,--max-memory=1610612736 pc.c -o ../drittoli/assets/motore.wasm
   Il motore del navigatore dentro il programma per PC (WebAssembly): stessa mappa, stessa ricerca, stessi percorsi.
   Gira in un Worker; i file delle mappe arrivano da js_open/js_read. */
#define SW 800
#define SH 480
#define X(n) __attribute__((export_name(#n)))
#define I(n) __attribute__((import_module("env"),import_name(#n)))
I(js_open) int js_open(const char*n); I(js_read) int js_read(int h,unsigned o,void*b,unsigned n); I(js_ms) unsigned js_ms(void); I(js_calc) void js_calc(int n);
void*memset(void*d,int c,unsigned long n){unsigned char*p=d;while(n--)*p++=(unsigned char)c;return d;}
void*memcpy(void*d,const void*s,unsigned long n){unsigned char*p=d;const unsigned char*q=s;while(n--)*p++=*q++;return d;}
#include "core.c"
#include "ui.c"
/* memoria: elenco di blocchi liberi in ordine di indirizzo, uniti quando si toccano */
extern u8 __heap_base;typedef struct FB{u32 n;struct FB*nx;}FB;static FB*fl;static u32 hEnd;
void*p_alloc(u32 n){n=(n+23)&~7u;for(FB**p=&fl;*p;p=&(*p)->nx)if((*p)->n>=n){FB*b=*p;if(b->n>=n+64){FB*r=(FB*)((u8*)b+n);r->n=b->n-n;r->nx=b->nx;*p=r;b->n=n;}else *p=b->nx;return (u8*)b+8;}
  if(!hEnd)hEnd=((u32)&__heap_base+7)&~7u;u32 top=(u32)__builtin_wasm_memory_size(0)<<16;if(hEnd+n>top){u32 pg=(hEnd+n-top+0xFFFFF)>>16;if(__builtin_wasm_memory_grow(0,pg)==~0ul)return 0;}FB*b=(FB*)hEnd;hEnd+=n;b->n=n;return (u8*)b+8;}
void p_free(void*q){if(!q)return;FB*b=(FB*)((u8*)q-8),**p=&fl;while(*p&&*p<b)p=&(*p)->nx;b->nx=*p;*p=b;if(b->nx&&(u8*)b+b->n==(u8*)b->nx){b->n+=b->nx->n;b->nx=b->nx->nx;}if(p!=&fl){FB*a=(FB*)((u8*)p-4);if((u8*)a+a->n==(u8*)b){a->n+=b->n;a->nx=b->nx;}}}
int p_open(const char*n){return js_open(n);} int p_read(int h,u32 o,void*b,u32 n){return js_read(h,o,b,n);} void p_close(int h){} u32 p_size(int h){return 0;}
u32 p_ms(void){return js_ms();} void p_present(void){} void p_part(int x,int y,int w,int h){} int p_save(const char*n,const void*b,u32 c){return 0;}
int p_load(const char*n,void*b,u32 c){return 0;} void p_beep(int k){} void p_bright(int l){} void p_vol(int v){} void p_info(int k,char*b){*b=0;} void p_gps(void){} void p_action(int a){} int p_usb(void){return 0;} int p_say(const char*const*f,int n){return 0;} u32 p_utc(void){return 0;} void p_setutc(u32 t){}

/* per il disegno servono insieme i riquadri di tutte le zone: ognuna tiene i suoi e si scambiano prima di disegnare */
typedef struct{TI*tix[4];u32 tn[4];int hT,hN;PL*plc;u32 npl,cb;Slot s[NS];int ok;}VZ;static VZ*vz_[ZMAX];static int zPt; /* zona usata per percorsi e nomi */
static char io[4096];static int out[32];
static void swp(void*a,void*b,u32 n){u32*x=a,*y=b;for(n/=4;n--;){u32 t=*x;*x++=*y;*y++=t;}}
static void swz(VZ*v){swp(v->tix,tix,sizeof tix);swp(v->tn,tn,sizeof tn);swp(&v->hT,&hT,4);swp(&v->hN,&hN,4);swp(&v->plc,&plc,4);swp(&v->npl,&npl,4);swp(&v->cb,&cacheB,4);swp(v->s,sl,sizeof sl);mset(nc,0,sizeof nc);}
static VZ*vget(int z){if(vz_[z])return vz_[z];VZ*v=p_alloc(sizeof(VZ));if(!v)return 0;mset(v,0,sizeof(VZ));vz_[z]=v;u32 h[10];
  if((v->hT=zfile(z,"TILES.BIN"))<0||(v->hN=zfile(z,"NAMES.BIN"))<0)return v;p_read(v->hT,0,h,40);for(int i=0;i<4;i++){v->tn[i]=h[2+2*i];if(v->tn[i]&&!(v->tix[i]=rd(v->hT,h[3+2*i],v->tn[i]*12,0,0,"")))return v;}
  int f=zfile(z,"PLACES.BIN");if(f>=0){p_read(f,0,h,8);v->npl=h[1];v->plc=h[1]?rd(f,8,h[1]*32,0,0,""):0;if(!v->plc)v->npl=0;}v->ok=1;return v;}
X(buf) char*x_buf(void){return io;} X(out) int*x_out(void){return out;} X(fb) u16*x_fb(void){return fb;}
X(avvia) int x_avvia(void){scr=S_MAP;loadZones();if(!nz)return 0;if(!load()||!rtInit())return 0;out[0]=mX;out[1]=mY;return nz;}
X(cerca) int x_cerca(int cx,int cy){search(io,cx,cy);return nrs;}
X(ris) void x_ris(int i,int cx,int cy){Res*r=rs+i;out[0]=r->x;out[1]=r->y;out[2]=r->ty;out[3]=u2m(dist(r->x,r->y,cx,cy));char*p=io;scpy(p,r->n,48);scpy(p+64,r->c,62);const char*t=tnm(r->ty);scpy(p+128,t,40);}
X(lingua) void x_lingua(int l){lang=l>=0&&l<9?l:0;}
/* tracciati: 3 tipi, un punto ogni tanto */
#define TMAX 160000
static int*trc[3],trn[3];static int pts[24],npt,cur;
/* percorso intero attraverso tutte le tappe e le zone; in out: per ogni tratto tempo (decimi), metri, pedaggio */
X(calcola) int x_calcola(int n,int m,int evM,int evZ){const int*q=(int*)io;npt=imin(n,11);for(int i=0;i<2*npt;i++)pts[i]=q[i];trn[m]=0;if(!trc[m])trc[m]=p_alloc(TMAX*8);cfgMwy=evM;cfgZtl=evZ;cfgToll=0;plM=m;int head=-1,ztl=0,zm=0;
  for(int i=0;i+1<npt;i++){int x=pts[2*i],y=pts[2*i+1],tx=pts[2*i+2],ty=pts[2*i+3];u32 t=0,l=0,c=0;
    for(int g=0;;g++){js_calc(i);if(g>8||!plan(x,y,head,tx,ty,0))return -(i+1);Route*r=R_;t+=r->tm;l+=r->len;c+=r->toll;ztl|=r->ztl;zm|=1<<curZn;int st=imax(1,r->n/40000+1);
      for(int k=0;k<r->n&&trn[m]<TMAX;k+=(k+st<r->n||k==r->n-1?st:r->n-1-k)){trc[m][2*trn[m]]=r->p[k].x;trc[m][2*trn[m]+1]=r->p[k].y;trn[m]++;}
      if(r->n>1)head=atn2(r->p[r->n-1].y-r->p[r->n-2].y,r->p[r->n-1].x-r->p[r->n-2].x);if(r->gz<0)break;x=gt[r->gz].x;y=gt[r->gz].y;if(!zoneGo(gt[r->gz].b))return -(i+1);}
    out[3*i]=(int)t;out[3*i+1]=(int)l;out[3*i+2]=(int)c;}
  out[31]=ztl;out[30]=zm;return npt-1;}
X(svuota) void x_svuota(void){trn[0]=trn[1]=trn[2]=0;}
/* vista che contiene il tracciato o i punti in io */
X(inquadra) void x_inquadra(int m,int n){int a=1<<30,b=1<<30,c=0,d=0;const int*q=(int*)io;for(int i=0;i<n;i++){a=imin(a,q[2*i]);c=imax(c,q[2*i]);b=imin(b,q[2*i+1]);d=imax(d,q[2*i+1]);}for(int i=0;m>=0&&i<trn[m];i++){int*p=trc[m]+2*i;a=imin(a,p[0]);c=imax(c,p[0]);b=imin(b,p[1]);d=imax(d,p[1]);}
  int z=3;while(z<NZ-1&&((c-a)/UPP[z]>SW-120||(d-b)/UPP[z]>SH-120))z++;out[0]=(a+c)/2;out[1]=(b+d)/2;out[2]=z;}
static void line(int m,u16 c,int w){int*p=trc[m],n=trn[m],a[2],b[2],st=imax(1,UPP[vz]/300);if(n<2)return;prj(p[0],p[1],a);for(int i=1;i<n;i+=(i+st<n?st:1)){prj(p[2*i],p[2*i+1],b);if(i<n-1&&iabs(a[0]-b[0])+iabs(a[1]-b[1])<24)continue;seg(a[0],a[1],b[0],b[1],w,c);a[0]=b[0];a[1]=b[1];}}
/* punti da mostrare in io: coppie x,y */
X(disegna) void x_disegna(int x,int y,int z,int sel,int n){z=imax(0,imin(NZ-1,z));setMpu(y);view(x,y,z,0,SW/2,SH/2);clT=0;clB=SH;for(int i=0;i<SW*SH;i++)fb[i]=BG;mapKeep=1;nlab=0;static int q[24];mcpy(q,io,imin(n,12)*8);
  int c0[2],c1[2];inv(0,0,c0,c0+1);inv(SW,SH,c1,c1+1);
  for(int k=0;k<nz;k++){ZR*r=zr+k;if((r->cx<<14)>c1[0]||((r->cx+r->cw)<<14)<c0[0]||(r->cy<<14)>c1[1]||((r->cy+r->ch)<<14)<c0[1])continue;VZ*v=vget(k);if(!v||!v->ok)continue;swz(v);int hm=haveMap;haveMap=1;map_draw(1);haveMap=hm;swz(v);}
  mapKeep=0;for(int m=0;m<3;m++)if(m!=sel&&trn[m]){line(m,BG,72);line(m,G_(116),46);}if(sel>=0&&trn[sel]){line(sel,BG,92);line(sel,GRN,64);}
  for(int i=0;i<n&&i<12;i++){int a[2];prj(q[2*i],q[2*i+1],a);int px=a[0]/16,py=a[1]/16;if(px<-30||py<-30||px>SW+30||py>SH+30)continue;if(!i){disc(px,py,11,BG);disc(px,py,9,TXT);disc(px,py,4,BG);}else if(i==n-1)icPin(px,py,RED);else{char b[4];pn(b,i);disc(px,py,11,BG);disc(px,py,10,ACC);text(&FS,px-tw(&FS,b)/2+1,py-6,b,BG);}}}
X(punto) void x_punto(int sx,int sy){inv(sx,sy,out,out+1);}
/* nome della strada e del paese piu' vicini al punto */
X(nome) int x_nome(int x,int y){int z=zoneBest(x,y,curZn);if(z!=curZn&&!zoneGo(z))return 0;setMpu(y);io[0]=io[64]=0;Snap s;if(!nearest(x,y,m2u(400),-1,&s))return 0;Cell c;if(cell(s.ci,&c))nameOf(c.e[s.e].nm,io,62);out[0]=s.px;out[1]=s.py;int bd=1<<30;for(u32 i=0;i<npl;i++)if(plc[i].r<=3){int d=dist(x,y,plc[i].x,plc[i].y);if(d<bd){bd=d;scpy(io+64,plc[i].n,24);}}return 1;}
