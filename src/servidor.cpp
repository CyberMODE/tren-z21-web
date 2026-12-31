#include "servidor.hpp"
#include "ajustes.hpp"
#include "red.hpp"
#include "registro.hpp"
#include "central.hpp"
#include "escucha.hpp"
#include "tracks.hpp"
#include "programa.hpp"
#include "tarjeta.hpp"

#include <Preferences.h>
#include <Arduino.h>
#include <ArduinoJson.h>
#include <WebServer.h>
#include <uri/UriBraces.h>
#include <WiFi.h>
#include <ETH.h>
#include <esp_timer.h>
#include <esp_app_desc.h>
#include <MD5Builder.h>
#include <digest.hpp>
#include <esp_random.h>
#include <mbedtls/md.h>
#include <cstring>

extern const uint8_t paginaInicio[] asm("_binary_web_gz_index_html_gz_start");
extern const uint8_t paginaInicioFin[] asm("_binary_web_gz_index_html_gz_end");
extern const uint8_t paginaMandos[] asm("_binary_web_gz_mandos_html_gz_start");
extern const uint8_t paginaMandosFin[] asm("_binary_web_gz_mandos_html_gz_end");
extern const uint8_t paginaTrenes[] asm("_binary_web_gz_trenes_html_gz_start");
extern const uint8_t paginaTrenesFin[] asm("_binary_web_gz_trenes_html_gz_end");
extern const uint8_t paginaTracks[] asm("_binary_web_gz_tracks_html_gz_start");
extern const uint8_t paginaTracksFin[] asm("_binary_web_gz_tracks_html_gz_end");
extern const uint8_t circuitosJs[] asm("_binary_web_gz_circuitos_js_gz_start");
extern const uint8_t circuitosJsFin[] asm("_binary_web_gz_circuitos_js_gz_end");
extern const uint8_t paginaDemo[] asm("_binary_web_gz_demo_html_gz_start");
extern const uint8_t paginaDemoFin[] asm("_binary_web_gz_demo_html_gz_end");
extern const uint8_t paginaEditor[] asm("_binary_web_gz_editor_html_gz_start");
extern const uint8_t paginaEditorFin[] asm("_binary_web_gz_editor_html_gz_end");
extern const uint8_t viasJs[] asm("_binary_web_gz_vias_js_gz_start");
extern const uint8_t viasJsFin[] asm("_binary_web_gz_vias_js_gz_end");
extern const uint8_t trazadoJs[] asm("_binary_web_gz_trazado_js_gz_start");
extern const uint8_t trazadoJsFin[] asm("_binary_web_gz_trazado_js_gz_end");
extern const uint8_t proponerJs[] asm("_binary_web_gz_proponer_js_gz_start");
extern const uint8_t proponerJsFin[] asm("_binary_web_gz_proponer_js_gz_end");
extern const uint8_t nivelesJs[] asm("_binary_web_gz_niveles_js_gz_start");
extern const uint8_t nivelesJsFin[] asm("_binary_web_gz_niveles_js_gz_end");
extern const uint8_t circulaJs[] asm("_binary_web_gz_circula_js_gz_start");
extern const uint8_t circulaJsFin[] asm("_binary_web_gz_circula_js_gz_end");
extern const uint8_t mallaJs[] asm("_binary_web_gz_malla_js_gz_start");
extern const uint8_t mallaJsFin[] asm("_binary_web_gz_malla_js_gz_end");
extern const uint8_t vista3dJs[] asm("_binary_web_gz_vista3d_js_gz_start");
extern const uint8_t vista3dJsFin[] asm("_binary_web_gz_vista3d_js_gz_end");
extern const uint8_t tresJs[] asm("_binary_web_gz_tres_188_js_gz_start");
extern const uint8_t tresJsFin[] asm("_binary_web_gz_tres_188_js_gz_end");
extern const uint8_t obreroJs[] asm("_binary_web_gz_obrero_js_gz_start");
extern const uint8_t obreroJsFin[] asm("_binary_web_gz_obrero_js_gz_end");
extern const uint8_t programasJs[] asm("_binary_web_gz_programas_js_gz_start");
extern const uint8_t programasJsFin[] asm("_binary_web_gz_programas_js_gz_end");
extern const uint8_t iconoSvg[] asm("_binary_web_gz_icono_svg_gz_start");
extern const uint8_t iconoSvgFin[] asm("_binary_web_gz_icono_svg_gz_end");
extern const uint8_t iconoPng[] asm("_binary_web_apple_touch_icon_png_start");
extern const uint8_t iconoPngFin[] asm("_binary_web_apple_touch_icon_png_end");
extern const uint8_t estiloCss[] asm("_binary_web_gz_estilo_css_gz_start");
extern const uint8_t estiloCssFin[] asm("_binary_web_gz_estilo_css_gz_end");
extern const uint8_t letraTitulos[] asm("_binary_web_letra_titulos_woff2_start");
extern const uint8_t letraTitulosFin[] asm("_binary_web_letra_titulos_woff2_end");
extern const uint8_t letraTexto[] asm("_binary_web_letra_texto_woff2_start");
extern const uint8_t letraTextoFin[] asm("_binary_web_letra_texto_woff2_end");
extern const uint8_t teleHtml[] asm("_binary_web_gz_tele_html_gz_start");
extern const uint8_t teleHtmlFin[] asm("_binary_web_gz_tele_html_gz_end");
extern const uint8_t manifiesto[] asm("_binary_web_gz_tren_webmanifest_gz_start");
extern const uint8_t manifiestoFin[] asm("_binary_web_gz_tren_webmanifest_gz_end");
extern const uint8_t idiomaJs[] asm("_binary_web_gz_idioma_js_gz_start");
extern const uint8_t idiomaJsFin[] asm("_binary_web_gz_idioma_js_gz_end");
extern const uint8_t textosGl[] asm("_binary_web_gz_textos_gl_js_gz_start");
extern const uint8_t textosGlFin[] asm("_binary_web_gz_textos_gl_js_gz_end");
extern const uint8_t textosEn[] asm("_binary_web_gz_textos_en_js_gz_start");
extern const uint8_t textosEnFin[] asm("_binary_web_gz_textos_en_js_gz_end");
extern const uint8_t pieJs[] asm("_binary_web_gz_pie_js_gz_start");
extern const uint8_t pieJsFin[] asm("_binary_web_gz_pie_js_gz_end");
extern const uint8_t volumenJs[] asm("_binary_web_gz_volumen_js_gz_start");
extern const uint8_t volumenJsFin[] asm("_binary_web_gz_volumen_js_gz_end");
extern const uint8_t listaTrenes[] asm("_binary_web_gz_trenes_json_gz_start");
extern const uint8_t listaTrenesFin[] asm("_binary_web_gz_trenes_json_gz_end");
extern const uint8_t foto321[] asm("_binary_web_fotos_321_022_jpg_start");
extern const uint8_t foto321Fin[] asm("_binary_web_fotos_321_022_jpg_end");
extern const uint8_t foto739348[] asm("_binary_web_fotos_739348_jpg_start");
extern const uint8_t foto739348Fin[] asm("_binary_web_fotos_739348_jpg_end");
extern const uint8_t fotoN13232[] asm("_binary_web_fotos_N13232_jpg_start");
extern const uint8_t fotoN13232Fin[] asm("_binary_web_fotos_N13232_jpg_end");
extern const uint8_t foto7370026[] asm("_binary_web_fotos_7370026_jpg_start");
extern const uint8_t foto5170002[] asm("_binary_web_fotos_5170002_jpg_start");
extern const uint8_t foto7370026Fin[] asm("_binary_web_fotos_7370026_jpg_end");
extern const uint8_t foto5170002Fin[] asm("_binary_web_fotos_5170002_jpg_end");

