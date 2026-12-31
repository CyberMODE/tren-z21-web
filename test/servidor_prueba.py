#!/usr/bin/env python3
"""Servidor de mentira con la misma API que la placa, para probar web/index.html sin ESP32 ni Z21.

    python3 test/servidor_prueba.py [puerto]      (por defecto 8123; solo escucha en este Mac)
Cada petición que cambia algo se apunta en /_registro, para ver qué envía la página."""
import json
import pathlib
import sys
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

PAGINA = pathlib.Path(__file__).resolve().parent.parent / 'web' / 'index.html'
INICIO = time.time()
REGISTRO = []
BUSCANDO = {'wifi': 0.0, 'z21': 0.0}
CONFIG = {'nombre': 'tren', 'cable': {'ip': '192.168.0.110', 'mascara': '255.255.255.224'},
          'wifi': {'activo': True, 'ssid': 'Casa', 'tieneClave': True}, 'z21': {'ip': '192.168.0.111'},
          'centrales': [{'nombre': 'z21 start', 'ip': '192.168.0.111'}],
          'tieneClaveWeb': False, 'tieneClaveAdmin': False}
FOTOS = {}
PLACA = {'administra': True, 'version': '0.2.0', 'fecha': '2026-12-23 22:00', 'vuelve': 0.0, 'falla': False,   # /_rol y /_falla los cambian
         'tarjeta': {'hay': True, 'lista': True, 'totalMB': 7600, 'usadoMB': 1234}}
# La tercera es un nombre malicioso: la página tiene que pintarlo como texto.
REDES = [{'ssid': 'Casa', 'senal': -48, 'abierta': False}, {'ssid': 'Taller 2,4 GHz', 'senal': -63, 'abierta': False},
         {'ssid': '<img src=x onerror=window.PWN=1>', 'senal': -70, 'abierta': True}]


# Mandos: una vía de mentira con la misma parada, hombre muerto y dueños que la placa.
VIA = {'via': 'encendida', 'detenida': False}
LOCOS = {}
WEB = PAGINA.parent
# Volumen de la 321 (CV 330): F19 y F20 lo cambian, como en la máquina. /_mudo hace que deje de contestar.
EN_VIA = {10, 11, 13, 20}   # /_via/10 la quita o la pone
CV = {'valor': 80, 'mudo': False, 'loco': 0, 'cv': 0, 'fin': 0.0}


# Volumen de la 739348 (CV 266): solo se lee en modo programación. /_otra pone otra máquina en la vía.
PROG = {'valor': 50, 'direccion': 12, 'fin': 0.0, 'cvs': [], 'guardados': {'10_330': 96}}


# Detectores: /_det/D123.3.12 ocupa la entrada 3 con la loco 12 (0, sin RailCom; -1, la deja libre); /_boton/D123, pulsa el suyo.
def modulo(dir, red=None):
    m = {'dir': dir, 'bus': 'can' if red else 'rbus', 'callado': False}
    if red:
        m['red'] = red
    m['entradas'] = [{'ocupada': False, **({'tension': True, 'sobrecarga': 0, 'locos': []} if red else {})} for _ in range(8)]
    return m


DET = {'boton': '', 'modulos': [modulo(1, 'D123'), modulo(1, 'D456')]}


def propio():
    t = time.time() % 16
    return {'dir': 3, 'bus': 'propio', 'callado': False, 'simula': True, 'entradas': [{'ocupada': i == int(t / 4)} for i in range(4)],
            'barreras': [1 <= t < 3, 1.96 <= t < 3.96], 'paso': {'kmh': 60.2, 'sentido': 1, 'haceS': int(t - 2) % 16}}


DESV = {'pos': {}, 'cola': [], 'sale': 0.0}   # /_marcha simula trenes en marcha


