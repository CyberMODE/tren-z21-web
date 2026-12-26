#include "ajustes.hpp"

#include <Preferences.h>
#include <esp_random.h>
#include <cstring>

Ajustes ajustes;

namespace {

constexpr char espacio[] = "tren";
constexpr char registro[] = "config";
constexpr char registroCentrales[] = "centrales";
constexpr char registroAdmin[] = "claveAdmin";
constexpr uint32_t formato = 0x54524E01UL;

struct Registro {
    uint32_t version;
    char nombre[25];
    char ipCable[16];
    char mascara[16];
    char ipZ21[16];
    uint8_t wifiActivo;
    char ssid[33];
    char claveWifi[64];
    char claveWeb[65];
    char claveAP[11];
    uint32_t comprobacion;
};

uint32_t calcularComprobacion(const Registro& r) {
    const auto* datos = reinterpret_cast<const uint8_t*>(&r);
    uint32_t valor = 2166136261UL;

    for (size_t i = 0; i < offsetof(Registro, comprobacion); ++i) {
        valor ^= datos[i];
        valor *= 16777619UL;
    }

    return valor;
}

bool fallar(ErrorAjustes& error, const char* campo, const char* texto) {
    error.campo = campo;
    error.texto = texto;
    return false;
}

String crearClaveAP() {
    constexpr char alfabeto[] =
        "ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz23456789";

    constexpr uint32_t cantidad = sizeof(alfabeto) - 1;
    constexpr uint32_t limite = UINT32_MAX - (UINT32_MAX % cantidad);

    char clave[11];

    for (size_t i = 0; i < 10; ++i) {
        uint32_t numero;
        do {
            numero = esp_random();
        } while (numero >= limite);

        clave[i] = alfabeto[numero % cantidad];
    }

    clave[10] = '\0';
    return String(clave);
}

template <size_t N>
bool terminado(const char (&valor)[N]) {
    return memchr(valor, '\0', N) != nullptr;
}

bool leerTexto(
    JsonObjectConst objeto,
    const char* propiedad,
    const char* campo,
    String& destino,
    ErrorAjustes& error
) {
    JsonVariantConst valor = objeto[propiedad];

    if (valor.isUnbound()) {
        return true;
    }

    if (!valor.is<const char*>()) {
        return fallar(error, campo, "Se esperaba un texto.");
    }

    JsonString cadena = valor.as<JsonString>();

    if (cadena.isNull() || strlen(cadena.c_str()) != cadena.size()) {
        return fallar(error, campo, "El texto contiene caracteres no válidos.");
    }

    destino = cadena.c_str();

    if (destino.length() != cadena.size()) {
        return fallar(error, campo, "No hay memoria suficiente.");
    }

    return true;
}

bool objetoOpcional(
    JsonObjectConst raiz,
    const char* nombre,
    ErrorAjustes& error
) {
    JsonVariantConst valor = raiz[nombre];

    if (!valor.isUnbound() && !valor.is<JsonObjectConst>()) {
        return fallar(error, nombre, "Se esperaba un objeto JSON.");
    }

    return true;
}

bool direccionUnicast(uint32_t ip) {
    const uint8_t primera = static_cast<uint8_t>(ip >> 24);
    return primera != 0 && primera != 127 && primera < 224;
}

} // namespace

bool interpretarIPv4(const String& texto, uint32_t& valor) {
    if (texto.length() < 7 || texto.length() > 15) {
        return false;
    }

    uint32_t resultado = 0;
    size_t posicion = 0;

    for (unsigned parte = 0; parte < 4; ++parte) {
        unsigned octeto = 0;
        unsigned cifras = 0;
        const size_t inicio = posicion;

        while (posicion < texto.length()) {
            const char c = texto[posicion];

            if (c < '0' || c > '9') {
                break;
            }

            octeto = octeto * 10U + static_cast<unsigned>(c - '0');

            if (++cifras > 3 || octeto > 255) {
                return false;
            }

            ++posicion;
        }

        if (cifras == 0 || (cifras > 1 && texto[inicio] == '0')) {
            return false;
        }

        resultado = (resultado << 8) | octeto;

        if (parte < 3) {
            if (posicion >= texto.length() || texto[posicion] != '.') {
                return false;
            }

            ++posicion;
        }
    }

    if (posicion != texto.length()) {
        return false;
    }

    valor = resultado;
    return true;
}

IPAddress direccionIPv4(uint32_t valor) {
    return IPAddress(
        static_cast<uint8_t>(valor >> 24),
        static_cast<uint8_t>(valor >> 16),
        static_cast<uint8_t>(valor >> 8),
        static_cast<uint8_t>(valor)
    );
}

