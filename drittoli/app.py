"""DrittoLi (CrossRoad LAB) - programma per PC e Mac. Scarica le mappe OpenStreetMap da Geofabrik, le converte e le copia sul navigatore.
La finestra mostra una pagina servita solo su questo computer (127.0.0.1)."""
import os, re, sys, json, time, struct, threading, subprocess, shutil, hashlib, urllib.request, urllib.parse, secrets, string, ssl, webbrowser, email.utils, filecmp, plistlib
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
from . import __version__, legami, mappe
QUI = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'assets')
MAC = sys.platform == 'darwin'

def cartella_dati():
    if os.environ.get('CRNAV_DATI'): return os.environ['CRNAV_DATI']
    c = os.path.expanduser('~')
    if os.name == 'nt': return os.path.join(os.environ.get('LOCALAPPDATA') or c, 'CrossRoadNAV')
    return os.path.join(c, 'Library/Application Support/DrittoLi') if MAC else os.path.join(os.environ.get('XDG_DATA_HOME') or os.path.join(c, '.local/share'), 'DrittoLi')
CASA = cartella_dati()

def me_stesso(*a):
    """Comando che riapre questo stesso programma, compilato oppure da sorgente."""
    return [sys.executable, *a] if getattr(sys, 'frozen', False) else [sys.executable, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'main.py'), *a]

if os.name != 'nt':                       # nell'app compilata mancano i certificati di sistema
    try:
        import certifi
        urllib.request.install_opener(urllib.request.build_opener(urllib.request.HTTPSHandler(context=ssl.create_default_context(cafile=certifi.where()))))
    except ImportError: pass
MAPPE = os.path.join(CASA, 'mappe'); os.makedirs(MAPPE, exist_ok=True)
FILES = ['TILES.BIN', 'GRAPH.BIN', 'MAIN.BIN', 'NAMES.BIN', 'SEARCH.BIN', 'PLACES.BIN', 'POI.BIN', 'TURN.BIN', 'SIGNS.BIN', 'ADDR.BIN', 'META.BIN']      # META per ultimo
TOKEN = secrets.token_urlsafe(16); UA = {'User-Agent': 'CrossRoadLAB-DrittoLi/' + __version__}
MAX = 1_100_000_000                       # oltre, meglio scegliere una zona piu' piccola
IT = {'austria':'Austria','belgium':'Belgio','bosnia-herzegovina':'Bosnia ed Erzegovina','bulgaria':'Bulgaria','croatia':'Croazia','cyprus':'Cipro','czech-republic':'Repubblica Ceca',
 'denmark':'Danimarca','estonia':'Estonia','finland':'Finlandia','france':'Francia','germany':'Germania','great-britain':'Gran Bretagna','united-kingdom':'Regno Unito','greece':'Grecia','hungary':'Ungheria','iceland':'Islanda',
 'ireland-and-northern-ireland':'Irlanda','italy':'Italia','latvia':'Lettonia','lithuania':'Lituania','luxembourg':'Lussemburgo','macedonia':'Macedonia del Nord','netherlands':'Paesi Bassi','norway':'Norvegia','poland':'Polonia',
 'portugal':'Portogallo','romania':'Romania','russia':'Russia','slovakia':'Slovacchia','spain':'Spagna','sweden':'Svezia','switzerland':'Svizzera','turkey':'Turchia','ukraine':'Ucraina','belarus':'Bielorussia','alps':'Alpi (tutto l\'arco)',
 'albania':'Albania','monaco':'Monaco','azores':'Azzorre','canary-islands':'Canarie','faroe-islands':'Isole Faroe','brazil':'Brasile','japan':'Giappone','china':'Cina','egypt':'Egitto','morocco':'Marocco','south-africa':'Sudafrica',
 'us':'Stati Uniti','mexico':'Messico','philippines':'Filippine','thailand':'Thailandia','jordan':'Giordania','lebanon':'Libano','syria':'Siria','iran':'Iran','new-zealand':'Nuova Zelanda','south-korea':'Corea del Sud','north-korea':'Corea del Nord',
 'croatia':'Croazia','ethiopia':'Etiopia','kenya':'Kenya','libya':'Libia','chile':'Cile','peru':'Peru','cuba':'Cuba','ivory-coast':'Costa d\'Avorio','south-sudan':'Sud Sudan','israel-and-palestine':'Israele e Palestina',
 'nord-est':'Italia Nord-Est','nord-ovest':'Italia Nord-Ovest','centro':'Italia Centro','sud':'Italia Sud','isole':'Italia Isole',
 'africa':'Africa','antarctica':'Antartide','asia':'Asia','australia-oceania':'Australia e Oceania','central-america':'Centro America','europe':'Europa','north-america':'Nord America','south-america':'Sud America'}
Z = {}
for i, p, n, u, b in json.load(open(os.path.join(QUI, 'zone.json'), encoding='utf-8')):
    Z[i] = dict(id=i, su=p, nome=IT.get(i, n), en=n, url=u, byte=b)
