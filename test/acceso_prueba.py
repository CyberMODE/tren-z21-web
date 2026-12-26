"""Entrada con clave (de prueba) de varios aparatos a la vez, con la lógica de la placa.
acceso_prueba.py BINARIO_test_digest [BINARIO_acceso_webkit]
«viejo» imita el WebServer de Arduino (un solo nonce); «nuevo» usa lib/digest."""
import hashlib, re, secrets, subprocess, sys, threading, time
from concurrent.futures import ThreadPoolExecutor
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
BIN, WEBKIT = sys.argv[1], (sys.argv[2:] or [None])[0]
CLAVE = "clave de prueba"
md5 = lambda t: hashlib.md5(t.encode()).hexdigest()

def servidor(nuevo):
    class H(BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"
        def log_message(self, *a): pass
        def responde(self, codigo, cuerpo=b"ok", **cab):
            self.send_response(codigo)
            for k, v in cab.items(): self.send_header(k.replace("_", "-"), v)
            self.send_header("Cache-Control", "no-store"); self.send_header("Content-Type", "text/html")
            self.send_header("Content-Length", str(len(cuerpo))); self.end_headers(); self.wfile.write(cuerpo)
        def do_POST(self): self.rfile.read(int(self.headers.get("Content-Length", 0))); self.do_GET()
        def do_GET(self):
            s = self.server; ruta = self.path.split("?")[0]
            if ruta == "/": return self.responde(200, b"<!doctype html><title>x</title>")
            if ruta == "/_salta": s.salto += 13 * 3600; return self.responde(200)
            time.sleep(0.01)
            a = self.headers.get("Authorization", ""); ahora = str(int(time.time() - s.t0) + s.salto)
            if nuevo:
                r = subprocess.run([BIN, "comprobar", ahora, self.command, ruta], input=a, text=True, capture_output=True).stdout
                if r == "0": return self.responde(200)
                nonce = subprocess.run([BIN, "nonce", ahora], text=True, capture_output=True).stdout
                return self.responde(401, WWW_Authenticate=f'Digest realm="Tren", qop="auth", algorithm=MD5, nonce="{nonce}"' + (", stale=true" if r == "1" else ""))
            c = {k: v.strip('"') for k, v in re.findall(r'(\w+)=("[^"]*"|[^, ]+)', a)}
            with s.cerrojo:
                if c.get("nonce") == s.nonce and c.get("response") == md5(":".join([md5(f"tren:Tren:{CLAVE}"), c["nonce"], c["nc"], c["cnonce"], "auth", md5(f"{self.command}:{c['uri']}")])):
                    vale = True
                else: vale = False; s.nonce = secrets.token_hex(16); n = s.nonce
            self.responde(200) if vale else self.responde(401, WWW_Authenticate=f'Digest realm="Tren", qop="auth", nonce="{n}", opaque="x"')
    s = ThreadingHTTPServer(("127.0.0.1", 0), H); s.daemon_threads = True
    s.handle_error = lambda *a: None                 # curl corta conexiones al acabar
    s.nonce, s.cerrojo, s.t0, s.salto = "", threading.Lock(), time.time(), 0
    threading.Thread(target=s.serve_forever, daemon=True).start()
    return s, f"http://localhost:{s.server_port}"

def curl(url, veces, clave=CLAVE, *mas):
    r = subprocess.run(["curl", "-s", "--digest", "-u", f"tren:{clave}", *mas, "-w", "%{http_code}\n", *sum((["-o", "/dev/null", f"{url}/api/trenes?n={i}"] for i in range(veces)), [])], capture_output=True, text=True, timeout=90)
    return r.stdout.split()

fallos = 0
for nuevo in (False, True):
    s, url = servidor(nuevo); fin = threading.Event()
    solo = curl(url, 10)
    def intruso():                                   # una pestaña vieja que insiste sin clave
        while not fin.is_set():
            subprocess.run(["curl", "-s", "-o", "/dev/null", url + "/api/estado"]); fin.wait(0.03)
    t = threading.Thread(target=intruso); t.start()
    with ThreadPoolExecutor(5) as p:
        varios = sum(p.map(lambda i: curl(url, 30), range(4)), [])
    mala, post = curl(url, 3, "otra"), curl(url, 3, CLAVE, "-d", "{}")
    web = subprocess.run([WEBKIT, url], capture_output=True, text=True, timeout=120).stdout.strip() if WEBKIT else "sin probar"
    fin.set(); t.join()
    print("NUEVO" if nuevo else "VIEJO", f"| uno solo {solo.count('200')}/10 | cuatro a la vez {varios.count('200')}/120 | POST {post.count('200')}/3 | clave mala entra {mala.count('200')}/3 | WebKit: {web}", flush=True)
    if nuevo: fallos += solo.count("200") != 10 or varios.count("200") != 120 or post.count("200") != 3 or "200" in mala or (WEBKIT is not None and not web.startswith("bien"))
    s.shutdown()
print("fallos:", fallos); sys.exit(fallos != 0)
