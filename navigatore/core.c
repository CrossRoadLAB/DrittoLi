/* CrossRoad LAB NAV - motore: mappa vettoriale, percorsi A*, ricerca. Solo numeri interi. */
#include "tab.h"
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned u32; typedef long long i64; typedef unsigned long long u64;
#ifndef SW
#define SW 320
#define SH 240
#endif
#define NULLP ((void*)0)
/* piattaforma */
void*p_alloc(u32 n); void p_free(void*p); int p_open(const char*n); int p_read(int h,u32 off,void*b,u32 n); u32 p_size(int h);
u32 p_ms(void); void p_present(void); int p_save(const char*n,const void*b,u32 c); int p_load(const char*n,void*b,u32 c);
void p_beep(int k); void p_bright(int l); void p_vol(int v); void p_info(int k,char*b); void p_gps(void); void p_action(int a); int p_usb(void); void p_close(int h);
#ifdef CE
static u16*fb;
#else
static u16 fb[SW*SH];
#endif

static u32 isq(u64 v){ if(v<0x100000000ull){u32 x=(u32)v,r=0,b=1u<<30;while(b>x)b>>=2;while(b){if(x>=r+b){x-=r+b;r=(r>>1)+b;}else r>>=1;b>>=2;}return r;}
  int s=0;while((v>>s)>=0x100000000ull)s+=2;return isq(v>>s)<<(s/2);}
static int iabs(int a){return a<0?-a:a;} static int imin(int a,int b){return a<b?a:b;} static int imax(int a,int b){return a>b?a:b;}
static int atn2(int y,int x){ /* 0..1023, 0=est, 256=+y */
  int ax=iabs(x),ay=iabs(y),a; if(!ax&&!ay)return 0; while(ax>0x7FFFFF||ay>0x7FFFFF){ax>>=1;ay>>=1;}
  a=ax>=ay?ATN[ay*256/ax]:256-ATN[ax*256/ay]; if(x<0)a=512-a; if(y<0)a=-a; return a&1023;}
static int adiff(int a,int b){int d=(a-b)&1023;return d>512?d-1024:d;}
static int slen(const char*s){int n=0;while(s[n])n++;return n;}
static void scpy(char*d,const char*s,int n){int i=0;for(;i<n-1&&s[i];i++)d[i]=s[i];d[i]=0;}
static void mcpy(void*d,const void*s,u32 n){u8*a=d;const u8*b=s;while(n--)*a++=*b++;}
static void mset(void*d,int c,u32 n){u32*w=d;u32 v=c*0x01010101u;while(n>=4){*w++=v;n-=4;}u8*a=(u8*)w;while(n--)*a++=c;}
/* scrittore di testo */
static char*ps(char*p,const char*s){while(*s)*p++=*s++;*p=0;return p;}
static char*pn(char*p,int v){char t[12];int n=0;if(v<0){*p++='-';v=-v;}do{t[n++]='0'+v%10;v/=10;}while(v);while(n)*p++=t[--n];*p=0;return p;}
static char*p2(char*p,int v){*p++='0'+v/10%10;*p++='0'+v%10;*p=0;return p;}

/* ---------------------------------------------------------------- disegno */
#define C565(r,g,b) ((u16)(((r)>>3)<<11|((g)>>2)<<5|((b)>>3)))
#define G_(v) ((u16)(((v)>>3)<<11|((v)>>3)<<6|((v)>>3)))
#define BG G_(8)
#define PANEL G_(20)
#define PANEL2 G_(28)
#define LINE_ G_(44)
#define SEL G_(52)
#define TXT G_(216)
#define MUT G_(128)
#define ACC G_(244)
#define GRN C565(95,212,141)
#define RED C565(255,77,77)
#define AMB C565(240,180,60)
#define INK BG
static int clT=0,clB=SH;
static u16 mix(u16 d,u16 s,u32 a){u32 D=(d|(u32)d<<16)&0x07E0F81F,S=(s|(u32)s<<16)&0x07E0F81F;D=(D+(((S-D)*a)>>5))&0x07E0F81F;return (u16)(D|D>>16);}
static void hl(int x0,int x1,int y,u16 c){if(y<clT||y>=clB)return;x0=imax(x0,0);x1=imin(x1,SW);u16*p=fb+y*SW;for(;x0<x1;x0++)p[x0]=c;}
static void rect(int x,int y,int w,int h,u16 c){for(int j=y;j<y+h;j++)hl(x,x+w,j,c);}
static void shade(int x,int y,int w,int h,u16 c,int a){for(int j=imax(y,clT);j<imin(y+h,clB);j++)for(int i=imax(x,0);i<imin(x+w,SW);i++)fb[j*SW+i]=mix(fb[j*SW+i],c,a);}
static void rrect(int x,int y,int w,int h,int r,u16 c){ for(int j=0;j<h;j++){int d=j<r?r-j:j>=h-r?j-(h-r)+1:0,in=0,al=0;
    if(d){int k=(r<<8)-(int)isq((u64)((r*r*4-(2*d-1)*(2*d-1)))*16384);in=k>>8;al=32-((k&255)>>3);}
    hl(x+in+(al?1:0),x+w-in-(al?1:0),y+j,c);
    if(al&&y+j>=clT&&y+j<clB){int a=x+in,b=x+w-in-1;if(a>=0&&a<SW)fb[(y+j)*SW+a]=mix(fb[(y+j)*SW+a],c,al);if(b>=0&&b<SW&&b!=a)fb[(y+j)*SW+b]=mix(fb[(y+j)*SW+b],c,al);}}}
static int clip(int*a,int*b,int m){ /* Liang-Barsky, Q4 */
  i64 x0=a[0],y0=a[1],dx=b[0]-a[0],dy=b[1]-a[1];i64 p[4]={-dx,dx,-dy,dy},q[4]={x0+m,SW*16+m-x0,y0-clT*16+m,clB*16+m-y0};i64 t0=0,t1=65536;
  for(int i=0;i<4;i++){if(!p[i]){if(q[i]<0)return 0;}else{i64 t=(q[i]*65536)/p[i];if(p[i]<0){if(t>t1)return 0;if(t>t0)t0=t;}else{if(t<t0)return 0;if(t<t1)t1=t;}}}
  if(t1<65536){b[0]=(int)(x0+(dx*t1>>16));b[1]=(int)(y0+(dy*t1>>16));}
  if(t0>0){a[0]=(int)(x0+(dx*t0>>16));a[1]=(int)(y0+(dy*t0>>16));}return 1;}
/* capsula antialias, coordinate e raggio in sedicesimi di pixel */
static void seg(int x0,int y0,int x1,int y1,int r,u16 col){
  int a[2]={x0,y0},b[2]={x1,y1};int m=r+24;
  if((x0<-m&&x1<-m)||(x0>SW*16+m&&x1>SW*16+m)||(y0<clT*16-m&&y1<clT*16-m)||(y0>clB*16+m&&y1>clB*16+m))return;
  if((iabs(x0)>8000||iabs(x1)>8000||iabs(y0)>8000||iabs(y1)>8000)&&!clip(a,b,m))return;
  x0=a[0];y0=a[1];x1=b[0];y1=b[1];
  int dx=x1-x0,dy=y1-y0,len=(int)isq((u64)((i64)dx*dx+(i64)dy*dy)); if(!len){dx=len=1;}
  int nx=dy*4096/len,ny=-dx*4096/len,ux=dx*4096/len,uy=dy*4096/len,R=r+8;
  int Y0=imax((imin(y0,y1)-R)>>4,clT),Y1=imin((imax(y0,y1)+R)>>4,clB-1),bx0=(imin(x0,x1)-R)>>4,bx1=(imax(x0,x1)+R)>>4;
  int ady=iabs(dy),hw=ady*8>len?(int)((i64)(R+8)*len/ady):1<<20;
  for(int y=Y0;y<=Y1;y++){int py=y*16+8,xa=bx0,xb=bx1;
    if(hw<(1<<20)){int cx=x0+(int)((i64)(py-y0)*dx/dy);xa=imax(xa,(cx-hw)>>4);xb=imin(xb,(cx+hw)>>4);}
    xa=imax(xa,0);xb=imin(xb,SW-1);if(xa>xb)continue;
    int px=xa*16+8,d=(px-x0)*nx+(py-y0)*ny,t=(px-x0)*ux+(py-y0)*uy;u16*p=fb+y*SW+xa;
    for(int x=xa;x<=xb;x++,p++,d+=nx*16,t+=ux*16){int e=iabs(d)>>12;if(e>=R)continue;int tt=t>>12;
      if(tt<0||tt>len){if(tt>len)tt-=len;if(-tt>=R||tt>=R)continue;e=(int)isq((u64)(e*e+tt*tt));if(e>=R)continue;}
      int al=(R-e)*2;if(al>=32)*p=col;else *p=mix(*p,col,al);}}}
static void disc(int x,int y,int r,u16 c){seg(x*16+8,y*16+8,x*16+9,y*16+8,r*16,c);}
static u8 pc[SH];static short px_[SH][96];
static void poly(const int*p,int n,u16 c){ /* pari-dispari; punti in Q4 */
  mset(pc,0,SH);int any=0;
  for(int i=0;i<n;i++){const int*a=p+2*i,*b=p+2*((i+1)%n);int y0=a[1],y1=b[1];if(y0==y1)continue;const int*A=a,*B=b;if(y0>y1){A=b;B=a;y0=A[1];y1=B[1];}
    int s=imax((y0+7)>>4,clT),e=imin((y1+7)>>4,clB);if(s>=e)continue;
    i64 st=((i64)(B[0]-A[0])<<16)/(y1-y0),x=((i64)A[0]<<16)+st*(s*16+8-y0);
    for(int y=s;y<e;y++,x+=st*16)if(pc[y]<96){i64 v=x>>20;px_[y][pc[y]++]=v<-1?-1:v>SW?SW:(short)v;any=1;}}
  if(!any)return;
  for(int y=clT;y<clB;y++){int k=pc[y];short*q=px_[y];for(int i=1;i<k;i++){short v=q[i];int j=i-1;while(j>=0&&q[j]>v){q[j+1]=q[j];j--;}q[j+1]=v;}
    for(int i=0;i+1<k;i+=2)hl(q[i]+1,q[i+1]+1,y,c);}}
