// demo.hpp
#pragma once

#include <cstddef>
#include <cstdint>

namespace demo {

constexpr size_t kMaxTrenes = 4;
constexpr uint32_t kPaginaMs = 5000;

struct Tren {
  uint16_t loco;
  uint8_t velocidad;
  bool adelante;
  int8_t luces;
  int8_t motor;
  int8_t bocina;
};

struct Plan {
  Tren trenes[kMaxTrenes];
  size_t cantidad;
  bool porTurnos;
  uint16_t marchaS;
  uint16_t paradaS;
  uint32_t duracionS;
  bool sinPagina;
};

enum class Fase : uint8_t {
  fuera, espera, aviso, acelera, marcha, frena, parado
};

enum class Fin : uint8_t {
  ninguno, tiempo, pedido, stop, central, pagina, rechazo
};

struct Orden {
  bool esFuncion;
  uint16_t loco;
  uint8_t velocidad;
  bool adelante;
  uint8_t funcion;
  bool encendida;
};

struct Vista {
  uint16_t loco;
  Fase fase;
  uint8_t velocidad;
};

class Demo {
public:
  static bool valido(const Plan& p);
  bool empezar(const Plan& p, uint32_t ahora, uint32_t semilla);
  void acabar(Fin motivo, uint32_t ahora);
  void cancelar(Fin motivo);
  void soltar(uint16_t loco, uint32_t ahora);
  void pagina(uint32_t ahora);
  bool siguiente(uint32_t ahora, Orden& orden);

  bool activa() const;
  bool acabando() const;
  Fin fin() const;
  bool lleva(uint16_t loco) const;
  size_t cantidad() const;
  bool vista(size_t i, Vista& v) const;
  uint32_t restanteS(uint32_t ahora) const;

private:
  struct Estado {
    Fase fase = Fase::fuera;
    uint8_t velocidad = 0;
    uint8_t velocidadFreno = 0;

    uint32_t inicioFase = 0;
    uint32_t duracionFase = 0;
    uint32_t ultimaMarcha = 0;
    uint32_t inicioBocina = 0;

    bool tieneMarcha = false;
    bool lucesEnviadas = false;
    bool motorEncendido = false;
    bool motorEnviado = false;
    bool bocinaEncendida = false;
    bool toqueIniciado = false;
    bool ceroPendiente = false;
  };

  Plan plan_{};
  Estado estados_[kMaxTrenes]{};

  bool activa_ = false;
  bool acabando_ = false;
  Fin fin_ = Fin::ninguno;
  Fin motivo_ = Fin::ninguno;

  uint32_t inicio_ = 0;
  uint32_t ultimaPagina_ = 0;
  uint32_t semilla_ = 1;

  size_t turno_ = 0;
  uint32_t inicioEsperaTurno_ = 0;
  uint32_t esperaTurnoMs_ = 0;
  bool turnoPendiente_ = false;

  uint32_t aleatorio();
  uint32_t variar(uint16_t segundos);
  bool conTurnos() const;

  void iniciarAviso(size_t i, uint32_t ahora);
  void iniciarMarcha(size_t i, uint32_t ahora);
  void iniciarFreno(size_t i, uint32_t ahora);
  void detener(size_t i, uint32_t ahora);
  void programarTurno(size_t anterior, uint32_t ahora,
                      uint32_t demora);
  void actualizarTurno(uint32_t ahora);
  void actualizar(size_t i, uint32_t ahora);
  void comprobarFin();

  bool calcularMarcha(size_t i, uint32_t ahora,
                      uint8_t& velocidad) const;
  bool emitirMarcha(size_t i, uint8_t velocidad,
                    uint32_t ahora, Orden& orden);
  bool emitirFuncion(size_t i, int8_t funcion,
                     bool encendida, Orden& orden);
};

} // namespace demo
