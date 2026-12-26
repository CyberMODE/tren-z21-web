#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

// Circuitos guardados en la flash de la placa (partición «spiffs», con LittleFS):
// un archivo JSON por circuito. El contenido lo entiende la página, no la placa.
namespace tracks {

constexpr size_t maximoTexto = 16384;
constexpr size_t maximoCircuitos = 20;

enum class Resultado { ok, sinMemoria, noExiste, lleno, fallo };

void iniciar();
bool idValido(const String& id);
Resultado listar(JsonArray lista);
Resultado leer(const String& id, String& texto);
Resultado guardar(const String& id, const String& texto);
Resultado borrar(const String& id);

} // namespace tracks
