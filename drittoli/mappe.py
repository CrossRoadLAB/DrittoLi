"""CrossRoad LAB NAV - converte un estratto OpenStreetMap (.osm.pbf) nei file del navigatore.
Dati (c) collaboratori di OpenStreetMap, licenza ODbL."""
import os, struct, math, unicodedata, re, time, bisect
from collections import defaultdict
import numpy as np, osmium, shapely
from shapely import STRtree

W = 1 << 28                       # unita' Mercatore per giro di mondo
CELL = 15                         # celle del grafo: 2^15 unita' (~3,4 km)
LEV = [(14, 0), (16, 2), (18, 4), (21, 7)]     # (dimensione riquadro, shift) per livello
CLS = {'motorway':0,'trunk':1,'primary':2,'secondary':3,'tertiary':4,'unclassified':5,'residential':5,
       'living_street':6,'service':6,'road':5}
SPEED = [118, 82, 66, 58, 48, 34, 14]
VERSION = 2

def merc(lon, lat):
    lon = np.asarray(lon, float); lat = np.asarray(lat, float)
    x = (lon + 180) / 360 * W
    y = (0.5 - np.log(np.tan(np.pi/4 + np.radians(lat)/2)) / (2*np.pi)) * W
    return np.rint(x).astype(np.int64), np.rint(y).astype(np.int64)

def ascii_key(s):
    s = unicodedata.normalize('NFKD', s.replace('ß','ss').replace('ø','o').replace('đ','d'))
    return re.sub(r'[^A-Z0-9]+', ' ', s.encode('ascii','ignore').decode().upper()).strip()

_L = str.maketrans('łŁđĐıœŒ', 'lLdDioO')
def lat1(s, n=60):
    s = s.translate(_L)
    try: b = s.encode('latin-1')
    except UnicodeEncodeError: b = unicodedata.normalize('NFKD', s).encode('latin-1','ignore')
    return b.replace(b'\0', b'')[:n]

_TR = dict(zip('абвгдеёзийклмнопрстуфхыэіїєґαβγδεζηικλμνξοπρστυφω', 'a b v g d e e z i i k l m n o p r s t u f h y e i i e g a v g d e z i i k l m n x o p r s t y f o'.split()))
_TR.update({'ж':'zh','ц':'ts','ч':'ch','ш':'sh','щ':'sch','ъ':'','ь':'','ю':'yu','я':'ya','θ':'th','χ':'ch','ψ':'ps','ς':'s'})

def nome(t):
    """Nome leggibile sul navigatore (alfabeto latino): originale, altrimenti inglese/internazionale, altrimenti traslitterato."""
    n = t.get('name')
    if not n or sum(c.isalpha() for c in lat1(n, 200).decode('latin-1')) >= .7*sum(c.isalpha() for c in n): return n
    n2 = t.get('name:en') or t.get('int_name') or t.get('name:latin') or t.get('name:it') or t.get('name:ja_rm') or t.get('name:ja-Latn') or t.get('name:zh_pinyin') or t.get('name:zh-Latn-pinyin')
    if n2: return n2
    s = ''.join((_TR.get(c.lower(), c).capitalize() if c.isupper() else _TR.get(c, c)) for c in unicodedata.normalize('NFC', ''.join(q for q in unicodedata.normalize('NFD', n) if q != '\u0301')))
    return s if lat1(s).strip() else None

# --- pedaggi: euro/km IVA inclusa, classe A. Stima per autostrada, non per singolo casello ---
PED = {}                                    # tabella aggiornata (scaricata dal programma), vedi carica_pedaggi
_BASE = {'A22':.072, 'A35':.232, 'A36':.165, 'A58':.234, 'A59':.157, 'A60':.157, 'A5':.16, 'A4':.086, 'A33':.135, 'A15':.133, 'A24':.105, 'A25':.105,
         'A10':.129, 'A6':.094, 'A7':.078, 'A12':.10, 'A21':.087, 'A18':.05, 'A20':.06, 'A23':.085, 'A28':.078, 'A31':.077, 'SPV':.164,
         'A3':0, 'A32':0, 'A50':0, 'A51':0, 'A52':0, 'A53':0, 'A54':0, 'A56':0}
AUTOVELOX = True                            # falso nei Paesi dove gli avvisi non sono ammessi
MODO = 0                                    # 0 Italia (importo stimato), 1 vignetta, 2 a pagamento ma importo non noto

def carica_pedaggi(f):
    """Tariffe per tratto e barriere. Ogni valore viene controllato: un file strano viene ignorato."""
    global PED
    import json
    try:
        d = json.load(open(f, encoding='utf-8')); assert d['format'] == 1 and 20 < len(d['rates']) < 200 and 20 < len(d['roads']) < 200
        ra = {str(k): float(v) for k, v in d['rates'].items()}; assert all(0 <= v < 1 for v in ra.values())
        ro = {str(k): [(ra.get(z[0]),) + (tuple(map(float, z[1:5])) if len(z) == 5 else (-90., -180., 90., 180.)) for z in v] for k, v in d['roads'].items()}
        bo = [(str(b[0]), float(b[1]), float(b[2]), float(b[3])) for b in d['booths']]; assert all(0 <= b[3] < 65 for b in bo)
        PED = dict(roads=ro, booths=bo, flat={str(k): float(v) for k, v in d['flat'].items() if 0 <= float(v) < 20}, end=min(5., max(0., float(d['end_km']))), data=str(d['updated'])[:10])
    except Exception: PED = {}
    return PED.get('data')

def toll_rate(ref, lon, lat):
    r = re.sub(r'\s|DIR.*', '', (ref or '').upper().split(';')[0])
    if MODO: return .08
    if '/' in r: r = '/'.join(sorted(r.split('/'), key=lambda q: int(re.sub(r'\D', '', q) or 0)))
    if PED:
        for v, a, b, c, d in PED['roads'].get(r, []):
            if a <= lat <= c and b <= lon <= d: return .08 if v is None else v or PED['flat'].get(r, 0)/25
        if r in PED['roads']: return .08
    return _BASE.get(r, .0787)

def limite(ms):
    if not ms: return 0
    m = re.match(r'(\d+)', ms)
    if m: v = int(m.group(1)); v = round(v*1.609) if 'mph' in ms else v
    else: v = {'urban':50,'rural':90,'trunk':110,'motorway':130}.get(ms.split(':')[-1], 0) if ms.startswith('IT:') else 0
    return v if 5 <= v <= 150 else 0

