#include "registro.hpp"
#include "central.hpp"
#include "red.hpp"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <cstring>

namespace registro {
namespace {

constexpr size_t maximoAvisos = 60;
constexpr uint32_t intervalo = 500;
constexpr uint32_t atasco = 1500;       // una vuelta del bucle más larga se apunta

struct Aviso {
    uint32_t segundo;
    char texto[72];
};

Aviso avisos[maximoAvisos];
size_t siguiente = 0;
size_t cantidad = 0;

uint32_t ultimaMirada = 0;
uint32_t ultimaVuelta = 0;
uint32_t vueltaMaxima = 0;
float corrienteMaxima = 0;
int16_t temperaturaMaxima = 0;
bool wifi = false;
bool conCentral = false;
String via = "";

uint32_t segundos() {
    return static_cast<uint32_t>(esp_timer_get_time() / 1000000);
}

void anotar(const String& texto) {
    Aviso& a = avisos[siguiente];
    a.segundo = segundos();
    strlcpy(a.texto, texto.c_str(), sizeof(a.texto));
    siguiente = (siguiente + 1) % maximoAvisos;
    cantidad = min(cantidad + 1, maximoAvisos);
}

const char* textoVia(const String& v) {
    if (v == "encendida") return "Vía encendida";
    if (v == "apagada") return "Vía sin corriente";
    if (v == "parada") return "Parada de emergencia";
    if (v == "cortocircuito") return "Cortocircuito en la vía";
    if (v == "programacion") return "Vía en modo de programación";
    return nullptr;
}

} // namespace

void iniciar() {
    const char* motivo = "Placa encendida";

    switch (esp_reset_reason()) {
        case ESP_RST_SW:       motivo = "Placa reiniciada desde el programa"; break;
        case ESP_RST_PANIC:    motivo = "Placa reiniciada por un fallo del programa"; break;
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT:      motivo = "Placa reiniciada: el programa se había colgado"; break;
        case ESP_RST_BROWNOUT: motivo = "Placa reiniciada por una bajada de tensión"; break;
        default: break;
    }

    anotar(motivo);
    ultimaVuelta = ultimaMirada = millis();
}

void vigilar() {
    const uint32_t ahora = millis();
    const uint32_t vuelta = ahora - ultimaVuelta;
    ultimaVuelta = ahora;
    vueltaMaxima = max(vueltaMaxima, vuelta);

    if (vuelta >= atasco) {
        anotar("La web se ha quedado atascada " + String(vuelta / 1000.0f, 1) + " s");
    }

    if (ahora - ultimaMirada < intervalo) {
        return;
    }

    ultimaMirada = ahora;
    const bool hayWifi = red::wifiConectada();

    if (hayWifi != wifi) {
        wifi = hayWifi;
        anotar(hayWifi ? "WiFi conectada, señal " + String(WiFi.RSSI()) + " dBm"
                       : String("WiFi perdida"));
    }

    const central::Resumen z = central::resumen();

    if (z.responde != conCentral) {
        conCentral = z.responde;
        via = "";
        anotar(z.responde ? "La Z21 responde" : "La Z21 ha dejado de responder");
    }

    if (!z.responde) {
        return;
    }

    if (via != z.via) {
        via = z.via;

        if (const char* t = textoVia(via)) {
            anotar(t);
        }
    }

    corrienteMaxima = max(corrienteMaxima, z.corriente);
    temperaturaMaxima = max(temperaturaMaxima, z.temperatura);
}

void escribir(JsonObject destino) {
    destino["ahoraS"] = segundos();
    destino["atascoMaximoMs"] = vueltaMaxima;
    destino["corrienteMaximaA"] = corrienteMaxima;
    destino["temperaturaMaximaC"] = temperaturaMaxima;
    JsonArray lista = destino["avisos"].to<JsonArray>();

    for (size_t i = 1; i <= cantidad; ++i) {   // lo último, primero
        const Aviso& a = avisos[(siguiente + maximoAvisos - i) % maximoAvisos];
        JsonObject aviso = lista.add<JsonObject>();
        aviso["s"] = a.segundo;
        aviso["texto"] = a.texto;
    }
}

} // namespace registro
