#pragma once

#include <z21.hpp>

namespace mandos {

constexpr size_t kMaxLocos = 8;
constexpr uint32_t kHombreMuertoMs = 3000;

enum class Resultado : uint8_t {
    ok, sinCentral, detenida, desconocida, parePrimero,
    ordenVieja, noValido, sinHueco
};

struct Vista {
    uint16_t loco;
    bool conocida;
    uint8_t velocidad;
    bool adelante;
    uint32_t funciones;
    uint32_t duenno;
    bool sinConfirmar;
};

class Mandos {
public:
    void centralDisponible(bool disponible, uint32_t ahora);
    void evento(const z21::Event& e, uint32_t ahora);
    Resultado latido(uint32_t cliente, const uint16_t* locos,
                     size_t cantidad, uint32_t ahora);
    Resultado conducir(uint32_t cliente, uint32_t n, uint16_t loco,
                       uint8_t velocidad, bool adelante, uint32_t ahora);
    Resultado funcion(uint32_t cliente, uint16_t loco, uint8_t numero,
                      bool encendida, uint32_t ahora);
    void stop(uint32_t ahora);
    Resultado reanudar(uint32_t ahora);
    Resultado corriente(bool encendida, uint32_t ahora);
    bool siguiente(uint32_t ahora, z21::Packet& paquete);
    bool detenida() const;
    bool enMarcha() const;
    bool vista(uint16_t loco, Vista& salida) const;

private:
    // No se expulsan secuencias antiguas para admitir órdenes repetidas.
    // Si se agota la tabla, se rechazan los clientes nuevos.
    static constexpr size_t kMaxClientesPorLoco = 32;

    struct Secuencia {
        uint32_t cliente = 0;
        uint32_t numero = 0;
    };

    struct Envio {
        bool pendiente = false;
        uint8_t intentos = 0;
        uint32_t ultimo = 0;

        void iniciar();
        bool toca(uint32_t ahora, uint32_t intervalo) const;
        void enviado(uint32_t ahora);
    };

    struct Locomotora {
        // Tras mandar una marcha, lo que responde la central puede ser viejo o
        // perderse. Hasta que conteste pasado un rato, la locomotora está «en
        // duda»: no se suelta al dueño y se le pregunta cada medio segundo.
        bool dudosa = false;
        uint8_t ordenada = 0;
        uint32_t ultimaMarcha = 0;
        Vista datos{0, false, 0, true, 0, 0, false};
        uint32_t nombrada = 0;
        uint32_t renovada = 0;
        uint32_t consulta = 0;
        bool consultada = false;

        uint8_t objetivo = 0;
        bool sentido = true;
        Envio marcha{};
        bool ceroPrevio = false;

        uint32_t valores = 0;
        Envio funciones[29]{};
        Secuencia secuencias[kMaxClientesPorLoco]{};
    };

    Locomotora locos_[kMaxLocos]{};

    bool disponible_ = false;
    bool detenida_ = false;
    bool enviado_ = false;
    uint32_t ultimoPaquete_ = 0;

    Envio parada_{};
    Envio corte_{};
    Envio encendido_{};

    size_t turnoCero_ = 0;
    size_t turnoMarcha_ = 0;
    size_t turnoFuncion_ = 0;
    size_t turnoConsulta_ = 0;

    static bool valida(uint16_t loco);
    static bool transcurrido(uint32_t ahora, uint32_t antes,
                            uint32_t intervalo);
    static bool tieneFunciones(const Locomotora& l);
    static bool libre(const Locomotora& l, uint32_t ahora);
    static void cancelarFunciones(Locomotora& l);
    static void ordenarCero(Locomotora& l);
    static void aceptarCentral(Locomotora& l);
    static Secuencia* secuencia(Locomotora& l, uint32_t cliente);

    Locomotora* buscar(uint16_t loco);
    const Locomotora* buscar(uint16_t loco) const;

    void pararTodas(bool reiniciar);
    void actualizarEstado(uint8_t estado, bool explicito);
    void actualizarLoco(const z21::LocoInfo& info, uint32_t ahora);
    void mantenimiento(uint32_t ahora);
    bool registrar(uint32_t ahora);
    bool emitirMarcha(bool cero, uint32_t ahora, z21::Packet& paquete);
    bool emitirFuncion(uint32_t ahora, z21::Packet& paquete);
    bool emitirConsulta(uint32_t ahora, z21::Packet& paquete);
};

} // namespace mandos
