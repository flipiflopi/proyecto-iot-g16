// ============================================================================
//  PROTOCOLO ESP-NOW consola <-> mandos (el MISMO archivo en MandoConsola)
// ============================================================================
//  Compatible con la prueba 09 y con MandoIMU (etapa 3): emparejamiento y
//  orientación no cambian. Lo nuevo es ORDEN_MANDO (consola -> mando).
#pragma once
#include <stdint.h>

#define MAGIC_PROTOCOLO 0x1A7E2026

enum TipoMsg : uint8_t {
  BUSCAR_BASE = 1,    // mando -> broadcast: ¿dónde estás?
  SOY_BASE    = 2,    // consola -> mando: estoy en el canal X
  ORIENTACION = 10,   // mando -> consola, 50 Hz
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
  uint8_t  botones;   // bit0 = gatillo / turbo
} PaqueteOrientacion;

enum AccionMando : uint8_t { ACC_VIBRAR = 1, ACC_LED = 2 };

enum PatronVibracion : uint8_t {
  VIB_CORTA = 1,      // impacto (cazador), disparo
  VIB_DOBLE = 2,      // recentrado, cargador vacío
  VIB_LARGA = 3,      // impacto (pájaro)
  VIB_TRIPLE = 4,     // fin de partida
  VIB_SUAVE = 5       // te están apuntando (pájaro)
};

enum ColorMando : uint8_t { LED_AUTO = 0, LED_VERDE = 1, LED_ROJO = 2, LED_AZUL = 3, LED_AMARILLO = 4, LED_BLANCO = 5, LED_APAGADO = 6 };

enum IdMando : uint8_t { MANDO_CAZADOR = 1, MANDO_PAJARO = 2 };
