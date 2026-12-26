// Comprobación aparte de test_mandos.cpp: una Z21 simulada que entiende los bytes por su cuenta (documento oficial) y una
// red que pierde y retrasa paquetes. Miles de partidas al azar; se comprueba lo que pasa EN LA CENTRAL, no lo que dice la clase.
#include <mandos.hpp>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <map>
#include <random>
using namespace mandos;
static std::mt19937 az;
static int al(int a, int b) { return std::uniform_int_distribution<int>(a, b)(az); }
static int fallos = 0;
#define EXIGE(c, ...) do { if (!(c)) { if (++fallos < 12) { printf("semilla %d, t=%u: %s · ", semilla, t - t0, #c); printf(__VA_ARGS__); puts(""); } return; } } while (0)

struct Loco { int v = 0; bool ad = true; uint32_t f = 0; };
struct Msg { uint32_t t; z21::Event e; };
struct Z21 {
    bool viva = true, estop = false, corriente = true; std::map<int, Loco> l; std::deque<Msg> cola; int perdida = 0;
    void manda(uint32_t t, z21::Event e) { if (viva && al(0, 99) >= perdida) cola.push_back({t + (uint32_t)al(1, 60), e}); }
    void info(uint32_t t, int d) { z21::Event e{}; e.type = z21::EventType::locoInfo; auto& x = l[d]; e.loco.address = d; e.loco.steps = z21::SpeedSteps::k128;
        e.loco.step = x.v; e.loco.forward = x.ad; e.loco.functions = x.f; manda(t, e); }
    void estado(uint32_t t) { z21::Event e{}; e.type = z21::EventType::systemState; e.system.centralState = (estop ? 1 : 0) | (corriente ? 0 : 2); manda(t, e); }
    void tipo(uint32_t t, z21::EventType k) { z21::Event e{}; e.type = k; manda(t, e); }
    void recibe(uint32_t t, const z21::Packet& p) {
        if (!viva || al(0, 99) < perdida) return;
        const uint8_t* d = p.data + 4; int dir = ((d[2] & 0x3F) << 8) | d[3];
        if (d[0] == 0x80) { estop = true; tipo(t, z21::EventType::stopped); }
        else if (d[0] == 0x21 && d[1] == 0x80) { corriente = false; tipo(t, z21::EventType::trackPowerOff); }
        else if (d[0] == 0x21 && d[1] == 0x81) { corriente = true; estop = false; tipo(t, z21::EventType::trackPowerOn); }
        else if (d[0] == 0xE4 && d[1] == 0x13) { int s = d[4] & 0x7F; l[dir].v = s < 2 ? 0 : s - 1; l[dir].ad = d[4] & 0x80; info(t, dir); }
        else if (d[0] == 0xE4 && d[1] == 0xF8) { uint32_t b = 1u << (d[4] & 63); if (d[4] >> 6 == 1) l[dir].f |= b; else l[dir].f &= ~b; info(t, dir); }
        else if (d[0] == 0xE3 && d[1] == 0xF0) info(t, dir);
        else { printf("paquete raro %02x %02x\n", d[0], d[1]); ++fallos; }
    }
    bool rueda() { if (estop || !corriente) return false; for (auto& x : l) if (x.second.v) return true; return false; }
};

