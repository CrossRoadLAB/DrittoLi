#define NOME "DrittoLi"
#define VERS "4.6"
static int vSay(const char*a,const char*b,const char*c,const char*d);
int p_say(const char*const*f,int n);u32 p_utc(void); void p_setutc(u32 t);
/* riquadro in stile Live Recording Editor: angoli stretti e bordo sottile */
static void pan(int x,int y,int w,int h,int r,u16 c){if(c==ACC||c==RED||c==GRN){rrect(x,y,w,h,3,c);return;}rrect(x,y,w,h,3,LINE_);rrect(x+1,y+1,w-2,h-2,2,c);}
/* CrossRoad LAB NAV - schermate */
enum{S_SPLASH,S_MAP,S_DEST,S_KEYS,S_LIST,S_PREV,S_SET,S_NOMAP,S_PC,S_LANG,S_HOME,S_SYS,S_CLK,S_INFO,S_GPS,S_CAL,S_TRIP};
static int scr=S_SPLASH,follow=1,navOn,dirty=1,cfgAuto=1,cfgHead=1,cfgBeep=1,cfgZoom=1,cfgSim,setPg;
/* posizione */
static int gFix,gSat,gX,gY,gKmh,gHead,gSeen;static u32 gMs;static int cfgVoice=1,clkOk,cfgSign=1,curLim,sgI=-1,sgD,sgBeep=-1;
static int dX,dY,dH; /* mostrata, animata */
static int tX,tY;static char tN[48],tC[62]; /* destinazione */
typedef struct{int x,y;char n[48],c[62];}Fav;
static struct{u32 mg;int f[8];Fav home;int nrec;Fav rec[8];int lx,ly;u32 seen,lastT;}cf;
/* impostazioni di sistema: luminosita' 1-8, volume 0-10, tono dei tasti, minuti prima di spegnere lo schermo (0 mai), apertura diretta, fuso in mezz'ore (99 = automatico) */
static int sBri=7,sVol=8,sTap,sOff,sOpen,sTz=99;
static void sApply(void){p_bright(sBri);p_vol(sVol);}
static void saveCf(void){cf.mg=0x33474643;int*f=cf.f;f[0]=cfgToll;f[1]=cfgMwy;f[2]=cfgAuto;f[3]=cfgHead;f[4]=cfgBeep;f[5]=cfgZoom;f[6]=lang;f[7]=(cfgSign?0:1)|(cfgZtl?0:2)|(cfgVoice?0:4)|(sOpen?8:0)|(sTap?16:0)|sBri<<8|(sVol+1)<<12|sOff<<16|(sTz==99?0:sTz+50)<<24;if(clkOk)cf.lastT=p_utc();cf.lx=dX;cf.ly=dY;p_save("CONFIG.DAT",&cf,sizeof cf);}
static void loadCf(void){if(p_load("CONFIG.DAT",&cf,sizeof cf)!=(int)sizeof cf||cf.mg!=0x33474643){mset(&cf,0,sizeof cf);return;}int*f=cf.f;cfgToll=f[0];cfgMwy=f[1];cfgAuto=f[2];cfgHead=f[3];cfgBeep=f[4];cfgZoom=f[5];lang=f[6]>=0&&f[6]<9?f[6]:0;cfgSign=!(f[7]&1);cfgZtl=!(f[7]&2);cfgVoice=!(f[7]&4);sOpen=f[7]>>3&1;sTap=f[7]>>4&1;{int b=f[7]>>8&15,v=f[7]>>12&15,z=f[7]>>24&127;sBri=b>0&&b<9?b:7;sVol=v>0&&v<12?v-1:8;sOff=f[7]>>16&255;sTz=z>=22&&z<=78?z-50:99;}if(cf.nrec<0||cf.nrec>8)cf.nrec=0;}
/* guida */
static u32 nIdx,nAlong,nMs;static int nOff,nLost,nMv,nBeep,arrived;static u32 simD;static char toast[120];static u32 toastT;static void say(const char*s);
static void say(const char*s){scpy(toast,_(s),120);toastT=p_ms();dirty=1;}

/* ---- icone ---- */
static void logo(int cx,int cy,int r,int t){ /* icona: riquadro a filo, playhead e percorso-onda con segnaposto */
  int k=imax(1,r/16);rrect(cx-r,cy-r,2*r,2*r,r*2/5,ACC);rrect(cx-r+k,cy-r+k,2*r-2*k,2*r-2*k,r*2/5-k,0);int R16=r*16/22;
  ln(cx,cy-r*13/20,cx,cy+r*13/20,imax(8,R16*2/3),MUT);ln(cx-r/8,cy-r*13/20,cx+r/8,cy-r*13/20,imax(8,R16*2/3),MUT);ln(cx-r/8,cy+r*13/20,cx+r/8,cy+r*13/20,imax(8,R16*2/3),MUT);
  int px=0,py=0;for(int i=0;i<=24;i++){int x=(cx-r*6/10)*16+r*16*12/10*i/24,y=cy*16+r*4+(SIN[(i*42+t)&1023]*r*5/16384)*16*(24-i+4)/280+(i>16?-(i-16)*r*16/28:0);if(i)seg(px,py,x,y,R16+4,ACC);px=x;py=y;}
  seg((cx-r*6/10)*16,cy*16+r*4,(cx-r*6/10)*16+1,cy*16+r*4,r*2,ACC);
  int X=px,Y=py-r*4;seg(X,py,X,Y,R16+4,ACC);seg(X,Y,X+1,Y,r*4,ACC);seg(X,Y,X+1,Y,r*3/2,0);}
static void icMan(int ty,int x,int y,int s,u16 c,int ex){ /* icona manovra, s=meta' lato */
#define P(a,b,c_,d) seg((x+(a)*s/10)*16,(y+(b)*s/10)*16,(x+(c_)*s/10)*16,(y+(d)*s/10)*16,s*16/8,c)
  int m=0;switch(ty){case M_L:case M_SL:case M_HL:case M_EXL:case M_KL:m=-1;break;default:m=1;}
  switch(ty){
  case M_L:case M_R:P(-4*m,9,-4*m,-2);P(-4*m,-2,8*m,-2);P(8*m,-2,3*m,-7);P(8*m,-2,3*m,3);break;
  case M_SL:case M_SR:P(-3*m,9,-3*m,1);P(-3*m,1,5*m,-8);P(5*m,-8,-2*m,-8);P(5*m,-8,5*m,-1);break;
  case M_HL:case M_HR:P(-5*m,9,-5*m,-8);P(-5*m,-8,5*m,5);P(5*m,5,5*m,-2);P(5*m,5,-2*m,5);break;
  case M_U:P(5,9,5,-5);P(5,-5,-5,-5);P(-5,-5,-5,6);P(-5,6,-9,1);P(-5,6,-1,1);break;
  case M_EXL:case M_EXR:case M_KL:case M_KR:P(-3*m,9,-3*m,-9);P(-3*m,3,6*m,-6);P(6*m,-6,0*m,-6);P(6*m,-6,6*m,0);break;
  case M_MRG:P(-6,9,0,1);P(0,1,0,-9);P(0,-9,-5,-4);P(0,-9,5,-4);P(6,9,0,1);break;
  case M_RB:{int px=0,py=0;for(int i=0;i<=16;i++){int a=i*64,qx=x*16+SIN[(a+256)&1023]*(s*6/10)/1024,qy=y*16-s*3+SIN[a&1023]*(s*6/10)/1024;if(i)seg(px,py,qx,qy,s*16/9,c);px=qx;py=qy;}P(0,5,0,10);char b[4];pn(b,ex);if(s>=14)textc(&FM,x-10,21,y-s*2/10-8,b,TXT);break;}
  case M_END:disc(x,y-s*3/10,s*6/10,c);P(-3,1,0,9);P(3,1,0,9);disc(x,y-s*3/10,s*2/10,BG);break;
  default:P(0,9,0,-9);P(0,-9,-6,-3);P(0,-9,6,-3);}
#undef P
}
static void icSearch(int x,int y,u16 c){int px=0,py=0;for(int i=0;i<=12;i++){int a=i*1024/12,qx=x*16+SIN[(a+256)&1023]*5/1024,qy=y*16+SIN[a&1023]*5/1024;if(i)seg(px,py,qx,qy,14,c);px=qx;py=qy;}ln(x+4,y+4,x+8,y+8,18,c);}
static void icGear(int x,int y,u16 c){for(int i=-1;i<2;i++){ln(x-7,y+i*6,x+7,y+i*6,14,c);disc(x+(i?3:-3),y+i*6,3,c);}}
static void icBack(int x,int y,u16 c){ln(x+3,y-7,x-4,y,20,c);ln(x-4,y,x+3,y+7,20,c);}
static void icPin(int x,int y,u16 c){disc(x,y-10,7,BG);disc(x,y-10,6,c);ln(x-3,y-6,x,y,26,c);ln(x+3,y-6,x,y,26,c);disc(x,y-10,2,BG);}
static void arrow(int x,int y,int rot,u16 c){static const short v[8]={0,-13,9,10,0,5,-9,10};int p[8],q[8];for(int i=0;i<4;i++){int a=v[2*i],b=v[2*i+1],C=SIN[(rot+256)&1023],S=SIN[rot&1023];p[2*i]=x*16+8+((a*C-b*S)>>10);p[2*i+1]=y*16+8+((a*S+b*C)>>10);a=a*13/10;b=b*13/10+(i==2?1:0);q[2*i]=x*16+8+((a*C-b*S)>>10);q[2*i+1]=y*16+8+((a*S+b*C)>>10);}
  shade(x-17,y-17,0,0,BG,0);poly(q,4,BG);poly(p,4,c);}

/* ---- cartelli stradali ---- */
static void tri(int x,int y,int r,int down,u16 c){int s=down?-1:1,p[6]={x*16,(y-r*s)*16,(x+r*7/8)*16,(y+r*s/2)*16,(x-r*7/8)*16,(y+r*s/2)*16};poly(p,3,c);for(int i=0;i<3;i++)seg(p[2*i],p[2*i+1],p[(2*i+2)%6],p[(2*i+3)%6],20,c);}
#define SRED C565(214,32,40)
#define SWHI C565(248,248,248)
/* immagine k centrata in x,y con lato s (media dei punti coperti); 0 se manca */
static int tex(int k,int x,int y,int s){if(!stx||!(stx[4]>>k&1))return 0;u16*c=(u16*)(stx+8+k*3072);u8*al=stx+8+k*3072+2048;for(int j=0;j<s;j++)for(int i=0;i<s;i++){int X=x-s/2+i,Y=y-s/2+j;if(X<0||X>=SW||Y<clT||Y>=clB)continue;int a0=i*32/s,a1=imax(a0+1,(i+1)*32/s),b0=j*32/s,b1=imax(b0+1,(j+1)*32/s);u32 R=0,Gg=0,B=0,A=0,n=0;for(int q=b0;q<b1;q++)for(int p=a0;p<a1;p++){u32 v=c[q*32+p],w=al[q*32+p];R+=(v>>11)*w;Gg+=(v>>5&63)*w;B+=(v&31)*w;A+=w;n++;}if(!A)continue;fb[Y*SW+X]=mix(fb[Y*SW+X],(u16)(R/A<<11|Gg/A<<5|B/A),(A/n+4)/8);}return 1;}
static void sLimit(int x,int y,int r,int v){if(!tex(0,x,y,2*r)){disc(x,y,r,SRED);disc(x,y,r-r/5-1,SWHI);}char b[6];pn(b,v);const Font*f=r>=20&&v<100?&FL:&FM;text(f,x-tw(f,b)/2+1,y-f->h/2,b,G_(0));}
static void sign(int ty,int v,int x,int y,int r){
  if(!(ty==4&&v&&r>=14)&&tex(ty,x,y,r>=14?32:2*r+2))return;
  switch(ty){
  case 1:rrect(x-r/2,y-r,r,2*r,3,G_(100));rrect(x-r/2+1,y-r+1,r-2,2*r-2,2,G_(0));disc(x,y-r*6/10,r/4,SRED);disc(x,y,r/4,AMB);disc(x,y+r*6/10,r/4,C565(40,190,90));break;
  case 2:{int p[16];for(int i=0;i<8;i++){int a=64+i*128;p[2*i]=x*16+8+SIN[(a+256)&1023]*r/1024;p[2*i+1]=y*16+8+SIN[a&1023]*r/1024;}poly(p,8,SRED);for(int i=0;i<8;i++)seg(p[2*i],p[2*i+1],p[(2*i+2)&15],p[(2*i+3)&15],12,SWHI);if(r>=14)text(&FS,x-12,y-6,"STOP",SWHI);break;}
  case 3:tri(x,y-r/5,r,1,SRED);tri(x,y-r/5,r*5/10,1,SWHI);break;
  case 4:if(v&&r>=14&&stx&&(stx[4]>>4&1)){sLimit(x-10,y,r,v);tex(4,x+16,y,20);break;}if(v&&r>=14){sLimit(x,y,r,v);}else{rrect(x-r,y-r*7/10,2*r,r*14/10,3,SWHI);disc(x,y,r*4/10,G_(0));disc(x,y,r/6,SWHI);}
    if(v&&r>=14){rrect(x+r-9,y+r-11,18,12,2,SWHI);disc(x+r,y+r-5,4,G_(0));disc(x+r,y+r-5,1,SWHI);}break;
  case 5:tri(x,y+r/5,r,0,SRED);tri(x,y+r/5,r*5/10,0,SWHI);ln(x-3,y+r/5-2,x+3,y+r/5+4,14,G_(0));ln(x+3,y+r/5-2,x-3,y+r/5+4,14,G_(0));break;
  case 6:disc(x,y,r,SRED);disc(x,y,r-r/5-1,SWHI);text(&FM,x-4,y-8,"\x80",G_(0));break;}}
