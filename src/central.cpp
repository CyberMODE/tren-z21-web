#include "central.hpp"
#include "ajustes.hpp"
#include "red.hpp"
#include "rastreo.hpp"

#include <algorithm>
#include <ETH.h>
#include <z21.hpp>
#include <detectores.hpp>
#include <desvios.hpp>

#include <esp_netif.h>
#include <esp_timer.h>
#include <esp_system.h>
#include <esp_task_wdt.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <lwip/sockets.h>
#include <lwip/inet.h>
#include <net/if.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>

namespace central {
namespace {

constexpr uint32_t intervaloConsulta = 2000;
constexpr uint32_t intervaloEnvio = 25;
constexpr uint32_t intervaloBusqueda = 35;
constexpr uint32_t esperaRespuestas = 1800;
constexpr uint32_t caducidad = 6500;
constexpr uint32_t reintentoSocket = 1000;
constexpr uint32_t intervaloSuscripcion = 30000;
constexpr uint32_t intervaloDetectores = 10000;   // por si se pierde un aviso
constexpr size_t maximoCentrales = 254;
constexpr size_t maximoDatagramasPorVuelta = 8;
constexpr size_t tamanoRecepcion = 1472;

struct Estado {
    bool recibido = false;
    uint64_t ultimaRespuesta = 0;
    uint32_t serie = 0;
    String modelo;
    String firmware;
    float tension = 0;
    float corriente = 0;
    int16_t temperatura = 0;
    const char* via = "desconocida";
};

struct Encontrada {
    uint32_t ip;
    uint32_t serie;
};

Estado estado;
mandos::Mandos trenes;
demo::Conductor conductor;
detectores::Tabla tablaDetectores;
uint32_t ultimosDetectores = 0;
desvios::Desvios colaDesvios;

// La tarea de la central y la del servidor web comparten todo lo de este
// archivo. Cada función pública entra con el cerrojo echado; nada espera
// dentro, así que se suelta enseguida.
SemaphoreHandle_t cerrojo = nullptr;

struct Cierre {
    Cierre() { xSemaphoreTakeRecursive(cerrojo, portMAX_DELAY); }
    ~Cierre() { xSemaphoreGiveRecursive(cerrojo); }
    Cierre(const Cierre&) = delete;
    Cierre& operator=(const Cierre&) = delete;
};
Encontrada encontradas[maximoCentrales]{};
size_t cantidadEncontradas = 0;
bool rastreada = false;   // ya se ha buscado fuera de la red del cable

int descriptor = -1;
uint8_t recepcion[tamanoRecepcion + 1];

uint32_t ipLocal = 0;
uint32_t ipCentral = 0;
uint32_t mascara = 0;
uint32_t generacion = 0;
uint32_t ultimoIntentoSocket = 0;
uint32_t ultimaConsulta = 0;
uint32_t ultimoEnvio = 0;
uint32_t ultimaSuscripcion = 0;
uint8_t pasoConsulta = 0;

bool buscando = false;
bool esperando = false;
uint32_t siguienteIP = 0;
uint32_t ultimaIP = 0;
uint32_t ultimoSondeo = 0;
uint32_t finSondeos = 0;
uint16_t sondas = 0;

// --- Lectura de CV -------------------------------------------------------
constexpr uint32_t esperaCv = 20000;      // byte a byte, la Z21 puede tardar mucho
constexpr uint32_t pausaCv = 60;
constexpr uint32_t repeticionCorriente = 400;
constexpr uint8_t intentosCorriente = 10;

enum class EstadoCv : uint8_t { pendiente, leido, sinRespuesta, corto, cancelado };

struct LecturaCv {
    uint16_t cv;
    uint8_t valor;
    EstadoCv estado;
    bool escribir;
};

enum class FaseCv : uint8_t { libre, leyendo, devolviendoCorriente };

LecturaCv lecturas[maximoCvs]{};
size_t cantidadLecturas = 0;
size_t lecturaActual = 0;
FaseCv faseCv = FaseCv::libre;
bool cvEnviado = false;
uint8_t intentosCv = 0;
uint32_t marcaCv = 0;
bool corrienteDevuelta = true;

// --- Lectura en marcha (RailCom) -----------------------------------------
constexpr uint32_t esperaVia = 1000;
constexpr uint8_t intentosVia = 4;

struct LecturaVia {
    uint16_t loco = 0;
    uint16_t cv = 0;
    uint8_t valor = 0;
    uint8_t intentos = 0;
    uint32_t marca = 0;
    EstadoCv estado = EstadoCv::cancelado;
};

LecturaVia lecturaVia;

uint64_t ahoraMs() {
    return static_cast<uint64_t>(esp_timer_get_time()) / 1000ULL;
}

bool transcurrido(uint32_t ahora, uint32_t inicio, uint32_t periodo) {
    return static_cast<uint32_t>(ahora - inicio) >= periodo;
}

void cerrarSocket() {
    if (descriptor >= 0) {
        close(descriptor);
        descriptor = -1;
    }

    pasoConsulta = 0;
}

bool abrirSocket(uint32_t ahora) {
    ultimoIntentoSocket = ahora;

    if (!red::cableDisponible() || ETH.netif() == nullptr) {
        return false;
    }

    struct ifreq interfaz{};

    if (esp_netif_get_netif_impl_name(
            ETH.netif(),
            interfaz.ifr_name
        ) != ESP_OK) {
        return false;
    }

    const int fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    if (fd < 0) {
        return false;
    }

    // La WiFi doméstica /24 y el cable /27 se solapan.
    // Elegir solo una IP de origen no garantiza la interfaz de salida.
    // SO_BINDTODEVICE obliga a lwIP a usar el W5500 incluso cuando
    // la ruta predeterminada y otra ruta válida pertenecen a la WiFi.
    if (setsockopt(
            fd,
            SOL_SOCKET,
            SO_BINDTODEVICE,
            &interfaz,
            sizeof(interfaz)
        ) != 0) {
        close(fd);
        return false;
    }

    const int flags = fcntl(fd, F_GETFL, 0);

    if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        close(fd);
        return false;
    }

    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_port = htons(0);
    local.sin_addr.s_addr = htonl(ipLocal);

