#!/usr/bin/env python3
"""Escribe por el USB UN CV de la única locomotora que haya en la vía, comprobando antes y después.
    python3 test/escribir_cv.py CV VALOR_ACTUAL VALOR_NUEVO
Solo escribe si lee dos veces seguidas VALOR_ACTUAL. No reintenta la escritura."""
import json, sys, time
import serial
CV, ACTUAL, NUEVO = (int(x) for x in sys.argv[1:4])
s = serial.Serial('/dev/cu.usbmodem5101', 115200, timeout=0.05)

def pide(orden):
    s.reset_input_buffer(); s.write(orden.encode() + b'\n'); b = b''; fin = time.time() + 4
    while time.time() < fin:
        b += s.read(8192)
        for l in b.split(b'\n')[:-1]:
            if l.startswith(b'{"') and b'"cvs"' in l: return json.loads(l)
    return None

def hace(orden):
    d = pide(orden)
    if not d or d.get('inicio') != 0:      # 3: vía no encendida o algún tren en marcha
        sys.exit(f"«{orden}» rechazada (inicio={d and d.get('inicio')}). No sigo.")
    while d['leyendo']:
        time.sleep(0.2); d = pide('cv') or d
    r = [c.get('valor', c.get('fallo')) for c in d['cvs']]
    print(orden, '->', r, flush=True); time.sleep(1)
    return r

if hace(f'cv {CV},{CV}') != [ACTUAL, ACTUAL]: sys.exit('No coincide con el valor actual: no escribo.')
hace(f'cv {CV}={NUEVO}')
sys.exit(0 if hace(f'cv {CV},{CV}') == [NUEVO, NUEVO] else 'REVISAR: no se relee el valor nuevo.')