/* piccoli sulla mappa, da vicino */
static void drSigns(void){if(!cfgSign||UPP[vz]>12||!nsg)return;int mx=1<<30,my=1<<30,Mx=0,My=0;for(int i=0;i<4;i++){int x,y;inv(i&1?SW:0,i&2?clB:clT,&x,&y);mx=imin(mx,x);my=imin(my,y);Mx=imax(Mx,x);My=imax(My,y);}
  int n=0;for(int cx=mx>>13;cx<=Mx>>13;cx++)for(int cy=my>>13;cy<=My>>13;cy++){u32 k=(u32)cx<<16|(u32)cy,a=0,z=nsg;while(a<z){u32 m=(a+z)/2;if(sgKey(sg+m)<k)a=m+1;else z=m;}
    for(;a<nsg&&sgKey(sg+a)==k&&n<40;a++){int q[2];prj(sg[a].x,sg[a].y,q);if(q[0]<0||q[0]>SW*16||q[1]<clT*16||q[1]>clB*16)continue;sign(sg[a].ty,0,q[0]/16,q[1]/16,6);n++;}}}

/* ---- formati ---- */
static char*fdist(char*p,int m){if(m<30)m=0;if(m<975)return ps(pn(p,m<300?(m+5)/10*10:(m+25)/50*50)," m");if(m<100000){p=pn(p,m/1000);*p++=lang==1||lang>6?'.':',';p=pn(p,m%1000/100);return ps(p," km");}return ps(pn(p,(m+500)/1000)," km");}
static char*ftime(char*p,int s){int m=(s+30)/60;if(m<60)return ps(pn(p,m)," min");p=ps(pn(p,m/60),"h ");return p2(p,m%60);}
static char*feuro(char*p,int milli){if(milli&&tollMode)return ps(p,_(tollMode==1?"VIGNETTA":"A PAGAMENTO"));int c=(milli+50)/100;if(!c)return ps(p,_("GRATIS"));p=ps(p,"~");p=pn(p,c/10);*p++=lang==1||lang>6?'.':',';p=pn(p,c%10);return ps(p,"0\x80");}
/* orologio: GPS o PC danno l'ora universale; il passaggio solare/legale arriva dal PC (12 anni) o dalla regola europea */
static struct{u32 mg,ts;int n,off;struct{u32 at;int off;}c[32];}ora;/* clkOk: 0 ignoto, 1 indicativo, 2 certo */
static u32 days(int y,int m,int d){y-=m<=2;int era=y/400,yo=y-era*400,dy=(153*(m+(m>2?-3:9))+2)/5+d-1;return (u32)(era*146097+yo*365+yo/4-yo/100+dy-719468);}
static void civil(u32 t,int*Y,int*M,int*D){u32 z=t/86400+719468,era=z/146097,doe=z-era*146097,yoe=(doe-doe/1460+doe/36524-doe/146096)/365,doy=doe-(365*yoe+yoe/4-yoe/100),mp=(5*doy+2)/153;*D=(int)(doy-(153*mp+2)/5+1);*M=(int)(mp<10?mp+3:mp-9);*Y=(int)(yoe+era*400)+(*M<=2);}
static u32 lastSun(int y,int m){u32 d=days(y,m,31);return (d-(d+4)%7)*86400u+3600u;}
static int tzOff(u32 t){if(sTz!=99){int Y,M,D;civil(t,&Y,&M,&D);return sTz*30+(t>=lastSun(Y,3)&&t<lastSun(Y,10)?60:0);}if(ora.mg==0x3141524Fu&&ora.n&&t<=ora.c[ora.n-1].at){int o=ora.off;for(int i=0;i<ora.n;i++)if(t>=ora.c[i].at)o=ora.c[i].off;return o;}int Y,M,D;civil(t,&Y,&M,&D);return t>=lastSun(Y,3)&&t<lastSun(Y,10)?120:60;}
static u32 loc(void){u32 t=p_utc();return t&&clkOk?t+tzOff(t)*60:0;}
static int locMin(void){u32 t=loc();return t?(int)(t/60%1440):-1;}
static void clkGps(int y,int mo,int d,int h,int m,int s){if(y<26||y>80||!mo||!d)return;u32 g=days(2000+y,mo,d)*86400u+(u32)(h*3600+m*60+s),n=p_utc();if(!clkOk||(n>g?n-g:g-n)>2)p_setutc(g);clkOk=2;}
static void clkInit(void){u32 n=p_utc();mset(&ora,0,sizeof ora);p_load("ORA.BIN",&ora,sizeof ora);if(ora.mg!=0x3141524Fu||ora.n<0||ora.n>32){ora.mg=0;ora.n=0;}
  u32 last=cf.seen>cf.lastT?cf.seen:cf.lastT;if(ora.mg&&ora.ts>cf.seen){cf.seen=ora.ts;if(n<ora.ts)p_setutc(ora.ts);clkOk=2;}else if(n>=1798000000u&&n>=last)clkOk=2;else if(last){p_setutc(last);clkOk=1;}}

/* ---- caricamento ---- */
void ui_splash(int pct,const char*msg){static u32 last;static int lp=-1;u32 t=p_ms();
  if(scr!=S_SPLASH){if(!zLd||(t-last<150&&pct<97))return;last=t;clT=0;clB=SH;pan(50,88,220,64,8,PANEL);textc(&FS,50,220,98,_("CAMBIO ZONA"),MUT);textc(&FM,50,220,112,zr[zLd-1].nm,ACC);rrect(66,134,188,10,2,G_(100));rrect(67,135,186,8,1,BG);rect(69,137,182*pct/100,4,ACC);p_present();return;}
  if(pct<100&&pct==lp&&t-last<60)return;if(pct<100&&t-last<40)return;last=t;lp=pct;
  clT=0;clB=SH;rect(0,0,SW,SH,BG);rect(0,0,SW,30,PANEL);rect(0,29,SW,1,LINE_);logo(17,15,10,0);texts(&FM,34,7,NOME,ACC,2);textr(&FS,312,9,"CrossRoad LAB " VERS,MUT);
  logo(160,74,30,(int)(t/9));
  texts(&FL,(SW-(slen(NOME)*13))/2,112,NOME,ACC,1);
  rrect(40,152,240,16,3,G_(100));rrect(41,153,238,14,2,BG);rect(43,155,234*pct/100,10,ACC);
  char b[120];textc(&FS,0,SW,176,_(msg),TXT);(void)b;textc(&FS,0,SW,222,"\xA9 2026 CrossRoad LAB",MUT);p_present();}
void ui_routing(u32 n){static u32 last;u32 t=p_ms();if(t-last<120)return;last=t;clT=0;clB=SH;pan(60,92,200,56,8,PANEL);textc(&FM,60,200,102,_("CALCOLO PERCORSO"),ACC);
  char b[80];ps(ps(pn(b,(int)n)," "),_("incroci"));textc(&FS,60,200,120,b,MUT);rect(76,138,168,3,PANEL2);int x=(t/6)%168;rect(76+x,138,imin(40,168-x),3,ACC);p_present();}

/* ---- azioni ---- */
static void busy(void){ui_routing(0);}
static void addRecent(void){Fav f;f.x=tX;f.y=tY;scpy(f.n,tN,48);scpy(f.c,tC,62);int j=0;for(int i=0;i<cf.nrec;i++)if(!(iabs(cf.rec[i].x-tX)<200&&iabs(cf.rec[i].y-tY)<200))cf.rec[j++]=cf.rec[i];if(j>7)j=7;for(int i=j;i>0;i--)cf.rec[i]=cf.rec[i-1];cf.rec[0]=f;cf.nrec=j+1;}
/* percorsi preparati con il programma per PC: PERCORSI.BIN. Ogni punto porta tempo, strada e pedaggio del tratto che lo precede */
typedef struct{int x,y;u32 t,l,c;char n[40];}TP;typedef struct{char n[40];u8 m,np,r1,r2;TP p[10];}TRP;
static TRP tr,trP[5];static int trN,trOn,trI,trPg,nTap;
static int tRead(int k,int n,TRP*o){int h=p_open("PERCORSI.BIN"),r;if(h<0)return 0;r=p_read(h,8+(u32)k*sizeof(TRP),o,n*sizeof(TRP))/(int)sizeof(TRP);p_close(h);for(int i=0;i<r;i++){o[i].n[39]=0;if(o[i].np>10)o[i].np=10;for(int j=0;j<10;j++)o[i].p[j].n[39]=0;}return r;}
static void tLoadN(void){u32 h[2];trN=0;if(p_load("PERCORSI.BIN",h,8)==8&&h[0]==0x31565243u&&h[1]<=60)trN=h[1];}
static void tPage(int p){trPg=p;for(int i=0;i<5;i++)trP[i].np=0;tRead(p*5,imin(5,trN-p*5),trP);}
static void tGoal(void){tX=tr.p[trI].x;tY=tr.p[trI].y;scpy(tN,tr.p[trI].n,48);tC[0]=0;}
/* aggiunge ai totali i tratti dopo la prossima tappa */
static void tRest(void){if(trOn)for(int k=trI+1;k<tr.np;k++)for(int j=0;j<nR;j++){R_[j].xt+=tr.p[k].t*10;R_[j].xl+=tr.p[k].l;R_[j].xc+=tr.p[k].c;}}
static void fitRoutes(void){int a=1<<30,b=1<<30,c=0,d=0;for(int r=0;r<nR;r++)for(int i=0;i<R_[r].n;i+=8){RP*p=R_[r].p+i;a=imin(a,p->x);b=imin(b,p->y);c=imax(c,p->x);d=imax(d,p->y);}
  a=imin(a,tX);b=imin(b,tY);c=imax(c,tX);d=imax(d,tY);if(trOn)for(int k=trI;k<tr.np;k++){a=imin(a,tr.p[k].x);b=imin(b,tr.p[k].y);c=imax(c,tr.p[k].x);d=imax(d,tr.p[k].y);}int z=0;while(z<NZ-1&&((c-a)/UPP[z]>SW-50||(d-b)/UPP[z]>58))z++;view((a+c)/2,(b+d)/2,z,0,160,78);}
