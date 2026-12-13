// ============================================================================
//  NODOS: topics obligatorios de cada placa (GRUPO/<CHIPID>/...)
// ============================================================================
//  Los mandos no tienen MQTT (solo ESP-NOW): la consola publica en su nombre.
//    GRUPO/<id>/conexion  {"CHIPID","online","tipo",...}  RETENIDO
//        consola: online:true al conectar y LWT online:false (red.cpp)
//        mandos:  online:false si dejan de enviar NODO_PERDIDO_MS (latido = la
//                 propia orientación a 50 Hz), true cuando vuelven
//    GRUPO/<id>/datos     cada "envia" segundos (y al conectar)
//    GRUPO/<id>/config    {"envia":N} 1..3600 s; null o ausente = no cambia (se guarda en flash)
//    GRUPO/<id>/orden     mandos: {"orden":"vibrar","patron":"triple"} · {"orden":"led","color":"rojo"}
//    GRUPO/all/config y GRUPO/all/orden: lo mismo para todas las placas a la vez
//  <id> = esp32c3-XXXXXX (últimos 3 bytes de la MAC, como la prueba 03)
// ============================================================================
#pragma once
#include <Arduino.h>
#include "rtos.h"

namespace Nodos {
  void iniciar(void (*publicarEvento)(const char *tipo, const char *extra));
  void alConectarMQTT();                  // volver a publicar conexion y datos de todos
  // Topic GRUPO/<nodo>/<tipo> que no es de "juego". true si era para una de nuestras placas
  bool alMensaje(const char *nodo, const char *tipo, const char *txt, unsigned int len);
  // Desde loop(): "ev" son los bits del EventGroup (EV_DATOS_*, EV_VIGILAR_NODOS) puestos por los temporizadores de nodos.cpp
  void bucle(uint32_t ahora, const char *fase, EventBits_t ev);
  uint32_t periodoDatosS(uint8_t i);      // "envia" actual de la placa i (0 consola, 1 cazador, 2 pájaro)
  const char *idMando(uint8_t id);        // "" si ese mando no se ha visto nunca
}
