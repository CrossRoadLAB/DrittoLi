/* CrossRoad LAB NAV per SkyWay NAVI-3545 - strato Windows CE 5.0 (ARMv4T, senza librerie) */
typedef unsigned short W;
#define CE
#include "core.c"
#include "ui.c"
#define IMP(r,n,a) __attribute__((section(".iat"),used)) r (*volatile n) a = 0
IMP(u32,CreateWindowExW,(u32,const W*,const W*,u32,int,int,int,int,u32,u32,u32,void*));
IMP(u32,RegisterClassW,(void*));
IMP(u32,DefWindowProcW,(u32,u32,u32,u32));
IMP(int,GetMessageW,(void*,u32,u32,u32));
IMP(int,TranslateMessage,(void*));
IMP(u32,DispatchMessageW,(void*));
IMP(void,PostQuitMessage,(int));
IMP(int,DestroyWindow,(u32));
IMP(u32,BeginPaint,(u32,void*));
IMP(int,EndPaint,(u32,void*));
IMP(int,InvalidateRect,(u32,void*,int));
IMP(u32,SetTimer,(u32,u32,u32,void*));
IMP(int,GetSystemMetrics,(int));
IMP(u32,CreateCompatibleDC,(u32));
IMP(u32,SelectObject,(u32,u32));
IMP(int,BitBlt,(u32,int,int,int,int,u32,int,int,u32));
IMP(u32,GetModuleFileNameW,(u32,W*,u32));
IMP(int,GetVersionExW,(void*));
IMP(void,GlobalMemoryStatus,(void*));
IMP(int,SystemParametersInfoW,(u32,u32,void*,u32));
IMP(u32,CreateFileW,(const W*,u32,u32,void*,u32,u32,u32));
IMP(int,ReadFile,(u32,void*,u32,u32*,void*));
IMP(int,WriteFile,(u32,const void*,u32,u32*,void*));
IMP(int,CloseHandle,(u32));
IMP(int,GetCommState,(u32,void*));
IMP(int,SetCommState,(u32,void*));
IMP(int,SetCommTimeouts,(u32,void*));
IMP(u32,CreateThread,(void*,u32,void*,void*,u32,u32*));
IMP(int,TerminateProcess,(u32,u32));
IMP(void,Sleep,(u32));
IMP(int,CreateProcessW,(const W*,const W*,void*,void*,int,u32,void*,void*,void*,void*));
IMP(int,RegOpenKeyExW,(u32,const W*,u32,u32,u32*));
IMP(int,RegCloseKey,(u32));
IMP(int,RegEnumKeyExW,(u32,u32,W*,u32*,u32*,W*,u32*,void*));
IMP(int,RegQueryValueExW,(u32,const W*,u32*,u32*,u8*,u32*));
IMP(int,DeactivateDevice,(u32));
IMP(u32,ActivateDeviceEx,(const W*,void*,u32,void*));
IMP(int,GetSystemPowerStatusEx,(void*,int));
IMP(u32,GetLastError,(void));
IMP(int,CopyFileW,(const W*,const W*,int));
IMP(u32,CreateMutexW,(void*,int,const W*));
IMP(u32,SetFilePointer,(u32,int,void*,u32));
IMP(int,wsprintfW,(W*,const W*,...));
IMP(void*,VirtualAlloc,(void*,u32,u32,u32));
IMP(int,VirtualFree,(void*,u32,u32));
IMP(void*,LocalAlloc,(u32,u32));
IMP(void*,LocalFree,(void*));
IMP(u32,GetTickCount,(void));
IMP(u32,GetDC,(u32));
IMP(int,ReleaseDC,(u32,u32));
IMP(u32,CreateDIBSection,(u32,void*,u32,void*,u32,u32));
IMP(int,PlaySoundW,(const void*,u32,u32));
IMP(void,SystemIdleTimerReset,(void));
IMP(u32,GetFileSize,(u32,u32*));
IMP(int,SetForegroundWindow,(u32));
IMP(void,GetSystemTime,(void*));
IMP(u32,waveOutSetVolume,(u32,u32));
IMP(int,SetSystemTime,(void*));
#define BAD 0xFFFFFFFFu
/* ---- runtime ---- */
void*memset(void*d,int c,unsigned n){volatile u8*p=d;while(n--)*p++=c;return d;}
void*memcpy(void*d,const void*s,unsigned n){if(!(((u32)d|(u32)s)&3)){volatile u32*a=d;const u32*b=s;for(;n>=4;n-=4)*a++=*b++;d=(void*)a;s=b;}volatile u8*p=d;const u8*q=s;while(n--)*p++=*q++;return d;}
void __aeabi_memcpy(void*d,const void*s,unsigned n){memcpy(d,s,n);} void __aeabi_memcpy4(void*d,const void*s,unsigned n){memcpy(d,s,n);} void __aeabi_memcpy8(void*d,const void*s,unsigned n){memcpy(d,s,n);}
void __aeabi_memset(void*d,unsigned n,int c){memset(d,c,n);} void __aeabi_memset4(void*d,unsigned n,int c){memset(d,c,n);}
void __aeabi_memclr(void*d,unsigned n){memset(d,0,n);} void __aeabi_memclr4(void*d,unsigned n){memset(d,0,n);} void __aeabi_memclr8(void*d,unsigned n){memset(d,0,n);}
__attribute__((noinline)) u32 udm(u32 a,u32 b,u32*r){u32 q=0;if(!b){*r=0;return 0;}if(a>=b){u32 d=b,k=1;while(!(d>>28)&&(d<<4)<=a){d<<=4;k<<=4;}while(!(d>>31)&&(d<<1)<=a){d<<=1;k<<=1;}do{if(a>=d){a-=d;q|=k;}d>>=1;k>>=1;}while(k);}*r=a;return q;}
u32 __aeabi_uidiv(u32 a,u32 b){u32 r;return udm(a,b,&r);}
int __aeabi_idiv(int a,int b){u32 r,q=udm(a<0?-(u32)a:a,b<0?-(u32)b:b,&r);return (a^b)<0?-(int)q:(int)q;}
u64 uidm(u32 a,u32 b){u32 r,q=udm(a,b,&r);return (u64)r<<32|q;}
u64 idm(int a,int b){u32 r,q=udm(a<0?-(u32)a:a,b<0?-(u32)b:b,&r);int Q=(a^b)<0?-(int)q:(int)q,R=a<0?-(int)r:(int)r;return (u64)(u32)R<<32|(u32)Q;}
__attribute__((naked)) void __aeabi_uidivmod(void){asm("b uidm");} __attribute__((naked)) void __aeabi_idivmod(void){asm("b idm");}
static u64 lsl64(u64 a,int n){u32 l=(u32)a,h=(u32)(a>>32);if(n>=32){h=n<64?l<<(n-32):0;l=0;}else if(n){h=h<<n|l>>(32-n);l<<=n;}return (u64)h<<32|l;}
static u64 lsr64(u64 a,int n){u32 l=(u32)a,h=(u32)(a>>32);if(n>=32){l=n<64?h>>(n-32):0;h=0;}else if(n){l=l>>n|h<<(32-n);h>>=n;}return (u64)h<<32|l;}
u64 __aeabi_llsl(u64 a,int n){return lsl64(a,n);} u64 __aeabi_llsr(u64 a,int n){return lsr64(a,n);}
i64 __aeabi_lasr(i64 a,int n){return a<0?(i64)~lsr64(~(u64)a,n):(i64)lsr64(a,n);}
u64 __aeabi_lmul(u64 a,u64 b){u32 al=(u32)a,bl=(u32)b;u64 r=(u64)al*bl;u32 h=(u32)(r>>32)+(u32)(a>>32)*bl+al*(u32)(b>>32);return (u64)h<<32|(u32)r;}
u64 udm64(u64 a,u64 b,u64*r){u32 ah=(u32)(a>>32),bh=(u32)(b>>32);if(!ah&&!bh){u32 q,rr;q=udm((u32)a,(u32)b,&rr);*r=rr;return q;}
  if(!bh&&(u32)b<65536&&(u32)b){u32 d=(u32)b,rm,q1=udm(ah,d,&rm),l=(u32)a;u32 q2=udm(rm<<16|l>>16,d,&rm),q3=udm(rm<<16|(l&0xFFFF),d,&rm);*r=rm;return (u64)q1<<32|(q2<<16)+q3;}
  u32 ql=0,qh=0,rl=0,rh=0,al=(u32)a,bl=(u32)b;if(!b){*r=0;return 0;}int n=64;while(n&&!(ah>>24)){n-=8;ah=ah<<8|al>>24;al<<=8;}while(n--){u32 top=rh>>31;rh=rh<<1|rl>>31;rl=rl<<1|ah>>31;ah=ah<<1|al>>31;al<<=1;qh=qh<<1|ql>>31;ql<<=1;if(top||rh>bh||(rh==bh&&rl>=bl)){u32 o=rl;rl-=bl;rh-=bh+(o<bl);ql|=1;}}*r=(u64)rh<<32|rl;return (u64)qh<<32|ql;}
