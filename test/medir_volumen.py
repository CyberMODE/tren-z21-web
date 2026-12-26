#!/usr/bin/env python3
"""Iguala el volumen de los trenes con un micrófono: toca la bocina de cada uno por turnos y la mide.
    python3 test/medir_volumen.py                mide y propone, sin cambiar nada
    python3 test/medir_volumen.py --ajustar      además cambia los volúmenes y vuelve a medir
    python3 test/medir_volumen.py --probar       comprueba el cálculo con sonidos fabricados, sin micrófono
Opciones: --solo 10,13   --objetivo DB   --micro "Brio 500"   --rondas 3
Todos los trenes parados y a la misma distancia del micrófono. No guarda el sonido, solo los niveles (dB relativos)."""
import argparse, json, subprocess, sys, threading, time
import numpy as np

HZ = 48000
# Bocina larga de cada una. «max»: tope del volumen; 340, su CV 395; Vectron, el de fábrica; D&H, el más alto en que vinieron.
TRENES = {
    10: dict(nombre='321-022 Taxi', bocina=2, cv=330, max=224),
    11: dict(nombre='2150 ALSA', bocina=2, cv=330, max=224),
    12: dict(nombre='193 736 SETG', bocina=3, cv=266, max=85, ciego=50),
    13: dict(nombre='340-020 Renfe', bocina=3, cv=266, max=65),
}

def ponderacion_a(f):
    f2 = np.maximum(f, 1e-6) ** 2
    r = (12194**2 * f2**2) / ((f2 + 20.6**2) * np.sqrt((f2 + 107.7**2) * (f2 + 737.9**2)) * (f2 + 12194**2))
    return r * 10 ** (2.0 / 20)