static int nCross,rsm;static u32 rsmT; /* cambio zona durante la guida; tentativi dopo un ricalcolo fallito */
static void goPrev(int x,int y,const char*n,const char*c){trOn=tMwy=tZtl=0;tX=x;tY=y;scpy(tN,n,48);scpy(tC,c,62);busy();if(!plan(dX,dY,gKmh>8?gHead:-1,x,y,1)){say("Nessun percorso trovato");scr=S_MAP;return;}addRecent();saveCf();scr=S_PREV;fitRoutes();if(R_[0].ztl)say("Il percorso entra in una ZTL");rsm=0;dirty=1;}
static void goTrip(int k){if(!tRead(k,1,&tr)||!tr.np)return;trOn=1;trI=0;tMwy=tr.r1&1;tZtl=tr.r1>>1&1;while(trI+1<tr.np&&u2m(dist(dX,dY,tr.p[trI].x,tr.p[trI].y))<150)trI++;tGoal();busy();
  if(!plan(dX,dY,gKmh>8?gHead:-1,tX,tY,1)){trOn=0;say("Nessun percorso trovato");scr=S_MAP;return;}tRest();static const char L[]="VNE";for(int i=0;i<nR;i++)if(R_[i].lab[0]==L[tr.m%3])selR=i;scr=S_PREV;fitRoutes();rsm=0;dirty=1;}
static void startNav(void){navOn=1;nIdx=0;nAlong=0;nOff=nLost=0;nMv=1;nBeep=0;arrived=0;simD=0;nCross=rsm=0;scr=S_MAP;follow=1;nMs=p_ms();if(selR){Route t=R_[0];R_[0]=R_[selR];R_[selR]=t;selR=0;}dirty=1;}
static void stopNav(void){navOn=0;trOn=nTap=0;rsm=nCross=0;follow=1;dirty=1;}
/* z<0: ricalcolo; altrimenti entra nella zona z e prosegue verso la stessa destinazione */
static void replan(int z){if(z==-1&&!rsm)vSay("calvoice",0,0,0);if(!rsm)plM=R_[0].lab[0]=='N'?1:R_[0].lab[0]=='E'?2:0;int ok=1;if(z>=0)ok=zoneGo(z);else busy();
  if(ok&&plan(gX,gY,gKmh>8?gHead:-1,tX,tY,0)){int s=cfgSim;tRest();startNav();cfgSim=s;say(z>=0?zr[curZn].nm:z==-2?tN:"Percorso ricalcolato");}
  else{/* si riprova piu' avanti: magari la strada non c'era ancora */int k=rsm;navOn=0;nLost=nCross=nTap=0;scr=S_MAP;follow=1;if(z<0&&k<1)say("Ricalcolo non riuscito");rsm=k+1;rsmT=p_ms();if(rsm>12)rsm=trOn=0;dirty=1;}}
/* tappa raggiunta o saltata: si passa alla successiva */
static void tNext(void){if(trOn&&trI+1<tr.np){trI++;tGoal();if(cfgBeep)p_beep(1);replan(-2);}}
static void reroute(void){replan(-1);}
/* ---- voce ---- */
static const char*vMan(int ty,int ex){static const char*const x[]={"turn_exit_01","turn_exit_02","turn_exit_03","turn_exit_04","turn_exit_05","turn_exit_06","turn_exit_07","turn_exit_08","turn_exit_09","turn_exit_10","turn_exit_11","turn_exit_12"};
  switch(ty){case M_L:case M_HL:return "voice_left";case M_R:case M_HR:return "voice_right";case M_SL:return "voice_keepleftfront_s";case M_SR:return "voice_keeprightfront_s";case M_KL:return "voice_fork_left";case M_KR:return "voice_fork_right";case M_EXL:return "voice_takeleft";case M_EXR:return "voice_takeright";case M_U:return "voice_uturn";case M_RB:return x[imax(1,imin(12,ex))-1];case M_END:return "voice_end_near";case M_MRG:return "voice_continue_go_straight_s";}return 0;}
static int vSay(const char*a,const char*b,const char*c,const char*d){if(!cfgVoice)return 0;const char*f[4];int n=0;if(a)f[n++]=a;if(b)f[n++]=b;if(c)f[n++]=c;if(d)f[n++]=d;return n&&p_say(f,n);}
/* annuncio della manovra corrente; dist: indice della distanza da dire, -1 = adesso */
static int vTurn(int dist){static const char*const L[]={"turn_len_2km","turn_len_1km","turn_len_500m","turn_len_300m","turn_len_200m","turn_len_100m"};Route*r=R_;MV*m=r->m+nMv;const char*a=vMan(m->ty,m->ex),*n=0;if(!a||nMv>=r->nm)return 0;
  if(nMv+1<r->nm-1&&r->m[nMv+1].d-m->d<140)n=vMan(r->m[nMv+1].ty,r->m[nMv+1].ex);return vSay(dist<0?0:L[dist],a,n?"voice_then":0,n);}
static void vGuide(int dm){static const int D[]={2000,1000,500,300,200,100};static int lastMv=-1,said;Route*r=R_;if(nMv>=r->nm)return;if(nMv!=lastMv||nBeep==0){if(nMv!=lastMv)said=0;lastMv=nMv;if(!nBeep){nBeep=1;said=0;if(dm>2600){vSay("voice_straight_same",0,0,0);}}}
  MV*m=r->m+nMv;if(m->ty==M_MRG)return;int fast=gKmh>85,mid=gKmh>55;static const u8 pl[3][3]={{3,5,255},{2,4,255},{0,2,255}};const u8*p=pl[fast?2:mid?1:0];
  int now=imax(28,gKmh*(fast?10:7)/10);if(m->ty==M_END&&r->gz>=0)return;if(m->ty==M_END){if(dm<350&&dm>60&&!(said&8)){said|=8;vSay("voice_end_near",0,0,0);}return;}
  if(dm<=now){if(!(said&4)){said|=7;if(!vTurn(-1)&&cfgBeep)p_beep(1);}return;}
  for(int k=1;k>=0;k--){int q=D[p[k]];if(dm<=q&&!(said&(1<<k))){said|=(1<<(k+1))-1;/* distanza piu' vicina al vero */int b=0;for(int i=1;i<6;i++)if(iabs(D[i]-dm)<iabs(D[b]-dm))b=i;if(dm<now+gKmh)return;if(!vTurn(b)&&cfgBeep)p_beep(0);return;}}}
/* avanzamento lungo il percorso */
static void track(int x,int y){Route*r=R_;RP*p=r->p;int bd=1<<30,bi=0,bx=x,by=y;u32 ba=nAlong;int a=(int)nIdx-3;if(a<0)a=0;
  for(int i=a;i+1<r->n&&(p[i].d<nAlong+(nOff?6000:1500));i++){i64 dx=p[i+1].x-p[i].x,dy=p[i+1].y-p[i].y,l2=dx*dx+dy*dy,t=(i64)(x-p[i].x)*dx+(i64)(y-p[i].y)*dy;int f=t<=0||!l2?0:t>=l2?4096:(int)((t<<12)/l2);int qx=p[i].x+(int)(dx*f>>12),qy=p[i].y+(int)(dy*f>>12),d=dist(x,y,qx,qy);
    if(d<bd-20){bd=d;bi=i;bx=qx;by=qy;ba=p[i].d+(u32)((i64)(p[i+1].d-p[i].d)*f>>12);}}
  int m=u2m(bd);if(m<=55){nOff=0;nIdx=bi;nAlong=ba;gX=bx;gY=by;if(bi+1<r->n)gHead=atn2(p[bi+1].y-p[bi].y,p[bi+1].x-p[bi].x);}
  else nOff=nOff+1;
  while(nMv<r->nm-1&&r->m[nMv].d<=nAlong+4){nMv++;nBeep=0;}
  vGuide((int)(r->m[nMv].d-nAlong));
  if(r->gz>=0){GT*g=gt+r->gz;int rem=(int)(r->p[r->n-1].d-nAlong);if(rem<=imax(60,imin(900,g->back-60)))nCross=1;}
  else if(trOn&&trI+1<tr.np){if(r->p[r->n-1].d<=nAlong+35)nTap=1;}
  else if(r->p[r->n-1].d<=nAlong+25&&!arrived){arrived=1;trOn=0;gKmh=0;say("Sei arrivato!");if(!vSay("voice_reach_destination",0,0,0)&&cfgBeep)p_beep(1);}
  if(nOff>=5){nOff=0;if(cfgAuto)nLost=1;else say("Fuori percorso");}}
static void onPos(void){if(navOn&&!arrived)track(gX,gY);else if(!navOn&&gKmh>6&&haveMap){Snap s;if(nearest(gX,gY,m2u(28),gHead,&s)){gX=s.px;gY=s.py;Cell c;curLim=cell(s.ci,&c)?c.e[s.e].ms:0;}else curLim=0;}
  if(navOn){curLim=arrived?0:(int)RL(R_[0].p[nIdx]);}else if(!haveMap)curLim=0;
  sgI=-1;if(cfgSign&&haveMap&&(navOn?!arrived:gKmh>6))sgI=nextSign(gX,gY,gHead,navOn?(int)nIdx:-1,350,&sgD);
  if(sgI>=0&&sg[sgI].ty>=4&&sgI!=sgBeep){int t=sg[sgI].ty;if(t==6){static u32 lt;if(p_ms()-lt>30000){lt=p_ms();vSay("voice_reach_toll",0,0,0);}}else if(cfgBeep)p_beep(1);sgBeep=sgI;}
  {static int ov;int o=curLim&&gKmh>curLim+5;if(o&&!ov&&cfgBeep&&cfgSign)p_beep(0);ov=o;}dirty=1;}
/* dal GPS: lat/lon in milionesimi, velocita' km/h, rotta 0..359 (-1 assente) */
static int gLaE6,gLoE6;
/* satelliti in vista (GSV): numero e segnale in dB; gNm = momento dell'ultima riga valida, 0 = il ricevitore tace */
static int svN,svP[16],svS[16],gpsB;static u32 gNm,gCold;
static int svGood(int min){int n=0;for(int i=0;i<svN;i++)n+=svS[i]>=min;return n;}
static void ui_sats(int n,const int*p,const int*s){svN=imin(16,n);for(int i=0;i<svN;i++){svP[i]=p[i];svS[i]=s[i];}if(scr==S_GPS)dirty=1;}
static void ui_gps(int fix,int sat,int lat,int lon,int kmh,int crs){if(fix){gLaE6=lat;gLoE6=lon;}if(gFix!=fix||gSat!=sat)dirty=1;gFix=fix;gSat=sat;gMs=p_ms();if(!fix||!haveMap||(navOn&&cfgSim))return;int x,y;ll2u(lat,lon,&x,&y);setMpu(y);
  if(gSeen&&kmh<4&&u2m(dist(x,y,gX,gY))<18){gKmh=0;return;} /* fermo: ignora il tremolio */
  if(gSeen&&!navOn&&kmh<25){x=gX+(x-gX)*2/3;y=gY+(y-gY)*2/3;}
  gX=x;gY=y;gKmh=kmh<4?0:kmh;if(kmh>=5&&crs>=0)gHead=(crs*1024/360-256)&1023;if(!gSeen){dX=x;dY=y;dH=gHead;}gSeen=1;onPos();}