i64 dm64(i64 a,i64 b,i64*r){u64 q,m;q=udm64(a<0?-(u64)a:a,b<0?-(u64)b:b,&m);*r=a<0?-(i64)m:(i64)m;return (a<0)!=(b<0)?-(i64)q:(i64)q;}
#define DM(n,f) __attribute__((naked)) void n(void){asm("push {r4,lr}\n sub sp,sp,#16\n add r4,sp,#8\n str r4,[sp]\n bl " #f "\n ldr r2,[sp,#8]\n ldr r3,[sp,#12]\n add sp,sp,#16\n pop {r4,lr}\n bx lr");}
DM(__aeabi_uldivmod,udm64) DM(__aeabi_ldivmod,dm64)

static const W DIR[]=L"\\SDMMC\\CRLAB\\",APP[]=L"\\SDMMC\\MobileNavigator\\";
static u32 hwnd,memdc;static W buf[600];static volatile int pcMode;
static int wl(const W*s){int n=0;while(s[n])n++;return n;}
static void wc(W*d,const W*s){while((*d++=*s++));}
static volatile int logNew=1;
static void out(const W*s){u8 b[600];W p[80];int n=0;u32 k;while(*s&&n<590){W c=*s++;b[n++]=c<128?(u8)c:'?';}b[n++]='\r';b[n++]='\n';wc(p,APP);wc(p+wl(p),L"CRLAB_log2.txt");
  u32 h=CreateFileW(p,0x40000000u,1,0,logNew?2:4,0x80,0);if(h==BAD)return;logNew=0;SetFilePointer(h,0,0,2);WriteFile(h,b,n,&k,0);CloseHandle(h);}