    if (bind(fd, reinterpret_cast<sockaddr*>(&local), sizeof(local)) != 0) {
        close(fd);
        return false;
    }

    descriptor = fd;
    ultimaConsulta = ahora - intervaloConsulta;
    ultimoEnvio = ahora - intervaloEnvio;
    ultimaSuscripcion = ahora - intervaloSuscripcion;
    ultimosDetectores = ahora - intervaloDetectores;
    pasoConsulta = 0;

    return true;
}

bool enviar(uint32_t ip, const z21::Packet& paquete) {
    if (descriptor < 0 ||
        paquete.size == 0 ||
        paquete.size > sizeof(paquete.data)) {
        return false;
    }

    sockaddr_in destino{};
    destino.sin_family = AF_INET;
    destino.sin_port = htons(z21::kPort);
    destino.sin_addr.s_addr = htonl(ip);

    const ssize_t enviados = sendto(
        descriptor,
        paquete.data,
        paquete.size,
        MSG_DONTWAIT,
        reinterpret_cast<const sockaddr*>(&destino),
        sizeof(destino)
    );

    if (enviados < 0 &&
        (errno == EBADF || errno == ENOTSOCK || errno == ENETDOWN)) {
        cerrarSocket();
    }

    return enviados == paquete.size;
}

const char* modelo(uint32_t tipo) {
    switch (tipo) {
        case 0x200: return "z21 negra antigua";
        case 0x201: return "Z21 negra";
        case 0x202: return "SmartRail";
        case 0x203: return "z21 blanca";
        case 0x204: return "z21 start";
        case 0x211: return "Z21 XL";
        default:    return "Desconocido";
    }
}

String firmware(uint32_t bcd) {
    if (bcd == 0) {
        return String();
    }

    for (unsigned desplazamiento = 0; desplazamiento < 32; desplazamiento += 4) {
        if (((bcd >> desplazamiento) & 0x0FU) > 9U) {
            return String();
        }
    }

    char texto[16];

    snprintf(
        texto,
        sizeof(texto),
        "%lX.%02lX",
        static_cast<unsigned long>(bcd >> 8),
        static_cast<unsigned long>(bcd & 0xFFU)
    );

    return String(texto);
}

const char* estadoVia(uint8_t bits) {
    if ((bits & 0x04U) != 0) {
        return "cortocircuito";
    }

    if ((bits & 0x20U) != 0) {
        return "programacion";
    }

    if ((bits & 0x01U) != 0) {
        return "parada";
    }

    if ((bits & 0x02U) != 0) {
        return "apagada";
    }

    return "encendida";
}

void registrarCentral(uint32_t ip, uint32_t serie) {
    for (size_t i = 0; i < cantidadEncontradas; ++i) {
        if (encontradas[i].ip == ip) {
            encontradas[i].serie = serie;
            return;
        }
    }

    if (cantidadEncontradas >= maximoCentrales) {
        return;
    }

    size_t posicion = cantidadEncontradas;

    while (posicion > 0 && encontradas[posicion - 1].ip > ip) {
        encontradas[posicion] = encontradas[posicion - 1];
        --posicion;
    }

    encontradas[posicion] = {ip, serie};
    ++cantidadEncontradas;
}

void terminarLecturaCv(EstadoCv resto) {
    for (size_t i = lecturaActual; i < cantidadLecturas; ++i) {
        if (lecturas[i].estado == EstadoCv::pendiente) {
            lecturas[i].estado = resto;
        }
    }

    // Se sale siempre del modo de programación devolviendo la corriente, que
    // estaba encendida al empezar (leerCvs lo exige).
    faseCv = FaseCv::devolviendoCorriente;
    cvEnviado = false;
    intentosCv = 0;
    marcaCv = millis() - repeticionCorriente;
}

void siguienteCv() {
    ++lecturaActual;
    cvEnviado = false;
    intentosCv = 0;
    marcaCv = millis();

    if (lecturaActual >= cantidadLecturas) {
        terminarLecturaCv(EstadoCv::cancelado);
    }
}

void falloCv() {
    // Un acuse perdido es normal con las ruedas o la vía sucias: un reintento.
    if (intentosCv < 2) {
        cvEnviado = false;
        marcaCv = millis();
        return;
    }

    lecturas[lecturaActual].estado = EstadoCv::sinRespuesta;

    // Dos CV seguidos sin contestar: la máquina ya no hace contacto. Cada uno
    // tarda 40 s, así que se deja y se devuelve la corriente.
    if (lecturaActual > 0 &&
        lecturas[lecturaActual - 1].estado == EstadoCv::sinRespuesta) {
        terminarLecturaCv(EstadoCv::cancelado);
        return;
    }

    siguienteCv();
}

void resultadoCv(const z21::Event& evento) {
    if (faseCv == FaseCv::libre) {
        // Un «no» se repite solo al vencer la espera (actualizarCvEnVia).
        if (lecturaVia.estado == EstadoCv::pendiente && lecturaVia.intentos > 0 &&
            evento.type == z21::EventType::cvResult &&
            evento.cv.cv == lecturaVia.cv) {
            lecturaVia.valor = evento.cv.value;
            lecturaVia.estado = EstadoCv::leido;
        }
        return;
    }

    if (faseCv != FaseCv::leyendo || !cvEnviado) {
        return;
    }

    if (evento.type == z21::EventType::cvNackShortCircuit) {
        terminarLecturaCv(EstadoCv::corto);
    } else if (evento.type == z21::EventType::cvNack) {
        falloCv();
    } else if (evento.cv.cv == lecturas[lecturaActual].cv) {
        lecturas[lecturaActual].valor = evento.cv.value;
        lecturas[lecturaActual].estado = EstadoCv::leido;
        siguienteCv();
    }
}

bool procesarEvento(const z21::Event& evento) {
    switch (evento.type) {
        case z21::EventType::serialNumber:
            estado.serie = evento.serialNumber;
            break;

        case z21::EventType::hardwareInfo:
            estado.modelo = modelo(evento.hardwareType);

            if (evento.firmwareBcd != 0) {
                estado.firmware = firmware(evento.firmwareBcd);
            }
            break;

        case z21::EventType::firmwareVersion:
            estado.firmware = firmware(evento.firmwareVersion);
            break;

        case z21::EventType::systemState:
            estado.tension = evento.system.trackVoltagemV / 1000.0f;
            estado.corriente = evento.system.mainCurrentmA / 1000.0f;
            estado.temperatura = evento.system.temperatureC;
            estado.via = estadoVia(evento.system.centralState);
            break;

        case z21::EventType::status:
            estado.via = estadoVia(evento.status);
            break;

        case z21::EventType::trackPowerOff:
            estado.via = "apagada";
            break;

        case z21::EventType::trackPowerOn:
            estado.via = "encendida";
            break;

        case z21::EventType::programmingMode:
            estado.via = "programacion";
            break;

        case z21::EventType::shortCircuit:
            estado.via = "cortocircuito";
            break;

        case z21::EventType::stopped:
            estado.via = "parada";
            break;

        case z21::EventType::broadcastFlags:
        case z21::EventType::locoInfo:
            break;

        case z21::EventType::cvResult:
        case z21::EventType::cvNack:
        case z21::EventType::cvNackShortCircuit:
            resultadoCv(evento);
            break;

        default:
            return false;
    }

    return true;
}

void procesarDatagrama(uint32_t origen, size_t longitud) {
    const uint32_t redCable = ipLocal & mascara;
    const uint32_t difusion = redCable | ~mascara;

    if (origen != ipCentral) {
        if (!buscando ||
            (origen & mascara) != redCable ||
            origen == redCable ||
            origen == difusion ||
            origen == ipLocal) {
            return;
        }
    }

    // Se comprueba el datagrama entero antes de modificar el estado.
    z21::Decoder comprobador(recepcion, longitud);
    z21::Event evento{};

    while (comprobador.next(evento)) {
    }

    if (comprobador.error()) {
        return;
    }

    z21::Decoder decodificador(recepcion, longitud);
    bool respuestaValida = false;

    while (decodificador.next(evento)) {
        if (buscando && evento.type == z21::EventType::serialNumber) {
            registrarCentral(origen, evento.serialNumber);
        }

        if (origen == ipCentral) {
            trenes.evento(evento, millis());
            tablaDetectores.evento(evento, millis());

            if (evento.type == z21::EventType::turnoutInfo) {
                colaDesvios.aviso(evento.turnout.address + 1, evento.turnout.state);
            }

            if (procesarEvento(evento)) {
                respuestaValida = true;
            }
        }
    }

    if (respuestaValida) {
        estado.recibido = true;
        estado.ultimaRespuesta = ahoraMs();
    }
}

void recibir() {
    for (size_t i = 0; i < maximoDatagramasPorVuelta; ++i) {
        sockaddr_in origen{};
        socklen_t longitudOrigen = sizeof(origen);

        const ssize_t cantidad = recvfrom(
            descriptor,
            recepcion,
            sizeof(recepcion),
            MSG_DONTWAIT,
            reinterpret_cast<sockaddr*>(&origen),
            &longitudOrigen
        );

        if (cantidad < 0) {
            if (errno != EAGAIN && errno != EWOULDBLOCK &&
                errno != EINTR && errno != ECONNREFUSED) {
                cerrarSocket();
            }

            break;
        }

        if (cantidad < 4 ||
            static_cast<size_t>(cantidad) > tamanoRecepcion ||
            origen.sin_family != AF_INET ||
            ntohs(origen.sin_port) != z21::kPort) {
            continue;
        }

        procesarDatagrama(
            ntohl(origen.sin_addr.s_addr),
            static_cast<size_t>(cantidad)
        );
    }
}

void actualizarConsultas(uint32_t ahora) {
    if (pasoConsulta == 0) {
        if (!transcurrido(ahora, ultimaConsulta, intervaloConsulta)) {
            return;
        }

        ultimaConsulta = ahora;
        pasoConsulta = 1;
    }

    if (!transcurrido(ahora, ultimoEnvio, intervaloEnvio)) {
        return;
    }

    ultimoEnvio = ahora;

    // Lista cerrada de peticiones permitidas. No hay órdenes de conducción
    // ni órdenes que modifiquen la alimentación de la vía.
    switch (pasoConsulta) {
        case 1:
            enviar(ipCentral, z21::getSerialNumber());
            break;

        case 2:
            enviar(ipCentral, z21::getHardwareInfo());
            break;

        case 3:
            enviar(ipCentral, z21::getFirmwareVersion());
            break;

        case 4:
            enviar(ipCentral, z21::getStatus());
            break;

        case 5:
            enviar(ipCentral, z21::getSystemState());
            break;

        case 6:
            if (transcurrido(ahora, ultimaSuscripcion, intervaloSuscripcion)) {
                if (enviar(
                        ipCentral,
                        z21::setBroadcastFlags(
                            z21::kFlagSystemState | z21::kFlagDriving |
                            z21::kFlagRBus | z21::kFlagCanDetector)
                    )) {
                    ultimaSuscripcion = ahora;
                }
            }

            if (!transcurrido(ahora, ultimosDetectores, intervaloDetectores)) {
                pasoConsulta = 0;
                return;
            }

            ultimosDetectores = ahora;
            break;

        case 7:
            enviar(ipCentral, z21::getCanDetector());
            break;

        case 8:
            enviar(ipCentral, z21::getRBus(0));
            break;

        case 9:
            enviar(ipCentral, z21::getRBus(1));
            pasoConsulta = 0;
            return;

        default:
            pasoConsulta = 0;
            return;
    }

    if (descriptor >= 0) {
        ++pasoConsulta;
    }
}

void actualizarCvs(uint32_t ahora) {
    if (faseCv == FaseCv::leyendo) {
        if (!cvEnviado) {
            if (transcurrido(ahora, marcaCv, pausaCv) &&
                enviar(ipCentral,
                       lecturas[lecturaActual].escribir
                           ? z21::writeCv(lecturas[lecturaActual].cv,
                                          lecturas[lecturaActual].valor)
                           : z21::readCv(lecturas[lecturaActual].cv))) {
                cvEnviado = true;
                ++intentosCv;
                marcaCv = ahora;
            }
        } else if (transcurrido(ahora, marcaCv, esperaCv)) {
            falloCv();
        }
    } else if (faseCv == FaseCv::devolviendoCorriente) {
        if (intentosCv > 0 && strcmp(estado.via, "encendida") == 0) {
            corrienteDevuelta = true;
            faseCv = FaseCv::libre;
        } else if (transcurrido(ahora, marcaCv, repeticionCorriente)) {
            if (intentosCv >= intentosCorriente) {
                faseCv = FaseCv::libre;
            } else if (enviar(ipCentral, z21::trackPowerOn())) {
                estado.via = "programacion";
                ++intentosCv;
                marcaCv = ahora;
            }
        }
    }
}

// --- Medir el volumen ------------------------------------------------------
struct Toque {
    uint16_t loco = 0;
    uint8_t funcion = 0;
    uint8_t sueltas = 0;   // veces que falta mandar «suelta»
    uint32_t marca = 0;
    uint32_t espera = 0;
};
Toque toque;

// Se suelta tres veces: si se pierde un paquete, la bocina no se queda sonando.
void actualizarToque(uint32_t ahora) {
    if (toque.sueltas == 0 || !transcurrido(ahora, toque.marca, toque.espera)) {
        return;
    }

    enviar(ipCentral, z21::setLocoFunction(toque.loco, toque.funcion,
                                           z21::FunctionAction::off));
    --toque.sueltas;
    toque.marca = ahora;
    toque.espera = 80;
}

struct Prueba {
    Bocina bocinas[maximoBocinas];
    size_t cantidad = 0;
    size_t tocadas = 0;
    uint32_t comienzo = 0;
    bool activa = false;
    bool cancelada = false;
};
Prueba prueba;

void actualizarPrueba(uint32_t ahora) {
    if (!prueba.activa) {
        return;
    }

    if (strcmp(estado.via, "encendida") != 0 || trenes.detenida() ||
        trenes.enMarcha()) {
        cancelarPrueba();
        return;
    }

    const Bocina& b = prueba.bocinas[prueba.tocadas];

    if (!transcurrido(ahora, prueba.comienzo, b.momento)) {
        return;
    }

    const InicioCv inicio = tocar(b.loco, b.funcion, 1200);

    if (inicio == InicioCv::ok) {
        prueba.activa = ++prueba.tocadas < prueba.cantidad;
    } else if (inicio != InicioCv::ocupada ||
               transcurrido(ahora, prueba.comienzo, b.momento + 300)) {
        cancelarPrueba();   // tarde ya no vale: no cuadraría con la grabación
    }
}

void actualizarCvEnVia(uint32_t ahora) {
    if (lecturaVia.estado != EstadoCv::pendiente) {
        return;
    }

    if (faseCv != FaseCv::libre || strcmp(estado.via, "encendida") != 0) {
        lecturaVia.estado = EstadoCv::cancelado;
        return;
    }

    if (lecturaVia.intentos > 0 &&
        !transcurrido(ahora, lecturaVia.marca, esperaVia)) {
        return;
    }

    if (lecturaVia.intentos >= intentosVia) {
        lecturaVia.estado = EstadoCv::sinRespuesta;
        return;
    }

    ++lecturaVia.intentos;
    lecturaVia.marca = ahora;
    enviar(ipCentral, z21::pomReadCvByte(lecturaVia.loco, lecturaVia.cv));
}

bool centralResponde() {
    return estado.recibido &&
           red::cableDisponible() &&
           descriptor >= 0 &&
           ahoraMs() - estado.ultimaRespuesta <= caducidad;
}

// Mueve los desvíos pedidos y pregunta cómo están los demás.
void actualizarDesvios(uint32_t ahora) {
    static bool respondia = false;
    const bool responde = centralResponde();

    if (respondia && !responde) {
        colaDesvios.olvidar();   // la central puede volver reiniciada
    }

    respondia = responde;

    if (!responde || trenes.detenida() || strcmp(estado.via, "encendida") != 0) {
        colaDesvios.vaciar();
    }

    // Aunque no conteste, la bobina activada se suelta.
    if (!responde && !colaDesvios.ocupada()) {
        return;
    }

    // En la red, las direcciones de desvío empiezan en 0.
    const desvios::Accion a = colaDesvios.siguiente(ahora);

    switch (a.tipo) {
        case desvios::Tipo::activa:
        case desvios::Tipo::suelta:
            enviar(ipCentral, z21::setTurnout(a.direccion - 1, a.salida,
                                              a.tipo == desvios::Tipo::activa, false));
            break;
        case desvios::Tipo::consulta:
            enviar(ipCentral, z21::getTurnoutInfo(a.direccion - 1));
            break;
        case desvios::Tipo::nada:
            break;
    }
}

// Un STOP durante la lectura de CV la corta y NO devuelve la corriente.
void abandonarCvs() {
    if (faseCv == FaseCv::libre) {
        return;
    }

    for (size_t i = 0; i < cantidadLecturas; ++i) {
        if (lecturas[i].estado == EstadoCv::pendiente) {
            lecturas[i].estado = EstadoCv::cancelado;
        }
    }

    faseCv = FaseCv::libre;
    cvEnviado = false;
}

void actualizarTrenes(uint32_t ahora) {
    trenes.centralDisponible(centralResponde(), ahora);
    conductor.avanzar(trenes, centralResponde(),
                      faseCv == FaseCv::libre && strcmp(estado.via, "encendida") == 0,
                      ahora);

    // En modo de programación no hay marcha posible (leerCvs exige que todo
    // esté parado) y no se mete nada más en la vía.
    if (faseCv != FaseCv::libre) {
        return;
    }

    z21::Packet paquete;

    for (unsigned i = 0; i < 3 && trenes.siguiente(ahora, paquete); ++i) {
        enviar(ipCentral, paquete);
    }
}

void prepararBusqueda(uint32_t ahora) {
    cantidadEncontradas = 0;
    sondas = 0;
    buscando = true;
    esperando = false;
    rastreada = false;
    rastreo::parar();

    const uint32_t redCable = ipLocal & mascara;
    const uint32_t difusion = redCable | ~mascara;

    siguienteIP = redCable + 1U;
    ultimaIP = difusion - 1U;

    // En redes mayores de 254 equipos se prioriza el bloque que contiene
    // la dirección configurada de la central.
    if (ultimaIP - siguienteIP + 1U > maximoCentrales) {
        const uint32_t bloque = ipCentral & 0xFFFFFF00UL;
        siguienteIP = bloque + 1U;
        ultimaIP = bloque + 254U;

        if (ipCentral == bloque) {
            siguienteIP = bloque;
            ultimaIP = bloque + 253U;
        } else if (ipCentral == bloque + 255U) {
            siguienteIP = bloque + 2U;
            ultimaIP = bloque + 255U;
        }

        if (siguienteIP <= redCable) {
            siguienteIP = redCable + 1U;
        }

        if (ultimaIP >= difusion) {
            ultimaIP = difusion - 1U;
        }
    }

    ultimoSondeo = ahora - intervaloBusqueda;
    finSondeos = ahora;
}

void actualizarBusqueda(uint32_t ahora) {
    if (!buscando) {
        return;
    }

    if (esperando) {
        if (!transcurrido(ahora, finSondeos, esperaRespuestas)) {
            return;
        }

        // Nadie en la red del cable: se busca en las demás. Con trenes en marcha, no.
        if (!rastreada && cantidadEncontradas == 0 &&
            !trenes.enMarcha() && !conductor.activa()) {
            rastreada = true;
            rastreo::empezar(ipLocal);
            return;
        }

        rastreo::actualizar(ahora);

        if (rastreo::activo()) {
            return;
        }

        uint32_t vistas[4];
        const size_t cuantas = rastreada ? rastreo::leer(vistas, 4) : 0;

        for (size_t i = 0; i < cuantas; ++i) {
            registrarCentral(vistas[i], 0);
        }

        buscando = false;
        esperando = false;
        return;
    }

    if (!transcurrido(ahora, ultimoSondeo, intervaloBusqueda)) {
        return;
    }

    if (siguienteIP == ipLocal) {
        ++siguienteIP;
    }

    if (siguienteIP > ultimaIP || sondas >= maximoCentrales) {
        esperando = true;
        finSondeos = ahora;
        return;
    }

    ultimoSondeo = ahora;
    enviar(siguienteIP, z21::getSerialNumber());
    ++siguienteIP;
    ++sondas;
}

void vuelta() {
    const uint32_t ahora = millis();
    const uint32_t actual = red::generacionCable();

    if (generacion != actual) {
        generacion = actual;
        tablaDetectores.borrar();
        colaDesvios.vaciar();
        colaDesvios.olvidar();
        cerrarSocket();
        ultimoIntentoSocket = ahora - reintentoSocket;

        if (buscando && red::cableDisponible()) {
            prepararBusqueda(ahora);
        }
    }

    if (!red::cableDisponible()) {
        rastreo::parar();
        cerrarSocket();
        buscando = false;
        esperando = false;
        return;
    }

    if (descriptor < 0) {
        if (transcurrido(ahora, ultimoIntentoSocket, reintentoSocket)) {
            abrirSocket(ahora);
        }

        if (descriptor < 0) {
            if (buscando && transcurrido(ahora, finSondeos, 5000)) {
                buscando = false;
            }

            return;
        }
    }

    recibir();

    if (descriptor >= 0) {
        actualizarCvs(ahora);
        actualizarCvEnVia(ahora);
        actualizarToque(ahora);
        actualizarDesvios(ahora);
        actualizarPrueba(ahora);
    }

    if (descriptor >= 0) {
        actualizarConsultas(ahora);
    }

    if (descriptor >= 0) {
        actualizarBusqueda(ahora);
    }
}

void tarea(void*) {
    esp_task_wdt_add(nullptr);

    for (;;) {
        {
            Cierre cierre;
            vuelta();
            actualizarTrenes(millis());
        }

        esp_task_wdt_reset();
        vTaskDelay(pdMS_TO_TICKS(2));
    }
}

} // namespace

