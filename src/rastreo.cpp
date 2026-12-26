#include "rastreo.hpp"

#include <ETH.h>
#include <atomic>

#include <esp_netif.h>
#include <esp_netif_net_stack.h>
#include <lwip/etharp.h>
#include <lwip/netif.h>
#include <lwip/pbuf.h>
#include <lwip/tcpip.h>

namespace rastreo {
namespace {

constexpr size_t maximo = 4;
constexpr unsigned porVuelta = 2;
constexpr uint32_t esperaFinal = 700;

// Primero las redes más corrientes (los tres primeros números) y después todo 192.168.x.x.
constexpr uint32_t habituales[] = {
    0xC0A800, 0xC0A801, 0xC0A802, 0xC0A803, 0xC0A804, 0xC0A805, 0xC0A808, 0xC0A80A,
    0xC0A80B, 0xC0A814, 0xC0A832, 0xC0A844, 0xC0A856, 0xC0A858, 0xC0A864, 0xC0A87B,
    0xC0A8B2, 0xC0A8BC, 0x0A0000, 0x0A0001, 0x0A0002, 0x0A0101, 0x0A0A00, 0x0A0A01, 0x0A0A0A, 0xAC1000
};
constexpr size_t cantidadHabituales = sizeof(habituales) / sizeof(habituales[0]);

std::atomic<uint32_t> vistas[maximo];
std::atomic<uint32_t> propia{0};
netif* interfaz = nullptr;
netif_input_fn original = nullptr;
bool buscando = false;
size_t red = 0;
uint32_t equipo = 1;
uint32_t acabadas = 0;

void apuntar(uint32_t ip) {
    const uint8_t primera = static_cast<uint8_t>(ip >> 24);

    if (primera == 0 || primera == 127 || primera >= 224 || ip == propia.load()) {
        return;
    }

    for (auto& vista : vistas) {
        uint32_t libre = 0;
        if (vista.load() == ip || vista.compare_exchange_strong(libre, ip)) {
            return;
        }
        if (libre == ip) {
            return;
        }
    }
}

// Corre en la tarea que recibe las tramas: mira y deja pasar.
err_t entrada(pbuf* p, netif* n) {
    const auto* b = static_cast<const uint8_t*>(p->payload);

    // Ethernet (14) + ARP de IPv4 (28). La IP de quien la manda está en el 28.
    if (p->len >= 42 && b[12] == 0x08 && b[13] == 0x06 &&
        b[16] == 0x08 && b[17] == 0x00 && b[19] == 4) {
        apuntar(static_cast<uint32_t>(b[28]) << 24 | static_cast<uint32_t>(b[29]) << 16 |
                static_cast<uint32_t>(b[30]) << 8 | b[31]);
    }

    return original(p, n);
}

uint32_t redNumero(size_t i) {
    return i < cantidadHabituales
        ? habituales[i]
        : 0xC0A800U + static_cast<uint32_t>(i - cantidadHabituales);
}

} // namespace

void empezar(uint32_t ipPropia) {
    parar();

    for (auto& vista : vistas) {
        vista = 0;
    }

    propia = ipPropia;
    red = 0;
    equipo = 1;
    acabadas = 0;

    esp_netif_t* const cable = ETH.netif();
    netif* const n = cable != nullptr
        ? static_cast<netif*>(esp_netif_get_netif_impl(cable))
        : nullptr;

    if (n == nullptr || n->input == nullptr) {
        return;
    }

    LOCK_TCPIP_CORE();
    if (n->input != entrada) {
        original = n->input;
        n->input = entrada;
    }
    UNLOCK_TCPIP_CORE();

    interfaz = n;
    buscando = true;
}

// «original» se conserva: una trama puede estar todavía dentro de «entrada».
void parar() {
    if (interfaz != nullptr) {
        LOCK_TCPIP_CORE();
        if (interfaz->input == entrada) {
            interfaz->input = original;
        }
        UNLOCK_TCPIP_CORE();
        interfaz = nullptr;
    }

    buscando = false;
}

bool activo() {
    return buscando;
}

void actualizar(uint32_t ahora) {
    if (!buscando) {
        return;
    }

    const bool terminado = red >= cantidadHabituales + 256;

    if (terminado || vistas[0].load() != 0) {
        // Encontrada o agotadas: se espera un poco por si contesta alguien más.
        if (acabadas == 0) {
            acabadas = ahora == 0 ? 1 : ahora;
        } else if (ahora - acabadas >= esperaFinal) {
            parar();
        }
        return;
    }

    LOCK_TCPIP_CORE();
    for (unsigned i = 0; i < porVuelta && red < cantidadHabituales + 256; ++i) {
        const uint32_t ip = redNumero(red) << 8 | equipo;

        if (ip != propia.load()) {
            ip4_addr_t destino;
            destino.addr = lwip_htonl(ip);
            etharp_request(interfaz, &destino);
        }

        if (++equipo > 254) {
            equipo = 1;
            ++red;
        }
    }
    UNLOCK_TCPIP_CORE();
}

size_t leer(uint32_t* destino, size_t cuantas) {
    size_t n = 0;

    for (auto& vista : vistas) {
        const uint32_t ip = vista.load();
        if (ip != 0 && n < cuantas) {
            destino[n++] = ip;
        }
    }

    return n;
}

} // namespace rastreo