/* ---- piattaforma ---- */
void*p_alloc(u32 n){u32*p;if(n<400000){p=LocalAlloc(0,n+8);if(!p)return 0;p[0]=1;return p+2;}
  if(n>=2097152){p=VirtualAlloc(0,n+8,0x2000,1);if(p&&!VirtualAlloc(p,n+8,0x1000,4)){VirtualFree(p,0,0x8000);p=0;}}else p=VirtualAlloc(0,n+8,0x3000,4);
  if(!p){wsprintfW(buf,L"memoria: manca un blocco da %u KB",n>>10);out(buf);return 0;}p[0]=2;return p+2;}
void p_free(void*q){u32*p=(u32*)q-2;if(p[0]==1)LocalFree(p);else VirtualFree(p,0,0x8000);}
static u32 fh[12];
static void path(W*p,const char*n){wc(p,DIR);int k=wl(p);while((p[k++]=(u8)*n++));}
int p_open(const char*n){W p[64];path(p,n);for(int i=0;i<12;i++)if(!fh[i]){u32 h=CreateFileW(p,0x80000000u,1,0,3,0x80,0);if(h==BAD)return -1;fh[i]=h;return i;}return -1;}
int p_read(int h,u32 o,void*b,u32 n){u32 k=0;if(h<0||!fh[h])return -1;SetFilePointer(fh[h],(int)o,0,0);if(!ReadFile(fh[h],b,n,&k,0))return -1;return (int)k;}
u32 p_size(int h){return GetFileSize(fh[h],0);} void p_close(int h){if(h>=0&&fh[h]){CloseHandle(fh[h]);fh[h]=0;}}
int p_save(const char*n,const void*b,u32 c){W p[64];u32 k=0;if(pcMode)return 0;path(p,n);u32 h=CreateFileW(p,0x40000000u,0,0,2,0x80,0);if(h==BAD)return 0;WriteFile(h,b,c,&k,0);CloseHandle(h);return k==c;}
int p_load(const char*n,void*b,u32 c){int h=p_open(n);if(h<0)return 0;int k=p_read(h,0,b,c);p_close(h);return k;}
u32 p_ms(void){return GetTickCount();}
void p_present(void){u32 dc=GetDC(hwnd);BitBlt(dc,0,0,SW,SH,memdc,0,0,0x00CC0020);ReleaseDC(hwnd,dc);}
u32 p_utc(void){W t[8];GetSystemTime(t);if(t[0]<2000||t[0]>2100)return 0;return days(t[0],t[1],t[3])*86400u+t[4]*3600u+t[5]*60u+t[6];}
void p_setutc(u32 u){W t[8];int Y,M,D;civil(u,&Y,&M,&D);u%=86400;t[0]=Y;t[1]=M;t[2]=0;t[3]=D;t[4]=u/3600;t[5]=u/60%60;t[6]=u%60;t[7]=0;SetSystemTime(t);}
static u8 wav[2][44+4000];
static void mkwav(int k,int hz,int n,int gap){u8*w=wav[k];static const u8 H[44]="RIFF\0\0\0\0WAVEfmt \20\0\0\0\1\0\1\0\100\37\0\0\100\37\0\0\1\0\10\0dat";for(int i=0;i<44;i++)w[i]=H[i];w[39]='a';*(u32*)(w+4)=36+n;*(u32*)(w+40)=n;
  for(int i=0;i<n;i++){int e=imin(i*4,imin((n-i)/4,100)),q=gap&&(i/gap&1);w[44+i]=q?128:128+SIN[(i*hz*1024/8000)&1023]*e/16384;}}