void iniciar() {
    interpretarIPv4(ajustes.cable.ip, ipLocal);
    interpretarIPv4(ajustes.cable.mascara, mascara);
    interpretarIPv4(ajustes.z21.ip, ipCentral);

    generacion = red::generacionCable();
    ultimoIntentoSocket = millis() - reintentoSocket;
    cerrojo = xSemaphoreCreateRecursiveMutex();

    // La Z21 sigue moviendo los trenes aunque la placa se cuelgue. Si este
    // arranque viene de un fallo, lo primero que sale es un STOP.
    switch (esp_reset_reason()) {
        case ESP_RST_PANIC:
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT:
        case ESP_RST_BROWNOUT:
            trenes.stop(millis());
            break;
        default:
            break;
    }

    xTaskCreatePinnedToCore(tarea, "central", 8192, nullptr, 3, nullptr, 1);
}

mandos::Resultado conducir(uint32_t cliente, uint32_t n, uint16_t loco,
                           uint8_t velocidad, bool adelante) {
    Cierre cierre;
    const mandos::Resultado r =
        trenes.conducir(cliente, n, loco, velocidad, adelante, millis());

    if (r == mandos::Resultado::ok) {
        conductor.manual(loco, millis());
    }

    return r;
}

mandos::Resultado funcion(uint32_t cliente, uint16_t loco, uint8_t numero,
                          bool encendida) {
    Cierre cierre;
    return trenes.funcion(cliente, loco, numero, encendida, millis());
}

