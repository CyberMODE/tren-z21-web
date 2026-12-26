#pragma once

#include <ArduinoJson.h>

// Lo que ha ido pasando desde que se encendió la placa: cortes de WiFi, de la
// central, cortocircuitos y ratos en los que la web se ha quedado atascada. Vive
// en la memoria: al apagar se pierde. Todo se llama desde el bucle principal.
namespace registro {

void iniciar();
void vigilar();
void escribir(JsonObject destino);

} // namespace registro
