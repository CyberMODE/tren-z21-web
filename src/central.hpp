#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <mandos.hpp>
#include <conductor.hpp>

namespace central {

// Arranca una tarea propia: los trenes se vigilan aunque la web esté ocupada
// esperando a un móvil con mala cobertura.
void iniciar();

// Mandos de las locomotoras (las reglas, en lib/mandos).
mandos::Resultado conducir(uint32_t cliente, uint32_t n, uint16_t loco,
                           uint8_t velocidad, bool adelante);
mandos::Resultado funcion(uint32_t cliente, uint16_t loco, uint8_t numero,
                          bool encendida);
mandos::Resultado latido(uint32_t cliente, const uint16_t* locos,
                         size_t cantidad, JsonObject destino);
mandos::Resultado reanudar();
void cortarCorriente();
void stop();

// Antes de reiniciar la placa: si algo se mueve, lo para.
void prepararReinicio();

void iniciarBusqueda();
void escribirEncontradas(JsonObject destino);
void escribirEstado(JsonObject destino);
struct Resumen {
    bool responde;
    const char* via;
    float corriente;
    int16_t temperatura;
};
Resumen resumen();

// Lectura de CV en modo de programación. En la z21 start se lee por la única
// salida de vía, así que SOLO puede haber una locomotora sobre los carriles.
constexpr size_t maximoCvs = 96;
enum class InicioCv { ok, ocupada, sinCentral, viaNoEncendida, noValido, trenesEnMarcha };
InicioCv leerCvs(const uint16_t* cvs, size_t cantidad);
// Escribe un CV y comprueba el acuse. Los CV 7 y 8 no se tocan: escribir en
// el 8 devuelve el decoder a fábrica.
InicioCv escribirCv(uint16_t cv, uint8_t valor);
void escribirCvs(JsonObject destino);

// Lee un CV de una locomotora concreta sin cortar la corriente ni pararla: la
// respuesta llega por RailCom (lo tienen que admitir la central y el decoder).
InicioCv leerCvEnVia(uint16_t loco, uint16_t cv);
void escribirCvEnVia(JsonObject destino);
bool enMarcha();
// Algo que un reinicio dejaría a medias: trenes, demo, lectura de CV o test de volumen.
bool ocupada();

// Para medir el volumen por USB, con todos los trenes parados. Nunca mueven nada.
// Pulsa una función el tiempo dado (100 a 3000 ms) y la suelta la propia placa.
InicioCv tocar(uint16_t loco, uint8_t funcion, uint32_t duracion);

// Test de volumen de la web: la placa toca sola una lista de bocinas, cada una a su
// hora, porque el teléfono está grabando y la página duerme. Todo tiene que seguir
// parado: si algo se mueve, hay un STOP o falta la central, se acaba.
struct Bocina {
    uint16_t loco;
    uint8_t funcion;
    uint32_t momento;   // ms desde ahora
};
constexpr size_t maximoBocinas = 24;
InicioCv empezarPrueba(const Bocina* bocinas, size_t cantidad);
void cancelarPrueba();
void escribirPrueba(JsonObject destino);

// Demo automática: la placa conduce sola, con las mismas reglas que un mando de la
// web. Un STOP, la central perdida o un corte de corriente la terminan.
InicioCv empezarDemo(const demo::Plan& plan);
void acabarDemo();
void escribirDemo(JsonObject destino);

// Detectores de vía (lib/detectores). Leerlos no mueve nada.
void escribirDetectores(JsonObject destino);
// Para ponerle su número a un detector que tiene pulsado el botón de programar:
// toma como suya la dirección del primer desvío que se mueva. Si en la maqueta
// hay un desvío con esa dirección, también se mueve; por eso pide todo parado.
InicioCv numerarDetector(uint16_t direccion);

// Desvíos (lib/desvios): la placa los mueve de uno en uno, en el orden pedido. O se
// aceptan todos o ninguno. Un STOP o un corte de corriente anulan los que faltan. Con
// trenes en marcha hay que pedirlo expresamente; durante la demo, no se puede.
struct OrdenDesvio {
    uint16_t direccion;
    uint8_t salida;     // 0 o 1
};
constexpr size_t maximoDesvios = 24;
InicioCv moverDesvios(const OrdenDesvio* ordenes, size_t cantidad, bool conTrenes);
// Posición de cada uno según la Z21: la última orden que ha dado, no lo que hace el motor.
void escribirDesvios(const uint16_t* direcciones, size_t cantidad, JsonObject destino);

InicioCv ponerFuncion(uint16_t loco, uint8_t funcion, bool encendida);
// Solo los CV del volumen total, 266 (Zimo) y 330 (Doehler & Haass), y el del
// motor en Doehler & Haass, 331.
InicioCv ponerVolumen(uint16_t loco, uint16_t cv, uint8_t valor);

} // namespace central