mandos::Resultado reanudar() {
    Cierre cierre;
    return faseCv == FaseCv::libre ? trenes.reanudar(millis())
                                   : mandos::Resultado::detenida;
}

void cortarCorriente() {
    Cierre cierre;
    colaDesvios.vaciar();
    abandonarCvs();
    cancelarPrueba();
    conductor.cortar(trenes, demo::Fin::stop, millis());
    trenes.corriente(false, millis());
}

void stop() {
    Cierre cierre;
    colaDesvios.vaciar();
    abandonarCvs();
    cancelarPrueba();
    conductor.cortar(trenes, demo::Fin::stop, millis());
    trenes.stop(millis());
}

void prepararReinicio() {
    Cierre cierre;
    conductor.cortar(trenes, demo::Fin::stop, millis());

    if (trenes.enMarcha()) {
        trenes.stop(millis());
    }
}

mandos::Resultado latido(uint32_t cliente, const uint16_t* locos,
                         size_t cantidad, JsonObject destino) {
    Cierre cierre;
    const mandos::Resultado resultado =
        trenes.latido(cliente, locos, cantidad, millis());

    if (resultado == mandos::Resultado::noValido) {
        return resultado;
    }

    const bool responde = centralResponde();
    destino["responde"] = responde;
    destino["via"] = responde ? estado.via : "desconocida";
    destino["detenida"] = trenes.detenida();
    destino["tensionV"] = estado.tension;
    destino["corrienteA"] = estado.corriente;

    JsonArray lista = destino["locos"].to<JsonArray>();

    for (size_t i = 0; i < cantidad; ++i) {
        mandos::Vista v{};

        if (!trenes.vista(locos[i], v)) {
            continue;
        }

        JsonObject elemento = lista.add<JsonObject>();
        elemento["loco"] = v.loco;
        elemento["conocida"] = v.conocida;
        elemento["velocidad"] = v.velocidad;
        elemento["adelante"] = v.adelante;
        elemento["funciones"] = v.funciones;
        elemento["mia"] = v.duenno == cliente;
        elemento["ajena"] = v.duenno != 0 && v.duenno != cliente;
        elemento["sinConfirmar"] = v.sinConfirmar;
    }

    return resultado;
}

