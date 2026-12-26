#include "mandos.hpp"

namespace mandos {

namespace {

constexpr uint32_t kSeparacion = 10;
constexpr uint32_t kRepeticionParada = 100;
constexpr uint32_t kRepeticion = 200;
constexpr uint32_t kConsultaInicial = 1000;
constexpr uint32_t kConsultaNormal = 5000;
constexpr uint32_t kCaducidad = 10000;
constexpr uint32_t kAsentar = 500;

constexpr uint8_t kIntentosParada = 20;
constexpr uint8_t kIntentosMarcha = 3;
constexpr uint8_t kIntentosCero = 20;
constexpr uint8_t kIntentosFuncion = 3;
constexpr uint8_t kIntentosEncendido = 5;

constexpr uint8_t kBitParada = 0x01;
constexpr uint8_t kBitCorte = 0x02;
constexpr uint8_t kBitCorto = 0x04;
constexpr uint8_t kBitProgramacion = 0x20;
constexpr uint8_t kBitsDetencion =
    kBitParada | kBitCorte | kBitCorto | kBitProgramacion;

constexpr size_t kFunciones = 29;

} // namespace

void Mandos::Envio::iniciar() {
    pendiente = true;
    intentos = 0;
    ultimo = 0;
}

bool Mandos::Envio::toca(uint32_t ahora, uint32_t intervalo) const {
    return pendiente &&
           (intentos == 0 || Mandos::transcurrido(ahora, ultimo, intervalo));
}

void Mandos::Envio::enviado(uint32_t ahora) {
    ++intentos;
    ultimo = ahora;
}

bool Mandos::transcurrido(uint32_t ahora, uint32_t antes,
                         uint32_t intervalo) {
    return static_cast<uint32_t>(ahora - antes) >= intervalo;
}

bool Mandos::valida(uint16_t loco) {
    return loco >= 1 && loco <= 9999;
}

Mandos::Locomotora* Mandos::buscar(uint16_t loco) {
    if (loco == 0) {
        return nullptr;
    }

    for (auto& l : locos_) {
        if (l.datos.loco == loco) {
            return &l;
        }
    }

    return nullptr;
}

const Mandos::Locomotora* Mandos::buscar(uint16_t loco) const {
    if (loco == 0) {
        return nullptr;
    }

    for (const auto& l : locos_) {
        if (l.datos.loco == loco) {
            return &l;
        }
    }

    return nullptr;
}

Mandos::Secuencia* Mandos::secuencia(Locomotora& l, uint32_t cliente) {
    Secuencia* vacia = nullptr;

    for (auto& s : l.secuencias) {
        if (s.cliente == cliente) {
            return &s;
        }

        if (s.cliente == 0 && vacia == nullptr) {
            vacia = &s;
        }
    }

    return vacia;
}

bool Mandos::tieneFunciones(const Locomotora& l) {
    for (const auto& f : l.funciones) {
        if (f.pendiente) {
            return true;
        }
    }

    return false;
}

bool Mandos::libre(const Locomotora& l, uint32_t ahora) {
    return l.datos.loco != 0 &&
           transcurrido(ahora, l.nombrada, kCaducidad) &&
           l.datos.conocida &&
           l.datos.velocidad == 0 &&
           l.datos.duenno == 0 &&
           !l.marcha.pendiente &&
           !l.dudosa &&
           !l.ceroPrevio &&
           !tieneFunciones(l);
}

void Mandos::cancelarFunciones(Locomotora& l) {
    for (auto& f : l.funciones) {
        f = Envio{};
    }

    l.valores = 0;
}

void Mandos::ordenarCero(Locomotora& l) {
    // Conservamos el sentido mandado si todavía podía estar en tránsito.
    if (!l.marcha.pendiente) {
        l.sentido = l.datos.adelante;
    }

    l.objetivo = 0;
    l.datos.duenno = 0;
    l.datos.sinConfirmar = false;
    l.marcha.iniciar();
}

void Mandos::aceptarCentral(Locomotora& l) {
    l.objetivo = l.datos.velocidad;
    l.sentido = l.datos.adelante;
    l.marcha = Envio{};
}

void Mandos::pararTodas(bool reiniciar) {
    detenida_ = true;

    for (auto& l : locos_) {
        if (l.datos.loco == 0) {
            continue;
        }

        cancelarFunciones(l);
        l.datos.duenno = 0;

        if (reiniciar || l.objetivo != 0 || (l.dudosa && l.ordenada != 0) ||
            (!l.marcha.pendiente && l.datos.velocidad != 0)) {
            ordenarCero(l);
        }

        l.objetivo = 0;
    }
}

void Mandos::centralDisponible(bool disponible, uint32_t ahora) {
    (void)ahora;

    if (disponible_ == disponible) {
        return;
    }

    disponible_ = disponible;

    if (!disponible) {
        encendido_ = Envio{};

        for (auto& l : locos_) {
            if (l.datos.loco == 0) {
                continue;
            }

            const bool conducida =
                l.datos.duenno != 0 &&
                (l.objetivo != 0 || l.datos.velocidad != 0 || l.dudosa);

            const bool ceroPendiente =
                (l.marcha.pendiente || l.dudosa) && l.objetivo == 0;

            l.datos.conocida = false;
            l.datos.duenno = 0;
            l.consultada = false;
            l.ceroPrevio = false;
            cancelarFunciones(l);

            if (conducida || ceroPendiente) {
                ordenarCero(l);
            } else {
                l.objetivo = 0;
                l.marcha = Envio{};
            }
        }

        return;
    }

    if (parada_.pendiente) {
        parada_.iniciar();
    }

    if (corte_.pendiente) {
        corte_.iniciar();
    }

    for (auto& l : locos_) {
        if (l.datos.loco == 0) {
            continue;
        }

        l.consultada = false;

        if (l.marcha.pendiente && l.objetivo == 0) {
            l.marcha.iniciar();
        }
    }
}

void Mandos::actualizarEstado(uint8_t estado, bool explicito) {
    if ((estado & kBitParada) != 0) {
        parada_ = Envio{};
    }

    if ((estado & kBitCorte) != 0) {
        corte_ = Envio{};
    }

    if ((estado & kBitsDetencion) != 0) {
        const bool nuevaParada = !detenida_;

        pararTodas(nuevaParada);

        // Una notificación de avería invalida la puesta en marcha.
        if ((estado & (kBitCorto | kBitProgramacion)) != 0) {
            encendido_ = Envio{};

            for (auto& l : locos_) {
                l.ceroPrevio = false;
            }
        }

        return;
    }

    if (encendido_.pendiente) {
        // Un estado previo al primer envío no puede confirmarlo.
        if (encendido_.intentos == 0) {
            return;
        }

        encendido_ = Envio{};
        detenida_ = false;
        return;
    }

    // Un estado limpio retrasado no revoca una parada pendiente.
    if (parada_.pendiente || corte_.pendiente) {
        return;
    }

    if (explicito || detenida_) {
        detenida_ = false;
    }
}

void Mandos::actualizarLoco(const z21::LocoInfo& info, uint32_t ahora) {
    Locomotora* const p = buscar(info.address);

    if (p == nullptr) {
        return;
    }

    Locomotora& l = *p;
    const uint8_t velocidad = info.emergencyStop ? 0 : info.step;

    const bool cambio =
        velocidad != l.objetivo || info.forward != l.sentido;

    l.datos.conocida = true;
    l.datos.velocidad = velocidad;
    l.datos.adelante = info.forward;
    l.datos.funciones = info.functions;

    if (l.marcha.pendiente) {
        // Un datagrama anterior al primer envío no lo confirma.
        if (l.marcha.intentos != 0 && !cambio) {
            aceptarCentral(l);
        }
    } else if (l.dudosa) {
        const bool asentada = transcurrido(ahora, l.ultimaMarcha, kAsentar);
        aceptarCentral(l);

        if (asentada) {
            l.dudosa = false;

            if (velocidad == 0) {
                l.datos.duenno = 0;
            } else if (l.ordenada == 0) {
                // Se le mandó parar y sigue andando: otra vez.
                ordenarCero(l);
            }
        }
    } else {
        if (cambio || velocidad == 0) {
            l.datos.duenno = 0;
        }

        aceptarCentral(l);
    }

    for (size_t i = 0; i < kFunciones; ++i) {
        Envio& f = l.funciones[i];
        const uint32_t bit = uint32_t{1} << i;

        if (f.pendiente && f.intentos != 0 &&
            ((info.functions ^ l.valores) & bit) == 0) {
            f = Envio{};
        }
    }
}

void Mandos::evento(const z21::Event& e, uint32_t ahora) {
    switch (e.type) {
    case z21::EventType::stopped:
        actualizarEstado(kBitParada, false);
        break;

    case z21::EventType::trackPowerOff:
        actualizarEstado(kBitCorte, false);
        break;

    case z21::EventType::shortCircuit:
        actualizarEstado(kBitCorto, false);
        break;

    case z21::EventType::programmingMode:
        actualizarEstado(kBitProgramacion, false);
        break;

    case z21::EventType::trackPowerOn:
        actualizarEstado(0, true);
        break;

    case z21::EventType::status:
        actualizarEstado(e.status, false);
        break;

    case z21::EventType::systemState:
        actualizarEstado(e.system.centralState, false);
        break;

    case z21::EventType::locoInfo:
        if (disponible_) {
            actualizarLoco(e.loco, ahora);
        }
        break;

    default:
        break;
    }
}

Resultado Mandos::latido(uint32_t cliente, const uint16_t* locos,
                         size_t cantidad, uint32_t ahora) {
    if (cliente == 0 || cantidad > kMaxLocos ||
        (cantidad != 0 && locos == nullptr)) {
        return Resultado::noValido;
    }

    for (size_t i = 0; i < cantidad; ++i) {
        if (!valida(locos[i])) {
            return Resultado::noValido;
        }
    }

    // Primero se renuevan todas las plazas existentes de la lista.
    for (size_t i = 0; i < cantidad; ++i) {
        Locomotora* const l = buscar(locos[i]);

        if (l != nullptr) {
            l->nombrada = ahora;

            if (l->datos.duenno == cliente) {
                l->renovada = ahora;
            }
        }
    }

    for (auto& l : locos_) {
        if (libre(l, ahora)) {
            l = Locomotora{};
        }
    }

    Resultado resultado = Resultado::ok;

    for (size_t i = 0; i < cantidad; ++i) {
        if (buscar(locos[i]) != nullptr) {
            continue;
        }

        Locomotora* plaza = nullptr;

        for (auto& l : locos_) {
            if (l.datos.loco == 0) {
                plaza = &l;
                break;
            }
        }

        if (plaza == nullptr) {
            resultado = Resultado::sinHueco;
            continue;
        }

        *plaza = Locomotora{};
        plaza->datos.loco = locos[i];
        plaza->nombrada = ahora;

        if (encendido_.pendiente && encendido_.intentos == 0) {
            ordenarCero(*plaza);
            plaza->ceroPrevio = true;
        }
    }

    return resultado;
}

Resultado Mandos::conducir(uint32_t cliente, uint32_t n, uint16_t loco,
                           uint8_t velocidad, bool adelante,
                           uint32_t ahora) {
    if (cliente == 0 || !valida(loco) || velocidad > 126) {
        return Resultado::noValido;
    }

    if (!disponible_) {
        return Resultado::sinCentral;
    }

    Locomotora* const l = buscar(loco);
    Secuencia* const s = l == nullptr ? nullptr : secuencia(*l, cliente);

    if (s != nullptr && s->cliente != 0 && n <= s->numero) {
        return Resultado::ordenVieja;
    }

    // También se consumen las órdenes rechazadas para impedir que una
    // copia retrasada se convierta en una orden válida al reanudar.
    if (s != nullptr) {
        s->cliente = cliente;
        s->numero = n;
    }

    if (detenida_ && velocidad != 0) {
        return Resultado::detenida;
    }

    if (l == nullptr || !l->datos.conocida) {
        return Resultado::desconocida;
    }

    if ((l->datos.velocidad != 0 && adelante != l->datos.adelante) ||
        (l->objetivo != 0 && adelante != l->sentido)) {
        if (velocidad != 0) {
            return Resultado::parePrimero;
        }

        // Una orden de parar no se rechaza nunca: se para con el sentido que
        // lleva la locomotora, aunque la página tuviera otro.
        adelante = l->objetivo != 0 ? l->sentido : l->datos.adelante;
    }

    if (s == nullptr) {
        return Resultado::sinHueco;
    }

    l->nombrada = ahora;
    l->renovada = ahora;
    l->objetivo = velocidad;
    l->sentido = adelante;
    l->datos.duenno = velocidad == 0 ? 0 : cliente;
    l->datos.sinConfirmar = false;
    l->marcha.iniciar();

    return Resultado::ok;
}

Resultado Mandos::funcion(uint32_t cliente, uint16_t loco,
                          uint8_t numero, bool encendida,
                          uint32_t ahora) {
    if (cliente == 0 || !valida(loco) || numero > 28) {
        return Resultado::noValido;
    }

    if (!disponible_) {
        return Resultado::sinCentral;
    }

    if (detenida_) {
        return Resultado::detenida;
    }

    Locomotora* const l = buscar(loco);

    if (l == nullptr || !l->datos.conocida) {
        return Resultado::desconocida;
    }

    const uint32_t bit = uint32_t{1} << numero;

    if (encendida) {
        l->valores |= bit;
    } else {
        l->valores &= ~bit;
    }

    l->nombrada = ahora;
    l->funciones[numero].iniciar();

    return Resultado::ok;
}

void Mandos::stop(uint32_t ahora) {
    (void)ahora;

    encendido_ = Envio{};
    parada_.iniciar();
    pararTodas(true);

    for (auto& l : locos_) {
        l.ceroPrevio = false;
    }
}

Resultado Mandos::reanudar(uint32_t ahora) {
    (void)ahora;

    if (!disponible_) {
        return Resultado::sinCentral;
    }

    // Solo una petición expresa de reanudación sustituye las paradas.
    parada_ = Envio{};
    corte_ = Envio{};
    encendido_.iniciar();
    pararTodas(true);

    for (auto& l : locos_) {
        if (l.datos.loco != 0) {
            l.ceroPrevio = true;
        }
    }

    return Resultado::ok;
}

Resultado Mandos::corriente(bool encendida, uint32_t ahora) {
    if (encendida) {
        return reanudar(ahora);
    }

    encendido_ = Envio{};
    corte_.iniciar();
    pararTodas(true);

    for (auto& l : locos_) {
        l.ceroPrevio = false;
    }

    return Resultado::ok;
}

void Mandos::mantenimiento(uint32_t ahora) {
    for (auto& l : locos_) {
        if (l.datos.loco == 0) {
            continue;
        }

        if (l.datos.duenno != 0 &&
            transcurrido(ahora, l.renovada, kHombreMuertoMs)) {
            ordenarCero(l);
        }

        if (l.marcha.pendiente) {
            const uint8_t limite =
                l.objetivo == 0 ? kIntentosCero : kIntentosMarcha;

            if (l.marcha.intentos >= limite &&
                l.marcha.toca(ahora, kRepeticion)) {
                l.datos.sinConfirmar = true;

                // El dueño no se suelta: la orden pudo llegar y perderse solo
                // la respuesta. Queda en duda hasta que la central lo aclare.
                aceptarCentral(l);
            }
        }

        for (auto& f : l.funciones) {
            if (f.intentos >= kIntentosFuncion &&
                f.toca(ahora, kRepeticion)) {
                f = Envio{};
            }
        }

        if (libre(l, ahora)) {
            l = Locomotora{};
        }
    }

    // Las paradas agotadas conservan su condición de no confirmadas.
    // Así se reinician al recuperar la comunicación.
    if (encendido_.intentos >= kIntentosEncendido &&
        encendido_.toca(ahora, kRepeticion)) {
        encendido_ = Envio{};
    }
}

bool Mandos::registrar(uint32_t ahora) {
    enviado_ = true;
    ultimoPaquete_ = ahora;
    return true;
}

bool Mandos::emitirMarcha(bool cero, uint32_t ahora,
                          z21::Packet& paquete) {
    size_t& turno = cero ? turnoCero_ : turnoMarcha_;

    // Los ceros previos a la puesta en marcha tienen preferencia
    // sobre las repeticiones de ceros ya transmitidos.
    const size_t pasadas = cero ? 2 : 1;

    for (size_t pasada = 0; pasada < pasadas; ++pasada) {
        for (size_t i = 0; i < kMaxLocos; ++i) {
            const size_t indice = (turno + i) % kMaxLocos;
            Locomotora& l = locos_[indice];

            if (l.datos.loco == 0 || !l.marcha.pendiente ||
                (l.objetivo == 0) != cero) {
                continue;
            }

            if (cero && (pasada == 0) != l.ceroPrevio) {
                continue;
            }

            if (!l.marcha.toca(ahora, kRepeticion)) {
                continue;
            }

            paquete = z21::setLocoDrive(
                l.datos.loco, z21::SpeedSteps::k128,
                l.objetivo, l.sentido);

            l.marcha.enviado(ahora);
            l.ceroPrevio = false;
            l.dudosa = true;
            l.ordenada = l.objetivo;
            l.ultimaMarcha = ahora;
            turno = (indice + 1) % kMaxLocos;

            return registrar(ahora);
        }
    }

    return false;
}

bool Mandos::emitirFuncion(uint32_t ahora, z21::Packet& paquete) {
    constexpr size_t total = kMaxLocos * kFunciones;

    for (size_t i = 0; i < total; ++i) {
        const size_t indice = (turnoFuncion_ + i) % total;
        Locomotora& l = locos_[indice / kFunciones];
        const size_t numero = indice % kFunciones;
        Envio& f = l.funciones[numero];

        if (l.datos.loco == 0 || !f.toca(ahora, kRepeticion)) {
            continue;
        }

        const bool encendida =
            (l.valores & (uint32_t{1} << numero)) != 0;

        paquete = z21::setLocoFunction(
            l.datos.loco, static_cast<uint8_t>(numero),
            encendida ? z21::FunctionAction::on
                      : z21::FunctionAction::off);

        f.enviado(ahora);
        turnoFuncion_ = (indice + 1) % total;

        return registrar(ahora);
    }

    return false;
}

bool Mandos::emitirConsulta(uint32_t ahora, z21::Packet& paquete) {
    for (size_t i = 0; i < kMaxLocos; ++i) {
        const size_t indice = (turnoConsulta_ + i) % kMaxLocos;
        Locomotora& l = locos_[indice];

        if (l.datos.loco == 0) {
            continue;
        }

        const uint32_t intervalo =
            l.dudosa ? kAsentar
                     : l.datos.conocida ? kConsultaNormal : kConsultaInicial;

        if (l.consultada &&
            !transcurrido(ahora, l.consulta, intervalo)) {
            continue;
        }

        paquete = z21::getLocoInfo(l.datos.loco);
        l.consulta = ahora;
        l.consultada = true;
        turnoConsulta_ = (indice + 1) % kMaxLocos;

        return registrar(ahora);
    }

    return false;
}

bool Mandos::siguiente(uint32_t ahora, z21::Packet& paquete) {
    mantenimiento(ahora);

    // Ambas órdenes de seguridad son independientes y no esperan
    // ni la disponibilidad de la central ni la separación ordinaria.
    if (corte_.intentos < kIntentosParada &&
        corte_.toca(ahora, kRepeticionParada)) {
        paquete = z21::trackPowerOff();
        corte_.enviado(ahora);
        return registrar(ahora);
    }

    if (parada_.intentos < kIntentosParada &&
        parada_.toca(ahora, kRepeticionParada)) {
        paquete = z21::emergencyStopAll();
        parada_.enviado(ahora);
        return registrar(ahora);
    }

    if (!disponible_ ||
        (enviado_ && !transcurrido(ahora, ultimoPaquete_, kSeparacion))) {
        return false;
    }

    if (emitirMarcha(true, ahora, paquete)) {
        return true;
    }

    if (encendido_.pendiente) {
        for (const auto& l : locos_) {
            if (l.ceroPrevio) {
                return false;
            }
        }

        if (encendido_.intentos < kIntentosEncendido &&
            encendido_.toca(ahora, kRepeticion)) {
            paquete = z21::trackPowerOn();
            encendido_.enviado(ahora);
            return registrar(ahora);
        }
    }

    if (!detenida_) {
        if (emitirMarcha(false, ahora, paquete)) {
            return true;
        }

        if (emitirFuncion(ahora, paquete)) {
            return true;
        }
    }

    return emitirConsulta(ahora, paquete);
}

bool Mandos::enMarcha() const {
    for (const auto& l : locos_) {
        if (l.datos.loco != 0 &&
            (l.objetivo != 0 || l.datos.velocidad != 0 || l.dudosa)) {
            return true;
        }
    }

    return false;
}

bool Mandos::detenida() const {
    return detenida_;
}

bool Mandos::vista(uint16_t loco, Vista& salida) const {
    const Locomotora* const l = buscar(loco);

    if (l == nullptr) {
        return false;
    }

    salida = l->datos;
    return true;
}

} // namespace mandos