static int gi(u8 c){return c>=160?c-160+96:c==128?95:c>=32&&c<127?c-32:'?'-32;}
static int lang;
static const char*_(const char*s){if(lang)for(int i=0;i<NTR;i++){const char*a=TR[i][0],*b=s;while(*a&&*a==*b){a++;b++;}if(*a==*b)return TR[i][lang];}return s;}
/* un carattere: *g glifo, *cw celle; estesi = 1,hi,lo */
static const char*chr_(const Font*f,const char*s,const u8**g,int*cw){u8 c=(u8)*s;if(c==1){if(!s[1]||!s[2]){*cw=0;return s+slen(s);}int i=((u8)s[1]-33)*200+(u8)s[2]-33;if(i<0||i>=NX)i=0;*cw=1+XW[i];*g=f->x+f->o[i];return s+3;}*cw=1;*g=f->d+gi(c)*((f->w+1)/2)*f->h;return s+1;}
static int cells(const char*s){int n=0,w;const u8*g;while(*s){s=chr_(&FS,s,&g,&w);n+=w;}return n;}
static int texts(const Font*f,int x,int y,const char*s,u16 c,int sp){const u8*g;int cw;
  while(*s){int sc=*s==' ';s=chr_(f,s,&g,&cw);int W=f->w*cw,bw=W/2;if(x>=SW)break;if(!sc&&cw&&x+W>0)for(int j=0;j<f->h;j++){int yy=y+j;if(yy<clT||yy>=clB)continue;u16*p=fb+yy*SW+x;
      for(int i=0;i<W;i++){int v=i&1?g[j*bw+i/2]&15:g[j*bw+i/2]>>4;if(v&&x+i>=0&&x+i<SW)p[i]=mix(p[i],c,v*32/15);}}x+=W+sp*cw;}
  return x;}
static int text(const Font*f,int x,int y,const char*s,u16 c){return texts(f,x,y,s,c,0);}
static int tw(const Font*f,const char*s){return cells(s)*f->w;}
#ifndef WARNW
#define WARNW(s,w)
#endif
static void textc(const Font*f,int x,int w,int y,const char*s,u16 c){if(f==&FL&&tw(f,s)>w-4){f=&FM;y+=3;}if(f==&FM&&tw(f,s)>w-4){f=&FS;y+=2;}if(tw(f,s)>w)WARNW(s,w);text(f,x+(w-tw(f,s))/2,y,s,c);}
static void textr(const Font*f,int x,int y,const char*s,u16 c){text(f,x-tw(f,s),y,s,c);}
static void textn(const Font*f,int x,int y,int w,const char*s,u16 c){int n=w/f->w,k=0,cw;const u8*g;if(cells(s)<=n){text(f,x,y,s,c);return;}char b[200];const char*p=s;while(*p){const char*q=chr_(f,p,&g,&cw);if(k+cw>n-2||q-s>190)break;k+=cw;p=q;}mcpy(b,s,(u32)(p-s));b[p-s]='.';b[p-s+1]='.';b[p-s+2]=0;text(f,x,y,b,c);}
static void texth(const Font*f,int x,int y,const char*s,u16 c){text(f,x-1,y,s,BG);text(f,x+1,y,s,BG);text(f,x,y-1,s,BG);text(f,x,y+1,s,BG);text(f,x,y,s,c);}
/* linee per icone: coordinate in pixel */
static void ln(int x0,int y0,int x1,int y1,int r,u16 c){seg(x0*16+8,y0*16+8,x1*16+8,y1*16+8,r,c);}

/* ---------------------------------------------------------------- dati */
static int hT=-1,hG=-1,hN=-1,hS=-1,hA=-1;
typedef struct{u32 key,off,len;}TI; typedef struct{u32 key,base,off,len;}CI;
static TI*tix[4];static u32 tn[4];static CI*cix;static u32 cn_,Nn,Mm,cbody;
static u32 oN,oM;static u32*ofst,*ofull;static int*oxy;static u8*ounp;
typedef struct{u32 to,unp;u16 len,tm,tl;u8 fl,n;u32 first,last;}OE;static OE*oe;
typedef struct{int x,y;u8 r;char n[23];}PL;static PL*plc;static u32 npl;
typedef struct{int x,y;u32 r;}PO;static PO*poi;static u32 npoi;
static u32 sRec,sKey;static int latT[4201];static char mDate[16],mReg[32];static int mX,mY,haveMap;
typedef struct{u16 x,y;u32 e,ov;}GN; typedef struct{u32 to,nm,g;u16 len,tm,tl;u8 ng,fl,ms,f2;u16 rs;}GE; /* fl: classe 0-7, 8 rampa, 16 rotonda, 32 pedaggio, 64 ZTL, 128 solo residenti */
typedef struct{u32 via,from,st,n;}TA;static TA*ta;static u32*tto;static u32 nta;static u8 tbl[131072]; /* divieti di svolta */
typedef struct{int x,y;u8 ty,an,v,r;}SG;static SG*sg;static u32 nsg;static int tollMode,endKm;static u8*stx; /* CARTELLI.BIN: maschera, poi 7 immagini 32x32 (RGB565, alfa) */
typedef struct{u32 key;int kind;u32 use,len;u8*d;u32 ty[15];}Slot; /* kind 0..3 riquadri, 4 celle */
#define NS 400
static Slot sl[NS];static u32 useC,cacheB;
#define CACHE_MAX 7000000u
static Slot*getb(int kind,u32 key,u32 off,u32 len,int h){Slot*fr=0,*old=0;
  for(int i=0;i<NS;i++){if(!sl[i].d){if(!fr)fr=sl+i;continue;}if(sl[i].key==key&&sl[i].kind==kind){sl[i].use=++useC;return sl+i;}if(!old||sl[i].use<old->use)old=sl+i;}
  while(cacheB+len>CACHE_MAX||!fr){old=0;for(int i=0;i<NS;i++)if(sl[i].d&&(!old||sl[i].use<old->use))old=sl+i;if(!old)break;cacheB-=old->len;p_free(old->d);old->d=0;fr=old;}
  if(!fr)return 0;u8*d=p_alloc(len+4);if(!d)return 0;if(p_read(h,off,d,len)!=(int)len){p_free(d);return 0;}
  fr->d=d;fr->key=key;fr->kind=kind;fr->len=len;fr->use=++useC;cacheB+=len;
  if(kind<4){u32 n=*(u32*)d,o=4;int t=0;for(u32 i=0;i<n;i++){while(t<=d[o]&&t<15)fr->ty[t++]=o;o+=8+4*(u32)*(u16*)(d+o+2);}while(t<15)fr->ty[t++]=o;}
  return fr;}
static Slot*tile(int lv,int tx,int ty){u32 k=(u32)tx<<16|(u32)ty;int a=0,b=(int)tn[lv]-1;while(a<=b){int m=(a+b)/2;TI*t=tix[lv]+m;if(t->key==k)return getb(lv,k,t->off,t->len,hT);if(t->key<k)a=m+1;else b=m-1;}return 0;}
static Slot*cellAt(int i){return getb(4,i,cbody+cix[i].off,cix[i].len,hG);}
static int cellKey(int cx,int cy){u32 k=(u32)cx<<16|(u32)cy;int a=0,b=(int)cn_-1;while(a<=b){int m=(a+b)/2;if(cix[m].key==k)return m;if(cix[m].key<k)a=m+1;else b=m-1;}return -1;}
static int cellOf(u32 id){int a=0,b=(int)cn_-1;while(a<b){int m=(a+b+1)/2;if(cix[m].base<=id)a=m;else b=m-1;}return a;}
typedef struct{int ci;u32 nn,ne;GN*n;GE*e;short*g;int ox,oy;}Cell;
static int cell(int i,Cell*c){Slot*s;if(i<0||!(s=cellAt(i)))return 0;u32*h=(u32*)s->d;c->ci=i;c->nn=h[0];c->ne=h[1];c->n=(GN*)(h+3);c->e=(GE*)(c->n+c->nn);c->g=(short*)(c->e+c->ne);
  c->ox=(int)(cix[i].key>>16)<<15;c->oy=(int)(cix[i].key&0xFFFF)<<15;return 1;}
static u32 eEnd(Cell*c,u32 k){return k+1<c->nn?c->n[k+1].e:c->ne;}
static struct{u32 o;char s[62];}nc[48];static void nameOf(u32 off,char*b,int n){b[0]=0;if(!off)return;static int nx;
  for(int i=0;i<48;i++)if(nc[i].o==off){scpy(b,nc[i].s,n);return;}
  int k=nx++%48;mset(nc[k].s,0,62);p_read(hN,off,nc[k].s,61);nc[k].o=off;scpy(b,nc[k].s,n);}
