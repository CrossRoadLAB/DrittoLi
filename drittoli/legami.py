"""Collega fra loro le zone messe sulla scheda: scrive CRLAB/ZONE.BIN.
Le mappe di Geofabrik contengono per intero le strade che passano il confine, quindi due zone vicine hanno un tratto in comune.
Alla fine di quel tratto si mette un passaggio; per ogni zona si calcolano i tempi fra le celle della mappa e i passaggi."""
import heapq, math, os, struct
from collections import defaultdict
import numpy as np

CELL, COP, TAB = 15, 14, 16               # lati delle celle: grafo, copertura, tabelle dei tempi
NESSUNO = 65535; MASSIMO = 48             # passaggi al massimo per ogni coppia di zone e verso
_OE = np.dtype([('to', '<u4'), ('unp', '<u4'), ('len', '<u2'), ('tm', '<u2'), ('tl', '<u2'), ('fl', 'u1'), ('n', 'u1'), ('first', '<u4'), ('last', '<u4')])
_GN = np.dtype([('x', '<u2'), ('y', '<u2'), ('e', '<u4'), ('ov', '<u4')])
_GE = np.dtype([('to', '<u4'), ('nm', '<u4'), ('g', '<u4'), ('len', '<u2'), ('tm', '<u2'), ('tl', '<u2'), ('ng', 'u1'), ('fl', 'u1'), ('ms', 'u1'), ('f2', 'u1'), ('rs', '<u2')])

class Zona:
    def __init__(s, d):
        s.dir = d; b = open(os.path.join(d, 'MAIN.BIN'), 'rb').read(); g, n, m, _ = struct.unpack('<4sIII', b[:16]); assert g == b'CRM2'; o = 16
        s.n = n; s.ofst = np.frombuffer(b, '<u4', n+1, o).tolist(); o += 4*(n+1); s.full = np.frombuffer(b, '<u4', n, o); o += 4*n
        s.xy = np.frombuffer(b, '<i4', 2*n, o).reshape(-1, 2).astype(np.int64); o += 8*n; s.oe = np.frombuffer(b, _OE, m, o)
        s.G = np.memmap(os.path.join(d, 'GRAPH.BIN'), np.uint8, 'r'); g, nc, s.N, _ = struct.unpack('<4sIII', s.G[:16].tobytes()); assert g == b'CRG3'
        s.idx = np.frombuffer(s.G[16:16+16*nc].tobytes(), '<u4').reshape(-1, 4); s.corpo = 16+16*nc
        s.per = {int(k): i for i, k in enumerate(s.idx[:, 0])}; s.celle = {}
        m = open(os.path.join(d, 'META.BIN'), 'rb').read(80); s.modo = struct.unpack('<i', m[72:76])[0]
        # copertura: quanti nodi stradali in ogni quadretto
        qx = []; qy = []
        for k, _, of, _ in s.idx.tolist():
            nn = int(np.frombuffer(s.G[s.corpo+of:s.corpo+of+4].tobytes(), '<u4')[0]); a = np.frombuffer(s.G[s.corpo+of+12:s.corpo+of+12+12*nn].tobytes(), _GN)
            qx.append((((k >> 16) << CELL) + a['x'].astype(np.int64)) >> COP); qy.append((((k & 0xffff) << CELL) + a['y'].astype(np.int64)) >> COP)
        qx = np.concatenate(qx); qy = np.concatenate(qy); s.cx, s.cy = int(qx.min()), int(qy.min()); s.cw, s.ch = int(qx.max())-s.cx+1, int(qy.max())-s.cy+1
        s.cop = np.minimum(255, np.bincount((qy-s.cy)*s.cw+qx-s.cx, minlength=s.cw*s.ch)).astype(np.uint8)

    def copre(s, x, y): a, b = (x >> COP)-s.cx, (y >> COP)-s.cy; return int(s.cop[b*s.cw+a]) if 0 <= a < s.cw and 0 <= b < s.ch else 0

    def cella(s, cx, cy):
        """Archi delle strade principali della cella: (da, a, punti, len, tm, tl, fl) e il nodo principale di ogni nodo."""
        k = cx << 16 | cy
        if k in s.celle: return s.celle[k]
        r = ([], {})
        if k in s.per:
            _, base, of, ln = s.idx[s.per[k]].tolist(); b = s.G[s.corpo+of:s.corpo+of+ln].tobytes(); nn, ne, _ = struct.unpack('<III', b[:12])
            N = np.frombuffer(b, _GN, nn, 12); E = np.frombuffer(b, _GE, ne, 12+12*nn); g = np.frombuffer(b, '<i2', -1, 12+12*nn+24*ne)
            fr = np.repeat(np.arange(nn), np.diff(np.append(N['e'], ne))); r[1].update((base+i, int(v)) for i, v in enumerate(N['ov']) if v != 0xffffffff)
            for e in np.nonzero((E['fl'] & 7) <= 4)[0].tolist():
                f = int(fr[e]); x, y = (cx << CELL)+int(N['x'][f]), (cy << CELL)+int(N['y'][f]); p = [(x, y)]; a = int(E['g'][e])
                for j in range(int(E['ng'][e])): x += int(g[2*(a+j)]); y += int(g[2*(a+j)+1]); p.append((x, y))
                r[0].append((base+f, int(E['to'][e]), p, int(E['len'][e]), int(E['tm'][e]), int(E['tl'][e]), int(E['fl'][e]), e))
        s.celle[k] = r; return r

    def vicino(s, x, y, dx, dy, tol):
        """Arco principale entro tol unita' dal punto e nello stesso verso: (arco, metri percorsi, lunghezza in unita') o None."""
        best = None; bd = tol
        for cx in range((x >> CELL)-1, (x >> CELL)+2):
            for cy in range((y >> CELL)-1, (y >> CELL)+2):
                for a in s.cella(cx, cy)[0]:
                    p = a[2]; acc = 0.; hit = None
                    for (ax, ay), (bx, by) in zip(p, p[1:]):
                        ux, uy = bx-ax, by-ay; l = math.hypot(ux, uy)
                        if l and min(ax, bx)-tol <= x <= max(ax, bx)+tol and min(ay, by)-tol <= y <= max(ay, by)+tol:
                            u = min(1., max(0., ((x-ax)*ux+(y-ay)*uy)/l/l)); d = math.hypot(ax+u*ux-x, ay+u*uy-y)
                            if d < bd and (ux*dx+uy*dy) >= .7*l*math.hypot(dx, dy): bd = d; hit = acc+u*l
                        acc += l
                    if hit is not None: best = (a, hit, acc)
        return best