static void autoZoom(void){if(!cfgZoom||!follow)return;int z=gKmh<35?3:gKmh<65?4:gKmh<95?5:6;if(navOn&&nMv<R_[0].nm){int dm=(int)(R_[0].m[nMv].d-nAlong);if(dm<250)z=imin(z,3);if(dm<100)z=2;}vz=z;}

/* ---- disegno schermate ---- */
static int rx0,ry0;
static void drawRoute(int r,u16 c,int w){RP*p=R_[r].p;int n=R_[r].n,a[2],b[2],st=imax(1,UPP[vz]/200);if(n<2)return;prj(p[0].x,p[0].y,a);
  for(int i=1;i<n;i+=(i+st<n?st:1)){prj(p[i].x,p[i].y,b);if(i<n-1&&iabs(a[0]-b[0])+iabs(a[1]-b[1])<24)continue;seg(a[0],a[1],b[0],b[1],w,c);a[0]=b[0];a[1]=b[1];}}
static void btn(int x,int y,int w,int h,const char*s,u16 bg,u16 fg){if(!s[0])return;pan(x,y,w,h,8,bg);textc(&FM,x,w,y+(h-16)/2,_(s),fg);}
static void drawToast(void){if(!toast[0])return;if(p_ms()-toastT>3500){toast[0]=0;return;}int w=tw(&FS,toast)+20;pan((SW-w)/2,150,w,24,8,PANEL2);textc(&FS,0,SW,156,toast,AMB);}
/* ---- batteria: batP 0-100 o -1 se ignota, batC in carica ---- */
static int batP=-1,batC,batW;static u32 batT;
static u16 batCol(void){return batC?GRN:batP<=15?RED:batP<=30?AMB:TXT;}
static void bolt(int x,int y,int s,u16 c){int p[12]={(x+s*2/10)*16,(y-s)*16,(x-s*6/10)*16,(y+s*2/10)*16,(x-s/20)*16,(y+s*2/10)*16,(x-s*2/10)*16,(y+s)*16,(x+s*6/10)*16,(y-s*2/10)*16,(x+s/20)*16,(y-s*2/10)*16};poly(p,3,c);int q[6]={p[6],p[7],p[8],p[9],p[10],p[11]};poly(q,3,c);int m[8]={p[2],p[3],p[4],p[5],p[8],p[9],p[10],p[11]};poly(m,4,c);}
static void icBat(int x,int y,int w,int h){u16 k=batCol();int b=imax(1,h/12);rrect(x,y,w-b*2,h,imax(2,h/5),k);rrect(x+b,y+b,w-b*4,h-2*b,imax(1,h/5-b),BG);rect(x+w-b*2,y+h/3,b*2,h-2*(h/3),k);
  int q=(w-b*8)*imax(4,batP)/100;rect(x+2*b,y+2*b,imax(1,q),h-4*b,k);if(batC){if(h>20){bolt(x+w/2-b,y+h/2,h*7/16,BG);bolt(x+w/2-b,y+h/2,h*5/16,TXT);}else ln(x+w/2-1,y+1,x+w/2-1,y+h-2,14,BG);}}
static void ui_bat(int ac,int pct){int p=pct>100?-1:pct;if(p==batP&&ac==batC)return;if(batP>=0||batC){if(ac&&!batC){batW=1;batT=p_ms();}else if(!ac&&p>=0&&p<=15&&(batP>15||batC)){batW=2;batT=p_ms();}}batP=p;batC=ac;dirty=1;}
static void drBat(void){if(!batW)return;if(p_ms()-batT>(batW==1?3500u:8000u)){batW=0;return;}rrect(60,64,200,112,6,batCol());rrect(62,66,196,108,5,PANEL);icBat(110,82,100,44);char b[90];p2(b,0);if(batP>=0)ps(pn(b,batP),"%");else b[0]=0;char t[120];ps(ps(ps(t,_(batW==1?"Batteria in carica":"Batteria scarica")),b[0]?"  ":""),b);textc(&FS,60,200,146,t,TXT);}
static void drSpeed(int y){char b[24];int ov=cfgSign&&curLim&&gKmh>curLim+2;pan(6,y,54,40,8,PANEL);pn(b,gKmh);textc(&FL,6,54,y+1,b,ov?RED:TXT);textc(&FS,6,54,y+25,"km/h",MUT);if(!cfgSign)return;if(curLim)sLimit(82,y+20,19,curLim);
  if(sgI>=0){SG*s=sg+sgI;pan(6,y-60,54,56,8,PANEL);sign(s->ty,s->v,33,y-38,15);fdist(b,sgD);textc(&FS,6,54,y-18,b,TXT);}}
static void icVol(int x,int y,int on){int p[12]={(x-8)*16,(y-3)*16,(x-5)*16,(y-3)*16,(x)*16,(y-8)*16,(x)*16,(y+8)*16,(x-5)*16,(y+3)*16,(x-8)*16,(y+3)*16};poly(p,6,on?TXT:MUT);if(on){for(int k=0;k<2;k++){int px=0,py=0;for(int i=0;i<=6;i++){int a=(i*42-126)&1023,R=(k?9:5),qx=x*16+8+SIN[(a+256)&1023]*R/1024,qy=y*16+SIN[a]*R/1024;if(i)seg(px,py,qx,qy,14,TXT);px=qx;py=qy;}}}else{ln(x+4,y-4,x+11,y+4,18,RED);ln(x+11,y-4,x+4,y+4,18,RED);}}
static void drMap(void){Route*r=R_;clT=0;clB=SH;int top=navOn?52:0,bot=navOn?34:0;
  if(follow){autoZoom();int rot=cfgHead?(dH+256)&1023:0;view(dX,dY,vz,rot,160,cfgHead?(navOn?158:150):120);}
  clT=top;clB=SH-bot;map_draw(1);drSigns();
  if(navOn){drawRoute(0,BG,76);drawRoute(0,GRN,52);int a[2];if(nMv<r->nm){prj(r->p[r->m[nMv].pt].x,r->p[r->m[nMv].pt].y,a);if(r->m[nMv].ty!=M_END&&a[0]>-400&&a[0]<5600&&a[1]>-400&&a[1]<4200){disc(a[0]/16,a[1]/16,6,BG);disc(a[0]/16,a[1]/16,4,TXT);}}
    prj(tX,tY,a);if(a[0]>0&&a[0]<SW*16&&a[1]>0&&a[1]<SH*16)icPin(a[0]/16,a[1]/16,RED);}
  if(gSeen||navOn){int a[2];prj(dX,dY,a);if(a[0]>-500&&a[0]<5600&&a[1]>-500&&a[1]<4400)arrow(a[0]/16,a[1]/16,(dH-vrot+256)&1023,gFix||(navOn&&cfgSim)?ACC:MUT);}
  clT=0;clB=SH;char b[160],*p;
  if(navOn){MV*m=r->m+imin(nMv,r->nm-1);int dm=(int)(m->d-nAlong);rect(0,0,SW,52,PANEL);rect(0,51,SW,1,LINE_);icMan(m->ty==M_END&&r->gz>=0?M_MRG:m->ty,27,26,17,ACC,m->ex);
    fdist(b,imax(0,dm));text(&FL,56,3,b,TXT);char s[62];nameOf(m->nm,s,62);if(m->ty==M_END)scpy(s,r->gz>=0?zr[gt[r->gz].b].nm:tN,40);if(!s[0])scpy(s,_(m->ty==M_RB?"rotonda":"prosegui"),62);textn(&FM,56,29,trOn?196:258,s,MUT);if(trOn&&tr.np>1){char q[24];p=pn(q,trI+1);*p++='/';pn(p,tr.np);textr(&FM,312,29,q,ACC);}
    if(nMv+1<r->nm&&(int)(r->m[nMv+1].d-m->d)<250&&m->ty!=M_END){textr(&FS,276,8,_("poi"),MUT);icMan(r->m[nMv+1].ty,290,15,9,MUT,1);}
    rect(0,SH-34,SW,34,PANEL);rect(0,SH-34,SW,1,LINE_);u32 rem=r->p[r->n-1].d>nAlong?r->p[r->n-1].d-nAlong:0;u32 tt=r->p[imin(nIdx,r->n-1)].t&0xFFFFFF;int rs_=(int)((r->tm>tt?r->tm-tt:0)+r->xt)/10;rem+=r->xl;
    ftime(b,rs_);text(&FM,8,SH-26,b,GRN);fdist(b,(int)rem);text(&FM,88,SH-26,b,TXT);int lm=locMin();if(lm>=0){lm=(lm+(rs_+30)/60)%1440;p=p2(b,lm/60);*p++=':';p2(p,lm%60);text(&FM,176,SH-26,b,TXT);}
    btn(252,SH-29,62,24,"FINE",PANEL2,RED);if(batP>=0){pan(284,SH-55,30,18,6,PANEL);icBat(289,SH-51,20,10);}
    if(r->toll+r->xc){ps(ps(b,_("Pedaggio"))," ");feuro(b+slen(b),r->toll+r->xc);int w=tw(&FS,b)+12,x=(batP>=0?280:314)-w;pan(x,SH-55,w,18,6,PANEL);textc(&FS,x,w,SH-52,b,AMB);}
    drSpeed(SH-80);
  }else{
    pan(8,8,244,34,10,PANEL);icSearch(26,24,ACC);text(&FM,44,17,_("Dove andiamo?"),TXT);
    pan(260,8,52,34,10,PANEL);icGear(286,25,TXT);
    drSpeed(SH-46);
    u32 lt_=loc();p=b;if(lt_){int Y,M,D;civil(lt_,&Y,&M,&D);if(clkOk==1)*p++='~';p=p2(p,D);*p++='/';p=p2(p,M);*p++=' ';int lm=(int)(lt_/60%1440);p=p2(p,lm/60);*p++=':';p=p2(p,lm%60);p=ps(p,"  ");}p=ps(p,gFix?"GPS":_("GPS cerco"));p=ps(p," ");p=pn(p,gFix?gSat:svGood(1));int w=tw(&FS,b)+14,e=batP>=0?24:0;pan(SW-6-w-e,SH-23,w+e,18,6,PANEL);textc(&FS,SW-6-w-e,w,SH-20,b,gFix?GRN:AMB);if(e)icBat(SW-32,SH-19,20,10);
  }
  int by=navOn?60:52;pan(280,by,34,34,8,PANEL);ln(290,by+17,304,by+17,20,TXT);ln(297,by+10,297,by+24,20,TXT);pan(280,by+39,34,34,8,PANEL);ln(290,by+56,304,by+56,20,TXT);
  pan(6,by,34,34,8,PANEL);icVol(21,by+17,cfgVoice);if(!navOn){pan(6,by+39,34,34,8,PANEL);ln(13,by+56,23,by+47,18,TXT);ln(23,by+47,33,by+56,18,TXT);ln(16,by+55,16,by+65,18,TXT);ln(30,by+55,30,by+65,18,TXT);ln(16,by+65,30,by+65,18,TXT);}
  if(!follow){pan(280,by+78,34,34,8,ACC);arrow(297,by+97,0,BG);}
  drawToast();}
