// ============================================================================
//  PROTOCOLO ESP-NOW consola <-> mandos (el MISMO archivo en MandoConsola)
// ============================================================================
//  Compatible con la prueba 09 y con MandoIMU (etapa 3): emparejamiento y
//  orientación no cambian. Lo nuevo es ORDEN_MANDO (consola -> mando) y, para la
//  FOTA (etapa 9), VERSION_MANDO (mando -> consola) y la acción ACC_FOTA.
#pragma once
#include <stdint.h>

#define MAGIC_PROTOCOLO 0x1A7E2026

enum TipoMsg : uint8_t {
  BUSCAR_BASE = 1,    // mando -> broadcast: ¿dónde estás?
  SOY_BASE    = 2,    // consola -> mando: estoy en el canal X
  ORIENTACION = 10,   // mando -> consola, 50 Hz
  VERSION_MANDO = 11, // mando -> consola, cada 5 s: canal = id, dato = versión del firmware, seq = EstadoFota
  ORDEN_MANDO = 20    // consola -> mando: vibrar, LED... (unicast con ACK)
};

// Emparejamiento y órdenes
typedef struct __attribute__((packed)) {
  uint32_t magic;
  uint8_t  tipo;
  uint8_t  canal;     // SOY_BASE: canal de la WiFi. ORDEN_MANDO: acción (AccionMando)
  uint16_t seq;
  uint32_t dato;      // ORDEN_MANDO: parámetro (patrón de vibración, color...)
} Msg;

// Orientación del mando
typedef struct __attribute__((packed)) {
  uint32_t magic;
  uint8_t  tipo;      // ORIENTACION
  uint8_t  id;        // 1 cazador, 2 pájaro
  uint16_t seq;
  float    yaw, pitch, roll;   // grados, ya recentrados
  uint8_t  botones;   // bits: 0 = gatillo (disparo / turbo), 1 = botón A (recentrar), 2 = botón 1, 3 = botón 2 (turbo del pájaro), 4 = recién recentrado (~300 ms; no es un botón: el pájaro salta al centro)
} PaqueteOrientacion;

enum AccionMando : uint8_t { ACC_VIBRAR = 1, ACC_LED = 2, ACC_FOTA = 3 };   // ACC_FOTA: dato = versión que hay en el servidor

// Resultado del último intento de FOTA del mando (campo seq de VERSION_MANDO)
enum EstadoFota : uint8_t { FOTA_NADA = 0, FOTA_FALLO = 1, FOTA_AL_DIA = 2, FOTA_SIN_CONFIG = 3 };

enum PatronVibracion : uint8_t {
  VIB_CORTA = 1,      // impacto (cazador), disparo
  VIB_DOBLE = 2,      // recentrado, cargador vacío
  VIB_LARGA = 3,      // impacto (pájaro)
  VIB_TRIPLE = 4,     // fin de partida
  VIB_SUAVE = 5       // te están apuntando (pájaro)
};

enum ColorMando : uint8_t { LED_AUTO = 0, LED_VERDE = 1, LED_ROJO = 2, LED_AZUL = 3, LED_AMARILLO = 4, LED_BLANCO = 5, LED_APAGADO = 6 };

enum IdMando : uint8_t { MANDO_CAZADOR = 1, MANDO_PAJARO = 2 };
