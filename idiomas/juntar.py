"""Pasa idiomas/es.json y sus traducciones a web/textos-IDIOMA.js. Lo llama comprimir_web.py; a mano:

    python3 idiomas/juntar.py

Una traducción a la que le falte un hueco ({0}, {1}…) para la compilación."""
import json, pathlib, re
raiz = globals().get("raiz") or pathlib.Path(__file__).resolve().parent.parent
lee = lambda idioma: {x["id"]: x["texto"] for x in json.loads((raiz / "idiomas" / f"{idioma}.json").read_text())}
huecos = lambda t: sorted(re.findall(r"\{\d+\}", t))
origen = lee("es")
for idioma in ("gl", "en"):
    tabla = {}
    for clave, texto in lee(idioma).items():
        if clave in origen and texto != origen[clave]:
            if huecos(texto) != huecos(origen[clave]):
                raise SystemExit(f"{idioma}: huecos distintos en «{origen[clave]}» → «{texto}»")
            tabla[origen[clave]] = texto
    nuevo = "Idioma.textos(" + json.dumps(tabla, ensure_ascii=False, separators=(",", ":")).replace("</", "<\\/") + ");\n"
    archivo = raiz / "web" / f"textos-{idioma}.js"
    if not archivo.exists() or archivo.read_text() != nuevo:
        archivo.write_text(nuevo)