InicioCv leerCvs(const uint16_t* cvs, size_t cantidad) {
    Cierre cierre;
    if (cantidad == 0 || cantidad > maximoCvs) {
        return InicioCv::noValido;
    }

    for (size_t i = 0; i < cantidad; ++i) {
        if (cvs[i] < 1 || cvs[i] > 1024) {
            return InicioCv::noValido;
        }
    }

    if (faseCv != FaseCv::libre) {
        return InicioCv::ocupada;
    }

    if (descriptor < 0 || !estado.recibido ||
        ahoraMs() - estado.ultimaRespuesta > caducidad) {
        return InicioCv::sinCentral;
    }

    if (strcmp(estado.via, "encendida") != 0 || trenes.detenida() ||
        trenes.enMarcha()) {
        return InicioCv::viaNoEncendida;
    }

    for (size_t i = 0; i < cantidad; ++i) {
        lecturas[i] = {cvs[i], 0, EstadoCv::pendiente, false};
    }

    cantidadLecturas = cantidad;
    lecturaActual = 0;
    cvEnviado = false;
    intentosCv = 0;
    corrienteDevuelta = false;
    marcaCv = millis() - pausaCv;
    faseCv = FaseCv::leyendo;
    return InicioCv::ok;
}

InicioCv escribirCv(uint16_t cv, uint8_t valor) {
    if (cv == 7 || cv == 8) {
        return InicioCv::noValido;
    }

    Cierre cierre;
    const InicioCv resultado = leerCvs(&cv, 1);

    if (resultado == InicioCv::ok) {
        lecturas[0].escribir = true;
        lecturas[0].valor = valor;
    }

    return resultado;
}

