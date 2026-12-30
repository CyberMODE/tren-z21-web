#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

// Circuitos guardados en la flash de la placa (partición «spiffs», con LittleFS):
// un archivo JSON por circuito. El contenido lo entiende la página, no la placa.
// Hay dos carpetas: los circuitos de Tracks y los dibujos del editor.
namespace tracks {

constexpr size_t maximoTexto = 16384;
constexpr size_t maximoDibujo = 65536;
constexpr size_t maximoCircuitos = 20;

enum class Clase { circuito, dibujo };

enum class Resultado { ok, sinMemoria, noExiste, lleno, fallo };

void iniciar();
bool idValido(const String& id);
Resultado listar(JsonArray lista, Clase clase = Clase::circuito);
Resultado leer(const String& id, String& texto, Clase clase = Clase::circuito);
Resultado guardar(const String& id, const String& texto, Clase clase = Clase::circuito);
Resultado borrar(const String& id, Clase clase = Clase::circuito);

} // namespace tracks
