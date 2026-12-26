#pragma once

#include <ArduinoJson.h>
#include <FS.h>

// La microSD de la placa (hasta 32 GB, en FAT32). Va por su propio bus, sin
// compartirlo con el cable de red.
namespace tarjeta {

void iniciar();
bool lista();
void buscar();                               // por si se ha puesto después de encender
void escribirEstado(JsonObject destino, bool conLista = false);
bool formatear();                            // lo borra todo

// Fotos de los trenes: /fotos/NOMBRE.jpg. Se escribe en un archivo aparte y solo al
// acabar sustituye al anterior. Un error es un texto; nullptr, todo bien.
constexpr size_t maximaFoto = 1024 * 1024;
bool nombreValido(const String& nombre);
File abrirFoto(const String& nombre);
String huella(File& foto);                   // cambia si cambia la foto
void escribirFotos(JsonArray destino);
const char* empezarFoto(const String& nombre, size_t total);
const char* seguirFoto(const uint8_t* datos, size_t cuantos);
const char* terminarFoto();
void abandonarFoto();
bool borrarFoto(const String& nombre);

// Registro de la placa: /registro/registro.txt y, al llenarse, /registro/anterior.txt.
constexpr size_t maximoRegistro = 128 * 1024;
bool anadirRegistro(const char* texto, size_t largo);
File abrirRegistro(bool anterior);

} // namespace tarjeta