/* metri per unita' in Q16 */
static int mpuQ=7000;
static void setMpu(int y){int a=0,b=4199;while(a<b){int m=(a+b+1)/2;if(latT[m]>=y)a=m;else b=m-1;}int d=latT[a]-latT[a+1];if(d>0)mpuQ=(int)((i64)1111950*65536/1000/d);}
static int u2m(int u){return (int)((i64)u*mpuQ>>16);} static int m2u(int m){return (int)(((i64)m<<16)/mpuQ);}
static int dist(int x0,int y0,int x1,int y1){i64 a=x1-x0,b=y1-y0;return (int)isq((u64)(a*a+b*b));}
static void ll2u(int latE6,int lonE6,int*x,int*y){*x=(int)(((i64)lonE6+180000000)*268435456/360000000);int q=latE6-30000000;if(q<0)q=0;int i=q/10000,f=q%10000;if(i>4199){i=4199;f=0;}*y=latT[i]+(int)((i64)(latT[i+1]-latT[i])*f/10000);}

/* ---------------------------------------------------------------- zone */
/* ZONE.BIN: le zone sulla scheda, dove si trovano, i passaggi fra una e l'altra e i tempi per arrivarci. Una sola zona e' in memoria */
typedef struct{char id[24],nm[32];int cx,cy,cw,ch,tx,ty,tw,th;u16 nO,nI;u32 cov,rep,S,E,X,rs[4];}ZR;
typedef struct{int x,y;u16 hd;u8 a,b;u16 back,oi,ii,rs;u32 f;u16 e,r2;}GT;
#define ZMAX 16
#define GMAX 1200
static ZR*zr;static GT*gt;static int nz,ng,curZn,hZ=-1,zLd;
static int zfile(int z,const char*n){char b[48];if(!nz)return p_open(n);ps(ps(ps(ps(b,"Z\\"),zr[z].id),"\\"),n);return p_open(b);}
static int zopen(const char*n){return zfile(curZn,n);}
static void loadZones(void){u32 h[4];nz=ng=0;curZn=0;if((hZ=p_open("ZONE.BIN"))<0)return;if(p_read(hZ,0,h,16)!=16||h[0]!=0x315A5243u||!h[1]||h[1]>ZMAX||h[2]>GMAX){p_close(hZ);hZ=-1;return;}
  u32 a=h[1]*sizeof(ZR),b=h[2]*sizeof(GT);zr=p_alloc(a);gt=p_alloc(b+4);if(!zr||!gt||p_read(hZ,16,zr,a)!=(int)a||(b&&p_read(hZ,16+a,gt,b)!=(int)b)){p_close(hZ);hZ=-1;return;}nz=h[1];ng=h[2];}
/* quante strade ha la zona z intorno al punto (0-255) */
static int cover(int z,int x,int y){ZR*q=zr+z;int a=(x>>14)-q->cx,b=(y>>14)-q->cy;u8 v=0;if(a<0||b<0||a>=q->cw||b>=q->ch)return 0;p_read(hZ,q->cov+b*q->cw+a,&v,1);return v;}
/* zona giusta per il punto; si resta su cur finche' copre almeno la meta' dell'altra */
static int zoneBest(int x,int y,int cur){if(nz<2)return curZn;int bz=cur,bv=cover(cur,x,y)*2;for(int z=0;z<nz;z++)if(z!=cur){int v=cover(z,x,y);if(v>bv){bv=v;bz=z;}}return bz;}

/* caricamento con avanzamento */
void ui_splash(int pct,const char*msg);
static void*rd(int h,u32 off,u32 n,int p0,int p1,const char*m){u8*d=p_alloc(n+8);if(!d)return 0;for(u32 o=0;o<n;){u32 k=n-o>131072?131072:n-o;if(p_read(h,off+o,d+o,k)!=(int)k){p_free(d);return 0;}o+=k;ui_splash(p0+(int)((i64)(p1-p0)*o/n),m);}return d;}
static int load(void){u32 h[10];int f;haveMap=0;
  ui_splash(3,"apro la mappa");if((f=zopen("META.BIN"))<0)return 0;struct{u32 mg,v;char d[16],r[32];int x,y,l,n,mode,ek;}mt;
  if(p_read(f,0,&mt,80)!=80||mt.mg!=0x31585243u||mt.v!=2||mt.n!=4201){p_close(f);return 0;}p_read(f,80,latT,sizeof latT);p_close(f);
  mcpy(mDate,mt.d,16);mcpy(mReg,mt.r,32);mDate[15]=mReg[31]=0;mX=mt.x;mY=mt.y;setMpu(mY);tollMode=mt.mode;endKm=mt.ek;
  if((hT=zopen("TILES.BIN"))<0||(hG=zopen("GRAPH.BIN"))<0||(hN=zopen("NAMES.BIN"))<0||(hS=zopen("SEARCH.BIN"))<0)return 0;
  p_read(hT,0,h,40);for(int i=0;i<4;i++){tn[i]=h[2+2*i];if(!tn[i])continue;if(!(tix[i]=rd(hT,h[3+2*i],tn[i]*12,6+i*4,10+i*4,"riquadri della mappa")))return 0;}
  p_read(hG,0,h,16);if(h[0]!=0x33475243u)return 0;cn_=h[1];Nn=h[2];Mm=h[3];cbody=16+cn_*16;if(!(cix=rd(hG,16,cn_*16,24,34,"strade locali")))return 0;
  if((f=zopen("MAIN.BIN"))<0)return 0;p_read(f,0,h,16);if(h[0]!=0x324D5243u)return 0;oN=h[1];oM=h[2];u32 a=(oN+1)*4,b=oN*4,c=oN*8,d=oM*24,o=16;
  if(!(ofst=rd(f,o,a,34,40,"rete stradale principale"))||!(ofull=rd(f,o+=a,b,40,44,"rete stradale principale"))||!(oxy=rd(f,o+=b,c,44,52,"rete stradale principale"))||!(oe=rd(f,o+=c,d,52,74,"svincoli e pedaggi"))||!(ounp=rd(f,o+=d,h[3],74,80,"svincoli e pedaggi")))return 0;p_close(f);
  if((f=zopen("PLACES.BIN"))<0)return 0;p_read(f,0,h,8);npl=h[1];plc=npl?rd(f,8,npl*32,80,88,"citt\xE0 e paesi"):0;p_close(f);if(npl&&!plc)return 0;
  if((f=zopen("POI.BIN"))>=0){p_read(f,0,h,8);npoi=h[1];poi=npoi?rd(f,8,npoi*12,88,95,"punti di interesse"):0;if(!poi)npoi=0;p_close(f);}
  nta=0;if((f=zopen("TURN.BIN"))>=0){p_read(f,0,h,12);u32 k=h[1],q=h[2];if(k){ta=rd(f,12,k*16,95,96,"divieti di svolta");tto=ta?rd(f,12+k*16,q*4,95,96,"divieti di svolta"):0;if(ta&&tto)nta=k;}p_close(f);for(u32 i=0;i<nta;i++){u32 b=(ta[i].via*2654435761u)>>12;tbl[b>>3]|=1<<(b&7);}}
  nsg=0;if((f=zopen("SIGNS.BIN"))>=0){p_read(f,0,h,8);if(h[1]&&(sg=rd(f,8,h[1]*12,96,97,"cartelli stradali")))nsg=h[1];p_close(f);}
  if(!stx&&(f=p_open("CARTELLI.BIN"))>=0){p_read(f,0,h,8);if(h[0]==0x31585443u){stx=p_alloc(8+7*3072);if(stx&&p_read(f,0,stx,8+7*3072)!=8+7*3072){p_free(stx);stx=0;}}p_close(f);}
  hA=zopen("ADDR.BIN");p_read(hS,0,h,12);sRec=h[1];sKey=h[2];haveMap=1;return 1;}
static void fr_(void*pp){void**p=pp;if(*p)p_free(*p);*p=0;}
static u8 topc[1024][9];static int xZ=-1,xS=-1,xA=-1;static u32 blkO=~0u; /* ricerca nelle altre zone */
static void xClose(void){if(xS>=0)p_close(xS);if(xA>=0)p_close(xA);xS=xA=xZ=-1;}
static void unload(void){haveMap=0;for(int i=0;i<4;i++){fr_(tix+i);tn[i]=0;}fr_(&cix);cn_=0;fr_(&ofst);fr_(&ofull);fr_(&oxy);fr_(&oe);fr_(&ounp);fr_(&plc);npl=0;fr_(&poi);npoi=0;fr_(&ta);fr_(&tto);nta=0;fr_(&sg);nsg=0;
  for(int i=0;i<NS;i++)if(sl[i].d){p_free(sl[i].d);sl[i].d=0;}cacheB=0;mset(tbl,0,sizeof tbl);mset(topc,0,sizeof topc);mset(nc,0,sizeof nc);blkO=~0u;xClose();
  int*h[5]={&hT,&hG,&hN,&hS,&hA};for(int i=0;i<5;i++){if(*h[i]>=0)p_close(*h[i]);*h[i]=-1;}}
/* cambia la zona in memoria; se non riesce rimette quella di prima */
static int zoneGo(int z){if(z==curZn&&haveMap)return 1;int o=curZn;zLd=z+1;unload();curZn=z;int ok=load();if(!ok){unload();curZn=o;load();}zLd=0;return ok;}