String textoIPv4(uint32_t valor) {
    return direccionIPv4(valor).toString();
}

bool validarAjustes(const Ajustes& a, ErrorAjustes& error) {
    error = {};

    const size_t longitud = a.nombre.length();

    if (longitud == 0 || longitud > 24 ||
        a.nombre[0] == '-' || a.nombre[longitud - 1] == '-') {
        return fallar(
            error,
            "nombre",
            "El nombre debe tener entre 1 y 24 caracteres y no empezar ni terminar con guion."
        );
    }

    for (size_t i = 0; i < longitud; ++i) {
        const char c = a.nombre[i];

        if (!((c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '-')) {
            return fallar(
                error,
                "nombre",
                "Usa solo letras minúsculas, números y guiones."
            );
        }
    }

    // Se admite una configuración inicial sin red WiFi guardada.
    if (a.wifi.ssid.length() > 32 ||
        (a.wifi.ssid.isEmpty() &&
         (a.wifi.activo || !a.wifi.clave.isEmpty()))) {
        return fallar(
            error,
            "wifi.ssid",
            "El nombre de la red WiFi debe ocupar entre 1 y 32 bytes."
        );
    }

    if (!a.wifi.clave.isEmpty() &&
        (a.wifi.clave.length() < 8 || a.wifi.clave.length() > 63)) {
        return fallar(
            error,
            "wifi.clave",
            "La clave WiFi debe estar vacía o tener entre 8 y 63 bytes."
        );
    }

    if (!a.claveWeb.isEmpty() &&
        (a.claveWeb.length() < 8 || a.claveWeb.length() > 64)) {
        return fallar(
            error,
            "claveWeb",
            "La clave web debe estar vacía o tener entre 8 y 64 bytes."
        );
    }

    uint32_t ipCable;
    uint32_t mascara;
    uint32_t ipZ21;

    if (!interpretarIPv4(a.cable.ip, ipCable) ||
        !direccionUnicast(ipCable)) {
        return fallar(error, "cable.ip", "La dirección IPv4 de la placa no es válida.");
    }

    if (!interpretarIPv4(a.cable.mascara, mascara)) {
        return fallar(error, "cable.mascara", "La máscara de red no es válida.");
    }

    const uint32_t hosts = ~mascara;

    if (mascara == 0 || hosts < 3 || (hosts & (hosts + 1U)) != 0) {
        return fallar(
            error,
            "cable.mascara",
            "La máscara debe ser continua y permitir al menos dos equipos."
        );
    }

    if (!interpretarIPv4(a.z21.ip, ipZ21) ||
        !direccionUnicast(ipZ21)) {
        return fallar(error, "z21.ip", "La dirección IPv4 de la Z21 no es válida.");
    }

    const uint32_t red = ipCable & mascara;
    const uint32_t difusion = red | hosts;

    if (ipCable == red || ipCable == difusion) {
        return fallar(
            error,
            "cable.ip",
            "La placa no puede usar la dirección de red ni la de difusión."
        );
    }

    if ((ipZ21 & mascara) != red) {
        return fallar(
            error,
            "z21.ip",
            "La Z21 debe estar en la misma subred que el cable."
        );
    }

    if (ipZ21 == red || ipZ21 == difusion) {
        return fallar(
            error,
            "z21.ip",
            "La Z21 no puede usar la dirección de red ni la de difusión."
        );
    }

    if (ipZ21 == ipCable) {
        return fallar(
            error,
            "z21.ip",
            "La Z21 y la placa deben tener direcciones diferentes."
        );
    }

    return true;
}

bool prepararAjustes(
    const Ajustes& actuales,
    JsonVariantConst cambios,
    Ajustes& candidato,
    ErrorAjustes& error
) {
    error = {};

    if (!cambios.is<JsonObjectConst>()) {
        return fallar(error, "", "La configuración debe ser un objeto JSON.");
    }

    const JsonObjectConst raiz = cambios.as<JsonObjectConst>();

    if (!objetoOpcional(raiz, "cable", error) ||
        !objetoOpcional(raiz, "wifi", error) ||
        !objetoOpcional(raiz, "z21", error)) {
        return false;
    }

    candidato = actuales;

    const JsonObjectConst cable = raiz["cable"].as<JsonObjectConst>();
    const JsonObjectConst wifi = raiz["wifi"].as<JsonObjectConst>();
    const JsonObjectConst z21 = raiz["z21"].as<JsonObjectConst>();

    if (!leerTexto(raiz, "nombre", "nombre", candidato.nombre, error) ||
        !leerTexto(raiz, "claveWeb", "claveWeb", candidato.claveWeb, error) ||
        !leerTexto(cable, "ip", "cable.ip", candidato.cable.ip, error) ||
        !leerTexto(cable, "mascara", "cable.mascara", candidato.cable.mascara, error) ||
        !leerTexto(wifi, "ssid", "wifi.ssid", candidato.wifi.ssid, error) ||
        !leerTexto(wifi, "clave", "wifi.clave", candidato.wifi.clave, error) ||
        !leerTexto(z21, "ip", "z21.ip", candidato.z21.ip, error)) {
        return false;
    }

    if (!wifi["ssid"].isUnbound() && candidato.wifi.ssid.isEmpty()) {
        return fallar(
            error,
            "wifi.ssid",
            "El nombre de la red WiFi debe ocupar entre 1 y 32 bytes."
        );
    }

    if (!wifi["activo"].isUnbound()) {
        if (!wifi["activo"].is<bool>()) {
            return fallar(error, "wifi.activo", "Indica verdadero o falso.");
        }

        candidato.wifi.activo = wifi["activo"].as<bool>();
    }

    return validarAjustes(candidato, error);
}

bool guardarAjustes(const Ajustes& candidato) {
    ErrorAjustes error;

    if (!validarAjustes(candidato, error) ||
        candidato.claveAP.length() != 10) {
        return false;
    }

    Registro r{};
    r.version = formato;

    candidato.nombre.toCharArray(r.nombre, sizeof(r.nombre));
    candidato.cable.ip.toCharArray(r.ipCable, sizeof(r.ipCable));
    candidato.cable.mascara.toCharArray(r.mascara, sizeof(r.mascara));
    candidato.z21.ip.toCharArray(r.ipZ21, sizeof(r.ipZ21));
    candidato.wifi.ssid.toCharArray(r.ssid, sizeof(r.ssid));
    candidato.wifi.clave.toCharArray(r.claveWifi, sizeof(r.claveWifi));
    candidato.claveWeb.toCharArray(r.claveWeb, sizeof(r.claveWeb));
    candidato.claveAP.toCharArray(r.claveAP, sizeof(r.claveAP));

    r.wifiActivo = candidato.wifi.activo ? 1 : 0;
    r.comprobacion = calcularComprobacion(r);

    Preferences preferencias;

    if (!preferencias.begin(espacio, false)) {
        return false;
    }

    // Una sola escritura evita guardar una mezcla de dos configuraciones.
    const bool guardado =
        preferencias.putBytes(registro, &r, sizeof(r)) == sizeof(r);

    preferencias.end();
    return guardado;
}

bool cargarAjustes() {
    Preferences preferencias;

    if (!preferencias.begin(espacio, false)) {
        return false;
    }

    const bool existe = preferencias.isKey(registro);
    Registro r{};

    const bool leido =
        existe &&
        preferencias.getBytesLength(registro) == sizeof(r) &&
        preferencias.getBytes(registro, &r, sizeof(r)) == sizeof(r);

    preferencias.end();

    if (!existe) {
        Ajustes iniciales;
        iniciales.claveAP = crearClaveAP();

        if (!guardarAjustes(iniciales)) {
            return false;
        }

        ajustes = iniciales;
        return true;
    }

    // Un registro dañado no debe desactivar silenciosamente la autenticación.
    if (!leido ||
        r.version != formato ||
        r.comprobacion != calcularComprobacion(r) ||
        r.wifiActivo > 1 ||
        !terminado(r.nombre) ||
        !terminado(r.ipCable) ||
        !terminado(r.mascara) ||
        !terminado(r.ipZ21) ||
        !terminado(r.ssid) ||
        !terminado(r.claveWifi) ||
        !terminado(r.claveWeb) ||
        !terminado(r.claveAP)) {
        return false;
    }

    Ajustes candidato;
    candidato.nombre = r.nombre;
    candidato.cable.ip = r.ipCable;
    candidato.cable.mascara = r.mascara;
    candidato.z21.ip = r.ipZ21;
    candidato.wifi.activo = r.wifiActivo != 0;
    candidato.wifi.ssid = r.ssid;
    candidato.wifi.clave = r.claveWifi;
    candidato.claveWeb = r.claveWeb;
    candidato.claveAP = r.claveAP;

    ErrorAjustes error;

    if (candidato.claveAP.length() != 10 ||
        !validarAjustes(candidato, error)) {
        return false;
    }

    ajustes = candidato;
    return true;
}

bool borrarAjustes() {
    Preferences preferencias;

    if (!preferencias.begin(espacio, false)) {
        return false;
    }

    const bool borrado = preferencias.clear();
    preferencias.end();

    return borrado;
}

bool validarCentrales(JsonVariantConst lista, ErrorAjustes& error) {
    error = {};
    const JsonArrayConst centrales = lista.as<JsonArrayConst>();

    if (!lista.is<JsonArrayConst>() || centrales.size() < 1 || centrales.size() > 4) {
        return fallar(error, "centrales", "Se pueden guardar de 1 a 4 centrales.");
    }

    for (JsonVariantConst central : centrales) {
        String nombre;
        String ip;
        uint32_t valor;

        if (!central.is<JsonObjectConst>()) {
            return fallar(error, "centrales", "Se esperaba un objeto JSON.");
        }

        const JsonObjectConst objeto = central.as<JsonObjectConst>();

        if (!leerTexto(objeto, "nombre", "z21.nombre", nombre, error) ||
            !leerTexto(objeto, "ip", "z21.ip", ip, error)) {
            return false;
        }

        if (nombre.isEmpty() || nombre.length() > 40) {
            return fallar(error, "z21.nombre", "El nombre de la central debe ocupar entre 1 y 40 bytes.");
        }

        if (!interpretarIPv4(ip, valor) || !direccionUnicast(valor)) {
            return fallar(error, "z21.ip", "La dirección IPv4 de la Z21 no es válida.");
        }

        size_t iguales = 0;
        for (JsonVariantConst otra : centrales) {
            iguales += otra["ip"].as<String>() == ip;
        }

        if (iguales > 1) {
            return fallar(error, "z21.ip", "Ya hay otra central con esa IP.");
        }
    }

    return true;
}

bool guardarCentrales(JsonVariantConst lista) {
    JsonDocument limpia;

    for (JsonVariantConst central : lista.as<JsonArrayConst>()) {
        JsonObject destino = limpia.add<JsonObject>();
        destino["nombre"] = central["nombre"].as<String>();
        destino["ip"] = central["ip"].as<String>();
    }

    String texto;
    serializeJson(limpia, texto);

    Preferences preferencias;

    if (!preferencias.begin(espacio, false)) {
        return false;
    }

    const bool guardado = preferencias.putString(registroCentrales, texto) == texto.length();
    preferencias.end();
    return guardado;
}

void escribirCentrales(JsonArray destino, const String& ipActual) {
    Preferences preferencias;
    String texto;

    if (preferencias.begin(espacio, true)) {
        if (preferencias.isKey(registroCentrales)) {
            texto = preferencias.getString(registroCentrales);
        }
        preferencias.end();
    }

    JsonDocument guardada;
    ErrorAjustes error;
    bool esta = false;

    if (!texto.isEmpty() && !deserializeJson(guardada, texto) &&
        validarCentrales(guardada.as<JsonVariantConst>(), error)) {
        for (JsonVariantConst central : guardada.as<JsonArrayConst>()) {
            destino.add(central);
            esta = esta || central["ip"].as<String>() == ipActual;
        }
    }

    // La que se usa siempre sale, aunque se haya guardado antes de existir la lista.
    if (!esta) {
        JsonObject actual = destino.add<JsonObject>();
        actual["nombre"] = destino.size() == 1 ? "z21 start" : "Z21";
        actual["ip"] = ipActual;
    }
}

bool validarClaveAdmin(JsonVariantConst clave, ErrorAjustes& error) {
    const JsonString texto = clave.as<JsonString>();

    if (texto.isNull() || texto.size() < 8 || texto.size() > 64 ||
        strlen(texto.c_str()) != texto.size()) {
        return fallar(error, "claveAdmin",
                      "La clave de administración debe tener entre 8 y 64 bytes.");
    }

    return true;
}

bool guardarClaveAdmin(const String& clave) {
    Preferences preferencias;

    if (!preferencias.begin(espacio, false)) {
        return false;
    }

    const bool guardada = preferencias.putString(registroAdmin, clave) == clave.length();
    preferencias.end();
    return guardada;
}

String leerClaveAdmin() {
    Preferences preferencias;
    String clave;

    if (preferencias.begin(espacio, true)) {
        if (preferencias.isKey(registroAdmin)) {
            clave = preferencias.getString(registroAdmin);
        }
        preferencias.end();
    }

    return clave;
}
