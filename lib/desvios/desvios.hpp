#pragma once

#include <stddef.h>
#include <stdint.h>

// Órdenes a los desvíos, una detrás de otra: activa la bobina, la suelta y deja
// respirar a la fuente antes del siguiente. No habla con la red: dice qué hay
// que mandar ahora. Direcciones como las ve una persona, desde 1.
namespace desvios {

constexpr size_t kMaxCola = 32;
constexpr size_t kMaxTabla = 64;
constexpr uint16_t kMaxDireccion = 2048;
constexpr uint32_t kPulsoMs = 150;       // bobina activada
constexpr uint32_t kRepiteMs = 50;       // de la primera a la segunda suelta
constexpr uint32_t kPausaMs = 200;       // de la segunda suelta al desvío siguiente
constexpr uint32_t kConsultaMs = 60;     // entre dos consultas
constexpr uint32_t kReconsultaMs = 5000; // a un desvío que no ha contestado
constexpr uint8_t kSinDatos = 255;

enum class Tipo : uint8_t { nada, activa, suelta, consulta };

struct Accion {
    Tipo tipo = Tipo::nada;
    uint16_t direccion = 0;
    uint8_t salida = 0;      // 0 o 1
};

class Desvios {
public:
    // Pone una orden al final de la cola. Si esa dirección ya tenía una sin
    // empezar, la vieja se quita. false: datos no válidos o cola llena (y
    // entonces no cambia nada).
    bool pedir(uint16_t direccion, uint8_t salida);
    // Quita lo que no ha empezado. La bobina activada se suelta igual.
    void vaciar();
    // Hay que preguntar a la central cómo está este desvío (si no se sabe).
    // false: no válida o tabla llena. Repetirla no hace nada.
    bool vigilar(uint16_t direccion);
    // Lo que contesta o avisa la central: 0 nunca movido, 1 salida 0,
    // 2 salida 1, 3 no válido. Solo cuentan las direcciones de la tabla.
    void aviso(uint16_t direccion, uint8_t estado);
    // Olvida las posiciones y lo ya preguntado (se ha cambiado de central o se
    // ha perdido). Conserva las direcciones vigiladas.
    void olvidar();
    // 0 o 1, lo último que ha dicho la central; kSinDatos si no se sabe.
    uint8_t posicion(uint16_t direccion) const;
    // Queda alguna orden, una bobina por soltar o la pausa de después.
    bool ocupada() const;
    // Órdenes sin empezar, más la que está en marcha hasta su segunda suelta.
    size_t pendientes() const;
    // Se llama muy a menudo. Como mucho, una acción cada vez.
    Accion siguiente(uint32_t ahora);

private:
    struct Orden { uint16_t direccion; uint8_t salida; };
    struct Fila {
        uint16_t direccion;
        uint8_t posicion;
        bool preguntar;      // no se sabe o se acaba de mover
        bool preguntado;     // ya se ha mandado al menos una consulta
        uint32_t cuando;     // de la última consulta
    };
    enum class Fase : uint8_t { libre, activada, soltada, pausa };

    Orden cola_[kMaxCola] = {};
    size_t enCola_ = 0;
    Fila tabla_[kMaxTabla] = {};
    size_t filas_ = 0;
    Fase fase_ = Fase::libre;
    Orden actual_ = {};
    uint32_t marca_ = 0;
    bool consultado_ = false;
    uint32_t marcaConsulta_ = 0;
    size_t turno_ = 0;
};

} // namespace desvios
