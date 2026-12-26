#!/usr/bin/env python3
"""Lee por el USB CV de una locomotora sin pararla ni cortar la corriente (RailCom).
    python3 test/leer_cv_en_via.py 10 330,331"""
import json, sys, time
import serial
s = serial.Serial('/dev/cu.usbmodem5101', 115200, timeout=0.03)

def pide(orden):
    s.reset_input_buffer(); s.write(orden.encode() + b'\n'); b = b''; fin = time.time() + 3
    while time.time() < fin:
        b += s.read(4096)
        for l in b.split(b'\n')[:-1]:
            if l.startswith(b'{"') and b'"intentos"' in l: return json.loads(l)
    sys.exit('La placa no contesta.')

for cv in sys.argv[2].split(','):
    ini = time.time(); d = pide(f'via {sys.argv[1]},{cv}')
    if d.get('inicio') != 0: sys.exit(f'No empieza: {d}')
    while d['leyendo']: time.sleep(0.05); d = pide('via')
    print(f"CV {cv} = {d.get('valor', 'sin respuesta')}  ({d['intentos']} intentos, {time.time()-ini:.1f} s)", flush=True)