/* voce: unisce le registrazioni in un solo suono in memoria (16 kHz mono) */
static u8 vb[44+32000*11];
int p_say(const char*const*f,int n){static const char*const D[9]={"Italian","English_UK","Spanish","French","German","Portuguese_PT","ru","zh","ja"};PlaySoundW(0,0,0);if(!n||pcMode)return 0;u32 o=44;static u8 t[4096];
  for(int k=0;k<n;k++){W p[120];if(lang<6){wc(p,APP);wc(p+wl(p),L"WAVE\\");}else{wc(p,DIR);wc(p+wl(p),L"VOCI\\");}int l=wl(p);const char*s=D[lang];while(*s)p[l++]=*s++;p[l++]='\\';s=f[k];while(*s)p[l++]=*s++;p[l]=0;wc(p+l,L".wav");
    u32 h=CreateFileW(p,0x80000000u,1,0,3,0x80,0),r=0;if(h==BAD)return 0;ReadFile(h,t,4096,&r,0);u32 i=12,rate=16000,len=0;int ok=0;while(i+8<=r){u32 c=t[i]|t[i+1]<<8|t[i+2]<<16|(u32)t[i+3]<<24,z=t[i+4]|t[i+5]<<8|t[i+6]<<16|(u32)t[i+7]<<24;i+=8;if(c==0x20746D66u)rate=t[i+4]|t[i+5]<<8|t[i+6]<<16;if(c==0x61746164u){len=z;ok=1;break;}i+=z+(z&1);}
    if(!ok||rate<8000||rate>48000){CloseHandle(h);return 0;}u32 st=(rate<<8)/16000,ph=0;/* ricampiona se serve */
    while(len&&r>i&&o+2<sizeof vb){u32 a=(r-i)&~1u;if(a>len)a=len;while((ph>>8)*2+1<a&&o+2<sizeof vb){u32 q=i+(ph>>8)*2;vb[o++]=t[q];vb[o++]=t[q+1];ph+=st;}ph-=a/2<<8;len-=a;r=0;i=0;if(len)ReadFile(h,t,4096,&r,0);}
    CloseHandle(h);}
  mcpy(vb,wav[0],44);*(u32*)(vb+24)=16000;*(u32*)(vb+28)=32000;vb[32]=2;vb[34]=16;*(u32*)(vb+4)=o-8;*(u32*)(vb+40)=o-44;return PlaySoundW(vb,0,0x7)!=0;}