static void partida(int semilla) {
    az.seed(semilla); Mandos m; Z21 z; z.perdida = al(0, 1) ? 33 : 0;
    const uint32_t t0 = al(0, 2) ? al(0, 1 << 30) : 0xFFFFFFFFu - al(0, 20000); uint32_t t = t0, n[3] = {0, 0, 0}, ultLat[3] = {t, t, t}, ultima = t;
    const uint16_t dirs[3] = {3, 10, 1234}; bool cli[3] = {true, true, true}; uint32_t parada = 0; bool hayParada = false;
    auto paso = [&](uint32_t ms) {   // avanza; devuelve false si se manda marcha estando detenida
        bool bien = true;
        for (uint32_t k = 0; k < ms; ++k, ++t) {
            for (size_t i = 0; i < z.cola.size();) { if ((int32_t)(t - z.cola[i].t) >= 0) { auto e = z.cola[i].e; z.cola.erase(z.cola.begin() + i); m.evento(e, t); ultima = t; } else ++i; }
            if (t % 500 == 0) z.estado(t);
            m.centralDisponible(t - ultima < 3000, t);
            for (int c = 0; c < 3; ++c) if (cli[c] && t - ultLat[c] >= 700) { ultLat[c] = t; m.latido(c + 1, dirs, 3, t); }
            z21::Packet p;
            if (m.siguiente(t, p)) { const uint8_t* d = p.data + 4; if (d[0] == 0xE4 && d[1] == 0x13 && (d[4] & 0x7F) > 1 && m.detenida()) bien = false; z.recibe(t, p); }
        }
        return bien;
    };
    for (int c = 0; c < 3; ++c) m.latido(c + 1, dirs, 3, t);
    EXIGE(paso(4000), "arranque");
    for (int j = 0; j < 60; ++j) {
        int c = al(0, 2), a = al(0, 99); uint16_t d = dirs[al(0, 2)];
        if (a < 60) { Vista v{}; m.vista(d, v); m.conducir(c + 1, ++n[c], d, al(0, 3) ? al(1, 126) : 0, al(0, 5) ? v.adelante : !v.adelante, t); }
        else if (a < 75) m.funcion(c + 1, d, al(0, 28), al(0, 1), t);
        else if (a < 82) { m.stop(t); parada = t; hayParada = true; EXIGE(m.detenida(), "stop no detiene"); }
        else if (a < 90) { if (m.reanudar(t) == Resultado::ok) hayParada = false; }
        EXIGE(paso(al(1, 400)), "manda marcha estando detenida");
        if (hayParada && z.viva && t - parada > 2100) { EXIGE(z.estop || !z.corriente, "la central no se entera del STOP"); EXIGE(m.detenida(), "se suelta sola"); }
    }
    int fin = al(0, 3);
    if (fin == 0) {                       // nadie al mando: todo parado, sin STOP
        for (bool& x : cli) x = false;
        EXIGE(paso(kHombreMuertoMs + 4500), "marcha detenida"); EXIGE(!z.rueda(), "tren suelto sin nadie al mando");
    } else if (fin == 1) {                // STOP y reanudar: no arranca ninguna
        m.stop(t); EXIGE(paso(4500), "marcha detenida"); EXIGE(z.estop, "sin estop"); for (auto& x : z.l) EXIGE(x.second.v == 0, "velocidad guardada %d", x.second.v);
        for (int i = 0; i < 6 && m.detenida(); ++i) { m.reanudar(t); EXIGE(paso(1500), "marcha detenida"); }
        EXIGE(!m.detenida() && !z.estop && z.corriente, "no reanuda"); EXIGE(!z.rueda(), "arranca sola al reanudar");
    } else if (fin == 2) {                // la central se va y vuelve con los trenes andando
        z.viva = false; z.cola.clear(); for (bool& x : cli) x = al(0, 1); EXIGE(paso(al(3500, 9000)), "marcha sin central"); EXIGE(m.conducir(1, ++n[0], 3, 50, true, t) == Resultado::sinCentral, "acepta sin central");
        z.viva = true; EXIGE(paso(7000), "marcha detenida"); EXIGE(!z.rueda(), "tren suelto tras volver la central");
    } else {                              // corte de corriente
        m.corriente(false, t); EXIGE(paso(2500), "marcha detenida"); EXIGE(!z.corriente && m.detenida(), "no corta");
    }
}
int main(int c, char** a) { const int total = c > 1 ? atoi(a[1]) : 20000; for (int i = 1; i <= total; ++i) partida(i); printf("%d partidas, %d fallos\n", total, fallos); return fallos != 0; }