namespace servidor {
namespace {

constexpr size_t maximoCuerpo = 4096;
constexpr uint32_t demoraReinicio = 1000;
constexpr char usuario[] = "tren";            // conduce
constexpr char administrador[] = "cybermode"; // y además cambia los ajustes
constexpr char ambito[] = "Tren";
constexpr char tipoJson[] = "application/json; charset=utf-8";

constexpr char politicaContenido[] =
    "default-src 'self'; "
    "script-src 'self' 'unsafe-inline'; "
    "style-src 'self' 'unsafe-inline'; "
    "img-src 'self' data:; "
    "font-src 'self' data:; "
    "connect-src 'self' https://raw.githubusercontent.com; "   // versiones nuevas
    "object-src 'none'; "
    "base-uri 'none'; "
    "frame-ancestors 'none'; "
    "form-action 'self'";

const char* cabeceras[] = {
    "Authorization",
    "X-Tren",
    "Content-Type",
    "Content-Length",
    "Transfer-Encoding",
    "Host",
    "If-None-Match",
    "X-Foto",
    "X-Hora"
};

// WebServer escucha en todas las direcciones locales. Cada conexión TCP
// aceptada conserva la dirección local por la que llegó la petición.
// No se vincula el servidor al socket UDP de la Z21 ni se cambia la ruta
// predeterminada para contestar una petición HTTP.
//
// El WebServer de Arduino atiende las conexiones de una en una y espera 5 s a que
// cada una pida algo. Los navegadores abren conexiones por si acaso: con dos sin usar,
// los demás esperaban 10 s. Aquí se apartan y se atiende primero a quien ya ha pedido.
class ServidorWeb : public WebServer {
public:
    using WebServer::WebServer;

    void handleClient() override {
        if (_currentStatus != HC_NONE) {
            WebServer::handleClient();
            return;
        }

        const uint32_t ahora = millis();

        for (Espera& e : esperas) {
            if (e.ocupada && !e.cliente.available() &&
                (!e.cliente.connected() || ahora - e.desde > maximaEspera)) {
                soltar(e);
            }

            if (!e.ocupada && _server.hasClient()) {
                e.cliente = _server.accept();
                e.desde = ahora;
                e.ocupada = static_cast<bool>(e.cliente);
            }
        }

        for (size_t i = 0; i < cuantas; ++i) {
            Espera& e = esperas[(turno + i) % cuantas];

            if (e.ocupada && e.cliente.available()) {
                turno = (turno + i + 1) % cuantas;
                _currentClient = e.cliente;
                _currentClient.setNoDelay(true);
                _currentStatus = HC_WAIT_READ;
                _statusChange = ahora;
                soltar(e);
                WebServer::handleClient();
                return;
            }
        }

        delay(1);
    }

private:
    struct Espera {
        NetworkClient cliente;
        uint32_t desde = 0;
        bool ocupada = false;
    };

    static constexpr size_t cuantas = 8;
    static constexpr uint32_t maximaEspera = 8000;

    static void soltar(Espera& e) {
        e.cliente = NetworkClient();
        e.ocupada = false;
    }

    Espera esperas[cuantas];
    size_t turno = 0;
};

ServidorWeb web(80);

uint32_t flashUsada = 0;
uint32_t flashTotal = 0;
bool reinicioPendiente = false;
bool fabricaPendiente = false;
uint32_t inicioReinicio = 0;

// La configuración activa permanece intacta hasta el reinicio.
// Las modificaciones sucesivas se combinan con la última versión guardada.
Ajustes guardados;
String claveAdmin;

void cabecerasComunes() {
    web.sendHeader("Cache-Control", "no-store");
    web.sendHeader("X-Content-Type-Options", "nosniff");
    web.sendHeader("Referrer-Policy", "no-referrer");
}

void responder(int codigo, const JsonDocument& documento) {
    if (documento.overflowed()) {
        cabecerasComunes();
        web.send(
            500,
            tipoJson,
            "{\"error\":\"No hay memoria suficiente.\",\"campo\":\"\"}"
        );
        return;
    }

    String cuerpo;

    if (!cuerpo.reserve(measureJson(documento) + 1)) {
        cabecerasComunes();
        web.send(
            500,
            tipoJson,
            "{\"error\":\"No hay memoria suficiente.\",\"campo\":\"\"}"
        );
        return;
    }

    serializeJson(documento, cuerpo);
    cabecerasComunes();
    web.send(codigo, tipoJson, cuerpo);
}

void error(int codigo, const String& texto, const String& campo = "") {
    JsonDocument documento;
    documento["error"] = texto;
    documento["campo"] = campo;
    responder(codigo, documento);
}

void correcto(int codigo = 200) {
    JsonDocument documento;
    documento["ok"] = true;
    responder(codigo, documento);
}

std::string resumenMd5(const std::string& texto) {
    MD5Builder md5;
    md5.begin();
    md5.add(reinterpret_cast<const uint8_t*>(texto.data()), texto.size());
    md5.calculate();
    return md5.toString().c_str();
}

std::string firmarNonce(const std::string& texto) {
    static uint8_t secreto[32];
    static bool preparado = false;

    if (!preparado) {
        esp_fill_random(secreto, sizeof(secreto));
        preparado = true;
    }

    uint8_t firma[32];
    mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), secreto, sizeof(secreto),
                    reinterpret_cast<const uint8_t*>(texto.data()), texto.size(), firma);

    char hexadecimal[33];
    for (size_t i = 0; i < 16; ++i) {
        snprintf(hexadecimal + 2 * i, 3, "%02x", firma[i]);
    }
    return hexadecimal;
}

const char* metodoHttp() {
    switch (web.method()) {
        case HTTP_GET:  return "GET";
        case HTTP_HEAD: return "HEAD";
        case HTTP_POST: return "POST";
        case HTTP_PUT:  return "PUT";
        default:        return "";
    }
}

enum class Rol { nadie, usuario, administrador };

// Quién pide. Sin clave de administración, «tren» puede con todo; sin ninguna, cualquiera.
Rol quienEs(bool& caducado) {
    caducado = false;

    const auto entra = [&caducado](const char* nombre, const String& clave) {
        const uint32_t segundos = static_cast<uint32_t>(esp_timer_get_time() / 1000000LL);
        const digest::Resultado resultado = digest::comprobar(
            web.header("Authorization").c_str(), metodoHttp(), web.uri().c_str(),
            {nombre, clave.c_str(), ambito}, segundos, resumenMd5, firmarNonce);
        caducado = caducado || resultado == digest::Resultado::caducado;
        return resultado == digest::Resultado::correcto;
    };

    if (!claveAdmin.isEmpty() && entra(administrador, claveAdmin)) {
        return Rol::administrador;
    }

    if (guardados.claveWeb.isEmpty() || entra(usuario, guardados.claveWeb)) {
        return claveAdmin.isEmpty() ? Rol::administrador : Rol::usuario;
    }

    return Rol::nadie;
}

bool autenticar(bool administra = false) {
    bool caducado = false;
    const Rol rol = quienEs(caducado);

    if (rol == Rol::administrador || (rol == Rol::usuario && !administra)) {
        return true;
    }

    const uint32_t segundos = static_cast<uint32_t>(esp_timer_get_time() / 1000000LL);
    String reto = String("Digest realm=\"") + ambito + "\", qop=\"auth\", algorithm=MD5, nonce=\"" +
                  digest::crearNonce(segundos, firmarNonce).c_str() + "\"";

    if (caducado) {
        reto += ", stale=true";
    }

    cabecerasComunes();
    web.sendHeader("WWW-Authenticate", reto);
    web.send(401, tipoJson, rol == Rol::usuario
        ? "{\"error\":\"Esto lo cambia quien administra: entra como «cybermode».\",\"campo\":\"\"}"
        : "{\"error\":\"Se necesita la clave de acceso.\",\"campo\":\"\"}");
    return false;
}

bool cuerpoLargo(size_t maximo) {
    error(413, (String("El cuerpo de la petición supera los ") + maximo + " bytes.").c_str());
    return false;
}

bool comprobarLongitud(size_t& longitud, size_t maximo) {
    longitud = 0;

    if (web.header("Transfer-Encoding").length() != 0) {
        error(403, "No se admite esta codificación del cuerpo.");
        return false;
    }

    const String declarada = web.header("Content-Length");

    for (size_t i = 0; i < declarada.length(); ++i) {
        const char c = declarada[i];

        if (c < '0' || c > '9') {
            error(403, "La longitud del cuerpo no es válida.");
            return false;
        }

        longitud = longitud * 10U + static_cast<size_t>(c - '0');

        if (longitud > maximo) {
            return cuerpoLargo(maximo);
        }
    }

    if (web.hasArg("plain") && web.arg("plain").length() > maximo) {
        return cuerpoLargo(maximo);
    }

    return true;
}

