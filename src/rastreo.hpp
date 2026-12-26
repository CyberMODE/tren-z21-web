#pragma once

#include <cstddef>
#include <cstdint>

// Encuentra la IP de lo que haya al otro lado del cable aunque esté en otra red.
// Pregunta por ARP las direcciones habituales y escucha: cualquier trama ARP que
// llegue por el cable lleva la IP de quien la manda. No cambia nada en la central.
namespace rastreo {

void empezar(uint32_t ipPropia);
void parar();
bool activo();
void actualizar(uint32_t ahora);

// IP encontradas (orden de la máquina). Devuelve cuántas copia.
size_t leer(uint32_t* destino, size_t maximo);

} // namespace rastreo