InicioCv leerCvEnVia(uint16_t loco, uint16_t cv) {
    Cierre cierre;

    if (loco < 1 || loco > 9999 || cv < 1 || cv > 1024) {
        return InicioCv::noValido;
    }

    if (faseCv != FaseCv::libre || lecturaVia.estado == EstadoCv::pendiente) {
        return InicioCv::ocupada;
    }

    if (!centralResponde()) {
        return InicioCv::sinCentral;
    }

    if (strcmp(estado.via, "encendida") != 0) {
        return InicioCv::viaNoEncendida;
    }

    lecturaVia = LecturaVia{};
    lecturaVia.loco = loco;
    lecturaVia.cv = cv;
    lecturaVia.estado = EstadoCv::pendiente;
    return InicioCv::ok;
}

void escribirCvEnVia(JsonObject destino) {
    Cierre cierre;
    destino["loco"] = lecturaVia.loco;
    destino["cv"] = lecturaVia.cv;
    destino["leyendo"] = lecturaVia.estado == EstadoCv::pendiente;
    destino["intentos"] = lecturaVia.intentos;

    if (lecturaVia.estado == EstadoCv::leido) {
        destino["valor"] = lecturaVia.valor;
    }
}

// Se llama con el cierre echado.
static InicioCv listoParaMedir(uint16_t loco) {
    if (loco < 1 || loco > 9999) {
        return InicioCv::noValido;
    }

    if (conductor.activa()) {
        return InicioCv::ocupada;
    }

    if (faseCv != FaseCv::libre || toque.sueltas > 0) {
        return InicioCv::ocupada;
    }

    if (!centralResponde()) {
        return InicioCv::sinCentral;
    }

    if (strcmp(estado.via, "encendida") != 0 || trenes.detenida() ||
        trenes.enMarcha()) {
        return InicioCv::viaNoEncendida;
    }

    return InicioCv::ok;
}

