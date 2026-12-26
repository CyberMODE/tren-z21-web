#pragma once

#include <ArduinoJson.h>

// Lo que ha ido pasando desde que se encendió la placa: cortes de WiFi, de la
// central, cortocircuitos, cuelgues y ratos en los que la web se ha quedado atascada.
// Los últimos avisos están en memoria; todos van además a la microSD, a
// /registro/registro.txt. Todo se llama desde el bucle principal.
namespace registro {

void iniciar();
void vigilar();
void escribir(JsonObject destino);
void guardar();                              // a la microSD, lo que espere
// La placa no tiene reloj: la hora local (segundos desde 1970) la da el navegador.
void ponerHora(uint32_t local);

} // namespace registro
