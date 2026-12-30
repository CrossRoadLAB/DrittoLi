"""DrittoLi (CrossRoad LAB) - Aggiorna mappe. Scarica le mappe OpenStreetMap da Geofabrik, le converte e le copia sul navigatore.
La pagina e' servita solo su questo PC (127.0.0.1)."""
import os, sys, json, time, struct, threading, subprocess, shutil, hashlib, urllib.request, secrets, string, webbrowser, email.utils, filecmp
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
QUI = os.path.dirname(os.path.abspath(__file__))
CASA = os.environ.get('CRNAV_DATI') or os.path.join(os.environ.get('LOCALAPPDATA') or os.path.expanduser('~'), 'CrossRoadNAV')
MAPPE = os.path.join(CASA, 'mappe'); os.makedirs(MAPPE, exist_ok=True)
FILES = ['TILES.BIN', 'GRAPH.BIN', 'MAIN.BIN', 'NAMES.BIN', 'SEARCH.BIN', 'PLACES.BIN', 'POI.BIN', 'TURN.BIN', 'SIGNS.BIN', 'ADDR.BIN', 'META.BIN']      # META per ultimo
TOKEN = secrets.token_urlsafe(16); UA = {'User-Agent': 'CrossRoadLAB-DrittoLi/3.0'}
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

FORMATO = 2                               # cambia quando cambiano i file mappa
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
    import mappe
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
    if os.name != 'nt': return []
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

def sul_nav(d):
    try: return json.load(open(os.path.join(d, 'CRLAB', 'info.json'), encoding='utf-8'))
    except Exception: return None

def remoto(url):
    r = urllib.request.urlopen(urllib.request.Request(url, headers=UA, method='HEAD'), timeout=30)
    return int(r.headers.get('Content-Length') or 0), r.headers.get('Last-Modified') or ''

def scarica(i):
    z = Z[i]; j = JOB[i]; f = os.path.join(CASA, i + '.osm.pbf'); part = f + '.part'; seg = part + '.json'
    tot, lm = remoto(z['url']); vecchia = info(i); ped = pedaggi()
    if vecchia and vecchia.get('lm') == lm and lm and (modo(i) or vecchia.get('ped') == ped): j.update(fase='fatto', pct=100, msg=M('gia')); return
    if shutil.disk_usage(CASA).free < tot*3: raise Err('spazio_pc', '%.1f' % (tot*3/1e9))
    fatto = 0
    try:
        if json.load(open(seg)) == [tot, lm]: fatto = os.path.getsize(part)
    except Exception: pass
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

