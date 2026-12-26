// La demo con los mandos de verdad y la Z21 simulada de verifica_mandos.cpp (pierde y retrasa paquetes):
// g++ -std=c++17 -O2 -Ilib/demo -Ilib/mandos -Ilib/z21 test/verifica_demo.cpp lib/demo/demo.cpp lib/mandos/mandos.cpp lib/z21/z21.cpp -o /tmp/v && /tmp/v
#define main otra_main
#include "verifica_mandos.cpp"
#undef main
#include <conductor.hpp>
static int arrancadas = 0, vueltas = 0, porFin[8] = {};
static void demoPartida(int semilla) {
    az.seed(semilla); Mandos m; Z21 z; z.perdida = al(0, 2) ? al(0, 20) : 0; demo::Conductor c; uint32_t t0 = al(0, 2) ? al(0, 1 << 30) : 0xFFFFFFFFu - al(0, 60000), t = t0, ultima = t, latA = t; bool pagina = true, movido = false; uint32_t nA = 0; int tope[3];
    const uint16_t dirs[3] = {10, 11, 12}; const uint32_t A = 77; demo::Plan p{}; p.cantidad = al(1, 3); p.porTurnos = al(0, 1); p.marchaS = 10 + al(0, 10); p.paradaS = 3 + al(0, 5); p.duracionS = 60 + al(0, 60); p.sinPagina = al(0, 1);
    for (size_t i = 0; i < p.cantidad; ++i) { tope[i] = al(5, 126); p.trenes[i] = {dirs[i], (uint8_t)tope[i], (bool)al(0, 1), 0, (int8_t)(al(0, 1) ? 1 : -1), (int8_t)(al(0, 1) ? 2 : -1)}; }
    bool ajena = false, mal = false; int manual = -1;
    auto paso = [&](uint32_t ms) { for (uint32_t k = 0; k < ms; ++k, ++t) {
        for (size_t i = 0; i < z.cola.size();) { if ((int32_t)(t - z.cola[i].t) >= 0) { auto e = z.cola[i].e; z.cola.erase(z.cola.begin() + i); m.evento(e, t); ultima = t; } else ++i; }
        if (t % 500 == 0) z.estado(t);
        bool resp = t - ultima < 3000; m.centralDisponible(resp, t);
        if (pagina && t % 1000 == 0) c.pagina(t);
        if (t - latA >= 700) { latA = t; m.latido(A, dirs, 3, t); }
        c.avanzar(m, resp, !m.detenida(), t);
        z21::Packet q; if (m.siguiente(t, q)) { const uint8_t* d = q.data + 4; if (d[0] == 0xE4 && d[1] == 0x13 && (d[4] & 0x7F) > 1 && m.detenida()) mal = true; z.recibe(t, q); }
        int mueve = 0; for (size_t i = 0; i < p.cantidad; ++i) { auto& l = z.l[dirs[i]]; if (l.v) { movido = true; ++mueve; } if (l.v > tope[i] && (int)i != manual) mal = true; if (l.v && l.ad != p.trenes[i].adelante && (int)i != manual) mal = true; }
        if (p.porTurnos && mueve > 1 && !ajena) mal = true; } };
    paso(3500); EXIGE(c.empezar(p, t, semilla), "no empieza"); EXIGE(!c.empezar(p, t, 1), "empieza dos veces");
    paso(al(8000, 50000)); if (movido) ++arrancadas; EXIGE(!mal, "por encima, al reves, dos a la vez o marcha con stop");
    if (!c.activa()) { ++porFin[(int)c.fin()]; paso(8000); EXIGE(!z.rueda(), "acabada (%d) y algo rueda", (int)c.fin()); return; }
    int que = al(0, 6);
    if (que == 0) { m.stop(t); paso(3000); EXIGE(!c.activa() && c.fin() == demo::Fin::stop && !z.rueda(), "stop"); for (int i = 0; i < 8 && m.detenida(); ++i) { m.reanudar(t); paso(1500); } paso(20000); EXIGE(!z.rueda() && !c.activa(), "arranca sola tras reanudar"); }
    else if (que == 1) { z.estop = true; z.tipo(t, z21::EventType::stopped); for (auto& x : z.l) (void)x; paso(5000); EXIGE(!c.activa() && !z.rueda(), "stop desde la central"); }
    else if (que == 2) { z.viva = false; z.cola.clear(); paso(9000); EXIGE(!c.activa() && c.fin() == demo::Fin::central, "central perdida %d", (int)c.fin()); z.viva = true; paso(9000); EXIGE(!z.rueda(), "rueda tras volver la central"); }
    else if (que == 3) { pagina = false; paso(5000 + 7500 + 4000); if (!p.sinPagina) EXIGE(!c.activa() && !z.rueda(), "sin pagina sigue"); }
    else if (que == 4) { c.acabar(t); paso(10000); EXIGE(!c.activa() && !z.rueda(), "acabar"); }
    else if (que == 5) { // alguien coge el primero desde otra página y lo para: la demo no lo vuelve a mover
        Vista v{}; m.vista(10, v); if (m.conducir(A, ++nA, 10, 0, v.adelante, t) == Resultado::ok) c.manual(10, t); manual = 0; ajena = true; paso(6000); for (int k = 0; k < 40; ++k) { paso(500); EXIGE(z.l[10].v == 0, "la demo mueve el que paro la persona"); } c.acabar(t); paso(10000); EXIGE(!z.rueda(), "acabar tras coger uno"); }
    else { // el mando de la Z21 para uno que iba en marcha
        int k = -1; for (size_t i = 0; i < p.cantidad; ++i) if (z.l[dirs[i]].v) k = i; if (k >= 0 && z.perdida == 0) { demo::Vista g{}; for (int e = 0; e < 60 && !(c.guion().vista(k, g) && g.fase == demo::Fase::marcha); ++e) paso(500); if (g.fase == demo::Fase::marcha) { paso(1500); c.guion().vista(k, g); if (g.fase == demo::Fase::marcha) { ++vueltas; z.l[dirs[k]].v = 0; z.info(t, dirs[k]); ajena = true; paso(4000); for (int q = 0; q < 30; ++q) { paso(500); EXIGE(z.l[dirs[k]].v == 0, "vuelve a mover el que paro el mando de la Z21"); } } } } }
    EXIGE(!mal, "por encima, al reves, dos a la vez o marcha con stop (fin)"); ++porFin[(int)c.fin()];
    paso(130000 > (int)(p.duracionS * 1000) ? p.duracionS * 1000 + 9000 : 1); EXIGE(!c.activa() && !z.rueda(), "no acaba por tiempo");
}
int main(int c, char** a) { const int total = c > 1 ? atoi(a[1]) : 300, desde = c > 2 ? atoi(a[2]) : 1; /* partidas y primera semilla */ for (int i = desde; i < desde + total; ++i) demoPartida(i); printf("demo: %d partidas, %d con trenes en marcha, %d con el mando de la Z21, fines", total, arrancadas, vueltas); for (int x : porFin) printf(" %d", x); printf(", %d fallos\n", fallos); return fallos != 0; }
