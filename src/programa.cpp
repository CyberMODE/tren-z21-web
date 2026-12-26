#include "programa.hpp"
#include "version.h"

#include <Arduino.h>
#include <cstring>
#include <esp_app_format.h>
#include <esp_ota_ops.h>

// Arduino da por bueno cualquier programa nada más arrancar. Aquí lo hace vigilar().
extern "C" bool verifyRollbackLater() { return true; }

namespace programa {
namespace {

constexpr char marcaTren[8] = {'T', 'R', 'E', 'N', '-', 'F', 'W', '1'};
constexpr size_t lugarFicha = sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t) +
                              sizeof(esp_app_desc_t);
static_assert(lugarFicha == 288, "La página y actualizacion.py buscan la ficha en el 288");

constexpr uint32_t paraDarPorBueno = 15000;
constexpr uint32_t paraVolver = 300000;

const esp_partition_t* destino = nullptr;
esp_ota_handle_t obra = 0;
bool abierta = false;
size_t esperado = 0;
size_t escrito = 0;

} // namespace

extern const Ficha fichaTren;
extern const Ficha __attribute__((used, section(".rodata_custom_desc"))) fichaTren = {
    {'T', 'R', 'E', 'N', '-', 'F', 'W', '1'}, TREN_VERSION, TREN_FECHA
};

const Ficha& ficha() {
    return fichaTren;
}

bool aPrueba() {
    esp_ota_img_states_t estado;
    return esp_ota_get_state_partition(esp_ota_get_running_partition(), &estado) == ESP_OK &&
           estado == ESP_OTA_IMG_PENDING_VERIFY;
}

size_t hueco() {
    const esp_partition_t* const p = esp_ota_get_next_update_partition(nullptr);
    return p != nullptr ? p->size : 0;
}

const char* empezar(const uint8_t* primeros, size_t cuantos, size_t total) {
    abandonar();

    if (cuantos < lugarFicha + sizeof(Ficha)) {
        return "El archivo no ha llegado bien. Vuelve a intentarlo.";
    }

    esp_image_header_t cabecera;
    memcpy(&cabecera, primeros, sizeof(cabecera));

    if (cabecera.magic != ESP_IMAGE_HEADER_MAGIC || cabecera.chip_id != ESP_CHIP_ID_ESP32S3 ||
        memcmp(primeros + lugarFicha, marcaTren, sizeof(marcaTren)) != 0) {
        return "Ese archivo no es un programa de Tren para esta placa.";
    }

    destino = esp_ota_get_next_update_partition(nullptr);

    if (destino == nullptr || total > destino->size) {
        return "El programa no cabe en la placa.";
    }

    const esp_err_t resultado = esp_ota_begin(destino, OTA_WITH_SEQUENTIAL_WRITES, &obra);

    if (resultado == ESP_ERR_OTA_ROLLBACK_INVALID_STATE) {
        return "El programa actual aún está a prueba. Espera medio minuto y repite.";
    }

    if (resultado != ESP_OK) {
        return "La placa no ha podido preparar la memoria.";
    }

    abierta = true;
    esperado = total;
    escrito = 0;
    return nullptr;
}

const char* escribir(const uint8_t* datos, size_t cuantos) {
    if (!abierta) {
        return "La actualización no está empezada.";
    }

    if (cuantos > esperado - escrito || esp_ota_write(obra, datos, cuantos) != ESP_OK) {
        abandonar();
        return "La placa no ha podido escribir el programa.";
    }

    escrito += cuantos;
    return nullptr;
}

const char* terminar() {
    if (!abierta) {
        return "La actualización no está empezada.";
    }

    if (escrito != esperado) {
        abandonar();
        return "El archivo ha llegado incompleto. Vuelve a intentarlo.";
    }

    abierta = false;   // esp_ota_end suelta la obra también si falla

    // Las dos repasan el archivo entero con la suma SHA-256 que lleva dentro.
    if (esp_ota_end(obra) != ESP_OK || esp_ota_set_boot_partition(destino) != ESP_OK) {
        return "El archivo está dañado. La placa sigue con el programa de antes.";
    }

    return nullptr;
}

void abandonar() {
    if (abierta) {
        esp_ota_abort(obra);
        abierta = false;
    }
}

void vigilar(bool redLista, bool enMarcha) {
    static bool hecho = false;

    if (hecho) {
        return;
    }

    const uint32_t ahora = millis();

    if (redLista && ahora >= paraDarPorBueno) {
        hecho = true;

        if (aPrueba()) {
            esp_ota_mark_app_valid_cancel_rollback();
        }
    } else if (ahora >= paraVolver && !enMarcha) {
        hecho = true;

        if (aPrueba()) {
            esp_ota_mark_app_invalid_rollback_and_reboot();
        }
    }
}

} // namespace programa