/* ---------------------------------------------------------------- mappa */
static const int UPP[]={5,8,12,18,27,40,64,100,160,260,420,700,1150,1900,3200,5400,9000};
#define NZ 17
static int vx,vy,vz=4,vrot,vox=160,voy=120,VC,VS,VK; /* rot: direzione che punta in alto */
static void view(int x,int y,int z,int rot,int ox,int oy){vx=x;vy=y;vz=z;vrot=rot;vox=ox;voy=oy;VC=SIN[(rot+256)&1023];VS=SIN[rot&1023];VK=1048576/UPP[z];}
static void prj(int x,int y,int*o){i64 dx=x-vx,dy=y-vy;o[0]=vox*16+(int)((((dx*VC+dy*VS)>>14)*VK)>>16);o[1]=voy*16+(int)((((dy*VC-dx*VS)>>14)*VK)>>16);}
static void inv(int sx,int sy,int*x,int*y){i64 a=(i64)(sx-vox)*UPP[vz],b=(i64)(sy-voy)*UPP[vz];*x=vx+(int)((a*VC-b*VS)>>14);*y=vy+(int)((b*VC+a*VS)>>14);}
static const u16 RC[7]={G_(168),G_(136),G_(112),G_(92),G_(76),G_(60),G_(44)};
static const u8 RM[7]={17,14,11,10,9,7,4};
static int pbuf[2*4096];
static struct{short x,y,w;u32 nm;}lab[40];static int nlab;
static int labFree(int x,int y,int w){for(int i=0;i<nlab;i++)if(x<lab[i].x+lab[i].w+6&&lab[i].x<x+w+6&&iabs(y-lab[i].y)<13)return 0;if(nlab<40){lab[nlab].x=x;lab[nlab].y=y;lab[nlab].w=w;lab[nlab].nm=0;nlab++;}return 1;}
static int mapKeep; /* aggiunge al disegno gia' fatto (programma per PC, piu' zone insieme) */
static void map_draw(int labels){
  if(!mapKeep)for(int i=clT*SW;i<clB*SW;i++)fb[i]=BG; if(!haveMap)return;
  int U=UPP[vz],lv=U<=48?0:U<=260?1:U<=1200?2:3,sz=lv==0?14:lv==1?16:lv==2?18:21,sh=lv==0?0:lv==1?2:lv==2?4:7;
  int mx=1<<30,my=1<<30,Mx=0,My=0;for(int i=0;i<4;i++){int x,y;inv(i&1?SW:0,i&2?clB:clT,&x,&y);mx=imin(mx,x);my=imin(my,y);Mx=imax(Mx,x);My=imax(My,y);}
  Slot*ts[36];int ox[36],oy[36],nt=0;
  for(int tx=mx>>sz;tx<=Mx>>sz;tx++)for(int ty=my>>sz;ty<=My>>sz;ty++)if(nt<36&&(ts[nt]=tile(lv,tx,ty))){ox[nt]=tx<<sz;oy[nt]=ty<<sz;nt++;}
  static const u16 PC[3]={G_(20),C565(12,24,16),C565(18,28,40)};
  for(int ty=0;ty<3;ty++)for(int i=0;i<nt;i++){u8*d=ts[i]->d;for(u32 o=ts[i]->ty[ty];o<ts[i]->ty[ty+1];){int n=*(u16*)(d+o+2);short*q=(short*)(d+o+8);o+=8+4*n;int st=n>4096?(n+4095)/4096:1,k=0;
      for(int j=0;j<n;j+=st,k++)prj(ox[i]+((int)q[2*j]<<sh),oy[i]+((int)q[2*j+1]<<sh),pbuf+2*k);poly(pbuf,k,PC[ty]);}}
  if(!mapKeep)nlab=0;
  for(int pass=0;pass<2;pass++)for(int ty=3;ty<14;ty++){
    if(ty<7&&pass)continue;if(ty<7&&ty==5)continue;int cl=ty>=7?imin(6,13-ty):6,w,cc;
    if(ty==3){w=12;cc=PC[2];}else if(ty==4){w=8;cc=G_(52);}else if(ty==6){w=6;cc=G_(36);}
    else{int base=RM[cl]*16*65536/((int)((i64)U*mpuQ)>>0?(int)((i64)U*mpuQ):1);static const u8 mn[4][7]={{36,32,28,24,18,12,8},{30,26,22,18,12,8,8},{26,22,18,12,8,8,8},{20,16,10,8,8,8,8}};w=imax(base,mn[lv][cl])/2;cc=RC[cl];}
    if(ty>=7&&!pass&&w<14)continue;
    for(int i=0;i<nt;i++){u8*d=ts[i]->d;for(u32 o=ts[i]->ty[ty];o<ts[i]->ty[ty+1];){int n=*(u16*)(d+o+2),r=w;short*q=(short*)(d+o+8);if(d[o+1]&16)r=r*2/3;o+=8+4*n;
        int a[2],b[2];prj(ox[i]+((int)q[0]<<sh),oy[i]+((int)q[1]<<sh),a);
        for(int j=1;j<n;j++){prj(ox[i]+((int)q[2*j]<<sh),oy[i]+((int)q[2*j+1]<<sh),b);if(j<n-1&&iabs(a[0]-b[0])+iabs(a[1]-b[1])<20)continue;seg(a[0],a[1],b[0],b[1],pass||ty<7?r:r+18,pass||ty<7?(u16)cc:BG);a[0]=b[0];a[1]=b[1];}}}}
  if(!labels)return;
  /* localita' */
  int mr=U<=12?6:U<=40?4:U<=100?3:U<=260?2:U<=1150?1:0,cnt=0;
  for(u32 i=0;i<npl&&plc[i].r<=mr&&cnt<14;i++){PL*p=plc+i;if(p->x<mx||p->x>Mx||p->y<my||p->y>My)continue;int a[2];prj(p->x,p->y,a);const Font*f=p->r<=1?&FM:&FS;int w=tw(f,p->n),x=a[0]/16-w/2,y=a[1]/16-f->h/2;
    if(y<clT||y+f->h>clB||x<0||x+w>SW||!labFree(x,y,w))continue;texth(f,x,y,p->n,p->r<=2?TXT:MUT);cnt++;}
  if(U<=170)for(int ty=13;ty>=(U<=12?8:U<=27?10:11);ty--)for(int i=0;i<nt&&nlab<22;i++){u8*d=ts[i]->d;for(u32 o=ts[i]->ty[ty];o<ts[i]->ty[ty+1]&&nlab<22;){int n=*(u16*)(d+o+2);u32 nm=*(u32*)(d+o+4);short*q=(short*)(d+o+8);u8 lk=d[o+1];o+=8+4*n;if(!nm||lk)continue;
      int k=n/2,a[2],b[2];prj(ox[i]+q[2*k]*(1<<sh),oy[i]+q[2*k+1]*(1<<sh),a);prj(ox[i]+q[2*k-2]*(1<<sh),oy[i]+q[2*k-1]*(1<<sh),b);int x=(a[0]+b[0])/32,y=(a[1]+b[1])/32-6;
      if(x<4||x>SW-4||y<clT+2||y>clB-14)continue;if(lv==0&&iabs(a[0]-b[0])+iabs(a[1]-b[1])<300)continue;
      int dup=0;for(int j=0;j<nlab;j++)if(lab[j].nm==nm)dup=1;if(dup)continue;char s[62];nameOf(nm,s,lv?8:24);int w=tw(&FS,s);x-=w/2;if(x<2||x+w>SW-2||!labFree(x,y,w))continue;lab[nlab-1].nm=nm;
      if(lv){rect(x-3,y,w+6,12,PANEL2);text(&FS,x,y,s,TXT);}else texth(&FS,x,y,s,MUT);}}
}

/* ---------------------------------------------------------------- strada piu' vicina */
typedef struct{int ci;u32 k,e;int off;int px,py;int seg;int done;u32 from,to;int len;}Snap; /* done: metri dall'inizio arco */
static int nearest(int x,int y,int maxu,int head,Snap*s){int bd=maxu;s->ci=-1;
  for(int cx=(x-maxu>>15);cx<=(x+maxu)>>15;cx++)for(int cy=(y-maxu)>>15;cy<=(y+maxu)>>15;cy++){Cell c;if(!cell(cellKey(cx,cy),&c))continue;
    for(u32 k=0;k<c.nn;k++){int nx=c.ox+c.n[k].x,ny=c.oy+c.n[k].y;if(iabs(nx-x)>maxu+30000||iabs(ny-y)>maxu+30000)continue;
      for(u32 e=c.n[k].e,z=eEnd(&c,k);e<z;e++){GE*E=c.e+e;int L=E->len;if(dist(nx,ny,x,y)-m2u(L)>bd)continue;
        short*g=c.g+2*E->g;int ax=nx,ay=ny,acc=0;
        for(int j=0;j<E->ng;j++){int bx=ax+g[2*j],by=ay+g[2*j+1];i64 dx=bx-ax,dy=by-ay,l2=dx*dx+dy*dy,t=(i64)(x-ax)*dx+(i64)(y-ay)*dy;int ln_=(int)isq((u64)l2);int qx,qy,al;
          if(t<=0||!l2){qx=ax;qy=ay;al=0;}else if(t>=l2){qx=bx;qy=by;al=ln_;}else{int f=(int)((t<<12)/l2);qx=ax+(int)(dx*f>>12);qy=ay+(int)(dy*f>>12);al=(int)((i64)ln_*f>>12);}
          int d=dist(qx,qy,x,y);
          if(head>=0&&l2){int h=iabs(adiff(atn2((int)dy,(int)dx),head));if(h>150)d+=m2u(60);}
          if(d<bd){bd=d;s->ci=c.ci;s->k=k;s->e=e;s->px=qx;s->py=qy;s->off=d;s->seg=j;s->done=imin(L,u2m(acc+al));s->from=cix[c.ci].base+k;s->to=E->to;s->len=L;}
          acc+=ln_;ax=bx;ay=by;}}}}
  return s->ci>=0;}

