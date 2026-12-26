#include "escucha.hpp"
#include "propios.hpp"
#include "red.hpp"

#include <Arduino.h>
#include <WiFiUdp.h>

namespace escucha {
namespace {

WiFiUDP udp;
bool abierto = false;
propios::Tabla tabla;

} // namespace

void actualizar() {
    const bool hay = red::wifiConectada();

    if (hay != abierto) {
        if (hay) {
            abierto = udp.begin(propios::kPuerto) != 0;
        } else {
            udp.stop();
            abierto = false;
        }
    }

    if (!abierto) {
        return;
    }

    // Pocos por vuelta: aunque alguien llene la red de avisos, los mandos van primero.
    for (int i = 0; i < 4; ++i) {
        const int largo = udp.parsePacket();

        if (largo <= 0) {
            return;
        }

        char datos[propios::kMaxAviso];
        const int leidos = udp.read(datos, sizeof(datos));

        if (largo <= static_cast<int>(sizeof(datos)) && leidos == largo) {
            tabla.aviso(datos, leidos, millis());
        }

        udp.clear();
    }
}

void escribir(JsonArray modulos) {
    tabla.escribir(modulos, millis());
}

} // namespace escucha
