#include "digest.hpp"

#include <cctype>
#include <cstdio>
#include <cstdlib>

namespace digest {
namespace {
bool iguales(const std::string& a, const std::string& b) {        // en tiempo constante
    if (a.size() != b.size()) {
        return false;
    }
    unsigned char distinto = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        distinto |= static_cast<unsigned char>(a[i] ^ b[i]);
    }
    return distinto == 0;
}

// Busca el campo entero: «nonce» no puede salir de «cnonce» ni de dentro de otro valor.
bool campo(const std::string& texto, const std::string& nombre, std::string& valor) {
    size_t i = 0;
    while (i < texto.size()) {
        while (i < texto.size() && (texto[i] == ' ' || texto[i] == '\t' || texto[i] == ',')) {
            ++i;
        }
        const size_t igual = texto.find('=', i);
        if (igual == std::string::npos) {
            return false;
        }
        const std::string clave = texto.substr(i, igual - i);
        std::string leido;
        i = igual + 1;
        if (i < texto.size() && texto[i] == '"') {
            for (++i; i < texto.size() && texto[i] != '"'; ++i) {
                if (texto[i] == '\\' && i + 1 < texto.size()) {
                    ++i;
                }
                leido += texto[i];
            }
            if (i >= texto.size()) {
                return false;                                     // comillas sin cerrar
            }
            ++i;
        } else {
            while (i < texto.size() && texto[i] != ',' && texto[i] != ' ') {
                leido += texto[i++];
            }
        }
        if (clave == nombre) {
            valor = leido;
            return !valor.empty();
        }
    }
    return false;
}

std::string hora(uint32_t segundos) {
    char texto[9];
    std::snprintf(texto, sizeof(texto), "%08lx", static_cast<unsigned long>(segundos));
    return texto;
}

bool nonceVale(const std::string& nonce, uint32_t ahora, const Resumen& firma) {
    if (nonce.size() <= 8) {
        return false;
    }
    const std::string marca = nonce.substr(0, 8);
    if (!iguales(nonce.substr(8), firma(marca))) {
        return false;
    }
    const uint32_t creado = static_cast<uint32_t>(std::strtoul(marca.c_str(), nullptr, 16));
    return creado <= ahora && ahora - creado <= vidaNonce;
}
}

std::string crearNonce(uint32_t segundos, const Resumen& firma) {
    const std::string marca = hora(segundos);
    return marca + firma(marca);
}

Resultado comprobar(const std::string& cabecera, const std::string& metodo, const std::string& ruta,
                    const Cuenta& cuenta, uint32_t segundos, const Resumen& md5, const Resumen& firma) {
    const std::string tipo = "Digest ";
    if (cuenta.clave.empty() || cabecera.size() > 1024 || cabecera.compare(0, tipo.size(), tipo) != 0) {
        return Resultado::incorrecto;
    }
    const std::string datos = cabecera.substr(tipo.size());
    std::string usuario, ambito, nonce, uri, respuesta, qop, nc, cnonce;
    if (!campo(datos, "username", usuario) || !campo(datos, "realm", ambito) || !campo(datos, "nonce", nonce) ||
        !campo(datos, "uri", uri) || !campo(datos, "response", respuesta) || !campo(datos, "qop", qop) ||
        !campo(datos, "nc", nc) || !campo(datos, "cnonce", cnonce)) {
        return Resultado::incorrecto;
    }
    if (qop != "auth" || ambito != cuenta.ambito || !iguales(usuario, cuenta.usuario) ||
        uri.substr(0, uri.find('?')) != ruta) {
        return Resultado::incorrecto;
    }
    const std::string esperada = md5(md5(cuenta.usuario + ":" + cuenta.ambito + ":" + cuenta.clave) + ":" + nonce + ":" +
                                     nc + ":" + cnonce + ":" + qop + ":" + md5(metodo + ":" + uri));
    if (!iguales(respuesta, esperada)) {
        return Resultado::incorrecto;
    }
    return nonceVale(nonce, segundos, firma) ? Resultado::correcto : Resultado::caducado;
}
}
