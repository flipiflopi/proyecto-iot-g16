// ============================================================================
//  MANDOS: ESP-NOW con el cazador y el pájaro (emparejamiento, orientación,
//  órdenes de vibración/LED) + mando virtual desde la página.
// ============================================================================
#pragma once
#include <stdint.h>
#include "protocolo.h"
#include "juego.h"

struct EstadisticasMando {
  uint32_t paquetes, perdidos;
  bool     conectado, virtual_;
  char     mac[18];
  uint32_t version;
};

// Lo que se sabe de un mando real (para publicar en su nombre: nodos.cpp)
struct InfoMando {
  uint8_t  mac[6];
  uint32_t tUltimo;       // millis() del último paquete de orientación (0 = nunca)
  int8_t   rssi;          // dBm del último paquete
  uint32_t version;
  uint32_t paquetes, perdidos;
  float    yaw, pitch, roll;
};

namespace Mandos {
  bool iniciar(uint8_t canalWiFi);                 // después de conectar la WiFi
  void cambiarCanal(uint8_t canalWiFi);            // si la WiFi se reconecta en otro canal
  // Última entrada del mando (id 1 o 2). Los botones se acumulan entre lecturas
  // para que no se pierda una pulsación corta.
  void leer(uint8_t id, EntradaMando &e, uint32_t ahora);
  void inyectarVirtual(uint8_t id, float yaw, float pitch, float roll, bool boton, uint32_t ahora);
  bool ordenar(uint8_t id, AccionMando accion, uint32_t parametro);  // false si no hay mando real
  void estadisticas(uint8_t id, EstadisticasMando &s, uint32_t ahora);
  void reiniciarContadores();
  // FOTA: versión que dice tener cada mando (0 = aún no la ha dicho) y resultado de su último intento
  uint32_t version(uint8_t id);
  EstadoFota estadoFota(uint8_t id, uint32_t *cuando = nullptr);   // cuando = millis() del último VERSION_MANDO
  bool conectadoReal(uint8_t id, uint32_t ahora);
  bool info(uint8_t id, InfoMando &i);              // false si ese mando no se ha visto nunca
}