/* ---------------------------------------------------------------- percorsi */
/* t: decimi di secondo, 8 bit alti = limite km/h */
#define RT(p) ((p).t&0xFFFFFF)
#define RL(p) ((p).t>>24)
typedef struct{int x,y;u32 d,t;}RP; typedef struct{u32 d,pt,nm;u8 ty,ex;}MV;
enum{M_START,M_L,M_R,M_SL,M_SR,M_HL,M_HR,M_U,M_RB,M_EXR,M_EXL,M_KR,M_KL,M_MRG,M_END};
#define RPM 60000
#define MVM 500
typedef struct{RP*p;int n;MV m[MVM];int nm;u32 len,tm,toll;int ok;char lab[14];int mwy,ztl,gz;u32 xt,xl,xc;}Route; /* gz: passaggio verso un'altra zona o -1; xt xl xc: tempo, metri e pedaggio che restano dopo */
static Route R_[3];static int nR,selR;
#define LB (1<<18)
#define HB (1<<19)
typedef struct{u32 key,g,par,ov,via;u32 st;}Lab;static Lab*lb;static u32*hsh;static struct Hp{u32 f,l;}*hp;static u32 nl,nh;
static int tMwy,tZtl; /* scelte fatte sul PC per il percorso in corso: evita autostrade, passa anche nelle ZTL */
static int cfgToll,cfgMwy; /* evita pedaggi / autostrade */
void ui_routing(u32 n);
static int rtInit(void){if(!lb)lb=p_alloc(LB*sizeof(Lab));if(!hsh)hsh=p_alloc(HB*4);if(!hp)hp=p_alloc(HB*8);for(int i=0;i<3;i++)if(!R_[i].p)R_[i].p=p_alloc(RPM*sizeof(RP));return lb&&hsh&&hp&&R_[0].p&&R_[1].p&&R_[2].p;}
static void hpush(u32 f,u32 l){if(nh>=HB)return;u32 i=nh++;while(i&&hp[(i-1)/2].f>f){hp[i]=hp[(i-1)/2];i=(i-1)/2;}hp[i].f=f;hp[i].l=l;}
static u32 hpop(void){u32 r=hp[0].l;struct Hp v=hp[--nh];u32 i=0;for(;;){u32 c=2*i+1;if(c>=nh)break;if(c+1<nh&&hp[c+1].f<hp[c].f)c++;if(hp[c].f>=v.f)break;hp[i]=hp[c];i=c;}hp[i]=v;return r;}
static int DX,DY,prof,noT,noM;
static u32 heur(int x,int y){int m=u2m(dist(x,y,DX,DY));return (u32)((i64)m*(prof==2?703:313)/1000);}
static int full; /* tabella piena */
static void relax(u32 key,u32 g,u32 par,u32 ov,u32 via,int x,int y){u32 h=(key*2654435761u)>>13;while(hsh[h]){Lab*l=lb+hsh[h]-1;if(l->key==key){if(l->st||l->g<=g)return;l->g=g;l->par=par;l->via=via;if(ov!=~0u)l->ov=ov;hpush(g+heur(x,y),hsh[h]-1);return;}h=(h+1)&(HB-1);}
  if(nl>=LB){full=1;return;}Lab*l=lb+nl;l->key=key;l->g=g;l->par=par;l->ov=ov;l->via=via;l->st=0;hsh[h]=++nl;hpush(g+heur(x,y),nl-1);}
static int cfgZtl=1;
static u32 ecost(int tm,int len,int tl,int fl){u32 c=tm+(prof==2?len*39/100+tl*3:0);if(fl&192){if((fl&64)&&cfgZtl&&!tZtl)c=c*12+600;else if(fl&128)c=c*6+300;}return c;}
static int banned(int fl){return (noT&&(fl&32))||(noM&&(fl&7)==0);}
#define GOAL 0xFFFFFFF0u
#define TK 0xC0000000u
/* arrivo a un nodo con divieti: chiave propria per (nodo, provenienza), cosi' le alternative restano */
static u32 akey(u32 to,u32 from){u32 b=(to*2654435761u)>>12;if(!(tbl[b>>3]>>(b&7)&1))return to;int a=0,z=(int)nta-1;while(a<=z){int m=(a+z)/2;TA*t=ta+m;if(t->via==to&&t->from==from)return TK|(u32)m;if(t->via<to||(t->via==to&&t->from<from))a=m+1;else z=m-1;}return to;}
static u32 nodeK(u32 k){return k>=TK&&k<GOAL?ta[k&~TK].via:k;}
static int noTurn(u32 k,u32 to){if(k<TK||k>=GOAL)return 0;TA*t=ta+(k&~TK);for(u32 i=0;i<t->n;i++)if(tto[t->st+i]==to)return 1;return 0;}
static int revEdge(Snap*s,Cell*cv,u32*kv,u32*ev){ /* arco opposto a s */
  int ci=cellOf(s->to);if(!cell(ci,cv))return 0;*kv=s->to-cix[ci].base;for(u32 e=cv->n[*kv].e,z=eEnd(cv,*kv);e<z;e++)if(cv->e[e].to==s->from&&iabs((int)cv->e[e].len-s->len)<3){*ev=e;return 1;}return 0;}
static void nxy(u32 id,int*x,int*y){Cell c;int ci=cellOf(id);if(cell(ci,&c)){u32 k=id-cix[ci].base;*x=c.ox+c.n[k].x;*y=c.oy+c.n[k].y;}else{*x=DX;*y=DY;}}
/* ricostruzione */
static int curMs,curZ,lastTl,lastLen;static u32 lastEnd;static u32 tEnd;static Route*cr;static int prvA;static u32 prvN,prvNm,prvFrom;static int prvFl,rbM,rbX,mvOpt;
static void addp(int x,int y,u32 tds){RP*p=cr->p;int n=cr->n;if(n&&p[n-1].x==x&&p[n-1].y==y)return;if(n>=RPM){return;}u32 d=n?p[n-1].d:0;if(n)d+=u2m(dist(p[n-1].x,p[n-1].y,x,y)*16);p[n].x=x;p[n].y=y;p[n].d=d;p[n].t=tds|(u32)curMs<<24;cr->n++;}
static void addm(int ty,u32 nm,int ex){if(cr->nm>=MVM-1)return;MV*m=cr->m+cr->nm++;m->ty=ty;m->nm=nm;m->ex=ex;m->pt=cr->n?cr->n-1:0;m->d=cr->n?cr->p[cr->n-1].d:0;}
static int geoAng(Cell*c,u32 k,GE*E,int s0,int e0){(void)c;(void)k;short*g=c->g+2*E->g;int x=0,y=0;for(int j=s0;j<e0;j++){x+=g[2*j];y+=g[2*j+1];if(iabs(x)+iabs(y)>140)break;}return atn2(y,x);}
static void emit(Cell*c,u32 k,u32 e,int fromSeg,int sx,int sy,int toSeg,int ex,int ey,int part){ /* aggiunge un arco; part: metri usati */
  GE*E=c->e+e;short*g=c->g+2*E->g;int x=c->ox+c->n[k].x,y=c->oy+c->n[k].y;int fl=E->fl;u32 id=cix[c->ci].base+k;
  int ao=geoAng(c,k,E,fromSeg,E->ng);u32 t0=cr->tm;int len=part>=0?part:E->len;if(E->ms)curMs=E->ms;else curMs=0;if(cr->n)cr->p[cr->n-1].t=RT(cr->p[cr->n-1])|(u32)curMs<<24;
  if(prvN!=~0u){ /* manovra al nodo */
    int opts=0,alt=0,side=0;int a=adiff(ao,prvA);
    for(u32 q=c->n[k].e,z=eEnd(c,k);q<z;q++){GE*Q=c->e+q;if(Q->to==prvFrom)continue;if((Q->fl&7)==6&&(fl&7)<6)continue;opts++;if(q!=e){int b=adiff(geoAng(c,k,Q,0,Q->ng),prvA);if(iabs(b)<130&&(Q->fl&7)<=(fl&7)+1){alt=1;side=b;}}}
    int rb=fl&16,prb=prvFl&16;
    if(rb&&!prb){rbM=cr->nm;rbX=0;addm(M_RB,E->nm,1);}
    else if(rb&&prb){if(opts>1)rbX++;}
    else if(!rb&&prb&&rbM>=0){cr->m[rbM].ex=rbX+1;cr->m[rbM].nm=E->nm;rbM=-1;}
    else if(opts>1||iabs(a)>400){int A=iabs(a),lk=fl&8,plk=prvFl&8;
      if(lk&&!plk&&(prvFl&7)<=1)addm(side<a?M_EXR:M_EXL,E->nm,0);
      else if(plk&&!lk&&(fl&7)<=1&&A<100)addm(M_MRG,E->nm,0);
      else if(A>=455)addm(M_U,E->nm,0);
      else if(A>=355)addm(a>0?M_HR:M_HL,E->nm,0);
      else if(A>=128)addm(a>0?M_R:M_L,E->nm,0);
      else if(A>=70&&(E->nm!=prvNm||alt))addm(a>0?M_SR:M_SL,E->nm,0);
      else if(alt&&((prvFl&7)<=1||plk)&&(lk||E->nm!=prvNm))addm(side<a?M_KR:M_KL,E->nm,0);}
  }else addm(M_START,E->nm,0);
  int tds=(int)((i64)E->tm*len/(E->len?E->len:1));
  if(fromSeg||part>=0)addp(sx,sy,t0);else addp(x,y,t0);
  int tot=1,ac=0;for(int j=fromSeg;j<E->ng;j++)tot+=iabs(g[2*j])+iabs(g[2*j+1]);
  for(int j=0;j<E->ng;j++){x+=g[2*j];y+=g[2*j+1];if(j<fromSeg)continue;if(toSeg>=0&&j>=toSeg)break;ac+=iabs(g[2*j])+iabs(g[2*j+1]);addp(x,y,t0+(u32)((i64)tds*ac/tot));}
  if(toSeg>=0)addp(ex,ey,t0+tds);
  cr->tm+=tds;cr->len+=len;cr->toll+=(u32)((i64)E->tl*len/(E->len?E->len:1));if((fl&7)==0)cr->mwy+=len;if((fl&64)&&!curZ)cr->ztl=1;curZ=fl&64;
  /* ingresso e uscita: i km convenzionali tra casello e autostrada */
  if(endKm){int was=prvN!=~0u&&(prvFl&32),is=fl&32;if(is&&!was){if(tEnd&&cr->len-tEnd<3000)cr->toll-=lastEnd;else cr->toll+=(u32)((i64)E->tl*endKm/(E->len?E->len:1));}else if(was&&!is){cr->toll+=lastEnd=(u32)((i64)lastTl*endKm/(lastLen?lastLen:1));tEnd=cr->len;}}
  if((fl&32)&&E->len>400){lastTl=E->tl;lastLen=E->len;}
  int s0=E->ng>1?E->ng-1:0;{int xx=0,yy=0;for(int j=E->ng-1;j>=0;j--){xx+=g[2*j];yy+=g[2*j+1];if(iabs(xx)+iabs(yy)>140)break;}prvA=atn2(yy,xx);}(void)s0;
  prvFrom=id;prvN=E->to;prvNm=E->nm;prvFl=fl;}
