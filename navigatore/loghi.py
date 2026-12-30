import subprocess,math,os
from PIL import Image,ImageDraw,ImageFont
T,M,G,R,A,K,P,L='#F5F1F5','#7B7B7B','#5AD88A','#FF4A4A','#FFB84A','#080808','#121212','#2C2C2C'
# tutte su griglia 48x48, tratto 3, estremi tondi: stessa mano del logo
def g(s): return f'<g fill="none" stroke="{T}" stroke-width="3" stroke-linecap="round" stroke-linejoin="round">{s}</g>'
bat=lambda c,w,x='':f'<g fill="none" stroke="{c}" stroke-width="3" stroke-linejoin="round" stroke-linecap="round"><rect x="5" y="14" width="34" height="20" rx="4"/><path d="M43.5 21v6"/></g><rect x="9.5" y="18.5" width="{w}" height="11" rx="1" fill="{c}"/>'+x
dot=lambda x,y,r,c:f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}"/>'
I={
'naviga':g('<path d="M24 5 38 41 24 33 10 41Z"/>')+f'<path d="M24 12v18" stroke="{G}" stroke-width="3" stroke-linecap="round"/>',
'cerca':g('<circle cx="21" cy="21" r="13"/><path d="m31 31 11 11"/>'),
'destinazione':f'<path d="M24 44C16 33 11 27 11 19a13 13 0 0 1 26 0c0 8-5 14-13 25Z" fill="none" stroke="{R}" stroke-width="3" stroke-linejoin="round"/>'+dot(24,19,4.5,T),
'percorso':f'<path d="M10 38C22 38 12 24 24 24S26 10 36 10" fill="none" stroke="{G}" stroke-width="4" stroke-linecap="round"/>'+dot(10,38,5,T)+dot(38,10,6,T)+dot(38,10,2.4,K),
'mappa':g('<path d="M6 12 18 7l12 5 12-5v29l-12 5-12-5-12 5Z"/><path d="M18 7v29M30 12v29"/>'),
'casa':g('<path d="M6 23 24 7l18 16"/><path d="M11 20v21h26V20"/>')+f'<path d="M24 41V30" stroke="{G}" stroke-width="5" stroke-linecap="round"/>',
'preferiti':g('<path d="m24 6 5.6 11.8 12.9 1.7-9.5 8.9 2.4 12.8L24 34.900l-11.400 6.300 2.400-12.800-9.500-8.900 12.900-1.700Z"/>'),
'impostazioni':g('<path d="M7 12h34M7 24h34M7 36h34"/>')+dot(16,12,5,T)+dot(32,24,5,G)+dot(16,36,5,T),
'voce':g('<path d="M7 19h7l10-9v28l-10-9H7Z"/><path d="M31 18a9 9 0 0 1 0 12M36 12a17 17 0 0 1 0 24"/>'),
'voce_spenta':g('<path d="M7 19h7l10-9v28l-10-9H7Z"/>')+f'<path d="m31 18 11 12M42 18 31 30" stroke="{R}" stroke-width="3" stroke-linecap="round"/>',
'carburante':g('<path d="M9 42V10a4 4 0 0 1 4-4h12a4 4 0 0 1 4 4v32M6 42h26M14 12h10v8H14Z"/><path d="M29 24h3a3 3 0 0 1 3 3v7a3.500 3.500 0 0 0 7 0V18l-6-6"/>'),
'ricarica_elettrica':g('<rect x="9" y="6" width="20" height="36" rx="4"/><path d="M29 24h3a3 3 0 0 1 3 3v7a3.500 3.500 0 0 0 7 0V21M38 14v7h7v-7"/>')+f'<path d="m20 14-6 11h9l-5 10" fill="none" stroke="{G}" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/>',
'parcheggio':g('<rect x="6" y="6" width="36" height="36" rx="8"/><path d="M19 35V14h7a6.500 6.500 0 0 1 0 13h-7"/>'),
'ristorante':g('<path d="M11 6v10a5 5 0 0 0 10 0V6M16 6v36M33 42V6c-5 3-7 9-7 18h7"/>'),
'hotel':g('<path d="M5 10v30M5 34h38v6M43 34v-6a6 6 0 0 0-6-6H20v12"/>')+dot(12.5,25,4,T),
'pedaggio':g('<path d="M5 10h38M10 10v32h12V10M15 18h2M6 42h20"/><path d="M29 42V27"/>')+f'<path d="M29 30h14" stroke="{A}" stroke-width="4" stroke-linecap="round"/>',
'ztl':f'<circle cx="24" cy="24" r="18" fill="none" stroke="{R}" stroke-width="4"/><text x="24" y="29.500" text-anchor="middle" font-family="JetBrains Mono" font-weight="800" font-size="15" fill="{T}">ZTL</text>',
'pc':g('<rect x="5" y="7" width="38" height="26" rx="4"/><path d="M24 33v7M15 41h18"/>')+f'<path d="M24 13v12m-5-5 5 5 5-5" fill="none" stroke="{G}" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/>',
'usb':g('<path d="M24 41V9m-5 5 5-6 5 6M24 34l-10-6v-6M24 29l10-6v-5"/>')+dot(24,41,4,T)+dot(14,20,3.600,G)+f'<rect x="30.500" y="12" width="7" height="7" rx="1" fill="{G}"/>',
'scheda_sd':g('<path d="M10 6h20l8 8v24a4 4 0 0 1-4 4H14a4 4 0 0 1-4-4Z"/><path d="M17 13v6M23 13v6M29 15v4"/>'),
'gps':g('<circle cx="24" cy="24" r="12"/><path d="M24 4v8M24 36v8M4 24h8M36 24h8"/>')+dot(24,24,4.500,G),
'batteria':bat(T,20),
'batteria_in_carica':bat(G,20,f'<path d="m25 12-8 13h8l-3 11 9-14h-8Z" fill="{T}" stroke="{K}" stroke-width="2" stroke-linejoin="round"/>'),
'batteria_scarica':bat(R,4),
'avviso':f'<path d="M24 7 43 40H5Z" fill="none" stroke="{A}" stroke-width="3" stroke-linejoin="round"/><path d="M24 19v9" stroke="{T}" stroke-width="3.500" stroke-linecap="round"/>'+dot(24,34,2.200,T),
}
def svg(n,b,w=48,h=48): open(f'loghi/svg/{n}.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}">{b}</svg>\n')
def png(n,s,o=None): subprocess.check_call(['rsvg-convert','-h',str(s),f'loghi/svg/{n}.svg','-o',o or f'loghi/png/{n}.png'])
# marchio: riproduce la formula di logo() in ui.c, r=100
r=100; cx=cy=110; pts=[]
for i in range(25):
    x=cx-60+120*i/24; y=cy+25+math.sin(i*42*2*math.pi/1024)*5*r*(28-i)/280-max(0,i-16)*r/28
    pts.append((x,y))
