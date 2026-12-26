#include "mandos.hpp"

#include <stdio.h>
#include <string.h>

namespace {

using mandos::Mandos;
using mandos::Resultado;
using mandos::Vista;
using z21::Event;
using z21::EventType;
using z21::Packet;

int fallos = 0;

void comprobar(bool condicion, const char* expresion,
               const char* archivo, int linea) {
    if (!condicion) {
        fprintf(stderr, "%s:%d: fallo en %s\n",
                archivo, linea, expresion);
        ++fallos;
    }
}

#define VERIFICAR(expr) \
    comprobar(static_cast<bool>(expr), #expr, __FILE__, __LINE__)

bool iguales(const Packet& a, const Packet& b) {
    return a.size == b.size &&
           a.size <= sizeof(a.data) &&
           memcmp(a.data, b.data, a.size) == 0;
}

Packet marcha(uint16_t loco, uint8_t velocidad, bool adelante = true) {
    return z21::setLocoDrive(
        loco, z21::SpeedSteps::k128, velocidad, adelante);
}

Packet funcion(uint16_t loco, uint8_t numero, bool encendida) {
    return z21::setLocoFunction(
        loco, numero,
        encendida ? z21::FunctionAction::on
                  : z21::FunctionAction::off);
}

Event aviso(EventType tipo) {
    Event e{};
    e.type = tipo;
    return e;
}

Event estado(uint8_t bits, bool sistema = false) {
    Event e{};
    e.type = sistema ? EventType::systemState : EventType::status;
    e.status = bits;
    e.system.centralState = bits;
    return e;
}

Event informacion(uint16_t loco, uint8_t velocidad = 0,
                  bool adelante = true, uint32_t funciones = 0) {
    Event e{};
    e.type = EventType::locoInfo;
    e.loco.address = loco;
    e.loco.steps = z21::SpeedSteps::k128;
    e.loco.step = velocidad;
    e.loco.forward = adelante;
    e.loco.functions = funciones;
    return e;
}

// Central simulada con entrega manual y respuestas programables.
// No interpretar un paquete equivale a perderlo en la red.
struct Central {
    struct Respuesta {
        Event evento{};
        uint32_t inicio = 0;
        uint32_t retraso = 0;
        bool activa = false;
    };

    Mandos mandos{};
    bool disponible = true;
    Respuesta cola[32]{};

    explicit Central(uint32_t ahora = 0) {
        mandos.centralDisponible(true, ahora);
    }

    void conectar(bool valor, uint32_t ahora) {
        disponible = valor;
        mandos.centralDisponible(valor, ahora);
    }

    void recibir(const Event& e, uint32_t ahora) {
        if (disponible) {
            mandos.evento(e, ahora);
        }
    }

    void retrasar(const Event& e, uint32_t ahora, uint32_t retraso) {
        for (auto& r : cola) {
            if (!r.activa) {
                r.evento = e;
                r.inicio = ahora;
                r.retraso = retraso;
                r.activa = true;
                return;
            }
        }

        VERIFICAR(false);
    }

    void entregar(uint32_t ahora) {
        for (auto& r : cola) {
            if (r.activa &&
                static_cast<uint32_t>(ahora - r.inicio) >= r.retraso) {
                recibir(r.evento, ahora);
                r.activa = false;
            }
        }
    }

    void esperar(uint32_t ahora, const Packet& esperado) {
        Packet obtenido{};
        entregar(ahora);

        bool sale = mandos.siguiente(ahora, obtenido);

        // Tras una marcha se pregunta cómo ha quedado la locomotora. Si esa
        // pregunta ocupa el turno, lo esperado sale a los 10 ms siguientes.
        for (uint32_t k = 1; k <= 8 && esperado.data[4] != 0xE3 &&
             (!sale || obtenido.data[4] == 0xE3); ++k) {
            sale = mandos.siguiente(ahora + k * 10, obtenido);
        }

        VERIFICAR(sale);

        if (sale) {
            VERIFICAR(iguales(obtenido, esperado));
        }
    }

    void silencio(uint32_t ahora) {
        Packet p{};
        entregar(ahora);
        // Preguntar a la central cómo está una locomotora siempre vale.
        VERIFICAR(!mandos.siguiente(ahora, p) || p.data[4] == 0xE3);
    }

    Vista ver(uint16_t loco) const {
        Vista v{};
        VERIFICAR(mandos.vista(loco, v));
        return v;
    }

    void conocer(uint16_t loco, uint32_t ahora = 0,
                 uint8_t velocidad = 0, bool adelante = true) {
        VERIFICAR(mandos.latido(1, &loco, 1, ahora) == Resultado::ok);
        esperar(ahora, z21::getLocoInfo(loco));
        recibir(informacion(loco, velocidad, adelante), ahora);
    }
};

void pruebaValidacion() {
    Mandos m;
    Vista v{};
    const uint16_t loco = 7;
    const uint16_t invalidas[] = {7, 0};
    const uint16_t alta = 10000;
    const uint16_t muchas[9] = {1, 2, 3, 4, 5, 6, 7, 8, 9};

    VERIFICAR(!m.vista(0, v));
    VERIFICAR(!m.vista(7, v));
    VERIFICAR(m.latido(0, &loco, 1, 0) == Resultado::noValido);
    VERIFICAR(m.latido(1, nullptr, 1, 0) == Resultado::noValido);
    VERIFICAR(m.latido(1, nullptr, 0, 0) == Resultado::ok);
    VERIFICAR(m.latido(1, invalidas, 2, 0) == Resultado::noValido);
    VERIFICAR(!m.vista(7, v));
    VERIFICAR(m.latido(1, &alta, 1, 0) == Resultado::noValido);
    VERIFICAR(m.latido(1, muchas, 9, 0) == Resultado::noValido);

    VERIFICAR(m.conducir(0, 1, 7, 1, true, 0) == Resultado::noValido);
    VERIFICAR(m.conducir(1, 1, 0, 1, true, 0) == Resultado::noValido);
    VERIFICAR(m.conducir(1, 1, 10000, 1, true, 0) ==
              Resultado::noValido);
    VERIFICAR(m.conducir(1, 1, 7, 127, true, 0) ==
              Resultado::noValido);
    VERIFICAR(m.conducir(1, 1, 7, 1, true, 0) ==
              Resultado::sinCentral);
    VERIFICAR(m.funcion(1, 7, 29, true, 0) == Resultado::noValido);
    VERIFICAR(m.funcion(0, 7, 2, true, 0) == Resultado::noValido);
    VERIFICAR(m.funcion(1, 0, 2, true, 0) == Resultado::noValido);
    VERIFICAR(m.funcion(1, 7, 2, true, 0) == Resultado::sinCentral);
    VERIFICAR(m.reanudar(0) == Resultado::sinCentral);
    VERIFICAR(m.corriente(true, 0) == Resultado::sinCentral);

    m.centralDisponible(true, 0);

    VERIFICAR(m.conducir(1, 1, 7, 1, true, 0) ==
              Resultado::desconocida);
    VERIFICAR(m.funcion(1, 7, 2, true, 0) == Resultado::desconocida);
    VERIFICAR(m.latido(1, &loco, 1, 0) == Resultado::ok);
    VERIFICAR(m.conducir(1, 2, 7, 1, true, 0) ==
              Resultado::desconocida);

    m.evento(informacion(7), 0);
    VERIFICAR(m.conducir(1, 3, 7, 126, true, 0) == Resultado::ok);
    VERIFICAR(m.conducir(1, 3, 7, 10, true, 0) ==
              Resultado::ordenVieja);
    VERIFICAR(m.conducir(1, 2, 7, 0, true, 0) ==
              Resultado::ordenVieja);

    m.stop(1);

    VERIFICAR(m.conducir(1, 3, 7, 10, true, 1) ==
              Resultado::ordenVieja);
    VERIFICAR(m.conducir(1, 4, 7, 10, true, 1) ==
              Resultado::detenida);
    VERIFICAR(m.conducir(1, 5, 8, 10, true, 1) ==
              Resultado::detenida);
    VERIFICAR(m.funcion(1, 7, 0, false, 1) == Resultado::detenida);
    VERIFICAR(m.conducir(1, 6, 7, 0, true, 1) == Resultado::ok);
}

void pruebaPrioridadYSeparacion() {
    Central c;
    const uint16_t lista[] = {1, 2, 3};

    VERIFICAR(c.mandos.latido(1, lista, 3, 0) == Resultado::ok);

    c.recibir(informacion(1), 0);
    c.recibir(informacion(2), 0);

    VERIFICAR(c.mandos.funcion(1, 1, 4, true, 0) == Resultado::ok);
    VERIFICAR(c.mandos.conducir(1, 1, 1, 40, true, 0) ==
              Resultado::ok);
    VERIFICAR(c.mandos.conducir(1, 1, 2, 0, false, 0) ==
              Resultado::ok);

    c.esperar(0, marcha(2, 0, false));
    c.silencio(0);
    c.silencio(9);
    c.esperar(10, marcha(1, 40));
    c.silencio(19);
    c.esperar(20, funcion(1, 4, true));
    c.esperar(30, z21::getLocoInfo(1));
    c.esperar(40, z21::getLocoInfo(2));
    c.esperar(50, z21::getLocoInfo(3));

    c.mandos.stop(51);
    c.esperar(51, z21::emergencyStopAll());
    c.silencio(60);
    // El turno sigue donde iba: el orden entre paradas no importa.
    c.esperar(61, marcha(3, 0));
    c.esperar(71, marcha(1, 0));
    c.esperar(81, marcha(2, 0, false));

    c.recibir(aviso(EventType::stopped), 82);
    c.recibir(informacion(1), 83);
    c.recibir(informacion(2, 0, false), 83);
    c.recibir(informacion(3), 83);
    c.silencio(300);
}

void pruebaObjetivosYSentido() {
    Central c;
    c.conocer(9999);

    VERIFICAR(c.mandos.conducir(1, 0, 9999, 10, false, 1) ==
              Resultado::ok);
    VERIFICAR(c.mandos.conducir(1, 1, 9999, 20, false, 2) ==
              Resultado::ok);
    VERIFICAR(c.mandos.conducir(1, 2, 9999, 20, true, 3) ==
              Resultado::parePrimero);
    VERIFICAR(c.mandos.conducir(2, 0, 9999, 30, false, 4) ==
              Resultado::ok);

    VERIFICAR(c.ver(9999).duenno == 2);
    VERIFICAR(c.ver(9999).velocidad == 0);
    VERIFICAR(c.ver(9999).adelante);

    c.esperar(10, marcha(9999, 30, false));

    c.retrasar(informacion(9999, 10, false), 10, 50);
    c.entregar(60);

    VERIFICAR(c.ver(9999).velocidad == 10);
    VERIFICAR(c.ver(9999).duenno == 2);

    c.silencio(209);
    c.esperar(210, marcha(9999, 30, false));
    c.recibir(informacion(9999, 30, false), 215);
    c.recibir(informacion(9999, 30, false), 216);
    c.silencio(410);

    // Parar con el sentido equivocado vale, y conserva el que lleva.
    VERIFICAR(c.mandos.conducir(2, 1, 9999, 0, true, 420) ==
              Resultado::ok);
    VERIFICAR(c.mandos.conducir(2, 2, 9999, 0, false, 421) ==
              Resultado::ok);
    VERIFICAR(c.ver(9999).duenno == 0);

    c.esperar(421, marcha(9999, 0, false));

    VERIFICAR(c.mandos.conducir(2, 3, 9999, 10, true, 422) ==
              Resultado::parePrimero);

    c.recibir(informacion(9999, 0, false), 430);

    VERIFICAR(c.mandos.conducir(2, 4, 9999, 10, true, 431) ==
              Resultado::ok);
    c.esperar(431, marcha(9999, 10));
    c.recibir(informacion(9999, 10), 440);

    // Recién mandada, una respuesta distinta puede ser vieja: no se suelta.
    c.recibir(informacion(9999, 45, false, 9), 450);
    VERIFICAR(c.ver(9999).duenno == 2);
    c.recibir(informacion(9999, 10), 1000);
    VERIFICAR(c.ver(9999).duenno == 2);

    // Ya asentada, otra velocidad es otro mando físico que toma el control.
    c.recibir(informacion(9999, 45, false, 9), 1010);

    const Vista v = c.ver(9999);
    VERIFICAR(v.velocidad == 45);
    VERIFICAR(!v.adelante);
    VERIFICAR(v.funciones == 9);
    VERIFICAR(v.duenno == 0);
    c.silencio(3500);
}

void pruebaReintentos() {
    Central c;
    c.conocer(5);

    VERIFICAR(c.mandos.conducir(1, 1, 5, 35, true, 1) ==
              Resultado::ok);

    // Los tres paquetes se pierden.
    c.esperar(10, marcha(5, 35));
    c.silencio(209);
    c.esperar(210, marcha(5, 35));
    c.esperar(410, marcha(5, 35));
    c.silencio(609);
    VERIFICAR(!c.ver(5).sinConfirmar);

    c.silencio(610);
    VERIFICAR(c.ver(5).sinConfirmar);
    VERIFICAR(c.ver(5).velocidad == 0);

    VERIFICAR(c.mandos.conducir(1, 2, 5, 12, true, 620) ==
              Resultado::ok);
    VERIFICAR(!c.ver(5).sinConfirmar);

    c.esperar(620, marcha(5, 12));
    c.recibir(informacion(5, 12), 621);

    VERIFICAR(c.mandos.conducir(1, 3, 5, 0, true, 630) ==
              Resultado::ok);

    for (uint32_t i = 0; i < 20; ++i) {
        c.esperar(630 + i * 200, marcha(5, 0));
    }

    c.silencio(4629);
    VERIFICAR(!c.ver(5).sinConfirmar);
    c.silencio(4630);
    VERIFICAR(c.ver(5).sinConfirmar);
    VERIFICAR(c.ver(5).velocidad == 12);
    VERIFICAR(c.ver(5).duenno == 0);

    c.recibir(informacion(5, 0), 4640);
    VERIFICAR(c.ver(5).velocidad == 0);
    VERIFICAR(c.ver(5).sinConfirmar);
}

void pruebaStop() {
    Central c;
    c.conocer(3, 0, 15, false);

    VERIFICAR(c.mandos.conducir(7, 1, 3, 32, false, 1) ==
              Resultado::ok);
    VERIFICAR(c.mandos.funcion(7, 3, 2, true, 1) == Resultado::ok);

    c.mandos.stop(2);

    VERIFICAR(c.mandos.detenida());
    VERIFICAR(c.ver(3).duenno == 0);

    c.esperar(2, z21::emergencyStopAll());
    c.recibir(estado(0), 3);
    c.recibir(estado(0, true), 4);

    VERIFICAR(c.mandos.detenida());

    c.esperar(12, marcha(3, 0, false));
    c.recibir(informacion(3, 0, false), 20);
    c.silencio(101);
    c.esperar(102, z21::emergencyStopAll());

    c.recibir(estado(0x01, true), 103);
    VERIFICAR(c.mandos.detenida());
    c.silencio(202);

    c.recibir(estado(0), 203);
    VERIFICAR(!c.mandos.detenida());
    c.silencio(400);

    Central perdida;
    perdida.conectar(false, 0);
    perdida.mandos.stop(0);

    for (uint32_t i = 0; i < 20; ++i) {
        perdida.esperar(i * 100, z21::emergencyStopAll());
    }

    perdida.silencio(2000);
    perdida.silencio(3000);
    VERIFICAR(perdida.mandos.detenida());

    perdida.mandos.stop(3001);
    perdida.esperar(3001, z21::emergencyStopAll());
    perdida.conectar(true, 3002);
    perdida.esperar(3002, z21::emergencyStopAll());

    perdida.recibir(aviso(EventType::stopped), 3003);
    perdida.silencio(3102);
    perdida.recibir(aviso(EventType::trackPowerOn), 3103);
    VERIFICAR(!perdida.mandos.detenida());
}

void pruebaCorte() {
    Central c;

    VERIFICAR(c.mandos.corriente(false, 0) == Resultado::ok);
    VERIFICAR(c.mandos.detenida());

    c.esperar(0, z21::trackPowerOff());

    c.mandos.stop(1);
    c.esperar(1, z21::emergencyStopAll());

    c.recibir(aviso(EventType::stopped), 2);
    c.recibir(estado(0), 3);
    VERIFICAR(c.mandos.detenida());

    c.esperar(100, z21::trackPowerOff());
    c.recibir(estado(0x02), 101);
    c.silencio(200);

    VERIFICAR(c.mandos.detenida());

    c.recibir(aviso(EventType::trackPowerOn), 201);
    VERIFICAR(!c.mandos.detenida());

    c.conectar(false, 210);
    VERIFICAR(c.mandos.corriente(false, 211) == Resultado::ok);

    for (uint32_t i = 0; i < 20; ++i) {
        c.esperar(211 + i * 100, z21::trackPowerOff());
    }

    c.silencio(2211);
    c.conectar(true, 2220);
    c.esperar(2220, z21::trackPowerOff());
    c.recibir(aviso(EventType::trackPowerOff), 2221);
    c.silencio(2320);
}

void pruebaReanudacion() {
    Central c;
    c.conocer(1);
    c.conocer(2, 10, 0, false);

    c.recibir(aviso(EventType::trackPowerOff), 11);

    VERIFICAR(c.mandos.corriente(true, 12) == Resultado::ok);
    VERIFICAR(c.mandos.detenida());

    c.recibir(estado(0), 13);
    c.recibir(aviso(EventType::trackPowerOn), 14);
    VERIFICAR(c.mandos.detenida());

    c.esperar(20, marcha(1, 0));
    c.esperar(30, marcha(2, 0, false));

    c.recibir(informacion(1), 31);
    c.recibir(informacion(2, 0, false), 31);

    c.silencio(39);
    c.esperar(40, z21::trackPowerOn());
    VERIFICAR(c.mandos.detenida());

    c.silencio(239);
    c.esperar(240, z21::trackPowerOn());
    c.recibir(estado(0, true), 241);

    VERIFICAR(!c.mandos.detenida());
    c.silencio(440);

    Central agotada;

    VERIFICAR(agotada.mandos.reanudar(0) == Resultado::ok);

    for (uint32_t i = 0; i < 5; ++i) {
        agotada.esperar(i * 200, z21::trackPowerOn());
    }

    agotada.silencio(1000);
    agotada.silencio(1200);
    VERIFICAR(agotada.mandos.detenida());

    VERIFICAR(agotada.mandos.reanudar(1300) == Resultado::ok);
    agotada.esperar(1300, z21::trackPowerOn());
    agotada.mandos.stop(1301);
    agotada.esperar(1301, z21::emergencyStopAll());
    agotada.recibir(estado(0), 1302);

    VERIFICAR(agotada.mandos.detenida());

    agotada.recibir(aviso(EventType::stopped), 1303);
    agotada.silencio(1500);

    Central cancelada;
    cancelada.conocer(8);
    VERIFICAR(cancelada.mandos.reanudar(1) == Resultado::ok);
    cancelada.esperar(10, marcha(8, 0));
    cancelada.mandos.stop(11);
    cancelada.esperar(11, z21::emergencyStopAll());
    cancelada.esperar(21, marcha(8, 0));
    cancelada.recibir(informacion(8), 22);
    cancelada.recibir(aviso(EventType::stopped), 23);
    cancelada.silencio(250);
}

void pruebaEventosExternos() {
    const EventType tipos[] = {
        EventType::stopped,
        EventType::trackPowerOff,
        EventType::shortCircuit,
        EventType::programmingMode
    };

    for (const auto tipo : tipos) {
        Central c;
        c.conocer(12);

        VERIFICAR(c.mandos.conducir(1, 1, 12, 42, true, 1) ==
                  Resultado::ok);
        VERIFICAR(c.mandos.funcion(1, 12, 1, true, 1) ==
                  Resultado::ok);

        c.recibir(aviso(tipo), 2);

        VERIFICAR(c.mandos.detenida());
        VERIFICAR(c.ver(12).duenno == 0);

        c.silencio(9);
        c.esperar(10, marcha(12, 0));
        c.recibir(informacion(12), 11);
        c.silencio(210);

        c.recibir(aviso(EventType::trackPowerOn), 211);
        VERIFICAR(!c.mandos.detenida());
        c.silencio(220);
    }

    const uint8_t bits[] = {0x01, 0x02, 0x04, 0x20, 0x27};

    for (const auto bit : bits) {
        for (unsigned int i = 0; i < 2; ++i) {
            Central c;

            c.recibir(estado(bit, i != 0), 0);
            VERIFICAR(c.mandos.detenida());
            c.silencio(0);

            c.recibir(estado(0x08, i != 0), 1);
            VERIFICAR(!c.mandos.detenida());
        }
    }

    Central c;
    c.recibir(aviso(EventType::unknown), 0);
    c.recibir(aviso(EventType::hardwareInfo), 0);
    VERIFICAR(!c.mandos.detenida());
    c.silencio(0);
}

void pruebaHombreMuerto() {
    Central c;
    c.conocer(1);
    c.conocer(2, 10);
    c.conocer(3, 20);

    VERIFICAR(c.mandos.conducir(7, 1, 1, 10, true, 30) ==
              Resultado::ok);
    VERIFICAR(c.mandos.conducir(7, 1, 2, 20, true, 30) ==
              Resultado::ok);
    VERIFICAR(c.mandos.conducir(8, 1, 3, 30, true, 30) ==
              Resultado::ok);

    c.esperar(30, marcha(1, 10));
    c.esperar(40, marcha(2, 20));
    c.esperar(50, marcha(3, 30));

    c.recibir(informacion(1, 10), 55);
    c.recibir(informacion(2, 20), 55);
    c.recibir(informacion(3, 30), 55);

    const uint16_t lista[] = {1, 3};

    VERIFICAR(c.mandos.latido(7, lista, 2, 2000) == Resultado::ok);
    VERIFICAR(c.mandos.funcion(7, 2, 1, true, 2500) ==
              Resultado::ok);

    c.esperar(2500, funcion(2, 1, true));
    c.recibir(informacion(2, 20, true, 2), 2501);
    c.silencio(3029);

    c.esperar(3030, marcha(2, 0));
    VERIFICAR(c.ver(1).duenno == 7);
    VERIFICAR(c.ver(2).duenno == 0);
    VERIFICAR(c.ver(3).duenno == 0);

    c.esperar(3040, marcha(3, 0));
    c.recibir(informacion(3), 3041);

    c.esperar(3230, marcha(2, 0));
    c.recibir(informacion(2), 3231);

    VERIFICAR(c.mandos.conducir(7, 2, 1, 15, true, 4000) ==
              Resultado::ok);

    c.esperar(4000, marcha(1, 15));
    c.recibir(informacion(1, 15), 4001);

    c.recibir(informacion(1, 15), 4600);
    c.recibir(informacion(2), 4600);
    c.recibir(informacion(3), 4600);
    VERIFICAR(c.ver(1).duenno == 7);

    c.silencio(6980);
    c.esperar(7000, marcha(1, 0));
    VERIFICAR(c.ver(1).duenno == 0);
}

void pruebaDesconexion() {
    Central c;
    c.conocer(1, 0, 0, false);
    c.conocer(2, 10, 40);

    VERIFICAR(c.mandos.conducir(3, 1, 1, 25, false, 20) ==
              Resultado::ok);
    c.esperar(20, marcha(1, 25, false));
    c.recibir(informacion(1, 25, false), 21);

    VERIFICAR(c.mandos.funcion(3, 1, 4, true, 22) ==
              Resultado::ok);
    VERIFICAR(c.mandos.conducir(3, 2, 1, 50, false, 23) ==
              Resultado::ok);

    c.conectar(false, 24);
    c.conectar(false, 25);

    VERIFICAR(!c.ver(1).conocida);
    VERIFICAR(!c.ver(2).conocida);
    VERIFICAR(c.ver(1).duenno == 0);

    c.silencio(1000);
    c.silencio(4000);

    c.conectar(true, 5000);
    c.conectar(true, 5001);

    c.esperar(5001, marcha(1, 0, false));

    VERIFICAR(c.mandos.conducir(3, 3, 1, 12, false, 5002) ==
              Resultado::desconocida);

    c.esperar(5011, z21::getLocoInfo(1));
    c.esperar(5021, z21::getLocoInfo(2));

    c.recibir(informacion(1, 25, false), 5030);
    c.recibir(informacion(2, 40), 5030);
    c.esperar(5201, marcha(1, 0, false));
    c.recibir(informacion(1, 0, false), 5202);
    c.silencio(5500);

    VERIFICAR(c.ver(2).velocidad == 40);
    VERIFICAR(c.ver(2).duenno == 0);

    Central pendiente;
    pendiente.conocer(4);

    VERIFICAR(pendiente.mandos.conducir(1, 1, 4, 50, true, 1) ==
              Resultado::ok);

    pendiente.conectar(false, 2);
    pendiente.conectar(true, 20);
    pendiente.esperar(20, marcha(4, 0));
}

void pruebaSuscripcionesYPlazas() {
    Central c;
    const uint16_t loco = 1;

    VERIFICAR(c.mandos.latido(1, &loco, 1, 0) == Resultado::ok);
    c.esperar(0, z21::getLocoInfo(1));
    c.silencio(999);
    c.esperar(1000, z21::getLocoInfo(1));
    c.silencio(1999);
    c.esperar(2000, z21::getLocoInfo(1));

    c.recibir(informacion(1), 2010);
    c.silencio(6999);
    c.esperar(7000, z21::getLocoInfo(1));

    Vista v{};
    c.silencio(9999);
    VERIFICAR(c.mandos.vista(1, v));
    c.silencio(10000);
    VERIFICAR(!c.mandos.vista(1, v));

    Central llena;
    const uint16_t ocho[] = {1, 2, 3, 4, 5, 6, 7, 8};

    VERIFICAR(llena.mandos.latido(1, ocho, 8, 0) == Resultado::ok);

    for (uint16_t i = 1; i <= 8; ++i) {
        const uint32_t t = static_cast<uint32_t>(i - 1) * 10;

        llena.esperar(t, z21::getLocoInfo(i));
        llena.recibir(informacion(i, i == 8 ? 20 : 0), t);
    }

    VERIFICAR(llena.mandos.conducir(2, 1, 1, 15, true, 100) ==
              Resultado::ok);
    llena.esperar(100, marcha(1, 15));
    llena.recibir(informacion(1, 15), 101);

    const uint16_t parcial[] = {9, 1, 1};

    VERIFICAR(llena.mandos.latido(2, parcial, 3, 2500) ==
              Resultado::sinHueco);
    VERIFICAR(!llena.mandos.vista(9, v));

    llena.silencio(3100);
    VERIFICAR(llena.ver(1).duenno == 2);

    const uint16_t nuevas[] = {9, 2, 10};
    VERIFICAR(llena.mandos.latido(1, nuevas, 3, 10000) ==
              Resultado::ok);

    VERIFICAR(llena.mandos.vista(2, v));
    VERIFICAR(llena.mandos.vista(8, v));
    VERIFICAR(llena.mandos.vista(9, v));
    VERIFICAR(llena.mandos.vista(10, v));
    VERIFICAR(!llena.mandos.vista(3, v));

    Central pendiente;
    pendiente.conocer(40);

    VERIFICAR(pendiente.mandos.funcion(1, 40, 3, true, 1) ==
              Resultado::ok);

    pendiente.esperar(10001, funcion(40, 3, true));
    VERIFICAR(pendiente.mandos.vista(40, v));
}

void pruebaFunciones() {
    Central c;
    c.conocer(6);

    VERIFICAR(c.mandos.funcion(1, 6, 0, true, 1) == Resultado::ok);
    VERIFICAR(c.mandos.funcion(1, 6, 0, false, 2) == Resultado::ok);
    VERIFICAR(c.mandos.funcion(1, 6, 28, true, 3) == Resultado::ok);

    c.esperar(10, funcion(6, 0, false));
    c.esperar(20, funcion(6, 28, true));

    c.recibir(informacion(6, 0, true, 1), 21);
    c.silencio(209);
    c.esperar(210, funcion(6, 0, false));
    c.esperar(220, funcion(6, 28, true));

    c.recibir(informacion(6, 0, true, uint32_t{1} << 28), 221);

    VERIFICAR(c.ver(6).funciones == (uint32_t{1} << 28));
    c.silencio(420);

    VERIFICAR(c.mandos.funcion(2, 6, 10, true, 430) ==
              Resultado::ok);

    c.esperar(430, funcion(6, 10, true));
    c.esperar(630, funcion(6, 10, true));
    c.esperar(830, funcion(6, 10, true));
    c.silencio(1030);
    c.silencio(1230);

    VERIFICAR(c.mandos.funcion(2, 6, 10, false, 1240) ==
              Resultado::ok);
    c.esperar(1240, funcion(6, 10, false));

    c.mandos.stop(1241);
    c.esperar(1241, z21::emergencyStopAll());
    c.esperar(1251, marcha(6, 0));
    c.recibir(informacion(6), 1252);
    c.recibir(aviso(EventType::stopped), 1253);
    c.recibir(aviso(EventType::trackPowerOn), 1254);
    c.silencio(1440);
}

void pruebaVueltaReloj() {
    constexpr uint32_t inicio = UINT32_MAX - 5u;

    Central c(inicio);
    c.conocer(1, inicio);

    VERIFICAR(c.mandos.conducir(10, 1, 1, 25, true, inicio) ==
              Resultado::ok);

    c.silencio(inicio + 9u);
    c.esperar(inicio + 10u, marcha(1, 25));

    c.retrasar(informacion(1, 25), inicio + 10u, 220);
    c.silencio(inicio + 209u);
    c.esperar(inicio + 210u, marcha(1, 25));
    c.entregar(inicio + 230u);
    c.silencio(inicio + 410u);

    c.silencio(inicio + 2999u);
    c.esperar(inicio + 3000u, marcha(1, 0));

    c.recibir(informacion(1), inicio + 3001u);
    c.recibir(informacion(1), inicio + 3600u);
    c.silencio(inicio + 5000u);
    c.silencio(inicio + 10000u);

    Vista v{};
    VERIFICAR(!c.mandos.vista(1, v));

    Central parada(inicio);
    parada.mandos.stop(inicio);
    parada.esperar(inicio, z21::emergencyStopAll());
    parada.silencio(inicio + 99u);
    parada.esperar(inicio + 100u, z21::emergencyStopAll());

    Central consulta(inicio);
    const uint16_t loco = 2;

    VERIFICAR(consulta.mandos.latido(1, &loco, 1, inicio) ==
              Resultado::ok);

    consulta.esperar(inicio, z21::getLocoInfo(2));
    consulta.silencio(inicio + 999u);
    consulta.esperar(inicio + 1000u, z21::getLocoInfo(2));

    Central encendido(inicio);

    VERIFICAR(encendido.mandos.reanudar(inicio) == Resultado::ok);
    encendido.esperar(inicio, z21::trackPowerOn());
    encendido.silencio(inicio + 199u);
    encendido.esperar(inicio + 200u, z21::trackPowerOn());
}

void pruebaRespuestaPerdida() {
    // La orden llega, pero se pierden todas las respuestas: el tren anda
    // aunque la última noticia diga que está parado. No se puede olvidar.
    Central c;
    c.conocer(6);
    VERIFICAR(c.mandos.conducir(5, 1, 6, 70, true, 10) == Resultado::ok);
    c.esperar(10, marcha(6, 70));
    c.esperar(210, marcha(6, 70));
    c.esperar(410, marcha(6, 70));
    c.silencio(610);
    VERIFICAR(c.ver(6).sinConfirmar);
    VERIFICAR(c.ver(6).duenno == 5);
    VERIFICAR(c.mandos.enMarcha());
    c.recibir(informacion(6, 70), 1200);
    VERIFICAR(c.ver(6).duenno == 5);
    c.esperar(3010, marcha(6, 0));

    // Lo mismo, y además la central desaparece y vuelve.
    Central d;
    d.conocer(6);
    VERIFICAR(d.mandos.conducir(5, 1, 6, 70, true, 10) == Resultado::ok);
    d.esperar(10, marcha(6, 70));
    d.esperar(210, marcha(6, 70));
    d.esperar(410, marcha(6, 70));
    d.silencio(610);
    d.conectar(false, 700);
    d.conectar(true, 5000);
    d.esperar(5000, marcha(6, 0));
}

void pruebaDuplicadosYDesorden() {
    Central c;
    c.conocer(11);

    VERIFICAR(c.mandos.conducir(4, 100, 11, 40, true, 1) ==
              Resultado::ok);

    c.esperar(10, marcha(11, 40));

    c.retrasar(informacion(11, 40), 10, 60);
    c.retrasar(informacion(11, 40), 10, 65);

    VERIFICAR(c.mandos.conducir(4, 101, 11, 0, true, 20) ==
              Resultado::ok);
    c.esperar(20, marcha(11, 0));

    VERIFICAR(c.mandos.conducir(4, 100, 11, 40, true, 21) ==
              Resultado::ordenVieja);
    VERIFICAR(c.mandos.conducir(4, 101, 11, 0, true, 22) ==
              Resultado::ordenVieja);

    c.entregar(70);
    c.entregar(75);

    VERIFICAR(c.ver(11).velocidad == 40);
    VERIFICAR(c.ver(11).duenno == 0);

    c.esperar(220, marcha(11, 0));
    c.recibir(informacion(11), 221);
    c.silencio(420);

    c.mandos.stop(421);
    c.esperar(421, z21::emergencyStopAll());

    VERIFICAR(c.mandos.conducir(4, 102, 11, 55, true, 422) ==
              Resultado::detenida);

    c.recibir(aviso(EventType::stopped), 423);
    c.esperar(431, marcha(11, 0));
    c.recibir(informacion(11), 432);
    c.recibir(aviso(EventType::trackPowerOn), 433);

    VERIFICAR(c.mandos.conducir(4, 102, 11, 55, true, 434) ==
              Resultado::ordenVieja);
    c.silencio(600);
}

} // namespace

int main() {
    pruebaValidacion();
    pruebaPrioridadYSeparacion();
    pruebaObjetivosYSentido();
    pruebaReintentos();
    pruebaStop();
    pruebaCorte();
    pruebaReanudacion();
    pruebaEventosExternos();
    pruebaHombreMuerto();
    pruebaDesconexion();
    pruebaSuscripcionesYPlazas();
    pruebaFunciones();
    pruebaVueltaReloj();
    pruebaRespuestaPerdida();
    pruebaDuplicadosYDesorden();

    if (fallos != 0) {
        fprintf(stderr, "Total de fallos: %d\n", fallos);
        return 1;
    }

    puts("Todas las pruebas han pasado.");
    return 0;
}
