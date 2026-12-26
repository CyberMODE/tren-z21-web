#include "detectores.hpp"

namespace detectores {

namespace {

bool caducado(uint32_t ahora, uint32_t visto) {
    return static_cast<uint32_t>(ahora - visto) >= kCaducidadMs;
}

bool estadoValido(uint16_t valor) {
    switch (valor) {
        case 0x0000:
        case 0x0100:
        case 0x1000:
        case 0x1100:
        case 0x1201:
        case 0x1202:
        case 0x1203:
            return true;
        default:
            return false;
    }
}

bool anterior(const Modulo& a, const Modulo& b) {
    return a.direccion < b.direccion ||
           (a.direccion == b.direccion && a.red < b.red);
}

} // namespace

void Tabla::borrar() {
    cantidadCan_ = 0;

    for (size_t i = 0; i < kMaxCan; ++i) {
        can_[i] = Modulo{};
    }

    for (size_t i = 0; i < kModulosRBus; ++i) {
        rbus_[i] = 0;
        rbusUsado_[i] = false;
    }

    for (size_t i = 0; i < 2; ++i) {
        rbusRecibido_[i] = false;
        rbusVisto_[i] = 0;
    }
}

bool Tabla::evento(const z21::Event& evento, uint32_t ahora) {
    if (evento.type == z21::EventType::rbusData) {
        const z21::RBusData& datos = evento.rbus;
        const uint8_t grupo = datos.group;

        if (grupo > 1) {
            return false;
        }

        const size_t base = grupo * 10;

        for (size_t i = 0; i < 10; ++i) {
            const size_t indice = base + i;
            rbus_[indice] = datos.occupancy[i];

            if (rbus_[indice] != 0) {
                rbusUsado_[indice] = true;
            }
        }

        rbusRecibido_[grupo] = true;
        rbusVisto_[grupo] = ahora;
        return true;
    }

    if (evento.type != z21::EventType::canDetector) {
        return false;
    }

    const z21::CanDetector& datos = evento.can;

    // Validar antes de modificar la tabla.
    if (datos.port > 7) {
        return false;
    }

    if (datos.type == 0x01) {
        if (!estadoValido(datos.value1)) {
            return false;
        }
    } else if (datos.type < 0x11 || datos.type > 0x1F) {
        return false;
    }

    // Buscar por identificador de red.
    size_t indice = 0;
    while (indice < cantidadCan_ &&
           can_[indice].red != datos.networkId) {
        ++indice;
    }

    if (indice == cantidadCan_) {
        if (cantidadCan_ < kMaxCan) {
            ++cantidadCan_;
        } else {
            // Reutilizar el caducado de mayor antigüedad.
            uint32_t mayorEdad = 0;

            for (size_t i = 0; i < cantidadCan_; ++i) {
                const uint32_t edad =
                    static_cast<uint32_t>(ahora - can_[i].visto);

                if (edad >= kCaducidadMs && edad > mayorEdad) {
                    mayorEdad = edad;
                    indice = i;
                }
            }

            if (indice == cantidadCan_) {
                return false;
            }
        }

        can_[indice] = Modulo{};
        can_[indice].red = datos.networkId;
        can_[indice].direccion = datos.address;
    } else if (can_[indice].direccion != datos.address) {
        // La nueva dirección invalida las entradas anteriores.
        // Y su copia del R-Bus en la dirección vieja ya no es de nadie.
        const uint16_t vieja = can_[indice].direccion;

        if (vieja >= 1 && vieja <= kModulosRBus) {
            rbusUsado_[vieja - 1] = false;
        }

        can_[indice] = Modulo{};
        can_[indice].red = datos.networkId;
        can_[indice].direccion = datos.address;
    }

    Modulo& modulo = can_[indice];
    modulo.visto = ahora;

    Entrada& entrada = modulo.entradas[datos.port];

    if (datos.type == 0x01) {
        const uint16_t valor = datos.value1;

        entrada.conocida = true;
        entrada.ocupada = (valor & 0x1000u) != 0;
        entrada.tension = (valor & 0x0300u) != 0;
        entrada.sobrecarga = static_cast<uint8_t>(valor & 0x00FFu);

        if (!entrada.ocupada) {
            entrada.locos[0] = 0;
            entrada.locos[1] = 0;
        }
    } else if (datos.type == 0x11) {
        // Descartar los dos bits de sentido.
        entrada.locos[0] = datos.value1 & 0x3FFFu;
        entrada.locos[1] = datos.value2 & 0x3FFFu;
    }

    // Los tipos 0x12 a 0x1F solo refrescan visto.
    return true;
}

size_t Tabla::modulos(Modulo* destino, size_t maximo,
                      uint32_t ahora) const {
    if (destino == nullptr || maximo == 0) {
        return 0;
    }

    // Ordenar índices sin modificar la tabla.
    size_t orden[kMaxCan];

    for (size_t i = 0; i < cantidadCan_; ++i) {
        size_t j = i;

        while (j > 0 && anterior(can_[i], can_[orden[j - 1]])) {
            orden[j] = orden[j - 1];
            --j;
        }

        orden[j] = i;
    }

    size_t escritos = 0;

    for (size_t i = 0; i < cantidadCan_ && escritos < maximo; ++i) {
        Modulo& modulo = destino[escritos++];
        modulo = can_[orden[i]];
        modulo.caducado = caducado(ahora, modulo.visto);
    }

    // El R-Bus ya está ordenado por dirección.
    for (size_t i = 0; i < kModulosRBus && escritos < maximo; ++i) {
        const size_t grupo = i / 10;

        if (!rbusRecibido_[grupo] || !rbusUsado_[i]) {
            continue;
        }

        const uint16_t direccion = static_cast<uint16_t>(i + 1);

        // Un CAN vigente tiene prioridad sobre su copia.
        bool oculto = false;

        for (size_t j = 0; j < cantidadCan_; ++j) {
            if (can_[j].direccion == direccion &&
                !caducado(ahora, can_[j].visto)) {
                oculto = true;
                break;
            }
        }

        if (oculto) {
            continue;
        }

        Modulo& modulo = destino[escritos++];
        modulo = Modulo{};
        modulo.origen = Origen::rbus;
        modulo.direccion = direccion;
        modulo.visto = rbusVisto_[grupo];
        modulo.caducado = caducado(ahora, modulo.visto);

        for (size_t j = 0; j < 8; ++j) {
            Entrada& entrada = modulo.entradas[j];
            entrada.conocida = true;
            entrada.ocupada = (rbus_[i] & (1u << j)) != 0;
        }
    }

    return escritos;
}

} // namespace detectores