d='M'+' '.join(f'{x:.1f} {y:.1f}' for x,y in pts); X,Y=pts[-1]
segno=f'<rect x="13" y="13" width="194" height="194" rx="38" fill="#000" stroke="{T}" stroke-width="6"/><path d="M110 45v130M97 45h26M97 175h26" stroke="{M}" stroke-width="7" stroke-linecap="round" fill="none"/><path d="{d}" fill="none" stroke="{T}" stroke-width="10.500" stroke-linecap="round" stroke-linejoin="round"/>{dot(50,135,13,T)}<path d="M{X:.1f} {Y:.1f}v-25" stroke="{T}" stroke-width="10.500" stroke-linecap="round"/>{dot(round(X,1),round(Y-25,1),25,T)}{dot(round(X,1),round(Y-25,1),9.500,K)}'
svg('drittoli_marchio',segno,220,220)
def nome(c,c2): return f'<g transform="translate(10 10) scale(.82)">{segno}</g><text x="215" y="108" font-family="JetBrains Mono" font-weight="800" font-size="86" letter-spacing="1" fill="{c}">DrittoLi</text><text x="219" y="152" font-family="JetBrains Mono" font-weight="700" font-size="25" fill="{c2}">CrossRoad LAB</text>'
svg('drittoli_logo_chiaro',nome(T,M),650,200); svg('drittoli_logo_scuro',nome('#121212','#666666'),650,200)
for n,b in I.items(): svg(n,b); png(n,256)
png('drittoli_marchio',512); png('drittoli_logo_chiaro',400); png('drittoli_logo_scuro',400)
# foglio riassuntivo
f=lambda s:ImageFont.truetype('jb700latin.ttf',s); C=5; cw,ch=240,190; rows=(len(I)+C-1)//C; o=Image.new('RGB',(C*cw+40,300+rows*ch+20),K); D=ImageDraw.Draw(o)
l=Image.open('loghi/png/drittoli_logo_chiaro.png'); l=l.resize((l.width*210//l.height,210),1); o.paste(l,(30,40),l)
b=Image.new('RGB',(400,150),'white'); s=Image.open('loghi/png/drittoli_logo_scuro.png'); s=s.resize((370,370*s.height//s.width),1); b.paste(s,(15,18),s); o.paste(b,(C*cw+40-430,70))
for i,n in enumerate(I):
    x,y=20+i%C*cw,290+i//C*ch; D.rounded_rectangle((x+6,y+6,x+cw-6,y+ch-6),8,fill=P,outline=L); m=Image.open(f'loghi/png/{n}.png').resize((96,96),1); o.paste(m,(x+cw//2-48,y+28),m); t=n.replace('_',' '); w=D.textlength(t,font=f(15)); D.text((x+cw/2-w/2,y+146),t,font=f(15),fill=M)
o.save('loghi/foglio_loghi.png')

for a,b in(('ce_av3','avvio'),('ce_av2','collegamento_pc')): Image.open(f'shots/{a}.png').save(f'loghi/schermate/{b}.png')
Image.open('pc/sd/WELCOME_320X240.BMP').convert('RGB').save('loghi/schermate/schermata_iniziale.png')
for a,b in(('0_n','batteria_in_carica'),('0_o','batteria_scarica')): Image.open(f'shots/{a}.ppm').save(f'loghi/schermate/{b}.png')
