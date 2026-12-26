#pragma once

#include <stddef.h>
#include <stdint.h>

// Avisos que esperan a escribirse en la microSD. La memoria es de quien llama: en la
// placa está en una zona que no se borra al reiniciar, así que lo último que pasó antes
// de un cuelgue se recupera al arrancar. Al encender, esa zona trae basura.
namespace diario {

constexpr size_t kLineas = 24;
constexpr size_t kTexto = 80;               // con el cero final
constexpr size_t kMaxLinea = 40 + kTexto;   // lo más que ocupa una línea escrita
constexpr size_t kMaxTodo = (kLineas + 1) * kMaxLinea;

struct Linea {
    uint32_t segundo;                       // desde que se encendió
    uint32_t fecha;                         // segundos desde 1970 en hora local; 0, no se sabe
    char texto[kTexto];
};

struct Memoria {
    uint32_t marca;
    uint32_t primera;                       // la más antigua
    uint32_t cantidad;
    uint32_t perdidas;                      // las que no han cabido
    Linea lineas[kLineas];
    uint32_t suma;                          // de todo lo anterior
};

// Al arrancar. Si lo que hay es bueno, se queda y devuelve cuántas líneas trae; si no, vacía y 0.
size_t recuperar(Memoria& m);

// Llena, pierde la más antigua. Los saltos de línea y demás caracteres de control del
// texto pasan a espacios; un texto largo se corta sin partir un carácter UTF-8.
void meter(Memoria& m, uint32_t segundo, uint32_t fecha, const char* texto);

// Escribe todas, de la más antigua a la más nueva, y un cero final. Devuelve los bytes sin
// contar el cero. Si no caben todas, no escribe ninguna y devuelve 0. No las quita.
//   2026-12-26 21:30:05  +123 s  Texto\n
//   sin hora             +123 s  Texto\n
// Si se han perdido, delante va una línea:  (3 avisos perdidos)\n   o   (1 aviso perdido)\n
size_t escribir(const Memoria& m, char* destino, size_t capacidad);

void vaciar(Memoria& m);                    // también las perdidas

} // namespace diario
