"""Antes de compilar: deja en web_gz/ las páginas comprimidas, que es lo que va en la placa."""
import gzip, pathlib
Import("env")  # noqa: F821  (lo pone PlatformIO)
raiz = pathlib.Path(env["PROJECT_DIR"])  # noqa: F821
destino = raiz / "web_gz"
exec((raiz / "idiomas" / "juntar.py").read_text(), {"raiz": raiz})   # web/textos-gl.js y textos-en.js
destino.mkdir(exist_ok=True)
for origen in sorted((raiz / "web").iterdir()):
    if origen.suffix in (".html", ".js", ".json", ".svg", ".css", ".webmanifest"):
        nuevo = gzip.compress(origen.read_bytes(), 9, mtime=0)
        archivo = destino / (origen.name + ".gz")
        if not archivo.exists() or archivo.read_bytes() != nuevo:
            archivo.write_bytes(nuevo)