static u32 pth[20000];
static int route1(Route*r,Snap*S,Snap*D,int pr,int nt,int nm,int Rm){
  prof=pr;noT=nt;noM=nm;DX=D->px;DY=D->py;full=0;nl=nh=0;mset(hsh,0,HB*4);r->ok=0;r->n=r->nm=0;r->len=r->tm=r->toll=0;r->mwy=r->ztl=0;r->gz=-1;r->xt=r->xl=r->xc=0;tEnd=0;lastTl=lastLen=0;lastEnd=0;curZ=0;
  int R=m2u(Rm),dd=dist(S->px,S->py,DX,DY),all=u2m(dd)<9000;
  Cell c,c2;u32 kv,ev,rk=0,re=0;int srev=revEdge(S,&c2,&kv,&ev);if(srev){rk=kv;re=ev;}
  if(!cell(S->ci,&c))return 0;GE*E=c.e+S->e;int L=imax(1,E->len),x,y;
  /* stesso arco, in avanti */
  int same=S->from==D->from&&S->to==D->to&&S->e==D->e&&D->done>=S->done;
  int same2=srev&&S->from==D->from&&S->to==D->to&&S->e==D->e&&D->done<S->done;
  Cell cd;u32 dk,de;int drev=revEdge(D,&cd,&dk,&de);
  if(!same&&!same2){
    int rem=L-S->done;nxy(S->to,&x,&y);relax(akey(S->to,S->from),ecost(E->tm*rem/L,rem,E->tl*rem/L,0),~0u,~0u,0,x,y);
    if(srev){nxy(S->from,&x,&y);relax(akey(S->from,S->to),ecost(E->tm*S->done/L,S->done,E->tl*S->done/L,0),~0u,~0u,1,x,y);}
    int found=0;u32 it=0,gl=0;Cell dc;if(!cell(D->ci,&dc))return 0;GE DE=dc.e[D->e];int DL=imax(1,DE.len);
    while(nh){u32 li=hpop();Lab l=lb[li];if(l.st)continue;lb[li].st=1;if(l.key==GOAL){found=1;gl=li;break;}
      if((++it&1023)==0)ui_routing(it);
      u32 kn=nodeK(l.key);if(kn==D->from&&!noTurn(l.key,D->to)){int m=D->done;relax(GOAL,l.g+ecost(DE.tm*m/DL,m,DE.tl*m/DL,0),li,~0u,0x40000000u,DX,DY);}
      if(drev&&kn==D->to&&!noTurn(l.key,D->from)){int m=DL-D->done;relax(GOAL,l.g+ecost(DE.tm*m/DL,m,DE.tl*m/DL,0),li,~0u,0x40000001u,DX,DY);}
      int nx=0,ny=0,known=0;if(l.ov!=~0u){nx=oxy[2*l.ov];ny=oxy[2*l.ov+1];known=1;}
      int near_=all||!known||dist(nx,ny,S->px,S->py)<R||dist(nx,ny,DX,DY)<R;
      if(near_){int ci=cellOf(kn);if(!cell(ci,&c))continue;u32 k=kn-cix[ci].base;if(k>=c.nn)continue;nx=c.ox+c.n[k].x;ny=c.oy+c.n[k].y;
        if(c.n[k].ov!=~0u){l.ov=c.n[k].ov;lb[li].ov=l.ov;}
        if(all||dist(nx,ny,S->px,S->py)<R||dist(nx,ny,DX,DY)<R){u32 pk=l.par!=~0u?nodeK(lb[l.par].key):~0u;
          for(u32 e=c.n[k].e,z=eEnd(&c,k);e<z;e++){GE*q=c.e+e;if(q->to==pk||banned(q->fl)||noTurn(l.key,q->to))continue;
            /* posizione arrivo dalla geometria */int ax=nx,ay=ny;short*g=c.g+2*q->g;for(int j=0;j<q->ng;j++){ax+=g[2*j];ay+=g[2*j+1];}
            relax(akey(q->to,kn),l.g+ecost(q->tm,q->len,q->tl,q->fl),li,~0u,e,ax,ay);}}}
      if(l.ov!=~0u)for(u32 e=ofst[l.ov];e<ofst[l.ov+1];e++){OE*q=oe+e;if(banned(q->fl)||noTurn(l.key,q->first))continue;relax(akey(ofull[q->to],q->last),l.g+ecost(q->tm,q->len,q->tl,q->fl),li,q->to,0x80000000u|e,oxy[2*q->to],oxy[2*q->to+1]);}
      if(full)break;}
    if(!found)return 0;
    int np=0;for(u32 l=gl;l!=~0u&&np<20000;l=lb[l].par)pth[np++]=l;if(np>=20000)return 0;
    cr=r;prvN=~0u;rbM=-1;
    /* partenza */
    Lab f=lb[pth[np-1]];if(f.via==0){cell(S->ci,&c);emit(&c,S->k,S->e,S->seg,S->px,S->py,-1,0,0,L-S->done);}
    else{cell(cellOf(S->to),&c);int sg=c.e[re].ng-1-S->seg;emit(&c,rk,re,imax(0,sg),S->px,S->py,-1,0,0,S->done);}
    for(int i=np-2;i>=0;i--){Lab*q=lb+pth[i],*p=lb+q->par;u32 pn=nodeK(p->key);int ci=cellOf(pn);if(!cell(ci,&c))return 0;u32 k=pn-cix[ci].base;
      if(q->key==GOAL)break;
      if(q->via&0x80000000u){OE*o=oe+(q->via&0x7FFFFFFF);u32 id=pn;for(int j=0;j<o->n;j++){ci=cellOf(id);if(!cell(ci,&c))return 0;k=id-cix[ci].base;u32 e=c.n[k].e+ounp[o->unp+j];if(e>=c.ne)return 0;id=c.e[e].to;emit(&c,k,e,0,0,0,-1,0,0,-1);}}
      else emit(&c,k,q->via,0,0,0,-1,0,0,-1);}
    if(lb[gl].via&1){revEdge(D,&cd,&dk,&de);emit(&cd,dk,de,0,cd.ox+cd.n[dk].x,cd.oy+cd.n[dk].y,cd.e[de].ng-1-D->seg,D->px,D->py,DL-D->done);}
    else{cell(D->ci,&c);emit(&c,D->k,D->e,0,c.ox+c.n[D->k].x,c.oy+c.n[D->k].y,D->seg,D->px,D->py,D->done);}
  }else{cr=r;prvN=~0u;rbM=-1;
    if(same){cell(S->ci,&c);emit(&c,S->k,S->e,S->seg,S->px,S->py,D->seg,D->px,D->py,D->done-S->done);}
    else{cell(cellOf(S->to),&c);int a=c.e[re].ng-1-S->seg,b=c.e[re].ng-1-D->seg;emit(&c,rk,re,imax(0,a),S->px,S->py,imax(0,b),D->px,D->py,S->done-D->done);}}
  addm(M_END,0,0);for(int i=0;i<r->n;i++)r->p[i].d>>=4;for(int i=0;i<r->nm;i++)r->m[i].d>>=4;
  r->ok=r->n>=2;return r->ok;}
/* passaggio migliore per andare da un punto della zona in memoria a uno della zona zd. v: 1 senza pedaggi e autostrade.
   Le tabelle danno tempo (4 s), strada (100 m) e pedaggio (10 centesimi) fra il quadro e ogni passaggio; si guardano i 9 quadri intorno */
typedef struct{u32 t,l,c;}TV;static TV gv[GMAX];
static int zRow(int z,int x,int y,int v,int in_,TV*o){ZR*q=zr+z;int n=in_?q->nI:q->nO,any=0;static u16 row[GMAX*3];for(int i=0;i<n;i++)o[i].t=~0u;if(!n)return 0;
  for(int a=-1;a<2;a++)for(int b=-1;b<2;b++){int cx=(x>>16)-q->tx+a,cy=(y>>16)-q->ty+b;if(cx<0||cy<0||cx>=q->tw||cy>=q->th)continue;int k=cy*q->tw+cx,r[2];p_read(hZ,q->rep+k*8,r,8);if(!r[0])continue;int d=u2m(dist(x,y,r[0],r[1]));
    p_read(hZ,(in_?q->E:q->S)+(u32)(v*q->tw*q->th+k)*n*6,row,n*6);for(int i=0;i<n;i++)if(row[3*i]!=65535){u32 t=row[3*i]+d*24/1000;if(t<o[i].t){o[i].t=t;o[i].l=row[3*i+1]+d*13/1000;o[i].c=row[3*i+2];any=1;}}}
  return any;}