def speed_of(cls, link, ms, junction):
    v = None
    if ms:
        m = re.match(r'(\d+)', ms)
        if m: v = int(m.group(1)) * (1.6 if 'mph' in ms else 1)
        elif ms.startswith('IT:') or ':' in ms:
            v = {'urban':50,'rural':90,'trunk':110,'motorway':130}.get(ms.split(':')[1])
    s = SPEED[cls]
    if v and v >= 5:
        s = v*.9 if v > 90 else v*.84 if v > 50 else v*.68
        s = min(s, SPEED[cls]*1.25)
        if cls >= 5: s = min(s, 42)
    if link: s = min(s, 50)
    if junction: s = min(s, 28)
    return max(s, 5)

def build(pbf, out, region='', date='', say=lambda pct, msg: None):
    os.makedirs(out, exist_ok=True); t0 = time.time()
    E = osmium.osm
    # ------------------------------------------------------------------ nodi con etichette
    say(2, 'Leggo luoghi e semafori')
    signals = set(); places = []; pois = []; cart = {}
    PL = {'city':0,'town':1,'village':2,'suburb':3,'hamlet':4,'neighbourhood':5,'locality':6,'quarter':3}
    def poi_kind(t):
        a = t.get('amenity')
        if a == 'fuel': return 10
        if a in ('parking',): return 11
        if a in ('hospital','clinic'): return 12
        if a in ('restaurant','bar','pub','cafe','fast_food'): return 13
        if a in ('theatre','nightclub','music_venue','events_venue','arts_centre','cinema','community_centre','social_centre'): return 14
        if a in ('police','pharmacy','post_office','townhall','school','university','bank'): return 15
        if t.get('railway') in ('station','halt') or a == 'bus_station': return 16
        if t.get('aeroway') == 'aerodrome': return 17
        if t.get('tourism') in ('hotel','hostel','camp_site','guest_house','museum','attraction'): return 18
        if t.get('shop') and t.get('shop') not in ('no','vacant'): return 19
        if t.get('office') or t.get('craft') or t.get('healthcare') or a in ('dentist','doctors','veterinary','car_wash','car_rental','charging_station','library','courthouse','fire_station','post_depot','coworking_space','studio'): return 15
        if t.get('leisure') in ('stadium','sports_centre'): return 14
        return None
    civ = []; vie = {}                                     # numeri civici: (lon, lat, via, numero)
    def indirizzo(t):
        s = t.get('addr:street') or t.get('addr:place') or ''; h = t.get('addr:housenumber') or ''
        return vie.setdefault(s, s), h.split(';')[0].split(',')[0].replace(' ', '')[:8]
    def ind_txt(t):
        s, h = indirizzo(t); return (s + ' ' + h).strip()
    fp = osmium.FileProcessor(pbf, E.NODE).with_filter(
        osmium.filter.KeyFilter('highway','place','amenity','railway','aeroway','tourism','shop','leisure','barrier','office','craft','healthcare','addr:housenumber'))
    for n in fp:
        t = n.tags; hh = t.get('highway'); ct = {'traffic_signals':1,'stop':2,'give_way':3,'speed_camera':4}.get(hh) or (5 if t.get('railway') == 'level_crossing' else 6 if t.get('barrier') == 'toll_booth' else 0)
        if ct and not (ct == 4 and not AUTOVELOX): cart[n.id] = (ct, n.location.lon, n.location.lat, limite(t.get('maxspeed')), t.get('direction') or t.get('traffic_signals:direction') or '')
        if t.get('highway') == 'traffic_signals': signals.add(n.id); continue
        if 'addr:housenumber' in t:
            s_, h_ = indirizzo(t)
            if s_ and h_: civ.append((n.location.lon, n.location.lat, s_, h_))
        p = t.get('place'); nm = nome(t)
        if p in PL and nm:
            pop = re.sub(r'\D', '', t.get('population') or '') or '0'
            places.append((n.location.lon, n.location.lat, PL[p], nm, int(pop[:9]))); continue
        k = poi_kind(t)
        if k is not None:
            nm = nm or (t.get('brand') if k == 10 else None)
            if nm: pois.append((n.location.lon, n.location.lat, k, nm, ind_txt(t)))
    # ------------------------------------------------------------------ strade e linee
    say(8, 'Leggo le strade')
    refs = []; xs = []; ys = []; off = [0]; W_ = []        # W_: attributi per via
    lines = []                                             # (tipo, wkt-coord) fiumi/ferrovie/coste/sentieri
    names = {'': 0}; nblob = bytearray(b'\0')
    def nid(s):
        b = lat1(s)
        k = b.decode('latin-1')
        if k not in names: names[k] = len(nblob); nblob.extend(b + b'\0')
        return names[k]
    from array import array
    wayid = {}
    refs = array('q'); lo = array('i'); la = array('i'); off = array('q', [0])
    fp = osmium.FileProcessor(pbf, E.NODE | E.WAY).with_locations()
    fp = fp.with_filter(osmium.filter.EntityFilter(E.WAY)).with_filter(
        osmium.filter.KeyFilter('highway','waterway','railway','natural','amenity','tourism','leisure','shop','aeroway','office','craft','healthcare','addr:housenumber'))
    cnt = 0
    for w in fp:
        t = w.tags; h = t.get('highway'); cnt += 1
        if cnt % 100000 == 0: say(min(30, 8 + cnt/100000), 'Leggo le strade (%d mila)' % (cnt//1000))
        kind = None; disp = 6
        if h:
            base = h[:-5] if h.endswith('_link') else h
            if base in CLS and t.get('area') != 'yes':
                acc = t.get('motor_vehicle') or t.get('motorcar') or t.get('vehicle') or t.get('access')
                lim = 128 if acc in ('destination','customers','permit','residents') else 0
                cond = ' '.join(t.get(q) or '' for q in ('motor_vehicle:conditional','motorcar:conditional','vehicle:conditional','access:conditional'))
                if re.search(r'\b(no|private|permit|destination)\b', cond) and 'no @ (weight' not in cond or t.get('zone:traffic') == 'IT:ztl': lim = 64
                drive = acc not in ('no','private','agricultural','forestry','delivery','emergency') or acc == 'destination'
                if h == 'service' and t.get('service') in ('parking_aisle','driveway','drive-through','emergency_access'): drive = False
                c = CLS[base]; link = h.endswith('_link'); jn = t.get('junction') in ('roundabout','circular')
                ow = t.get('oneway'); o = 1 if ow in ('yes','1','true') or jn or (base == 'motorway' and ow != 'no') else -1 if ow in ('-1','reverse') else 0
                if ow == 'reversible': drive = False
                ref = t.get('ref') or ''; nm = nome(t) or ''
                if link and not nm:
                    d = t.get('destination') or ''
                    nm = ('dir. ' + d.replace(';', ', ')) if d else ''
                full = (ref.split(';')[0] + ' ' + nm).strip() if ref and nm and nm != ref else nm or ref
                toll = t.get('toll') == 'yes'
                kind = ('R', c, link, jn, o, drive, nid(full), nid(ref.split(';')[0] if ref else ''), nm if not link else '',
                        ref if toll else '', speed_of(c, link, t.get('maxspeed'), jn), toll, limite(t.get('maxspeed')), lim)
                if c <= 6: wayid[w.id] = len(W_)
            elif base in ('track','pedestrian','footway','path','cycleway'):
                if base in ('track','pedestrian'): kind = ('L', 6)
        elif t.get('waterway') in ('river','canal'): kind = ('L', 3)
        elif t.get('railway') in ('rail','light_rail') and not t.get('service'): kind = ('L', 4)
        elif t.get('natural') == 'coastline': kind = ('C',)
        k = poi_kind(t) if not h else None
        ca = 'addr:housenumber' in t and not h
        if kind is None and k is None and not ca: continue
        try: pts = [(n.ref, n.x, n.y) for n in w.nodes if n.location.valid()]
        except Exception: continue
        if len(pts) < 2: continue
        if k is not None and (nome(t) or (k == 10 and t.get('brand'))):
            pois.append((sum(p[1] for p in pts)/len(pts)/1e7, sum(p[2] for p in pts)/len(pts)/1e7, k, nome(t) or t.get('brand'), ind_txt(t)))
        if ca:
            s_, h_ = indirizzo(t)
            if s_ and h_: civ.append((sum(q[1] for q in pts)/len(pts)/1e7, sum(q[2] for q in pts)/len(pts)/1e7, s_, h_))
        if kind is None: continue
        for r, a, b in pts: refs.append(r); lo.append(a); la.append(b)
        off.append(len(refs)); W_.append(kind)
    refs = np.frombuffer(refs, np.int64); X, Y = merc(np.frombuffer(lo, np.int32)/1e7, np.frombuffer(la, np.int32)/1e7)
    LAT = np.frombuffer(la, np.int32)/1e7; off = np.frombuffer(off, np.int64); nw = len(W_)
    if not nw: raise RuntimeError('Nessuna strada nel file')
    mpu = 40075016.686 * np.cos(np.radians(LAT)) / W
    # ------------------------------------------------------------------ grafo completo
    say(32, 'Costruisco il grafo stradale')
    isR = np.array([k[0] == 'R' and k[5] for k in W_])
    wid = np.repeat(np.arange(nw), np.diff(off)); rp = isR[wid]
    uniq, inv = np.unique(refs, return_inverse=True)
    c = np.bincount(inv[rp], minlength=len(uniq))
    ends = np.zeros(len(uniq), bool); ends[inv[off[:-1][isR]]] = True; ends[inv[off[1:][isR]-1]] = True
    junc = (c > 1) | ends
    sig = np.isin(uniq, np.fromiter(signals, np.int64, len(signals))) if signals else np.zeros(len(uniq), bool)
    seglen = np.zeros(len(refs)); seglen[1:] = np.hypot(np.diff(X), np.diff(Y)) * mpu[1:]
    cum = np.cumsum(seglen); Eu = []; Ev = []; Ea = []; Eb = []; Ew = []
    pj = junc[inv]
    for wi in np.nonzero(isR)[0]:
        a, b = off[wi], off[wi+1]; cut = np.nonzero(pj[a:b])[0] + a; last = cut[0]
        for e in cut[1:]:
            while e - last > 120 or cum[e] - cum[last] > 2600:   # strade lunghe: nodi intermedi, cosi' ogni arco parte vicino a dove passa
                m = min(last + 120, max(last + 1, int(np.searchsorted(cum[last:e], cum[last] + 2200)) + last))
                if m >= e: break
                junc[inv[m]] = True; Eu.append(inv[last]); Ev.append(inv[m]); Ea.append(last); Eb.append(m); Ew.append(wi); last = m
            Eu.append(inv[last]); Ev.append(inv[e]); Ea.append(last); Eb.append(e); Ew.append(wi); last = e
    Eu = np.array(Eu); Ev = np.array(Ev); Ea = np.array(Ea); Eb = np.array(Eb); Ew = np.array(Ew)
    # componente connessa principale
    par = {}
    def find(a):
        r = a
        while par.get(r, r) != r: r = par[r]
        while par.get(a, a) != a: par[a], a = r, par[a]
        return r
    for a, b in zip(Eu.tolist(), Ev.tolist()):
        ra, rb = find(a), find(b)
        if ra != rb: par[ra] = rb
    roots = np.array([find(a) for a in Eu.tolist()]); vals, cc = np.unique(roots, return_counts=True)
    ok = np.isin(roots, vals[cc >= max(20, cc.max()*0.02)]); Eu, Ev, Ea, Eb, Ew = Eu[ok], Ev[ok], Ea[ok], Eb[ok], Ew[ok]
    first = np.zeros(len(uniq), np.int64); first[inv] = np.arange(len(inv))
    nodes = np.unique(np.concatenate([Eu, Ev])); nx, ny = X[first[nodes]], Y[first[nodes]]
    ck = ((nx >> CELL) << 16) | (ny >> CELL); order = np.argsort(ck, kind='stable')
    nodes, nx, ny, ck = nodes[order], nx[order], ny[order], ck[order]
    gid = np.full(len(uniq), -1); gid[nodes] = np.arange(len(nodes)); N = len(nodes)
    # archi orientati
    F = []; T = []; A = []; B = []; WI = []; REV = []
    owv = np.array([k[4] if k[0] == 'R' else 0 for k in W_]); o = owv[Ew]
    fw = o >= 0; bw = o <= 0
    F = np.concatenate([gid[Eu][fw], gid[Ev][bw]]); T = np.concatenate([gid[Ev][fw], gid[Eu][bw]])
    A = np.concatenate([Ea[fw], Ea[bw]]); B = np.concatenate([Eb[fw], Eb[bw]]); WI = np.concatenate([Ew[fw], Ew[bw]])
    REV = np.concatenate([np.zeros(fw.sum(), bool), np.ones(bw.sum(), bool)])
    od = np.argsort(F, kind='stable'); F, T, A, B, WI, REV = (a[od] for a in (F, T, A, B, WI, REV)); M = len(F)
    fst = np.searchsorted(F, np.arange(N+1))
    clsv = np.array([k[1] if k[0] == 'R' else 9 for k in W_]); spd = np.array([k[10] if k[0] == 'R' else 1. for k in W_])
    nmv = np.array([k[6] if k[0] == 'R' else 0 for k in W_])
    flg = np.array([(k[1] | (8 if k[2] else 0) | (16 if k[3] else 0) | (32 if k[11] else 0) | k[13]) if k[0] == 'R' else 0 for k in W_])
    L = np.maximum(1, np.rint(cum[B] - cum[A])); sigN = sig[nodes]
    TM = np.rint(L / (spd[WI]/3.6) * 10 + np.where(sigN[T], 60, 0) + np.where(clsv[WI] >= 4, 12, 0))
    LONx = np.frombuffer(lo, np.int32)/1e7; FLa = flg[WI].copy(); rt = np.zeros(M); cache = {}
    for e in np.nonzero(FLa & 32)[0].tolist():
        m_ = int(A[e]+B[e])//2; r_ = toll_rate(W_[WI[e]][9], LONx[m_], LAT[m_]); rt[e] = r_
        if r_ == 0: FLa[e] &= ~32
    L = np.minimum(L, 65535).astype(int); TM = np.clip(TM, 1, 65535).astype(int); TO = np.minimum(np.rint(L*rt), 65535).astype(int)
    # barriere a importo fisso: si aggiungono all'arco che passa davanti al casello (una volta per direzione)
    if PED and not MODO:
        cand = np.nonzero((flg[WI] & 32) | (clsv[WI] <= 1))[0]; cm = (A[cand]+B[cand])//2
        for nm_, bla, blo, eur in PED['booths']:
            near = cand[(abs(LAT[cm]-bla) < .03) & (abs(LONx[cm]-blo) < .04)]
            if not len(near): continue
            (px_,), (py_,) = merc([blo], [bla]); lim_ = 80/(40075016.686*math.cos(math.radians(bla))/W)
            for e in near.tolist():
                pts = [(int(X[p]), int(Y[p])) for p in range(int(A[e]), int(B[e])+1)]
                if REV[e]: pts.reverse()
                best = (1e18, 0.); n_ = len(pts)-1
                for q in range(n_):
                    ax, ay = pts[q]; dx, dy = pts[q+1][0]-ax, pts[q+1][1]-ay; l2 = dx*dx+dy*dy; u = min(1., max(0., ((px_-ax)*dx+(py_-ay)*dy)/l2)) if l2 else 0.
                    d_ = math.hypot(ax+u*dx-px_, ay+u*dy-py_)
                    if d_ < best[0]-1e-6: best = (d_, q+u)
                if best[0] <= lim_ and best[1] < n_-1e-9: TO[e] = min(65535, TO[e]+round(eur*1000)); FLa[e] |= 32
    MSv = np.array([k[12] if k[0] == 'R' else 0 for k in W_]); MS = MSv[WI]
    # zone a traffico limitato (aree)
    ztl = []
    for a in osmium.FileProcessor(pbf).with_areas(osmium.filter.KeyFilter('boundary')).with_filter(osmium.filter.EntityFilter(E.AREA)):
        if a.tags.get('boundary') in ('limited_traffic_zone', 'low_emission_zone') and (a.tags.get('boundary') == 'limited_traffic_zone' or MODO == 0):
            try: ztl.append(shapely.from_wkb(bytes.fromhex(osmium.geom.WKBFactory().create_multipolygon(a))))
            except Exception: pass
    if ztl:
        em = (A+B)//2; q = STRtree(ztl).query(shapely.points(np.stack([LONx[em], LAT[em]], 1)), predicate='within'); FLa[np.unique(q[0])] |= 64
    # divieti e obblighi di svolta
    say(40, 'Leggo i divieti di svolta')
    viaset = defaultdict(list)
    for r in osmium.FileProcessor(pbf, E.RELATION).with_filter(osmium.filter.KeyFilter('restriction', 'restriction:motorcar', 'restriction:motor_vehicle')):
        t = r.tags; k = t.get('restriction:motorcar') or t.get('restriction:motor_vehicle') or t.get('restriction') or ''
        if not k.startswith(('no_', 'only_')) or 'motorcar' in (t.get('except') or ''): continue
        fr = [m.ref for m in r.members if m.role == 'from' and m.type == 'w']; to = [m.ref for m in r.members if m.role == 'to' and m.type == 'w']; vi = [m.ref for m in r.members if m.role == 'via' and m.type == 'n']
        if len(vi) == 1 and fr and to: viaset[vi[0]].append((k, fr, to))
    ban = defaultdict(set); nrel = 0
    if viaset:
        vid = np.fromiter(viaset, np.int64, len(viaset)); pos_ = np.searchsorted(uniq, vid); inT = np.argsort(T, kind='stable'); Ts = T[inT]
        for v_, p_ in zip(vid.tolist(), pos_.tolist()):
            if p_ >= len(uniq) or uniq[p_] != v_ or gid[p_] < 0: continue
            g_ = int(gid[p_]); outs = range(int(fst[g_]), int(fst[g_+1])); ins = inT[np.searchsorted(Ts, g_):np.searchsorted(Ts, g_+1)].tolist()
            for k, fr, to in viaset[v_]:
                fw_ = {wayid.get(q) for q in fr} - {None}; tw_ = {wayid.get(q) for q in to} - {None}
                if not fw_ or not tw_: continue
                tg = {int(T[e]) for e in outs if WI[e] in tw_}
                if k.startswith('only_'): bad = {int(T[e]) for e in outs} - tg if tg else set()
                else: bad = tg
                if not bad: continue
                nrel += 1
                for e in ins:
                    if WI[e] in fw_:
                        b_ = bad if k == 'no_u_turn' or k.startswith('only_') else bad - {int(F[e])}
                        ban[(g_, int(F[e]))] |= b_
    ban = {k: sorted(v) for k, v in ban.items() if v}
    with open(os.path.join(out, 'TURN.BIN'), 'wb') as f:
        ks = sorted(ban); f.write(struct.pack('<4sII', b'CRU1', len(ks), sum(len(ban[k]) for k in ks))); st_ = 0
        for k in ks: f.write(struct.pack('<IIII', k[0], k[1], st_, len(ban[k]))); st_ += len(ban[k])
        for k in ks: f.write(struct.pack('<%dI' % len(ban[k]), *ban[k]))
    # cartelli: posizione, verso di marcia, valore
    say(43, 'Leggo i cartelli')
    sg = []
    if cart:
        cid = np.array(sorted(cart), np.int64); hit = np.nonzero(np.isin(refs, cid) & (clsv[wid] <= 6))[0]; dirs = defaultdict(set)
        for h_ in hit.tolist():
            n_ = int(refs[h_]); ct, lo_, la_, v_, dr = cart[n_]; w_ = int(wid[h_]); a_, b_ = int(off[w_]), int(off[w_+1])-1
            if ct not in (2, 3, 4): dirs[n_].add(-1); continue
            if dr in ('forward', 'backward'): f_ = dr == 'forward'
            elif ct == 4 or dr in ('both',): dirs[n_].add(-1); continue
            elif W_[w_][4]: f_ = W_[w_][4] > 0
            else:                                              # senza verso: guida verso l'incrocio piu' vicino
                q1 = next((q for q in range(h_, b_+1) if junc[inv[q]] and q != h_), b_); q0 = next((q for q in range(h_, a_-1, -1) if junc[inv[q]] and q != h_), a_)
                f_ = abs(cum[q1]-cum[h_]) <= abs(cum[h_]-cum[q0])
            p0, p1 = (max(a_, h_-1), h_) if h_ > a_ else (h_, min(b_, h_+1)); dx, dy = int(X[p1]-X[p0]), int(Y[p1]-Y[p0])
            if not f_: dx, dy = -dx, -dy
            dirs[n_].add(int(round(math.atan2(dy, dx)*250/(2*math.pi))) % 250)
        for n_, ds in dirs.items():
            ct, lo_, la_, v_, _ = cart[n_]; (x_,), (y_,) = merc([lo_], [la_])
            for d_ in ({-1} if -1 in ds else ds): sg.append((((int(x_) >> 13) << 16) | (int(y_) >> 13), int(x_), int(y_), ct, 255 if d_ < 0 else d_, min(v_, 255)))
    sg.sort()
    with open(os.path.join(out, 'SIGNS.BIN'), 'wb') as f:
        f.write(struct.pack('<4sI', b'CRG2', len(sg)))
        for _, x_, y_, ct, d_, v_ in sg: f.write(struct.pack('<iiBBBB', x_, y_, ct, d_, v_, 0))
    FL = FLa; CL = clsv[WI]
    # ------------------------------------------------------------------ rete principale contratta
    say(45, 'Preparo la rete principale')
    main = CL <= 4
    mo = np.bincount(F[main], minlength=N); mi = np.bincount(T[main], minlength=N)
    nb = defaultdict(set); attr = defaultdict(set)
    Fl, Tl, FLl = F.tolist(), T.tolist(), FL.tolist()
    for e in np.nonzero(main)[0].tolist():
        a, b = Fl[e], Tl[e]; nb[a].add(b); nb[b].add(a); k = (FLl[e] & 0xE0, (FLl[e] & 7) == 0); attr[a].add(k); attr[b].add(k)
    inov = np.zeros(N, bool)
    for a, s in nb.items():
        inov[a] = not (len(s) == 2 and len(attr[a]) == 1 and ((mo[a] == 1 and mi[a] == 1) or (mo[a] == 2 and mi[a] == 2)))
    for v_, f_ in ban:
        if mo[v_]+mi[v_]: inov[v_] = True
    fstl = fst.tolist(); mainl = main.tolist(); Ll, TMl, TOl = L.tolist(), TM.tolist(), TO.tolist()
    for _ in range(2):                                      # spezza le catene piu' lunghe di 3 km
        for a in np.nonzero(inov)[0].tolist():
            for e in range(fstl[a], fstl[a+1]):
                if not mainl[e]: continue
                p, q, d = a, Tl[e], Ll[e]; steps = 0
                while not inov[q] and steps < 5000:
                    if d > 3000: inov[q] = True; break
                    nx_ = [f for f in range(fstl[q], fstl[q+1]) if mainl[f] and Tl[f] != p]
                    if not nx_: inov[q] = True; break
                    p, q, d = q, Tl[nx_[0]], d + Ll[nx_[0]]; steps += 1
    ovn = np.nonzero(inov)[0]; ovi = np.full(N, 0xFFFFFFFF, np.int64); ovi[ovn] = np.arange(len(ovn))
    unp = bytearray(); oe = bytearray(); ofst = [0]; no = 0
    for a in ovn.tolist():
        for e in range(fstl[a], fstl[a+1]):
            if not mainl[e]: continue
            p, q, d, tm, tl = a, Tl[e], Ll[e], TMl[e], TOl[e]; st = [e - fstl[a]]; fl = FLl[e]; good = True
            while not inov[q]:
                c_ = [f for f in range(fstl[q], fstl[q+1]) if mainl[f] and Tl[f] != p]
                if not c_ or len(st) > 250: good = False; break
                f = c_[0]; st.append(f - fstl[q]); p, q = q, Tl[f]; d += Ll[f]; tm += TMl[f]; tl += TOl[f]
            if not good or q == a: continue
            oe += struct.pack('<IIHHHBBII', int(ovi[q]), len(unp), min(d, 65535), min(tm, 65535), min(tl, 65535), fl, len(st), Tl[e], p); unp += bytes(st); no += 1
        ofst.append(no)
    # ------------------------------------------------------------------ scrive grafo
    say(55, 'Scrivo il grafo')
    cells, cst = np.unique(ck, return_index=True); cst = np.append(cst, N)
    Xl, Yl = X.tolist(), Y.tolist(); body = bytearray(); cidx = []
    for i, k in enumerate(cells.tolist()):
        a, b = int(cst[i]), int(cst[i+1]); ox, oy = (k >> 16) << CELL, (k & 0xffff) << CELL
        e0, e1 = fstl[a], fstl[b]; nd = bytearray(); ed = bytearray(); g = bytearray()
        for n in range(a, b): nd += struct.pack('<HHII', int(nx[n])-ox, int(ny[n])-oy, fstl[n]-e0, int(ovi[n]))
        for e in range(e0, e1):
            pa, pb = int(A[e]), int(B[e]); pts = [(Xl[p], Yl[p]) for p in range(pa, pb+1)]
            if REV[e]: pts.reverse()
            if len(pts) > 2: pts = simplify(pts, 14)
            q = []; px, py = pts[0]
            for x, y in pts[1:]:
                n_ = max(1, -(-max(abs(x-px), abs(y-py)) // 30000)); sx, sy = px, py
                for j in range(1, n_+1):
                    ix, iy = sx + (x-sx)*j//n_, sy + (y-sy)*j//n_; q.append((ix-px, iy-py)); px, py = ix, iy
            go = len(g)//4
            for dx, dy in q[:255]: g += struct.pack('<hh', dx, dy)
            ed += struct.pack('<IIIHHHBBBBH', Tl[e], int(nmv[WI[e]]), go, Ll[e], TMl[e], TOl[e], min(len(q), 255), FLl[e], int(MS[e]), 0, 0)
        blob = struct.pack('<III', b-a, e1-e0, len(g)//4) + nd + ed + g; blob += b'\0' * (-len(blob) % 4)
        cidx.append((k, a, len(body), len(blob))); body += blob
    with open(os.path.join(out, 'GRAPH.BIN'), 'wb') as f:
        f.write(struct.pack('<4sIII', b'CRG3', len(cidx), N, M) + b''.join(struct.pack('<IIII', *c) for c in cidx) + body)
    with open(os.path.join(out, 'MAIN.BIN'), 'wb') as f:
        f.write(struct.pack('<4sIII', b'CRM2', len(ovn), no, len(unp)))
        f.write(np.array(ofst, '<u4').tobytes()); f.write(ovn.astype('<u4').tobytes())
        f.write(np.stack([nx[ovn], ny[ovn]], 1).astype('<i4').tobytes()); f.write(oe); f.write(unp)
    # ------------------------------------------------------------------ aree
    say(62, 'Leggo boschi, acque e centri abitati')
    polys = []; comuni = []; cn = []
    wkb = osmium.geom.WKBFactory()
    fp = osmium.FileProcessor(pbf).with_areas(osmium.filter.KeyFilter('landuse','natural','leisure','boundary','waterway','water')).with_filter(
        osmium.filter.EntityFilter(E.AREA))
    for a in fp:
        t = a.tags; ty = None
        lu, na = t.get('landuse'), t.get('natural')
        if na == 'water' or t.get('waterway') == 'riverbank' or lu == 'reservoir': ty = 2
        elif lu == 'forest' or na == 'wood' or t.get('leisure') in ('park','nature_reserve') and lu is None and t.get('leisure') == 'park': ty = 1
        elif lu in ('residential','industrial','commercial','retail'): ty = 0
        adm = t.get('boundary') == 'administrative' and t.get('admin_level') == '8' and nome(t)
        if ty is None and not adm: continue
        try: g = shapely.from_wkb(bytes.fromhex(wkb.create_multipolygon(a)))
        except Exception: continue
        if adm: comuni.append(g); cn.append(nome(t))
        if ty is not None: polys.append((ty, g))
    def tomerc(g):
        def f(c): x, y = merc(c[:, 0], c[:, 1]); return np.stack([x, y], 1).astype(float)
        return shapely.transform(g, f)
    pg = tomerc(np.array([p[1] for p in polys], object)) if polys else np.array([], object); pt = [p[0] for p in polys]
    # mare: dalle linee di costa (acqua a destra)
    coast = [shapely.LineString(np.stack([X[off[i]:off[i+1]], Y[off[i]:off[i+1]]], 1)) for i, k in enumerate(W_) if k[0] == 'C']
    bx0, by0, bx1, by1 = int(X[rp].min())-20000, int(Y[rp].min())-20000, int(X[rp].max())+20000, int(Y[rp].max())+20000
    sea = []
    if coast:
        try:
            m = shapely.line_merge(shapely.union_all(coast)); ls = list(m.geoms) if hasattr(m, 'geoms') else [m]; ext = []; box = shapely.box(bx0, by0, bx1, by1)
            for l in ls:
                if l.is_ring: continue
                for (x, y) in (l.coords[0], l.coords[-1]):
                    d = [(x-bx0, (bx0, y)), (bx1-x, (bx1, y)), (y-by0, (x, by0)), (by1-y, (x, by1))]; ext.append(shapely.LineString([(x, y), min(d)[1]]))
            pc = shapely.get_parts(shapely.polygonize([shapely.union_all(ls + ext + [box.exterior])]))
            segs = [];
            for l in ls:
                c_ = np.array(l.coords)
                for j in np.linspace(0, len(c_)-2, min(40, len(c_)-1)).astype(int):
                    (x0, y0), (x1, y1) = c_[j], c_[j+1]; n_ = math.hypot(x1-x0, y1-y0) or 1
                    segs.append((((x0+x1)/2 - (y1-y0)/n_*3, (y0+y1)/2 + (x1-x0)/n_*3), ((x0+x1)/2 + (y1-y0)/n_*3, (y0+y1)/2 - (x1-x0)/n_*3)))   # (acqua, terra)
            vote = np.zeros(len(pc)); tr = STRtree(pc)
            for side, v in ((0, 1), (1, -1)):
                q = tr.query(shapely.points(np.array([z[side] for z in segs])), predicate='within'); np.add.at(vote, q[1], v)
            sea = [pc[i] for i in np.nonzero(vote > 0)[0]]
        except Exception as ex: say(63, 'Costa non elaborata: %s' % ex)
    # ------------------------------------------------------------------ riquadri mappa
    say(70, 'Disegno i riquadri della mappa')
    with open(os.path.join(out, 'TILES.BIN'), 'wb') as f:
        f.write(b'\0' * 80); hdr = []
        for lv, (sz, sh) in enumerate(LEV):
            tiles = defaultdict(list); T_ = 1 << sz
            tol = [3, 14, 90, 700][lv]; minA = [2e3, 3e5, 8e6, 6e8][lv]; maxc = [9, 4, 3, 1][lv]
            # aree
            pp = [(ty, g) for ty, g in zip(pt, pg)] + [(2, g) for g in sea]
            if pp:
                ar = np.array([p[1] for p in pp], object); keep = shapely.area(ar) > minA; ar = shapely.simplify(ar[keep], tol); tys = [p[0] for p, k in zip(pp, keep) if k]
                for ty, g in zip(tys, ar):
                    if g is None or g.is_empty: continue
                    x0, y0, x1, y1 = g.bounds
                    if not g.is_valid: g = shapely.make_valid(g)
                    for tx in range(int(max(x0, bx0)) >> sz, (int(min(x1, bx1)) >> sz) + 1):
                        for ty_ in range(int(max(y0, by0)) >> sz, (int(min(y1, by1)) >> sz) + 1):
                            ox, oy = tx << sz, ty_ << sz
                            try: cl = shapely.clip_by_rect(g, ox-4*(1<<sh), oy-4*(1<<sh), ox+T_+4*(1<<sh), oy+T_+4*(1<<sh))
                            except Exception: continue
                            if cl.is_empty: continue
                            for q in shapely.get_parts(cl):
                                if q.geom_type != 'Polygon': continue
                                ring = np.array(q.exterior.coords); s0 = ring[:1]
                                rr = [ring] + [x for h in q.interiors for x in (np.array(h.coords), s0)]
                                c_ = np.concatenate(rr); v = np.stack([(c_[:, 0]-ox)/(1<<sh), (c_[:, 1]-oy)/(1<<sh)], 1).round().clip(-32000, 32000).astype('<i2')
                                if 3 < len(v) < 60000: tiles[(tx << 16) | ty_].append((ty, 0, 0, v.tobytes(), len(v)))
            # linee
            for i, k in enumerate(W_):
                if k[0] == 'C': continue
                if k[0] == 'R':
                    if k[1] > maxc or (lv >= 2 and k[2]): continue
                    ty = 7 + (0 if k[1] == 6 else 1 if k[1] == 5 else 6 - k[1]); ln = 16 if k[2] else 0; nmi = k[6] if lv == 0 else k[7]
                    if k[1] == 6 and lv: continue
                else:
                    ty = k[1]; ln = 0; nmi = 0
                    if lv > (1 if ty == 3 else 1 if ty == 4 else 0): continue
                a, b = int(off[i]), int(off[i+1]); pts = simplify(list(zip(Xl[a:b], Yl[a:b])), tol)
                for cc_ in pieces(pts, T_):
                    xs_ = [p[0] for p in cc_]; ys_ = [p[1] for p in cc_]
                    for tx in range(min(xs_) >> sz, (max(xs_) >> sz)+1):
                        for ty_ in range(min(ys_) >> sz, (max(ys_) >> sz)+1):
                            ox, oy = tx << sz, ty_ << sz
                            tiles[(tx << 16) | ty_].append((ty, ln, nmi, b''.join(struct.pack('<hh', (x-ox) >> sh, (y-oy) >> sh) for x, y in cc_), len(cc_)))
            idx = []
            for key in sorted(tiles):
                fs = sorted(tiles[key], key=lambda z: z[0]); blob = struct.pack('<I', len(fs)) + b''.join(struct.pack('<BBHI', a, b_, n_, nm) + g for a, b_, nm, g, n_ in fs)
                idx.append((key, f.tell(), len(blob))); f.write(blob)
            hdr.append((len(idx), idx)); say(74 + lv*4, 'Riquadri livello %d: %d' % (lv, len(idx)))
        h = struct.pack('<4sI', b'CRT1', VERSION)
        for n_, idx in hdr: h += struct.pack('<II', n_, f.tell()); f.write(b''.join(struct.pack('<III', *q) for q in idx))
        f.seek(0); f.write(h)
    # ------------------------------------------------------------------ ricerca
    say(88, 'Indicizzo vie e luoghi')
    ctree = STRtree(comuni) if comuni else None
    pls = [p for p in places if p[2] <= 2]; pll = np.array([(p[0], p[1]) for p in pls]) if pls else None; ptree = STRtree(shapely.points(pll)) if pls else None
    def city_of(lon, lat):
        P = shapely.points(np.stack([lon, lat], 1)); r = [''] * len(P)
        if ptree is not None:
            for i, j in zip(*ptree.query_nearest(P, all_matches=False)): r[i] = pls[j][3]
        if ctree is not None:
            q = ctree.query(P, predicate='within')
            for i, j in zip(q[0], q[1]): r[i] = cn[j]
        return r
    st = [(i, k[8]) for i, k in enumerate(W_) if k[0] == 'R' and k[8] and k[5]]
    recs = []
    if st:
        mid = np.array([(off[i]+off[i+1])//2 for i, _ in st]); LO = np.frombuffer(lo, np.int32)[mid]/1e7
        cy = city_of(LO, LAT[mid]); grp = defaultdict(list)
        for (i, nm), m_, c_ in zip(st, mid.tolist(), cy): grp[(nm, c_)].append(m_)
        chi = defaultdict(list)
        if civ:
            cc = city_of(np.array([q[0] for q in civ]), np.array([q[1] for q in civ])); cx_, cy__ = merc([q[0] for q in civ], [q[1] for q in civ]); kk = {}
            for q, c_, a_, b_ in zip(civ, cc, cx_.tolist(), cy__.tolist()): chi[(kk.setdefault(q[2], ascii_key(q[2])), c_)].append((int(re.match(r'\d*', q[3]).group() or 0), q[3], a_, b_))
        for (nm, c_), v in grp.items(): m_ = v[len(v)//2]; recs.append((Xl[m_], Yl[m_], 9, nm, c_, '', chi.get((ascii_key(nm), c_))))
    if places:
        x, y = merc([p[0] for p in places], [p[1] for p in places]); cy = city_of(np.array([p[0] for p in places]), np.array([p[1] for p in places]))
        for p, a, b, c_ in zip(places, x.tolist(), y.tolist(), cy): recs.append((a, b, p[2], p[3], '' if c_ == p[3] else c_, '', None))
    if pois:
        x, y = merc([p[0] for p in pois], [p[1] for p in pois]); cy = city_of(np.array([p[0] for p in pois]), np.array([p[1] for p in pois]))
        for p, a, b, c_ in zip(pois, x.tolist(), y.tolist(), cy): recs.append((a, b, p[2], p[3], c_, p[4], None))
    recs.sort(key=lambda r: ascii_key(r[3]))
    STOP = set('VIA VIALE PIAZZA PIAZZALE CORSO STRADA LARGO VICOLO DEL DELLA DELLE DEGLI DEI DI DA DE DAL E IL LA LO LE GLI AL ALLA IN CON SAN SANTA SANTO RAMO CALLE LOCALITA PROVINCIALE STATALE COMUNALE'.split())
    keys = []
    for i, r in enumerate(recs):
        w_ = ascii_key(r[3]).split(); u = [z for z in w_ if z not in STOP] or w_[:1]
        for z in set(u): keys.append((z.encode()[:8].ljust(8, b'\0'), r[2], i))
    keys.sort()
    with open(os.path.join(out, 'SEARCH.BIN'), 'wb') as f:
        f.write(struct.pack('<4sII', b'CRS1', len(recs), len(keys)))
        for k, _, i in keys: f.write(k + struct.pack('<I', i))
        ab = bytearray(); na = 0
        for x, y, ty, nm, c_, ad, ch in recs:
            v = sorted(set(ch))[:65535] if ch else []
            f.write(struct.pack('<iiBBHI', x, y, ty, 0, len(v), na) + lat1(nm, 39).ljust(40, b'\0') + lat1(c_, 27).ljust(28, b'\0') + lat1(ad, 31).ljust(32, b'\0'))
            for _, h_, a_, b_ in v: ab += struct.pack('<ii8s', a_, b_, lat1(h_, 8))
            na += len(v)
    with open(os.path.join(out, 'ADDR.BIN'), 'wb') as f: f.write(struct.pack('<4sI', b'CRA1', na) + ab)
    pk = sorted((r[2], i) for i, r in enumerate(recs) if 10 <= r[2] <= 19)
    with open(os.path.join(out, 'POI.BIN'), 'wb') as f:
        f.write(struct.pack('<4sI', b'CRO1', len(pk)))
        for ty, i in pk: f.write(struct.pack('<iiI', recs[i][0], recs[i][1], ty << 24 | i))
    # etichette di localita' sulla mappa
    pr = sorted(places, key=lambda p: (p[2], -p[4])); x, y = merc([p[0] for p in pr], [p[1] for p in pr]) if pr else ([], [])
    with open(os.path.join(out, 'PLACES.BIN'), 'wb') as f:
        f.write(struct.pack('<4sI', b'CRP1', len(pr)))
        for p, a, b in zip(pr, x, y): f.write(struct.pack('<iiB23s', int(a), int(b), p[2], lat1(p[3], 22)))
    with open(os.path.join(out, 'NAMES.BIN'), 'wb') as f: f.write(nblob)
    l0 = 30.; _, ty_ = merc(np.zeros(4201), l0 + np.arange(4201)*.01)
    with open(os.path.join(out, 'META.BIN'), 'wb') as f:
        cx, cy = (int(np.median(nx)), int(np.median(ny)))
        if pr: cx, cy = int(x[0]), int(y[0])
        f.write(struct.pack('<4sI16s32siiiiii', b'CRX1', VERSION, lat1(date, 15), lat1(region, 31), cx, cy, 3000, len(ty_), MODO, int(PED.get('end', 0)*1000) if not MODO else 0) + ty_.astype('<i4').tobytes())
    say(100, 'Mappa pronta'); size = sum(os.path.getsize(os.path.join(out, q)) for q in os.listdir(out))
    return dict(nodi=N, archi=M, principali=len(ovn), archi_principali=no, voci=len(recs), attivita=len(pois), civici=na, divieti=nrel, cartelli=len(sg), ztl=int(((FLa & 64) > 0).sum()), pedaggi=PED.get('data'), byte=size, secondi=round(time.time()-t0))

def pieces(pts, mx):
    """Spezza una linea in tratti di al piu' 21 punti che stanno in un riquadro di lato mx."""
    r = [pts[0]]; x0 = x1 = pts[0][0]; y0 = y1 = pts[0][1]
    for x, y in pts[1:]:
        px, py = r[-1]; n = max(1, -(-max(abs(x-px), abs(y-py)) // mx))
        for j in range(1, n+1):
            qx, qy = px+(x-px)*j//n, py+(y-py)*j//n
            if len(r) > 20 or max(x1, qx)-min(x0, qx) > mx or max(y1, qy)-min(y0, qy) > mx:
                yield r; r = [r[-1]]; x0 = x1 = r[0][0]; y0 = y1 = r[0][1]
            r.append((qx, qy)); x0 = min(x0, qx); x1 = max(x1, qx); y0 = min(y0, qy); y1 = max(y1, qy)
    if len(r) > 1: yield r

def simplify(p, tol):
    """Douglas-Peucker iterativo."""
    n = len(p)
    if n < 3: return p
    keep = [False]*n; keep[0] = keep[-1] = True; st = [(0, n-1)]; t2 = tol*tol
    while st:
        a, b = st.pop()
        if b - a < 2: continue
        ax, ay = p[a]; dx, dy = p[b][0]-ax, p[b][1]-ay; d2 = dx*dx+dy*dy; m = -1; mi = 0
        for i in range(a+1, b):
            ex, ey = p[i][0]-ax, p[i][1]-ay
            if d2 == 0: d = ex*ex+ey*ey
            else:
                u = (ex*dx+ey*dy)/d2
                if u <= 0: d = ex*ex+ey*ey
                elif u >= 1: d = (ex-dx)**2+(ey-dy)**2
                else: c = ex*dy-ey*dx; d = c*c/d2
            if d > m: m, mi = d, i
        if m > t2: keep[mi] = True; st.append((a, mi)); st.append((mi, b))
    return [q for q, k in zip(p, keep) if k]

def da_programma(a):
    """--converti: file avanzamento, pbf, cartella, nome, data, tabella pedaggi, modo pedaggi, autovelox."""
    global MODO, AUTOVELOX
    def scrivi(t):
        try:
            with open(a[0], 'w', encoding='utf-8') as f: f.write(t)
        except OSError: pass                   # su Windows puo' essere in lettura: si aggiorna al giro dopo
    try:
        if a[5]: carica_pedaggi(a[5])
        MODO = int(a[6]); AUTOVELOX = a[7] == '1'
        build(a[1], a[2], a[3], a[4], lambda p, m: scrivi('%3d%% %s' % (p, m))); return 0
    except BaseException as e:
        for _ in range(5): scrivi('%s: %s' % (type(e).__name__, e)); time.sleep(.1)
        return 1

if __name__ == '__main__':
    import sys
    if len(sys.argv) > 5 and sys.argv[5]: carica_pedaggi(sys.argv[5])
    if len(sys.argv) > 6: MODO = int(sys.argv[6])
    if len(sys.argv) > 7: AUTOVELOX = sys.argv[7] == '1'
    print(build(sys.argv[1], sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else '', sys.argv[4] if len(sys.argv) > 4 else time.strftime('%d/%m/%Y'), lambda p, m: print('%3d%% %s' % (p, m), flush=True)))