static void hdr(const char*t){rect(0,0,SW,SH,BG);rect(0,0,SW,34,PANEL);rect(0,33,SW,1,LINE_);icBack(17,17,TXT);texts(&FM,38,9,t,ACC,1);if(batP>=0){char b[8];ps(pn(b,batP),"%");icBat(292,12,20,10);textr(&FS,286,10,b,batCol());}}
static u16 tcol(int ty){return ty<=6?ACC:ty==9?TXT:AMB;}
static const char*tnm(int ty){static const char*const n[]={"citt\xE0","citt\xE0","paese","quartiere","frazione","quartiere","localit\xE0","","","via","benzina","parcheggio","ospedale","locale","spettacolo","servizio","stazione","aeroporto","turismo","negozio"};return ty<20?_(n[ty]):"";}
static void row(int y,int h,const char*n,const char*c,int ty,int x_,int y_){rect(0,y+h-1,SW,1,PANEL2);rect(10,y+h/2-3,6,6,tcol(ty));char b[64];fdist(b,u2m(dist(x_,y_,dX,dY)));int w=tw(&FS,b);textn(&FM,26,y+(h<34?1:3),SW-34,n,TXT);char s[220];ps(ps(ps(s,tnm(ty)),c[0]&&tnm(ty)[0]?" - ":""),c);textn(&FS,26,y+h-(h<34?13:15),SW-44-w,s,MUT);textr(&FS,SW-8,y+h-(h<34?13:15),b,ACC);}
static char kb[32];static int kn,kNum,lsOff,lsRec;
static void drDest(void){hdr(_("DESTINAZIONE"));pan(8,42,304,34,10,PANEL);icSearch(28,58,ACC);textn(&FM,48,51,258,_("Cerca citt\xE0, via, luogo"),MUT);
  static const char*const c[4]={"BENZINA","PARCHEGGI","LOCALI","OSPEDALI"};for(int i=0;i<4;i++){pan(8+i*77,84,73,28,8,PANEL2);textc(&FS,8+i*77,73,92,_(c[i]),TXT);}
  int y=118;if(trN){char b[80],*p;rect(0,y+29,SW,1,PANEL2);rect(10,y+12,6,6,GRN);text(&FM,26,y+6,_("Percorsi salvati"),TXT);pn(b,trN);textr(&FM,SW-24,y+6,b,GRN);ln(SW-16,y+10,SW-11,y+15,14,MUT);ln(SW-11,y+15,SW-16,y+20,14,MUT);(void)p;y+=30;}if(cf.home.n[0]){row(y,30,_("CASA"),cf.home.n,2,cf.home.x,cf.home.y);y+=30;}
  for(int i=0;i<cf.nrec&&y+30<=SH;i++,y+=30)row(y,30,cf.rec[i].n,cf.rec[i].c,9,cf.rec[i].x,cf.rec[i].y);
  if(y==118)textc(&FS,0,SW,160,_("Qui troverai le destinazioni recenti"),MUT);}
static const char*const KR[2][3]={{"QWERTYUIOP","ASDFGHJKL'","ZXCVBNM"},{"1234567890","-/.,'","      "}};
static int kHi=-1,kPend;static u32 kT,kD;static Res dR;static int dRok; /* tasto premuto, ricerca da avviare; risultato sotto il dito */
void p_part(int x,int y,int w,int h);
static void kBar(void){rect(0,0,SW,32,PANEL);icBack(17,16,TXT);text(&FM,38,8,kb,TXT);if((p_ms()/500)&1)rect(39+kn*8,7,2,18,ACC);if(!kn)text(&FM,42,8,_("es. Roma Padova"),G_(80));if(kPend||ss.st)rect(0,30,kPend||!ss.ni?24:imax(24,SW*ss.i0/ss.ni),2,ACC);}
static void kRes(void){rect(0,32,SW,73,BG);int n=imin(nrs,2);for(int i=0;i<n;i++)row(32+i*36,36,rs[i].n,rs[i].c,rs[i].ty,rs[i].x,rs[i].y);if(!n&&!((kPend||ss.st)&&kn>1))textc(&FS,0,SW,60,_(kn>1?"Nessun risultato":"Scrivi citt\xE0, via o locale"),MUT);}
/* tasti: 0-29 lettere, 30 numeri, 31 cancella, 32 spazio */
static void kKey(int k,int on,int*r){if(k<30){int w=k/10,i=k%10;const char*q=KR[kNum][w];int x=i*32+(w==2?32:0)+1,y=106+w*33;r[0]=x;r[1]=y;r[2]=30;r[3]=31;if(i>=slen(q)||q[i]==' '){r[2]=0;return;}rect(x,y,30,31,BG);pan(x,y,30,31,5,on?ACC:PANEL);char s[2]={q[i],0};textc(&FM,x,30,y+8,s,on?INK:TXT);return;}
  static const short b[3][4]={{1,172,30,31},{257,172,62,31},{1,206,190,32}};const short*q=b[k-30];for(int i=0;i<4;i++)r[i]=q[i];rect(r[0],r[1],r[2],r[3],BG);btn(r[0],r[1],r[2],r[3],k==30?(kNum?"AB":"12"):k==31?"CANC":"SPAZIO",on?ACC:k==32?PANEL:PANEL2,on?INK:k==30?ACC:k==31?TXT:MUT);}
static void kLst(void){rect(194,206,125,32,BG);btn(194,206,125,32,"RISULTATI",nrs>2?ACC:PANEL2,nrs>2?INK:MUT);}
static void drKeys(void){int r[4];rect(0,0,SW,SH,BG);kBar();kRes();for(int k=0;k<33;k++)kKey(k,k==kHi,r);kLst();}
static void kShow(int k,int on){int r[4];if(dirty||batW)return;kKey(k,on,r);if(r[2])p_part(r[0],r[1],r[2],r[3]);}
static void kTop(int all){if(dirty||batW)return;kBar();if(all){kRes();kLst();p_part(194,206,125,32);}p_part(0,0,SW,all?105:32);}
static int kAt(int x,int y){if(y<105)return -1;int r=imin(3,(y-105)/33);if(r==3)return x<192?32:-1;if(r==2&&x<32)return 30;if(r==2&&x>=256)return 31;int i=(x-(r==2?32:0))/32;const char*q=KR[kNum][r];return i>=0&&i<slen(q)&&q[i]!=' '?r*10+i:-1;}
/* il tasto agisce appena lo si tocca; la ricerca parte quando ci si ferma un attimo */
static void kDo(int k){int ch=1;if(k==30){kNum^=1;kHi=-1;dirty=1;return;}if(k==31){if(!kn)return;kb[--kn]=0;}else if(k==32){if(!kn||kn>=26||kb[kn-1]==' ')return;kb[kn++]=' ';kb[kn]=0;ch=0;}else if(kn<26){kb[kn++]=KR[kNum][k/10][k%10];kb[kn]=0;}else return;
  if(ch){ss.st=0;kPend=1;kT=p_ms();if(kn<2){kPend=0;sStart(kb,dX,dY);kTop(1);return;}}kTop(!ch);}
static void drList(void){char b[100];ps(ps(pn(b,nrs)," "),_("RISULTATI"));hdr(b);for(int i=0;i<5&&lsOff+i<nrs;i++){Res*r=rs+lsOff+i;row(34+i*34,34,r->n,r->c,r->ty,r->x,r->y);}
  if(!nrs)textc(&FM,0,SW,110,_("Nessun risultato"),MUT);if(lsOff)btn(8,206,148,30,"PRECEDENTI",PANEL2,TXT);if(lsOff+5<nrs)btn(164,206,148,30,"ALTRI",PANEL2,TXT);}
static void drTrip(void){char b[100],*p;hdr(_("PERCORSI SALVATI"));for(int i=0;i<5;i++){TRP*q=trP+i;if(!q->np)continue;int y=34+i*34;u32 t=0,l=0;for(int k=0;k<q->np;k++){t+=q->p[k].t;l+=q->p[k].l;}rect(0,y+33,SW,1,PANEL2);rect(10,y+14,6,6,GRN);textn(&FM,26,y+3,SW-34,q->n,TXT);
    p=ftime(b,(int)t);p=ps(p,"  ");p=fdist(p,(int)l);if(q->np>1){p=ps(p,"  ");p=ps(ps(p,_("tappe"))," ");pn(p,q->np-1);}textn(&FS,26,y+19,SW-40,b,MUT);}
  if(trPg)btn(8,206,148,30,"PRECEDENTI",PANEL2,TXT);if(trPg*5+5<trN)btn(164,206,148,30,"ALTRI",PANEL2,TXT);}
static void drPrev(void){clT=30;clB=122;map_draw(1);for(int i=0;i<nR;i++)if(i!=selR){drawRoute(i,BG,56);drawRoute(i,G_(112),36);}{Route*r=R_+selR;if(r->gz>=0){int a[2],b[2];prj(r->p[r->n-1].x,r->p[r->n-1].y,a);prj(tX,tY,b);for(int k=0;k<24;k+=2)seg(a[0]+(b[0]-a[0])*k/24,a[1]+(b[1]-a[1])*k/24,a[0]+(b[0]-a[0])*(k+1)/24,a[1]+(b[1]-a[1])*(k+1)/24,36,GRN);}if(trOn){int a[2],b[2];prj(tX,tY,a);for(int q=trI+1;q<tr.np;q++){prj(tr.p[q].x,tr.p[q].y,b);for(int k=0;k<24;k+=2)seg(a[0]+(b[0]-a[0])*k/24,a[1]+(b[1]-a[1])*k/24,a[0]+(b[0]-a[0])*(k+1)/24,a[1]+(b[1]-a[1])*(k+1)/24,30,G_(150));disc(b[0]/16,b[1]/16,5,BG);disc(b[0]/16,b[1]/16,3,ACC);a[0]=b[0];a[1]=b[1];}}}drawRoute(selR,BG,70);drawRoute(selR,GRN,48);
  int a[2];prj(R_[selR].p[0].x,R_[selR].p[0].y,a);disc(a[0]/16,a[1]/16,6,BG);disc(a[0]/16,a[1]/16,4,TXT);prj(tX,tY,a);icPin(a[0]/16,a[1]/16,RED);clT=0;clB=SH;
  rect(0,0,SW,30,PANEL);icBack(17,15,TXT);char b[140];if(trOn)ps(b,tr.n);else ps(ps(ps(b,tN),tC[0]?", ":""),tC);textn(&FM,38,7,276,b,TXT);rect(0,122,SW,118,BG);rect(0,122,SW,25,PANEL);rect(0,122,SW,1,LINE_);{u32 t=R_[selR].toll+R_[selR].xc;if(t){text(&FM,10,127,_("Pedaggio"),TXT);feuro(b,t);textr(&FM,310,127,b,AMB);}else textc(&FM,0,SW,127,_("Percorso senza pedaggi"),GRN);}
  for(int i=0;i<nR;i++){int x=4+i*105,s=i==selR;Route*r=R_+i;pan(x,150,102,54,3,s?ACC:PANEL);if(s)rrect(x+1,151,100,52,2,PANEL2);{char q[60];ps(ps(q,_(r->lab)),r->ztl?" ZTL":"");textc(&FS,x,102,154,q,r->ztl?AMB:s?ACC:MUT);}ftime(b,(r->tm+r->xt)/10);textc(&FM,x,102,166,b,TXT);fdist(b,r->len+r->xl);int w=tw(&FS,b);text(&FS,x+7,186,b,MUT);feuro(b,r->toll+r->xc);textr(&FS,x+96,186,b,r->toll+r->xc?AMB:GRN);(void)w;}
  if(trOn)btn(4,208,312,30,"AVVIA",ACC,INK);else{btn(4,208,70,30,"CASA",PANEL,TXT);btn(78,208,238,30,"AVVIA",ACC,INK);}drawToast();}
enum{I_TOLL,I_MWY,I_ZTL,I_AUTO,I_HEAD,I_ZOOM,I_SIGN,I_VOICE,I_BEEP,I_SIM,I_LANG,I_BRI,I_VOL,I_TAP,I_OFF,I_CLK,I_CAL,I_PC,I_OPEN,I_INFO,I_GPS,I_RST,I_QUIT};
static const char*const SN[]={"Evita pedaggi","Evita autostrade","Evita ZTL","Ricalcolo automatico","Mappa nel senso di marcia","Zoom automatico","Cartelli e limiti","Voce","Avvisi sonori","Simula il percorso",
  "Lingua","Luminosit\xE0","Volume","Tono dei tasti","Spegni lo schermo","Data e ora","Calibra lo schermo","Modalit\xE0 PC (USB)","Apri subito il navigatore","Info di sistema","Satelliti GPS","Ripristina impostazioni","Chiudi l'app"};
