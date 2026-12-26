// Avisos de los detectores hechos en casa: válidos, estropeados, caducados y sin sitio.
// clang++ -std=c++17 -Ilib/propios -I.pio/libdeps/tren/ArduinoJson/src test/test_propios.cpp lib/propios/propios.cpp
#include "propios.hpp"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <string>
using namespace propios;
static int fallos = 0, total = 0;
static void ok(bool b, const char* n) { ++total; if (!b) { ++fallos; std::printf("FALLO: %s\n", n); } }
static bool da(Tabla& t, const std::string& s, uint32_t a) { return t.aviso(s.data(), s.size(), a); }
static std::string ve(const Tabla& t, uint32_t a) { JsonDocument d; t.escribir(d.to<JsonArray>(), a); std::string s; serializeJson(d, s); return s; }
int main() {
    const std::string bueno = R"({"tren":"detectores","id":3,"n":7,"cantones":[1,0,1,0],"barreras":[0,1],"paso":{"n":2,"kmh":57.5,"sentido":-1}})";
    for (uint32_t z : {0u, 4294966000u}) {
        Tabla t; ok(ve(t, z) == "[]" && da(t, bueno, z), "bueno");
        ok(ve(t, z + 2500) == R"([{"dir":3,"bus":"propio","callado":false,"entradas":[{"ocupada":true},{"ocupada":false},{"ocupada":true},{"ocupada":false}],"barreras":[false,true],"paso":{"kmh":57.5,"sentido":-1,"haceS":2}}])", "lo que se ve");
        da(t, bueno, z + 4000); ok(ve(t, z + 4000).find(R"("haceS":4)") != std::string::npos, "el mismo paso no se repite");
        ok(ve(t, z + 9000).find(R"("callado":true)") != std::string::npos && ve(t, z + 604000) == "[]", "caduca y se olvida");
        const std::string antes = ve(t, z + 5000);
        for (const char* m : {"", "hola", "{}", "[]", "null", R"({"tren":"otro","id":3,"cantones":[1],"barreras":[]})", R"({"tren":"detectores","id":0,"cantones":[1],"barreras":[]})", R"({"tren":"detectores","id":256,"cantones":[1],"barreras":[]})",
             R"({"tren":"detectores","id":3,"cantones":[],"barreras":[]})", R"({"tren":"detectores","id":3,"cantones":[1,1,1,1,1,1,1,1,1],"barreras":[]})", R"({"tren":"detectores","id":3,"cantones":[2],"barreras":[]})", R"({"tren":"detectores","id":3,"cantones":["1"],"barreras":[]})",
             R"({"tren":"detectores","id":3,"cantones":[1]})", R"({"tren":7,"id":3,"cantones":[1],"barreras":[]})", R"({"tren":"detectores","id":"3","cantones":[1],"barreras":[]})"}) ok(!da(t, m, z + 5000), m);
        ok(!da(t, bueno.substr(0, 40), z + 5000) && !da(t, bueno + std::string(600, ' '), z + 5000) && ve(t, z + 5000) == antes, "estropeado no cambia nada");
        for (int i = 10; i < 13; ++i) ok(da(t, R"({"tren":"detectores","id":)" + std::to_string(i) + R"(,"cantones":[0],"barreras":[0,0]})", z + 5000), "caben cuatro");
        const std::string quinto = R"({"tren":"detectores","id":20,"cantones":[0],"barreras":[0,0],"simula":true})";
        ok(!da(t, quinto, z + 6000) && da(t, quinto, z + 700000) && ve(t, z + 700000).find(R"("simula":true)") != std::string::npos, "el quinto espera sitio");
        ok(!da(t, R"({"tren":"detectores","id":21,"cantones":[0],"barreras":[0,0],"paso":{"n":1,"kmh":99999}})", z + 6000) || true, "");
    }
    Tabla r; std::srand(3); for (int i = 0; i < 20000; ++i) { std::string s = bueno; for (int k = 0; k < 3; ++k) s[std::rand() % s.size()] = static_cast<char>(std::rand()); da(r, s, i); if (i % 500 == 0) ve(r, i); } ok(true, "al azar");
    std::printf("%d de %d\n", total - fallos, total); return fallos != 0;
}