void p_beep(int k){PlaySoundW(wav[k&1],0,0x7);}
static volatile int uState; /* 0 normale, 1 bloccata, 2 in corso, 3 driver non trovato, 4 errore */
static u32 uHnd;static W uKey[200];
static int qstr(u32 h,const W*n,W*o,u32 bytes){u32 t=0,l=bytes-2;memset(o,0,bytes);return !RegQueryValueExW(h,n,0,&t,(u8*)o,&l)&&t==1;}
static void drivers(int log){ u32 h,k;static W id[64],nm[64],ky[200],p[120];
  uHnd=0;
  if(RegOpenKeyExW(0x80000002u,L"Drivers\\Active",0,0,&h))return;
  for(u32 i=0;i<120;i++){u32 l=63;if(RegEnumKeyExW(h,i,id,&l,0,0,0,0))break;
    wsprintfW(p,L"Drivers\\Active\\%s",id);if(RegOpenKeyExW(0x80000002u,p,0,0,&k))continue;
    u32 hd=0,t=0,z=4;qstr(k,L"Name",nm,sizeof nm);qstr(k,L"Key",ky,sizeof ky);RegQueryValueExW(k,L"Hnd",0,&t,(u8*)&hd,&z);RegCloseKey(k);
    if(log){wsprintfW(buf,L"  %s  %s  %X",nm,ky,hd);out(buf);}
    if(nm[0]=='U'&&nm[1]=='F'&&nm[2]=='N'&&hd&&ky[0]){uHnd=hd;wc(uKey,ky);}}
  RegCloseKey(h);}
/* la chiave del driver spento resta in \Temp (RAM, si svuota al reset): cosi' riaprendo l'app si puo' riattivare */
static u32 keyFile(int wr){W p[300];u32 k=0,h;wc(p,L"\\Temp\\CRLAB_usb.dat");
  h=CreateFileW(p,wr?0x40000000u:0x80000000u,1,0,wr?2:3,0x80,0);if(h==BAD)return 0;
  if(wr)WriteFile(h,uKey,sizeof uKey,&k,0);else ReadFile(h,uKey,sizeof uKey,&k,0);
  CloseHandle(h);uKey[199]=0;return k==sizeof uKey&&uKey[0];}
static u32 usb(void*want){ int ok;W m[300];
  if(want){drivers(0);
    if(!uHnd){if(keyFile(0)){out(L"USB: gia' bloccata");uState=1;}else{out(L"USB: driver UFN non trovato");uState=3;}return 0;}
    keyFile(1);wsprintfW(m,L"USB: blocco %s",uKey);out(m);ok=DeactivateDevice(uHnd);
    wsprintfW(m,L"USB: esito %d errore %u",ok,ok?0:GetLastError());out(m);uState=ok?1:4;}
  else{ok=ActivateDeviceEx(uKey,0,0,0)!=0;wsprintfW(m,L"USB: riattivo, esito %d errore %u",ok,ok?0:GetLastError());out(m);uState=ok?0:4;}
  return 0;}

static void usbSet(int block){uState=2;u32 id,t=CreateThread(0,0,usb,(void*)block,0,&id);if(t)CloseHandle(t);else uState=4;}
int p_usb(void){return pcMode;}
static void quit(void){DestroyWindow(hwnd);}
static u32 mutex;
static int relaunch(void){static u32 pi[4];W p[80];wc(p,APP);wc(p+wl(p),L"MobileNavigator.exe");u32 h=CreateFileW(p,0x80000000u,1,0,3,0,0);if(h==BAD)return 0;CloseHandle(h);CloseHandle(mutex);if(CreateProcessW(p,0,0,0,0,0,0,0,0,pi)){TerminateProcess(66,0);return 1;}return 0;}
void p_action(int a){
  if(a==0){saveCf();out(L"modalita' PC");pcMode=1;navOn=0;haveMap=0;for(int i=0;i<12;i++)p_close(i);scr=S_PC;dirty=1;usbSet(0);}
  else if(a==1){static u32 pi[4];static const W*const on[]={L"MobileNavigator_orig.exe",L"MobileNavigator_origin.exe"};W p[80];saveCf();for(int i=0;i<2;i++){wc(p,APP);wc(p+wl(p),on[i]);if(CreateProcessW(p,0,0,0,0,0,0,0,0,pi)){quit();return;}}say("Navigatore originale non trovato");}
  else if(a==2){saveCf();quit();}
  else if(a==3){pcMode=2;usbSet(1);}}