bool comprobarPeticion(bool publica = false, size_t maximo = maximoCuerpo,
                       bool administra = false) {
    if (!publica && !autenticar(administra)) {
        return false;
    }

    if (!publica && web.hasHeader("X-Hora")) {
        registro::ponerHora(strtoul(web.header("X-Hora").c_str(), nullptr, 10));
    }

    size_t longitud = 0;

    if (!comprobarLongitud(longitud, maximo)) {
        return false;
    }

    const HTTPMethod metodo = web.method();

    if (metodo == HTTP_POST || metodo == HTTP_PUT) {
        if (web.header("X-Tren") != "1") {
            error(403, "Falta la cabecera de seguridad X-Tren.");
            return false;
        }

        const size_t real = web.hasArg("plain")
            ? web.arg("plain").length()
            : 0;

        if (longitud != 0 || real != 0) {
            String tipo = web.header("Content-Type");
            const int separador = tipo.indexOf(';');

            if (separador >= 0) {
                tipo.remove(static_cast<unsigned>(separador));
            }

            tipo.trim();

            if (!tipo.equalsIgnoreCase("application/json")) {
                error(403, "El cuerpo debe ser de tipo application/json.");
                return false;
            }

            if (longitud != real) {
                error(400, "El cuerpo de la petición está incompleto.");
                return false;
            }
        }

        if (reinicioPendiente) {
            error(503, "La placa se está reiniciando.");
            return false;
        }
    }

    return true;
}

// Lo que solo puede tocar quien administra.
bool comprobarAdministrador(size_t maximo = maximoCuerpo) {
    return comprobarPeticion(false, maximo, true);
}

bool leerJson(JsonDocument& documento, size_t maximo = maximoCuerpo) {
    if (!web.hasArg("plain")) {
        error(400, "Falta el cuerpo JSON.");
        return false;
    }

    const String cuerpo = web.arg("plain");

    if (cuerpo.isEmpty()) {
        error(400, "Falta el cuerpo JSON.");
        return false;
    }

    if (cuerpo.length() > maximo) {
        return cuerpoLargo(maximo);
    }

    const DeserializationError resultado = deserializeJson(
        documento,
        cuerpo.c_str(),
        cuerpo.length(),
        DeserializationOption::NestingLimit(8)
    );

    if (resultado || !documento.is<JsonObject>()) {
        error(400, "El cuerpo debe ser un objeto JSON válido.");
        return false;
    }

    return true;
}

// Las páginas van comprimidas y con la huella del programa: el navegador solo las
// vuelve a bajar cuando cambian.
void enviarComprimido(const char* tipo, const uint8_t* inicio, const uint8_t* fin) {
    static const String huella = String("\"") + esp_app_get_elf_sha256_str() + "\"";

    web.sendHeader("Cache-Control", "no-cache");
    web.sendHeader("ETag", huella);
    web.sendHeader("X-Content-Type-Options", "nosniff");

    if (web.header("If-None-Match") == huella) {
        web.send(304);
        return;
    }

    web.sendHeader("Content-Encoding", "gzip");
    web.send_P(200, tipo, reinterpret_cast<const char*>(inicio), static_cast<size_t>(fin - inicio));
}

// Las letras no cambian: el navegador las guarda un año. Si algún día cambian, otro nombre.
void enviarLetra(const uint8_t* inicio, const uint8_t* fin) {
    web.sendHeader("Cache-Control", "public, max-age=31536000, immutable");
    web.sendHeader("X-Content-Type-Options", "nosniff");
    web.send_P(200, "font/woff2", reinterpret_cast<const char*>(inicio), static_cast<size_t>(fin - inicio));
}

// La biblioteca 3D es grande y no cambia: un año guardada. Lleva su versión en el nombre.
void enviarBiblioteca(const uint8_t* inicio, const uint8_t* fin) {
    web.sendHeader("Cache-Control", "public, max-age=31536000, immutable");
    web.sendHeader("X-Content-Type-Options", "nosniff");
    web.sendHeader("Content-Encoding", "gzip");
    web.send_P(200, "text/javascript; charset=utf-8", reinterpret_cast<const char*>(inicio), static_cast<size_t>(fin - inicio));
}

void servirPagina(const uint8_t* inicio, const uint8_t* fin) {
    if (!comprobarPeticion(true)) {
        return;
    }

    web.sendHeader("Content-Security-Policy", politicaContenido);
    web.sendHeader("Referrer-Policy", "no-referrer");
    enviarComprimido("text/html; charset=utf-8", inicio, fin);
}

void pagina() { servirPagina(paginaInicio, paginaInicioFin); }
void mandosWeb() { servirPagina(paginaMandos, paginaMandosFin); }
void trenesWeb() { servirPagina(paginaTrenes, paginaTrenesFin); }
void tracksWeb() { servirPagina(paginaTracks, paginaTracksFin); }
void editorWeb() { servirPagina(paginaEditor, paginaEditorFin); }
void demoWeb() { servirPagina(paginaDemo, paginaDemoFin); }

// Las fotos de serie van en el programa (aquí, en platformio.ini y en trenes.json). Si
// en la microSD hay una con el mismo nombre, se enseña esa.
constexpr struct {
    const char* nombre;
    const uint8_t* inicio;
    const uint8_t* fin;
} fotosDeSerie[] = {
    {"321-022", foto321, foto321Fin},
    {"739348", foto739348, foto739348Fin},
    {"N13232", fotoN13232, fotoN13232Fin},
    {"7370026", foto7370026, foto7370026Fin},
    {"5170002", foto5170002, foto5170002Fin},
};

bool laTiene(const String& huella) {
    web.sendHeader("Cache-Control", "no-cache");   // que pregunte: la foto se puede cambiar
    web.sendHeader("ETag", huella);
    web.sendHeader("X-Content-Type-Options", "nosniff");

    if (web.header("If-None-Match") != huella) {
        return false;
    }

    web.send(304);
    return true;
}

void enviarFoto() {
    if (!comprobarPeticion(true)) {
        return;
    }

    String nombre = web.pathArg(0);

    if (nombre.endsWith(".jpg")) {
        nombre.remove(nombre.length() - 4);
        File foto = tarjeta::abrirFoto(nombre);

        if (foto) {
            if (!laTiene("\"" + tarjeta::huella(foto) + "\"")) {
                web.streamFile(foto, "image/jpeg");
            }
            return;
        }

        for (const auto& serie : fotosDeSerie) {
            if (nombre == serie.nombre) {
                if (!laTiene(String("\"") + esp_app_get_elf_sha256_str() + "\"")) {
                    web.send_P(200, "image/jpeg", reinterpret_cast<const char*>(serie.inicio),
                               static_cast<size_t>(serie.fin - serie.inicio));
                }
                return;
            }
        }
    }

    error(404, "Esa foto no está.");
}

void trenesJson() {
    if (!comprobarPeticion()) {
        return;
    }

    cabecerasComunes();
    web.sendHeader("Content-Encoding", "gzip");
    web.send_P(200, tipoJson, reinterpret_cast<const char*>(listaTrenes),
               static_cast<size_t>(listaTrenesFin - listaTrenes));
}

void acceso() {
    if (!comprobarPeticion(true)) {
        return;
    }

    JsonDocument documento;
    documento["pideClave"] = !guardados.claveWeb.isEmpty();
    responder(200, documento);
}

void quienSoy() {
    if (!comprobarPeticion()) {
        return;
    }

    bool caducado = false;
    JsonDocument documento;
    documento["administra"] = quienEs(caducado) == Rol::administrador;
    responder(200, documento);
}

void estado() {
    if (!comprobarPeticion()) {
        return;
    }

    JsonDocument documento;
    JsonObject raiz = documento.to<JsonObject>();

    raiz["nombre"] = ajustes.nombre;
    raiz["version"] = programa::ficha().version;
    raiz["fecha"] = programa::ficha().fecha;
    raiz["aPrueba"] = programa::aPrueba();
    tarjeta::escribirEstado(raiz["tarjeta"].to<JsonObject>());
    raiz["encendidoS"] =
        static_cast<uint64_t>(esp_timer_get_time()) / 1000000ULL;
    raiz["memoriaLibre"] = ESP.getFreeHeap();

    escribirPlaca(raiz["placa"].to<JsonObject>());

    red::escribirEstado(raiz);
    central::escribirEstado(raiz["z21"].to<JsonObject>());

    responder(200, documento);
}

