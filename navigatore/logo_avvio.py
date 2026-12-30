import re,struct,subprocess
from PIL import Image,ImageDraw,ImageFont
# solo tre valori: nero, bianco pieno, grigio scuro uniforme (barra). Nessuna sfumatura: all'accensione i mezzi toni vengono falsati
S=88; s=open('loghi/svg/drittoli_marchio.svg').read()
barra=re.search(r'<path d="M110 45v130M97 45h26M97 175h26"[^>]*/>',s).group()
def r(x,n):
    open('/tmp/x.svg','w').write(x); subprocess.check_call(['rsvg-convert','-w',str(S*8),'-h',str(S*8),'/tmp/x.svg','-o','/tmp/x.png']); b=Image.new('RGB',(S*8,S*8),(0,0,0)); i=Image.open('/tmp/x.png').convert('RGBA'); b.paste(i,(0,0),i); return b.convert('L').resize((S,S),Image.BOX)
bianco=r(s.replace(barra,''),0).point(lambda v:255 if v>=112 else 0)
grigio=r('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 220 220" width="220" height="220">'+barra.replace('#7B7B7B','#FFFFFF')+'</svg>',1).point(lambda v:255 if v>=128 else 0)
im=Image.new('RGB',(320,240),(0,0,0)); p=((320-S)//2,38); im.paste((66,65,66),p,grigio); im.paste((255,255,255),p,bianco)
d=ImageDraw.Draw(im); d.fontmode='1'
def t(x,y,sz,f): F=ImageFont.truetype(f,sz); w=d.textlength(x,font=F); d.text(((320-w)//2,y),x,font=F,fill=(255,255,255))
t('DrittoLi',132,32,'jb800latin.ttf'); t('© 2026 CrossRoad LAB',204,16,'jb800latin.ttf')
print(im.getcolors())
px=im.load(); rows=b''.join(struct.pack('<H',(px[x,y][0]>>3)<<11|(px[x,y][1]>>2)<<5|px[x,y][2]>>3) for y in range(239,-1,-1) for x in range(320))
hd=struct.pack('<IiiHHIIiiII',56,320,240,1,16,3,len(rows),2835,2835,0,0)+struct.pack('<4I',0xF800,0x7E0,0x1F,0)
open('LOGO.BMP','wb').write(b'BM'+struct.pack('<IHHI',14+len(hd)+len(rows),0,0,14+len(hd))+hd+rows); im.save('pc/logo_avvio/riserva_24bit/LOGO.BMP')
j=Image.open('LOGO.BMP').convert('RGB'); print(j.size,j.getcolors()); j.resize((960,720),0).save('m.png')
