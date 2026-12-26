// Pruebas de lib/detectores. Los valores salen del protocolo LAN de Roco 1.13, apartados 7.1 y 10.1.
#include "detectores.hpp"
#include <cstdio>
using namespace detectores;
static int fallos = 0, total = 0;
static void ok(bool b, const char* n) { ++total; if (!b) { ++fallos; std::printf("FALLO: %s\n", n); } }
static z21::Event can(uint16_t red, uint16_t dir, uint8_t puerto, uint8_t tipo, uint16_t a, uint16_t b = 0) {
    z21::Event e{}; e.type = z21::EventType::canDetector; e.can = {red, dir, puerto, tipo, a, b}; return e;
}
static z21::Event rbus(uint8_t grupo, uint8_t modulo = 0, uint8_t bits = 0) {
    z21::Event e{}; e.type = z21::EventType::rbusData; e.rbus.group = grupo; e.rbus.occupancy[modulo] = bits; return e;
}
int main() {
    Tabla t; Modulo m[kMaxCan + kModulosRBus];
    ok(t.modulos(m, 36, 0) == 0, "vacia");
    z21::Event otro{}; otro.type = z21::EventType::status;
    ok(!t.evento(otro, 1), "evento ajeno");
    // Los siete estados
    struct { uint16_t v; bool o, v2; uint8_t s; } casos[] = {{0x0000,0,0,0},{0x0100,0,1,0},{0x1000,1,0,0},{0x1100,1,1,0},{0x1201,1,1,1},{0x1202,1,1,2},{0x1203,1,1,3}};
    for (auto& c : casos) {
        ok(t.evento(can(0xD123, 2, 7, 1, c.v), 100), "aceptado");
        ok(t.modulos(m, 36, 100) == 1, "un modulo");
        const Entrada& e = m[0].entradas[7];
        ok(e.conocida && e.ocupada == c.o && e.tension == c.v2 && e.sobrecarga == c.s, "estado CAN");
    }
    ok(m[0].origen == Origen::can && m[0].red == 0xD123 && m[0].direccion == 2 && m[0].visto == 100 && !m[0].entradas[0].conocida, "datos");
    // No válidos: puerto, tipo y valor desconocido no cambian nada ni crean módulos
    ok(!t.evento(can(0xD123, 2, 8, 1, 0), 200), "puerto 8");
    ok(!t.evento(can(0xD999, 5, 0, 2, 0), 200), "tipo 2");
    ok(!t.evento(can(0xD999, 5, 0, 1, 0x4321), 200), "valor raro");
    ok(!t.evento(can(0xD123, 2, 7, 1, 0x1204), 200), "sobrecarga 4 no existe");
    ok(t.modulos(m, 36, 200) == 1 && m[0].entradas[7].sobrecarga == 3 && m[0].visto == 100, "sin cambios");
    // RailCom: se guardan las dos primeras sin los bits de sentido; el resto de la lista se acepta sin guardar
    ok(t.evento(can(0xD123, 2, 7, 0x11, 0x8000 | 12, 0xC000 | 9999), 300), "railcom");
    t.modulos(m, 36, 300); ok(m[0].entradas[7].locos[0] == 12 && m[0].entradas[7].locos[1] == 9999, "locos");
    ok(t.evento(can(0xD123, 2, 7, 0x12, 55, 0), 301), "railcom 2");
    t.modulos(m, 36, 301); ok(m[0].entradas[7].locos[0] == 12, "0x12 no pisa");
    t.evento(can(0xD123, 2, 3, 0x11, 10, 0), 302); t.modulos(m, 36, 302);
    ok(m[0].entradas[3].locos[0] == 10 && !m[0].entradas[3].conocida, "railcom no da por conocida la ocupacion");
    t.evento(can(0xD123, 2, 7, 0x11, 0, 0), 303); t.modulos(m, 36, 303); ok(m[0].entradas[7].locos[0] == 0, "lista vacia");
    t.evento(can(0xD123, 2, 7, 0x11, 12, 0), 304); t.evento(can(0xD123, 2, 7, 1, 0x0100), 305); t.modulos(m, 36, 305);
    ok(m[0].entradas[7].locos[0] == 0, "al quedar libre se olvida la loco");
    // Cambio de dirección del mismo detector, y dos con la misma dirección
    t.evento(can(0xD123, 4, 7, 1, 0x1100), 400); ok(t.modulos(m, 36, 400) == 1 && m[0].direccion == 4, "cambia direccion");
    t.evento(can(0xD050, 4, 0, 1, 0x1100), 400); t.evento(can(0xD777, 1, 0, 1, 0), 400);
    ok(t.modulos(m, 36, 400) == 3 && m[0].direccion == 1 && m[1].red == 0xD050 && m[2].red == 0xD123, "orden");
    ok(t.modulos(m, 2, 400) == 2, "respeta el maximo"); ok(t.modulos(m, 0, 400) == 0, "maximo 0");
    // Caducidad, también al dar la vuelta el reloj
    t.modulos(m, 36, 400 + 29999); ok(!m[0].caducado, "aun no"); t.modulos(m, 36, 400 + 30000); ok(m[0].caducado, "caducado");
    Tabla r; r.evento(can(1, 1, 0, 1, 0), 0xFFFFFF00u); r.modulos(m, 36, 100); ok(!m[0].caducado, "vuelta del reloj");
    // R-Bus: un módulo que nunca ha tenido nada ocupado no sale (la Z21 no dice si existe)
    Tabla b; ok(b.evento(rbus(0), 10), "rbus aceptado"); ok(b.modulos(m, 36, 10) == 0, "todo a cero no sale");
    ok(!b.evento(rbus(2, 0, 1), 10), "grupo 2");
    ok(b.evento(rbus(1, 2, 0xC5), 20), "grupo 1");   // ejemplo del documento: módulo 13, contactos 8, 7, 3 y 1
    ok(b.modulos(m, 36, 20) == 1 && m[0].origen == Origen::rbus && m[0].direccion == 13 && m[0].red == 0 && m[0].visto == 20, "modulo 13");
    bool bien = true; for (int i = 0; i < 8; ++i) bien &= m[0].entradas[i].conocida && m[0].entradas[i].ocupada == ((0xC5 >> i) & 1) && !m[0].entradas[i].tension;
    ok(bien, "contactos");
    b.evento(rbus(1), 30); ok(b.modulos(m, 36, 30) == 1 && !m[0].entradas[0].ocupada && m[0].visto == 30, "sigue saliendo libre");
    // El mismo detector por CAN tapa su copia del R-Bus; si el CAN caduca, vuelve a verse la copia
    b.evento(can(0xD001, 13, 0, 1, 0x1100), 40); b.evento(rbus(1, 2, 1), 40);
    ok(b.modulos(m, 36, 40) == 1 && m[0].origen == Origen::can, "manda el CAN");
    b.evento(rbus(1, 2, 1), 30040); ok(b.modulos(m, 36, 30040) == 2 && m[0].caducado && m[1].origen == Origen::rbus && !m[1].caducado, "copia si el CAN calla");
    // Al cambiarle el número, no queda un detector fantasma por el R-Bus en el número viejo
    Tabla f; f.evento(can(0xD001, 1, 0, 1, 0x1100), 10); f.evento(rbus(0, 0, 1), 10); f.evento(can(0xD001, 2, 0, 1, 0x1100), 20); f.evento(rbus(0, 1, 1), 21);
    ok(f.modulos(m, 36, 30) == 1 && m[0].direccion == 2, "sin fantasma");
    // Tabla llena: no se rompe ni echa a los que ya están; un caducado sí deja su sitio
    Tabla l; for (int i = 0; i < 16; ++i) ok(l.evento(can(100 + i, 1 + i, 0, 1, 0), i), "llenar");
    ok(!l.evento(can(500, 50, 0, 1, 0), 20), "no cabe"); ok(l.modulos(m, 36, 20) == 16, "siguen 16");
    ok(l.evento(can(500, 50, 0, 1, 0x1100), 30000), "ocupa el sitio del caducado");
    size_t n = l.modulos(m, 36, 30000); bool esta = false, viejo = false; for (size_t i = 0; i < n; ++i) { esta |= m[i].red == 500; viejo |= m[i].red == 100; }
    ok(n == 16 && esta && !viejo, "sustituido el mas antiguo");
    for (size_t i = 0; i < n; ++i) if (m[i].red == 500) { bool limpio = true; for (int k = 1; k < 8; ++k) limpio &= !m[i].entradas[k].conocida; ok(limpio, "sitio limpio"); }
    l.borrar(); ok(l.modulos(m, 36, 30000) == 0, "borrar");
    std::printf("%d de %d bien\n", total - fallos, total); return fallos != 0;
}