def _dijkstra(ad, start, n):
    """Dal nodo o dai nodi di partenza: tempo (decimi, con i pesi delle strade vietate), metri, pedaggio."""
    D = [1 << 60]*n; I = [None]*n; h = []
    for v, t, l, c in start:
        if t < D[v]: D[v] = t; I[v] = (l, c); h.append((t, v))
    heapq.heapify(h)
    while h:
        d, u = heapq.heappop(h)
        if d > D[u]: continue
        l0, c0 = I[u]
        for v, w, l, c in ad[u]:
            q = d+w
            if q < D[v]: D[v] = q; I[v] = (l0+l, c0+c); heapq.heappush(h, (q, v))
    return D, I

def passaggi(A, B):
    """Punti dove una strada di A finisce dentro B: (x, y, direzione, metri gia' comuni prima, nodo in A, ripresa in B)."""
    gr = np.zeros(A.n, int); fr = np.repeat(np.arange(A.n), np.diff(A.ofst)); to = A.oe['to'].astype(np.int64)
    pa = np.unique(np.concatenate([fr*A.n+to, to*A.n+fr])); gr = np.bincount(pa//A.n, minlength=A.n); cl = np.full(A.n, 9); np.minimum.at(cl, to, A.oe['fl'] & 7)
    cand = [i for i in np.nonzero((gr == 1) & (cl <= 3))[0].tolist() if B.copre(*A.xy[i].tolist())]; r = []
    mpu = 40075016.686/(1 << 28)
    for i in sorted(cand, key=lambda q: (cl[q], q)):
        x, y = A.xy[i].tolist(); k = int(A.full[i]); vic = [a for cx in range((x >> CELL)-1, (x >> CELL)+2) for cy in range((y >> CELL)-1, (y >> CELL)+2) for a in A.cella(cx, cy)[0]]
        entr = {}
        for a in vic: entr.setdefault(a[1], []).append(a)
        if k not in entr: continue
        m = mpu/math.cosh(math.pi*(1-2*y/(1 << 28))); u = entr[k][0]; q = u[2]; j = len(q)-2
        while j > 0 and math.hypot(q[-1][0]-q[j][0], q[-1][1]-q[j][1]) < 140: j -= 1
        dx, dy = q[-1][0]-q[j][0], q[-1][1]-q[j][1]; s = B.vicino(x, y, dx, dy, 15/m)
        if s is None: continue
        # quanto della strada, tornando indietro, c'e' anche in B
        back = 0.; e = u; ok = True; visti = set()
        while ok and back < 1500 and e:
            p = e[2]
            for (ax, ay), (bx, by) in list(zip(p, p[1:]))[::-1]:
                L = math.hypot(bx-ax, by-ay); pz = max(1, int(L*m/80))
                for z in range(1, pz+1):
                    if B.vicino(int(bx+(ax-bx)*z/pz), int(by+(ay-by)*z/pz), bx-ax, by-ay, 20/m) is None: ok = False; break
                    back += L*m/pz
                if not ok: break
            visti.add(e[0]); nx = [a for a in entr.get(e[0], ()) if a[0] not in visti and a[0] != e[1]]; e = nx[0] if len(nx) == 1 else None
        # da li' al primo nodo principale di B
        a, fatto, tot = s; f = 1-fatto/max(tot, 1); t, l, c = a[4]*f, a[3]*f, a[5]*f; prima, n = a[0], a[1]; passi = 0
        while passi < 400:
            px, py = a[2][-1]; ce = B.cella(px >> CELL, py >> CELL)
            if n in ce[1]: break
            av = [z for z in ce[0] if z[0] == n and z[1] != prima]
            if not av: n = None; break
            a = av[0]; t += a[4]; l += a[3]; c += a[5]; prima, n = a[0], a[1]; passi += 1
        if n is None or passi >= 400: continue
        vale = int(cl[i])
        if any((x-g[0])**2+(y-g[1])**2 < ((300 if vale == 0 else 2500)/m)**2 and math.cos(g[2]-math.atan2(dy, dx)) > .5 for g in r): continue   # gia' uno vicino e migliore
        r.append((x, y, math.atan2(dy, dx), min(int(back), 1500), i, (ce[1][n], t, l, c), u[0], u[7]))
        if len(r) >= MASSIMO: break
    return r

def _adiacenze(Z, evita):
    av = [[] for _ in range(Z.n)]; ind = [[] for _ in range(Z.n)]; o = Z.ofst; to, tm, ln, tl, fl = (Z.oe[k].tolist() for k in ('to', 'tm', 'len', 'tl', 'fl'))
    for a in range(Z.n):
        for e in range(o[a], o[a+1]):
            f = fl[e]
            if evita and (f & 32 or f & 7 == 0): continue
            w = tm[e]
            if f & 64: w = w*12+600
            elif f & 128: w = w*6+300
            c = tl[e] if Z.modo == 0 else 0; av[a].append((to[e], w, ln[e], c)); ind[to[e]].append((a, w, ln[e], c))
    return av, ind

def scrivi(zone, dst, say=lambda p: None):
    """zone: [(id, nome, cartella)]. Con una sola zona ZONE.BIN serve comunque: dice all'app dove si trova la mappa."""
    Z = [Zona(d) for _, _, d in zone]; nz = len(Z); G = []
    for a in range(nz):
        for b in range(nz):
            if a != b: G += [(a, b, *g) for g in passaggi(Z[a], Z[b])]
        say(5+25*(a+1)//nz)
    out = [[g for g, q in enumerate(G) if q[0] == z] for z in range(nz)]; inn = [[g for g, q in enumerate(G) if q[1] == z] for z in range(nz)]
    corpo = bytearray(); testa = 16+nz*128+len(G)*28; rec = []; fatti = 0; totale = max(1, sum(2*(len(out[z])+len(inn[z])) for z in range(nz)))
    def metti(b):
        corpo.extend(b'\0'*(-len(corpo) % 4)); o = testa+len(corpo); corpo.extend(b); return o
    for z, q in enumerate(Z):
        # un nodo rappresentante per ogni quadro
        gx, gy = q.xy[:, 0] >> TAB, q.xy[:, 1] >> TAB; tx, ty = int(gx.min()), int(gy.min()); tw, th = int(gx.max())-tx+1, int(gy.max())-ty+1; rap = np.full(tw*th, -1)
        cl = np.full(q.n, 9); fr = np.repeat(np.arange(q.n), np.diff(q.ofst)); np.minimum.at(cl, fr, q.oe['fl'] & 7); esc = np.diff(q.ofst) < 2
        d = np.abs(q.xy[:, 0]-((gx << TAB)+(1 << TAB-1)))+np.abs(q.xy[:, 1]-((gy << TAB)+(1 << TAB-1)))+np.where(cl == 0, 1 << 20, 0)+np.where(esc, 1 << 19, 0)
        od = np.argsort(-d, kind='stable'); rap[(gy[od]-ty)*tw+gx[od]-tx] = od                          # vince l'ultimo: il piu' vicino al centro
        nO, nI = len(out[z]), len(inn[z]); S = np.full((2, tw*th, nO, 3), NESSUNO, np.uint32); E = np.full((2, tw*th, nI, 3), NESSUNO, np.uint32); X = np.full((2, nI, nO, 3), NESSUNO, np.uint32)
        celle = np.nonzero(rap >= 0)[0].tolist(); rl = rap.tolist(); u = lambda D, I, n: (min(65534, (D[n]+20)//40), min(65534, int(I[n][0]/100+.5)), min(65534, int(I[n][1]/100+.5)))
        for v in range(2):
            if not nO and not nI: break
            av, ind = _adiacenze(q, v)
            for k, g in enumerate(out[z]):
                D, I = _dijkstra(ind, [(G[g][6], 0, 0, 0)], q.n); fatti += 1; say(30+69*fatti//totale)
                for c in celle:
                    if I[rl[c]] is not None: S[v, c, k] = u(D, I, rl[c])
            for k, g in enumerate(inn[z]):
                n, t, l, c_ = G[g][7]; D, I = _dijkstra(av, [(n, int(t), l, c_)], q.n); fatti += 1; say(30+69*fatti//totale)
                for c in celle:
                    if I[rl[c]] is not None: E[v, c, k] = u(D, I, rl[c])
                for j, h in enumerate(out[z]):
                    if I[G[h][6]] is not None: X[v, k, j] = u(D, I, G[h][6])
        rx = np.zeros((tw*th, 2), '<i4'); m_ = rap >= 0; rx[m_] = q.xy[rap[m_]]
        of = [metti(x) for x in (q.cop.tobytes(), rx.tobytes(), S.astype('<u2').tobytes(), E.astype('<u2').tobytes(), X.astype('<u2').tobytes())]
        i, nome, _ = zone[z]; rec.append(struct.pack('<24s32s8i2H5I4x', i.encode('ascii')[:23], nome.encode('latin-1', 'replace')[:31], q.cx, q.cy, q.cw, q.ch, tx, ty, tw, th, nO, nI, *of).ljust(128, b'\0'))
    gb = b''.join(struct.pack('<iiHBBHHHxxIHxx', x, y, int(round(an*1024/(2*math.pi))) & 1023, a, b, bk, out[a].index(g), inn[b].index(g), f, e) for g, (a, b, x, y, an, bk, _, _, f, e) in enumerate(G))
    with open(dst + '.nuovo', 'wb') as f: f.write(struct.pack('<4sIII', b'CRZ1', nz, len(G), testa+len(corpo)) + b''.join(rec) + gb + corpo); f.flush(); os.fsync(f.fileno())
    os.replace(dst + '.nuovo', dst); say(100)
    return {(zone[a][0], zone[b][0]): sum(1 for q in G if q[0] == a and q[1] == b) for a in range(nz) for b in range(nz) if a != b}
