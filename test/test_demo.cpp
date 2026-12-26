// Pruebas del guion de la demo: g++ -std=c++17 -Wall -Wextra -Ilib/demo test/test_demo.cpp lib/demo/demo.cpp -o /tmp/t && /tmp/t
#include <demo.hpp>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>
#include <string>
using namespace demo;
static int mal = 0;
#define OK(c, ...) do { bool b_ = (c); if (!b_) ++mal; printf(b_ ? "bien  " : "MAL   "); printf(__VA_ARGS__); puts(""); } while (0)
struct Reg { uint32_t t; Orden o; };
struct Mundo {
    Demo d; std::vector<Reg> r; uint32_t t; uint32_t t0; std::map<int, int> vel, vmax; std::map<int, std::map<int, bool>> fn; int moviendo = 0, maxMov = 0; bool bucle = false; bool pag = true;
    explicit Mundo(uint32_t ini = 0) : t(ini), t0(ini) {}
    void bombea() { Orden o; int n = 0; while (d.siguiente(t, o)) { r.push_back({t - t0, o}); if (o.esFuncion) fn[o.loco][o.funcion] = o.encendida; else { vel[o.loco] = o.velocidad; if (o.velocidad > vmax[o.loco]) vmax[o.loco] = o.velocidad; } if (++n > 200) { bucle = true; break; } }
        int m = 0; for (auto& p : vel) m += p.second > 0; if (m > maxMov) maxMov = m; }
    void corre(uint32_t ms, uint32_t paso = 10) { for (uint32_t k = 0; k < ms; k += paso) { if (pag) d.pagina(t); bombea(); t += paso; } }
};
static Plan plan(int n, bool turnos, uint32_t dur = 600) { Plan p{}; p.cantidad = n; p.porTurnos = turnos; p.marchaS = 20; p.paradaS = 5; p.duracionS = dur; p.sinPagina = false; for (int i = 0; i < n; ++i) p.trenes[i] = {uint16_t(10 + i), uint8_t(40 + 10 * i), i % 2 == 0, 0, 1, int8_t(i == 1 ? -1 : 2)}; return p; }
static int cuenta(const Mundo& m, int loco, int f, bool e) { int n = 0; for (auto& x : m.r) n += x.o.esFuncion && x.o.loco == loco && x.o.funcion == f && x.o.encendida == e; return n; }
int main() {
    { Plan p = plan(2, false); OK(Demo::valido(p), "plan valido"); auto q = p; q.cantidad = 0; bool a = Demo::valido(q); q = p; q.cantidad = 5; a |= Demo::valido(q); q = p; q.trenes[1].loco = 10; a |= Demo::valido(q); q = p; q.trenes[0].velocidad = 127; a |= Demo::valido(q); q = p; q.trenes[0].velocidad = 0; a |= Demo::valido(q); q = p; q.trenes[0].bocina = 29; a |= Demo::valido(q); q = p; q.trenes[0].luces = -2; a |= Demo::valido(q); q = p; q.marchaS = 9; a |= Demo::valido(q); q = p; q.paradaS = 2; a |= Demo::valido(q); q = p; q.duracionS = 59; a |= Demo::valido(q); q = p; q.duracionS = 7201; a |= Demo::valido(q); q = p; q.trenes[0].loco = 10000; a |= Demo::valido(q); OK(!a, "planes malos rechazados"); }
    for (uint32_t ini : {0u, 0xFFFFFFFFu - 20000u}) { Mundo m(ini); OK(m.d.empezar(plan(1, false), m.t, 5), "empieza"); OK(!m.d.empezar(plan(1, false), m.t, 5), "no empieza dos veces"); m.corre(120000);
        bool rampa = true, sentido = true, junta = true; int ant = 0; uint32_t ta = 0; int llega = 0, ceros = 0; for (auto& x : m.r) if (!x.o.esFuncion) { sentido &= x.o.adelante; if (x.o.velocidad > 40 || x.o.velocidad == ant) rampa = false; if (ant && x.t - ta < 390) junta = false; if (abs(x.o.velocidad - ant) > 6) rampa = false; llega += x.o.velocidad == 40; ceros += x.o.velocidad == 0; ant = x.o.velocidad; ta = x.t; }
        OK(rampa && sentido && junta && !m.bucle, "rampas suaves (rampa %d sentido %d cadencia %d bucle %d)", rampa, sentido, junta, m.bucle); OK(llega >= 3 && ceros >= 2, "llega a tope %d veces y para %d", llega, ceros);
        uint32_t pri = 0; for (auto& x : m.r) if (!x.o.esFuncion) { pri = x.t; break; } OK(pri >= 2900 && pri <= 3500, "arranca a los 3 s: %u", pri);
        OK(cuenta(m, 10, 0, true) == 1 && cuenta(m, 10, 1, true) == 1, "luces y motor una vez"); int e = cuenta(m, 10, 2, true), a = cuenta(m, 10, 2, false); OK(e >= 5 && e - a <= 1 && e - a >= 0, "bocina %d/%d", e, a);
        m.d.acabar(Fin::pedido, m.t); OK(m.d.acabando() && m.d.restanteS(m.t) == 0, "acabando"); m.corre(7000); OK(!m.d.activa() && m.d.fin() == Fin::pedido && m.vel[10] == 0 && !m.fn[10][1] && !m.fn[10][2] && m.fn[10][0], "acaba a 0, motor y bocina apagados, luces puestas"); size_t n = m.r.size(); m.corre(60000); OK(m.r.size() == n, "despues, silencio"); OK(m.d.empezar(plan(1, false), m.t, 9) && m.d.fin() == Fin::ninguno, "se puede repetir"); }
    { Mundo m; m.d.empezar(plan(3, true), 0, 7); m.corre(400000); OK(m.maxMov == 1 && m.vmax[10] == 40 && m.vmax[11] == 50 && m.vmax[12] == 60, "por turnos: de uno en uno (max %d)", m.maxMov); std::vector<int> or_; for (auto& x : m.r) if (!x.o.esFuncion && x.o.velocidad == 0) or_.push_back(x.o.loco); bool ok = or_.size() > 6; for (size_t i = 0; i < or_.size(); ++i) ok &= or_[i] == int(10 + i % 3); OK(ok, "orden de turnos (%zu)", or_.size());
        for (auto& x : m.r) if (!x.o.esFuncion && x.o.loco == 11 && x.o.adelante) { OK(false, "sentido del 11"); break; } }
    { Mundo m; m.d.empezar(plan(3, false), 0, 7); m.corre(60000); OK(m.maxMov == 3, "a la vez: %d", m.maxMov); m.corre(10); uint32_t p[3] = {}; for (auto& x : m.r) if (!x.o.esFuncion && !p[x.o.loco - 10]) p[x.o.loco - 10] = x.t; OK(p[1] - p[0] >= 1500 && p[1] - p[0] <= 2500 && p[2] - p[1] >= 1500, "escalonados %u %u %u", p[0], p[1], p[2]); }
    { Mundo m; m.d.empezar(plan(2, false, 60), 0, 3); OK(m.d.restanteS(500) == 60, "restan 60"); m.corre(59000); OK(m.d.activa() && !m.d.acabando(), "sigue a los 59 s"); m.corre(8500); OK(!m.d.activa() && m.d.fin() == Fin::tiempo && !m.vel[10] && !m.vel[11], "acaba por tiempo"); }
    { Mundo m; m.d.empezar(plan(2, false), 0, 3); m.corre(15000); m.pag = false; m.corre(4900); OK(!m.d.acabando(), "sin pagina 4,9 s, sigue"); m.corre(8000); OK(!m.d.activa() && m.d.fin() == Fin::pagina && !m.vel[10] && !m.vel[11], "sin pagina, para"); auto p = plan(1, false); p.sinPagina = true; Mundo n; n.pag = false; n.d.empezar(p, 0, 3); n.corre(100000); OK(n.d.activa(), "sinPagina sigue"); }
    { Mundo m; m.d.empezar(plan(2, false), 0, 3); m.corre(15000); size_t n = m.r.size(); m.d.cancelar(Fin::stop); m.corre(20000); OK(m.r.size() == n && !m.d.activa() && m.d.fin() == Fin::stop && !m.d.lleva(10), "cancelar: ni una orden mas"); m.d.cancelar(Fin::central); OK(m.d.fin() == Fin::stop, "motivo fijo"); }
    { Mundo m; m.d.empezar(plan(2, false), 0, 3); m.corre(15000); m.d.soltar(10, m.t); size_t n = m.r.size(); OK(!m.d.lleva(10) && m.d.lleva(11), "suelta el 10"); m.corre(100000); bool ok = true; for (size_t i = n; i < m.r.size(); ++i) ok &= m.r[i].o.loco != 10; OK(ok && m.r.size() > n, "nada mas para el 10"); m.d.soltar(11, m.t); m.corre(20); OK(!m.d.activa() && m.d.fin() == Fin::pedido, "sin trenes, acaba");
        Mundo k; k.d.empezar(plan(3, true), 0, 3); k.corre(15000); k.d.soltar(10, k.t); k.vel[10] = 0; k.corre(60000); OK(k.vmax[11] == 50 && k.maxMov == 1, "suelto en su turno, sigue el 11"); }
    { // a media aceleracion
        Mundo m; m.d.empezar(plan(1, false), 0, 3); m.corre(6000); int v = m.vel[10]; uint32_t t = m.t; m.d.acabar(Fin::pedido, m.t); m.corre(3000); m.d.acabar(Fin::stop, m.t); bool sube = false; int a = v; for (auto& x : m.r) if (!x.o.esFuncion && x.t > t) { sube |= x.o.velocidad > a; a = x.o.velocidad; } m.corre(4000); OK(v > 5 && v < 30 && !sube && !m.d.activa() && m.d.fin() == Fin::pedido && m.vel[10] == 0, "acabar acelerando desde %d", v); }
    // al azar: pasos irregulares, soltar, acabar; nunca por encima, ni por turnos dos a la vez, siempre acaba a 0
    { uint32_t z = 99; auto az = [&](uint32_t n) { z ^= z << 13; z ^= z >> 17; z ^= z << 5; return z % n; }; int fallo = 0, partidas = 3000; for (int k = 0; k < partidas; ++k) { Plan p = plan(1 + az(4), az(2), 60 + az(200)); p.marchaS = 10 + az(40); p.paradaS = 3 + az(20); p.sinPagina = true; for (size_t i = 0; i < p.cantidad; ++i) { p.trenes[i].velocidad = 1 + az(126); p.trenes[i].bocina = int(az(5)) - 1; } Mundo m(az(2) ? 0xFFFF0000u + az(60000) : az(100000)); m.pag = false; m.d.empezar(p, m.t, az(4)); std::map<int, bool> suelto; for (int q = 0; q < 60000 && m.d.activa(); ++q) { m.t += az(50) ? 2 + az(200) : az(3000); size_t n = m.r.size(); m.bombea(); std::map<int,int> marchas; for (size_t i = n; i < m.r.size(); ++i) { auto& o = m.r[i].o; if (suelto[o.loco]) ++fallo; if (!o.esFuncion && ++marchas[o.loco] > 1) ++fallo; } if (!az(3000)) { int l = 10 + az(4); m.d.soltar(l, m.t); suelto[l] = true; m.vel[l] = 0; } if (!az(6000)) m.d.acabar(Fin::pedido, m.t); }
            if (m.bucle || m.d.activa()) ++fallo; if (p.porTurnos && m.maxMov > 1) ++fallo; for (size_t i = 0; i < p.cantidad; ++i) { int l = p.trenes[i].loco; if (m.vmax[l] > p.trenes[i].velocidad || m.vel[l]) ++fallo; if (!suelto[l] && (m.fn[l][1] || (p.trenes[i].bocina > 1 && m.fn[l][p.trenes[i].bocina]))) ++fallo; } } OK(!fallo, "al azar: %d partidas, %d fallos", partidas, fallo); }
    printf(mal ? "%d MAL\n" : "Todo bien\n", mal); return mal ? 1 : 0;
}
