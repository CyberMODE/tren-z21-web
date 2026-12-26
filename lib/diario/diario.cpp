#include "diario.hpp"

#include <string.h>
#include <stdio.h>
#include <stdint.h>

namespace diario {
namespace {

constexpr uint32_t marcaDiario = 0x44494152u;

uint32_t calcularSuma(const Memoria& m) {
    const unsigned char* datos =
        reinterpret_cast<const unsigned char*>(&m);
    constexpr size_t longitud = __builtin_offsetof(Memoria, suma);

    uint32_t crc = 0xFFFFFFFFu;

    for (size_t i = 0; i < longitud; ++i) {
        crc ^= datos[i];

        for (unsigned bit = 0; bit < 8; ++bit) {
            const uint32_t mascara = 0u - (crc & 1u);
            crc = (crc >> 1) ^ (0xEDB88320u & mascara);
        }
    }

    return crc ^ 0xFFFFFFFFu;
}

void copiarTexto(char* destino, size_t capacidad, const char* origen) {
    if (capacidad == 0) {
        return;
    }

    memset(destino, 0, capacidad);

    if (origen == nullptr) {
        return;
    }

    const unsigned char* p =
        reinterpret_cast<const unsigned char*>(origen);

    size_t usados = 0;

    while (*p != 0 && usados < capacidad - 1) {
        const unsigned char c = *p;

        if (c < 0x80) {
            destino[usados++] =
                (c < 0x20 || c == 0x7F) ? ' ' : static_cast<char>(c);
            ++p;
            continue;
        }

        size_t longitud = 0;

        if (c >= 0xC2 && c <= 0xDF) {
            longitud = 2;
        } else if (c >= 0xE0 && c <= 0xEF) {
            longitud = 3;
        } else if (c >= 0xF0 && c <= 0xF4) {
            longitud = 4;
        }

        bool valido = longitud != 0;

        for (size_t i = 1; valido && i < longitud; ++i) {
            if ((p[i] & 0xC0) != 0x80) {
                valido = false;
            }
        }

        if (valido) {
            if ((c == 0xE0 && p[1] < 0xA0) ||
                (c == 0xED && p[1] >= 0xA0) ||
                (c == 0xF0 && p[1] < 0x90) ||
                (c == 0xF4 && p[1] >= 0x90)) {
                valido = false;
            }
        }

        if (!valido) {
            destino[usados++] = ' ';
            ++p;
            continue;
        }

        if (longitud > capacidad - 1 - usados) {
            break;
        }

        memcpy(destino + usados, p, longitud);
        usados += longitud;
        p += longitud;
    }

    destino[usados] = '\0';
}

bool bisiesto(unsigned anio) {
    return anio % 4 == 0 &&
           (anio % 100 != 0 || anio % 400 == 0);
}

void formatearFecha(uint32_t fecha, char (&salida)[20]) {
    if (fecha == 0) {
        memcpy(salida, "sin hora           ", sizeof salida);
        return;
    }

    uint32_t dias = fecha / 86400u;
    const unsigned resto = static_cast<unsigned>(fecha % 86400u);

    const unsigned hora = resto / 3600u;
    const unsigned minuto = (resto / 60u) % 60u;
    const unsigned segundo = resto % 60u;

    unsigned anio = 1970;

    for (;;) {
        const unsigned diasAnio = bisiesto(anio) ? 366u : 365u;

        if (dias < diasAnio) {
            break;
        }

        dias -= diasAnio;
        ++anio;
    }

    static constexpr unsigned diasMes[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    unsigned mes = 0;

    while (mes < 11) {
        const unsigned longitud =
            diasMes[mes] + (mes == 1 && bisiesto(anio) ? 1u : 0u);

        if (dias < longitud) {
            break;
        }

        dias -= longitud;
        ++mes;
    }

    const unsigned dia = static_cast<unsigned>(dias) + 1u;

    snprintf(salida, sizeof salida,
             "%04u-%02u-%02u %02u:%02u:%02u",
             anio, mes + 1u, dia, hora, minuto, segundo);
}

}  // namespace

void vaciar(Memoria& m) {
    memset(&m, 0, sizeof m);
    m.marca = marcaDiario;
    m.suma = calcularSuma(m);
}

size_t recuperar(Memoria& m) {
    if (m.marca != marcaDiario ||
        static_cast<size_t>(m.primera) >= kLineas ||
        static_cast<size_t>(m.cantidad) > kLineas ||
        m.suma != calcularSuma(m)) {
        vaciar(m);
        return 0;
    }

    return m.cantidad;
}

void meter(Memoria& m, uint32_t segundos, uint32_t fecha,
           const char* texto) {
    const size_t indice =
        (static_cast<size_t>(m.primera) + m.cantidad) % kLineas;

    if (m.cantidad == kLineas) {
        m.primera = static_cast<decltype(m.primera)>(
            (static_cast<size_t>(m.primera) + 1u) % kLineas);

        if (m.perdidas != UINT32_MAX) {
            ++m.perdidas;
        }
    } else {
        ++m.cantidad;
    }

    auto& [tiempo, instante, mensaje] = m.lineas[indice];

    tiempo = segundos;
    instante = fecha;
    copiarTexto(mensaje, sizeof mensaje, texto);

    m.suma = calcularSuma(m);
}

size_t escribir(const Memoria& m, char* salida, size_t capacidad) {
    if (salida == nullptr || capacidad == 0) {
        return 0;
    }

    salida[0] = '\0';

    if (static_cast<size_t>(m.primera) >= kLineas ||
        static_cast<size_t>(m.cantidad) > kLineas) {
        return 0;
    }

    size_t usados = 0;

    if (m.perdidas != 0) {
        const int n = snprintf(
            salida, capacidad,
            m.perdidas == 1
                ? "(%lu aviso perdido)\n"
                : "(%lu avisos perdidos)\n",
            static_cast<unsigned long>(m.perdidas));

        if (n < 0 || static_cast<size_t>(n) >= capacidad) {
            salida[0] = '\0';
            return 0;
        }

        usados = static_cast<size_t>(n);
    }

    for (size_t i = 0; i < m.cantidad; ++i) {
        const size_t indice =
            (static_cast<size_t>(m.primera) + i) % kLineas;

        const auto& [segundos, fecha, texto] = m.lineas[indice];

        char fechaTexto[20];
        formatearFecha(fecha, fechaTexto);

        const size_t disponible = capacidad - usados;

        const int n = snprintf(
            salida + usados, disponible,
            "%s  +%lu s  %.*s\n",
            fechaTexto,
            static_cast<unsigned long>(segundos),
            static_cast<int>(sizeof texto - 1),
            texto);

        if (n < 0 || static_cast<size_t>(n) >= disponible) {
            salida[0] = '\0';
            return 0;
        }

        usados += static_cast<size_t>(n);
    }

    return usados;
}

}  // namespace diario
