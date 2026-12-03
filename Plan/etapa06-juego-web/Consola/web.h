// ============================================================================
//  WEB: la consola sirve la página del juego y le envía el estado por
//  WebSocket a 50 Hz. El navegador SOLO DIBUJA (y, si se pide, hace de mando
//  virtual con ratón y teclado).
//    http://<ip>/              página del juego   (?virtual=1 ratón + teclado)
//    ws://<ip>/ws              estado 50 Hz (JSON compacto)
//    http://<ip>/api/estado    último estado (JSON), para otros equipos
//    http://<ip>/api/config    configuración actual (JSON)
// ============================================================================
#pragma once
#include <Arduino.h>

namespace Web {
  void    iniciar();
  void    enviar(const char *texto);            // a todos los navegadores (se salta si no dan abasto)
  bool    pideInfo();                           // ¿se ha conectado un navegador nuevo?
  uint8_t navegadores();
  void    limpiar();                            // llamar ~1 vez por segundo
  void    fijarEstado(const String &json);      // lo que devuelve /api/estado
  void    fijarConfig(const String &json);      // lo que devuelve /api/config
}