/* il passaggio e' la fine di un arco preciso: cosi' non si confonde con la carreggiata opposta */
static int gSnap(GT*g,Snap*s){Cell c;int ci=cellOf(g->f);if(!cell(ci,&c))return 0;u32 k=g->f-cix[ci].base,e;if(k>=c.nn||(e=g->e)<c.n[k].e||e>=eEnd(&c,k))return 0;GE*E=c.e+e;s->ci=ci;s->k=k;s->e=e;s->off=0;s->px=g->x;s->py=g->y;s->seg=imax(0,E->ng-1);s->done=s->len=E->len;s->from=g->f;s->to=E->to;return 1;}
static int linkBest(int sx,int sy,int zd,int dx,int dy,int v,TV*rest){static TV w[GMAX];for(int g=0;g<ng;g++)gv[g].t=~0u;
  if(!zRow(zd,dx,dy,v,1,w))return -1;for(int g=0;g<ng;g++)if(gt[g].b==zd)gv[g]=w[gt[g].ii];
  for(int ch=1,p=0;ch&&p<nz;p++){ch=0;for(int z=0;z<nz;z++){ZR*q=zr+z;if(z==zd||z==curZn||!q->nI||!q->nO)continue;u32 n=(u32)q->nI*q->nO*6;u16*X=p_alloc(n);if(!X)continue;if(p_read(hZ,q->X+v*n,X,n)==(int)n)
      for(int g=0;g<ng;g++)if(gt[g].b==z)for(int h=0;h<ng;h++)if(gt[h].a==z&&gv[h].t!=~0u&&gt[h].b!=gt[g].a){u16*e=X+3*(gt[g].ii*q->nO+gt[h].oi);if(e[0]!=65535&&e[0]+gv[h].t<gv[g].t){gv[g].t=e[0]+gv[h].t;gv[g].l=e[1]+gv[h].l;gv[g].c=e[2]+gv[h].c;ch=1;}}
      p_free(X);}}
  if(!zRow(curZn,sx,sy,v,0,w))return -1;int best=-1;u32 bt=~0u;for(int g=0;g<ng;g++)if(gt[g].a==curZn&&gv[g].t!=~0u&&w[gt[g].oi].t!=~0u){u32 t=w[gt[g].oi].t+gv[g].t;if(t<bt){bt=t;best=g;}}
  if(best>=0)*rest=gv[best];return best;}
static int plM; /* tipo di percorso quando se ne calcola uno solo: 0 veloce, 1 senza pedaggi, 2 economico */
static int plan(int sx,int sy,int head,int dx,int dy,int alt){ /* alt: calcola alternative */
  Snap S,D;nR=0;setMpu(sy);if(!rtInit())return 0;int sn=nearest(sx,sy,m2u(1500),head,&S);
  if(nz>1&&(!sn||S.off>m2u(80))){int z=zoneBest(sx,sy,curZn);if(z!=curZn){if(!zoneGo(z))return 0;setMpu(sy);sn=nearest(sx,sy,m2u(1500),head,&S);}}
  if(!sn)return 0;int zd=zoneBest(dx,dy,curZn),far=zd!=curZn;if(!far&&!nearest(dx,dy,m2u(1500),-1,&D))return 0;
  static const char*const nm[3]={"VELOCE","NO PEDAGGIO","ECONOMICO"};
  for(int i=alt?0:plM,ie=alt?far?2:3:i+1;i<ie;i++){int pr=i==2?2:0,nt=cfgToll||i==1,g=-1;TV w={0,0,0};if(alt&&i==1&&(cfgToll||(nR&&!(R_[0].toll+R_[0].xc))))continue;Route*r=R_+nR;
    if(far){int v=nt||(cfgMwy||tMwy);g=linkBest(sx,sy,zd,dx,dy,v,&w);if(g<0&&v&&(i!=1||!alt))g=linkBest(sx,sy,zd,dx,dy,0,&w);if(g<0||!gSnap(gt+g,&D))continue;}
    int ok=0;for(int q=0;q<3&&!ok;q++)ok=route1(r,&S,&D,pr,q==2?0:nt,q==2?0:(cfgMwy||tMwy),q==0?4000:q==1?15000:15000);
    if(!ok)continue;r->gz=g;r->xt=w.t*40;r->xl=w.l*100;r->xc=w.c*100;scpy(r->lab,nm[i],14);int dup=0;for(int j=0;j<nR;j++)if(iabs((int)(R_[j].len+R_[j].xl-r->len-r->xl))<60&&R_[j].toll+R_[j].xc==r->toll+r->xc)dup=1;if(!dup)nR++;}
  selR=0;return nR;}

/* ---------------------------------------------------------------- cartelli */
static u32 sgKey(SG*s){return (u32)(s->x>>13)<<16|(u32)(s->y>>13);}
/* cartello piu' vicino davanti; navIdx>=0: lungo il percorso. Restituisce indice o -1, *dm metri */
static int nextSign(int x,int y,int head,int navIdx,int maxm,int*dm){static const u8 pr[7]={0,1,3,2,5,4,2};int best=-1,bs=1<<30,mu=m2u(maxm);if(!nsg)return -1;
  for(int cx=(x-mu)>>13;cx<=(x+mu)>>13;cx++)for(int cy=(y-mu)>>13;cy<=(y+mu)>>13;cy++){u32 k=(u32)cx<<16|(u32)cy,a=0,z=nsg;while(a<z){u32 m=(a+z)/2;if(sgKey(sg+m)<k)a=m+1;else z=m;}
    for(;a<nsg&&sgKey(sg+a)==k;a++){SG*s=sg+a;int d=dist(x,y,s->x,s->y);if(d>mu)continue;int along=-1,ang=head;
      if(navIdx>=0){RP*p=R_[0].p;u32 d0=p[navIdx].d;int bl=m2u(13);for(int i=navIdx;i+1<R_[0].n&&p[i].d<d0+(u32)maxm+60;i++){i64 dx=p[i+1].x-p[i].x,dy=p[i+1].y-p[i].y,l2=dx*dx+dy*dy,t=(i64)(s->x-p[i].x)*dx+(i64)(s->y-p[i].y)*dy;int f=t<=0||!l2?0:t>=l2?4096:(int)((t<<12)/l2);int q=dist(s->x,s->y,p[i].x+(int)(dx*f>>12),p[i].y+(int)(dy*f>>12));if(q<bl){bl=q;along=(int)(p[i].d-d0)+(int)((i64)(p[i+1].d-p[i].d)*f>>12)-u2m(dist(x,y,p[navIdx].x,p[navIdx].y));ang=atn2((int)dy,(int)dx);}}}
      else{i64 dx=s->x-x,dy=s->y-y;int C=SIN[(head+256)&1023],S=SIN[head&1023],f=(int)((dx*C+dy*S)>>14),l=iabs((int)((dy*C-dx*S)>>14));if(f>0&&u2m(l)<12+u2m(f)/14)along=u2m(f);}
      if(along<3||along>maxm)continue;if(s->an!=255&&iabs(adiff(s->an*1024/250,ang))>170)continue;
      int sc=along-pr[imin(s->ty,6)]*40;if(sc<bs){bs=sc;best=(int)a;*dm=along;}}}
  return best;}

/* ---------------------------------------------------------------- ricerca */
typedef struct{int x,y;u8 ty;char n[48],c[62];int sc;u32 ao;int an;u8 z,cv;}Res;
#define RSZ 116 /* x,y,tipo,-,quanti civici,dove,nome 40,comune 28,indirizzo 32 */

#define MR 24
static Res rs[MR],rw[MR];static int nrs,nrw; /* rs mostrati, rw in preparazione */
static const char DEACC[]="AAAAAAACEEEEIIIIDNOOOOO OUUUUY  AAAAAAACEEEEIIIIDNOOOOO OUUUUY Y";
static int up(int c){c&=255;if(c>='a'&&c<='z')return c-32;if((c>='A'&&c<='Z')||(c>='0'&&c<='9'))return c;if(c>=192)return DEACC[c-192];return ' ';}
static int hasTok(const char*s,const char*t,int n){int st=1;for(int i=0;s[i];i++){int c=up(s[i]);if(st&&c!=' '){int j=0;while(j<n&&s[i+j]&&up(s[i+j])==t[j])j++;if(j==n)return 1;}st=c==' ';}return 0;}
static const char STOPW[]=" VIA VIALE PIAZZA PIAZZALE CORSO STRADA LARGO VICOLO DEL DELLA DELLE DEGLI DEI DI DA DE DAL E IL LA LO LE GLI AL ALLA IN CON SAN SANTA SANTO RAMO CALLE LOCALITA PROVINCIALE STATALE COMUNALE ";
static int isStop(const char*t,int n){for(int i=0;STOPW[i];i++)if(STOPW[i]==' '){int j=0;while(j<n&&STOPW[i+1+j]==t[j])j++;if(j==n&&STOPW[i+1+j]==' ')return 1;}return 0;}
static int sZ; /* zona in cui si cerca */
static void addRes(u8*r,int sc){int x=*(int*)r,y=*(int*)(r+4);int i=nrw<MR?nrw++:MR-1;if(i==MR-1&&nrw==MR&&rw[i].sc<=sc&&rw[i].n[0])return;while(i>0&&rw[i-1].sc>sc){rw[i]=rw[i-1];i--;}
  Res*q=rw+i;q->x=x;q->y=y;q->ty=r[8];q->sc=sc;q->an=*(u16*)(r+10);q->ao=*(u32*)(r+12);q->z=(u8)sZ;q->cv=0;scpy(q->n,(char*)r+16,40);char b[70],*p=b;b[0]=0;if(r[84]){p=ps(p,(char*)r+84);if(r[56])p=ps(p,", ");}ps(p,(char*)r+56);scpy(q->c,b,62);}