static const u8 LNAV[]={I_TOLL,I_MWY,I_ZTL,I_AUTO,I_HEAD,I_ZOOM},LSYS[]={I_LANG,I_BRI,I_VOL,I_TAP,I_OFF,I_CLK,I_PC,I_OPEN,I_CAL,I_INFO,I_GPS,I_RST,I_SIGN,I_VOICE,I_BEEP,I_SIM,I_QUIT};
static int setN(void){return scr==S_SYS?(int)sizeof LSYS:(int)sizeof LNAV;}
static int setId(int row){int k=setPg*6+row;return row<0||row>5||k>=setN()?-1:(scr==S_SYS?LSYS:LNAV)[k];}
static int*setv(int i){switch(i){case I_TOLL:return &cfgToll;case I_MWY:return &cfgMwy;case I_AUTO:return &cfgAuto;case I_HEAD:return &cfgHead;case I_ZOOM:return &cfgZoom;case I_VOICE:return &cfgVoice;case I_BEEP:return &cfgBeep;case I_SIGN:return &cfgSign;case I_ZTL:return &cfgZtl;case I_SIM:return &cfgSim;case I_TAP:return &sTap;case I_OPEN:return &sOpen;}return 0;}
static u32 rstT;
static void drSet(void){hdr(_(scr==S_SYS?"IMPOSTAZIONI":"NAVIGATORE"));char b[100];for(int i=0;i<6;i++){int k=setId(i),y=36+i*28;if(k<0)break;int st=k==I_BRI||k==I_VOL;textn(&FM,12,y+6,st?170:264,_(SN[k]),k==I_RST&&rstT?AMB:TXT);rect(8,y+27,SW-16,1,PANEL2);int*v=setv(k);
    if(st){int n=k==I_BRI?8:10,q=k==I_BRI?sBri:sVol;pan(188,y+2,30,24,4,PANEL2);ln(198,y+14,208,y+14,20,TXT);pan(284,y+2,30,24,4,PANEL2);ln(294,y+14,304,y+14,20,TXT);ln(299,y+9,299,y+19,20,TXT);for(int j=0;j<n;j++)rect(224+j*56/n,y+8,56/n-2,12,j<q?ACC:PANEL2);}
    else if(v||k==I_PC){int on=v?*v:p_usb();pan(292,y+5,18,18,3,on?ACC:PANEL2);if(on){ln(297,y+14,300,y+17,18,BG);ln(300,y+17,306,y+10,18,BG);}}
    else{ln(301,y+9,306,y+14,14,MUT);ln(306,y+14,301,y+19,14,MUT);
      if(k==I_LANG)textr(&FM,292,y+6,NAT[lang],ACC);if(k==I_OFF){if(sOff)ps(pn(b,sOff)," min");else ps(b,_("mai"));textr(&FM,292,y+6,b,ACC);}
      if(k==I_CLK){u32 t=loc();if(t){int m=(int)(t/60%1440);char*p=p2(b,m/60);*p++=':';p2(p,m%60);textr(&FM,292,y+6,b,ACC);}}}}
  if(scr==S_SET){btn(8,206,304,30,"TORNA ALLA HOME",ACC,INK);return;}
  ps(ps(ps(b,mReg)," "),mDate);textn(&FS,8,209,156,b,MUT);textn(&FS,8,223,156,"\xA9 OpenStreetMap",MUT);int np=(setN()+5)/6;btn(170,210,142,26,setPg==np-1?"INDIETRO":"ALTRO",PANEL2,TXT);}
/* ---- schermata principale: due tasti, come nel vecchio menu ---- */
static void drHome(void){rect(0,0,SW,SH,BG);rect(0,0,SW,34,PANEL);rect(0,33,SW,1,LINE_);logo(19,17,11,0);texts(&FM,38,9,NOME,ACC,1);char b[80],*p;
  {u32 t=loc();if(t){int m=(int)(t/60%1440);p=p2(b,m/60);*p++=':';p2(p,m%60);textr(&FM,batP>=0?284:312,9,b,TXT);}if(batP>=0)icBat(290,12,22,11);}
  for(int k=0;k<2;k++){int x=12+k*152,cx=x+72;rrect(x,52,144,136,8,LINE_);rrect(x+1,53,142,134,7,PANEL);
    if(!k){int q[8]={cx*16,70*16,(cx+27)*16,130*16,cx*16,117*16,(cx-27)*16,130*16};for(int i=0;i<4;i++)seg(q[2*i],q[2*i+1],q[(2*i+2)%8],q[(2*i+3)%8],40,TXT);ln(cx,84,cx,107,36,GRN);}
    else for(int i=0;i<3;i++){int y=80+i*21,o=i==1?13:-13;ln(cx-29,y,cx+29,y,36,TXT);disc(cx+o,y,9,PANEL);disc(cx+o,y,7,i==1?GRN:TXT);}
    textc(&FM,x,144,154,_(k?"IMPOSTAZIONI":"NAVIGATORE"),TXT);}
  if(haveMap)ps(ps(ps(b,mReg),"  "),mDate);else ps(b,_("NESSUNA MAPPA"));textn(&FS,14,206,170,b,haveMap?MUT:AMB);p=ps(b,gFix?"GPS ":_("GPS cerco"));if(gFix)pn(p,gSat);textr(&FS,306,206,b,gFix?GRN:MUT);drawToast();}
/* ---- data e ora ---- */
static int ck[5]; /* ora, minuti, giorno, mese, anno */
static void ckLoad(void){u32 t=loc();if(!t)t=1798628400u;int Y,M,D;civil(t,&Y,&M,&D);ck[0]=(int)(t/3600%24);ck[1]=(int)(t/60%60);ck[2]=D;ck[3]=M;ck[4]=Y;}
static int mdays(int m,int y){return m==2?(y%4?28:29):m==4||m==6||m==9||m==11?30:31;}
static void drClk(void){hdr(_("DATA E ORA"));char b[40];static const char*const N[]={"Ora","Minuti","Giorno","Mese","Anno"};
  for(int i=0;i<5;i++){int x=6+i*62;textc(&FS,x,60,42,_(N[i]),MUT);pan(x,58,58,30,6,PANEL2);ln(x+24,73,x+34,73,20,TXT);ln(x+29,68,x+29,78,20,TXT);if(i==4)pn(b,ck[4]);else p2(b,ck[i]);textc(&FL,x,58,96,b,ACC);pan(x,126,58,30,6,PANEL2);ln(x+24,141,x+34,141,20,TXT);}
  textn(&FM,8,176,130,_("Fuso orario"),TXT);pan(144,168,34,30,4,PANEL2);ln(156,183,166,183,20,TXT);pan(280,168,34,30,4,PANEL2);ln(292,183,302,183,20,TXT);ln(297,178,297,188,20,TXT);
  if(sTz==99)ps(b,_("automatico"));else{int a=iabs(sTz);char*p=ps(b,sTz<0?"UTC-":"UTC+");p=pn(p,a/2);if(a&1)ps(p,":30");}textc(&FM,180,98,176,b,ACC);
  btn(8,206,304,30,"SALVA",ACC,INK);}
static void ckAdd(int i,int d){static const int lo[]={0,0,1,1,2024},hi[]={23,59,31,12,2060};ck[i]+=d;if(ck[i]>hi[i])ck[i]=lo[i];if(ck[i]<lo[i])ck[i]=hi[i];int m=mdays(ck[3],ck[4]);if(ck[2]>m)ck[2]=i==2&&d<0?m:i==2?1:m;}
static void ckSave(void){u32 L=(u32)days(ck[4],ck[3],ck[2])*86400u+(u32)ck[0]*3600u+(u32)ck[1]*60u;u32 t=L-(u32)(tzOff(L-3600)*60);p_setutc(t);clkOk=2;cf.seen=t<cf.seen?t:cf.seen;saveCf();}
/* ---- informazioni ---- */
static void drInfo(void){hdr(_("INFO DI SISTEMA"));char b[160],*p;static const char*const N[]={"Versione","Sistema","Mappa","Posizione","Batteria","Memoria libera"};for(int i=0;i<6;i++){int y=42+i*32;textn(&FS,12,y+8,110,_(N[i]),MUT);rect(8,y+29,SW-16,1,PANEL2);b[0]=0;
    switch(i){case 0:ps(b,"DrittoLi " VERS);break;case 1:p_info(0,b);break;case 2:if(haveMap){p=ps(ps(ps(b,mReg)," "),mDate);if(nz>1){p=ps(p," +");pn(p,nz-1);}}else ps(b,_("NESSUNA MAPPA"));break;
    case 3:if(gSeen){for(int k=0;k<2;k++){int v=k?gLoE6:gLaE6;p=k?ps(b+slen(b),"  "):b;if(v<0){*p++='-';v=-v;}p=pn(p,v/1000000);*p++='.';int f=v%1000000/10;for(int z=10000;z;z/=10){*p++=(char)('0'+f/z%10);}*p=0;}}else ps(b,_("GPS cerco"));break;
    case 4:if(batP>=0){p=ps(pn(b,batP),"%");if(batC)ps(ps(p,"  "),_("in carica"));}else ps(b,"-");break;case 5:p_info(1,b);}
    textn(&FM,128,y+6,184,b,TXT);}}
static void drGps(void){hdr(_("SATELLITI GPS"));u32 t=p_ms();int data=gNm&&t-gNm<6000,cold=gCold&&t-gCold<5000;const char*m=cold?"Riavvio il GPS":!data?"Il ricevitore non risponde":gFix?"Posizione trovata":svGood(1)?"Ricevo, calcolo la posizione":"Nessun satellite: serve il cielo aperto";
  textc(&FM,0,SW,42,_(m),cold||!data?AMB:gFix?GRN:TXT);
  int n=imin(12,svN),w=24,x0=(SW-12*w)/2;for(int i=0;i<12;i++){int x=x0+i*w;rrect(x+3,68,w-6,78,2,PANEL);if(i<n){int s=imin(50,svS[i]),hh=s*78/50;if(s)rrect(x+3,68+78-hh,w-6,hh,2,s>=30?GRN:s>=20?AMB:G_(110));char b[8];pn(b,svP[i]);textc(&FS,x,w,149,b,s?TXT:MUT);if(s){pn(b,s);textc(&FS,x,w,s>40?68+78-hh+2:68+78-hh-14,b,s>40?BG:TXT);}}}
  char b[80],*p=ps(ps(b,_("In vista"))," ");p=pn(p,svN);p=ps(ps(ps(p,"   "),_("con segnale"))," ");p=pn(p,svGood(1));p=ps(ps(ps(p,"   "),_("usati"))," ");pn(p,gFix?gSat:0);textc(&FS,0,SW,167,b,MUT);
  textc(&FS,0,SW,184,_("La prima volta pu\xF2 volerci un quarto d'ora"),MUT);btn(8,204,304,32,"RIAVVIA IL GPS",ACC,INK);}
