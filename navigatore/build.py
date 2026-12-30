import subprocess as S,struct,re
B=0x10000
S.check_call('clang --target=armv4t-none-eabi -marm -O2 -ffreestanding -fshort-wchar -fno-builtin -fno-jump-tables -mfloat-abi=soft -Wall -Wno-incompatible-pointer-types -Wno-main -Wno-unused -Wno-parentheses -Wno-shift-negative-value -fwrapv -Wno-shift-op-parentheses -c ce.c -o app.o'.split())
S.check_call('ld.lld -T link.ld app.o -o app.elf'.split())
nm={};
for l in S.check_output(['llvm-nm','app.elf'],text=True).splitlines():
    p=l.split(); nm[p[-1]]=int(p[0],16)
e=open('app.elf','rb').read();ph=struct.unpack_from('<I',e,28)[0];pn=struct.unpack_from('<H',e,44)[0]
mem=bytearray(nm['bss_end']-B)
for i in range(pn):
    t,o,v,_,fs,mz,_,_=struct.unpack_from('<8I',e,ph+32*i)
    if t==1: mem[v-B:v-B+fs]=e[o:o+fs]
imp=sorted((a,n) for n,a in nm.items() if nm['iat']<=a<nm['iat_end'] and n not in('iat','iat_end'))
assert [a for a,_ in imp]==list(range(nm['iat'],nm['iat_end'],4))
al=lambda x,a:(x+a-1)//a*a
dv=nm['iat']-B; de=nm['data_end']-B; be=al(nm['bss_end']-B,0x1000)
n=len(imp); ilt=be+40; names=ilt+4*(n+1); blob=b'';th=[]
for _,nme in imp:
    th.append(names+len(blob)); s=b'\0\0'+nme.encode()+b'\0'; blob+=s+b'\0'*(len(s)%2)
dll=names+len(blob); blob+=b'COREDLL.dll\0'
T=struct.pack(f'<{n+1}I',*th,0)
idata=struct.pack('<5I',ilt,0,0,dll,dv)+b'\0'*20+T+blob
mem[dv:dv+len(T)]=T
secs=[(b'.text',0x1000,mem[0x1000:dv],dv-0x1000,0x60000020),(b'.data',dv,mem[dv:de],be-dv,0xC0000040),(b'.idata',be,idata,len(idata),0x40000040)]
size=al(be+len(idata),0x1000)
off=0x400;hdr=b'';raw=b''
for nme,va,d,vs,ch in secs:
    d=bytes(d)+b'\0'*(al(len(d),0x200)-len(d)); hdr+=struct.pack('<8sIIIIIIHHI',nme,vs,va,len(d),off,0,0,0,0,ch); raw+=d; off+=len(d)
opt=struct.pack('<HBBIIIIII',0x10b,6,0,len(secs[0][2]),len(secs[1][2]),0,nm['start']-B,0x1000,dv)
opt+=struct.pack('<IIIHHHHHHIIIIHHIIIIII',B,0x1000,0x200,4,0,0,0,4,20,0,size,0x400,0,9,0,0x40000,0x1000,0x100000,0x1000,0,16)
dd=[(0,0)]*16; dd[1]=(be,40); dd[12]=(dv,4*(n+1)); opt+=b''.join(struct.pack('<II',*x) for x in dd)
dos=b'MZ'+b'\0'*58+struct.pack('<I',0x80)+b'\0'*64
pe=dos+b'PE\0\0'+struct.pack('<HHIIIHH',0x1c0,3,0,0,0,len(opt),0x10f)+opt+hdr
open('MobileNavigator.exe','wb').write(pe+b'\0'*(0x400-len(pe))+raw); print('ok',len(pe+raw),n,'import')
