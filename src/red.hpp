#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

namespace red {

void iniciar();
void actualizar();

bool cableDisponible();
uint32_t generacionCable();
bool wifiConectada();
bool puntoAccesoActivo();

void escribirEstado(JsonObject destino);

void iniciarBusquedaWifi();
void escribirRedes(JsonObject destino);

} // namespace red
