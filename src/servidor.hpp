#pragma once

#include <ArduinoJson.h>

namespace servidor {

void iniciar();
void escribirPlaca(JsonObject placa);
void actualizar();
// Copia a la microSD las fotos de serie que no tenga: así siguen ahí aunque se instale
// un programa que no las lleve, como el público.
void conservarFotos();
void solicitarReinicio();
// Último valor conocido de un CV, para enseñarlo aunque la máquina no conteste.
void recordarCv(unsigned loco, unsigned cv, int valor);

} // namespace servidor