/* numero civico: posizione esatta se c'e', altrimenti il piu' vicino */
static void civico(Res*q,const char*t,int h){if(!q->an||h<0)return;int v=0;const char*z=t;while(*z>='0'&&*z<='9')v=v*10+*z++-'0';static u8 b[16*64];int bd=1<<30,bx=0,by=0;char bn[10];bn[0]=0;
  for(int i=0;i<q->an;i+=64){int m=imin(64,q->an-i);if(p_read(h,8+(q->ao+i)*16,b,m*16)!=m*16)break;for(int k=0;k<m;k++){u8*e=b+16*k;int w=0;char*s=(char*)e+8;while(*s>='0'&&*s<='9')w=w*10+*s++-'0';int d=iabs(w-v)*4;const char*y=z;while(*s&&*y&&up(*s)==*y){s++;y++;}if(*s||*y)d+=1;if(d<bd){bd=d;bx=*(int*)e;by=*(int*)(e+4);char tt[9];mcpy(tt,e+8,8);tt[8]=0;scpy(bn,tt,9);}}if(!bd)break;}
  if(bd<1<<30){q->x=bx;q->y=by;int l=slen(q->n);if(l<38){q->n[l]=' ';scpy(q->n+l+1,bn,9);}}}
static u8 blk[8000];
static u8*recAt(u32 i){u32 o=12+sKey*12+i*RSZ;if(blkO==~0u||o<blkO||o+RSZ>blkO+8000){blkO=o>2320?o-2320:0;p_read(hS,blkO,blk,8000);}return blk+(o-blkO);}
/* ricerca a piccoli passi: la tastiera resta pronta mentre la scheda, lenta, viene letta. sStart prepara, sStep fa un pezzo, sPub mostra */
#define MI 3072
static struct{int st,nt,b,n,cx,cy,k,ni,i0,ie,lim,num,ci,zi,hs,ha;u32 a,sk;int tl[6];char tk[6][24],nb[10];}ss;
static u32 ids[MI];
static void sPub(void){nrs=nrw;mcpy(rs,rw,sizeof rs);}
static void sNew(void){ss.st=0;nrw=0;mset(rw,0,sizeof rw);}
/* apre l'indice della zona e ricomincia; 0 se manca */
static int sZone(int z){if(z==curZn){ss.hs=hS;ss.ha=hA;ss.sk=sKey;}else{if(xZ!=z){xClose();u32 h[3];if((xS=zfile(z,"SEARCH.BIN"))<0)return 0;if(p_read(xS,0,h,12)!=12||h[0]!=0x31535243u){xClose();return 0;}xA=zfile(z,"ADDR.BIN");xZ=z;}u32 h[3];p_read(xS,0,h,12);ss.hs=xS;ss.ha=xA;ss.sk=h[2];}
  sZ=z;ss.ni=ss.i0=ss.ie=ss.ci=ss.k=0;ss.st=1;return 1;}
/* finita una zona mostra i risultati e passa alla prossima */
static int sNext(void){ss.st=0;sPub();while(++ss.zi<nz)if(ss.zi!=curZn&&sZone(ss.zi))break;return 1;}
static void sStart(const char*q,int cx,int cy){sNew();if(!haveMap){sPub();return;}ss.cx=cx;ss.cy=cy;int nt=0;
  for(int i=0;q[i]&&nt<6;){while(q[i]&&up(q[i])==' ')i++;int n=0;while(q[i]&&up(q[i])!=' '){if(n<23)ss.tk[nt][n++]=up(q[i]);i++;}if(n){ss.tk[nt][n]=0;ss.tl[nt++]=n;}}
  ss.nt=nt;int b=-1;for(int i=0;i<nt;i++)if(!isStop(ss.tk[i],ss.tl[i])&&(ss.tk[i][0]>'9'||nt==1)&&(b<0||ss.tl[i]>ss.tl[b]))b=i;
  if(b<0&&nt==1&&ss.tl[0]>=3)b=0;if(b<0||ss.tl[b]<2){sPub();return;}
  ss.b=b;ss.n=imin(8,ss.tl[b]);ss.lim=MI;ss.zi=-1;
  /* civico scritto nella ricerca */
  const char*t=0;ss.num=0;for(int i=0;q[i];i++)if(q[i]>='0'&&q[i]<='9'&&(!i||q[i-1]==' '))t=q+i;if(t){int n=0;while(t[n]&&t[n]!=' '&&n<8){ss.nb[n]=up(t[n]);n++;}ss.nb[n]=0;ss.num=n;}
  sZone(curZn);}
static int kCmp(const u8*k){for(int i=0;i<ss.n;i++){int c=(int)k[i]-(u8)ss.tk[ss.b][i];if(c)return c;}return 0;}
static void sRec_(u8*r){char*nm=(char*)r+16,*ct=(char*)r+56,*ad=(char*)r+84;int ok=1,inn=1;for(int j=0;j<ss.nt&&ok;j++){const char*t=ss.tk[j];int l=ss.tl[j],h=hasTok(nm,t,l);if(!h){if(r[8]==9&&t[0]<='9')continue;inn=0;ok=hasTok(ct,t,l)||hasTok(ad,t,l);}}
  if(!ok)return;int x=*(int*)r,y=*(int*)(r+4),ty=r[8];static const u8 tb[20]={0,4,9,24,22,26,40,30,30,18,30,34,24,28,26,30,24,24,30,32};int sc=tb[imin(ty,19)]*1000+imin(u2m(dist(x,y,ss.cx,ss.cy)),200000)/(ty<=1?16:ty==2?8:3); /* le citta' contano anche se lontane */
  int L=0;for(int j=0;j<ss.nt;j++)L+=ss.tl[j]+1;if(inn&&slen(nm)<=L)sc-=30000;for(int j=0;j<nrw;j++)if(rw[j].x==x&&rw[j].y==y)return;addRes(r,sc);}
/* un pezzo di lavoro, al massimo una o due letture; restituisce 1 se ci sono risultati nuovi da mostrare */
static int sStep(void){static u8 kb_[6144];
  switch(ss.st){
  case 1:{/* ricerca binaria: i primi 10 livelli restano in memoria, l'ultimo tratto si legge in un colpo */u32 a=0,z=ss.sk,nd=1;while(z-a>512){u32 m=(a+z)/2;u8 k[12],*p=k;if(nd<1024&&sZ==curZn){p=topc[nd];if(!p[8]){p_read(ss.hs,12+m*12,p,8);p[8]=1;}}else p_read(ss.hs,12+m*12,k,8);nd*=2;if(kCmp(p)<0){a=m+1;nd++;}else z=m;}
    int n=(int)(z-a);if(n){p_read(ss.hs,12+a*12,kb_,n*12);int i=0;while(i<n&&kCmp(kb_+12*i)<0)i++;a+=i;}ss.a=a;ss.st=2;return 0;}
  case 2:{int m=imin(ss.ni?512:256,imin((int)(ss.sk-ss.a),ss.lim-ss.ni)),i=0;if(m>0)p_read(ss.hs,12+ss.a*12,kb_,m*12);for(;i<m&&!kCmp(kb_+12*i);i++)ids[ss.ni++]=*(u32*)(kb_+12*i+8);ss.a+=m;ss.k=i<m||m<=0||ss.ni>=ss.lim||ss.a>=ss.sk;
    if(ss.i0&&!ss.k)return 0;/* legge i record in ordine di posizione: molte meno letture */
    for(int g=(ss.ni-ss.i0)/2;g>0;g/=2)for(int p=ss.i0+g;p<ss.ni;p++){u32 v=ids[p];int q=p;while(q-g>=ss.i0&&ids[q-g]>v){ids[q]=ids[q-g];q-=g;}ids[q]=v;}ss.ie=ss.ni;ss.st=3;return 0;}
  case 3:{if(ss.i0<ss.ie){int i=ss.i0,e=i;while(e+1<ss.ie&&(ids[e+1]-ids[i]+1)*RSZ<=sizeof blk)e++;blkO=~0u;p_read(ss.hs,12+ss.sk*12+ids[i]*RSZ,blk,(ids[e]-ids[i]+1)*RSZ);for(int j=i;j<=e;j++)if(j==i||ids[j]!=ids[j-1])sRec_(blk+(ids[j]-ids[i])*RSZ);ss.i0=e+1;return 0;}
    if(ss.k){if(!ss.num)return sNext();ss.st=4;return 0;}ss.st=2;if(!ss.num&&nrw&&ss.ie<=256&&ss.zi<0){sPub();return 1;}return 0;}
  case 4:{if(ss.ci<nrw){Res*r=rw+ss.ci++;if(r->z==sZ&&!r->cv){r->cv=1;if(r->ty==9&&!hasTok(r->n,ss.nb,ss.num))civico(r,ss.nb,ss.ha);}return 0;}return sNext();}}
  return 0;}
static int sRun(u32 ms){int r=0;u32 t=p_ms();while(ss.st){r|=sStep();if(p_ms()-t>=ms)break;}return r;}
static void search(const char*q,int cx,int cy){sStart(q,cx,cy);while(ss.st)sStep();}
static void nearPoi(int ty,int cx,int cy){sNew();sZ=curZn;static u32 id[MR];static int ds[MR];int n=0;
  for(u32 i=0;i<npoi;i++){if((int)(poi[i].r>>24)!=ty)continue;int d=dist(poi[i].x,poi[i].y,cx,cy);if(n==12&&d>=ds[11])continue;int j=n<12?n++:11;while(j>0&&ds[j-1]>d){ds[j]=ds[j-1];id[j]=id[j-1];j--;}ds[j]=d;id[j]=poi[i].r&0xFFFFFF;}
  for(int i=0;i<n;i++){u8*r=recAt(id[i]);addRes(r,ds[i]);}sPub();}