for z in Z.values(): z['figli'] = any(y['su'] == z['id'] for y in Z.values())
CONT = [i for i, z in Z.items() if not z['su']]
JOB = {}; STATO = {'msg': '', 'err': '', 'auto': True}; CFG = os.path.join(CASA, 'impostazioni.json'); lock = threading.Lock(); coda = []; ferma = threading.Event()
try: STATO['auto'] = json.load(open(CFG)).get('auto', True)
except Exception: pass

FORMATO = 3                               # cambia quando cambiano i file mappa
URL_PED = 'https://raw.githubusercontent.com/benbishop028-arch/Horizon-Maps/main/app/src/main/assets/tolls-it.json'
F_PED = os.path.join(CASA, 'pedaggi.json')
VIGNETTA = {'austria','switzerland','slovenia','czech-republic','slovakia','hungary','romania','bulgaria','moldova'}
NO_AUTOVELOX = {'germany','switzerland','france','dach','alps','cyprus'}      # avvisi vietati o limitati per legge

def catena(i):
    r = []
    while i in Z: r.append(i); i = Z[i]['su']
    return set(r)
def modo(i): c = catena(i); return 0 if 'italy' in c else 1 if c & VIGNETTA else 2

def pedaggi():
    """Scarica la tabella dei pedaggi (tariffe ufficiali raccolte per tratto) e la controlla; se qualcosa non va resta la precedente."""
    try:
        b = urllib.request.urlopen(urllib.request.Request(URL_PED, headers=UA), timeout=20).read(400000); tmp = F_PED + '.nuovo'; open(tmp, 'wb').write(b)
        if mappe.carica_pedaggi(tmp): os.replace(tmp, F_PED)
        else: os.remove(tmp)
    except Exception: pass
    return mappe.carica_pedaggi(F_PED) if os.path.exists(F_PED) else None

