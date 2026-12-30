"""Prova completa senza rete e senza navigatore: crea una piccola mappa, la converte con il programma stesso e la installa in una cartella finta."""
import json
import os
import sys
import tempfile
import threading
import traceback
import urllib.request


def piccola_mappa(f):
    import osmium
    w = osmium.SimpleWriter(f, overwrite=True); n = 0; vie = []
    def nodo(x, y, t=None):
        nonlocal n; n += 1; w.add_node(osmium.osm.mutable.Node(id=n, location=(11 + x*.002, 45 + y*.002), tags=t or {}, version=1)); return n
    g = [[nodo(x, y, {'highway': 'traffic_signals'} if x == y == 5 else None) for x in range(12)] for y in range(12)]
    nodo(5.2, 5.2, {'place': 'town', 'name': 'Prova'}); nodo(3.1, 3.1, {'amenity': 'fuel', 'name': 'Benzina'}); nodo(4.1, 4.1, {'addr:street': 'Via 4', 'addr:housenumber': '12'})
    for k in range(12):
        vie += [(g[k], {'highway': 'primary' if k == 5 else 'residential', 'name': 'Via %d' % k, 'maxspeed': '50'}), ([r[k] for r in g], {'highway': 'residential', 'name': 'Viale %d' % k})]
    for i, (r, t) in enumerate(vie): w.add_way(osmium.osm.mutable.Way(id=i+1, nodes=r, tags=t, version=1))
    w.close()


def prova():
    casa = tempfile.mkdtemp(prefix='drittoli-prova-'); sd = os.path.join(casa, 'scheda'); os.makedirs(os.path.join(sd, 'MobileNavigator', 'welcome'))
    open(os.path.join(sd, 'MobileNavigator', 'MobileNavigator.exe'), 'wb').write(b'x'*700000); open(os.path.join(sd, 'MobileNavigator', 'welcome', 'WELCOME_320X240.BMP'), 'wb').write(b'x')
    os.environ.update(CRNAV_DATI=os.path.join(casa, 'dati'), CRNAV_DISCO=sd, CRNAV_PORTA='0')
    from . import app as A
    f = os.path.join(casa, 'prova.osm.pbf'); piccola_mappa(f); i = 'monaco'; A.JOB[i] = dict(fase='attesa', pct=0, msg=[])
    A.converti(i, f, 'Wed, 30 Dec 2026 12:00:00 GMT'); assert A.JOB[i]['fase'] == 'fatto', A.JOB[i]
    A.JOB['nav'] = dict(fase='attesa', pct=0, msg=[]); A.installa([i])
    for x in ['CRLAB/Z/' + i + '/' + y for y in A.FILES + ['info.json']] + ['CRLAB/' + y for y in ['ZONE.BIN', 'ORA.BIN', 'CARTELLI.BIN', 'VOCI/ja/voice_left.wav']] + ['YGAutoRun.ini', 'drittoli.ico', 'MobileNavigator/MobileNavigator_orig.exe', 'MobileNavigator/welcome/WELCOME_320X240_originale.BMP']:
        assert os.path.getsize(os.path.join(sd, x)) > 0, x
    assert list(A.sul_nav(sd)) == [i] and open(os.path.join(sd, 'MobileNavigator', 'MobileNavigator.exe'), 'rb').read(2) == b'MZ'
    A.perc_salva(dict(nome='Prova', modo=1, punti=[[1, 2, 'A', 0, 0, 0], [3, 4, 'B', 60, 1000, 0]])); assert os.path.getsize(os.path.join(sd, 'CRLAB', 'PERCORSI.BIN')) == 652
    A.JOB['perc'] = {}; A.prepara(''); assert A.pezzo('ZONE.BIN', 0, 4) == b'CRZ1' and A.pezzo('Z/' + i + '/META.BIN', 0, 4) == b'CRX1' and A.pezzo('Z/../info.json', 0, 4) is None
    s = A.ThreadingHTTPServer(('127.0.0.1', 0), A.H); threading.Thread(target=s.serve_forever, daemon=True).start(); u = 'http://127.0.0.1:%d' % s.server_port
    assert urllib.request.urlopen(u + '/motore.wasm').read(4) == b'\0asm' and b'WebAssembly' in urllib.request.urlopen(u + '/motore.js').read()
    assert '@@' not in urllib.request.urlopen(u + '/').read().decode(); d = json.load(urllib.request.urlopen(u + '/stato')); assert d['nav'] == sd and len(d['zone']) > 500; s.shutdown()
    import webview  # la finestra
    if sys.platform == 'win32': import webview.platforms.edgechromium, webview.platforms.winforms  # noqa
    if sys.platform == 'darwin': import webview.platforms.cocoa  # noqa
    assert webview.create_window


def run():
    try:
        prova(); r = 0; t = 'Tutto bene'
    except BaseException:
        r = 1; t = traceback.format_exc()
        open('self-test-error.txt', 'w', encoding='utf-8').write(t)
    if sys.stdout: print(t)
    return r
