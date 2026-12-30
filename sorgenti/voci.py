"""Voci sintetiche (eSpeak NG) per le lingue senza registrazioni nel navigatore originale."""
import ctypes, espeakng_loader, os, wave, array
E=ctypes.CDLL(espeakng_loader.get_library_path()); buf=bytearray()
CB=ctypes.CFUNCTYPE(ctypes.c_int,ctypes.POINTER(ctypes.c_short),ctypes.c_int,ctypes.c_void_p)
@CB
def cb(w,n,e):
    if w and n>0: buf.extend(ctypes.string_at(w,n*2))
    return 0
sr=E.espeak_Initialize(1,0,os.fsencode(espeakng_loader.get_data_path()),0); print('Hz',sr); E.espeak_SetSynthCallback(cb)
Q=[100,200,300,400,500]
T={'ru':('ru',165,{'l':'поверните налево','r':'поверните направо','sl':'держитесь левее','sr':'держитесь правее','fl':'на развилке налево','fr':'на развилке направо','kl':'съезжайте налево','kr':'съезжайте направо','u':'развернитесь','st':'продолжайте движение прямо','same':'двигайтесь по этой дороге','then':'затем','slip':'съезжайте на примыкающую дорогу','near':'вы приближаетесь к месту назначения','end':'вы прибыли','toll':'впереди пункт оплаты','cal':'маршрут перестраивается','m':'через %d метров','km1':'через один километр','km2':'через два километра','x':'на кольце, %s съезд','ord':'первый второй третий четвёртый пятый шестой седьмой восьмой девятый десятый одиннадцатый двенадцатый'.split()}),
 'zh':('cmn',170,{'l':'左转','r':'右转','sl':'靠左前方行驶','sr':'靠右前方行驶','fl':'走左侧岔路','fr':'走右侧岔路','kl':'从左侧出口驶出','kr':'从右侧出口驶出','u':'请掉头','st':'继续直行','same':'沿当前道路行驶','then':'然后','slip':'进入匝道','near':'即将到达目的地','end':'已到达目的地','toll':'前方到达收费站','cal':'正在重新计算路线','m':'前方%d米','km1':'前方一公里','km2':'前方两公里','x':'进入环岛，从第%s个出口驶出','ord':'一 二 三 四 五 六 七 八 九 十 十一 十二'.split()}),
 'ja':('ja',165,{'l':'ひだりに まがります','r':'みぎに まがります','sl':'ななめ ひだりです','sr':'ななめ みぎです','fl':'ひだりの みちに すすみます','fr':'みぎの みちに すすみます','kl':'ひだりの でぐちです','kr':'みぎの でぐちです','u':'ゆーたーんして ください','st':'ちょくしんです','same':'このまま みちなりです','then':'そのさき','slip':'そくどうに はいります','near':'まもなく もくてきちです','end':'もくてきちに つきました','toll':'このさき りょうきんじょです','cal':'るーとを さいけんさくします','m':'%s めーとるさき','km1':'いち きろめーとるさき','km2':'に きろめーとるさき','x':'ろーたりーを %sばんめの でぐちです','ord':'いち に さん よん ご ろく なな はち きゅう じゅう じゅういち じゅうに'.split(),'num':dict(zip(Q,('ひゃく','にひゃく','さんびゃく','よんひゃく','ごひゃく')))})}
F={'l':'voice_left','r':'voice_right','sl':'voice_keepleftfront_s','sr':'voice_keeprightfront_s','fl':'voice_fork_left','fr':'voice_fork_right','kl':'voice_takeleft','kr':'voice_takeright','u':'voice_uturn','st':'voice_continue_go_straight_s','same':'voice_straight_same','then':'voice_then','slip':'moveintosliproad','near':'voice_end_near','end':'voice_reach_destination','toll':'voice_reach_toll','cal':'calvoice'}
def say(txt,out):
    buf.clear(); b=txt.encode(); E.espeak_Synth(b,len(b)+1,0,0,0,1,None,None); E.espeak_Synchronize()
    s=array.array('h',bytes(buf)); k=sr/16000; o=array.array('h',(s[min(len(s)-1,int(i*k))] if k==1 else (lambda p,f:int(s[p]*(1-f)+s[min(p+1,len(s)-1)]*f))(int(i*k),i*k%1) for i in range(int(len(s)/k))))
    a=next((i for i,v in enumerate(o) if abs(v)>250),0); z=len(o)-next((i for i,v in enumerate(reversed(o)) if abs(v)>250),0); o=o[max(0,a-300):z+900]; m=max(map(abs,o)); assert m>1000 and len(o)>4000,(txt,m,len(o)); g=26000/m; o=array.array('h',(int(v*g) for v in o))
    w=wave.open(out,'wb'); w.setparams((1,2,16000,0,'NONE','')); w.writeframes(o.tobytes()); w.close(); return len(o)/16000
for L,(v,sp,t) in T.items():
    d='pc/sd/CRLAB/VOCI/'+L; os.makedirs(d,exist_ok=True); assert E.espeak_SetVoiceByName(v.encode())==0,v; E.espeak_SetParameter(1,sp,0); r={}
    for k,f in F.items(): r[k]=round(say(t[k],f'{d}/{f}.wav'),2)
    for q in Q: r[q]=round(say(t['m']%(t['num'][q] if 'num' in t else q),f'{d}/turn_len_{q}m.wav'),2)
    say(t['km1'],d+'/turn_len_1km.wav'); say(t['km2'],d+'/turn_len_2km.wav')
    for i,o in enumerate(t['ord']): r['x%d'%(i+1)]=round(say(t['x']%o,f'{d}/turn_exit_{i+1:02d}.wav'),2)
    print(L,r)
