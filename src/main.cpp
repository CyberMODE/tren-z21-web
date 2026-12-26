#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoJson.h>

#include "ajustes.hpp"
#include "red.hpp"
#include "registro.hpp"
#include "central.hpp"
#include "servidor.hpp"
#include "escucha.hpp"
#include "programa.hpp"
#include "tarjeta.hpp"

namespace {

constexpr uint8_t pinBoot = 0;
constexpr uint32_t tiempoBorrado = 10000;
constexpr uint32_t tiempoRebote = 40;

bool iniciado = false;
bool bootHabilitado = false;
bool bootPulsado = false;
bool lecturaAnterior = false;
bool borradoSolicitado = false;
bool claveMostrada = false;

uint32_t ultimoCambioBoot = 0;
uint32_t inicioPulsacion = 0;

void actualizarBoot() {
    const uint32_t ahora = millis();
    const bool pulsado = digitalRead(pinBoot) == LOW;

    if (pulsado != lecturaAnterior) {
        lecturaAnterior = pulsado;
        ultimoCambioBoot = ahora;
    }

    if (static_cast<uint32_t>(ahora - ultimoCambioBoot) < tiempoRebote) {
        return;
    }

    // Una pulsación mantenida desde el encendido no borra los ajustes.
    // Primero debe detectarse el botón suelto con el programa en marcha.
    if (!bootHabilitado) {
        if (!pulsado) {
            bootHabilitado = true;
        }

        return;
    }

    if (!pulsado) {
        bootPulsado = false;
        borradoSolicitado = false;
        return;
    }

    if (!bootPulsado) {
        bootPulsado = true;
        inicioPulsacion = ahora;
        return;
    }

    if (!borradoSolicitado &&
        static_cast<uint32_t>(ahora - inicioPulsacion) >= tiempoBorrado) {
        borradoSolicitado = true;

        if (borrarAjustes()) {
            Serial.println("Ajustes borrados. Reiniciando.");
            ESP.restart();
        } else {
            Serial.println("No se han podido borrar los ajustes.");
        }
    }
}

void mostrarClaveAP() {
    if (!Serial) {
        claveMostrada = false;
        return;
    }

    if (!claveMostrada && iniciado) {
        Serial.println();
        Serial.printf("Controlador Tren %s (%s)\n", programa::ficha().version, programa::ficha().fecha);
        Serial.print("Clave del punto de acceso de ajustes: ");
        Serial.println(ajustes.claveAP);
        claveMostrada = true;
    }
}

// Órdenes por el USB, una por línea:
//   cv 1=10    escribe ese CV (los 7 y 8, no)
//   cv 8,7,1   lee esos CV (con UNA sola locomotora en la vía)
//   cv         escribe lo leído hasta ahora
//   Intro      repite la clave del punto de acceso y escribe el estado, el
//              mismo que da /api/estado. No incluye la clave de la WiFi.
// «via 10,330» lee ese CV de esa locomotora sin pararla; «via», el resultado.
bool ordenVia(const String& linea) {
    if (linea != "via" && !linea.startsWith("via ")) {
        return false;
    }

    JsonDocument documento;
    JsonObject raiz = documento.to<JsonObject>();
    const int coma = linea.indexOf(',');

    if (coma > 4) {
        raiz["inicio"] = static_cast<int>(central::leerCvEnVia(
            static_cast<uint16_t>(linea.substring(4, coma).toInt()),
            static_cast<uint16_t>(linea.substring(coma + 1).toInt())));
    }

    central::escribirCvEnVia(raiz);
    serializeJson(documento, Serial);
    Serial.println();
    return true;
}

// Medir el volumen, con todo parado: «toca 10,2,800» pulsa F2 esos milisegundos;
// «fn 10,1=1» enciende F1; «vol 10,330=96» cambia el volumen de esa locomotora.
bool ordenVolumen(const String& linea) {
    int loco = 0;
    int a = 0;
    int b = 0;
    char sobra = 0;
    int inicio = 0;

    if (sscanf(linea.c_str(), "toca %d,%d,%d%c", &loco, &a, &b, &sobra) == 3) {
        inicio = loco < 1 || a < 0 || a > 28 || b < 0
                     ? static_cast<int>(central::InicioCv::noValido)
                     : static_cast<int>(central::tocar(loco, a, b));
    } else if (sscanf(linea.c_str(), "fn %d,%d=%d%c", &loco, &a, &b, &sobra) == 3) {
        inicio = loco < 1 || a < 0 || a > 28 || b < 0 || b > 1
                     ? static_cast<int>(central::InicioCv::noValido)
                     : static_cast<int>(central::ponerFuncion(loco, a, b == 1));
    } else if (sscanf(linea.c_str(), "vol %d,%d=%d%c", &loco, &a, &b, &sobra) == 3) {
        inicio = loco < 1 || a < 0 || b < 0 || b > 255
                     ? static_cast<int>(central::InicioCv::noValido)
                     : static_cast<int>(central::ponerVolumen(loco, a, b));

        if (inicio == static_cast<int>(central::InicioCv::ok)) {
            servidor::recordarCv(loco, a, b);
        }
    } else {
        return false;
    }

    Serial.printf("{\"orden\": \"volumen\", \"inicio\": %d}\n", inicio);
    return true;
}

bool ordenCv(const String& linea) {
    if (linea != "cv" && !linea.startsWith("cv ")) {
        return false;
    }

    JsonDocument documento;
    JsonObject raiz = documento.to<JsonObject>();

    const int igual = linea.indexOf('=');

    if (igual > 3) {
        const long cv = linea.substring(3, igual).toInt();
        const String texto = linea.substring(igual + 1);
        const long valor = texto.toInt();
        const bool valido = cv >= 1 && cv <= 1024 && valor >= 0 &&
                            valor <= 255 && String(valor) == texto;

        raiz["inicio"] = static_cast<int>(
            valido ? central::escribirCv(static_cast<uint16_t>(cv),
                                         static_cast<uint8_t>(valor))
                   : central::InicioCv::noValido);
    } else if (linea.length() > 3) {
        uint16_t cvs[central::maximoCvs];
        size_t cantidad = 0;
        const char* resto = linea.c_str() + 3;

        while (cantidad < central::maximoCvs) {
            char* fin = nullptr;
            const unsigned long valor = strtoul(resto, &fin, 10);

            if (fin == resto || valor > 1024UL) {
                cantidad = 0;
                break;
            }

            cvs[cantidad++] = static_cast<uint16_t>(valor);

            if (*fin != ',') {
                break;
            }

            resto = fin + 1;
        }

        raiz["inicio"] = static_cast<int>(central::leerCvs(cvs, cantidad));
    }

    central::escribirCvs(raiz);
    serializeJson(documento, Serial);
    Serial.println();
    return true;
}

// «busca» empieza a buscar la central por el cable; «buscada», lo encontrado.
bool ordenBusca(const String& linea) {
    if (linea != "busca" && linea != "buscada") {
        return false;
    }

    if (linea == "busca") {
        central::iniciarBusqueda();
    }

    JsonDocument documento;
    central::escribirEncontradas(documento.to<JsonObject>());
    serializeJson(documento, Serial);
    Serial.println();
    return true;
}

// «sd» vuelve a mirar la microSD y dice qué hay; «sd formatear BORRAR» la deja vacía.
bool ordenTarjeta(const String& linea) {
    if (linea != "sd" && linea != "sd formatear BORRAR") {
        return false;
    }

    JsonDocument documento;
    JsonObject raiz = documento.to<JsonObject>();

    if (linea == "sd") {
        tarjeta::buscar();
    } else if (central::ocupada()) {
        raiz["formateada"] = false;
        raiz["error"] = "Hay algo en marcha.";
    } else {
        raiz["formateada"] = tarjeta::formatear();
    }

    tarjeta::escribirEstado(raiz["tarjeta"].to<JsonObject>(), true);
    serializeJson(documento, Serial);
    Serial.println();
    return true;
}

void atenderTeclado() {
    static String linea;
    bool completa = false;

    while (!completa && Serial.available() > 0) {
        const char c = static_cast<char>(Serial.read());

        if (c == '\n' || c == '\r') {
            completa = true;
        } else if (linea.length() < 512) {
            linea += c;
        }
    }

    if (!completa) {
        return;
    }

    const String orden = linea;
    linea = "";

    if (ordenCv(orden) || ordenVia(orden) || ordenVolumen(orden) || ordenBusca(orden) || ordenTarjeta(orden)) {
        return;
    }

    claveMostrada = false;
    mostrarClaveAP();

    JsonDocument documento;
    JsonObject raiz = documento.to<JsonObject>();
    raiz["encendidoS"] = millis() / 1000U;
    raiz["version"] = programa::ficha().version;
    raiz["fecha"] = programa::ficha().fecha;
    raiz["aPrueba"] = programa::aPrueba();
    raiz["memoriaLibre"] = ESP.getFreeHeap();
    raiz["enMarcha"] = central::enMarcha();
    servidor::escribirPlaca(raiz["placa"].to<JsonObject>());
    red::escribirEstado(raiz);
    central::escribirEstado(raiz["z21"].to<JsonObject>());
    serializeJsonPretty(documento, Serial);
    Serial.println();
}

} // namespace

void setup() {
    pinMode(pinBoot, INPUT_PULLUP);
    lecturaAnterior = digitalRead(pinBoot) == LOW;
    ultimoCambioBoot = millis();

    Serial.begin(115200);

    // La radio activa proporciona entropía al generador de esp_random().
    // No se guardan las credenciales de la estación en la memoria del driver.
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);

    if (!cargarAjustes()) {
        Serial.println("No se han podido cargar los ajustes.");
        Serial.println("Mantén BOOT pulsado 10 segundos para restaurarlos.");
        return;
    }

    iniciado = true;
    mostrarClaveAP();

    registro::iniciar();
    red::iniciar();
    central::iniciar();
    servidor::iniciar();
    tarjeta::iniciar();   // lo último: sin tarjeta tarda un poco en rendirse
    servidor::conservarFotos();
}

void loop() {
    actualizarBoot();
    programa::vigilar(iniciado && (red::wifiConectada() || red::puntoAccesoActivo()),
                      iniciado && central::enMarcha());

    if (!iniciado) {
        yield();
        return;
    }

    mostrarClaveAP();
    atenderTeclado();
    red::actualizar();
    escucha::actualizar();
    registro::vigilar();
    servidor::actualizar();

    yield();
}
