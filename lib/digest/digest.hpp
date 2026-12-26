// Acceso con clave (Digest, RFC 7616 con MD5) para varios aparatos a la vez.
// El WebServer de Arduino solo recuerda un nonce: cada 401 a un aparato echa a los
// demás. Aquí el nonce lleva su hora y una firma, así que no hay que recordarlo.
#pragma once
#include <cstdint>
#include <functional>
#include <string>

namespace digest {
using Resumen = std::function<std::string(const std::string&)>;   // a hexadecimal en minúsculas

enum class Resultado { correcto, caducado, incorrecto };

constexpr uint32_t vidaNonce = 12 * 3600;                         // segundos

struct Cuenta {
    std::string usuario, clave, ambito;
};

// firma: resumen con un secreto que cambia en cada arranque.
std::string crearNonce(uint32_t segundos, const Resumen& firma);

// caducado: la clave es buena, pero el nonce es viejo o de antes de reiniciar. Con
// stale=true el navegador repite solo, sin volver a preguntar.
Resultado comprobar(const std::string& cabecera, const std::string& metodo, const std::string& ruta,
                    const Cuenta& cuenta, uint32_t segundos, const Resumen& md5, const Resumen& firma);
}