void obtenerConfig() {
    if (!comprobarAdministrador()) {
        return;
    }

    JsonDocument documento;

    documento["nombre"] = guardados.nombre;
    documento["cable"]["ip"] = guardados.cable.ip;
    documento["cable"]["mascara"] = guardados.cable.mascara;

    documento["wifi"]["activo"] = guardados.wifi.activo;
    documento["wifi"]["ssid"] = guardados.wifi.ssid;
    documento["wifi"]["tieneClave"] = !guardados.wifi.clave.isEmpty();

    documento["z21"]["ip"] = guardados.z21.ip;
    escribirCentrales(documento["centrales"].to<JsonArray>(), guardados.z21.ip);
    documento["tieneClaveWeb"] = !guardados.claveWeb.isEmpty();
    documento["tieneClaveAdmin"] = !claveAdmin.isEmpty();

    responder(200, documento);
}

bool necesitaReinicio(const Ajustes& candidato) {
    return candidato.nombre != ajustes.nombre ||
           candidato.cable.ip != ajustes.cable.ip ||
           candidato.cable.mascara != ajustes.cable.mascara ||
           candidato.wifi.activo != ajustes.wifi.activo ||
           candidato.wifi.ssid != ajustes.wifi.ssid ||
           candidato.wifi.clave != ajustes.wifi.clave ||
           candidato.z21.ip != ajustes.z21.ip;
}

void modificarConfig() {
    if (!comprobarAdministrador()) {
        return;
    }

    JsonDocument entrada;

    if (!leerJson(entrada)) {
        return;
    }

    ErrorAjustes problema;
    Ajustes candidato;

    if (!prepararAjustes(
            guardados,
            entrada.as<JsonVariantConst>(),
            candidato,
            problema
        )) {
        error(400, problema.texto, problema.campo);
        return;
    }

    const JsonVariantConst centrales = entrada["centrales"];

    if (!centrales.isUnbound() && !validarCentrales(centrales, problema)) {
        error(400, problema.texto, problema.campo);
        return;
    }

    const JsonVariantConst nuevaAdmin = entrada["claveAdmin"];

    if (!nuevaAdmin.isUnbound() && !validarClaveAdmin(nuevaAdmin, problema)) {
        error(400, problema.texto, problema.campo);
        return;
    }

    if ((!centrales.isUnbound() && !guardarCentrales(centrales)) ||
        !guardarAjustes(candidato) ||
        (!nuevaAdmin.isUnbound() && !guardarClaveAdmin(nuevaAdmin.as<String>()))) {
        error(500, "No se han podido guardar los ajustes.");
        return;
    }

    const bool reiniciar = necesitaReinicio(candidato);

    guardados = candidato;
    ajustes.claveWeb = candidato.claveWeb;

    if (!nuevaAdmin.isUnbound()) {
        claveAdmin = nuevaAdmin.as<String>();
    }

    // Los cambios de red se activan al reiniciar. No se desconecta ninguna
    // interfaz mientras se transmite la respuesta de esta petición.
    JsonDocument respuesta;
    respuesta["ok"] = true;
    respuesta["reiniciar"] = reiniciar;

    responder(200, respuesta);
}

void buscarWifi() {
    if (!comprobarAdministrador()) {
        return;
    }

    red::iniciarBusquedaWifi();
    correcto(202);
}

void redesWifi() {
    if (!comprobarAdministrador()) {
        return;
    }

    JsonDocument documento;
    red::escribirRedes(documento.to<JsonObject>());
    responder(200, documento);
}

void buscarZ21() {
    if (!comprobarAdministrador()) {
        return;
    }

    central::iniciarBusqueda();
    correcto(202);
}

void centralesEncontradas() {
    if (!comprobarAdministrador()) {
        return;
    }

    JsonDocument documento;
    central::escribirEncontradas(documento.to<JsonObject>());
    responder(200, documento);
}

bool leerCliente(const JsonDocument& entrada, uint32_t& cliente) {
    const char* texto = entrada["cliente"] | "";
    char* fin = nullptr;

    if (strlen(texto) == 8 && strspn(texto, "0123456789abcdefABCDEF") == 8) {
        cliente = strtoul(texto, &fin, 16);

        if (cliente != 0) {
            return true;
        }
    }

    error(400, "La página no se ha identificado bien. Recárgala.", "cliente");
    return false;
}

void responderMando(mandos::Resultado resultado) {
    using R = mandos::Resultado;

    switch (resultado) {
        case R::ok:          correcto(); break;
        case R::sinCentral:  error(503, "La Z21 no responde."); break;
        case R::detenida:    error(409, "La vía está detenida. Pulsa Reanudar."); break;
        case R::desconocida: error(409, "La central aún no ha contestado por esta locomotora."); break;
        case R::parePrimero: error(409, "Para la locomotora antes de cambiar de sentido."); break;
        case R::ordenVieja:  error(409, "Ha llegado una orden más antigua que la última."); break;
        case R::noValido:    error(400, "La orden no es válida."); break;
        case R::sinHueco:    error(409, "Hay demasiadas locomotoras o mandos a la vez."); break;
    }
}

void mandoLatido() {
    JsonDocument entrada;
    uint32_t cliente = 0;

    if (!comprobarPeticion() || !leerJson(entrada) ||
        !leerCliente(entrada, cliente)) {
        return;
    }

    uint16_t locos[mandos::kMaxLocos];
    size_t cantidad = 0;

    for (JsonVariantConst v : entrada["locos"].as<JsonArrayConst>()) {
        if (!v.is<uint16_t>() || cantidad >= mandos::kMaxLocos) {
            responderMando(mandos::Resultado::noValido);
            return;
        }

        locos[cantidad++] = v.as<uint16_t>();
    }

    JsonDocument salida;

    if (central::latido(cliente, locos, cantidad, salida.to<JsonObject>()) ==
        mandos::Resultado::noValido) {
        responderMando(mandos::Resultado::noValido);
        return;
    }

    responder(200, salida);
}

void mandoConducir() {
    JsonDocument entrada;
    uint32_t cliente = 0;

    if (!comprobarPeticion() || !leerJson(entrada) ||
        !leerCliente(entrada, cliente)) {
        return;
    }

    if (!entrada["n"].is<uint32_t>() || !entrada["loco"].is<uint16_t>() ||
        !entrada["velocidad"].is<uint8_t>() || !entrada["adelante"].is<bool>()) {
        responderMando(mandos::Resultado::noValido);
        return;
    }

    responderMando(central::conducir(
        cliente, entrada["n"], entrada["loco"], entrada["velocidad"],
        entrada["adelante"]));
}

void mandoFuncion() {
    JsonDocument entrada;
    uint32_t cliente = 0;

    if (!comprobarPeticion() || !leerJson(entrada) ||
        !leerCliente(entrada, cliente)) {
        return;
    }

    if (!entrada["loco"].is<uint16_t>() || !entrada["funcion"].is<uint8_t>() ||
        !entrada["encendida"].is<bool>()) {
        responderMando(mandos::Resultado::noValido);
        return;
    }

    responderMando(central::funcion(
        cliente, entrada["loco"], entrada["funcion"], entrada["encendida"]));
}

void mandoStop() {
    if (comprobarPeticion()) {
        central::stop();
        correcto();
    }
}

void mandoReanudar() {
    if (comprobarPeticion()) {
        responderMando(central::reanudar());
    }
}

void mandoCorriente() {
    JsonDocument entrada;

    if (!comprobarPeticion() || !leerJson(entrada)) {
        return;
    }

    if (!entrada["encendida"].is<bool>()) {
        responderMando(mandos::Resultado::noValido);
    } else if (entrada["encendida"].as<bool>()) {
        responderMando(central::reanudar());
    } else {
        central::cortarCorriente();
        correcto();
    }
}