def converti(i, f, lm):
    j = JOB[i]; out = os.path.join(MAPPE, i); os.makedirs(out, exist_ok=True)
    try: os.remove(os.path.join(out, 'info.json'))
    except OSError: pass
    try: d = time.strftime('%d/%m/%Y', email.utils.parsedate(lm))
    except Exception: d = time.strftime('%d/%m/%Y')
    kw = {'creationflags': 0x08000000} if os.name == 'nt' else {}
    env = dict(os.environ, PYTHONIOENCODING='utf-8')
    p = subprocess.Popen([sys.executable, '-u', os.path.join(QUI, 'mappe.py'), f, out, Z[i]['nome'], d, F_PED if os.path.exists(F_PED) and not modo(i) else '', str(modo(i)), '0' if catena(i) & NO_AUTOVELOX else '1'], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace', env=env, **kw); coda_ = []
    for r in p.stdout:
        coda_ = (coda_ + [r.strip()])[-8:]
        if r[3:4] == '%': j.update(fase='converto', pct=int(r[:3]), msg=M('testo', '%d%%' % int(r[:3])))
        if ferma.is_set(): p.kill()
    if p.wait(): raise Err('annullato') if ferma.is_set() else Err('conv_no', coda_[-1] if coda_ else '')
    b = sum(os.path.getsize(os.path.join(out, q)) for q in FILES)
    import mappe
    json.dump(dict(id=i, nome=Z[i]['nome'], data=d, lm=lm, byte=b, v=FORMATO, ped=None if modo(i) else mappe.PED.get('data')), open(os.path.join(out, 'info.json'), 'w', encoding='utf-8'))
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

NOMI_CARTELLI = ['limite', 'semaforo', 'stop', 'precedenza', 'autovelox', 'passaggio_livello', 'casello']
def cartelli(d):
    """Immagini facoltative messe dall'utente nella cartella 'cartelli' (PNG con sfondo trasparente)."""
    dst = os.path.join(d, 'CRLAB', 'CARTELLI.BIN'); m = 0; dati = b''
    try: from PIL import Image
    except ImportError: return
    for k, n in enumerate(NOMI_CARTELLI):
        f = os.path.join(QUI, 'cartelli', n + '.png'); im = None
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

def installa(i):
    j = JOB[i]; d = navigatore()
    if not d: raise Err('no_nav')
    src = os.path.join(MAPPE, i); dst = os.path.join(d, 'CRLAB'); os.makedirs(dst, exist_ok=True)
    tot = sum(os.path.getsize(os.path.join(src, f)) for f in FILES); vecchi = sum(os.path.getsize(os.path.join(dst, f)) for f in FILES if os.path.exists(os.path.join(dst, f)))
    lib = shutil.disk_usage(d).free + vecchi
    if lib < tot + 9_000_000: raise Err('spazio_sd', '%.0f' % (tot/1e6), '%.0f' % (lib/1e6))
    for f in ['META.BIN', 'info.json'] + FILES:                # senza META l'app sa che la mappa non e' completa
        p = os.path.join(dst, f)
        if os.path.exists(p): os.remove(p)
    b = 0
    for f in FILES: b = copia(os.path.join(src, f), os.path.join(dst, f), j, b, tot)
    app_su_sd(d); voci(d); cartelli(d); shutil.copyfile(os.path.join(src, 'info.json'), os.path.join(dst, 'info.json')); scrivi_ora(d)
    j.update(fase='fatto', pct=100, msg=M('nav_ok', i)); STATO['msg'] = M('nav_ok', i)

def lavoratore():
    while True:
        time.sleep(.2)
        with lock: c = coda.pop(0) if coda else None
        if not c: continue
        cmd, i = c; ferma.clear(); STATO['err'] = STATO['msg'] = ''
        try: {'scarica': scarica, 'installa': installa}[cmd](i)
        except Exception as e:
            v = e.v if isinstance(e, Err) else M('testo', str(e)); JOB[i].update(fase='errore', msg=v); STATO['err'] = v

def accoda(cmd, i):
    with lock:
        if any(x == (cmd, i) for x in coda) or JOB.get(i, {}).get('fase') in ('attesa', 'scarico', 'converto', 'copio'): return
        JOB[i] = dict(fase='attesa', pct=0, msg=M('testo', '')); coda.append((cmd, i))

def guardiano(apri):
    """Quando il navigatore viene collegato controlla se esiste una mappa piu' nuova."""
    prima = None
    while True:
        d = navigatore()
        if d and not prima:
            if apri: webbrowser.open(URL)
            s = sul_nav(d)
            if os.path.isdir(os.path.join(d, 'CRLAB')): scrivi_ora(d)
            if s and s.get('id') in Z and STATO['auto']:
                try:
                    if s.get('v') != FORMATO or remoto(Z[s['id']]['url'])[1] != s.get('lm') or (not modo(s['id']) and pedaggi() != s.get('ped')):
                        STATO['msg'] = M('nuova', s['id']); accoda('scarica', s['id'])
                        while JOB[s['id']]['fase'] not in ('fatto', 'errore'): time.sleep(1)
                        if JOB[s['id']]['fase'] == 'fatto' and navigatore(): accoda('installa', s['id'])
                    else: STATO['msg'] = M('recente')
                except Exception as e: STATO['err'] = M('no_agg', str(e))
        prima = d; time.sleep(2)

def avvio_win():
    p = os.path.join(os.environ.get('APPDATA', ''), r'Microsoft\Windows\Start Menu\Programs\Startup'); return os.path.join(p, 'CrossRoad NAV mappe.vbs') if os.name == 'nt' and os.path.isdir(p) else None

def stato():
    d = navigatore(); a = avvio_win()
    r = [dict(id=z['id'], su=z['su'], nome=z['nome'], en=z['en'], byte=z['byte'], figli=z['figli'], grande=z['byte'] > MAX, job=JOB.get(z['id']), pronta=(info(z['id']) or {}).get('data') if os.path.isdir(os.path.join(MAPPE, z['id'])) else None) for z in Z.values()]
    return dict(zone=r, cont=CONT, nav=d, mappa=sul_nav(d) if d else None, msg=STATO['msg'], err=STATO['err'], auto=STATO['auto'], avvio=None if not a else os.path.exists(a))

class H(BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def out(self, b, t='application/json', c=200):
        self.send_response(c); self.send_header('Content-Type', t + '; charset=utf-8'); self.send_header('Content-Length', str(len(b))); self.send_header('Cache-Control', 'no-store'); self.end_headers(); self.wfile.write(b)
    def ok(self): return self.headers.get('Host', '').split(':')[0] in ('127.0.0.1', 'localhost')
    def do_GET(self):
        if not self.ok(): return self.out(b'', c=403)
        if self.path == '/': return self.out(open(os.path.join(QUI, 'pagina.html'), encoding='utf-8').read().replace('@@TOKEN@@', TOKEN).replace('@@LINGUE@@', open(os.path.join(QUI, 'lingue.json'), encoding='utf-8').read()).encode(), 'text/html')
        if self.path == '/stato': return self.out(json.dumps(stato()).encode())
        if self.path == '/chi': return self.out(b'crossroad-nav')
        self.out(b'', c=404)
    def do_POST(self):
        if not self.ok() or self.headers.get('X-Token') != TOKEN: return self.out(b'{}', c=403)
        q = json.loads(self.rfile.read(min(4096, int(self.headers.get('Content-Length') or 0))) or b'{}'); c, i = q.get('cmd'), q.get('id')
        if c == 'scarica' and i in Z and Z[i]['byte'] <= MAX: accoda(c, i)
        elif c == 'installa' and i in Z and info(i): accoda(c, i)
        elif c == 'annulla':
            ferma.set()
            with lock:
                for _, k in coda: JOB[k].update(fase='errore', msg=M('annullato'))
                coda.clear()
        elif c == 'auto': STATO['auto'] = not STATO['auto']; json.dump({'auto': STATO['auto']}, open(CFG, 'w'))
        elif c == 'avvio' and avvio_win():
            a = avvio_win()
            if os.path.exists(a): os.remove(a)
            else: open(a, 'w', encoding='utf-16').write('CreateObject("WScript.Shell").Run """%s"" ""%s"" --sfondo", 0, False\r\n' % (sys.executable.replace('python.exe', 'pythonw.exe'), os.path.abspath(__file__)))
        elif c == 'chiudi': self.out(b'{}'); threading.Thread(target=lambda: (time.sleep(.3), os._exit(0))).start(); return
        self.out(b'{}')

PORTA = int(os.environ.get('CRNAV_PORTA', 8737)); URL = 'http://127.0.0.1:%d/' % PORTA
if __name__ == '__main__':
    sf = '--sfondo' in sys.argv
    try: srv = ThreadingHTTPServer(('127.0.0.1', PORTA), H)
    except OSError:
        if not sf: webbrowser.open(URL)
        sys.exit()
    threading.Thread(target=lavoratore, daemon=True).start(); threading.Thread(target=guardiano, args=(sf,), daemon=True).start()
    if not sf: webbrowser.open(URL)
    srv.serve_forever()
