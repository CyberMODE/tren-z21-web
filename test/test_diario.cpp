// Pruebas de lib/diario: orden, desborde, basura al encender, fechas y textos raros.
#include "diario.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
using namespace diario;
static int fallos = 0, total = 0;
static void ok(bool b, const char* n) { ++total; if (!b) { ++fallos; std::printf("FALLO: %s\n", n); } }
static std::string todo(const Memoria& m) { static char b[kMaxTodo + 1]; const size_t n = escribir(m, b, sizeof b); if (std::strlen(b) != n) return "largo"; return b; }
static bool utf8(const std::string& s) {
    for (size_t i = 0; i < s.size();) { const unsigned char c = s[i]; const size_t n = c < 0x80 ? 1 : c >> 5 == 6 ? 2 : c >> 4 == 14 ? 3 : c >> 3 == 30 ? 4 : 0;
        if (!n || i + n > s.size()) return false; for (size_t k = 1; k < n; ++k) if ((static_cast<unsigned char>(s[i + k]) & 0xC0) != 0x80) return false; i += n; }
    return true;
}
int main() {
    static Memoria m;
    for (int b : {0x00, 0xFF, 0xA5}) { std::memset(&m, b, sizeof m); ok(recuperar(m) == 0 && todo(m).empty(), "basura fija"); }
    std::srand(7);
    for (int k = 0; k < 300; ++k) { for (size_t i = 0; i < sizeof m; ++i) reinterpret_cast<unsigned char*>(&m)[i] = std::rand(); if (recuperar(m) != 0 || !todo(m).empty()) { ok(false, "basura al azar"); break; } }
    meter(m, 123, 0, "Placa encendida");
    ok(todo(m) == "sin hora             +123 s  Placa encendida\n", "sin hora");
    meter(m, 4294967295u, 1798320605u, "Vía sin corriente");
    ok(todo(m) == "sin hora             +123 s  Placa encendida\n2026-12-26 21:30:05  +4294967295 s  Vía sin corriente\n", "con hora");
    ok(recuperar(m) == 2 && todo(m).size() > 60, "sobrevive");
    Memoria copia = m; copia.lineas[0].texto[2] ^= 1; ok(recuperar(copia) == 0 && todo(copia).empty(), "tocada");
    copia = m; copia.cantidad = 5; ok(recuperar(copia) == 0, "cantidad tocada");
    vaciar(m); ok(todo(m).empty() && recuperar(m) == 0, "vacia");
    struct { uint32_t f; const char* t; } fechas[] = {{951782399u, "2000-02-28 23:59:59"}, {951782400u, "2000-02-29 00:00:00"}, {1709251199u, "2024-02-29 23:59:59"}, {1798761599u, "2026-12-31 23:59:59"}, {1798761600u, "2027-01-01 00:00:00"}, {1u, "1970-01-01 00:00:01"}, {4294967295u, "2106-02-07 06:28:15"}};
    for (auto& x : fechas) { vaciar(m); meter(m, 0, x.f, "a"); ok(todo(m) == std::string(x.t) + "  +0 s  a\n", x.t); }
    vaciar(m); meter(m, 1, 0, "uno\ndos\r\ttres\x7F"); ok(todo(m) == "sin hora             +1 s  uno dos  tres \n", "control");
    for (size_t antes = 0; antes < 4; ++antes) { vaciar(m); std::string t(antes, 'x'); for (int i = 0; i < 60; ++i) t += "ñ€"; meter(m, 1, 0, t.c_str());
        const std::string s = todo(m); const std::string c = s.substr(std::strlen("sin hora             +1 s  ")); ok(utf8(s) && c.size() - 1 < kTexto && c.size() - 1 >= kTexto - 3 && t.compare(0, c.size() - 1, c, 0, c.size() - 1) == 0, "corte utf8"); }
    vaciar(m); meter(m, 1, 0, ""); meter(m, 2, 0, nullptr); ok(todo(m) == "sin hora             +1 s  \nsin hora             +2 s  \n", "texto vacio");
    for (int extra = 0; extra < 60; ++extra) {
        vaciar(m); const int n = static_cast<int>(kLineas) + extra; for (int i = 0; i < n; ++i) meter(m, i, 0, std::to_string(i).c_str());
        std::string e; if (extra == 1) e = "(1 aviso perdido)\n"; else if (extra) e = "(" + std::to_string(extra) + " avisos perdidos)\n";
        for (int i = extra; i < n; ++i) e += "sin hora             +" + std::to_string(i) + " s  " + std::to_string(i) + "\n";
        ok(todo(m) == e && recuperar(m) == kLineas && todo(m) == e, "desborde");
    }
    char corto[64]; std::memset(corto, 'z', sizeof corto); ok(escribir(m, corto, sizeof corto) == 0 && corto[0] == 0, "no caben");
    corto[0] = 'z'; ok(escribir(m, corto, 0) == 0 && corto[0] == 'z' && escribir(m, nullptr, 0) == 0, "sin sitio");
    vaciar(m); meter(m, 1, 0, "abc"); const size_t justo = todo(m).size(); ok(escribir(m, corto, justo) == 0 && escribir(m, corto, justo + 1) == justo && corto[justo] == 0, "justo");
    vaciar(m); std::string largo(500, 'w'); for (size_t i = 0; i < kLineas + 5; ++i) meter(m, 4294967295u, 4294967295u, largo.c_str()); ok(todo(m).size() > kLineas * kTexto, "lo mas grande cabe");
    std::printf("%d de %d\n", total - fallos, total); return fallos != 0;
}
