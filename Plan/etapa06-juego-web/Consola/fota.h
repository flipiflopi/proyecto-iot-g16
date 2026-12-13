// ============================================================================
//  FOTA (etapa 9): actualizar la consola y los mandos por WiFi con una orden
// ============================================================================
//  Servidor: una carpeta web (FOTA_URL en secrets.h) con, para cada equipo,
//  <equipo>.txt (la versión, un número) y <equipo>.bin (el firmware):
//      consola.txt  consola.bin  cazador.txt  cazador.bin  pajaro.txt  pajaro.bin
//  Para otro servidor (p. ej. el de la universidad) solo hay que cambiar
//  urlVersion() / urlFirmware() en fota.cpp.
//
//  Orden de una actualización completa:
//   1) lee las versiones del servidor;
//   2) a cada mando conectado con versión vieja le manda ACC_FOTA por ESP-NOW:
//      el mando se conecta a la WiFi, se descarga su firmware, se reinicia y
//      vuelve a emparejarse diciendo su versión nueva (VERSION_MANDO);
//   3) por último se actualiza la consola (se reinicia).
//  Nunca durante una partida. Cada paso se publica como evento "fota" por MQTT.
// ============================================================================
#pragma once
#include <Arduino.h>
#include "rtos.h"

namespace Fota {
  // publicar(json_sin_llaves): la consola lo envía como evento "fota" por MQTT
  void iniciar(void (*publicar)(const char *extra));
  // Pide una actualización. Devuelve nullptr si se acepta, o el motivo si no
  // ("partida en marcha", "ya hay una en marcha", "sin FOTA_URL").
  const char *pedir(const char *origen, bool mandos, bool jugando);
  // Desde loop(). "ev" = bits del EventGroup: EV_FOTA_PERIODICA lo pone el temporizador de FOTA_PERIODO_MIN
  void bucle(bool jugando, bool mqttOk, EventBits_t ev);
  bool ocupada();
  const char *paso();                       // para el estado: "inactiva", "mandos", "consola"...
}
