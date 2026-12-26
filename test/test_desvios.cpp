// Pruebas de lib/desvios: órdenes de una en una, bobinas siempre sueltas y posición según la central.
#include "desvios.hpp"
#include <cstdio>
#include <cstdlib>
using namespace desvios;
static int fallos = 0, total = 0;
static void ok(bool b, const char* n) { ++total; if (!b) { ++fallos; std::printf("FALLO: %s\n", n); } }
static bool es(Accion a, Tipo t, uint16_t d = 0, uint8_t s = 0) { return a.tipo == t && (t == Tipo::nada || (a.direccion == d && (t == Tipo::consulta || a.salida == s))); }

static void basico(uint32_t t0) {
    Desvios d;
    ok(!d.ocupada() && d.pendientes() == 0 && es(d.siguiente(t0), Tipo::nada), "vacia");
    ok(!d.pedir(0, 0) && !d.pedir(2049, 0) && !d.pedir(5, 2) && !d.ocupada(), "no validos");
    ok(d.pedir(1, 1) && d.pedir(2048, 0) && d.pendientes() == 2 && d.ocupada(), "dos ordenes");
    ok(es(d.siguiente(t0), Tipo::activa, 1, 1), "activa el primero");
    ok(d.pendientes() == 2, "sigue contando el activo");
    ok(es(d.siguiente(t0 + 149), Tipo::nada), "pulso sin acabar");
    ok(es(d.siguiente(t0 + 150), Tipo::suelta, 1, 1), "suelta");
    ok(es(d.siguiente(t0 + 199), Tipo::nada), "aun no repite");
    ok(d.pendientes() == 2, "falta la segunda suelta");
    ok(es(d.siguiente(t0 + 200), Tipo::suelta, 1, 1), "suelta otra vez");
    ok(d.pendientes() == 1 && d.ocupada(), "queda uno");
    ok(es(d.siguiente(t0 + 399), Tipo::nada), "pausa");
    ok(es(d.siguiente(t0 + 400), Tipo::activa, 2048, 0), "activa el segundo");
    // Una vuelta tardía suelta igual, y la pausa cuenta desde la suelta real.
    ok(es(d.siguiente(t0 + 5000), Tipo::suelta, 2048, 0), "suelta tarde");
    ok(es(d.siguiente(t0 + 5050), Tipo::suelta, 2048, 0), "segunda suelta");
    ok(d.pendientes() == 0 && d.ocupada(), "pausa final");
    ok(es(d.siguiente(t0 + 5250), Tipo::nada) && !d.ocupada(), "libre");
    ok(d.pedir(9, 0) && es(d.siguiente(t0 + 5251), Tipo::activa, 9, 0), "vuelve a empezar");
}

