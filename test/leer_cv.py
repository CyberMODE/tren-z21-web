#!/usr/bin/env python3
"""Lee por el USB los CV de la única locomotora que haya en la vía. No escribe nada en ella.
    python3 test/leer_cv.py 8,7,1,29 [salida.json]"""
import json, sys, time
import serial
CVS = sys.argv[1]
if '=' in CVS: sys.exit('Para escribir: test/escribir_cv.py')
s = serial.Serial('/dev/cu.usbmodem5101', 115200, timeout=0.2)

def pide(orden):
    s.reset_input_buffer(); s.write(orden.encode() + b'\n'); b = b''; fin = time.time() + 4
    while time.time() < fin:
        b += s.read(8192)
        for l in b.split(b'\n')[:-1]:
            if l.startswith(b'{"') and b'"cvs"' in l: return json.loads(l)
    return None

ini = time.time(); d = None
while time.time() - ini < 40:          # la placa puede estar arrancando o la vía aún sin leer
    d = pide('cv ' + CVS)
    if d and d.get('inicio') == 0: break
    time.sleep(0.5)
else:
    sys.exit(f'No empieza: {d}')       # 1 ocupada, 2 sin central, 3 vía no encendida, 4 lista no válida
while True:
    d = pide('cv') or d
    if not d['leyendo']: break
    time.sleep(0.4)
print(f"{time.time()-ini:.0f} s · corriente devuelta: {d['corrienteDevuelta']}")
print(' '.join(f"{c['cv']}={c.get('valor', c.get('fallo'))}" for c in d['cvs']), flush=True)
if len(sys.argv) > 2:
    json.dump({str(c['cv']): c.get('valor') for c in d['cvs']}, open(sys.argv[2], 'w'), indent=1)