def scrivi_ora(d):
    """Data e ora del PC piu' i cambi solare/legale dei prossimi 12 anni, secondo il fuso di Windows."""
    try:
        so = lambda t: int(time.localtime(t).tm_gmtoff // 60); t0 = int(time.time()); prima = so(t0); c = []; t = t0
        while t < t0 + 12*366*86400 and len(c) < 32:
            n = t + 86400
            if so(n) != so(t):
                lo, hi = t, n
                while hi - lo > 1:
                    m = (lo+hi)//2
                    if so(m) == so(t): lo = m
                    else: hi = m
                c.append((hi, so(hi)))
            t = n
        b = struct.pack('<IIii', 0x3141524F, int(time.time()), len(c), prima) + b''.join(struct.pack('<Ii', *x) for x in c); b = b.ljust(16+32*8, b'\0')
        with open(os.path.join(d, 'CRLAB', 'ORA.BIN'), 'wb') as f: f.write(b); f.flush(); os.fsync(f.fileno())
    except OSError: pass

class Err(Exception):
    def __init__(s, k, *a): super().__init__(k); s.v = [k, *a]
def M(k, *a): return [k, *a]

def info(i):
    try: d = json.load(open(os.path.join(MAPPE, i, 'info.json'), encoding='utf-8')); return d if d.get('v') == FORMATO else None
    except Exception: return None

def dischi():
    if os.environ.get('CRNAV_DISCO'): return [os.environ['CRNAV_DISCO']]
    if os.name != 'nt':
        r = []
        for b in (['/Volumes'] if MAC else ['/media/' + os.environ.get('USER', ''), '/run/media/' + os.environ.get('USER', ''), '/media', '/mnt']):
            try: r += [os.path.join(b, x) for x in sorted(os.listdir(b)) if os.path.ismount(os.path.join(b, x)) and not os.path.samefile(os.path.join(b, x), '/')]
            except OSError: pass
        return r
    import ctypes
    m = ctypes.windll.kernel32.GetLogicalDrives(); r = []
    for k, l in enumerate(string.ascii_uppercase):
        d = l + ':\\'
        if m >> k & 1 and l not in 'AB' and ctypes.windll.kernel32.GetDriveTypeW(d) in (2, 3) and d[:2].upper() != os.environ.get('SystemDrive', 'C:').upper(): r.append(d)
    return r

def navigatore():
    for d in dischi():
        try:
            mn = os.path.join(d, 'MobileNavigator')
            if os.path.isfile(os.path.join(mn, 'MobileNavigator.exe')) or os.path.isdir(os.path.join(d, 'CRLAB')): return d
        except OSError: pass
    return None

def cart(i): return i if len(i) <= 20 else i[:15] + '-' + hashlib.md5(i.encode()).hexdigest()[:4]     # nome della cartella sulla scheda
def sul_nav(d):
    """Zone sulla scheda: {id: info}. La chiave '' e' la mappa unica dei primi programmi, tenuta direttamente in CRLAB."""
    r = {}; b = os.path.join(d, 'CRLAB', 'Z')
    for p in ([os.path.join(b, x) for x in sorted(os.listdir(b))] if os.path.isdir(b) else []) + [os.path.join(d, 'CRLAB')]:
        try: q = json.load(open(os.path.join(p, 'info.json'), encoding='utf-8')); r['' if p.endswith('CRLAB') else q['id']] = q
        except Exception: pass
    return r

def remoto(url):
    r = urllib.request.urlopen(urllib.request.Request(url, headers=UA, method='HEAD'), timeout=30)
    return int(r.headers.get('Content-Length') or 0), r.headers.get('Last-Modified') or ''

def scarica(i):
    z = Z[i]; j = JOB[i]; f = os.path.join(CASA, i + '.osm.pbf'); part = f + '.part'; seg = part + '.json'
    tot, lm = remoto(z['url']); vecchia = info(i); ped = pedaggi()
    if vecchia and vecchia.get('lm') == lm and lm and (modo(i) or vecchia.get('ped') == ped): j.update(fase='fatto', pct=100, msg=M('gia')); return
    if shutil.disk_usage(CASA).free < tot*3: raise Err('spazio_pc', '%.1f' % (tot*3/1e9))
    fatto = 0; seg_ok = False
    try:
        if json.load(open(seg)) == [tot, lm]: seg_ok = True; fatto = os.path.getsize(part) if os.path.exists(part) else 0
        elif os.path.exists(f): os.remove(f)
    except Exception: pass
    if os.path.exists(f) and os.path.getsize(f) == tot and seg_ok:      # gia' scaricata: mancava solo la conversione
        converti(i, f, lm); os.remove(f); os.remove(seg); return
    json.dump([tot, lm], open(seg, 'w')); h = dict(UA)
    if fatto: h['Range'] = 'bytes=%d-' % fatto
    if fatto < tot or not tot:
        r = urllib.request.urlopen(urllib.request.Request(z['url'], headers=h), timeout=60)
        if fatto and r.status != 206: fatto = 0
        t0 = time.time(); n0 = fatto
        with open(part, 'ab' if fatto else 'wb') as o:
            while True:
                if ferma.is_set(): raise Err('annullato')
                b = r.read(1 << 18)
                if not b: break
                o.write(b); fatto += len(b); v = (fatto-n0)/max(.1, time.time()-t0)
                j.update(fase='scarico', pct=int(fatto*100/max(1, tot)), msg=M('di', '%.0f' % (fatto/1e6), '%.0f' % (tot/1e6), '%.1f MB/s' % (v/1e6)))
    if tot and os.path.getsize(part) != tot: raise Err('incompleto')
    j.update(msg=M('controllo'))
    try: md = urllib.request.urlopen(urllib.request.Request(z['url'] + '.md5', headers=UA), timeout=30).read().split()[0].decode()
    except Exception: md = None
    if md:
        m = hashlib.md5()
        with open(part, 'rb') as q:
            for b in iter(lambda: q.read(1 << 20), b''): m.update(b)
        if m.hexdigest() != md: os.remove(part); raise Err('rovinato')
    os.replace(part, f); converti(i, f, lm); os.remove(f)
    if os.path.exists(seg): os.remove(seg)

FIGLI = []                                # conversioni in corso: si fermano insieme al programma
def esci():
    for p in FIGLI:
        try: p.kill()
        except OSError: pass
    os._exit(0)

def converti(i, f, lm):
    j = JOB[i]; vera = os.path.join(MAPPE, i); out = vera + '.nuova'; shutil.rmtree(out, True); os.makedirs(out, exist_ok=True)      # si scambia alla fine: intanto la mappa di prima resta usabile
    try: d = time.strftime('%d/%m/%Y', email.utils.parsedate(lm))
    except Exception: d = time.strftime('%d/%m/%Y')
    av = os.path.join(CASA, 'avanzamento-%s.txt' % i)
    try: os.remove(av)
    except OSError: pass
    p = subprocess.Popen(me_stesso('--converti', av, f, out, Z[i]['nome'], d, F_PED if os.path.exists(F_PED) and not modo(i) else '', str(modo(i)), '0' if catena(i) & NO_AUTOVELOX else '1'),
                         stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, **({'creationflags': 0x08000000} if os.name == 'nt' else {}))
    FIGLI.append(p)
    leggi = lambda: open(av, encoding='utf-8').read() if os.path.exists(av) else ''
    while p.poll() is None:
        time.sleep(.3)
        try: t = leggi()
        except OSError: t = ''
        if t[3:4] == '%': j.update(fase='converto', pct=int(t[:3]), msg=M('testo', '%d%%' % int(t[:3])))
        if ferma.is_set(): p.kill()
    e = p.wait(); FIGLI.remove(p); t = leggi() if e else ''
    try: os.remove(av)
    except OSError: pass
    if e: raise Err('annullato') if ferma.is_set() else Err('conv_no', t[-300:])
    b = sum(os.path.getsize(os.path.join(out, q)) for q in FILES)
    json.dump(dict(id=i, nome=Z[i]['nome'], data=d, lm=lm, byte=b, v=FORMATO, ped=None if modo(i) else mappe.PED.get('data')), open(os.path.join(out, 'info.json'), 'w', encoding='utf-8'))
    for n in range(20):                       # su Windows la cartella puo' essere occupata per un attimo
        try:
            if os.path.isdir(vera): shutil.rmtree(vera)
            os.replace(out, vera); break
        except OSError:
            if n == 19: raise
            time.sleep(.5)
    j.update(fase='fatto', pct=100, msg=M('pronta_mb', '%.0f' % (b/1e6)))

def copia(a, b, j, base, tot):
    with open(a, 'rb') as x, open(b, 'wb') as y:
        for q in iter(lambda: x.read(1 << 20), b''):
            y.write(q); base += len(q); j.update(fase='copio', pct=int(base*100/tot), msg=M('di', '%.0f' % (base/1e6), '%.0f' % (tot/1e6), ''))
        y.flush(); os.fsync(y.fileno())
    return base

def app_su_sd(d):
    """Installa o aggiorna l'app; il programma originale viene solo rinominato."""
    mn = os.path.join(d, 'MobileNavigator'); os.makedirs(mn, exist_ok=True); exe = os.path.join(mn, 'MobileNavigator.exe'); nuovo = os.path.join(QUI, 'sd', 'MobileNavigator', 'MobileNavigator.exe')
    orig = [os.path.join(mn, 'MobileNavigator_%s.exe' % s) for s in ('orig', 'origin')]
    if os.path.exists(exe) and os.path.getsize(exe) > 600000 and not any(map(os.path.exists, orig)): os.replace(exe, orig[0])
    if not os.path.exists(exe) or not filecmp.cmp(exe, nuovo, False): shutil.copyfile(nuovo, exe)
    shutil.copyfile(os.path.join(QUI, 'sd', 'YGAutoRun.ini'), os.path.join(d, 'YGAutoRun.ini'))
    w = os.path.join(mn, 'welcome', 'WELCOME_320X240.BMP'); wo = w[:-4] + '_originale.BMP'  # schermata iniziale del vecchio programma
    if os.path.exists(w) and not filecmp.cmp(w, os.path.join(QUI, 'sd', 'WELCOME_320X240.BMP'), False):
        if not os.path.exists(wo): shutil.copyfile(w, wo)
        shutil.copyfile(os.path.join(QUI, 'sd', 'WELCOME_320X240.BMP'), w)
    try:  # nome e icona del disco in Esplora file
        shutil.copyfile(os.path.join(QUI, 'sd', 'drittoli.ico'), os.path.join(d, 'drittoli.ico')); open(os.path.join(d, 'autorun.inf'), 'w', newline='').write('[autorun]\r\nlabel=DrittoLi\r\nicon=drittoli.ico\r\n')
    except OSError: pass  # alcuni antivirus lo bloccano: non serve al navigatore

NOMI_CARTELLI = ['limite', 'semaforo', 'stop', 'precedenza', 'autovelox', 'passaggio_livello', 'casello']
def cartelli(d):
    """Immagini facoltative messe dall'utente nella cartella 'cartelli' (PNG con sfondo trasparente)."""
    dst = os.path.join(d, 'CRLAB', 'CARTELLI.BIN'); m = 0; dati = b''
    try: from PIL import Image
    except ImportError: return
    for k, n in enumerate(NOMI_CARTELLI):
        f = os.path.join(CASA, 'cartelli', n + '.png'); im = None          # quelli messi dall'utente hanno la precedenza
        if not os.path.exists(f): f = os.path.join(QUI, 'cartelli', n + '.png')
        if os.path.exists(f):
            try:
                im = Image.open(f).convert('RGBA'); l = max(im.size); q = Image.new('RGBA', (l, l), (0, 0, 0, 0)); q.paste(im, ((l-im.width)//2, (l-im.height)//2)); im = q.resize((32, 32), Image.LANCZOS); m |= 1 << k
            except Exception: im = None
        p = im.tobytes() if im else b'\0'*4096
        dati += b''.join(struct.pack('<H', (p[o] >> 3) << 11 | (p[o+1] >> 2) << 5 | p[o+2] >> 3) for o in range(0, 4096, 4)) + bytes(p[3::4])
    if m: open(dst, 'wb').write(struct.pack('<4sI', b'CTX1', m) + dati)
    elif os.path.exists(dst): os.remove(dst)

def voci(d):
    s = os.path.join(QUI, 'sd', 'CRLAB', 'VOCI')
    for l in os.listdir(s) if os.path.isdir(s) else []:
        for f in os.listdir(os.path.join(s, l)):
            x, y = os.path.join(s, l, f), os.path.join(d, 'CRLAB', 'VOCI', l, f)
            if not os.path.exists(y) or os.path.getsize(y) != os.path.getsize(x): os.makedirs(os.path.dirname(y), exist_ok=True); shutil.copyfile(x, y)

def togli(p):
    for f in ['META.BIN', 'info.json'] + FILES:                # prima META: senza, l'app sa che la mappa non e' completa
        q = os.path.join(p, f)
        if os.path.exists(q): os.remove(q)

def lega(ids, d, j):
    """Collega le zone e restituisce il file ZONE.BIN pronto; se le zone non sono cambiate usa quello gia' fatto."""
    z = []
    for i in ids:
        p = os.path.join(MAPPE, i)
        if not info(i): p = os.path.join(d, 'CRLAB', 'Z', cart(i))
        q = json.load(open(os.path.join(p, 'info.json'), encoding='utf-8')); z.append((i, p, q))
    k = hashlib.md5(json.dumps([1, [[i, q.get('lm'), q.get('ped'), q.get('byte')] for i, _, q in z]]).encode()).hexdigest()[:16]; c = os.path.join(CASA, 'legami'); os.makedirs(c, exist_ok=True); f = os.path.join(c, k + '.bin')
    if not os.path.exists(f):
        for x in sorted(os.listdir(c), key=lambda x: os.path.getmtime(os.path.join(c, x)))[:-5]: os.remove(os.path.join(c, x))
        j.update(fase='converto', pct=0, msg=M('lego')); legami.scrivi([(cart(i), Z[i]['nome'] if i in Z else q['nome'], p) for i, p, q in z], f, lambda p: j.update(pct=p))
    return f

# ---- percorsi preparati sul PC
F_PERC = os.path.join(CASA, 'percorsi.json'); PERC = {'k': None, 'ids': [], 'f': None}
def percorsi():
    try: return json.load(open(F_PERC, encoding='utf-8'))
    except Exception: return []
def pronte(): return sorted(i for i in Z if os.path.isdir(os.path.join(MAPPE, i)) and info(i))[:16]
def chiave(ids): return hashlib.md5(json.dumps([[i, (info(i) or {}).get('lm'), (info(i) or {}).get('ped')] for i in ids]).encode()).hexdigest()[:12]

def prepara(_):
    """Prepara le mappe scaricate per la pagina dei percorsi."""
    j = JOB['perc']; ids = pronte()
    if not ids: raise Err('senza_mappe')
    f = lega(ids, None, j); PERC.update(k=chiave(ids), ids=ids, f=f); j.update(fase='fatto', pct=100, msg=M('testo', ''))

def prepara_ora():
    if not prep.acquire(False): return
    JOB['perc'] = dict(fase='attesa', pct=0, msg=M('testo', ''))
    try: prepara('')
    except Exception as e: JOB['perc'].update(fase='errore', msg=e.v if isinstance(e, Err) else M('testo', str(e)))
    finally: prep.release()
prep = threading.Lock()

def pezzo(f, o, n):
    """Un pezzo di un file mappa per il motore; solo i file delle mappe pronte."""
    p = f.split('/')
    if f == 'ZONE.BIN': c = PERC['f']
    elif len(p) == 3 and p[0] == 'Z' and p[2] in FILES: c = next((os.path.join(MAPPE, i, p[2]) for i in PERC['ids'] if cart(i) == p[1]), None)
    else: c = None
    if not c or not os.path.exists(c): return None
    with open(c, 'rb') as x: x.seek(o); return x.read(min(max(n, 0), 1 << 20))

def perc_salva(q):
    p = [[int(a[0]), int(a[1]), str(a[2])[:60], max(0, int(a[3])), max(0, int(a[4])), max(0, int(a[5]))] for a in q['punti']][:11]
    if len(p) < 2 or not str(q.get('nome', '')).strip(): return
    l = percorsi(); i = str(q.get('id') or secrets.token_hex(4)); r = dict(id=i, nome=str(q['nome']).strip()[:39], modo=int(q.get('modo', 0)) % 3, punti=p, zone=[str(z) for z in q.get('zone', []) if z in Z], mwy=bool(q.get('mwy')), ztl=bool(q.get('ztl', True)))
    n = [r if x['id'] == i else x for x in l] if any(x['id'] == i for x in l) else [r] + l
    if len(n) > 60: STATO['err'] = M('troppi_perc'); return
    perc_scrivi(n)
def perc_scrivi(l):
    with open(F_PERC + '.tmp', 'w', encoding='utf-8') as f: json.dump(l, f, ensure_ascii=False)
    os.replace(F_PERC + '.tmp', F_PERC); d = navigatore()
    if d: perc_su_sd(d)
def perc_su_sd(d):
    """Copia i percorsi sulla scheda. Se su questo PC non se ne sono mai fatti, quelli della scheda restano."""
    if not os.path.exists(F_PERC) or not os.path.isdir(os.path.join(d, 'CRLAB')): return
    l = percorsi(); b = struct.pack('<4sI', b'CRV1', len(l))
    for r in l:
        p = r['punti'][1:]; b += struct.pack('<40sBBBx', mappe.lat1(r['nome'], 39), r['modo'], len(p), (1 if r.get('mwy') else 0) | (0 if r.get('ztl', True) else 2)) + b''.join(struct.pack('<iiIII40s', x, y, t, m, c, mappe.lat1(n, 39)) for x, y, n, t, m, c in p) + b'\0'*60*(10-len(p))
    f = os.path.join(d, 'CRLAB', 'PERCORSI.BIN')
    try:
        if os.path.exists(f) and open(f, 'rb').read() == b: return
        with open(f, 'wb') as x: x.write(b); x.flush(); os.fsync(x.fileno())
    except OSError as e: STATO['err'] = M('testo', str(e))

def installa(ids):
    """Mette sulla scheda esattamente queste zone: copia quelle nuove o cambiate, toglie le altre, le collega fra loro."""
    j = JOB['nav']; d = navigatore(); ids = sorted(set(ids))
    if not d: raise Err('no_nav')
    if len(ids) > 16: raise Err('troppe')
    dst = os.path.join(d, 'CRLAB'); os.makedirs(os.path.join(dst, 'Z'), exist_ok=True); su = sul_nav(d); vuota = lambda q: {k: q.get(k) for k in ('lm', 'v', 'ped', 'byte')}
    for i in ids:
        if not info(i) and su.get(i, {}).get('v') != FORMATO: raise Err('manca', i)      # mappa di un formato vecchio o non scaricata: non si tocca la scheda
    if not ids: raise Err('nessuna')
    nuove = [i for i in ids if info(i) and (i not in su or vuota(su[i]) != vuota(info(i)))]; via = [i for i in su if i and i not in ids]
    peso = lambda p: sum(os.path.getsize(os.path.join(p, f)) for f in FILES if os.path.exists(os.path.join(p, f)))
    dove = lambda i: os.path.join(dst, 'Z', cart(i)); lego = lega(ids, d, j)
    tot = sum(peso(os.path.join(MAPPE, i)) for i in nuove); lib = shutil.disk_usage(d).free + peso(dst) + sum(peso(dove(i)) for i in via + [i for i in nuove if os.path.isdir(dove(i))])
    if lib < tot + 12_000_000: raise Err('spazio_sd', '%.0f' % (tot/1e6), '%.0f' % (lib/1e6))
    zb = os.path.join(dst, 'ZONE.BIN')
    if via or any(i in su for i in nuove):
        if os.path.exists(zb): os.remove(zb)
    togli(dst)                                                 # mappa unica dei primi programmi
    for i in via:
        togli(dove(i))
        try: os.rmdir(dove(i))
        except OSError: pass
    b = 0
    for i in nuove:
        os.makedirs(dove(i), exist_ok=True); togli(dove(i))
        for f in FILES: b = copia(os.path.join(MAPPE, i, f), os.path.join(dove(i), f), j, b, tot)
        shutil.copyfile(os.path.join(MAPPE, i, 'info.json'), os.path.join(dove(i), 'info.json'))
    shutil.copyfile(lego, zb + '.tmp'); os.replace(zb + '.tmp', zb)
    app_su_sd(d); voci(d); cartelli(d); scrivi_ora(d); perc_su_sd(d)
    j.update(fase='fatto', pct=100, msg=M('nav_ok')); STATO['msg'] = M('nav_ok')

def posto(cmd, i): return i if cmd == 'scarica' else 'nav'
F_CODA = os.path.join(CASA, 'coda.json')
def segna():
    """Ricorda le zone ancora da fare: se il programma viene chiuso, alla prossima apertura riprende."""
    l = [i for i, j in list(JOB.items()) if i in Z and j.get('fase') in ('attesa', 'scarico', 'converto')]
    try: json.dump(l, open(F_CODA, 'w'))
    except OSError: pass
def riprendi():
    try: l = [i for i in json.load(open(F_CODA)) if i in Z]
    except Exception: l = []
    l += [i for i in Z if i not in l and os.path.exists(os.path.join(CASA, i + '.osm.pbf'))]      # scaricate e mai convertite
    for i in l: accoda('scarica', i)

def lavoratore():
    while True:
        time.sleep(.2)
        with lock: c = coda.pop(0) if coda else None
        if not c: continue
        cmd, i = c; ferma.clear(); STATO['err'] = STATO['msg'] = ''
        try: {'scarica': scarica, 'installa': installa}[cmd](i)
        except Exception as e:
            v = e.v if isinstance(e, Err) else M('testo', str(e)); JOB[posto(cmd, i)].update(fase='errore', msg=v); STATO['err'] = v
        segna()

def accoda(cmd, i):
    with lock:
        k = posto(cmd, i)
        if any(x == (cmd, i) for x in coda) or JOB.get(k, {}).get('fase') in ('attesa', 'scarico', 'converto', 'copio'): return
        JOB[k] = dict(fase='attesa', pct=0, msg=M('testo', '')); coda.append((cmd, i))
    segna()

def guardiano(apri):
    """Quando il navigatore viene collegato controlla se esiste una mappa piu' nuova."""
    prima = None
    while True:
        d = navigatore()
        if d and not prima:
            if apri: apri_finestra()
            s = sul_nav(d)
            if os.path.isdir(os.path.join(d, 'CRLAB')):
                scrivi_ora(d); perc_su_sd(d)
                try: app_su_sd(d)              # app del navigatore sempre alla versione di questo programma
                except OSError as e: STATO['err'] = M('testo', str(e))
            tutte = sorted({q.get('id') for q in s.values()} & set(Z))
            if tutte and STATO['auto']:
                try:
                    vecchie = [q['id'] for q in s.values() if q.get('id') in Z and (q.get('v') != FORMATO or remoto(Z[q['id']]['url'])[1] != q.get('lm') or (not modo(q['id']) and pedaggi() != q.get('ped')))]
                    if vecchie:
                        STATO['msg'] = M('nuova', vecchie[0])
                        for i in vecchie: accoda('scarica', i)
                        while any(JOB[i]['fase'] not in ('fatto', 'errore') for i in vecchie): time.sleep(1)
                        if all(JOB[i]['fase'] == 'fatto' for i in vecchie) and navigatore(): accoda('installa', tutte)
                    else: STATO['msg'] = M('recente')
                except Exception as e: STATO['err'] = M('no_agg', str(e))
        prima = d; time.sleep(2)

def avvio_file():
    """File che fa partire il programma con il computer; None se il sistema non lo prevede."""
    if os.name == 'nt':
        p = os.path.join(os.environ.get('APPDATA', ''), r'Microsoft\Windows\Start Menu\Programs\Startup'); return os.path.join(p, 'DrittoLi.vbs') if os.path.isdir(p) else None
    return os.path.expanduser('~/Library/LaunchAgents/lab.crossroad.drittoli.plist') if MAC else None
def avvio_cambia():
    a = avvio_file()
    if not a: return
    if os.path.exists(a): return os.remove(a)
    c = me_stesso('--sfondo')
    if os.name == 'nt': open(a, 'w', encoding='utf-16').write('CreateObject("WScript.Shell").Run "%s", 0, False\r\n' % ' '.join('""%s""' % x for x in c))
    else: os.makedirs(os.path.dirname(a), exist_ok=True); plistlib.dump(dict(Label='lab.crossroad.drittoli', ProgramArguments=c, RunAtLoad=True), open(a, 'wb'))

def stato():
    d = navigatore(); a = avvio_file()
    r = [dict(id=z['id'], su=z['su'], nome=z['nome'], en=z['en'], byte=z['byte'], figli=z['figli'], grande=z['byte'] > MAX, job=JOB.get(z['id']), pronta=(info(z['id']) or {}).get('data') if os.path.isdir(os.path.join(MAPPE, z['id'])) else None) for z in Z.values()]
    return dict(zone=r, cont=CONT, nav=d, mappe=[dict(id=q.get('id'), nome=q.get('nome'), data=q.get('data')) for q in sul_nav(d).values()] if d else [], lav=JOB.get('nav'), perc=dict(k=PERC['k'], ids=PERC['ids'], ora=chiave(pronte()) if pronte() else None, job=JOB.get('perc'), lista=percorsi()), msg=STATO['msg'], err=STATO['err'], auto=STATO['auto'], avvio=None if not a else os.path.exists(a))

class H(BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def out(self, b, t='application/json', c=200):
        self.send_response(c); self.send_header('Content-Type', t + ('; charset=utf-8' if t[:4] != 'appl' or 'json' in t else '')); self.send_header('Content-Length', str(len(b))); self.send_header('Cache-Control', 'no-store'); self.end_headers(); self.wfile.write(b)
    def ok(self): return self.headers.get('Host', '').split(':')[0] in ('127.0.0.1', 'localhost')
    def do_GET(self):
        if not self.ok(): return self.out(b'', c=403)
        if self.path == '/': return self.out(open(os.path.join(QUI, 'pagina.html'), encoding='utf-8').read().replace('@@TOKEN@@', TOKEN).replace('@@LINGUE@@', open(os.path.join(QUI, 'lingue.json'), encoding='utf-8').read()).encode(), 'text/html')
        if self.path == '/stato': return self.out(json.dumps(stato()).encode())
        if self.path == '/chi': return self.out(b'crossroad-nav ' + __version__.encode())
        if self.path == '/motore.js': return self.out(open(os.path.join(QUI, 'motore.js'), 'rb').read(), 'text/javascript')
        if self.path == '/motore.wasm': return self.out(open(os.path.join(QUI, 'motore.wasm'), 'rb').read(), 'application/wasm')
        if self.path.startswith('/mappa?'):
            q = urllib.parse.parse_qs(self.path[7:])
            try: b = pezzo(q['f'][0], int(q['o'][0]), int(q['n'][0]))
            except (KeyError, ValueError, OSError): b = None
            return self.out(b, 'application/octet-stream') if b is not None else self.out(b'', c=404)
        self.out(b'', c=404)
    def do_POST(self):
        if not self.ok() or self.headers.get('X-Token') != TOKEN: return self.out(b'{}', c=403)
        q = json.loads(self.rfile.read(min(65536, int(self.headers.get('Content-Length') or 0))) or b'{}'); c, i = q.get('cmd'), q.get('id')
        if c == 'scarica' and i in Z and Z[i]['byte'] <= MAX: accoda(c, i)
        elif c == 'installa' and isinstance(i, list) and all(isinstance(x, str) and x in Z for x in i): accoda(c, sorted(set(i)))
        elif c == 'prepara': threading.Thread(target=prepara_ora, daemon=True).start()
        elif c == 'perc_salva' and isinstance(i, dict):
            try: perc_salva(i)
            except (KeyError, ValueError, TypeError, IndexError): return self.out(b'{}', c=400)
        elif c == 'perc_via': perc_scrivi([x for x in percorsi() if x['id'] != i])
        elif c == 'annulla':
            ferma.set()
            with lock:
                for c_, k in coda: JOB[posto(c_, k)].update(fase='errore', msg=M('annullato'))
                coda.clear()
        elif c == 'auto': STATO['auto'] = not STATO['auto']; json.dump({'auto': STATO['auto']}, open(CFG, 'w'))
        elif c == 'avvio': avvio_cambia()
        elif c == 'chiudi': self.out(b'{}'); threading.Thread(target=lambda: (time.sleep(.3), esci())).start(); return
        self.out(b'{}')

PORTA = int(os.environ.get('CRNAV_PORTA', 8737)); URL = 'http://127.0.0.1:%d/' % PORTA
def occupato(): return any(j.get('fase') in ('attesa', 'scarico', 'converto', 'copio') for j in list(JOB.values()))
def apri_finestra(): subprocess.Popen(me_stesso('--finestra'), stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

def chiudi_vecchio():
    """Se in sottofondo gira un'altra versione la chiude: altrimenti rimetterebbe sul navigatore l'app vecchia. Falso se e' la stessa versione o sta lavorando."""
    try:
        chi = urllib.request.urlopen(URL + 'chi', timeout=3).read().decode()
        if not chi.startswith('crossroad-nav') or chi == 'crossroad-nav ' + __version__: return False
        s = json.loads(urllib.request.urlopen(URL + 'stato', timeout=10).read())
        if any((z.get('job') or {}).get('fase') in ('attesa', 'scarico', 'converto', 'copio') for z in s['zone']): return False
        t = re.search(r'["\']([A-Za-z0-9_-]{22})["\']', urllib.request.urlopen(URL, timeout=3).read().decode())
        if not t: return False
        urllib.request.urlopen(urllib.request.Request(URL, b'{"cmd":"chiudi"}', {'X-Token': t[1]}), timeout=3).read()
        time.sleep(1.5); return True
    except Exception: return False

def avvio_vecchio():
    """Il primo programma partiva con il computer da un altro file: lo si sostituisce con quello nuovo."""
    if os.name != 'nt': return
    v = os.path.join(os.environ.get('APPDATA', ''), r'Microsoft\Windows\Start Menu\Programs\Startup', 'CrossRoad NAV mappe.vbs')
    try:
        if os.path.exists(v):
            os.remove(v)
            if avvio_file() and not os.path.exists(avvio_file()): avvio_cambia()
    except OSError: pass

def finestra(mio):
    """Finestra vera del programma. Se il motore grafico del sistema manca, si usa il browser."""
    try:
        import webview
        w = webview.create_window('DrittoLi', URL, width=1040, height=780, min_size=(420, 520), background_color='#0b0b0c'); stato_ = {'chiudi': False}
        def chiude():
            if mio and occupato() and not stato_['chiudi']:       # lavoro in corso: si riduce, finisce e poi si chiude. Una seconda volta chiude subito
                stato_['chiudi'] = True; w.minimize()
                def fine():
                    while occupato(): time.sleep(1)
                    esci()
                threading.Thread(target=fine, daemon=True).start(); return False
        w.events.closing += chiude
        webview.start(private_mode=False, storage_path=os.path.join(CASA, 'finestra')); return True
    except Exception as e:
        try: open(os.path.join(CASA, 'errore_finestra.txt'), 'w', encoding='utf-8').write(repr(e))
        except OSError: pass
        webbrowser.open(URL); return False

def main(a):
    if '--finestra' in a: finestra(False); return 0
    sf = '--sfondo' in a
    avvio_vecchio()
    if os.name == 'nt': ThreadingHTTPServer.allow_reuse_address = False   # su Windows due programmi potrebbero prendere la stessa porta
    for n in (0, 1):
        try: srv = ThreadingHTTPServer(('127.0.0.1', PORTA), H); break
        except OSError:                   # gia' aperto: se e' un'altra versione prende il suo posto, altrimenti ne mostra la finestra
            if n == 0 and chiudi_vecchio(): continue
            if not sf: finestra(False)
            return 0
    riprendi()
    for t, x in ((lavoratore, ()), (guardiano, (sf,)), (srv.serve_forever, ())): threading.Thread(target=t, args=x, daemon=True).start()
    if sf or not finestra(True):
        while True: time.sleep(3600)
    return 0
