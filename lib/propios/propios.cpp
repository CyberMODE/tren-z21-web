#include "propios.hpp"

#include <string.h>

namespace propios {
namespace {

// Lista de ceros y unos a bits. Devuelve cuántos había, o -1 si algo no vale.
int aBits(JsonVariantConst lista, uint8_t& bits) {
    if (!lista.is<JsonArrayConst>() || lista.size() > 8) {
        return -1;
    }

    int n = 0;
    bits = 0;

    for (JsonVariantConst x : lista.as<JsonArrayConst>()) {
        const int v = x.is<int>() ? x.as<int>() : -1;

        if (v != 0 && v != 1) {
            return -1;
        }

        bits |= static_cast<uint8_t>(v << n++);
    }

    return n;
}

} // namespace

bool Tabla::aviso(const char* datos, size_t largo, uint32_t ahora) {
    JsonDocument d;

    if (largo > kMaxAviso || deserializeJson(d, datos, largo) || strcmp(d["tren"] | "", "detectores") != 0) {
        return false;
    }

    const int id = d["id"] | 0;
    uint8_t ocupados = 0, barreras = 0;
    const int cantones = aBits(d["cantones"], ocupados);

    if (id < 1 || id > 255 || cantones < 1 || aBits(d["barreras"], barreras) < 0) {
        return false;
    }

    Modulo* sitio = nullptr;

    for (Modulo& m : modulos_) {
        if (m.id == id) {
            sitio = &m;
            break;
        }

        if (sitio == nullptr && (m.id == 0 || ahora - m.visto >= kOlvidoMs)) {
            sitio = &m;
        }
    }

    if (sitio == nullptr) {
        return false;
    }

    if (sitio->id != id || ahora - sitio->visto >= kOlvidoMs) {
        *sitio = {};
        sitio->id = static_cast<uint8_t>(id);
    }

    sitio->cantones = static_cast<uint8_t>(cantones);
    sitio->ocupados = ocupados;
    sitio->barreras = barreras;
    sitio->simula = d["simula"] | false;
    sitio->visto = ahora;
    const uint32_t paso = d["paso"]["n"] | 0U;
    const float kmh = d["paso"]["kmh"] | 0.0f;

    if (paso != sitio->paso) {
        sitio->paso = kmh > 0 && kmh < 2000 ? paso : 0;
        sitio->kmh = kmh;
        sitio->sentido = (d["paso"]["sentido"] | 0) < 0 ? -1 : 1;
        sitio->pasoVisto = ahora;
    }

    return true;
}

void Tabla::escribir(JsonArray modulos, uint32_t ahora) const {
    for (const Modulo& m : modulos_) {
        if (m.id == 0 || ahora - m.visto >= kOlvidoMs) {
            continue;
        }

        JsonObject o = modulos.add<JsonObject>();
        o["dir"] = m.id;
        o["bus"] = "propio";
        o["callado"] = ahora - m.visto >= kCaducidadMs;

        if (m.simula) {
            o["simula"] = true;
        }

        JsonArray entradas = o["entradas"].to<JsonArray>();

        for (uint8_t i = 0; i < m.cantones; ++i) {
            entradas.add<JsonObject>()["ocupada"] = (m.ocupados >> i & 1) != 0;
        }

        JsonArray barreras = o["barreras"].to<JsonArray>();
        barreras.add((m.barreras & 1) != 0);
        barreras.add((m.barreras & 2) != 0);

        if (m.paso != 0) {
            o["paso"]["kmh"] = m.kmh;
            o["paso"]["sentido"] = m.sentido;
            o["paso"]["haceS"] = (ahora - m.pasoVisto) / 1000;
        }
    }
}

} // namespace propios
