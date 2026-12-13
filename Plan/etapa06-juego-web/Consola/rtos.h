// ============================================================================
//  RTOS: temporizadores software de FreeRTOS + EventGroup (etapa 13)
// ============================================================================
//  Las acciones periódicas de la consola (publicar estado, datos de las placas,
//  reintentar resultados, FOTA periódica...) ya NO comparan millis() en un bucle:
//  cada una tiene un temporizador xTimerCreate().
//
//  PATRÓN (obligatorio):
//    - El callback del temporizador se ejecuta en la tarea "Tmr Svc" de FreeRTOS,
//      que atiende a TODOS los temporizadores: NO puede bloquear ni llamar a
//      MQTT / HTTP / Serial / flash. Solo hace xEventGroupSetBits() (avisa).
//    - El trabajo de verdad (publicar por MQTT, etc.) lo hace la tarea de
//      loop() (la "tarea de red"): espera con xEventGroupWaitBits() y, según el
//      bit que se despierte, hace lo que toca.
//
//      xTimer (Tmr Svc)  --SetBits-->  EventGroup  --WaitBits-->  loop() (trabaja)
//
//  Los bits también los activan otras tareas (p. ej. tareaJuego pone
//  EV_PUBLICAR_ESTADO al cambiar de fase), así que el EventGroup sirve además
//  como sincronización entre tareas.
// ============================================================================
#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/event_groups.h>
#include <freertos/timers.h>

// Bits del EventGroup (en ESP32 se pueden usar los 24 bits bajos)
static const EventBits_t EV_PUBLICAR_ESTADO    = 1 << 0;   // publicar GRUPO/juego/estado (y refrescar LED/página)
static const EventBits_t EV_DATOS_CONSOLA      = 1 << 1;   // publicar GRUPO/<consola>/datos
static const EventBits_t EV_DATOS_CAZADOR      = 1 << 2;   // publicar GRUPO/<cazador>/datos   (EV_DATOS_CONSOLA << 1)
static const EventBits_t EV_DATOS_PAJARO       = 1 << 3;   // publicar GRUPO/<pájaro>/datos    (EV_DATOS_CONSOLA << 2)
static const EventBits_t EV_REINTENTO_RESULTADO = 1 << 4;  // reenviar un resultado sin confirmar
static const EventBits_t EV_FOTA_PERIODICA     = 1 << 5;   // toca comprobar si hay firmware nuevo
static const EventBits_t EV_VIGILAR_NODOS      = 1 << 6;   // revisar si algún mando se ha caído / vuelto
static const EventBits_t EV_LIMPIAR_WEB        = 1 << 7;   // cerrar WebSockets muertos
static const EventBits_t EV_TODOS = EV_PUBLICAR_ESTADO | EV_DATOS_CONSOLA | EV_DATOS_CAZADOR | EV_DATOS_PAJARO |
                                    EV_REINTENTO_RESULTADO | EV_FOTA_PERIODICA | EV_VIGILAR_NODOS | EV_LIMPIAR_WEB;

namespace Rtos {
  extern EventGroupHandle_t eventos;       // se crea en iniciar() (llamarlo lo primero en setup)
  void iniciar();
  // Avisa a loop(). Válido desde cualquier tarea y desde un callback de temporizador (no desde una ISR)
  void avisar(EventBits_t bits);
}
