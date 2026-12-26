#pragma once

#include <ArduinoJson.h>
#include <stddef.h>
#include <stdint.h>

// Los detectores hechos en casa: placas que avisan por la WiFi, varias veces por segundo, de
// qué cantones tienen ocupados. Van sin clave, así que esto solo sirve para enseñarlo: nada
// que mueva o pare trenes puede fiarse de ello.
namespace propios {

constexpr uint16_t kPuerto = 21200;
constexpr size_t kMaxModulos = 4;
constexpr size_t kMaxAviso = 512;
constexpr uint32_t kCaducidadMs = 5000;      // sin avisos, «ya no contesta»
constexpr uint32_t kOlvidoMs = 600000;       // y luego deja de salir

class Tabla {
public:
    // Devuelve false si el aviso no es de un detector o no es válido: no cambia nada.
    bool aviso(const char* datos, size_t largo, uint32_t ahora);
    // Los añade a la lista de módulos de /api/detectores.
    void escribir(JsonArray modulos, uint32_t ahora) const;

private:
    struct Modulo {
        uint8_t id = 0;                      // 0: sitio libre
        uint8_t cantones = 0;                // cuántos tiene
        uint8_t ocupados = 0;                // un bit cada uno
        uint8_t barreras = 0;                // un bit cada una
        bool simula = false;
        int8_t sentido = 0;
        uint32_t paso = 0;                   // número del último paso; 0, ninguno
        float kmh = 0;
        uint32_t visto = 0;
        uint32_t pasoVisto = 0;
    };
    Modulo modulos_[kMaxModulos];
};

} // namespace propios