void leerCv() {
    if (!comprobarAdministrador()) {
        return;
    }

    JsonDocument entrada;

    if (!leerJson(entrada)) {
        return;
    }

    // Con dos locomotoras en la vía contestarían las dos a la vez.
    if (!entrada["soloUna"].is<bool>() || !entrada["soloUna"].as<bool>()) {
        error(400, "Confirma que solo hay una locomotora en la vía.", "soloUna");
        return;
    }

    uint16_t cvs[central::maximoCvs];
    size_t cantidad = 0;

    for (JsonVariantConst v : entrada["cvs"].as<JsonArrayConst>()) {
        if (!v.is<uint16_t>() || cantidad >= central::maximoCvs) {
            error(400, "La lista de CV no es válida.", "cvs");
            return;
        }

        cvs[cantidad++] = v.as<uint16_t>();
    }

    switch (central::leerCvs(cvs, cantidad)) {
        case central::InicioCv::ok:
            correcto(202);
            break;
        case central::InicioCv::ocupada:
            error(409, "Ya se están leyendo CV.");
            break;
        case central::InicioCv::sinCentral:
            error(503, "La Z21 no responde.");
            break;
        case central::InicioCv::trenesEnMarcha:
        case central::InicioCv::viaNoEncendida:
            error(409, "La vía tiene que estar encendida y sin parada de emergencia.");
            break;
        case central::InicioCv::noValido:
            error(400, "La lista de CV no es válida.", "cvs");
            break;
    }
}

void leerCvsGuardados(JsonDocument& documento) {
    Preferences preferencias;
    documento.to<JsonObject>();

    if (preferencias.begin("cvs", true)) {
        if (deserializeJson(documento, preferencias.getString("leidos", "{}")) ||
            !documento.is<JsonObject>()) {
            documento.to<JsonObject>();
        }
        preferencias.end();
    }
}

void guardarCv(unsigned loco, unsigned cv, int valor) {
    JsonDocument documento;
    leerCvsGuardados(documento);
    const String clave = String(loco) + "_" + String(cv);

    // La memoria se desgasta al escribir: solo si ha cambiado.
    if (documento[clave].is<int>() && documento[clave].as<int>() == valor) {
        return;
    }

    documento[clave] = valor;
    String texto;
    serializeJson(documento, texto);

    Preferences preferencias;

    if (texto.length() < 3000 && preferencias.begin("cvs", false)) {
        preferencias.putString("leidos", texto);
        preferencias.end();
    }
}

void leerCvEnVia() {
    if (!comprobarPeticion()) {
        return;
    }

    JsonDocument entrada;

    if (!leerJson(entrada)) {
        return;
    }

    if (!entrada["loco"].is<uint16_t>() || !entrada["cv"].is<uint16_t>()) {
        error(400, "La máquina o el CV no son válidos.", "cv");
        return;
    }

    switch (central::leerCvEnVia(entrada["loco"].as<uint16_t>(),
                                 entrada["cv"].as<uint16_t>())) {
        case central::InicioCv::ok:
            correcto(202);
            break;
        case central::InicioCv::ocupada:
            error(409, "Ya se está leyendo un CV.");
            break;
        case central::InicioCv::sinCentral:
            error(503, "La Z21 no responde.");
            break;
        case central::InicioCv::trenesEnMarcha:
        case central::InicioCv::viaNoEncendida:
            error(409, "La vía tiene que estar encendida.");
            break;
        case central::InicioCv::noValido:
            error(400, "La máquina o el CV no son válidos.", "cv");
            break;
    }
}

void cvEnVia() {
    if (!comprobarPeticion()) {
        return;
    }

    JsonDocument documento;
    JsonObject lectura = documento.to<JsonObject>();
    central::escribirCvEnVia(lectura);

    // Lo último leído se guarda en la placa: así el listado enseña también el
    // valor de las máquinas que no están en la vía.
    if (lectura["valor"].is<int>()) {
        guardarCv(lectura["loco"], lectura["cv"], lectura["valor"]);
    }

    responder(200, documento);
}

void enviarGuion(const uint8_t* inicio, const uint8_t* fin) {
    enviarComprimido("text/javascript; charset=utf-8", inicio, fin);
}

bool trackHecho(tracks::Resultado resultado) {
    switch (resultado) {
        case tracks::Resultado::ok:
            return true;
        case tracks::Resultado::sinMemoria:
            error(503, "La memoria de circuitos de la placa no está disponible.");
            break;
        case tracks::Resultado::noExiste:
            error(404, "Ese circuito no está guardado en la placa.");
            break;
        case tracks::Resultado::lleno:
            error(409, "Ya hay 20 circuitos guardados: elimina alguno.");
            break;
        case tracks::Resultado::fallo:
            error(500, "No se ha podido usar la memoria de circuitos.");
            break;
    }

    return false;
}

// Los dibujos del editor (/api/disenos) se guardan igual que los circuitos, en otra carpeta.
tracks::Clase claseDe() {
    return web.uri().startsWith("/api/disenos") ? tracks::Clase::dibujo : tracks::Clase::circuito;
}

// Sin «id», la lista; con él, el circuito tal como se guardó.
void verTracks() {
    if (!comprobarPeticion()) {
        return;
    }

    if (web.hasArg("id")) {
        const String id = web.arg("id");
        String texto;

        if (!tracks::idValido(id)) {
            error(400, "El circuito no es válido.", "id");
        } else if (trackHecho(tracks::leer(id, texto, claseDe()))) {
            cabecerasComunes();
            web.send(200, tipoJson, texto);
        }
        return;
    }

    JsonDocument documento;

    if (trackHecho(tracks::listar(documento["tracks"].to<JsonArray>(), claseDe()))) {
        responder(200, documento);
    }
}

void guardarTrack() {
    const tracks::Clase clase = claseDe();
    const bool dibujo = clase == tracks::Clase::dibujo;
    const size_t maximo = dibujo ? tracks::maximoDibujo : tracks::maximoTexto;

    if (!comprobarAdministrador(maximo)) {
        return;
    }

    JsonDocument entrada;

    if (!leerJson(entrada, maximo)) {
        return;
    }

    const String id = entrada["id"] | "";
    const String nombre = entrada["nombre"] | "";

    if (!tracks::idValido(id)) {
        error(400, "El circuito no es válido.", "id");
        return;
    }

    if (nombre.isEmpty() || nombre.length() > 80) {
        error(400, "El nombre debe tener entre 1 y 80 letras.", "nombre");
        return;
    }

    const bool completo = dibujo ? entrada["piezas"].is<JsonArray>() && entrada["sistemas"].is<JsonArray>()
                                 : tracks::idValido(entrada["base"] | "") && entrada["cortes"].is<JsonArray>() &&
                                       entrada["semillas"].is<JsonArray>();

    if (!completo) {
        error(400, "Al circuito le faltan datos.");
        return;
    }

    String texto;
    serializeJson(entrada, texto);

    if (trackHecho(tracks::guardar(id, texto, clase))) {
        JsonDocument documento;
        documento["ok"] = true;
        responder(200, documento);
    }
}

void borrarTrack() {
    if (!comprobarAdministrador()) {
        return;
    }

    JsonDocument entrada;

    if (!leerJson(entrada)) {
        return;
    }

    const String id = entrada["id"] | "";

    if (!tracks::idValido(id)) {
        error(400, "El circuito no es válido.", "id");
        return;
    }

    if (trackHecho(tracks::borrar(id, claseDe()))) {
        JsonDocument documento;
        documento["ok"] = true;
        responder(200, documento);
    }
}

void verDemo() {
    if (!comprobarPeticion()) {
        return;
    }

    JsonDocument documento;
    central::escribirDemo(documento.to<JsonObject>());
    responder(200, documento);
}

void verDetectores() {
    if (!comprobarPeticion()) {
        return;
    }

    JsonDocument documento;
    central::escribirDetectores(documento.to<JsonObject>());
    escucha::escribir(documento["modulos"].as<JsonArray>());
    responder(200, documento);
}

void verRegistro() {
    if (!comprobarAdministrador()) {
        return;
    }

    JsonDocument documento;
    registro::escribir(documento.to<JsonObject>());
    responder(200, documento);
}

// El registro de la microSD, a trozos para no parar los mandos: ?anterior=1&desde=N.
void verArchivoRegistro() {
    if (!comprobarAdministrador()) {
        return;
    }

    constexpr size_t trozo = 8 * 1024;
    static uint8_t datos[trozo];
    registro::guardar();

    if (!tarjeta::lista()) {
        error(404, "No hay una microSD que se pueda leer.");
        return;
    }

    File f = tarjeta::abrirRegistro(web.arg("anterior") == "1");
    const size_t desde = strtoul(web.arg("desde").c_str(), nullptr, 10);
    const size_t largo = f ? f.size() : 0;
    const size_t leidos = desde < largo && f.seek(desde) ? f.read(datos, trozo) : 0;

    cabecerasComunes();
    web.sendHeader("X-Largo", String(largo));
    web.send_P(200, "text/plain; charset=utf-8", reinterpret_cast<const char*>(datos), min(leidos, trozo));
}

