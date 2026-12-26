#include "red.hpp"
#include "ajustes.hpp"

#include <Network.h>
#include <ETH.h>
#include <WiFi.h>
#include <SPI.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <esp_wifi.h>
#include <esp_netif.h>
#include <atomic>

namespace red {
namespace {

constexpr int pinMosi = 11;
constexpr int pinMiso = 12;
constexpr int pinSclk = 13;
constexpr int pinCs = 14;
constexpr int pinInt = 10;
constexpr int pinRst = 9;

constexpr uint32_t esperaAP = 30000;
constexpr uint32_t cierreAP = 120000;
constexpr uint32_t intervaloReintento = 15000;
constexpr uint32_t intervaloMdns = 5000;
constexpr size_t maximoRedes = 30;

const IPAddress ipAP(192, 168, 4, 1);
const IPAddress mascaraAP(255, 255, 255, 0);
const IPAddress sinDireccion(0, 0, 0, 0);

enum Bandera : uint32_t {
    cambioCable = 1U << 0,
    caidaCable = 1U << 1,
    cambioWifi = 1U << 2,
    caidaWifi = 1U << 3,
    cambioAP = 1U << 4
};

std::atomic<uint32_t> eventos{0};
std::atomic<uint8_t> motivoWifi{0};

struct RedEncontrada {
    String ssid;
    int32_t senal = 0;
    bool abierta = false;
};

RedEncontrada redes[maximoRedes];
size_t numeroRedes = 0;

DNSServer dns;

bool ethernetIniciado = false;
bool ethernetConfigurado = false;
bool enlaceAnterior = false;
bool disponible = false;
bool conectado = false;
bool apActivo = false;
bool mdnsActivo = false;
bool buscando = false;
bool iniciarEscaneo = false;
bool conexionIniciada = false;

uint32_t generacion = 0;
uint32_t sinWifiDesde = 0;
uint32_t conWifiDesde = 0;
uint32_t ultimoIntento = 0;
uint32_t ultimoIntentoAP = 0;
uint32_t ultimoIntentoMdns = 0;
uint32_t ultimoIntentoCable = 0;
uint32_t ultimaRuta = 0;

String nombreAP;
String errorWifi;

bool transcurrido(uint32_t ahora, uint32_t inicio, uint32_t periodo) {
    return static_cast<uint32_t>(ahora - inicio) >= periodo;
}

void eventoRed(arduino_event_id_t evento, arduino_event_info_t info) {
    uint32_t marcas = 0;

    switch (evento) {
        case ARDUINO_EVENT_ETH_START:
        case ARDUINO_EVENT_ETH_CONNECTED:
        case ARDUINO_EVENT_ETH_GOT_IP:
            marcas = cambioCable;
            break;

        case ARDUINO_EVENT_ETH_DISCONNECTED:
        case ARDUINO_EVENT_ETH_LOST_IP:
        case ARDUINO_EVENT_ETH_STOP:
            marcas = cambioCable | caidaCable;
            break;

        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
            marcas = cambioWifi;
            break;

        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            motivoWifi.store(
                info.wifi_sta_disconnected.reason,
                std::memory_order_relaxed
            );
            marcas = cambioWifi | caidaWifi;
            break;

        case ARDUINO_EVENT_WIFI_STA_LOST_IP:
            marcas = cambioWifi | caidaWifi;
            break;

        case ARDUINO_EVENT_WIFI_AP_START:
        case ARDUINO_EVENT_WIFI_AP_STOP:
            marcas = cambioAP;
            break;

        default:
            break;
    }

    if (marcas != 0) {
        eventos.fetch_or(marcas, std::memory_order_release);
    }
}

String descripcionErrorWifi(uint8_t motivo) {
    switch (motivo) {
        case WIFI_REASON_NO_AP_FOUND:
            return "No se encuentra la red WiFi.";

        case WIFI_REASON_AUTH_FAIL:
        case WIFI_REASON_AUTH_EXPIRE:
        case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
        case WIFI_REASON_HANDSHAKE_TIMEOUT:
            return "No se ha podido autenticar en la red WiFi.";

        case WIFI_REASON_BEACON_TIMEOUT:
            return "Se ha perdido la señal WiFi.";

        case WIFI_REASON_ASSOC_FAIL:
            return "No se ha podido conectar al punto de acceso.";

        default:
            return "Se ha perdido la conexión WiFi. Se volverá a intentar.";
    }
}

void elegirWifi() {
    // La casa y la Z21 pueden compartir direcciones de la misma subred.
    // La salida general corresponde siempre a la estación WiFi.
    // El socket UDP de la Z21 fuerza su propia salida por Ethernet.
    if (WiFi.STA.netif() != nullptr) {
        Network.setDefaultInterface(WiFi.STA);
    }
}

bool configurarCable() {
    IPAddress ip;
    IPAddress mascara;

    if (!ip.fromString(ajustes.cable.ip) ||
        !mascara.fromString(ajustes.cable.mascara)) {
        return false;
    }

    // ETH.config con dirección fija detiene el cliente DHCP de Ethernet.
    return ETH.config(
        ip,
        sinDireccion,
        mascara,
        sinDireccion,
        sinDireccion
    );
}

void iniciarCable(uint32_t ahora) {
    ultimoIntentoCable = ahora;

    if (!ethernetIniciado) {
        ethernetIniciado = ETH.begin(
            ETH_PHY_W5500,
            1,
            pinCs,
            pinInt,
            pinRst,
            SPI
        );
    }

    if (ethernetIniciado) {
        ETH.setHostname(ajustes.nombre.c_str());
        ethernetConfigurado = configurarCable();
    }

    elegirWifi();
}

void conectarWifi(uint32_t ahora) {
    if (!ajustes.wifi.activo || ajustes.wifi.ssid.isEmpty() ||
        buscando || iniciarEscaneo) {
        return;
    }

    ultimoIntento = ahora;

    if (!conexionIniciada) {
        WiFi.begin(
            ajustes.wifi.ssid.c_str(),
            ajustes.wifi.clave.isEmpty() ? nullptr : ajustes.wifi.clave.c_str()
        );

        conexionIniciada = true;
    } else {
        // Solo se vuelve a conectar la estación. El AP conserva sus clientes.
        const esp_err_t resultado = esp_wifi_connect();

        if (resultado != ESP_OK && resultado != ESP_ERR_WIFI_CONN) {
            errorWifi = "No se ha podido iniciar la conexión WiFi.";
        }
    }

    elegirWifi();
}

void abrirAP(uint32_t ahora) {
    ultimoIntentoAP = ahora;

    if (ajustes.claveAP.length() != 10) {
        return;
    }

    if (!WiFi.mode(WIFI_AP_STA)) {
        return;
    }

    if (!WiFi.softAPConfig(ipAP, ipAP, mascaraAP)) {
        WiFi.enableAP(false);
        elegirWifi();
        return;
    }

    // La clave no vacía de diez caracteres activa WPA2-PSK.
    if (!WiFi.softAP(nombreAP.c_str(), ajustes.claveAP.c_str(), 1, 0, 4)) {
        WiFi.enableAP(false);
        elegirWifi();
        return;
    }

    dns.setErrorReplyCode(DNSReplyCode::NoError);
    dns.start(53, "*", ipAP);

    apActivo = true;
    elegirWifi();
}

void cerrarAP() {
    dns.stop();
    WiFi.softAPdisconnect(true);
    apActivo = false;
    elegirWifi();
}

void detenerMdns() {
    if (mdnsActivo) {
        MDNS.end();
        mdnsActivo = false;
    }
}

void actualizarMdns(uint32_t ahora) {
    if (!conectado) {
        detenerMdns();
        return;
    }

    if (!mdnsActivo &&
        transcurrido(ahora, ultimoIntentoMdns, intervaloMdns)) {
        ultimoIntentoMdns = ahora;

        if (MDNS.begin(ajustes.nombre.c_str())) {
            MDNS.addService("http", "tcp", 80);
            mdnsActivo = true;
        }
    }
}

void insertarRed(const String& ssid, int32_t senal, bool abierta) {
    if (ssid.isEmpty()) {
        return;
    }

    for (size_t i = 0; i < numeroRedes; ++i) {
        if (redes[i].ssid != ssid) {
            continue;
        }

        if (redes[i].senal >= senal) {
            return;
        }

        for (size_t j = i + 1; j < numeroRedes; ++j) {
            redes[j - 1] = redes[j];
        }

        --numeroRedes;
        break;
    }

    size_t posicion = 0;

    while (posicion < numeroRedes && redes[posicion].senal >= senal) {
        ++posicion;
    }

    if (posicion >= maximoRedes) {
        return;
    }

    if (numeroRedes < maximoRedes) {
        ++numeroRedes;
    }

    for (size_t i = numeroRedes - 1; i > posicion; --i) {
        redes[i] = redes[i - 1];
    }

    redes[posicion].ssid = ssid;
    redes[posicion].senal = senal;
    redes[posicion].abierta = abierta;
}

void actualizarEscaneo() {
    if (iniciarEscaneo) {
        iniciarEscaneo = false;
        numeroRedes = 0;
        WiFi.scanDelete();

        const int16_t resultado = WiFi.scanNetworks(true, false, false, 120);
        buscando = resultado == WIFI_SCAN_RUNNING || resultado >= 0;
    }

    if (!buscando) {
        return;
    }

    const int16_t cantidad = WiFi.scanComplete();

    if (cantidad == WIFI_SCAN_RUNNING) {
        return;
    }

    numeroRedes = 0;

    for (int16_t i = 0; i < cantidad; ++i) {
        insertarRed(
            WiFi.SSID(i),
            WiFi.RSSI(i),
            WiFi.encryptionType(i) == WIFI_AUTH_OPEN
        );
    }

    WiFi.scanDelete();
    buscando = false;
}

} // namespace

void iniciar() {
    const uint32_t ahora = millis();

    sinWifiDesde = ahora;
    ultimoIntento = ahora;
    ultimoIntentoAP = ahora - 5000U;
    ultimoIntentoMdns = ahora - intervaloMdns;

    Network.begin();
    Network.onEvent(eventoRed);

    WiFi.persistent(false);
    WiFi.setAutoReconnect(false);

    SPI.begin(pinSclk, pinMiso, pinMosi, pinCs);

    iniciarCable(ahora);

    WiFi.mode(WIFI_STA);
    // Dormida entre avisos del router, la radio tarda de 100 a 250 ms en contestar.
    WiFi.setSleep(false);
    WiFi.setHostname(ajustes.nombre.c_str());

    // Sin dirección IPv6, el Mac y el iPad esperan 5 s cada vez que buscan
    // «tren.local», porque nadie contesta a esa parte de la pregunta.
    WiFi.enableIPv6();

    uint8_t mac[6]{};
    WiFi.macAddress(mac);

    char nombre[16];
    snprintf(
        nombre,
        sizeof(nombre),
        "Tren-%02X%02X",
        static_cast<unsigned>(mac[4]),
        static_cast<unsigned>(mac[5])
    );

    nombreAP = nombre;

    elegirWifi();
    conectarWifi(ahora);
}

void actualizar() {
    const uint32_t ahora = millis();
    const uint32_t marcas = eventos.exchange(0, std::memory_order_acquire);

    if ((!ethernetIniciado || !ethernetConfigurado) &&
        transcurrido(ahora, ultimoIntentoCable, 5000)) {
        iniciarCable(ahora);
    }

    const bool enlace = ethernetIniciado && ETH.linkUp();

    if ((marcas & caidaCable) != 0 || (enlaceAnterior && !enlace)) {
        disponible = false;
        ++generacion;
    }

    if (ethernetIniciado && enlace &&
        (!enlaceAnterior || (marcas & caidaCable) != 0)) {
        ethernetConfigurado = configurarCable();
        ultimoIntentoCable = ahora;
    }

    enlaceAnterior = enlace;

    const bool cableAhora =
        enlace && ethernetConfigurado &&
        ETH.localIP().toString() == ajustes.cable.ip;

    if (cableAhora != disponible) {
        disponible = cableAhora;
        ++generacion;
    }

    const bool wifiAhora =
        ajustes.wifi.activo &&
        WiFi.status() == WL_CONNECTED &&
        WiFi.localIP() != sinDireccion;

    if ((marcas & caidaWifi) != 0) {
        detenerMdns();

        if (conectado) {
            sinWifiDesde = ahora;
        }

        conectado = false;

        if (ajustes.wifi.activo) {
            errorWifi = descripcionErrorWifi(
                motivoWifi.load(std::memory_order_relaxed)
            );
        }
    }

    if (wifiAhora != conectado) {
        conectado = wifiAhora;

        if (conectado) {
            conWifiDesde = ahora;
            errorWifi = "";
            ultimoIntentoMdns = ahora - intervaloMdns;
            elegirWifi();
        } else {
            sinWifiDesde = ahora;
            detenerMdns();
        }
    }

    if (marcas != 0 || transcurrido(ahora, ultimaRuta, 5000)) {
        elegirWifi();
        ultimaRuta = ahora;
    }

    actualizarEscaneo();

    if (!conectado) {
        if (transcurrido(ahora, ultimoIntento, intervaloReintento)) {
            conectarWifi(ahora);
        }

        if (!apActivo &&
            transcurrido(ahora, sinWifiDesde, esperaAP) &&
            transcurrido(ahora, ultimoIntentoAP, 5000)) {
            abrirAP(ahora);
        }
    } else if (apActivo && transcurrido(ahora, conWifiDesde, cierreAP)) {
        cerrarAP();
    }

    if (apActivo) {
        dns.processNextRequest();
    }

    actualizarMdns(ahora);
}

bool cableDisponible() {
    return disponible;
}

uint32_t generacionCable() {
    return generacion;
}

bool wifiConectada() {
    return conectado;
}

bool puntoAccesoActivo() {
    return apActivo;
}

void escribirEstado(JsonObject destino) {
    JsonObject cable = destino["cable"].to<JsonObject>();
    cable["enlace"] = ethernetIniciado && ETH.linkUp();
    cable["ip"] = ethernetConfigurado ? ETH.localIP().toString() : String();
    cable["mac"] = ethernetIniciado ? ETH.macAddress() : String();

    JsonObject wifi = destino["wifi"].to<JsonObject>();
    wifi["conectado"] = conectado;
    wifi["ssid"] = ajustes.wifi.ssid;
    wifi["ip"] = conectado ? WiFi.localIP().toString() : String();
    wifi["senal"] = conectado ? WiFi.RSSI() : 0;
    wifi["error"] = errorWifi;

    JsonObject ap = destino["puntoAcceso"].to<JsonObject>();
    ap["activo"] = apActivo;
    ap["ssid"] = apActivo ? nombreAP : String();
    ap["ip"] = apActivo ? ipAP.toString() : String();
}

void iniciarBusquedaWifi() {
    if (!buscando && !iniciarEscaneo) {
        iniciarEscaneo = true;
    }
}

void escribirRedes(JsonObject destino) {
    destino["buscando"] = buscando || iniciarEscaneo;

    JsonArray lista = destino["redes"].to<JsonArray>();

    for (size_t i = 0; i < numeroRedes; ++i) {
        JsonObject elemento = lista.add<JsonObject>();

        // Los SSID se entregan exclusivamente como datos JSON.
        // La página debe mostrarlos con textContent, nunca mediante innerHTML.
        elemento["ssid"] = redes[i].ssid;
        elemento["senal"] = redes[i].senal;
        elemento["abierta"] = redes[i].abierta;
    }
}

} // namespace red
