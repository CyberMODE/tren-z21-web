#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <IPAddress.h>

struct Ajustes {
    String nombre = "tren";

    struct {
        String ip = "192.168.0.110";
        String mascara = "255.255.255.224";
    } cable;

    struct {
        bool activo = false;
        String ssid;
        String clave;
    } wifi;

    struct {
        String ip = "192.168.0.111";
    } z21;

    String claveWeb;
    String claveAP;
};

struct ErrorAjustes {
    String campo;
    String texto;
};

extern Ajustes ajustes;

bool interpretarIPv4(const String& texto, uint32_t& valor);
IPAddress direccionIPv4(uint32_t valor);
String textoIPv4(uint32_t valor);

bool validarAjustes(const Ajustes& candidato, ErrorAjustes& error);

bool prepararAjustes(
    const Ajustes& actuales,
    JsonVariantConst cambios,
    Ajustes& candidato,
    ErrorAjustes& error
);

bool cargarAjustes();
bool guardarAjustes(const Ajustes& candidato);
bool borrarAjustes();

// Centrales guardadas para elegir en Ajustes: [{"nombre","ip"}], de 1 a 4.
// La que se usa es la de ajustes.z21.ip.
bool validarCentrales(JsonVariantConst lista, ErrorAjustes& error);
bool guardarCentrales(JsonVariantConst lista);
void escribirCentrales(JsonArray destino, const String& ipActual);

// Clave de «cybermode», quien administra. Vacía: «tren» puede con todo.
bool validarClaveAdmin(JsonVariantConst clave, ErrorAjustes& error);
bool guardarClaveAdmin(const String& clave);
String leerClaveAdmin();
