#pragma once

#include <cstddef>
#include <cstdint>

// Cambiar el programa de la placa por la red. La placa tiene dos huecos: se escribe
// en el que no se usa y se arranca de él. Si el nuevo no llega a funcionar, la placa
// vuelve sola al anterior.
namespace programa {

// Va en un sitio fijo del archivo (byte 288): así se sabe que es de Tren, y cuál.
struct Ficha {
    char marca[8];
    char version[16];
    char fecha[24];
};

const Ficha& ficha();
bool aPrueba();              // recién puesto y todavía sin dar por bueno

// Un error es un texto para la persona; nullptr, todo bien.
const char* empezar(const uint8_t* primeros, size_t cuantos, size_t total);
const char* escribir(const uint8_t* datos, size_t cuantos);
const char* terminar();      // comprueba el archivo entero y lo deja para el próximo arranque
void abandonar();
size_t hueco();

// Desde loop(): da por bueno el programa si la red funciona, o vuelve al anterior.
void vigilar(bool redLista, bool enMarcha);

} // namespace programa