/* ---- GPS ---- */
static volatile struct{int fix,sat,lat,lon,kmh,crs,h,m,s,d,mo,y,n,tn;}G;static volatile int gState,gPort,gBaud;static u32 gHand;
static char nl_[128];static int nll;
static const char*fld(int n){const char*p=nl_;while(n&&*p){if(*p==',')n--;p++;}return p;}
static int num(const char*p){int v=0;while(*p>='0'&&*p<='9')v=v*10+*p++-'0';return v;}
static int deg(const char*p,char hem){int ip=num(p),d=ip/100,m=ip-d*100,f=0,k=0;while(*p>='0'&&*p<='9')p++;if(*p=='.')p++;while(k<4){f=f*10+((*p>='0'&&*p<='9')?*p++-'0':0);k++;}int v=d*1000000+(m*10000+f)*5/3;return hem=='S'||hem=='W'?-v:v;}
static int hx(char c){return c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-55:c>='a'&&c<='f'?c-87:-99;}
static int nmea(void){if(nll<9||nl_[0]!='$')return 0;int s=0,i=1;for(;i<nll&&nl_[i]!='*';i++)s^=nl_[i];if(i+2>=nll||hx(nl_[i+1])*16+hx(nl_[i+2])!=s)return 0;const char*t=nl_+3;
  if(t[0]=='G'&&t[1]=='G'&&t[2]=='A'){G.sat=num(fld(7));if(!num(fld(6))){G.fix=0;G.n++;}}
  if(t[0]=='R'&&t[1]=='M'&&t[2]=='C'){if(*fld(1)!=','){int v=num(fld(1));G.h=v/10000;G.m=v/100%100;G.s=v%100;G.tn++;}if(*fld(9)!=','){int v=num(fld(9));G.d=v/10000;G.mo=v/100%100;G.y=v%100;}
    if(*fld(2)=='A'){const char*p=fld(7);int k=num(p)*10;while(*p>='0'&&*p<='9')p++;if(*p=='.'&&p[1]>='0'&&p[1]<='9')k+=p[1]-'0';G.lat=deg(fld(3),*fld(4));G.lon=deg(fld(5),*fld(6));G.kmh=k*1852/10000;G.crs=*fld(8)!=','?num(fld(8))%360:-1;G.fix=1;}else G.fix=0;G.n++;}
  return 1;}
static int feed(const u8*b,u32 n){int ok=0;for(u32 i=0;i<n;i++){char c=b[i];if(c=='$')nll=0;if(c=='\r'||c=='\n'){nl_[nll]=0;ok+=nmea();nll=0;}else if(nll<120)nl_[nll++]=c;}return ok;}
static u32 gps(void*x){static const u32 bauds[]={9600,4800,38400,57600};static u8 rb[512];static u32 dcb[16];W nm[12];u32 n;
  for(;;){for(int p=1;p<10;p++){gPort=p;wsprintfW(nm,L"COM%d:",p);u32 h=CreateFileW(nm,0x80000000u,0,0,3,0,0);if(h==BAD)continue;
    for(int b=0;b<4;b++){gBaud=bauds[b];memset(dcb,0,sizeof dcb);dcb[0]=28;if(!GetCommState(h,dcb))break;dcb[1]=gBaud;dcb[2]=(dcb[2]|1)&~(0x2u|0x4u|0x8u|0x40u|0x100u|0x200u);((u8*)dcb)[18]=8;((u8*)dcb)[19]=0;((u8*)dcb)[20]=0;SetCommState(h,dcb);
      u32 to[5]={BAD,0,0,0,0};SetCommTimeouts(h,to);nll=0;for(int t=0;t<25;t++){n=0;if(ReadFile(h,rb,512,&n,0)&&n&&feed(rb,n)){gState=1;break;}Sleep(100);}
      if(gState==1)for(;;){n=0;ReadFile(h,rb,512,&n,0);if(n)feed(rb,n);Sleep(60);}}
    CloseHandle(h);}Sleep(3000);}return 0;}