def potencias(x, ms=50):
    """Potencia con ponderación A de cada trozo de `ms`."""
    X = np.fft.rfft(x) * ponderacion_a(np.fft.rfftfreq(len(x), 1 / HZ))
    y = np.fft.irfft(X, len(x)); n = HZ * ms // 1000
    return np.mean(y[:len(y) // n * n].reshape(-1, n) ** 2, axis=1)

def nivel(fondo, sonido):
    """dB de la bocina (sus 300 ms más fuertes) quitando el fondo, y cuánto destaca sobre él."""
    f = float(np.median(potencias(fondo))) + 1e-14
    p = potencias(sonido); m = float(np.max(np.convolve(p, np.ones(6) / 6, 'valid')))
    return 10 * np.log10(max(m - f, 1e-14)), 10 * np.log10(m / f)

def volumen_nuevo(cv, db, objetivo, tope):
    return int(min(tope, max(1, round(cv * 10 ** ((objetivo - db) / 20)))))

def elegir_objetivo(medidas):
    """La mediana, sin pasar de lo que alcanza la que menos puede dar."""
    alcanza = min(m['db'] + 20 * np.log10(m['max'] / m['cv']) for m in medidas)
    return min(float(np.median([m['db'] for m in medidas])), alcanza)

class Micro:
    def __init__(self, nombre):
        self.p = subprocess.Popen(['ffmpeg', '-hide_banner', '-loglevel', 'error', '-f', 'avfoundation', '-i', ':' + nombre,
                                   '-af', 'aresample=async=1000', '-ac', '1', '-ar', str(HZ), '-f', 's16le', '-'], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        self.b = bytearray(); threading.Thread(target=self._lee, daemon=True).start()
        fin = time.time() + 20                       # la primera vez macOS pide permiso
        while len(self.b) < HZ and time.time() < fin and self.p.poll() is None: time.sleep(0.05)
        if len(self.b) < HZ: self.cierra(); sys.exit('El micrófono no da sonido. ' + self.p.stderr.read().decode()[:300])
    def _lee(self):
        while (d := self.p.stdout.read1(8192)): self.b += d
    def graba(self, s):
        i = len(self.b) // 2 * 2; n = int(s * HZ) * 2
        fin = time.time() + s + 5
        while len(self.b) < i + n:
            if time.time() > fin: sys.exit('El micrófono se ha cortado.')
            time.sleep(0.01)
        x = np.frombuffer(bytes(self.b[i:i + n]), '<i2') / 32768; self.b[:i] = b''
        return x
    def cierra(self): self.p.terminate()

class Placa:
    def __init__(self):
        import serial
        self.s = serial.Serial('/dev/cu.usbmodem5101', 115200, timeout=0.03)
    def pide(self, orden, clave):
        self.s.reset_input_buffer(); self.s.write(orden.encode() + b'\n'); b = b''; fin = time.time() + 3
        while time.time() < fin:
            b += self.s.read(4096)
            for l in b.split(b'\n')[:-1]:
                if l.startswith(b'{"') and clave in l: return json.loads(l)
        sys.exit('La placa no contesta.')
    def orden(self, o):
        for _ in range(20):
            r = self.pide(o, b'"orden"')['inicio']
            if r == 0: return
            if r != 1: break                         # 1: ocupada, se reintenta
            time.sleep(0.3)
        sys.exit(f'La placa no acepta «{o}» (código {r}): ¿hay algo en marcha o la vía sin corriente?')
    def lee(self, loco, cv):
        for _ in range(20):
            d = self.pide(f'via {loco},{cv}', b'"intentos"')
            if d.get('inicio') == 0: break
            time.sleep(0.4)
        else: return None
        while d['leyendo']: time.sleep(0.05); d = self.pide('via', b'"intentos"')
        return d.get('valor') if d['loco'] == loco and d['cv'] == cv else None
    def lee_seguro(self, loco, cv):                  # dos lecturas iguales; RailCom falla a ratos, se insiste
        vistos = []
        for _ in range(10):
            v = self.lee(loco, cv)
            if v is not None and v in vistos: return v
            vistos.append(v)
        return None

def medir(micro, placa, trenes, rondas):
    lecturas = {l: [] for l in trenes}
    for r in range(rondas):
        for l in (list(trenes) if r % 2 == 0 else list(trenes)[::-1]):
            time.sleep(0.8); fondo = micro.graba(0.6)
            placa.orden(f"toca {l},{trenes[l]['bocina']},1200")
            lecturas[l].append(nivel(fondo, micro.graba(1.9)))
            time.sleep(0.6)
    out = {}
    for l, x in lecturas.items():
        db = [a for a, _ in x]; out[l] = dict(db=float(np.median(db)), baila=max(db) - min(db), destaca=float(np.median([b for _, b in x])))
    return out

def medir_motores(micro, placa, trenes, encendido=24, apagado=6):
    """F1 de uno en uno: arranque, ralentí (los últimos 4 s) y apagado. Nadie se mueve."""
    for l in trenes: placa.orden(f'fn {l},1=0'); time.sleep(0.1)
    time.sleep(apagado); out = {}
    try:
        for l in trenes:
            fondo = micro.graba(1); placa.orden(f'fn {l},1=1'); x = micro.graba(encendido); placa.orden(f'fn {l},1=0')
            f = float(np.median(potencias(fondo))) + 1e-14; p = potencias(x, 500); r = p[-8:]
            out[l] = dict(db=10 * np.log10(max(float(np.median(r)) - f, 1e-14)), destaca=10 * np.log10(float(np.median(r)) / f), baila=10 * np.log10(r.max() / r.min()),
                          curva=[round(10 * np.log10(v)) for v in p[::2]])
            print(f"  {l:>3} {trenes[l]['nombre']:<15} ralentí {out[l]['db']:6.1f} dB  (varía {out[l]['baila']:.1f}; destaca {out[l]['destaca']:.0f})  cada segundo: {out[l]['curva']}", flush=True)
            time.sleep(apagado)
    finally:
        for l in trenes: placa.orden(f'fn {l},1=0'); time.sleep(0.1)
    return out

def pinta(trenes, m, cvs, titulo):
    print(f'\n{titulo}')
    for l in trenes:
        x = m[l]; print(f"  {l:>3} {trenes[l]['nombre']:<15} CV {trenes[l]['cv']} = {cvs[l]:<4} {x['db']:6.1f} dB  (varía {x['baila']:.1f}; destaca {x['destaca']:.0f} sobre el fondo)"
                        + ('   NO SE OYE BIEN' if x['destaca'] < 8 else ''), flush=True)

def probar():
    rng = np.random.default_rng(1); t = np.arange(int(1.9 * HZ)) / HZ
    def bocina(a): return a * sum(np.sin(2 * np.pi * f * t) for f in (370, 740, 1110)) * ((t > .3) & (t < 1.5))
    ruido = lambda n: rng.normal(0, 0.001, n)
    db = {a: nivel(ruido(int(.6 * HZ)), bocina(a) + ruido(len(t)))[0] for a in (.1, .05, .01, .004)}
    for a in (.05, .01, .004):
        e = (db[a] - db[.1]) - 20 * np.log10(a / .1); print(f'amplitud {a}: error {e:+.2f} dB'); assert abs(e) < 0.3
    g = ponderacion_a(np.array([100., 1000., 10000.])); d = 20 * np.log10(g); print('ponderación A', d.round(1)); assert np.allclose(d, [-19.1, 0, -2.5], atol=.2)
    # Cuatro trenes con distinta fuerza por unidad de CV: tras ajustar quedan iguales y ninguno pasa su tope.
    fuerza = {10: 4e-4, 11: 2.4e-4, 12: 1.5e-3, 13: 7e-4}; cv = {10: 112, 11: 128, 12: 50, 13: 65}
    mide = lambda: {l: nivel(ruido(int(.6 * HZ)), bocina(fuerza[l] * cv[l]) + ruido(len(t)))[0] for l in cv}
    m = mide(); o = elegir_objetivo([dict(db=m[l], cv=cv[l], max=TRENES[l]['max']) for l in cv])
    for l in cv: cv[l] = volumen_nuevo(cv[l], m[l], o, TRENES[l]['max'])
    n = mide(); print('antes', {l: round(x, 1) for l, x in m.items()}, '\ndespués', {l: round(x, 1) for l, x in n.items()}, cv)
    assert max(n.values()) - min(n.values()) < 0.5 and all(cv[l] <= TRENES[l]['max'] for l in cv)
    assert volumen_nuevo(60, -40, 0, 65) == 65 and volumen_nuevo(50, 0, -200, 85) == 1
    assert nivel(ruido(int(.6 * HZ)), ruido(len(t)))[1] < 3      # sin bocina, no destaca
    print('Todo bien.')

def main():
    a = argparse.ArgumentParser(); a.add_argument('--ajustar', action='store_true'); a.add_argument('--probar', action='store_true'); a.add_argument('--motores', action='store_true', help='mide el ralentí (F1) en vez de la bocina')
    a.add_argument('--solo'); a.add_argument('--objetivo', type=float); a.add_argument('--micro', default='Brio 500'); a.add_argument('--rondas', type=int, default=3)
    a.add_argument('--vectron', type=int, default=TRENES[12]['ciego'], help='volumen que tiene ahora la Vectron: no se puede leer')
    o = a.parse_args()
    TRENES[12]['ciego'] = o.vectron
    if o.probar: return probar()
    placa = Placa(); trenes = {l: t for l, t in TRENES.items() if not o.solo or str(l) in o.solo.split(',')}
    if o.motores:
        micro = Micro(o.micro)
        try: medir_motores(micro, placa, trenes)
        finally: micro.cierra()
        return
    cvs = {}
    for l, t in list(trenes.items()):
        cvs[l] = t.get('ciego') or placa.lee_seguro(l, t['cv'])
        if cvs[l] is None: print(f"{l} {t['nombre']}: no contesta, no se mide."); del trenes[l]
    if not trenes: sys.exit('No hay ningún tren que medir.')
    print('Volumen de partida:', {l: cvs[l] for l in trenes}, flush=True)
    micro = Micro(o.micro)
    try:
        m = medir(micro, placa, trenes, o.rondas); pinta(trenes, m, cvs, 'Medida')
        for l in [l for l in trenes if m[l]['destaca'] < 8]:
            print(f'  {l}: sin ajustar, no se oye bien.'); del trenes[l]
        if not trenes: return
        meta = o.objetivo if o.objetivo is not None else elegir_objetivo([dict(db=m[l]['db'], cv=cvs[l], max=trenes[l]['max']) for l in trenes])
        print(f'\nObjetivo: {meta:.1f} dB')
        for vuelta in range(3 if o.ajustar else 1):
            nuevo = {l: volumen_nuevo(cvs[l], m[l]['db'], meta, trenes[l]['max']) for l in trenes}
            print('Volumen propuesto:', nuevo, flush=True)
            if not o.ajustar or all(abs(m[l]['db'] - meta) < 1 or nuevo[l] == cvs[l] for l in trenes): break
            for l, t in trenes.items():
                if nuevo[l] == cvs[l]: continue
                for _ in range(2): placa.orden(f"vol {l},{t['cv']}={nuevo[l]}"); time.sleep(0.3)
                if 'ciego' not in t:
                    v = placa.lee_seguro(l, t['cv'])
                    if v != nuevo[l]: sys.exit(f'{l}: se pidió {nuevo[l]} y la máquina dice {v}. Paro. Volúmenes: {cvs}')
                cvs[l] = nuevo[l]
            m = medir(micro, placa, trenes, o.rondas); pinta(trenes, m, cvs, f'Tras el ajuste {vuelta + 1}')
        print('\nFINAL', json.dumps({l: dict(cv=cvs[l], db=round(m[l]['db'], 1)) for l in trenes}))
    finally: micro.cierra()

if __name__ == '__main__': main()