void verDesvios() {
    if (!comprobarPeticion()) {
        return;
    }

    // ?d=1,2,7: solo se pregunta por los del plano.
    uint16_t direcciones[central::maximoDesvios];
    size_t cantidad = 0;
    const String texto = web.arg("d");
    const char* p = texto.c_str();

    while (*p != '\0' && cantidad < central::maximoDesvios) {
        char* fin = nullptr;
        const unsigned long n = strtoul(p, &fin, 10);

        if (fin == p) {
            break;
        }

        if (n >= 1 && n <= 2048) {
            direcciones[cantidad++] = static_cast<uint16_t>(n);
        }

        p = *fin == ',' ? fin + 1 : fin;
    }

    JsonDocument documento;
    central::escribirDesvios(direcciones, cantidad, documento.to<JsonObject>());
    responder(200, documento);
}

// {"ordenes":[{"d":7,"s":1}],"conTrenes":false}
void moverDesvios() {
    JsonDocument entrada;

    if (!comprobarPeticion() || !leerJson(entrada)) {
        return;
    }

    using I = central::InicioCv;
    central::OrdenDesvio ordenes[central::maximoDesvios];
    size_t cantidad = 0;
    bool valido = entrada["ordenes"].is<JsonArray>() &&
                  entrada["ordenes"].size() <= central::maximoDesvios;

    if (valido) {
        for (JsonVariant orden : entrada["ordenes"].as<JsonArray>()) {
            if (!orden["d"].is<uint16_t>() || !orden["s"].is<uint8_t>()) {
                valido = false;
                break;
            }

            ordenes[cantidad++] = {orden["d"].as<uint16_t>(), orden["s"].as<uint8_t>()};
        }
    }

    switch (!valido ? I::noValido
                    : central::moverDesvios(ordenes, cantidad, entrada["conTrenes"] | false)) {
        case I::ok:             correcto(202); break;
        case I::noValido:       error(400, "Esa orden de desvíos no es válida."); break;
        case I::sinCentral:     error(503, "La Z21 no responde."); break;
        case I::ocupada:        error(409, "Ahora no se pueden mover los desvíos: hay una demo, una prueba u otras órdenes en marcha."); break;
        case I::trenesEnMarcha: error(409, "Hay trenes en marcha.", "conTrenes"); break;
        default:                error(409, "La vía está sin corriente o parada. Reanuda la marcha en Mandos."); break;
    }
}

void numerarDetector() {
    if (!comprobarAdministrador()) {
        return;
    }

    JsonDocument entrada;

    if (!leerJson(entrada)) {
        return;
    }

    using I = central::InicioCv;
    const int direccion = entrada["direccion"] | 0;

    switch (direccion < 1 || direccion > 255
                ? I::noValido
                : central::numerarDetector(static_cast<uint16_t>(direccion))) {
        case I::ok:         correcto(202); break;
        case I::noValido:   error(400, "El número va del 1 al 255.", "direccion"); break;
        case I::sinCentral: error(503, "La Z21 no responde."); break;
        case I::ocupada:    error(409, "La placa está ocupada. Espera a que acabe lo que está en marcha."); break;
        default:            error(409, "La vía tiene que estar encendida y todos los trenes parados."); break;
    }
}

void acabarDemo() {
    if (comprobarPeticion()) {
        central::acabarDemo();
        correcto();
    }
}

void empezarDemo() {
    JsonDocument entrada;

    if (!comprobarPeticion() || !leerJson(entrada)) {
        return;
    }

    demo::Plan plan{};
    const JsonArrayConst trenes = entrada["trenes"].as<JsonArrayConst>();
    bool bien = trenes.size() >= 1 && trenes.size() <= demo::kMaxTrenes &&
                entrada["porTurnos"].is<bool>() && entrada["sinPagina"].is<bool>() &&
                entrada["marchaS"].is<uint16_t>() && entrada["paradaS"].is<uint16_t>() &&
                entrada["duracionS"].is<uint32_t>();

    for (JsonVariantConst x : trenes) {
        if (!bien || !x["loco"].is<uint16_t>() || !x["velocidad"].is<uint8_t>() ||
            !x["adelante"].is<bool>() || !x["luces"].is<int8_t>() ||
            !x["motor"].is<int8_t>() || !x["bocina"].is<int8_t>()) {
            bien = false;
            break;
        }

        plan.trenes[plan.cantidad++] = {
            x["loco"].as<uint16_t>(), x["velocidad"].as<uint8_t>(),
            x["adelante"].as<bool>(), x["luces"].as<int8_t>(),
            x["motor"].as<int8_t>(), x["bocina"].as<int8_t>()};
    }

    plan.porTurnos = entrada["porTurnos"] | false;
    plan.sinPagina = entrada["sinPagina"] | false;
    plan.marchaS = entrada["marchaS"] | 0;
    plan.paradaS = entrada["paradaS"] | 0;
    plan.duracionS = entrada["duracionS"] | 0;

    switch (bien ? central::empezarDemo(plan) : central::InicioCv::noValido) {
        case central::InicioCv::ok:
            correcto(202);
            break;
        case central::InicioCv::ocupada:
            error(409, "La placa está ocupada. Prueba otra vez en unos segundos.");
            break;
        case central::InicioCv::sinCentral:
            error(503, "La Z21 no responde.");
            break;
        case central::InicioCv::trenesEnMarcha:
        case central::InicioCv::viaNoEncendida:
            error(409, "La vía tiene que estar encendida y todos los trenes parados.");
            break;
        case central::InicioCv::noValido:
            error(400, "Los datos de la demo no son válidos.");
            break;
    }
}

void empezarPruebaVolumen() {
    if (!comprobarPeticion()) {
        return;
    }

    JsonDocument entrada;

    if (!leerJson(entrada)) {
        return;
    }

    central::Bocina bocinas[central::maximoBocinas];
    size_t cantidad = 0;

    for (JsonVariantConst x : entrada["bocinas"].as<JsonArrayConst>()) {
        if (cantidad == central::maximoBocinas || !x["loco"].is<uint16_t>() ||
            !x["funcion"].is<uint8_t>() || !x["momento"].is<uint32_t>()) {
            error(400, "La lista de bocinas no es válida.", "bocinas");
            return;
        }

        bocinas[cantidad++] = {x["loco"].as<uint16_t>(), x["funcion"].as<uint8_t>(),
                               x["momento"].as<uint32_t>()};
    }

    switch (central::empezarPrueba(bocinas, cantidad)) {
        case central::InicioCv::ok:
            correcto(202);
            break;
        case central::InicioCv::ocupada:
            error(409, "La placa está ocupada. Prueba otra vez en unos segundos.");
            break;
        case central::InicioCv::sinCentral:
            error(503, "La Z21 no responde.");
            break;
        case central::InicioCv::trenesEnMarcha:
        case central::InicioCv::viaNoEncendida:
            error(409, "La vía tiene que estar encendida y todos los trenes parados.");
            break;
        case central::InicioCv::noValido:
            error(400, "La lista de bocinas no es válida.", "bocinas");
            break;
    }
}

void pruebaVolumen() {
    if (!comprobarPeticion()) {
        return;
    }

    JsonDocument documento;
    central::escribirPrueba(documento.to<JsonObject>());
    responder(200, documento);
}

void cancelarPruebaVolumen() {
    if (!comprobarPeticion()) {
        return;
    }

    central::cancelarPrueba();
    correcto();
}

void cvsGuardados() {
    if (!comprobarPeticion()) {
        return;
    }

    JsonDocument documento;
    leerCvsGuardados(documento);
    responder(200, documento);
}

// En modo programación no se dice qué máquina contesta: se sabe por su CV 1, que
// solo vale si el CV 29 dice dirección corta. Una lectura suelta puede fallar,
// así que solo se guarda un CV leído dos veces con el mismo valor.
void guardarLeidos(JsonArrayConst cvs) {
    int direccion = 0;
    int configuracion = -1;

    for (JsonVariantConst x : cvs) {
        if (x["valor"].is<int>()) {
            if (x["cv"].as<int>() == 1) {
                direccion = x["valor"].as<int>();
            } else if (x["cv"].as<int>() == 29) {
                configuracion = x["valor"].as<int>();
            }
        }
    }

    if (direccion < 1 || direccion > 127 || configuracion < 0 || (configuracion & 32) != 0) {
        return;
    }

    for (size_t i = 0; i + 1 < cvs.size(); ++i) {
        if (cvs[i]["valor"].is<int>() && cvs[i + 1]["valor"].is<int>() &&
            cvs[i]["cv"].as<int>() == cvs[i + 1]["cv"].as<int>() &&
            cvs[i]["valor"].as<int>() == cvs[i + 1]["valor"].as<int>()) {
            guardarCv(direccion, cvs[i]["cv"].as<unsigned>(), cvs[i]["valor"].as<int>());
        }
    }
}

