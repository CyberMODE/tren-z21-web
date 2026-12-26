// c++ -std=c++17 -Ilib/digest test/test_digest.cpp lib/digest/digest.cpp -o /tmp/test_digest
// Sin argumentos: casos sueltos. Con «nonce S» o «comprobar S METODO RUTA» (cabecera por la entrada): para acceso_prueba.py.
#define COMMON_DIGEST_FOR_OPENSSL
#include <CommonCrypto/CommonDigest.h>
#include <cstdio>
#include <iostream>
#include <string>
#include "digest.hpp"
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
using digest::Resultado;
static std::string md5(const std::string& t) {
    unsigned char r[16]; char h[33];
    CC_MD5(t.data(), static_cast<CC_LONG>(t.size()), r);
    for (int i = 0; i < 16; ++i) std::snprintf(h + 2 * i, 3, "%02x", r[i]);
    return h;
}
static digest::Resumen firma(std::string secreto) { return [secreto](const std::string& t) { return md5(secreto + ":" + t); }; }
static int fallos = 0;
static void mira(bool bien, const char* que) { std::printf("%s %s\n", bien ? "bien " : "FALLO", que); fallos += !bien; }
static const digest::Cuenta yo{"tren", "clave de prueba", "Tren"};
static std::string cab(const std::string& nonce, const std::string& clave = yo.clave, const std::string& uri = "/api/trenes",
                       const std::string& metodo = "GET", const std::string& usuario = "tren") {
    const std::string r = md5(md5(usuario + ":Tren:" + clave) + ":" + nonce + ":00000001:abc:auth:" + md5(metodo + ":" + uri));
    return "Digest cnonce=\"abc\", username=\"" + usuario + "\", realm=\"Tren\", nonce=\"" + nonce + "\", uri=\"" + uri +
           "\", response=\"" + r + "\", qop=auth, nc=00000001";
}
int main(int n, char** a) {
    if (n > 2) {
        const uint32_t s = static_cast<uint32_t>(std::stoul(a[2]));
        if (std::string(a[1]) == "nonce") { std::cout << digest::crearNonce(s, firma("s")); return 0; }
        std::string c; std::getline(std::cin, c);
        std::cout << static_cast<int>(digest::comprobar(c, a[3], a[4], yo, s, md5, firma("s"))); return 0;
    }
    const auto f = firma("uno");
    auto prueba = [&](const std::string& c, uint32_t s = 100, const std::string& m = "GET", const std::string& r = "/api/trenes") {
        return digest::comprobar(c, m, r, yo, s, md5, f); };
    // Ejemplo del RFC 2617: la respuesta es buena, y el nonce no es nuestro.
    mira(digest::comprobar("Digest username=\"Mufasa\", realm=\"testrealm@host.com\", nonce=\"dcd98b7102dd2f0e8b11d0f600bfb0c093\", "
        "uri=\"/dir/index.html\", qop=auth, nc=00000001, cnonce=\"0a4f113b\", response=\"6629fae49393a05397450978507c4ef1\"", "GET",
        "/dir/index.html", {"Mufasa", "Circle Of Life", "testrealm@host.com"}, 100, md5, f) == Resultado::caducado, "ejemplo del RFC");
    const std::string a1 = digest::crearNonce(90, f), b1 = digest::crearNonce(95, f);
    mira(prueba(cab(a1)) == Resultado::correcto && prueba(cab(b1)) == Resultado::correcto && prueba(cab(a1)) == Resultado::correcto, "dos aparatos a la vez");
    mira(prueba(cab(a1, "otra")) == Resultado::incorrecto, "clave mala");
    mira(prueba(cab(a1, yo.clave, "/api/trenes", "GET", "otro")) == Resultado::incorrecto, "usuario malo");
    mira(prueba(cab(a1), 90 + digest::vidaNonce) == Resultado::correcto, "justo antes de caducar");
    mira(prueba(cab(a1), 91 + digest::vidaNonce) == Resultado::caducado, "nonce viejo");
    mira(prueba(cab(digest::crearNonce(90, firma("dos")))) == Resultado::caducado, "de antes de reiniciar");
    mira(prueba(cab(digest::crearNonce(90, firma("dos")), "otra")) == Resultado::incorrecto, "de antes de reiniciar y clave mala");
    mira(prueba(cab(digest::crearNonce(500, f))) == Resultado::caducado, "nonce del futuro");
    std::string falso = a1; falso[7] = falso[7] == '0' ? '1' : '0';
    mira(prueba(cab(falso)) == Resultado::caducado, "hora cambiada");
    mira(prueba(cab(a1), 100, "POST") == Resultado::incorrecto, "otro método");
    mira(prueba(cab(a1), 100, "GET", "/api/config") == Resultado::incorrecto, "otra ruta");
    mira(prueba(cab(a1, yo.clave, "/api/trenes?x=1")) == Resultado::correcto, "con consulta en la dirección");
    for (const char* c : {"", "Digest ", "Digest username=\"tren", "Digest =,=,\"", "Basic dHJlbjp4", "Digest nonce"})
        mira(prueba(c) == Resultado::incorrecto, "cabecera rota");
    mira(digest::comprobar(cab(a1, ""), "GET", "/api/trenes", {"tren", "", "Tren"}, 100, md5, f) == Resultado::incorrecto, "sin clave guardada no entra");
    std::string c = cab(a1);
    for (size_t i = 0; i < c.size(); ++i) { prueba(c.substr(0, i)); std::string d = c; d[i] ^= 5; prueba(d); }
    mira(true, "cabeceras cortadas y alteradas, sin caerse");
    std::printf("%d fallos\n", fallos); return fallos != 0;
}
