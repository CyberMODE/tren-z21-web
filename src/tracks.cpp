#include "tracks.hpp"

#include <LittleFS.h>

namespace tracks {
namespace {

const char* carpetaDe(Clase clase) {
    return clase == Clase::dibujo ? "/dibujos" : "/tracks";
}

size_t maximoDe(Clase clase) {
    return clase == Clase::dibujo ? maximoDibujo : maximoTexto;
}

bool lista_ = false;

String ruta(const String& id, Clase clase) {
    return String(carpetaDe(clase)) + "/" + id + ".json";
}

} // namespace

void iniciar() {
    // La primera vez da formato a la partición, que hasta ahora no se usaba.
    lista_ = LittleFS.begin(true);

    for (const Clase clase : {Clase::circuito, Clase::dibujo}) {
        const char* carpeta = carpetaDe(clase);
        lista_ = lista_ && (LittleFS.exists(carpeta) || LittleFS.mkdir(carpeta));
    }
}

bool idValido(const String& id) {
    if (id.isEmpty() || id.length() > 24) {
        return false;
    }

    for (size_t i = 0; i < id.length(); ++i) {
        const char c = id[i];

        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) {
            return false;
        }
    }

    return true;
}

Resultado listar(JsonArray lista, Clase clase) {
    if (!lista_) {
        return Resultado::sinMemoria;
    }

    JsonDocument filtro;
    filtro["nombre"] = true;
    filtro["base"] = true;
    File directorio = LittleFS.open(carpetaDe(clase));

    for (File archivo = directorio.openNextFile(); archivo;
         archivo = directorio.openNextFile()) {
        String nombre = archivo.name();

        if (!nombre.endsWith(".json")) {
            continue;
        }

        nombre.remove(nombre.length() - 5);
        JsonDocument documento;

        if (!idValido(nombre) ||
            deserializeJson(documento, archivo,
                            DeserializationOption::Filter(filtro))) {
            continue;
        }

        JsonObject elemento = lista.add<JsonObject>();
        elemento["id"] = nombre;
        elemento["nombre"] = documento["nombre"];
        elemento["base"] = documento["base"];
    }

    return Resultado::ok;
}

Resultado leer(const String& id, String& texto, Clase clase) {
    if (!lista_) {
        return Resultado::sinMemoria;
    }

    if (!LittleFS.exists(ruta(id, clase))) {
        return Resultado::noExiste;
    }

    File archivo = LittleFS.open(ruta(id, clase), "r");

    if (!archivo || archivo.size() > maximoDe(clase)) {
        return Resultado::fallo;
    }

    const size_t bytes = archivo.size();
    texto = archivo.readString();
    return texto.length() == bytes ? Resultado::ok : Resultado::fallo;
}

Resultado guardar(const String& id, const String& texto, Clase clase) {
    if (!lista_) {
        return Resultado::sinMemoria;
    }

    const String destino = ruta(id, clase);

    if (!LittleFS.exists(destino)) {
        size_t cuantos = 0;
        File directorio = LittleFS.open(carpetaDe(clase));

        for (File archivo = directorio.openNextFile(); archivo;
             archivo = directorio.openNextFile()) {
            if (String(archivo.name()).endsWith(".json")) {
                ++cuantos;
            }
        }

        if (cuantos >= maximoCircuitos) {
            return Resultado::lleno;
        }
    } else {
        String anterior;

        // La memoria se desgasta al escribir: solo si ha cambiado.
        if (leer(id, anterior, clase) == Resultado::ok && anterior == texto) {
            return Resultado::ok;
        }
    }

    // Primero en otro archivo: si se va la corriente, queda el de antes.
    const String temporal = String(carpetaDe(clase)) + "/nuevo.tmp";
    File archivo = LittleFS.open(temporal, "w");

    if (!archivo) {
        return Resultado::fallo;
    }

    const size_t escritos = archivo.print(texto);
    archivo.close();

    if (escritos != texto.length() || !LittleFS.rename(temporal, destino)) {
        LittleFS.remove(temporal);
        return Resultado::fallo;
    }

    return Resultado::ok;
}

Resultado borrar(const String& id, Clase clase) {
    if (!lista_) {
        return Resultado::sinMemoria;
    }

    if (!LittleFS.exists(ruta(id, clase))) {
        return Resultado::noExiste;
    }

    return LittleFS.remove(ruta(id, clase)) ? Resultado::ok : Resultado::fallo;
}

} // namespace tracks
