#pragma once
// La demo conduce como un mando más de la web: con su latido, su hombre muerto y
// sus órdenes numeradas. Aquí se une el guion (demo.hpp) con los mandos. Si algo no
// va como debe, para sus trenes y termina; nunca vuelve a empezar sola.

#include <demo.hpp>
#include <mandos.hpp>

namespace demo {

class Conductor {
public:
    // No puede coincidir en la práctica con el de una página, que es al azar.
    static constexpr uint32_t kCliente = 0xDE305EA1;
    static constexpr uint32_t kLatidoMs = 500;
    static constexpr uint32_t kPrepararMs = 5000;

    // Todo tiene que estar parado y la vía encendida: lo comprueba quien llama.
    bool empezar(const Plan& plan, uint32_t ahora, uint32_t semilla) {
        if (activa() || !Demo::valido(plan)) {
            return false;
        }

        plan_ = plan;
        semilla_ = semilla;
        desde_ = ahora;
        latido_ = ahora - kLatidoMs;
        preparando_ = true;
        fin_ = Fin::ninguno;
        return true;
    }

    bool activa() const { return preparando_ || guion_.activa(); }
    bool preparando() const { return preparando_; }
    const Demo& guion() const { return guion_; }
    const Plan& plan() const { return plan_; }
    Fin fin() const {
        return activa() ? Fin::ninguno : fin_ != Fin::ninguno ? fin_ : guion_.fin();
    }
    void pagina(uint32_t ahora) { guion_.pagina(ahora); }

    void acabar(uint32_t ahora) {
        if (preparando_) {
            preparando_ = false;
            fin_ = Fin::pedido;
        } else {
            guion_.acabar(Fin::pedido, ahora);
        }
    }

    // Se deja en el acto y se paran sus trenes.
    void cortar(mandos::Mandos& m, Fin motivo, uint32_t ahora) {
        if (!activa()) {
            return;
        }

        for (size_t i = 0; i < plan_.cantidad; ++i) {
            const Tren& t = plan_.trenes[i];

            if (guion_.lleva(t.loco)) {
                m.conducir(kCliente, ++numero_, t.loco, 0, t.adelante, ahora);
            }
        }

        preparando_ = false;
        guion_.cancelar(motivo);
        fin_ = motivo;
    }

    // Alguien ha mandado esa locomotora desde una página: manda la persona.
    void manual(uint16_t loco, uint32_t ahora) {
        if (preparando_) {
            for (size_t i = 0; i < plan_.cantidad; ++i) {
                if (plan_.trenes[i].loco == loco) {
                    preparando_ = false;
                    fin_ = Fin::pedido;
                    return;
                }
            }
        } else if (guion_.lleva(loco)) {
            guion_.soltar(loco, ahora);
        }
    }

    // «libre»: la central responde, la vía está encendida y no se leen CV.
    void avanzar(mandos::Mandos& m, bool responde, bool libre, uint32_t ahora) {
        if (!activa()) {
            return;
        }

        if (!responde || !libre || m.detenida()) {
            cortar(m, responde ? Fin::stop : Fin::central, ahora);
            return;
        }

        if (static_cast<uint32_t>(ahora - latido_) >= kLatidoMs) {
            uint16_t locos[kMaxTrenes];
            size_t n = 0;

            for (size_t i = 0; i < plan_.cantidad; ++i) {
                if (preparando_ || guion_.lleva(plan_.trenes[i].loco)) {
                    locos[n++] = plan_.trenes[i].loco;
                }
            }

            latido_ = ahora;

            if (m.latido(kCliente, locos, n, ahora) != mandos::Resultado::ok) {
                cortar(m, Fin::rechazo, ahora);
                return;
            }
        }

        if (preparando_) {
            preparar(m, ahora);
            return;
        }

        // Otro mando (el de la Z21, otra página) ha cambiado la marcha: se le deja.
        for (size_t i = 0; i < plan_.cantidad; ++i) {
            Vista v{};
            mandos::Vista real{};

            if (guion_.vista(i, v) && guion_.lleva(v.loco) && v.velocidad > 0 &&
                m.vista(v.loco, real) && real.duenno != kCliente) {
                guion_.soltar(v.loco, ahora);
            }
        }

        Orden o{};

        for (unsigned k = 0; k < 16 && guion_.siguiente(ahora, o); ++k) {
            const mandos::Resultado r =
                o.esFuncion
                    ? m.funcion(kCliente, o.loco, o.funcion, o.encendida, ahora)
                    : m.conducir(kCliente, ++numero_, o.loco, o.velocidad,
                                 o.adelante, ahora);

            if (r != mandos::Resultado::ok) {
                cortar(m, Fin::rechazo, ahora);
                return;
            }
        }
    }

private:
    Demo guion_{};
    Plan plan_{};
    uint32_t semilla_ = 0;
    uint32_t desde_ = 0;
    uint32_t latido_ = 0;
    uint32_t numero_ = 0;   // no se reinicia: las órdenes viejas no valen
    bool preparando_ = false;
    Fin fin_ = Fin::ninguno;

    // Hasta que la central no conteste por todas, y paradas, no empieza nada.
    void preparar(mandos::Mandos& m, uint32_t ahora) {
        bool listas = true;

        for (size_t i = 0; i < plan_.cantidad; ++i) {
            mandos::Vista v{};

            if (!m.vista(plan_.trenes[i].loco, v) || !v.conocida) {
                listas = false;
            } else if (v.velocidad != 0) {
                preparando_ = false;
                fin_ = Fin::rechazo;
                return;
            }
        }

        if (listas) {
            preparando_ = false;
            guion_.empezar(plan_, ahora, semilla_);
        } else if (static_cast<uint32_t>(ahora - desde_) > kPrepararMs) {
            preparando_ = false;
            fin_ = Fin::rechazo;
        }
    }
};

} // namespace demo