/* ---- finestra ---- */
static void tick(void){static u32 lt;static int ln_=-1,lastA=-1;static u8 pw[64];u32 t=GetTickCount();
  if(G.n!=ln_){ln_=G.n;{static int tn;if(G.tn!=tn&&G.fix){tn=G.tn;clkGps(G.y,G.mo,G.d,G.h,G.m,G.s);}}ui_gps(G.fix,G.sat,G.lat,G.lon,G.kmh,G.crs);}
  if(t-lt>1000){lt=t;SystemIdleTimerReset();memset(pw,0,64);if(GetSystemPowerStatusEx(pw,1)){if(lastA==1&&pw[0]==0&&pcMode==1){pcMode=2;usbSet(1);}lastA=pw[0];}
    if(pcMode==2&&uState!=2)relaunch();}
  ui_tick();}
static u32 wnd(u32 h,u32 m,u32 w,u32 l){static u32 ps[24];static int dn;int x=(short)(l&0xFFFF),y=(short)(l>>16);
  switch(m){case 0x14:return 1;case 0x0F:BeginPaint(h,ps);EndPaint(h,ps);p_present();return 0;case 0x113:tick();return 0;
  case 0x201:dn=1;ui_down(x,y);return 0;case 0x200:if(dn)ui_move(x,y);return 0;case 0x202:if(dn){dn=0;ui_up(x,y);ui_tick();}return 0;case 2:PostQuitMessage(0);return 0;}
  return DefWindowProcW(h,m,w,l);}
int start(u32 inst){static u32 msg[8];u32 c[10],pi[4];static W me[260];static const W*const ram[]={L"\\Temp\\CRLAB.exe",L"\\Temp\\CRLAB2.exe"};
  mutex=CreateMutexW(0,0,L"CRLAB_NAVI");int dup=GetLastError()==183;GetModuleFileNameW(0,me,259);if(dup)goto fine;
  if(me[1]!='T')for(int i=0;i<2;i++)if(CopyFileW(me,ram[i],0)){CloseHandle(mutex);if(CreateProcessW(ram[i],0,0,0,0,0,0,0,0,pi))goto fine;mutex=CreateMutexW(0,0,L"CRLAB_NAVI");}
  usbSet(1);
  memset(c,0,sizeof c);c[1]=(u32)wnd;c[4]=inst;c[9]=(u32)L"CRLAB";RegisterClassW(c);
  hwnd=CreateWindowExW(8,L"CRLAB",L"CrossRoad LAB",0x90000000u,0,0,SW,SH,0,0,inst,0);if(!hwnd)goto fine;SetForegroundWindow(hwnd);
  {u32 b[16];memset(b,0,sizeof b);b[0]=40;b[1]=SW;b[2]=-SH;b[3]=1|16<<16;b[4]=3;b[10]=0xF800;b[11]=0x7E0;b[12]=0x1F;u32 dc=GetDC(hwnd);void*bits=0;memdc=CreateCompatibleDC(dc);u32 bm=CreateDIBSection(dc,b,0,&bits,0,0);ReleaseDC(hwnd,dc);if(!bm||!bits)goto fine;SelectObject(memdc,bm);fb=bits;}
  waveOutSetVolume(0,0xD000D000u);mkwav(0,880,900,0);mkwav(1,1175,2400,800);
  {u32 id,th=CreateThread(0,0,gps,0,0,&id);if(th)CloseHandle(th);}
  u32 t0=GetTickCount();ui_start();
  {static u32 ms[8];ms[0]=32;GlobalMemoryStatus(ms);wsprintfW(buf,L"DrittoLi 3.0 (CrossRoad LAB) - schermo %dx%d - mappa %d in %u ms - RAM libera %u KB - nodi %u principali %u",GetSystemMetrics(0),GetSystemMetrics(1),haveMap,GetTickCount()-t0,ms[3]>>10,Nn,oN);out(buf);}
  SetTimer(hwnd,1,40,0);
  while(GetMessageW(msg,0,0,0)>0){TranslateMessage(msg);DispatchMessageW(msg);}
fine:TerminateProcess(66,0);return 0;}