def desvios(dirs):
    while DESV['cola'] and time.time() > DESV['sale']:
        o = DESV['cola'].pop(0)
        DESV['pos'][str(o['d'])] = o['s']
        DESV['sale'] = time.time() + 0.4
    return {'responde': True, **VIA, 'enMarcha': any(x['velocidad'] for x in LOCOS.values()), 'pendientes': len(DESV['cola']),
            'desvios': {d: DESV['pos'][d] for d in dirs if d in DESV['pos'] and all(str(o['d']) != d for o in DESV['cola'])}}


def programando():
    return time.time() < PROG['fin']


def loco(n):
    return LOCOS.setdefault(n, {'velocidad': 0, 'adelante': True, 'funciones': 0, 'duenno': None, 'visto': 0.0})


def para_todo(via):
    VIA.update(via=via, detenida=True)
    for x in LOCOS.values():
        x.update(velocidad=0, duenno=None)


def mandos(ruta, d):
    ahora, c = time.time(), d.get('cliente')
    if ruta == 'stop':
        para_todo('parada')
    elif ruta == 'corriente' and not d.get('encendida'):
        para_todo('apagada')
    elif ruta in ('reanudar', 'corriente'):
        VIA.update(via='encendida', detenida=False)
    elif ruta == 'latido':
        for n in d['locos']:
            if loco(n)['duenno'] == c:
                loco(n)['visto'] = ahora
        for x in LOCOS.values():
            if x['duenno'] and ahora - x['visto'] > 3:
                x.update(velocidad=0, duenno=None)
        return 200, {'responde': True, **VIA, **({'via': 'programacion'} if programando() else {}), 'tensionV': 18.0, 'corrienteA': 0.12, 'locos': [
            {'loco': n, 'conocida': True, 'velocidad': loco(n)['velocidad'], 'adelante': loco(n)['adelante'],
             'funciones': loco(n)['funciones'], 'mia': loco(n)['duenno'] == c,
             'ajena': loco(n)['duenno'] not in (None, c), 'sinConfirmar': False} for n in d['locos']]}
    elif VIA['detenida'] and (ruta == 'funcion' or d['velocidad']):
        return 409, {'error': 'La vía está detenida. Pulsa Reanudar.', 'campo': ''}
    elif ruta == 'conducir':
        loco(d['loco']).update(velocidad=d['velocidad'], adelante=d['adelante'], visto=ahora,
                               duenno=c if d['velocidad'] else None)
    elif ruta == 'funcion':
        bit, x = 1 << d['funcion'], loco(d['loco'])
        if d['encendida'] and not x['funciones'] & bit and d['loco'] == 10:
            CV['valor'] += {19: -16, 20: 16}.get(d['funcion'], 0)
        if d['encendida'] and not x['funciones'] & bit and d['loco'] == 12:
            PROG['valor'] += {21: -15, 22: 15}.get(d['funcion'], 0)
        x['funciones'] = x['funciones'] | bit if d['encendida'] else x['funciones'] & ~bit
    else:
        return 404, {'error': 'No existe'}
    return 200, {'ok': True}


DIBUJOS = {}
TRACKS = {}   # circuitos guardados, como en la memoria de la placa
DEMO = {'activa': False, 'fin': '', 'desde': 0.0, 'plan': None, 'acaba': 0.0, 'pagina': 0.0}