int main() {
    basico(0); basico(1000); basico(0xFFFFFFFFu - 300);   // también con el reloj dando la vuelta
    {   // Repetir una dirección: se quita la vieja y la nueva va al final. La que está en marcha no se toca.
        Desvios d; d.pedir(7, 1); d.pedir(8, 0); d.pedir(9, 0);
        ok(es(d.siguiente(10), Tipo::activa, 7, 1), "en marcha");
        ok(d.pedir(8, 1) && d.pedir(7, 0) && d.pendientes() == 4, "cola 9 8 7");
        uint16_t orden[3] = {}; uint8_t sal[3] = {}; int n = 0;
        for (uint32_t t = 11; t < 5000; ++t) { Accion a = d.siguiente(t); if (a.tipo == Tipo::activa && n < 3) { orden[n] = a.direccion; sal[n++] = a.salida; } }
        ok(n == 3 && orden[0] == 9 && orden[1] == 8 && orden[2] == 7 && sal[1] == 1 && sal[2] == 0, "orden final");
    }
    {   // Cola llena
        Desvios d; bool b = true; for (size_t i = 1; i <= kMaxCola; ++i) b = b && d.pedir(uint16_t(i), 0);
        ok(b && !d.pedir(100, 0) && d.pendientes() == kMaxCola, "llena");
        ok(d.pedir(5, 1) && d.pendientes() == kMaxCola, "llena, pero repetida cabe");
        ok(!d.pedir(5, 2) && d.pendientes() == kMaxCola, "un dato malo no quita la vieja");
    }
    {   // Vaciar: la bobina activada se suelta dos veces y nada más se mueve.
        Desvios d; d.pedir(1, 0); d.pedir(2, 0); d.siguiente(0); d.vaciar();
        ok(d.pendientes() == 1 && d.ocupada(), "queda la activa");
        ok(es(d.siguiente(150), Tipo::suelta, 1, 0) && es(d.siguiente(200), Tipo::suelta, 1, 0), "se suelta");
        bool nada = true, pregunta = false; for (uint32_t t = 201; t < 2000; ++t) { Accion a = d.siguiente(t); nada = nada && (a.tipo == Tipo::nada || es(a, Tipo::consulta, 1)); pregunta = pregunta || a.tipo == Tipo::consulta; }
        ok(nada && pregunta && !d.ocupada(), "nada mas se mueve, y pregunta como ha quedado");
        d.pedir(3, 0); d.vaciar(); ok(!d.ocupada() && d.pendientes() == 0, "vaciar sin empezar");
    }
    {   // Posiciones
        Desvios d; d.aviso(3, 1); ok(d.posicion(3) == kSinDatos, "no vigilada");
        ok(d.vigilar(3) && d.vigilar(3) && d.vigilar(4) && !d.vigilar(0) && !d.vigilar(2049), "vigilar");
        ok(!d.ocupada(), "consultar no es estar ocupada");
        ok(es(d.siguiente(0), Tipo::consulta, 3), "pregunta 3");
        ok(es(d.siguiente(59), Tipo::nada), "espera");
        ok(es(d.siguiente(60), Tipo::consulta, 4), "pregunta 4");
        ok(es(d.siguiente(1000), Tipo::nada), "no insiste enseguida");
        d.aviso(3, 1); d.aviso(4, 0);
        ok(d.posicion(3) == 0 && d.posicion(4) == kSinDatos, "salida 0 y nunca movido");
        bool nada = true; for (uint32_t t = 1001; t < 20000; t += 7) nada = nada && d.siguiente(t).tipo == Tipo::nada;
        ok(nada, "contestadas las dos: no pregunta mas");
        d.aviso(3, 2); ok(d.posicion(3) == 1, "aviso espontaneo");
        d.aviso(3, 3); ok(d.posicion(3) == kSinDatos, "no valido");
        d.aviso(3, 2); d.aviso(3, 0); ok(d.posicion(3) == kSinDatos, "nunca movido borra");
    }
    {   // Sin respuesta, vuelve a preguntar a los 5 s
        Desvios d; d.vigilar(6); ok(es(d.siguiente(100), Tipo::consulta, 6), "primera");
        ok(es(d.siguiente(5099), Tipo::nada) && es(d.siguiente(5100), Tipo::consulta, 6), "reintento");
    }
    {   // Después de mover, entra en la tabla, no da por buena la posición y pregunta tras la segunda suelta.
        Desvios d; d.pedir(7, 1); d.siguiente(0); ok(d.posicion(7) == kSinDatos, "sin confirmar");
        d.siguiente(150); ok(es(d.siguiente(200), Tipo::suelta, 7, 1), "segunda");
        Accion a{}; uint32_t t = 201; for (; t < 1000 && a.tipo == Tipo::nada; ++t) a = d.siguiente(t);
        ok(es(a, Tipo::consulta, 7), "confirma"); d.aviso(7, 2); ok(d.posicion(7) == 1, "confirmada");
        // Al volver a moverlo, la posición vieja deja de valer desde que se activa.
        d.pedir(7, 0); ok(d.posicion(7) == 1, "en cola aun vale"); d.siguiente(2000);
        ok(d.posicion(7) == kSinDatos, "moviendose no se sabe");
        d.aviso(7, 1); ok(d.posicion(7) == 0, "la central ya lo dice");
    }
    {   // Las órdenes van antes que las consultas y no se pregunta con una bobina activada.
        Desvios d; for (uint16_t i = 1; i <= 10; ++i) d.vigilar(i); d.pedir(20, 0);
        ok(es(d.siguiente(0), Tipo::activa, 20, 0), "orden primero");
        bool nada = true; for (uint32_t t = 1; t < 150; ++t) nada = nada && d.siguiente(t).tipo == Tipo::nada;
        ok(nada && es(d.siguiente(150), Tipo::suelta, 20, 0), "sin consultas con la bobina activada");
    }
    {   // Olvidar
        Desvios d; d.vigilar(3); d.siguiente(0); d.aviso(3, 2); d.olvidar();
        ok(d.posicion(3) == kSinDatos && es(d.siguiente(100), Tipo::consulta, 3), "olvida y pregunta");
    }
    {   // Tabla llena: se puede seguir moviendo
        Desvios d; bool b = true; for (size_t i = 1; i <= kMaxTabla; ++i) b = b && d.vigilar(uint16_t(i));
        ok(b && !d.vigilar(500) && d.pedir(500, 1) && es(d.siguiente(0), Tipo::activa, 500, 1) && d.posicion(500) == kSinDatos, "tabla llena");
    }
    {   // Al azar: nunca dos bobinas a la vez, ninguna más de 170 ms, y todas se sueltan dos veces.
        std::srand(4); bool bien = true;
        for (int r = 0; r < 300; ++r) {
            Desvios d; uint16_t act = 0; uint8_t sal = 0; int sueltas = 2; uint32_t desde = 0, t = uint32_t(std::rand()) * 7u;
            for (int k = 0; k < 4000; ++k) {
                t += 1 + std::rand() % 10;
                if (std::rand() % 40 == 0) d.pedir(1 + std::rand() % 12, std::rand() % 2);
                if (std::rand() % 400 == 0) d.vaciar();
                if (std::rand() % 50 == 0) d.vigilar(1 + std::rand() % 12);
                if (std::rand() % 50 == 0) d.aviso(1 + std::rand() % 12, std::rand() % 4);
                Accion a = d.siguiente(t);
                if (a.tipo == Tipo::activa) { bien = bien && sueltas == 2; act = a.direccion; sal = a.salida; sueltas = 0; desde = t; }
                if (a.tipo == Tipo::suelta) { bien = bien && a.direccion == act && a.salida == sal && sueltas < 2 && (sueltas || t - desde <= 170); ++sueltas; }
                if (a.tipo == Tipo::consulta) bien = bien && sueltas != 0;
            }
        }
        ok(bien, "al azar");
    }
    std::printf("%d de %d\n", total - fallos, total);
    return fallos ? 1 : 0;
}