/* ---- calibrazione: l'app corregge da se' i tocchi, senza toccare il driver. x' = (a*x+b*y+c)/65536, y' = (d*x+e*y+f)/65536 */
static struct{u32 mg;int m[6];}tc={0x31434C43u,{65536,0,0,0,65536,0}},tcO;
static int cSt,cErr,cN,cX,cY,cWait,cDot,cDx,cDy,cP[4][2];static u32 cT,tDn;
static const short CT[5][2]={{24,24},{296,24},{296,216},{24,216},{160,120}};
static void tFix(int*x,int*y){int a=*x,b=*y,*m=tc.m;*x=imax(0,imin(SW-1,(int)(((i64)m[0]*a+(i64)m[1]*b+m[2]+32768)>>16)));*y=imax(0,imin(SH-1,(int)(((i64)m[3]*a+(i64)m[4]*b+m[5]+32768)>>16)));}
static void tLoad(void){static struct{u32 mg;int m[6];}q;if(p_load("TOCCO.DAT",&q,sizeof q)==(int)sizeof q&&q.mg==tc.mg&&q.m[0]>30000&&q.m[0]<140000&&q.m[4]>30000&&q.m[4]<140000)mcpy(tc.m,q.m,sizeof q.m);}
static void calGo(int wait){mcpy(&tcO,&tc,sizeof tc);cSt=cErr=cN=cDot=0;cWait=wait;cT=p_ms();scr=S_CAL;dirty=1;}
static void calEnd(int ok){if(ok){int s=p_save("TOCCO.DAT",&tc,sizeof tc);say(s?"Schermo calibrato":"Salvataggio non riuscito");}else mcpy(&tc,&tcO,sizeof tc);scr=S_SYS;dirty=1;}
/* minimi quadrati sui 4 punti; 0 se i tocchi non tornano */
static int calFit(void){int mx=0,my=0;for(int i=0;i<4;i++){mx+=cP[i][0];my+=cP[i][1];}i64 A=0,B=0,C=0,P[2]={0,0},Q[2]={0,0};for(int i=0;i<4;i++){i64 x=4*cP[i][0]-mx,y=4*cP[i][1]-my;A+=x*x;B+=x*y;C+=y*y;for(int k=0;k<2;k++){int t=CT[i][k]-(k?120:160);P[k]+=x*t;Q[k]+=y*t;}}
  i64 D=A*C-B*B;if(D<=0)return 0;D>>=12;if(!D)return 0;static int m[6];for(int k=0;k<2;k++){int a=(int)(((P[k]*C-Q[k]*B)>>4)*1024/D),b=(int)(((Q[k]*A-P[k]*B)>>4)*1024/D);m[3*k]=a;m[3*k+1]=b;m[3*k+2]=(k?120:160)*65536-(int)(((i64)a*mx+(i64)b*my)/4);}
  if(m[0]<39000||m[0]>110000||m[4]<39000||m[4]>110000||iabs(m[1])>20000||iabs(m[3])>20000)return 0;
  for(int i=0;i<4;i++)for(int k=0;k<2;k++){int v=(int)(((i64)m[3*k]*cP[i][0]+(i64)m[3*k+1]*cP[i][1]+m[3*k+2])>>16);if(iabs(v-CT[i][k])>12)return 0;}
  mcpy(tc.m,m,sizeof m);return 1;}
static void calTouch(int ev,int x,int y){cT=p_ms();if(cWait){if(ev==2)cWait=0;return;}
  if(cSt>=5){int a=x,b=y;tFix(&a,&b);cDot=1;cDx=a;cDy=b;dirty=1;if(ev==2&&b<34&&a<44)calEnd(0);else if(ev==2&&b>=196){if(a<156){mcpy(&tc,&tcO,sizeof tc);cSt=cErr=cDot=0;}else calEnd(1);}return;}
  if(ev==0){cN=0;cX=cY=0;}if(ev<2||!cN){cX+=x;cY+=y;cN++;}dirty=1;if(ev<2)return;int a=(cX+cN/2)/cN,b=(cY+cN/2)/cN;cN=0;
  if(cSt<4){cErr=0;cP[cSt][0]=a;cP[cSt][1]=b;if(++cSt==4&&!calFit()){cSt=0;cErr=1;}return;}
  tFix(&a,&b);if(iabs(a-160)>14||iabs(b-120)>14){mcpy(&tc,&tcO,sizeof tc);cSt=0;cErr=1;}else{cSt=5;cDot=0;}}
static void drCal(void){rect(0,0,SW,SH,BG);char b[24],*p;if(cSt>=5){hdr(_("CALIBRA LO SCHERMO"));textc(&FM,0,SW,64,_("Prova a toccare lo schermo"),TXT);textc(&FS,0,SW,86,_("Il segno deve stare sotto il dito"),MUT);btn(8,204,146,30,"RIFAI",PANEL2,TXT);btn(160,204,152,30,"SALVA",ACC,INK);if(cDot){ln(cDx-14,cDy,cDx+14,cDy,20,GRN);ln(cDx,cDy-14,cDx,cDy+14,20,GRN);disc(cDx,cDy,4,GRN);}return;}
  int x=CT[cSt][0],y=CT[cSt][1],on=cN>0;u16 k=on?GRN:ACC;for(int i=0;i<4;i++)if(i<cSt)disc(CT[i][0],CT[i][1],3,GRN);disc(x,y,15,k);disc(x,y,13,BG);ln(x-20,y,x-5,y,18,k);ln(x+5,y,x+20,y,18,k);ln(x,y-20,x,y-5,18,k);ln(x,y+5,x,y+20,18,k);disc(x,y,on?4:2,k);
  int o=cSt==4?-74:0;textc(&FM,0,SW,92+o,_("CALIBRA LO SCHERMO"),ACC);textc(&FM,0,SW,114+o,_("Tocca il centro del bersaglio"),TXT);if(cErr)textc(&FS,0,SW,cSt==4?178:138,_("Non era precisa: riproviamo"),AMB);
  p=pn(b,cSt+1);p=ps(p,"/5");textc(&FS,0,SW,cSt==4?160:156,b,MUT);int q=(int)(p_ms()-cT)/1000;if(q>12){char c[120];p=ps(ps(c,_("Si annulla tra"))," ");p=pn(p,imax(0,30-q));ps(p," s");textc(&FS,0,SW,cSt==4?194:174,c,MUT);}}
static void sReset(void){cfgToll=cfgMwy=cfgSim=0;cfgAuto=cfgHead=cfgZoom=cfgVoice=cfgBeep=cfgSign=cfgZtl=1;sBri=7;sVol=8;sTap=sOff=sOpen=0;sTz=99;sApply();saveCf();say("Impostazioni ripristinate");}
static void drLang(void){hdr(_("LINGUA"));for(int i=0;i<9;i++){int x=8+i%2*154,y=42+i/2*39,s=i==lang;pan(x,y,i==8?304:150,34,3,s?ACC:PANEL2);textc(&FM,x,i==8?304:150,y+9,NAT[i],s?BG:TXT);}}
static void drNo(void){hdr(_("NESSUNA MAPPA"));logo(160,86,22,0);textc(&FM,0,SW,126,_("Collega il navigatore al PC"),TXT);textc(&FS,0,SW,148,_("e avvia \"Aggiorna mappe\""),MUT);btn(40,176,240,34,"MODALIT\xC0 PC",ACC,INK);}
/* cavo: curva tra PC e navigatore, k da 0 a 64 */
static void cavo(int k,int*x,int*y){*x=146+66*k/64;*y=77-(SIN[(k*16)&1023]*11>>14);}
static int pcPh; /* fase della modalita' PC, scritta in piccolo per le foto */
static void drPc(void){rect(0,0,SW,SH,BG);{char v[12];ps(pn(ps(ps(v,VERS),"-"),pcPh),"");textr(&FS,316,3,v,G_(70));}int t=(int)(p_ms()/120);
  /* computer */
  rrect(36,24,104,72,5,TXT);rrect(38,26,100,68,4,BG);rrect(42,30,92,60,2,PANEL);rect(80,96,16,8,G_(120));rrect(64,103,48,4,2,TXT);
  logo(88,49,13,0);rrect(56,72,64,9,2,G_(100));rrect(57,73,62,7,1,BG);rect(59,75,58*(t%16+1)/16,3,ACC);
  /* navigatore */
  rrect(218,42,72,58,7,TXT);rrect(220,44,68,54,6,PANEL2);rrect(225,49,58,44,2,BG);
  ln(230,86,244,74,14,G_(70));ln(244,74,280,80,14,G_(70));ln(252,50,248,92,14,G_(70));ln(234,90,244,74,26,GRN);ln(244,74,258,72,26,GRN);ln(258,72,268,62,26,GRN);icPin(268,62,RED);
  /* cavo e dati che scorrono */
  {int x0,y0,x,y;cavo(0,&x0,&y0);for(int k=2;k<=64;k+=2){cavo(k,&x,&y);ln(x0,y0,x,y,26,G_(90));x0=x;y0=y;}for(int q=0;q<3;q++){cavo((t*4+q*22)%64,&x,&y);disc(x,y,3,GRN);}rrect(138,72,11,10,2,ACC);rrect(209,72,11,10,2,ACC);}
  textc(&FL,0,SW,118,_("MODALIT\xC0 PC"),ACC);textc(&FS,0,SW,144,_("Collega il cavo e apri sul PC"),MUT);textc(&FS,0,SW,159,"\"Aggiorna mappe\"",ACC);btn(40,181,240,34,"TORNA AL NAVIGATORE",ACC,INK);textc(&FS,0,SW,222,_(pcPh==5?"Il disco non compare? Tocca qui":"riparte da solo quando stacchi il cavo"),pcPh==5?AMB:MUT);}
static void ui_draw(void){clT=0;clB=SH;switch(scr){case S_MAP:drMap();break;case S_DEST:drDest();break;case S_KEYS:drKeys();break;case S_LIST:drList();break;case S_PREV:drPrev();break;case S_SET:case S_SYS:drSet();drawToast();break;case S_HOME:drHome();break;case S_CLK:drClk();break;case S_INFO:drInfo();break;case S_GPS:drGps();break;case S_CAL:drCal();break;case S_TRIP:drTrip();break;case S_NOMAP:drNo();break;case S_PC:drPc();break;case S_LANG:drLang();break;}if(scr!=S_CAL)drBat();p_present();}

