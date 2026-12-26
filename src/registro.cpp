#include "registro.hpp"
#include "central.hpp"
#include "diario.hpp"
#include "programa.hpp"
#include "red.hpp"
#include "tarjeta.hpp"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_attr.h>
#include <esp_core_dump.h>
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
    char texto[diario::kTexto];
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

// Escribir en la tarjeta para un momento la web y, si la tarjeta falla, más de uno.
// Con trenes en marcha se escribe poco; la zona que no se borra al reiniciar guarda lo
// que falte si hay un cuelgue.
constexpr uint32_t esperaParado = 5000;
constexpr uint32_t esperaEnMarcha = 60000;
constexpr uint32_t cadaHora = 3600;
RTC_NOINIT_ATTR diario::Memoria pendientes;
uint32_t ultimoGuardado = 0;
uint32_t ultimoResumen = 0;
uint32_t horaAlEncender = 0;            // 0: no se sabe

uint32_t segundos() {
    return static_cast<uint32_t>(esp_timer_get_time() / 1000000);
}

void anotar(const String& texto) {
    diario::meter(pendientes, segundos(), horaAlEncender == 0 ? 0 : horaAlEncender + segundos(), texto.c_str());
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

// Dónde se colgó: con el .elf de esa versión se saca la línea del programa.
void anotarCuelgue() {
    static esp_core_dump_summary_t cuelgue;

    if (esp_core_dump_get_summary(&cuelgue) != ESP_OK) {
        return;
    }

    char linea[diario::kTexto];
    snprintf(linea, sizeof(linea), "Cuelgue en %.15s, PC %08lx, programa %.16s", cuelgue.exc_task,
             static_cast<unsigned long>(cuelgue.exc_pc), reinterpret_cast<const char*>(cuelgue.app_elf_sha256));
    anotar(linea);

    for (uint32_t i = 0; i < cuelgue.exc_bt_info.depth && i < 16; i += 6) {
        size_t n = snprintf(linea, sizeof(linea), "Pila:");

        for (uint32_t k = i; k < i + 6 && k < cuelgue.exc_bt_info.depth && k < 16; ++k) {
            n += snprintf(linea + n, sizeof(linea) - n, " %08lx", static_cast<unsigned long>(cuelgue.exc_bt_info.bt[k]));
        }

        anotar(linea);
    }
}

void resumenDeLaHora() {
    char linea[diario::kTexto];
    snprintf(linea, sizeof(linea), "Sigue: RAM %u KB (mín. %u), WiFi %d dBm, placa %.0f °C, máx. %.2f A",
             static_cast<unsigned>(ESP.getFreeHeap() / 1024), static_cast<unsigned>(ESP.getMinFreeHeap() / 1024),
             red::wifiConectada() ? static_cast<int>(WiFi.RSSI()) : 0, temperatureRead(), corrienteMaxima);
    anotar(linea);
}

} // namespace

void iniciar() {
    diario::recuperar(pendientes);          // lo que quedó sin escribir antes de reiniciar
    bool cuelgue = false;
    const char* motivo = "Placa encendida";

    switch (esp_reset_reason()) {
        case ESP_RST_SW:       motivo = "Placa reiniciada desde el programa"; break;
        case ESP_RST_PANIC:    motivo = "Placa reiniciada por un fallo del programa"; cuelgue = true; break;
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT:      motivo = "Placa reiniciada: el programa se había colgado"; cuelgue = true; break;
        case ESP_RST_BROWNOUT: motivo = "Placa reiniciada por una bajada de tensión"; break;
        default: break;
    }

    anotar(String(motivo) + ", versión " + programa::ficha().version);

    if (cuelgue) {
        anotarCuelgue();
    }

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

    if (segundos() - ultimoResumen >= cadaHora) {
        ultimoResumen = segundos();
        resumenDeLaHora();
    }

    const bool lleno = pendientes.cantidad > diario::kLineas * 3 / 4;

    if (ahora - ultimoGuardado >= (central::enMarcha() && !lleno ? esperaEnMarcha : esperaParado)) {
        guardar();
    }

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

void guardar() {
    ultimoGuardado = millis();

    if (pendientes.cantidad == 0 || !tarjeta::lista()) {
        return;                             // sin tarjeta, esperan en memoria
    }

    static char texto[diario::kMaxTodo + 1];
    const size_t largo = diario::escribir(pendientes, texto, sizeof(texto));

    if (largo != 0 && tarjeta::anadirRegistro(texto, largo)) {
        diario::vaciar(pendientes);
    }
}

void ponerHora(uint32_t local) {
    constexpr uint32_t desde = 1767225600;  // 2026
    constexpr uint32_t hasta = 2840140800;  // 2060

    if (local < desde || local > hasta) {
        return;
    }

    const uint32_t base = local - segundos();
    const uint32_t distancia = base > horaAlEncender ? base - horaAlEncender : horaAlEncender - base;

    if (distancia > 60) {
        horaAlEncender = base;
        anotar("Hora puesta por el navegador");
    }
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
