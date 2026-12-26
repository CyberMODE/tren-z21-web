#include "desvios.hpp"

namespace desvios {

bool Desvios::pedir(uint16_t direccion, uint8_t salida) {
    if (direccion == 0 || direccion > kMaxDireccion || salida > 1) {
        return false;
    }

    size_t i = 0;
    while (i < enCola_ && cola_[i].direccion != direccion) {
        ++i;
    }

    if (i < enCola_) {
        // Quita la orden anterior y conserva el orden de las demás.
        for (size_t j = i + 1; j < enCola_; ++j) {
            cola_[j - 1] = cola_[j];
        }
        --enCola_;
    } else if (enCola_ == kMaxCola) {
        return false;
    }

    cola_[enCola_++] = {direccion, salida};
    return true;
}

void Desvios::vaciar() {
    // La bobina activada sigue su curso: siguiente() la suelta.
    enCola_ = 0;
}

bool Desvios::vigilar(uint16_t direccion) {
    if (direccion == 0 || direccion > kMaxDireccion) {
        return false;
    }

    for (size_t i = 0; i < filas_; ++i) {
        if (tabla_[i].direccion == direccion) {
            return true;
        }
    }

    if (filas_ == kMaxTabla) {
        return false;
    }

    tabla_[filas_++] = {direccion, kSinDatos, true, false, 0};
    return true;
}

void Desvios::aviso(uint16_t direccion, uint8_t estado) {
    for (size_t i = 0; i < filas_; ++i) {
        Fila& fila = tabla_[i];
        if (fila.direccion == direccion) {
            fila.posicion = (estado == 1 || estado == 2)
                ? static_cast<uint8_t>(estado - 1)
                : kSinDatos;
            fila.preguntar = false;
            return;
        }
    }
}

void Desvios::olvidar() {
    for (size_t i = 0; i < filas_; ++i) {
        Fila& fila = tabla_[i];
        fila.posicion = kSinDatos;
        fila.preguntar = true;
        fila.preguntado = false;
        fila.cuando = 0;
    }

    consultado_ = false;
    marcaConsulta_ = 0;
    turno_ = 0;
}

uint8_t Desvios::posicion(uint16_t direccion) const {
    for (size_t i = 0; i < filas_; ++i) {
        if (tabla_[i].direccion == direccion) {
            return tabla_[i].posicion;
        }
    }
    return kSinDatos;
}

bool Desvios::ocupada() const {
    return enCola_ != 0 || fase_ != Fase::libre;
}

size_t Desvios::pendientes() const {
    return enCola_ +
        ((fase_ == Fase::activada || fase_ == Fase::soltada) ? 1u : 0u);
}

Accion Desvios::siguiente(uint32_t ahora) {
    // Cada plazo empieza cuando se emite la acción correspondiente.
    switch (fase_) {
        case Fase::activada:
            if (ahora - marca_ < kPulsoMs) {
                return {};
            }
            fase_ = Fase::soltada;
            marca_ = ahora;
            return {Tipo::suelta, actual_.direccion, actual_.salida};

        case Fase::soltada:
            if (ahora - marca_ < kRepiteMs) {
                return {};
            }
            fase_ = Fase::pausa;
            marca_ = ahora;
            return {Tipo::suelta, actual_.direccion, actual_.salida};

        case Fase::pausa:
            if (ahora - marca_ >= kPausaMs) {
                fase_ = Fase::libre;
                if (enCola_ == 0) {
                    return {};
                }
            } else if (enCola_ != 0 &&
                       ahora - marca_ > kPausaMs - kConsultaMs) {
                // Reserva el final de la pausa para la siguiente orden.
                return {};
            }
            break;

        case Fase::libre:
            break;
    }

    // Las órdenes tienen prioridad sobre las consultas.
    if (fase_ == Fase::libre && enCola_ != 0) {
        actual_ = cola_[0];
        for (size_t i = 1; i < enCola_; ++i) {
            cola_[i - 1] = cola_[i];
        }
        --enCola_;

        fase_ = Fase::activada;
        marca_ = ahora;

        // El movimiento invalida la posición y permite consultar de nuevo.
        if (vigilar(actual_.direccion)) {
            for (size_t i = 0; i < filas_; ++i) {
                Fila& fila = tabla_[i];
                if (fila.direccion == actual_.direccion) {
                    fila.posicion = kSinDatos;
                    fila.preguntar = true;
                    fila.preguntado = false;
                    break;
                }
            }
        }

        return {Tipo::activa, actual_.direccion, actual_.salida};
    }

    if (consultado_ && ahora - marcaConsulta_ < kConsultaMs) {
        return {};
    }

    // Una vuelta como máximo, respetando el plazo de cada dirección.
    for (size_t n = 0; n < filas_; ++n) {
        const size_t i = (turno_ + n) % filas_;
        Fila& fila = tabla_[i];

        if (!fila.preguntar) {
            continue;
        }
        if (fila.preguntado && ahora - fila.cuando < kReconsultaMs) {
            continue;
        }

        fila.preguntado = true;
        fila.cuando = ahora;
        consultado_ = true;
        marcaConsulta_ = ahora;
        turno_ = (i + 1) % filas_;

        return {Tipo::consulta, fila.direccion, 0};
    }

    return {};
}

} // namespace desvios