/* ---- tocco ---- */
static int dnx,dny,drag,lx_,ly_;
static u32 idT;static int dark;
static void wake(void){idT=p_ms();if(dark){dark=0;p_bright(sBri);}}
static void ui_down(int x,int y){if(dark){wake();drag=1;return;}idT=p_ms();tDn=idT|1;if(scr==S_CAL){drag=0;calTouch(0,x,y);return;}tFix(&x,&y);if(sTap)p_beep(2);dnx=lx_=x;dny=ly_=y;drag=0;if(batW)return;dRok=0;if(scr==S_KEYS){if(y>=105){int k=kAt(x,y);if(k>=0){kHi=k;kD=idT;kShow(k,1);kDo(k);}}else if(y>=32&&(y-32)/36<imin(nrs,2)){dR=rs[(y-32)/36];dRok=1;}}else if(scr==S_LIST&&y>=34&&y<204&&lsOff+(y-34)/34<nrs){dR=rs[lsOff+(y-34)/34];dRok=1;}}
static void ui_move(int x,int y){if(scr==S_CAL){calTouch(1,x,y);return;}tFix(&x,&y);if(iabs(x-dnx)+iabs(y-dny)>24)tDn=0;if(scr!=S_MAP&&scr!=S_PREV)return;if(!drag&&iabs(x-dnx)+iabs(y-dny)<14)return;if(scr==S_MAP&&!drag&&(dny<52||dny>SH-34))return;if(scr==S_PREV&&(dny<30||dny>122))return;drag=1;int a,b,c,d;inv(lx_,ly_,&a,&b);inv(x,y,&c,&d);vx+=a-c;vy+=b-d;if(scr==S_MAP)follow=0;lx_=x;ly_=y;dirty=1;}
static int in(int x,int y,int a,int b,int w,int h){return x>=a&&x<a+w&&y>=b&&y<b+h;}
static void openKeys(void){kn=0;kb[0]=0;kNum=0;kPend=0;kHi=-1;sNew();sPub();scr=S_KEYS;}
static void ui_up(int x,int y){tDn=0;if(scr==S_CAL){if(drag)drag=0;else calTouch(2,x,y);return;}tFix(&x,&y);if(scr==S_KEYS&&!drag&&!batW&&dny>=105){int h=kHi;kHi=-1;if(h>=0){kShow(h,0);return;}if(dnx>=192&&y>=200&&nrs){lsOff=0;lsRec=0;scr=S_LIST;dirty=1;}return;}dirty=1;if(drag){drag=0;return;}if(batW){batW=0;return;}
  switch(scr){
  case S_MAP:{int by=navOn?60:52;if(in(x,y,0,by-2,46,40)){cfgVoice^=1;if(!cfgVoice)p_say(0,0);say(cfgVoice?"Voce attivata":"Voce disattivata");if(cfgVoice&&navOn)vTurn(-1);saveCf();return;}if(in(x,y,274,by,46,36)){cfgZoom=0;if(vz)vz--;return;}if(in(x,y,274,by+38,46,36)){cfgZoom=0;if(vz<NZ-1)vz++;return;}if(!follow&&in(x,y,274,by+76,46,38)){follow=1;cfgZoom=1;return;}
    if(!navOn&&in(x,y,150,SH-32,170,32)){gpsB=S_MAP;scr=S_GPS;return;}
    if(!navOn&&in(x,y,0,by+37,46,40)){saveCf();scr=S_HOME;return;}
    if(navOn&&y<52&&trOn&&trI+1<tr.np){static u32 q;if(q&&p_ms()-q<4000){q=0;nTap=1;}else{q=p_ms()|1;say("Tocca ancora per saltare la tappa");}return;}
    if(navOn){if(in(x,y,246,SH-34,74,34)){stopNav();say("Guida terminata");}return;}
    if(y<46){scr=x<256?S_DEST:S_SET;setPg=0;}return;}
  case S_DEST:if(y<36){scr=S_MAP;return;}if(y<80){openKeys();return;}if(y<114){static const u8 t[4]={10,11,13,12};int k=imin(3,(x-6)/77);busy();nearPoi(t[k],dX,dY);lsOff=0;lsRec=1;scr=S_LIST;return;}
    {int i=(y-118)/30;if(y<118)return;if(trN){if(!i){tPage(0);scr=S_TRIP;return;}i--;}if(cf.home.n[0]){if(!i){goPrev(cf.home.x,cf.home.y,cf.home.n,cf.home.c);return;}i--;}if(i>=0&&i<cf.nrec){Fav f=cf.rec[i];goPrev(f.x,f.y,f.n,f.c);}}return;
  case S_KEYS:if(y<32){if(x<44)scr=S_DEST;return;}if(dRok&&y<105)goPrev(dR.x,dR.y,dR.n,dR.c);return;
  case S_LIST:if(y<34){scr=lsRec?S_DEST:S_KEYS;return;}if(y<204){if(dRok)goPrev(dR.x,dR.y,dR.n,dR.c);return;}if(x<160&&lsOff)lsOff-=5;else if(x>=160&&lsOff+5<nrs)lsOff+=5;return;
  case S_TRIP:if(y<34){scr=S_DEST;return;}if(y<204){int i=(y-34)/34;if(trP[i].np)goTrip(trPg*5+i);return;}if(x<160&&trPg)tPage(trPg-1);else if(x>=160&&trPg*5+5<trN)tPage(trPg+1);return;
  case S_PREV:if(y<30){scr=trOn?S_TRIP:S_DEST;trOn=tMwy=tZtl=0;return;}if(y>=148&&y<206){int i=(x-4)/105;if(i<nR)selR=i;return;}if(y>=206){if(x<76&&!trOn){cf.home.x=tX;cf.home.y=tY;scpy(cf.home.n,tN,48);scpy(cf.home.c,tC,62);saveCf();say("Salvata come CASA");}else startNav();}return;
  case S_HOME:if(y>=196&&x>=170){gpsB=S_HOME;scr=S_GPS;return;}if(y>=46&&y<194){if(x<160)scr=haveMap?S_MAP:S_NOMAP;else{scr=S_SYS;setPg=0;rstT=0;}}return;
  case S_SET:case S_SYS:if(y<34){saveCf();rstT=0;scr=scr==S_SYS?S_HOME:haveMap?S_MAP:S_NOMAP;return;}if(y>=205){rstT=0;if(scr==S_SET){saveCf();scr=S_HOME;return;}if(x>=160)setPg=(setPg+1)%((setN()+5)/6);return;}{int k=setId((y-36)/28);if(k<0)return;int*v=setv(k);if(k!=I_RST)rstT=0;
    if(v){*v^=1;saveCf();return;}
    switch(k){case I_LANG:scr=S_LANG;break;case I_BRI:case I_VOL:{int d=x<180?0:x<236?-1:x>=270?1:0;if(k==I_BRI)sBri=imax(1,imin(8,sBri+d));else sVol=imax(0,imin(10,sVol+d));sApply();if(k==I_VOL&&d)p_beep(0);saveCf();break;}
    case I_OFF:sOff=sOff==0?1:sOff==1?2:sOff==2?5:sOff==5?10:0;saveCf();break;case I_CLK:ckLoad();scr=S_CLK;break;case I_INFO:scr=S_INFO;break;case I_GPS:gpsB=S_SYS;scr=S_GPS;break;
    case I_RST:if(rstT&&p_ms()-rstT<6000){rstT=0;sReset();}else{rstT=p_ms();say("Tocca ancora per confermare");}break;
    case I_PC:p_action(0);break;case I_CAL:saveCf();calGo(0);break;case I_QUIT:p_action(2);break;}}return;
  case S_CLK:if(y<34){scr=S_SYS;return;}if(y>=204){ckSave();scr=S_SYS;return;}if(y>=164&&y<202){int d=x>=140&&x<186?-1:x>=274?1:0;if(d){if(sTz==99)sTz=2;else{sTz+=d;if(sTz<-24||sTz>28)sTz=99;}}return;}{int i=imin(4,imax(0,(x-6)/62));if(y>=54&&y<92)ckAdd(i,1);else if(y>=122&&y<160)ckAdd(i,-1);}return;
  case S_INFO:if(y<34)scr=S_SYS;return;
  case S_GPS:if(y<34){scr=gpsB;return;}if(y>=200){gCold=p_ms();svN=0;p_gps();}return;
  case S_LANG:if(y<34){scr=S_SYS;return;}{int r=(y-42)/39,i=r>=4?8:r*2+(x>=160);if(y>=42&&r<5){lang=i;saveCf();scr=S_SYS;}}return;
  case S_NOMAP:if(y<34){scr=S_HOME;}else if(y>170)p_action(0);return;
  case S_PC:if(pcPh==5&&y>=218)p_action(5);else if(y>176&&y<218)p_action(3);return;}}

/* ---- ciclo ---- */
static void ui_tick(void){static u32 last,lt;u32 t=p_ms();
  if(navOn&&cfgSim&&!arrived){u32 dt=t-lt;if(dt>1000)dt=1000;Route*r=R_;RP*p=r->p;int v=60;{u32 i=nIdx;if(i+1<(u32)r->n&&RT(p[i+1])>RT(p[i]))v=(int)((p[i+1].d-p[i].d)*36/(RT(p[i+1])-RT(p[i])));v=imax(15,imin(130,v));}
    gKmh=v;simD+=(u32)v*dt/36*3;u32 m=simD/100;u32 i=nIdx;while(i+2<(u32)r->n&&p[i+1].d<=m)i++;if(m>r->len)m=r->len;int L=(int)(p[i+1].d-p[i].d),f=L>0?imin(4096,(int)((i64)((int)m-(int)p[i].d)*4096/L)):0;
    gX=p[i].x+(int)((i64)(p[i+1].x-p[i].x)*f>>12);gY=p[i].y+(int)((i64)(p[i+1].y-p[i].y)*f>>12);gSeen=1;gHead=atn2(p[i+1].y-p[i].y,p[i+1].x-p[i].x);onPos();}
  lt=t;if(nCross){int g=R_[0].gz;nCross=0;if(navOn&&g>=0)replan(gt[g].b);}if(nTap){nTap=0;if(navOn)tNext();}if(nLost){nLost=0;if(navOn)reroute();}
  if(rsm&&!navOn&&haveMap&&scr==S_MAP&&t-rsmT>5000)replan(-1);
  /* senza guida: la zona segue la posizione, o il punto che si guarda se si sposta la mappa */
  if(nz>1&&haveMap&&!navOn&&!drag&&(scr==S_MAP||scr==S_HOME)){static u32 zt;static int zw,zk;if(t-zt>1500){zt=t;int f=follow||scr==S_HOME;if(!f||gSeen){int z=zoneBest(f?gX:vx,f?gY:vy,curZn);if(z!=curZn&&z==zw){if(++zk>=(f?2:1)){zk=0;if(zoneGo(z))say(zr[z].nm);dirty=1;}}else zk=0;zw=z;}}}
  if(scr==S_KEYS){if(kHi==31&&t-kD>450){kD+=90;kDo(31);}if(kPend&&t-kT>=180){kPend=0;sStart(kb,dX,dY);if(!ss.st)kTop(1);}}
  if((scr==S_KEYS||(scr==S_LIST&&!lsRec))&&ss.st){int r=sRun(30);if(r||!ss.st){if(scr==S_KEYS)kTop(1);else dirty=1;}}
  if(t-last<120)return;last=t;
  if(gSeen){int ex=gX-dX,ey=gY-dY,h=adiff(gHead,dH);if(ex||ey||h){if(iabs(ex)>20000||iabs(ey)>20000){dX=gX;dY=gY;}else{dX+=ex/3;dY+=ey/3;if(iabs(ex)<6)dX=gX;if(iabs(ey)<6)dY=gY;}dH=(dH+(iabs(h)<4?h:h/3))&1023;if(scr==S_MAP)dirty=1;}}
  {static u32 ok;static int fatto;if(gFix||svGood(26)<4)ok=t;else if(!fatto&&t-ok>240000){fatto=1;gCold=t;p_gps();}}
  if(toast[0]&&t-toastT>3500){toast[0]=0;dirty=1;}
  if(scr==S_KEYS){static u32 bl;if((t/500)!=bl||ss.st){bl=t/500;kTop(0);}}
  if(!sOff||navOn||scr==S_PC||batW){if(dark||navOn)wake();}else if(!dark&&t-idT>(u32)sOff*60000u){dark=1;p_bright(0);}
  if(scr==S_HOME||scr==S_SYS||scr==S_INFO||scr==S_GPS){static u32 m;u32 q=scr==S_GPS?1000:5000;if(t/q!=m){m=t/q;dirty=1;}if(toast[0])dirty=1;}
  /* se i tocchi sono cosi' sballati da non riuscire a usare i menu: dito fermo 8 secondi nella schermata principale */
  if(scr==S_HOME&&tDn&&t-tDn>8000){tDn=0;batW=0;calGo(1);}
  if(scr==S_CAL){static u32 m;if(t-cT>30000)calEnd(0);else if(t/500!=m){m=t/500;dirty=1;}}
  if(scr==S_PC||batW)dirty=1;
  if(dirty){dirty=0;ui_draw();}}
static void ui_pc(void){scr=S_PC;loadCf();tLoad();dirty=1;ui_draw();}
static void ui_start(void){scr=S_SPLASH;loadCf();tLoad();tLoadN();loadZones();if(nz>1&&cf.lx)curZn=zoneBest(cf.lx,cf.ly,0);sApply();clkInit();ui_splash(1,"avvio");int ok=load();ui_splash(97,"preparo i percorsi");if(ok&&!rtInit())ok=0;ui_splash(100,"pronto");if(!ok){haveMap=0;scr=S_NOMAP;}else{gX=dX=cf.lx?cf.lx:mX;gY=dY=cf.lx?cf.ly:mY;scr=S_MAP;vz=4;}if(!sOpen)scr=S_HOME;dirty=1;}