InicioCv tocar(uint16_t loco, uint8_t funcion, uint32_t duracion) {
    Cierre cierre;

    if (funcion > 28 || duracion < 100 || duracion > 3000) {
        return InicioCv::noValido;
    }

    const InicioCv listo = listoParaMedir(loco);

    if (listo != InicioCv::ok) {
        return listo;
    }

    toque.loco = loco;
    toque.funcion = funcion;
    toque.sueltas = 3;
    toque.marca = millis();
    toque.espera = duracion;
    enviar(ipCentral,
           z21::setLocoFunction(loco, funcion, z21::FunctionAction::on));
    return InicioCv::ok;
}

InicioCv empezarPrueba(const Bocina* bocinas, size_t cantidad) {
    Cierre cierre;

    if (cantidad < 1 || cantidad > maximoBocinas) {
        return InicioCv::noValido;
    }

    for (size_t i = 0; i < cantidad; ++i) {
        const uint32_t antes = i > 0 ? bocinas[i - 1].momento + 2000 : 0;

        if (bocinas[i].loco < 1 || bocinas[i].loco > 9999 ||
            bocinas[i].funcion > 28 || bocinas[i].momento < antes ||
            bocinas[i].momento > 180000) {
            return InicioCv::noValido;
        }
    }

    if (prueba.activa) {
        return InicioCv::ocupada;
    }

    const InicioCv listo = listoParaMedir(bocinas[0].loco);

    if (listo == InicioCv::ok) {
        prueba = Prueba{};
        std::copy(bocinas, bocinas + cantidad, prueba.bocinas);
        prueba.cantidad = cantidad;
        prueba.comienzo = millis();
        prueba.activa = true;
    }

    return listo;
}

void cancelarPrueba() {
    Cierre cierre;
    prueba.cancelada = prueba.cancelada || prueba.activa;
    prueba.activa = false;
}

void escribirPrueba(JsonObject destino) {
    Cierre cierre;
    destino["activa"] = prueba.activa;
    destino["cancelada"] = prueba.cancelada;
    destino["tocadas"] = prueba.tocadas;
    destino["total"] = prueba.cantidad;
}

InicioCv empezarDemo(const demo::Plan& plan) {
    Cierre cierre;

    if (!demo::Demo::valido(plan)) {
        return InicioCv::noValido;
    }

    if (prueba.activa || conductor.activa()) {
        return InicioCv::ocupada;
    }

    const InicioCv listo = listoParaMedir(plan.trenes[0].loco);

    if (listo == InicioCv::ok) {
        conductor.empezar(plan, millis(), esp_random());
    }

    return listo;
}

void acabarDemo() {
    Cierre cierre;
    conductor.acabar(millis());
}

void escribirDemo(JsonObject destino) {
    static const char* const fases[] = {"fuera", "espera", "aviso", "acelera",
                                        "marcha", "frena", "parado"};
    static const char* const fines[] = {"", "tiempo", "pedido", "stop",
                                        "central", "pagina", "rechazo"};
    Cierre cierre;
    const uint32_t ahora = millis();

    conductor.pagina(ahora);
    destino["activa"] = conductor.activa();
    destino["preparando"] = conductor.preparando();
    destino["acabando"] = conductor.guion().acabando() && conductor.activa();
    destino["fin"] = fines[static_cast<size_t>(conductor.fin())];
    destino["restanteS"] = conductor.guion().restanteS(ahora);
    destino["sinPagina"] = conductor.plan().sinPagina;
    destino["responde"] = centralResponde();
    destino["via"] = centralResponde() ? estado.via : "desconocida";
    destino["detenida"] = trenes.detenida();

    JsonArray lista = destino["trenes"].to<JsonArray>();
    demo::Vista v{};

    for (size_t i = 0; conductor.activa() && conductor.guion().vista(i, v); ++i) {
        JsonObject t = lista.add<JsonObject>();
        t["loco"] = v.loco;
        t["fase"] = fases[static_cast<size_t>(v.fase)];
        t["velocidad"] = v.velocidad;
    }
}

InicioCv ponerFuncion(uint16_t loco, uint8_t funcion, bool encendida) {
    Cierre cierre;

    if (funcion > 28) {
        return InicioCv::noValido;
    }

    const InicioCv listo = listoParaMedir(loco);

    if (listo == InicioCv::ok) {
        enviar(ipCentral, z21::setLocoFunction(
                              loco, funcion,
                              encendida ? z21::FunctionAction::on
                                        : z21::FunctionAction::off));
    }

    return listo;
}

InicioCv ponerVolumen(uint16_t loco, uint16_t cv, uint8_t valor) {
    Cierre cierre;

    if (cv != 266 && cv != 330 && cv != 331) {
        return InicioCv::noValido;
    }

    if (lecturaVia.estado == EstadoCv::pendiente) {
        return InicioCv::ocupada;
    }

    const InicioCv listo = listoParaMedir(loco);

    if (listo == InicioCv::ok) {
        enviar(ipCentral, z21::pomWriteCvByte(loco, cv, valor));
    }

    return listo;
}

InicioCv numerarDetector(uint16_t direccion) {
    Cierre cierre;

    if (direccion < 1 || direccion > 255) {
        return InicioCv::noValido;
    }

    if (colaDesvios.ocupada()) {
        return InicioCv::ocupada;
    }

    const InicioCv listo = listoParaMedir(1);

    if (listo != InicioCv::ok) {
        return listo;
    }

    colaDesvios.pedir(direccion, 0);
    ultimosDetectores = millis() - intervaloDetectores + 1500;
    return InicioCv::ok;
}