void cvsLeidos() {
    if (!comprobarPeticion()) {
        return;
    }

    JsonDocument documento;
    JsonObject raiz = documento.to<JsonObject>();
    central::escribirCvs(raiz);

    if (!raiz["leyendo"].as<bool>()) {
        guardarLeidos(raiz["cvs"].as<JsonArrayConst>());
    }

    responder(200, documento);
}

void reiniciar() {
    if (!comprobarAdministrador()) {
        return;
    }

    correcto();
    solicitarReinicio();
}

void fabrica() {
    if (!comprobarAdministrador()) {
        return;
    }

    JsonDocument entrada;

    if (!leerJson(entrada)) {
        return;
    }

    const JsonString confirmacion = entrada["confirmar"].as<JsonString>();

    if (confirmacion.isNull() ||
        confirmacion.size() != 6 ||
        memcmp(confirmacion.c_str(), "BORRAR", 6) != 0) {
        error(400, "Escribe BORRAR para confirmar.", "confirmar");
        return;
    }

    if (!borrarAjustes()) {
        error(500, "No se han podido borrar los ajustes.");
        return;
    }

    fabricaPendiente = true;
    correcto();
    solicitarReinicio();
}

// Programa o foto. El cuerpo llega a trozos antes de poder contestar: aquí se apunta lo
// que pase, y después responde actualizarPrograma() o guardarFoto().
struct {
    bool recibido = false;
    bool admitido = false;
    const char* fallo = nullptr;
} envio;

void abandonarEnvio() {
    programa::abandonar();
    tarjeta::abandonarFoto();
}

void recibir(bool foto) {
    // Un formulario llega por otro camino, y entonces no hay web.raw().
    if (web.header("Content-Type").startsWith("multipart/")) {
        return;
    }

    HTTPRaw& trozo = web.raw();
    const size_t total = static_cast<size_t>(web.clientContentLength());

    if (trozo.status == RAW_START) {
        bool caducado = false;
        envio = {};
        envio.recibido = true;
        abandonarEnvio();

        if (quienEs(caducado) != Rol::administrador) {
            // El 401 llega después; lo que no puede ser lo que dice, ni se lee.
            if (total > (foto ? tarjeta::maximaFoto : programa::hueco())) {
                web.client().stop();
            }
        } else if (!foto && guardados.claveWeb.isEmpty() && claveAdmin.isEmpty()) {
            envio.fallo = "Pon antes una clave: sin ella, cualquiera podría cambiar el programa.";
        } else if (web.header("X-Tren") != "1" ||
                   web.header("Content-Type") != (foto ? "image/jpeg" : "application/octet-stream")) {
            envio.fallo = "La petición no viene de las páginas de la placa.";
        } else if (reinicioPendiente) {
            envio.fallo = "La placa se está reiniciando.";
        } else if (central::ocupada()) {
            // Mientras llega, la web no atiende los mandos.
            envio.fallo = "Para los trenes y espera a que acabe lo que está en marcha.";
        } else if (foto) {
            envio.fallo = tarjeta::empezarFoto(web.header("X-Foto"), total);
            envio.admitido = true;
        } else {
            envio.admitido = true;
        }
        return;
    }

    if (trozo.status == RAW_ABORTED) {
        abandonarEnvio();
        envio = {};
        return;
    }

    if (trozo.status != RAW_WRITE || !envio.admitido || envio.fallo != nullptr) {
        return;
    }

    if (foto) {
        envio.fallo = tarjeta::seguirFoto(trozo.buf, trozo.currentSize);
        return;
    }

    if (trozo.totalSize == trozo.currentSize) {
        envio.fallo = programa::empezar(trozo.buf, trozo.currentSize, total);
    }

    if (envio.fallo == nullptr) {
        envio.fallo = programa::escribir(trozo.buf, trozo.currentSize);
    }
}

void recibirPrograma() { recibir(false); }
void recibirFoto() { recibir(true); }

// Contesta si algo ha ido mal. «terminar» solo se llama si ha llegado todo.
bool envioBueno(const char* (*terminar)()) {
    const auto este = envio;
    envio = {};

    if (!autenticar(true)) {
        abandonarEnvio();
        return false;
    }

    const char* fallo = este.fallo;

    if (fallo == nullptr) {
        fallo = este.recibido && este.admitido ? terminar() : "No ha llegado nada.";
    }

    if (fallo != nullptr) {
        abandonarEnvio();
        error(400, fallo);
        return false;
    }

    return true;
}

void actualizarPrograma() {
    if (envioBueno(programa::terminar)) {
        correcto();
        solicitarReinicio();
    }
}

void guardarFoto() {
    if (envioBueno(tarjeta::terminarFoto)) {
        correcto();
    }
}

void verFotos() {
    if (!comprobarPeticion()) {
        return;
    }

    JsonDocument documento;
    documento["tarjeta"] = tarjeta::lista();
    tarjeta::escribirFotos(documento["fotos"].to<JsonArray>());
    responder(200, documento);
}

void quitarFoto() {
    JsonDocument entrada;

    if (!comprobarAdministrador() || !leerJson(entrada)) {
        return;
    }

    if (!tarjeta::borrarFoto(entrada["nombre"].as<String>())) {
        error(404, "Esa foto no está en la microSD.");
        return;
    }

    correcto();
}

void verTarjeta() {
    if (!comprobarAdministrador()) {
        return;
    }

    if (!tarjeta::lista()) {
        tarjeta::buscar();
    }

    JsonDocument documento;
    tarjeta::escribirEstado(documento.to<JsonObject>(), true);
    responder(200, documento);
}

void formatearTarjeta() {
    JsonDocument entrada;

    if (!comprobarAdministrador() || !leerJson(entrada)) {
        return;
    }

    if (entrada["confirmar"] != "BORRAR") {
        error(400, "Escribe BORRAR para confirmar.", "confirmar");
        return;
    }

    if (central::ocupada()) {
        error(409, "Para los trenes y espera a que acabe lo que está en marcha.");
        return;
    }

    if (!tarjeta::formatear()) {
        error(500, "No se ha podido formatear la tarjeta. Sácala, vuelve a ponerla y repite.");
        return;
    }

    correcto();
}

void desconocida() {
    if (!comprobarPeticion()) {
        return;
    }

    // Las comprobaciones de portal cautivo llegan con distintos nombres
    // de servidor. Solo se redirigen las peticiones recibidas por el AP.
    if (web.method() == HTTP_GET &&
        red::puntoAccesoActivo() &&
        web.client().localIP() == WiFi.softAPIP() &&
        !web.uri().startsWith("/api/")) {
        cabecerasComunes();
        web.sendHeader("Location", "http://192.168.4.1/");
        web.send(302, "text/plain; charset=utf-8", "");
        return;
    }

    error(404, "No se ha encontrado el recurso solicitado.");
}

} // namespace

void conservarFotos() {
#ifndef TREN_SIN_FOTOS
    for (const auto& serie : fotosDeSerie) {
        if (!tarjeta::lista()) {
            return;
        }

        const size_t largo = static_cast<size_t>(serie.fin - serie.inicio);

        if (tarjeta::abrirFoto(serie.nombre) || tarjeta::empezarFoto(serie.nombre, largo) != nullptr) {
            continue;
        }

        const char* fallo = nullptr;

        for (size_t i = 0; i < largo && fallo == nullptr; i += 4096) {
            fallo = tarjeta::seguirFoto(serie.inicio + i, min<size_t>(4096, largo - i));
        }

        if (fallo == nullptr) {
            tarjeta::terminarFoto();
        }
    }
#endif
}

