/* Worker: fa girare il motore del navigatore (motore.wasm) e gli passa i file delle mappe, letti a blocchi dal programma. */
const BL = 131072, MAXB = 1600, nomi = [], blocchi = new Map(); let E, M, dv;
const L1 = new TextDecoder('windows-1252');
const mem = () => { if (!M || M.buffer !== E.memory.buffer) { M = new Uint8Array(E.memory.buffer); dv = new DataView(E.memory.buffer) } return M };
const cstr = p => { const m = mem(); let q = p; while (m[q]) q++; return L1.decode(m.slice(p, q)) };
let leggi = (f, o, n) => {                                  // richiesta sincrona: nel Worker non blocca la finestra
  const x = new XMLHttpRequest(); x.open('GET', '/mappa?f=' + encodeURIComponent(f) + '&o=' + o + '&n=' + n, false); x.responseType = 'arraybuffer'; x.send(); return x.status === 200 ? new Uint8Array(x.response) : null };
const blocco = (h, b) => { const k = h * 1e6 + b; let d = blocchi.get(k); if (d) { blocchi.delete(k); blocchi.set(k, d); return d }
  d = leggi(nomi[h], b * BL, BL) || new Uint8Array(0); blocchi.set(k, d); if (blocchi.size > MAXB) blocchi.delete(blocchi.keys().next().value); return d };
const env = {
  js_open(p) { const f = cstr(p).replace(/\\/g, '/'); let h = nomi.indexOf(f); if (h < 0) { const t = leggi(f, 0, 1); if (!t || !t.length) return -1; h = nomi.push(f) - 1 } return h },
  js_read(h, o, p, n) { o >>>= 0; let t = 0; while (t < n) { const b = Math.floor((o + t) / BL), i = (o + t) % BL, d = blocco(h, b), k = Math.min(n - t, d.length - i); if (k <= 0) break; mem().set(d.subarray(i, i + k), p + t); t += k } return t },
  js_ms: () => Math.floor(performance.now()) >>> 0, js_calc() {} };
const outs = n => { mem(); const o = E.out(), r = []; for (let i = 0; i < n; i++) r.push(dv.getInt32(o + 4 * i, true)); return r };
const metti = a => { mem(); const b = E.buf(); a.forEach((v, i) => dv.setInt32(b + 4 * i, v, true)) };
const testo = s => { const m = mem(), b = E.buf(); let i = 0; for (const c of s.toUpperCase().slice(0, 40)) { const k = c.charCodeAt(0); if (k < 256) m[b + i++] = k } m[b + i] = 0 };
const cmd = {
  avvia(d) { nomi.length = 0; blocchi.clear(); const n = E.avvia(); const o = outs(2); return { zone: n, x: o[0], y: o[1] } },
  lingua(d) { E.lingua(d.l) },
  cerca(d) { testo(d.q); const n = E.cerca(d.x, d.y), r = []; for (let i = 0; i < Math.min(n, 12); i++) { E.ris(i, d.x, d.y); const o = outs(4), b = E.buf(); r.push({ x: o[0], y: o[1], ty: o[2], d: o[3], n: cstr(b), c: cstr(b + 64), t: cstr(b + 128) }) } return r },
  calcola(d) { E.svuota(); const r = [], v = []; for (let m = 0; m < 3; m++) { metti(d.p.flat()); const n = E.calcola(d.p.length, m, d.mwy ? 1 : 0, d.ztl ? 1 : 0); if (n < 0) { if (!m) return { err: -n }; r.push(null); continue }
      const o = outs(32), t = []; for (let i = 0; i < n; i++) t.push([Math.round(o[3 * i] / 10), o[3 * i + 1], o[3 * i + 2]]); const s = t.reduce((a, b) => a.map((q, i) => q + b[i]), [0, 0, 0]);
      const k = s.join(); if (v.includes(k)) { r.push(null); continue } v.push(k); r.push({ t, s, ztl: o[31], zm: o[30] }) } return { r } },
  svuota() { E.svuota() },
  inquadra(d) { metti(d.p.flat()); E.inquadra(d.m, d.p.length); return outs(3) },
  punto(d) { E.punto(d.x, d.y); return outs(2) },
  nome(d) { const k = E.nome(d.x, d.y); if (!k) return null; const o = outs(2), b = E.buf(); return { x: o[0], y: o[1], n: cstr(b), c: cstr(b + 64) } },
  disegna(d) { metti(d.p.flat()); E.disegna(d.x, d.y, d.z, d.m, d.p.length); mem(); const s = new Uint16Array(E.memory.buffer, E.fb(), 800 * 480), o = new Uint8ClampedArray(800 * 480 * 4);
    for (let i = 0, j = 0; i < s.length; i++, j += 4) { const v = s[i], r = v >> 11, g = v >> 5 & 63, b = v & 31; o[j] = r << 3 | r >> 2; o[j + 1] = g << 2 | g >> 4; o[j + 2] = b << 3 | b >> 2; o[j + 3] = 255 } return o } };
const pronto = async () => { if (!E) { const r = await fetch('/motore.wasm'); E = (await WebAssembly.instantiate(await r.arrayBuffer(), { env })).instance.exports } };
if (typeof self !== 'undefined' && self.postMessage) { let coda = Promise.resolve(); self.onmessage = e => { coda = coda.then(async () => { const d = e.data; let r, err; try { await pronto(); r = cmd[d.c](d) } catch (x) { err = String(x) } self.postMessage({ i: d.i, r, err }, r && r.buffer ? [r.buffer] : []) }) } }
if (typeof module !== 'undefined') module.exports = { cmd, set: (e, l) => { E = e; if (l) leggi = l }, env };
