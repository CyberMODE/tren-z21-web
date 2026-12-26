#pragma once

#include <stddef.h>
#include <stdint.h>

#include "z21.hpp"

// Lo que dicen los detectores de vía. Solo escucha: no manda nada.
// Un 10808 puede llegar por dos caminos a la vez: directo por el bus CAN y
// copiado por la Z21 como si fuera del R-Bus. Manda el CAN, que dice más.
namespace detectores {

constexpr size_t kMaxCan = 16;
constexpr size_t kModulosRBus = 20;
constexpr uint32_t kCaducidadMs = 30000;

enum class Origen : uint8_t { can, rbus };

struct Entrada {
    bool conocida = false;     // ha llegado su estado alguna vez
    bool ocupada = false;
    bool tension = false;      // solo CAN
    uint8_t sobrecarga = 0;    // solo CAN: 0 a 3
    uint16_t locos[2] = {0, 0};  // solo CAN, por RailCom; 0 = ninguna
};

struct Modulo {
    Origen origen = Origen::can;
    uint16_t red = 0;          // identificador CAN; 0 en el R-Bus
    uint16_t direccion = 0;    // la que se pone en el detector
    uint32_t visto = 0;        // ms del último mensaje
    bool caducado = false;     // lleva kCaducidadMs o más sin decir nada
    Entrada entradas[8];
};

class Tabla {
public:
    void borrar();
    // Devuelve true si el evento era de detectores y era válido.
    bool evento(const z21::Event& evento, uint32_t ahora);
    // Copia los módulos: primero los CAN por dirección (y red si empatan) y
    // luego los del R-Bus por dirección. Devuelve cuántos ha escrito.
    size_t modulos(Modulo* destino, size_t maximo, uint32_t ahora) const;

private:
    Modulo can_[kMaxCan];
    size_t cantidadCan_ = 0;
    uint8_t rbus_[kModulosRBus] = {};
    bool rbusUsado_[kModulosRBus] = {};  // alguna vez ha tenido una entrada ocupada
    bool rbusRecibido_[2] = {};
    uint32_t rbusVisto_[2] = {};
};

} // namespace detectores
