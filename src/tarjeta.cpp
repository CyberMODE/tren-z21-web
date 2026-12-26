#include "tarjeta.hpp"

#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include <diskio.h>
#include <ff.h>
#include <sd_diskio.h>
#include <memory>
#include <new>
#include <esp_rom_crc.h>

namespace tarjeta {
namespace {

constexpr int pinCs = 4;
constexpr int pinMiso = 5;
constexpr int pinMosi = 6;
constexpr int pinSclk = 7;
constexpr uint32_t frecuencia = 20000000;
constexpr char punto[] = "/sd";
constexpr size_t maximoLista = 60;

constexpr char carpeta[] = "/fotos";
constexpr char nuevaFoto[] = "/fotos/nueva.tmp";
constexpr char carpetaRegistro[] = "/registro";
constexpr char registroActual[] = "/registro/registro.txt";
constexpr char registroAnterior[] = "/registro/anterior.txt";

SPIClass bus(HSPI);
File obra;
String nombreObra;
size_t esperado = 0;
uint8_t ultimos[2] = {0, 0};

String ruta(const String& nombre) {
    return String(carpeta) + "/" + nombre + ".jpg";
}
bool montada = false;
bool hayTarjeta = false;

void soltar() {
    SD.end();
    montada = false;
}

// Con «dar formato», solo si la tarjeta no tiene un sistema que se entienda.
void montar(bool darFormato) {
    montada = SD.begin(pinCs, bus, frecuencia, punto, 5, darFormato);
    hayTarjeta = montada;

    if (montada) {
        return;
    }

    // ¿No hay tarjeta, o la hay con un formato que no se entiende?
    const uint8_t unidad = sdcard_init(pinCs, &bus, frecuencia);

    if (unidad != 0xFF) {
        hayTarjeta = (disk_initialize(unidad) & STA_NOINIT) == 0;
        sdcard_uninit(unidad);
    }
}

} // namespace

void iniciar() {
    bus.begin(pinSclk, pinMiso, pinMosi, pinCs);
    montar(false);
}

bool lista() {
    return montada;
}

void buscar() {
    soltar();
    montar(false);
}

void escribirEstado(JsonObject destino, bool conLista) {
    destino["hay"] = hayTarjeta;
    destino["lista"] = montada;

    if (!montada) {
        return;
    }

    destino["totalMB"] = static_cast<uint32_t>(SD.totalBytes() >> 20);
    destino["usadoMB"] = static_cast<uint32_t>(SD.usedBytes() >> 20);

    if (!conLista) {
        return;
    }

    JsonArray archivos = destino["archivos"].to<JsonArray>();
    File raiz = SD.open("/");
    size_t cuantos = 0;

    while (raiz) {
        File f = raiz.openNextFile();

        if (!f) {
            break;
        }

        if (++cuantos <= maximoLista) {
            JsonObject elemento = archivos.add<JsonObject>();
            elemento["nombre"] = String(f.name());
            elemento["carpeta"] = f.isDirectory();
            elemento["bytes"] = static_cast<uint32_t>(f.size());
        }
    }

    destino["cuantos"] = cuantos;
}

bool formatear() {
    if (!montada) {
        montar(true);
        return montada;
    }

    // f_mkfs necesita la unidad en uso: la única montada es la 0.
    constexpr size_t trabajo = 4096;
    std::unique_ptr<uint8_t[]> memoria(new (std::nothrow) uint8_t[trabajo]);

    if (!memoria) {
        return false;
    }

    const MKFS_PARM opciones = {FM_ANY, 0, 0, 0, 0};
    const FRESULT resultado = f_mkfs("0:", &opciones, memoria.get(), trabajo);

    soltar();
    montar(false);
    return resultado == FR_OK && montada;
}

bool nombreValido(const String& nombre) {
    if (nombre.isEmpty() || nombre.length() > 40) {
        return false;
    }

    for (const char c : nombre) {
        if (!isAlphaNumeric(c) && c != '-' && c != '_') {
            return false;
        }
    }

    return true;
}

File abrirFoto(const String& nombre) {
    const String archivo = ruta(nombre);
    return montada && nombreValido(nombre) && SD.exists(archivo) ? SD.open(archivo) : File();
}

// La placa no tiene reloj, así que la fecha del archivo no sirve. El final de un JPEG
// depende de toda la imagen: basta con el tamaño y la suma de los últimos bytes.
String huella(File& foto) {
    uint8_t final[256];
    const size_t largo = foto.size();
    foto.seek(largo > sizeof(final) ? largo - sizeof(final) : 0);
    const size_t leidos = foto.read(final, sizeof(final));
    foto.seek(0);
    return String(largo, HEX) + "-" + String(esp_rom_crc32_le(0, final, leidos), HEX);
}

void escribirFotos(JsonArray destino) {
    File raiz = montada && SD.exists(carpeta) ? SD.open(carpeta) : File();

    while (raiz) {
        File f = raiz.openNextFile();

        if (!f) {
            break;
        }

        String nombre = f.name();

        if (!f.isDirectory() && nombre.endsWith(".jpg")) {
            nombre.remove(nombre.length() - 4);
            destino.add(nombre);
        }
    }
}

const char* empezarFoto(const String& nombre, size_t total) {
    abandonarFoto();

    if (!nombreValido(nombre)) {
        return "Ese nombre de foto no vale.";
    }

    if (total < 100 || total > maximaFoto) {
        return "La foto no puede pasar de 1 MB.";
    }

    if (!montada) {
        buscar();
    }

    if (!montada) {
        return "No hay una microSD que se pueda leer.";
    }

    if (!SD.exists(carpeta)) {
        SD.mkdir(carpeta);
    }

    obra = SD.open(nuevaFoto, FILE_WRITE);

    if (!obra) {
        montada = false;   // quizá la han sacado: la próxima vez se vuelve a buscar
        return "No se puede escribir en la microSD. Sácala, vuelve a ponerla y repite.";
    }

    nombreObra = nombre;
    esperado = total;
    return nullptr;
}

const char* seguirFoto(const uint8_t* datos, size_t cuantos) {
    if (!obra) {
        return "La foto no está empezada.";
    }

    const bool primero = obra.position() == 0;

    if (primero && (cuantos < 3 || datos[0] != 0xFF || datos[1] != 0xD8 || datos[2] != 0xFF)) {
        abandonarFoto();
        return "Ese archivo no es una foto JPEG.";
    }

    if (obra.write(datos, cuantos) != cuantos) {
        abandonarFoto();
        return "No se ha podido guardar la foto. ¿Está llena la microSD?";
    }

    for (size_t i = cuantos > 2 ? cuantos - 2 : 0; i < cuantos; ++i) {
        ultimos[0] = ultimos[1];
        ultimos[1] = datos[i];
    }

    return nullptr;
}

const char* terminarFoto() {
    if (!obra) {
        return "La foto no está empezada.";
    }

    obra.close();
    File escrita = SD.open(nuevaFoto);
    const size_t largo = escrita ? escrita.size() : 0;
    escrita.close();

    if (largo != esperado || ultimos[0] != 0xFF || ultimos[1] != 0xD9) {
        SD.remove(nuevaFoto);
        return "La foto ha llegado incompleta. Vuelve a intentarlo.";
    }

    const String destino = ruta(nombreObra);
    SD.remove(destino);

    return SD.rename(nuevaFoto, destino) ? nullptr : "No se ha podido guardar la foto.";
}

void abandonarFoto() {
    if (obra) {
        obra.close();
        SD.remove(nuevaFoto);
    }
}

bool borrarFoto(const String& nombre) {
    return montada && nombreValido(nombre) && SD.exists(ruta(nombre)) && SD.remove(ruta(nombre));
}

bool anadirRegistro(const char* texto, size_t largo) {
    if (!montada) {
        return false;
    }

    if (!SD.exists(carpetaRegistro)) {
        SD.mkdir(carpetaRegistro);
    }

    File f = SD.open(registroActual, FILE_APPEND);

    if (f && f.size() + largo > maximoRegistro) {
        f.close();
        SD.remove(registroAnterior);
        SD.rename(registroActual, registroAnterior);
        f = SD.open(registroActual, FILE_APPEND);
    }

    const bool bien = f && f.write(reinterpret_cast<const uint8_t*>(texto), largo) == largo;
    f.close();

    if (!bien) {
        montada = false;   // quizá la han sacado: no insistir, que cada intento para la web
    }

    return bien;
}

File abrirRegistro(bool anterior) {
    const char* archivo = anterior ? registroAnterior : registroActual;
    return montada && SD.exists(archivo) ? SD.open(archivo) : File();
}

} // namespace tarjeta