void escribirPlaca(JsonObject placa) {
    placa["temperaturaC"] = temperatureRead();
    placa["ram"]["libre"] = ESP.getFreeHeap();
    placa["ram"]["total"] = ESP.getHeapSize();
    placa["ram"]["minima"] = ESP.getMinFreeHeap();
    placa["psram"]["libre"] = ESP.getFreePsram();
    placa["psram"]["total"] = ESP.getPsramSize();
    placa["flash"]["usada"] = flashUsada;
    placa["flash"]["total"] = flashTotal;
}

void iniciar() {
    guardados = ajustes;
    claveAdmin = leerClaveAdmin();
    tracks::iniciar();
    // Obliga a recorrer la flash: una sola vez.
    flashUsada = ESP.getSketchSize();
    flashTotal = ESP.getFreeSketchSpace();   // el otro hueco de programa, igual de grande

    web.collectHeaders(
        cabeceras,
        sizeof(cabeceras) / sizeof(cabeceras[0])
    );

    web.on("/", HTTP_GET, pagina);
    web.on("/mandos", HTTP_GET, mandosWeb);
    web.on("/trenes", HTTP_GET, trenesWeb);
    web.on("/tracks", HTTP_GET, tracksWeb);
    web.on("/editor", HTTP_GET, editorWeb);
    web.on("/demo", HTTP_GET, demoWeb);
    web.on("/tele", HTTP_GET, [] { enviarComprimido("text/html; charset=utf-8", teleHtml, teleHtmlFin); });
    web.on("/api/demo", HTTP_GET, verDemo);
    web.on("/api/demo", HTTP_POST, empezarDemo);
    web.on("/api/demo/acabar", HTTP_POST, acabarDemo);
    web.on(UriBraces("/fotos/{}"), HTTP_GET, enviarFoto);
    web.on("/api/registro", HTTP_GET, verRegistro);
    web.on("/api/registro/archivo", HTTP_GET, verArchivoRegistro);
    web.on("/api/desvios", HTTP_GET, verDesvios);
    web.on("/api/desvios", HTTP_POST, moverDesvios);
    web.on("/api/detectores", HTTP_GET, verDetectores);
    web.on("/api/detectores/numerar", HTTP_POST, numerarDetector);

    web.on("/api/fotos", HTTP_GET, verFotos);
    web.on("/api/fotos", HTTP_PUT, guardarFoto, recibirFoto);
    web.on("/api/fotos/borrar", HTTP_POST, quitarFoto);
    web.on("/icono.svg", HTTP_GET, [] { enviarComprimido("image/svg+xml", iconoSvg, iconoSvgFin); });
    web.on("/estilo.css", HTTP_GET, [] { enviarComprimido("text/css; charset=utf-8", estiloCss, estiloCssFin); });
    web.on("/letra-titulos.woff2", HTTP_GET, [] { enviarLetra(letraTitulos, letraTitulosFin); });
    web.on("/letra-texto.woff2", HTTP_GET, [] { enviarLetra(letraTexto, letraTextoFin); });
    web.on("/apple-touch-icon.png", HTTP_GET, [] {   // iOS no admite SVG
        cabecerasComunes();
        web.send_P(200, "image/png", reinterpret_cast<const char*>(iconoPng), iconoPngFin - iconoPng);
    });
    web.on("/tren.webmanifest", HTTP_GET, [] { enviarComprimido("application/manifest+json", manifiesto, manifiestoFin); });
    web.on("/idioma.js", HTTP_GET, [] { enviarGuion(idiomaJs, idiomaJsFin); });
    web.on("/textos-gl.js", HTTP_GET, [] { enviarGuion(textosGl, textosGlFin); });
    web.on("/textos-en.js", HTTP_GET, [] { enviarGuion(textosEn, textosEnFin); });
    web.on("/pie.js", HTTP_GET, [] { enviarGuion(pieJs, pieJsFin); });
    web.on("/volumen.js", HTTP_GET, [] { enviarGuion(volumenJs, volumenJsFin); });
    web.on("/programas.js", HTTP_GET, [] { enviarGuion(programasJs, programasJsFin); });
    web.on("/circuitos.js", HTTP_GET, [] { enviarGuion(circuitosJs, circuitosJsFin); });
    web.on("/vias.js", HTTP_GET, [] { enviarGuion(viasJs, viasJsFin); });
    web.on("/trazado.js", HTTP_GET, [] { enviarGuion(trazadoJs, trazadoJsFin); });
    web.on("/proponer.js", HTTP_GET, [] { enviarGuion(proponerJs, proponerJsFin); });
    web.on("/niveles.js", HTTP_GET, [] { enviarGuion(nivelesJs, nivelesJsFin); });
    web.on("/circula.js", HTTP_GET, [] { enviarGuion(circulaJs, circulaJsFin); });
    web.on("/malla.js", HTTP_GET, [] { enviarGuion(mallaJs, mallaJsFin); });
    web.on("/vista3d.js", HTTP_GET, [] { enviarGuion(vista3dJs, vista3dJsFin); });
    web.on("/tres-188.js", HTTP_GET, [] { enviarBiblioteca(tresJs, tresJsFin); });
    web.on("/obrero.js", HTTP_GET, [] { enviarGuion(obreroJs, obreroJsFin); });
    web.on("/api/trenes", HTTP_GET, trenesJson);
    web.on("/api/tracks", HTTP_GET, verTracks);
    web.on("/api/tracks", HTTP_PUT, guardarTrack);
    web.on("/api/tracks/borrar", HTTP_POST, borrarTrack);
    web.on("/api/disenos", HTTP_GET, verTracks);
    web.on("/api/disenos", HTTP_PUT, guardarTrack);
    web.on("/api/disenos/borrar", HTTP_POST, borrarTrack);

    web.on("/api/mandos/latido", HTTP_POST, mandoLatido);
    web.on("/api/mandos/conducir", HTTP_POST, mandoConducir);
    web.on("/api/mandos/funcion", HTTP_POST, mandoFuncion);
    web.on("/api/mandos/stop", HTTP_POST, mandoStop);
    web.on("/api/mandos/reanudar", HTTP_POST, mandoReanudar);
    web.on("/api/mandos/corriente", HTTP_POST, mandoCorriente);

    web.on("/api/acceso", HTTP_GET, acceso);
    web.on("/api/yo", HTTP_GET, quienSoy);
    web.on("/api/programa", HTTP_POST, actualizarPrograma, recibirPrograma);
    web.on("/api/tarjeta", HTTP_GET, verTarjeta);
    web.on("/api/tarjeta/formatear", HTTP_POST, formatearTarjeta);
    web.on("/api/estado", HTTP_GET, estado);
    web.on("/api/config", HTTP_GET, obtenerConfig);
    web.on("/api/config", HTTP_PUT, modificarConfig);

    web.on("/api/wifi/buscar", HTTP_POST, buscarWifi);
    web.on("/api/wifi/redes", HTTP_GET, redesWifi);

    web.on("/api/z21/buscar", HTTP_POST, buscarZ21);
    web.on("/api/z21/encontradas", HTTP_GET, centralesEncontradas);

    web.on("/api/cv/leer", HTTP_POST, leerCv);
    web.on("/api/cv", HTTP_GET, cvsLeidos);
    web.on("/api/cv/via", HTTP_POST, leerCvEnVia);
    web.on("/api/cv/via", HTTP_GET, cvEnVia);
    web.on("/api/cv/guardados", HTTP_GET, cvsGuardados);
    web.on("/api/volumen/prueba", HTTP_POST, empezarPruebaVolumen);
    web.on("/api/volumen/prueba", HTTP_GET, pruebaVolumen);
    web.on("/api/volumen/cancelar", HTTP_POST, cancelarPruebaVolumen);

    web.on("/api/reiniciar", HTTP_POST, reiniciar);
    web.on("/api/fabrica", HTTP_POST, fabrica);

    web.onNotFound(desconocida);

    // No se habilita CORS.
    web.begin();
}

void recordarCv(unsigned loco, unsigned cv, int valor) {
    guardarCv(loco, cv, valor);
}

void solicitarReinicio() {
    if (!reinicioPendiente) {
        central::prepararReinicio();
        inicioReinicio = millis();
        reinicioPendiente = true;
    }
}

void actualizar() {
    if (reinicioPendiente &&
        static_cast<uint32_t>(millis() - inicioReinicio) >= demoraReinicio) {
        ESP.restart();
        return;
    }

    if (!fabricaPendiente && !reinicioPendiente) {
        web.handleClient();
    }
}

} // namespace servidor
