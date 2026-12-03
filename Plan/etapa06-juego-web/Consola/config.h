// ============================================================================
//  CONFIGURACIÓN DE LA CONSOLA (lo único que hay que tocar para otro equipo)
// ============================================================================
//  - Otro grupo / otro broker: cambiad GRUPO (todos los topics empiezan por él)
//    y rellenad secrets.h (WiFi + MQTT).
//  - Otra placa: cambiad los pines de abajo.
//  - Los valores del juego (duración, vidas...) son solo los de arranque: los
//    cambia el dashboard de Node-RED (topic GRUPO/juego/config) y la consola los
//    guarda en su flash.
// ============================================================================
#pragma once

#define VERSION_CONSOLA   "1.0.0"

// ---------- Identidad y MQTT ----------
#define GRUPO             "II16"              // prefijo obligatorio de los topics
// Topics (GRUPO + sufijo): ver Plan/CONTRATO-MQTT.md
#define SUF_CONFIG        "/juego/config"     // Node-RED -> consola (retenido)
#define SUF_ORDEN         "/juego/orden"      // Node-RED -> consola
#define SUF_ACK           "/juego/ack"        // Node-RED -> consola (partida guardada)
#define SUF_ESTADO        "/juego/estado"     // consola -> Node-RED (retenido)
#define SUF_EVENTO        "/juego/evento"     // consola -> Node-RED (log)
#define SUF_RESULTADO     "/juego/resultado"  // consola -> Node-RED (al final de cada partida)
#define SUF_CONEXION      "/juego/conexion"   // consola -> Node-RED (retenido, con LWT)

// ---------- Pines de la placa base ----------
#define PIN_BOTON_BASE    9      // BOOT: pulsar = iniciar / parar partida sin Node-RED
#ifdef RGB_BUILTIN
#define PIN_LED_BASE      RGB_BUILTIN
#else
#define PIN_LED_BASE      8
#endif
#define BRILLO_LED        25     // 0-255

// ---------- Tiempos ----------
#define PERIODO_JUEGO_MS      20     // 50 Hz: lógica del juego y envío al navegador
#define CUENTA_ATRAS_MS       3000   // 3, 2, 1... antes de empezar
#define MANDO_PERDIDO_MS      600    // sin datos de un mando -> desconectado
#define ESTADO_JUGANDO_MS     1000   // estado por MQTT mientras se juega
#define ESTADO_REPOSO_MS      5000   // estado por MQTT el resto del tiempo
#define REINTENTO_RESULTADO_MS 5000  // reenviar el resultado hasta recibir el ack
#define RESULTADOS_PENDIENTES 4      // partidas sin confirmar que se guardan en flash

// ---------- Opciones ----------
#define MANDO_VIRTUAL     1      // 1 = la página acepta ratón/teclado si no hay mando real (?virtual=1)
#define USAR_NTP          1      // 1 = fecha real en los resultados (la WiFi tiene internet)
#define ZONA_HORARIA      "CET-1CEST,M3.5.0,M10.5.0/3"

// ---------- Mundo del juego (coordenadas lógicas; la página las escala) ----------
#define ANCHO_MUNDO       900
#define ALTO_MUNDO        520
