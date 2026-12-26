// demo.cpp
#include "demo.hpp"

namespace demo {

namespace {

constexpr uint32_t kAvisoMs = 3000;
constexpr uint32_t kBocinaMs = 800;
constexpr uint32_t kAceleraMs = 8000;
constexpr uint32_t kFrenaMs = 6000;
constexpr uint32_t kIntervaloMs = 400;
constexpr uint32_t kEscalonMs = 2000;
constexpr uint32_t kSemillaInicial = 0x9E3779B9u;

bool funcionValida(int8_t funcion) {
  return funcion >= -1 && funcion <= 28;
}

// La resta sin signo conserva el tiempo transcurrido al desbordar.
uint32_t transcurrido(uint32_t ahora, uint32_t inicio) {
  return ahora - inicio;
}

} // namespace

bool Demo::valido(const Plan& p) {
  if (p.cantidad == 0 || p.cantidad > kMaxTrenes) {
    return false;
  }

  if (p.marchaS < 10 || p.marchaS > 600 ||
      p.paradaS < 3 || p.paradaS > 600 ||
      p.duracionS < 60 || p.duracionS > 7200) {
    return false;
  }

  for (size_t i = 0; i < p.cantidad; ++i) {
    const Tren& t = p.trenes[i];

    if (t.loco < 1 || t.loco > 9999 ||
        t.velocidad < 1 || t.velocidad > 126 ||
        !funcionValida(t.luces) ||
        !funcionValida(t.motor) ||
        !funcionValida(t.bocina)) {
      return false;
    }

    for (size_t j = 0; j < i; ++j) {
      if (p.trenes[j].loco == t.loco) {
        return false;
      }
    }
  }

  return true;
}

uint32_t Demo::aleatorio() {
  // Xorshift32 con estado distinto de cero.
  uint32_t x = semilla_;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  semilla_ = x;
  return x;
}

uint32_t Demo::variar(uint16_t segundos) {
  const uint32_t base = static_cast<uint32_t>(segundos) * 1000u;
  const uint32_t margen = base / 5u;

  return base - margen + aleatorio() % (2u * margen + 1u);
}

bool Demo::conTurnos() const {
  return plan_.porTurnos && plan_.cantidad > 1;
}

bool Demo::empezar(const Plan& p, uint32_t ahora,
                   uint32_t semilla) {
  if (activa_ || !valido(p)) {
    return false;
  }

  plan_ = p;
  activa_ = true;
  acabando_ = false;
  fin_ = Fin::ninguno;
  motivo_ = Fin::ninguno;

  inicio_ = ahora;
  ultimaPagina_ = ahora;
  semilla_ = semilla != 0 ? semilla : kSemillaInicial;

  turno_ = 0;
  turnoPendiente_ = false;
  inicioEsperaTurno_ = ahora;
  esperaTurnoMs_ = 0;

  for (size_t i = 0; i < kMaxTrenes; ++i) {
    estados_[i] = Estado{};
  }

  for (size_t i = 0; i < plan_.cantidad; ++i) {
    Estado& e = estados_[i];
    const Tren& t = plan_.trenes[i];

    e.fase = Fase::espera;
    e.inicioFase = ahora;
    e.duracionFase = static_cast<uint32_t>(i) * kEscalonMs;

    e.lucesEnviadas = t.luces < 0;
    e.motorEnviado = t.motor < 0;

    if (i == 0) {
      iniciarAviso(i, ahora);
    }
  }

  return true;
}

void Demo::iniciarAviso(size_t i, uint32_t ahora) {
  Estado& e = estados_[i];

  e.fase = Fase::aviso;
  e.inicioFase = ahora;
  e.duracionFase = kAvisoMs;
  e.toqueIniciado = false;
  e.ceroPendiente = false;
}

void Demo::iniciarMarcha(size_t i, uint32_t ahora) {
  Estado& e = estados_[i];

  e.fase = Fase::marcha;
  e.inicioFase = ahora;
  e.duracionFase = variar(plan_.marchaS);
  e.toqueIniciado = false;
}

void Demo::iniciarFreno(size_t i, uint32_t ahora) {
  Estado& e = estados_[i];
  const uint32_t maxima = plan_.trenes[i].velocidad;

  e.fase = Fase::frena;
  e.inicioFase = ahora;
  e.velocidadFreno = e.velocidad;

  // Conserva la pendiente del freno completo desde la velocidad actual.
  e.duracionFase =
      (static_cast<uint32_t>(e.velocidadFreno) * kFrenaMs
       + maxima - 1u) / maxima;

  // Incluso si todavía no arrancó, el freno termina con una orden de cero.
  e.ceroPendiente = true;
}

void Demo::programarTurno(size_t anterior, uint32_t ahora,
                          uint32_t demora) {
  turnoPendiente_ = false;

  if (!conTurnos() || acabando_) {
    return;
  }

  for (size_t paso = 1; paso <= plan_.cantidad; ++paso) {
    const size_t i = (anterior + paso) % plan_.cantidad;

    if (estados_[i].fase != Fase::fuera) {
      turno_ = i;
      inicioEsperaTurno_ = ahora;
      esperaTurnoMs_ = demora;
      turnoPendiente_ = true;
      return;
    }
  }
}

void Demo::actualizarTurno(uint32_t ahora) {
  if (!conTurnos() || acabando_ || !turnoPendiente_) {
    return;
  }

  if (transcurrido(ahora, inicioEsperaTurno_) < esperaTurnoMs_) {
    return;
  }

  for (size_t i = 0; i < plan_.cantidad; ++i) {
    if (estados_[i].fase == Fase::parado) {
      estados_[i].fase = Fase::espera;
      estados_[i].inicioFase = ahora;
    }
  }

  turnoPendiente_ = false;

  if (estados_[turno_].fase != Fase::fuera) {
    iniciarAviso(turno_, ahora);
  }
}

void Demo::detener(size_t i, uint32_t ahora) {
  Estado& e = estados_[i];

  e.fase = Fase::parado;
  e.inicioFase = ahora;
  e.ceroPendiente = false;
  e.velocidadFreno = 0;

  if (acabando_) {
    e.duracionFase = 0;

    if (!e.motorEncendido && !e.bocinaEncendida) {
      e.fase = Fase::fuera;
    }
    return;
  }

  e.duracionFase = variar(plan_.paradaS);

  if (conTurnos()) {
    programarTurno(i, ahora, e.duracionFase);
  }
}

void Demo::acabar(Fin motivo, uint32_t ahora) {
  if (!activa_ || acabando_) {
    return;
  }

  acabando_ = true;
  motivo_ = motivo;
  turnoPendiente_ = false;

  for (size_t i = 0; i < plan_.cantidad; ++i) {
    Estado& e = estados_[i];

    switch (e.fase) {
      case Fase::acelera:
      case Fase::marcha:
        iniciarFreno(i, ahora);
        break;

      case Fase::frena:
        // El freno que ya estaba en curso conserva su pendiente y origen.
        break;

      case Fase::espera:
      case Fase::aviso:
      case Fase::parado:
        detener(i, ahora);
        break;

      case Fase::fuera:
        break;
    }
  }

  comprobarFin();
}

void Demo::cancelar(Fin motivo) {
  if (!activa_) {
    return;
  }

  for (size_t i = 0; i < plan_.cantidad; ++i) {
    Estado& e = estados_[i];

    // Se conserva la última velocidad realmente entregada.
    e.fase = Fase::fuera;
    e.ceroPendiente = false;
    e.bocinaEncendida = false;
    e.motorEncendido = false;
  }

  activa_ = false;
  acabando_ = false;
  turnoPendiente_ = false;
  motivo_ = motivo;
  fin_ = motivo;
}

void Demo::soltar(uint16_t loco, uint32_t ahora) {
  if (!activa_) {
    return;
  }

  for (size_t i = 0; i < plan_.cantidad; ++i) {
    Estado& e = estados_[i];

    if (plan_.trenes[i].loco != loco || e.fase == Fase::fuera) {
      continue;
    }

    const bool eraTurno = conTurnos() && turno_ == i;

    e.fase = Fase::fuera;
    e.ceroPendiente = false;
    e.bocinaEncendida = false;
    e.motorEncendido = false;

    bool quedaAlguno = false;

    for (size_t j = 0; j < plan_.cantidad; ++j) {
      if (estados_[j].fase != Fase::fuera) {
        quedaAlguno = true;
        break;
      }
    }

    if (!quedaAlguno) {
      cancelar(Fin::pedido);
      return;
    }

    if (eraTurno && !acabando_) {
      programarTurno(i, ahora,
                     static_cast<uint32_t>(plan_.paradaS) * 1000u);
    }

    return;
  }
}

void Demo::pagina(uint32_t ahora) {
  if (!activa_ || acabando_) {
    return;
  }

  // Una llamada tardía no recupera una página que ya caducó.
  if (!plan_.sinPagina &&
      transcurrido(ahora, ultimaPagina_) > kPaginaMs) {
    acabar(Fin::pagina, ahora);
    return;
  }

  ultimaPagina_ = ahora;
}

void Demo::comprobarFin() {
  if (!activa_ || !acabando_) {
    return;
  }

  for (size_t i = 0; i < plan_.cantidad; ++i) {
    if (estados_[i].fase != Fase::fuera) {
      return;
    }
  }

  activa_ = false;
  acabando_ = false;
  turnoPendiente_ = false;
  fin_ = motivo_;
}

void Demo::actualizar(size_t i, uint32_t ahora) {
  Estado& e = estados_[i];

  if (e.fase == Fase::fuera) {
    return;
  }

  if (acabando_) {
    if (e.fase != Fase::frena &&
        e.velocidad == 0 &&
        !e.bocinaEncendida &&
        !e.motorEncendido) {
      e.fase = Fase::fuera;
    }
    return;
  }

  const uint32_t tiempo = transcurrido(ahora, e.inicioFase);

  switch (e.fase) {
    case Fase::espera:
      if (!conTurnos() && tiempo >= e.duracionFase) {
        iniciarAviso(i, ahora);
      }
      break;

    case Fase::aviso:
      if (tiempo >= kAvisoMs &&
          (plan_.trenes[i].bocina < 0 || e.toqueIniciado) &&
          !e.bocinaEncendida) {
        e.fase = Fase::acelera;
        e.inicioFase = ahora;
        e.duracionFase = kAceleraMs;
      }
      break;

    case Fase::acelera:
      // Para velocidades pequeñas se puede alcanzar antes el valor final.
      // Se respeta igualmente la duración completa de la rampa.
      if (tiempo >= kAceleraMs &&
          e.velocidad == plan_.trenes[i].velocidad) {
        iniciarMarcha(i, ahora);
      }
      break;

    case Fase::marcha:
      if (tiempo >= e.duracionFase) {
        iniciarFreno(i, ahora);
      }
      break;

    case Fase::parado:
      if (!conTurnos() && tiempo >= e.duracionFase) {
        iniciarAviso(i, ahora);
      }
      break;

    case Fase::frena:
    case Fase::fuera:
      break;
  }
}

bool Demo::calcularMarcha(size_t i, uint32_t ahora,
                          uint8_t& velocidad) const {
  const Estado& e = estados_[i];
  const uint32_t maxima = plan_.trenes[i].velocidad;

  if (e.fase != Fase::acelera && e.fase != Fase::frena) {
    return false;
  }

  if (e.tieneMarcha &&
      transcurrido(ahora, e.ultimaMarcha) < kIntervaloMs) {
    return false;
  }

  const uint32_t tiempo = transcurrido(ahora, e.inicioFase);

  if (e.fase == Fase::acelera) {
    uint32_t objetivo;

    if (tiempo >= kAceleraMs) {
      objetivo = maxima;
    } else {
      objetivo = maxima * tiempo / kAceleraMs;

      if (objetivo == 0) {
        objetivo = 1;
      }
    }

    velocidad = static_cast<uint8_t>(objetivo);
    return velocidad != e.velocidad;
  }

  if (tiempo >= e.duracionFase) {
    velocidad = 0;
    return e.ceroPendiente;
  }

  // Se calcula directamente el valor actual sin acumular pasos atrasados.
  const uint32_t reduccion = maxima * tiempo / kFrenaMs;

  if (reduccion >= e.velocidadFreno) {
    velocidad = 0;
  } else {
    velocidad = static_cast<uint8_t>(e.velocidadFreno - reduccion);
  }

  return velocidad != e.velocidad;
}

bool Demo::emitirMarcha(size_t i, uint8_t velocidad,
                        uint32_t ahora, Orden& orden) {
  Estado& e = estados_[i];
  const Tren& t = plan_.trenes[i];

  orden = Orden{
    false,
    t.loco,
    velocidad,
    t.adelante,
    0,
    false
  };

  e.velocidad = velocidad;
  e.ultimaMarcha = ahora;
  e.tieneMarcha = true;

  if (e.fase == Fase::frena && velocidad == 0) {
    detener(i, ahora);
    comprobarFin();
  } else if (e.fase == Fase::acelera &&
             velocidad == t.velocidad &&
             transcurrido(ahora, e.inicioFase) >= kAceleraMs) {
    iniciarMarcha(i, ahora);
  }

  return true;
}

bool Demo::emitirFuncion(size_t i, int8_t funcion,
                         bool encendida, Orden& orden) {
  const Tren& t = plan_.trenes[i];

  orden = Orden{
    true,
    t.loco,
    0,
    t.adelante,
    static_cast<uint8_t>(funcion),
    encendida
  };

  return true;
}

bool Demo::siguiente(uint32_t ahora, Orden& orden) {
  if (!activa_) {
    return false;
  }

  if (!acabando_) {
    const uint32_t duracion = plan_.duracionS * 1000u;

    if (transcurrido(ahora, inicio_) >= duracion) {
      acabar(Fin::tiempo, ahora);
    } else if (!plan_.sinPagina &&
               transcurrido(ahora, ultimaPagina_) > kPaginaMs) {
      acabar(Fin::pagina, ahora);
    }
  }

  if (!activa_) {
    return false;
  }

  actualizarTurno(ahora);

  for (size_t i = 0; i < plan_.cantidad; ++i) {
    actualizar(i, ahora);
  }

  comprobarFin();

  if (!activa_) {
    return false;
  }

  // Primera prioridad: órdenes de marcha a cero.
  for (size_t i = 0; i < plan_.cantidad; ++i) {
    uint8_t velocidad = 0;

    if (calcularMarcha(i, ahora, velocidad) && velocidad == 0) {
      return emitirMarcha(i, velocidad, ahora, orden);
    }
  }

  // Segunda prioridad: las demás órdenes de marcha.
  for (size_t i = 0; i < plan_.cantidad; ++i) {
    uint8_t velocidad = 0;

    if (calcularMarcha(i, ahora, velocidad) && velocidad != 0) {
      return emitirMarcha(i, velocidad, ahora, orden);
    }
  }

  // Los apagados de bocina permanecen pendientes hasta su entrega.
  for (size_t i = 0; i < plan_.cantidad; ++i) {
    Estado& e = estados_[i];
    const Tren& t = plan_.trenes[i];

    if (e.fase == Fase::fuera || !e.bocinaEncendida) {
      continue;
    }

    if (acabando_ ||
        transcurrido(ahora, e.inicioBocina) >= kBocinaMs) {
      e.bocinaEncendida = false;
      emitirFuncion(i, t.bocina, false, orden);

      if (acabando_ && e.fase != Fase::frena &&
          e.velocidad == 0 && !e.motorEncendido) {
        e.fase = Fase::fuera;
      }

      comprobarFin();
      return true;
    }
  }

  if (acabando_) {
    // Solo se apaga el motor después de entregar la parada del tren.
    for (size_t i = 0; i < plan_.cantidad; ++i) {
      Estado& e = estados_[i];
      const Tren& t = plan_.trenes[i];

      if (e.fase == Fase::fuera || e.fase == Fase::frena ||
          e.velocidad != 0 || e.bocinaEncendida) {
        continue;
      }

      if (e.motorEncendido) {
        e.motorEncendido = false;
        e.fase = Fase::fuera;

        emitirFuncion(i, t.motor, false, orden);
        comprobarFin();
        return true;
      }

      e.fase = Fase::fuera;
    }

    comprobarFin();
    return false;
  }

  // Inicialización por orden de plan: primero luces y después motor.
  for (size_t i = 0; i < plan_.cantidad; ++i) {
    Estado& e = estados_[i];
    const Tren& t = plan_.trenes[i];

    if (e.fase == Fase::fuera) {
      continue;
    }

    if (!e.lucesEnviadas) {
      e.lucesEnviadas = true;

      // Si ambas funciones coinciden, basta un único encendido.
      if (t.luces == t.motor) {
        e.motorEnviado = true;
        e.motorEncendido = true;
      }

      return emitirFuncion(i, t.luces, true, orden);
    }

    if (!e.motorEnviado) {
      e.motorEnviado = true;
      e.motorEncendido = true;
      return emitirFuncion(i, t.motor, true, orden);
    }
  }

  // Cada aviso y cada tramo de marcha admiten un único toque.
  for (size_t i = 0; i < plan_.cantidad; ++i) {
    Estado& e = estados_[i];
    const Tren& t = plan_.trenes[i];

    if (e.fase == Fase::fuera || t.bocina < 0 ||
        e.toqueIniciado || e.bocinaEncendida) {
      continue;
    }

    const bool aviso = e.fase == Fase::aviso;

    const bool mitad =
        e.fase == Fase::marcha &&
        transcurrido(ahora, e.inicioFase) >= e.duracionFase / 2u;

    if (aviso || mitad) {
      e.toqueIniciado = true;
      e.bocinaEncendida = true;
      e.inicioBocina = ahora;

      return emitirFuncion(i, t.bocina, true, orden);
    }
  }

  return false;
}

bool Demo::activa() const {
  return activa_;
}

bool Demo::acabando() const {
  return acabando_;
}

Fin Demo::fin() const {
  return fin_;
}

bool Demo::lleva(uint16_t loco) const {
  if (!activa_) {
    return false;
  }

  for (size_t i = 0; i < plan_.cantidad; ++i) {
    if (plan_.trenes[i].loco == loco &&
        estados_[i].fase != Fase::fuera) {
      return true;
    }
  }

  return false;
}

size_t Demo::cantidad() const {
  return plan_.cantidad;
}

bool Demo::vista(size_t i, Vista& v) const {
  if (i >= plan_.cantidad) {
    return false;
  }

  v = Vista{
    plan_.trenes[i].loco,
    estados_[i].fase,
    estados_[i].velocidad
  };

  return true;
}

uint32_t Demo::restanteS(uint32_t ahora) const {
  if (!activa_ || acabando_) {
    return 0;
  }

  const uint32_t duracion = plan_.duracionS * 1000u;
  const uint32_t tiempo = transcurrido(ahora, inicio_);

  if (tiempo >= duracion) {
    return 0;
  }

  return (duracion - tiempo + 999u) / 1000u;
}

} // namespace demo