InicioCv moverDesvios(const OrdenDesvio* ordenes, size_t cantidad, bool conTrenes) {
    Cierre cierre;

    if (cantidad == 0 || cantidad > maximoDesvios) {
        return InicioCv::noValido;
    }

    for (size_t i = 0; i < cantidad; ++i) {
        if (ordenes[i].direccion < 1 || ordenes[i].direccion > desvios::kMaxDireccion ||
            ordenes[i].salida > 1) {
            return InicioCv::noValido;
        }
    }

    if (conductor.activa() || prueba.activa || faseCv != FaseCv::libre ||
        colaDesvios.pendientes() + cantidad > desvios::kMaxCola) {
        return InicioCv::ocupada;
    }

    if (!centralResponde()) {
        return InicioCv::sinCentral;
    }

    if (strcmp(estado.via, "encendida") != 0 || trenes.detenida()) {
        return InicioCv::viaNoEncendida;
    }

    if (trenes.enMarcha() && !conTrenes) {
        return InicioCv::trenesEnMarcha;
    }

    for (size_t i = 0; i < cantidad; ++i) {
        colaDesvios.pedir(ordenes[i].direccion, ordenes[i].salida);
    }

    return InicioCv::ok;
}

void escribirDesvios(const uint16_t* direcciones, size_t cantidad, JsonObject destino) {
    Cierre cierre;
    const bool responde = centralResponde();
    destino["responde"] = responde;
    destino["via"] = responde ? estado.via : "desconocida";
    destino["detenida"] = trenes.detenida();
    destino["enMarcha"] = trenes.enMarcha() || conductor.activa();
    destino["pendientes"] = colaDesvios.pendientes();
    JsonObject posiciones = destino["desvios"].to<JsonObject>();

    for (size_t i = 0; i < cantidad; ++i) {
        colaDesvios.vigilar(direcciones[i]);
        const uint8_t p = responde ? colaDesvios.posicion(direcciones[i])
                                   : desvios::kSinDatos;

        if (p != desvios::kSinDatos) {
            posiciones[String(direcciones[i])] = p;
        }
    }
}

void escribirDetectores(JsonObject destino) {
    Cierre cierre;
    static detectores::Modulo lista[detectores::kMaxCan + detectores::kModulosRBus];
    const size_t cantidad = tablaDetectores.modulos(
        lista, sizeof(lista) / sizeof(lista[0]), millis());

    destino["responde"] = centralResponde();
    destino["via"] = centralResponde() ? estado.via : "desconocida";
    JsonArray modulos = destino["modulos"].to<JsonArray>();

    for (size_t i = 0; i < cantidad; ++i) {
        const detectores::Modulo& m = lista[i];
        const bool can = m.origen == detectores::Origen::can;
        JsonObject modulo = modulos.add<JsonObject>();
        modulo["dir"] = m.direccion;
        modulo["bus"] = can ? "can" : "rbus";
        modulo["callado"] = m.caducado;

        if (can) {
            char red[5];
            snprintf(red, sizeof(red), "%04X", m.red);
            modulo["red"] = red;
        }

        JsonArray entradas = modulo["entradas"].to<JsonArray>();

        for (const detectores::Entrada& e : m.entradas) {
            JsonObject entrada = entradas.add<JsonObject>();

            if (!e.conocida) {
                continue;
            }

            entrada["ocupada"] = e.ocupada;

            if (can) {
                entrada["tension"] = e.tension;
                entrada["sobrecarga"] = e.sobrecarga;
                JsonArray locos = entrada["locos"].to<JsonArray>();

                for (uint16_t loco : e.locos) {
                    if (loco != 0) {
                        locos.add(loco);
                    }
                }
            }
        }
    }
}

bool enMarcha() {
    Cierre cierre;
    return trenes.enMarcha() || conductor.activa();
}

bool ocupada() {
    Cierre cierre;
    return trenes.enMarcha() || conductor.activa() || prueba.activa ||
           faseCv != FaseCv::libre || lecturaVia.estado == EstadoCv::pendiente ||
           colaDesvios.ocupada();
}

void escribirCvs(JsonObject destino) {
    Cierre cierre;
    destino["leyendo"] = faseCv != FaseCv::libre;
    destino["hechas"] = lecturaActual;
    destino["total"] = cantidadLecturas;
    destino["corrienteDevuelta"] = corrienteDevuelta;

    JsonArray lista = destino["cvs"].to<JsonArray>();

    for (size_t i = 0; i < cantidadLecturas; ++i) {
        JsonObject elemento = lista.add<JsonObject>();
        elemento["cv"] = lecturas[i].cv;

        switch (lecturas[i].estado) {
            case EstadoCv::leido:        elemento["valor"] = lecturas[i].valor; break;
            case EstadoCv::pendiente:    elemento["fallo"] = "pendiente"; break;
            case EstadoCv::sinRespuesta: elemento["fallo"] = "sin respuesta"; break;
            case EstadoCv::corto:        elemento["fallo"] = "cortocircuito"; break;
            case EstadoCv::cancelado:    elemento["fallo"] = "cancelado"; break;
        }
    }
}

void iniciarBusqueda() {
    Cierre cierre;
    if (!buscando) {
        prepararBusqueda(millis());
    }
}

void escribirEncontradas(JsonObject destino) {
    Cierre cierre;
    destino["buscando"] = buscando;

    JsonArray lista = destino["centrales"].to<JsonArray>();

    for (size_t i = 0; i < cantidadEncontradas; ++i) {
        JsonObject elemento = lista.add<JsonObject>();
        elemento["ip"] = textoIPv4(encontradas[i].ip);
        elemento["serie"] = encontradas[i].serie;
    }
}

Resumen resumen() {
    Cierre cierre;
    return {centralResponde(), estado.via, estado.corriente, estado.temperatura};
}

void escribirEstado(JsonObject destino) {
    Cierre cierre;
    const uint64_t hace = estado.recibido
        ? ahoraMs() - estado.ultimaRespuesta
        : 0;

    const bool responde = centralResponde();

    destino["ip"] = textoIPv4(ipCentral);
    destino["responde"] = responde;

    if (estado.recibido) {
        destino["hace"] = hace;
    } else {
        destino["hace"] = nullptr;
    }

    destino["serie"] = estado.serie;
    destino["modelo"] = estado.modelo;
    destino["firmware"] = estado.firmware;
    destino["tensionV"] = estado.tension;
    destino["corrienteA"] = estado.corriente;
    destino["temperaturaC"] = estado.temperatura;
    destino["via"] = responde ? estado.via : "desconocida";
}

} // namespace central
