#pragma once

#include <ArduinoJson.h>

// Los avisos por WiFi de los detectores hechos en casa (lib/propios). Solo escucha.
namespace escucha {

void actualizar();
void escribir(JsonArray modulos);

} // namespace escucha
