"""Antes de grabar: pregunta a la placa por USB si hay algo en marcha. No mueve nada."""
import serial,time,json,sys
s=serial.Serial('/dev/cu.usbmodem5101',115200,timeout=0.05)
s.reset_input_buffer(); s.write(b'\n'); b=b''; f=time.time()+4; d=None
while time.time()<f and d is None:
    b+=s.read(8192); t=b.decode(errors='replace'); i=t.find('{')
    if i>=0:
        try: d,_=json.JSONDecoder().raw_decode(t[i:])
        except ValueError: pass
if d is None or d.get('enMarcha') is not False: sys.exit(f"NO GRABO: enMarcha={d and d.get('enMarcha')}")
print('parado')