def demo():
    """La demo de la placa, muy resumida: solo para ver qué enseña la página."""
    a, p = time.time(), DEMO['plan']
    if DEMO['activa']:
        t = a - DEMO['desde']
        if VIA['detenida']:
            DEMO.update(activa=False, fin='stop')
        elif not DEMO['acaba'] and (t > p['duracionS'] or (not p['sinPagina'] and a - DEMO['pagina'] > 5)):
            DEMO.update(acaba=a + 4, fin='tiempo' if t > p['duracionS'] else 'pagina')
        elif DEMO['acaba'] and a > DEMO['acaba']:
            DEMO.update(activa=False)
    DEMO['pagina'] = a
    v = []
    for i, x in enumerate(p['trenes'] if DEMO['activa'] else []):
        t = a - DEMO['desde'] - 2 * i
        f = 'frena' if DEMO['acaba'] else 'espera' if t < 0 or (p['porTurnos'] and i) else 'aviso' if t < 3 else 'acelera' if t < 11 else 'marcha'
        n = {'acelera': int(x['velocidad'] * min(1, (t - 3) / 8)), 'marcha': x['velocidad'], 'frena': x['velocidad'] // 2}.get(f, 0)
        loco(x['loco']).update(velocidad=n, duenno='demo' if n else None, visto=a)
        v.append({'loco': x['loco'], 'fase': f, 'velocidad': n})
    if p and not DEMO['activa']:
        for x in p['trenes']:
            if loco(x['loco'])['duenno'] == 'demo':
                loco(x['loco']).update(velocidad=0, duenno=None)
    return {'activa': DEMO['activa'], 'preparando': False, 'acabando': bool(DEMO['activa'] and DEMO['acaba']), 'fin': '' if DEMO['activa'] else DEMO['fin'],
            'restanteS': max(0, int(p['duracionS'] - (a - DEMO['desde']))) if DEMO['activa'] and not DEMO['acaba'] else 0,
            'sinPagina': bool(p and p['sinPagina']), 'responde': True, **VIA, 'trenes': v}


PRUEBA = {'fin': 0, 'cancelada': False}


class Placa(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def responde(self, codigo, datos, tipo='application/json'):
        cuerpo = datos if isinstance(datos, bytes) else json.dumps(datos).encode()
        self.send_response(codigo)
        self.send_header('Content-Type', tipo + '; charset=utf-8')
        self.send_header('Content-Length', str(len(cuerpo)))
        self.end_headers()
        self.wfile.write(cuerpo)

    def do_GET(self):
        ahora = time.time()
        if self.path == '/_rol':
            PLACA['administra'] = not PLACA['administra']
        if self.path == '/_falla':
            PLACA['falla'] = not PLACA['falla']
        if ahora < PLACA['vuelve'] and self.path.startswith('/api/'):
            return self.close_connection
        if self.path == '/_mudo':
            CV['mudo'] = not CV['mudo']
        if self.path.startswith('/_via/'):
            EN_VIA.symmetric_difference_update({int(self.path[6:])})
            return self.responde(200, sorted(EN_VIA))
        if self.path == '/_otra':
            PROG['direccion'] = 12 if PROG['direccion'] != 12 else 10
        valores = {1: PROG['direccion'], 29: 14, 266: PROG['valor']}
        if self.path == '/api/cv' and PROG['cvs'] and not programando():
            PROG['guardados'][f"{PROG['direccion']}_266"] = PROG['valor']
        leyendo = ahora < CV['fin']
        rutas = {
            '/_mudo': CV, '/_rol': PLACA, '/_falla': PLACA,
            '/api/detectores': {'responde': True, 'via': VIA['via'], 'modulos': DET['modulos'] + [propio()]},
            '/api/yo': {'administra': PLACA['administra']}, '/api/tarjeta': PLACA['tarjeta'],
            '/api/cv/guardados': PROG['guardados'],
            '/_otra': PROG,
            '/api/cv': {'leyendo': programando(), 'hechas': 0, 'total': len(PROG['cvs']), 'corrienteDevuelta': not programando(),
                        'cvs': [{'cv': n, **({'fallo': 'pendiente'} if programando() else {'valor': valores.get(n, 0)})} for n in PROG['cvs']]},
            '/api/cv/via': {'loco': CV['loco'], 'cv': CV['cv'], 'leyendo': leyendo, 'intentos': 1,
                            **({} if leyendo or CV['mudo'] or CV['loco'] not in EN_VIA else {'valor': 65 if CV['loco'] == 13 else CV['valor']})},
            '/api/volumen/prueba': {'activa': ahora < PRUEBA['fin'], 'cancelada': PRUEBA['cancelada'], 'tocadas': 0, 'total': 0},
            '/api/acceso': {'pideClave': False},
            '/api/config': CONFIG,
            '/api/estado': {
                'nombre': CONFIG['nombre'], 'version': PLACA['version'], 'fecha': PLACA['fecha'], 'tarjeta': PLACA['tarjeta'], 'encendidoS': int(ahora - INICIO), 'memoriaLibre': 212345,
                'placa': {'temperaturaC': 48.6, 'ram': {'libre': 212345, 'total': 327680, 'minima': 180224}, 'psram': {'libre': 8300000, 'total': 8388608},
                          'flash': {'usada': 1455103, 'total': 6553600}},
                'cable': {'enlace': True, 'ip': CONFIG['cable']['ip'], 'mac': '02:00:00:00:00:01'},
                'wifi': {'conectado': True, 'ssid': CONFIG['wifi']['ssid'], 'ip': '192.168.0.57', 'senal': -51, 'error': ''},
                'puntoAcceso': {'activo': False, 'ssid': '', 'ip': ''},
                'z21': {'ip': CONFIG['z21']['ip'], 'responde': True, 'hace': 420, 'serie': 123456, 'modelo': 'z21 start',
                        'firmware': '1.43', 'tensionV': 16.1, 'corrienteA': 0.12, 'temperaturaC': 31, 'via': 'encendida'}},
            '/api/wifi/redes': {'buscando': ahora < BUSCANDO['wifi'], 'redes': [] if ahora < BUSCANDO['wifi'] else REDES},
            '/api/z21/encontradas': {'buscando': ahora < BUSCANDO['z21'],
                                     'centrales': [] if ahora < BUSCANDO['z21'] else [{'ip': '192.168.0.111', 'serie': 123456}]},
            '/api/registro': {'ahoraS': 3700, 'atascoMaximoMs': 2300, 'corrienteMaximaA': 0.84, 'temperaturaMaximaC': 39, 'avisos': [
                {'s': 3500, 'texto': 'La web se ha quedado atascada 2.3 s'}, {'s': 1200, 'texto': 'Cortocircuito en la vía'}, {'s': 1, 'texto': 'Placa encendida'}]},
            '/_registro': REGISTRO,
        }
        if self.path.startswith('/api/desvios?d='):
            return self.responde(200, desvios(self.path.split('=')[1].split(',')))
        if self.path == '/_marcha':
            loco(10).update(velocidad=0 if loco(10)['velocidad'] else 40)
            return self.responde(200, {'ok': True})
        if self.path == '/_paquete':   # el último .zip de actualizacion.py
            return self.responde(200, max((WEB.parent.parent / 'Actualizaciones').glob('*.zip')).read_bytes(), 'application/zip')
        if self.path.startswith('/_det/'):
            red, k, l = self.path[6:].split('.')
            for m in DET['modulos']:
                if m.get('red') == red:
                    m['entradas'][int(k) - 1].update(ocupada=int(l) >= 0, locos=[int(l)] if int(l) > 0 else [])
            return self.responde(200, {'ok': True})
        if self.path.startswith('/_boton/'):
            DET['boton'] = self.path[8:]
            return self.responde(200, {'ok': True})
        if self.path == '/':
            return self.responde(200, PAGINA.read_bytes(), 'text/html')
        if self.path.startswith('/api/tracks?id='):
            t = TRACKS.get(self.path.split('id=')[1])
            return self.responde(200, t) if t else self.responde(404, {'error': 'Ese circuito no está guardado en la placa.'})
        if self.path.startswith('/api/disenos?id='):
            t = DIBUJOS.get(self.path.split('id=')[1])
            return self.responde(200, t) if t else self.responde(404, {'error': 'Ese circuito no está guardado en la placa.'})
        if self.path == '/api/disenos':
            return self.responde(200, {'tracks': [{'id': t['id'], 'nombre': t['nombre'], 'base': None} for t in DIBUJOS.values()]})
        if self.path == '/api/tracks':
            return self.responde(200, {'tracks': [{k: t[k] for k in ('id', 'nombre', 'base')} for t in TRACKS.values()]})
        if self.path == '/api/demo':
            return self.responde(200, demo())
        if self.path in ('/mandos', '/trenes', '/tracks', '/editor', '/demo', '/tele'):
            return self.responde(200, (WEB / (self.path[1:] + '.html')).read_bytes(), 'text/html')
        self.path = self.path.split('?')[0] if self.path.startswith('/fotos/') else self.path
        if self.path.startswith('/fotos/') and pathlib.Path(self.path).stem in FOTOS:
            return self.responde(200, FOTOS[pathlib.Path(self.path).stem], 'image/jpeg')
        if self.path == '/api/fotos':
            return self.responde(200, {'tarjeta': PLACA['tarjeta']['lista'], 'fotos': list(FOTOS)})
        if self.path.startswith('/fotos/') and (WEB / 'fotos' / pathlib.Path(self.path).name).is_file():
            return self.responde(200, (WEB / 'fotos' / pathlib.Path(self.path).name).read_bytes(), 'image/jpeg')
        if self.path.startswith('/api/registro/archivo'):
            from urllib.parse import urlparse, parse_qs
            q = parse_qs(urlparse(self.path).query)
            if not PLACA['tarjeta']['lista']:
                return self.responde(404, {'error': 'No hay una microSD que se pueda leer.'})
            linea = '2026-12-2%s 21:30:05  +%d s  Vía sin corriente, señal ñ€\n'
            datos = ''.join(linea % ('5' if q['anterior'] == ['1'] else '6', i) for i in range(400)).encode()
            trozo = datos[int(q['desde'][0]):][:8192]
            self.send_response(200)
            for c, v in (('Content-Type', 'text/plain; charset=utf-8'), ('Content-Length', len(trozo)), ('X-Largo', len(datos))):
                self.send_header(c, str(v))
            self.end_headers()
            return self.wfile.write(trozo)
        if self.path in ('/icono.svg', '/apple-touch-icon.png'):
            return self.responde(200, (WEB / self.path[1:]).read_bytes(), 'image/svg+xml' if self.path.endswith('svg') else 'image/png')
        if self.path in ('/estilo.css', '/letra-titulos.woff2', '/letra-texto.woff2'):
            return self.responde(200, (WEB / self.path[1:]).read_bytes(), 'text/css' if self.path.endswith('css') else 'font/woff2')
        if self.path in ('/pie.js', '/idioma.js', '/textos-gl.js', '/textos-en.js', '/volumen.js', '/circuitos.js', '/vias.js', '/trazado.js', '/proponer.js', '/niveles.js', '/obrero.js', '/circula.js', '/malla.js', '/vista3d.js', '/tres-188.js', '/programas.js'):
            return self.responde(200, (WEB / self.path[1:]).read_bytes(), 'text/javascript')
        if self.path == '/tren.webmanifest':
            return self.responde(200, (WEB / 'tren.webmanifest').read_bytes(), 'application/manifest+json')
        if self.path == '/api/trenes':
            return self.responde(200, (WEB / 'trenes.json').read_bytes())
        return self.responde(200, rutas[self.path]) if self.path in rutas else self.responde(404, {'error': 'No existe'})

    def cambia(self):
        largo = int(self.headers.get('Content-Length') or 0)
        crudo = self.rfile.read(largo)
        tipo = (self.headers.get('Content-Type') or '').split(';')[0]
        REGISTRO.append({'metodo': self.command, 'ruta': self.path, 'xtren': self.headers.get('X-Tren'), 'tipo': tipo,
                         'cuerpo': crudo.decode('utf-8', 'replace')})
        if self.path == '/api/fotos':
            REGISTRO[-1]['cuerpo'] = len(crudo)
            if tipo != 'image/jpeg' or self.headers.get('X-Tren') != '1' or crudo[:3] != b'\xff\xd8\xff' or crudo[-2:] != b'\xff\xd9' or len(crudo) > 1 << 20:
                return self.responde(400, {'error': 'Ese archivo no es una foto JPEG.'})
            FOTOS[self.headers['X-Foto']] = crudo
            return self.responde(200, {'ok': True})
        if self.path == '/api/fotos/borrar':
            return self.responde(200, {'ok': True}) if FOTOS.pop(json.loads(crudo)['nombre'], None) else self.responde(404, {'error': 'Esa foto no está en la microSD.'})
        if self.path == '/api/disenos':
            d = json.loads(crudo)
            if len(crudo) > 65536 or not isinstance(d.get('piezas'), list) or not isinstance(d.get('sistemas'), list) or not d.get('nombre'):
                return self.responde(400, {'error': 'Al circuito le faltan datos.'})
            DIBUJOS[d['id']] = d
            return self.responde(200, {'ok': True})
        if self.path == '/api/disenos/borrar':
            return self.responde(200, {'ok': True}) if DIBUJOS.pop(json.loads(crudo)['id'], None) else self.responde(404, {'error': 'Ese circuito no está guardado en la placa.'})
        if self.path == '/api/programa':
            REGISTRO[-1]['cuerpo'] = len(crudo)
            if crudo[288:296] != b'TREN-FW1' or tipo != 'application/octet-stream' or self.headers.get('X-Tren') != '1':
                return self.responde(400, {'error': 'Ese archivo no es un programa de Tren para esta placa.'})
            if VIA.get('marcha'):
                return self.responde(400, {'error': 'Para los trenes y espera a que acabe lo que está en marcha.'})
            if not PLACA['falla']:
                PLACA.update(version=crudo[296:312].split(b'\0')[0].decode(), fecha=crudo[312:336].split(b'\0')[0].decode())
            PLACA['vuelve'] = time.time() + 7
            return self.responde(200, {'ok': True})
        if self.path == '/api/tarjeta/formatear':
            time.sleep(1)
            PLACA['tarjeta'].update(lista=True, usadoMB=0)
            return self.responde(200, {'ok': True})
        if self.headers.get('X-Tren') != '1' or (largo and tipo != 'application/json'):
            return self.responde(403, {'error': 'Petición no permitida'})
        if self.path == '/api/tracks' and self.command == 'PUT':
            if largo > 16384:
                return self.responde(413, {'error': 'El cuerpo de la petición supera los 16384 bytes.'})
            d = json.loads(crudo)
            TRACKS[d['id']] = d
            return self.responde(200, {'ok': True})
        if self.path == '/api/tracks/borrar':
            return self.responde(200, {'ok': True}) if TRACKS.pop(json.loads(crudo)['id'], None) else self.responde(404, {'error': 'Ese circuito no está guardado en la placa.'})
        if self.path == '/api/cv/leer':
            d = json.loads(crudo)
            if d.get('soloUna') is not True:
                return self.responde(400, {'error': 'Confirma que solo hay una.', 'campo': 'soloUna'})
            if VIA['via'] != 'encendida' or VIA['detenida'] or any(x['velocidad'] for x in LOCOS.values()) or programando():
                return self.responde(409, {'error': 'La vía tiene que estar encendida.', 'campo': ''})
            PROG.update(cvs=d['cvs'], fin=time.time() + 2)
            return self.responde(202, {'ok': True})
        if self.path == '/api/cv/via':
            if time.time() < CV['fin']:
                return self.responde(409, {'error': 'Ya se está leyendo un CV.', 'campo': ''})
            CV.update(json.loads(crudo), fin=time.time() + 0.5)
            return self.responde(202, {'ok': True})
        if self.path == '/api/volumen/prueba':
            if VIA['via'] != 'encendida' or VIA['detenida'] or any(x['velocidad'] for x in LOCOS.values()):
                return self.responde(409, {'error': 'La vía tiene que estar encendida y todos los trenes parados.', 'campo': ''})
            PRUEBA.update(fin=time.time() + json.loads(crudo)['bocinas'][-1]['momento'] / 1000 + 1.5, cancelada=False)
            return self.responde(202, {'ok': True})
        if self.path == '/api/demo':
            if VIA['via'] != 'encendida' or VIA['detenida'] or DEMO['activa'] or any(x['velocidad'] for x in LOCOS.values()):
                return self.responde(409, {'error': 'La vía tiene que estar encendida y todos los trenes parados.', 'campo': ''})
            DEMO.update(activa=True, fin='', desde=time.time(), plan=json.loads(crudo), acaba=0.0, pagina=time.time())
            return self.responde(202, {'ok': True})
        if self.path == '/api/desvios':
            d = json.loads(crudo)
            if VIA['via'] != 'encendida' or VIA['detenida']:
                return self.responde(409, {'error': 'La vía está sin corriente o parada. Reanuda la marcha en Mandos.'})
            if any(x['velocidad'] for x in LOCOS.values()) and not d.get('conTrenes'):
                return self.responde(409, {'error': 'Hay trenes en marcha.', 'campo': 'conTrenes'})
            DESV['sale'] = time.time() + 0.4
            DESV['cola'] += d['ordenes']
            return self.responde(202, {'ok': True})
        if self.path == '/api/detectores/numerar':
            n = json.loads(crudo).get('direccion')
            if not isinstance(n, int) or not 1 <= n <= 255:
                return self.responde(400, {'error': 'El número va del 1 al 255.', 'campo': 'direccion'})
            if VIA['via'] != 'encendida' or VIA['detenida'] or any(x['velocidad'] for x in LOCOS.values()):
                return self.responde(409, {'error': 'La vía tiene que estar encendida y todos los trenes parados.'})
            for m in DET['modulos']:
                if m.get('red') == DET['boton']:
                    m['dir'] = n
            DET['boton'] = ''
            return self.responde(202, {'ok': True})
        if self.path == '/api/demo/acabar':
            DEMO.update(acaba=time.time() + 4, fin='pedido')
            return self.responde(200, {'ok': True})
        if self.path == '/api/volumen/cancelar':
            PRUEBA.update(fin=0, cancelada=True)
            return self.responde(200, {'ok': True})
        if self.path.startswith('/api/mandos/'):
            return self.responde(*mandos(self.path.split('/')[3], json.loads(crudo or b'{}')))
        if self.path == '/api/wifi/buscar' or self.path == '/api/z21/buscar':
            BUSCANDO[self.path.split('/')[2]] = time.time() + 1.5
            return self.responde(202, {'ok': True})
        datos = json.loads(crudo or b'{}')
        if self.path == '/api/config' and self.command == 'PUT':
            if datos.get('nombre') == 'malo':
                return self.responde(400, {'error': 'Ese nombre no vale', 'campo': 'nombre'})
            for k, v in datos.items():
                if k == 'claveWeb':
                    CONFIG['tieneClaveWeb'] = bool(v)
                elif k == 'claveAdmin':
                    CONFIG['tieneClaveAdmin'] = True
                elif isinstance(v, dict):
                    v = dict(v)
                    if 'clave' in v:
                        CONFIG['wifi']['tieneClave'] = bool(v.pop('clave'))
                    CONFIG[k].update(v)
                else:
                    CONFIG[k] = v
            return self.responde(200, {'ok': True, 'reiniciar': bool({'nombre', 'z21', 'cable'} & set(datos))})
        return self.responde(200, {'ok': True})

    do_PUT = do_POST = cambia


if __name__ == '__main__':
    puerto = int(sys.argv[1]) if len(sys.argv) > 1 else 8123
    print(f'http://localhost:{puerto}', flush=True)
    ThreadingHTTPServer(('127.0.0.1', puerto), Placa).serve_forever()
