// Comprobación independiente de los tests del encargo: bytes sacados a mano del documento oficial 1.13.
#include "z21.hpp"
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace z21;
static int fallos = 0, total = 0;
static void ok(bool b, const char* n) { ++total; if (!b) { ++fallos; std::printf("FALLO: %s\n", n); } }
// Trama X-BUS: pone longitud, cabecera 0x40 y XOR.
static size_t xbus(uint8_t* o, std::initializer_list<int> d) {
    size_t n = 4; uint8_t x = 0;
    for (int v : d) { o[n++] = uint8_t(v); x ^= uint8_t(v); }
    o[n++] = x; o[0] = uint8_t(n); o[1] = 0; o[2] = 0x40; o[3] = 0; return n;
}
static void igual(const Packet& p, std::initializer_list<int> d, const char* n) {
    uint8_t e[40]; size_t s = xbus(e, d);
    bool b = p.size == s && !std::memcmp(p.data, e, s);
    ok(b, n);
    if (!b) { for (int i = 0; i < p.size; ++i) std::printf("%02X ", p.data[i]); std::printf("<> "); for (size_t i = 0; i < s; ++i) std::printf("%02X ", e[i]); std::puts(""); }
}
int main() {
    igual(setLocoDrive(3, SpeedSteps::k128, 50, true), {0xE4, 0x13, 0, 3, 0xB3}, "128 p50");
    igual(setLocoDrive(128, SpeedSteps::k128, 1, true), {0xE4, 0x13, 0xC0, 0x80, 0x82}, "128 p1 dir larga");
    igual(setLocoDrive(9999, SpeedSteps::k128, 126, false), {0xE4, 0x13, 0xE7, 0x0F, 0x7F}, "128 p126");
    igual(setLocoDrive(127, SpeedSteps::k128, 0, true), {0xE4, 0x13, 0, 0x7F, 0x80}, "128 parada");
    igual(setLocoDrive(3, SpeedSteps::k14, 14, true), {0xE4, 0x10, 0, 3, 0x8F}, "14 p14");
    igual(setLocoDrive(3, SpeedSteps::k28, 1, true), {0xE4, 0x12, 0, 3, 0x82}, "28 p1");
    igual(setLocoDrive(3, SpeedSteps::k28, 2, true), {0xE4, 0x12, 0, 3, 0x92}, "28 p2");
    igual(setLocoDrive(3, SpeedSteps::k28, 3, true), {0xE4, 0x12, 0, 3, 0x83}, "28 p3");
    igual(setLocoDrive(3, SpeedSteps::k28, 28, false), {0xE4, 0x12, 0, 3, 0x1F}, "28 p28");
    igual(locoEmergencyStop(3, SpeedSteps::k128, true), {0xE4, 0x13, 0, 3, 0x81}, "emergencia");
    igual(setLocoFunction(3, 0, FunctionAction::on), {0xE4, 0xF8, 0, 3, 0x40}, "F0 on");
    igual(setLocoFunction(200, 28, FunctionAction::toggle), {0xE4, 0xF8, 0xC0, 0xC8, 0x9C}, "F28 alternar");
    igual(getLocoInfo(200), {0xE3, 0xF0, 0xC0, 0xC8}, "info loco");
    igual(setTurnout(24, 1, true, true), {0x53, 0, 24, 0xA9}, "desvio 25 A2 (ejemplo del documento)");
    igual(setTurnout(24, 0, false, false), {0x53, 0, 24, 0x80}, "desvio desactivar");
    igual(getTurnoutInfo(300), {0x43, 1, 44}, "info desvio");
    { // Detectores (7.2 y 10.1): tramas copiadas del documento
        Packet p = getCanDetector(); const uint8_t c[] = {7, 0, 0xC4, 0, 0, 0, 0xD0}; ok(p.size == 7 && !std::memcmp(p.data, c, 7), "pedir CAN");
        p = getRBus(1); const uint8_t r[] = {5, 0, 0x81, 0, 1}; ok(p.size == 5 && !std::memcmp(p.data, r, 5), "pedir R-Bus"); ok(getRBus(2).size == 0, "grupo malo");
        ok(kFlagCanDetector == 0x80000u, "aviso CAN");
        const uint8_t d[] = {14, 0, 0xC4, 0, 0x23, 0xD1, 2, 0, 7, 1, 0x02, 0x12, 0x34, 0x56}; Decoder q(d, 14); Event v{};
        ok(q.next(v) && v.type == EventType::canDetector && v.can.networkId == 0xD123 && v.can.address == 2 && v.can.port == 7 && v.can.type == 1 && v.can.value1 == 0x1202 && v.can.value2 == 0x5634 && !q.next(v) && !q.error(), "leer CAN");
        const uint8_t k[] = {13, 0, 0xC4, 0, 0x23, 0xD1, 2, 0, 7, 1, 0, 0, 0}; Decoder w(k, 13); ok(w.next(v) && v.type == EventType::unknown, "CAN corto");
    }
    igual(readCv(1), {0x23, 0x11, 0, 0}, "leer CV1");
    igual(readCv(1024), {0x23, 0x11, 3, 0xFF}, "leer CV1024");
    igual(writeCv(29, 6), {0x24, 0x12, 0, 28, 6}, "escribir CV29");
    igual(pomReadCvByte(3, 29), {0xE6, 0x30, 0, 3, 0xE4, 28, 0}, "POM leer");
    igual(pomWriteCvByte(200, 300, 7), {0xE6, 0x30, 0xC0, 0xC8, 0xED, 43, 7}, "POM escribir");
    igual(getFirmwareVersion(), {0xF1, 0x0A}, "firmware");

    uint8_t b[128]; size_t n = 0; Event e;
    n += xbus(b + n, {0xEF, 0x00, 0x03, 0x0C, 0xB3, 0x1F, 0x01, 0x80, 0x02, 0x04});  // F0-F4, F5, F20, F22, F31
    n += xbus(b + n, {0xEF, 0xC0, 0xC8, 0x02, 0x12, 0x10, 0, 0, 0});                 // firmware viejo, 28 pasos
    const uint8_t ss[] = {0x14,0,0x84,0, 0xF6,0xFF, 10,0, 0x2C,1, 35,0, 0x50,0x46, 0x80,0x3E, 2, 8, 0, 0};
    std::memcpy(b + n, ss, sizeof ss); n += sizeof ss;
    const uint8_t rb[] = {0x0F,0,0x80,0, 1, 5,0,0,0,0,0,0,0,0,0xA0};
    std::memcpy(b + n, rb, sizeof rb); n += sizeof rb;
    n += xbus(b + n, {0x64, 0x14, 0, 28, 6});
    n += xbus(b + n, {0x61, 0x08});
    n += xbus(b + n, {0x43, 0, 24, 2});
    Decoder d(b, n);
    ok(d.next(e) && e.type == EventType::locoInfo && e.loco.address == 3 && e.loco.busy && e.loco.steps == SpeedSteps::k128
       && e.loco.step == 50 && e.loco.forward && !e.loco.emergencyStop
       && e.loco.functions == (0x3Fu | 1u << 20 | 1u << 22 | 1u << 31), "loco nueva");
    ok(d.next(e) && e.type == EventType::locoInfo && e.loco.address == 200 && e.loco.steps == SpeedSteps::k28 && e.loco.step == 2
       && !e.loco.forward && !e.loco.busy && e.loco.functions == 1u, "loco vieja");
    ok(d.next(e) && e.type == EventType::systemState && e.system.mainCurrentmA == -10 && e.system.filteredMainCurrentmA == 300
       && e.system.temperatureC == 35 && e.system.supplyVoltagemV == 18000 && e.system.trackVoltagemV == 16000
       && e.system.centralState == 2 && e.system.centralStateEx == 8, "estado");
    ok(d.next(e) && e.type == EventType::rbusData && e.rbus.group == 1 && e.rbus.occupancy[0] == 5 && e.rbus.occupancy[9] == 0xA0, "rbus");
    ok(d.next(e) && e.type == EventType::cvResult && e.cv.cv == 29 && e.cv.value == 6, "cv");
    ok(d.next(e) && e.type == EventType::shortCircuit, "cortocircuito");
    ok(d.next(e) && e.type == EventType::turnoutInfo && e.turnout.address == 24 && e.turnout.state == 2, "desvio");
    ok(!d.next(e) && !d.error(), "fin limpio");
    std::printf("%d de %d bien\n", total - fallos, total);
    return fallos != 0;
}
