import re,io,tarfile,glob,math
from fontTools.ttLib import TTFont
from PIL import Image,ImageDraw,ImageFont
t=tarfile.open(glob.glob('fontsource-jetb*.tgz')[0])
def ttf(w,sub='latin'):
    f=TTFont(io.BytesIO(t.extractfile(f'package/files/jetbrains-mono-{sub}-{w}-normal.woff2').read())); f.flavor=None; n=f'jb{w}{sub}.ttf'; f.save(n); return n
CJ='/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc'
IDX={ImageFont.truetype(CJ,12,index=i).getname()[0]:i for i in range(10)}
rows=[l.rstrip('\n').split('|') for l in open('lingue.txt',encoding='utf-8') if l.strip() and l[0]!='#']
for r in rows: assert len(r)==9,r
NAT=['Italiano','English','Español','Français','Deutsch','Português','Русский','中文','日本語']
ext={}; order=[]
def enc(s,l):
    o=[]
    for c in s:
        if c=='€': o.append(128)
        elif 32<=ord(c)<127 or 160<=ord(c)<256: o.append(ord(c))
        else:
            k=(c,l if l in(7,8) and ord(c)>0x2e80 else 6)
            if k not in ext: ext[k]=len(order); order.append(k)
            i=ext[k]; o+= [1,33+i//200,33+i%200]
    return '"'+''.join('\\%03o'%b if b<32 or b>126 or b in(34,92,63) else chr(b) for b in o)+'"'
o=['/* generato: tabelle, caratteri (JetBrains Mono e Noto Sans CJK, licenza OFL) e testi in 9 lingue */']
o.append('static const short SIN[1024]={'+','.join(str(round(16384*math.sin(i*2*math.pi/1024))) for i in range(1024))+'};')
o.append('static const short ATN[257]={'+','.join(str(round(math.atan(i/256)*1024/(2*math.pi))) for i in range(257))+'};')
tr='static const char*const TR[][9]={'+',\n'.join('{'+','.join(enc(s,l) for l,s in enumerate(r))+'}' for r in rows)+'};\n#define NTR %d'%len(rows)
nat='static const char*const NAT[9]={'+','.join(enc(s,l) for l,s in enumerate(NAT))+'};'
chars=[chr(c) for c in range(32,127)]+['€']+[chr(c) for c in range(160,256)]
wide=[1 if ord(c)>0x2e80 else 0 for c,_ in order]
o.append('static const unsigned char XW[]={'+','.join(map(str,wide))+'};\n#define NX %d'%len(order))
def bake(im):
    px=list(im.tobytes()); w,h=im.size; d=[]
    for y in range(h):
        r=px[y*w:(y+1)*w]
        for x in range(0,w,2): d.append((r[x]*15+127)//255<<4|(r[x+1]*15+127)//255)
    return d
fs=[]
for nm,w,adv,h in(('S',700,6,12),('M',700,8,16),('L',800,12,23)):
    f=ImageFont.truetype(ttf(w),adv/0.6); a,d=f.getmetrics(); top=round((h-(a+d))/2); fc=ImageFont.truetype(ttf(w,'cyrillic'),adv/0.6); data=[]
    for c in chars:
        im=Image.new('L',(adv,h),0); ImageDraw.Draw(im).text((0,top),c,font=f,fill=255); data+=bake(im)
    xd=[]; xo=[]
    sz={'S':12,'M':15,'L':21}[nm]
    cj={7:ImageFont.truetype(CJ,sz,index=IDX['Noto Sans CJK SC']),8:ImageFont.truetype(CJ,sz,index=IDX['Noto Sans CJK JP'])}
    for (c,l),wd in zip(order,wide):
        W=adv*(1+wd); im=Image.new('L',(W,h),0); D=ImageDraw.Draw(im)
        if wd: D.text((W/2,h/2),c,font=cj[l],fill=255,anchor='mm') if ord(c)<0x3000 or True else 0
        else: D.text((0,top),c,font=fc,fill=255)
        xo.append(len(xd)); xd+=bake(im)
    o.append(f'static const unsigned char F{nm}_D[]={{'+','.join(map(str,data))+'};'); o.append(f'static const unsigned char F{nm}_X[]={{'+','.join(map(str,xd))+'};'); o.append(f'static const unsigned F{nm}_O[]={{'+','.join(map(str,xo))+'};'); fs.append((nm,adv,h))
o.append('typedef struct{int w,h;const unsigned char*d,*x;const unsigned*o;}Font;')
for n,a,h in fs: o.append(f'static const Font F{n}={{{a},{h},F{n}_D,F{n}_X,F{n}_O}};')
o+= [tr,nat]; open('tab.h','w').write('\n'.join(o)); print('glifi extra',len(order),'testi',len(rows),{k:v for k,v in IDX.items() if 'Mono' not in k})
