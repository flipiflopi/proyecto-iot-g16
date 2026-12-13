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

// Versión del firmware: un número entero. SUBIDLA (2, 3...) en cada versión nueva que
// publiquéis en el servidor FOTA: la consola solo se actualiza si el servidor tiene una MAYOR.
#ifndef FW_CONSOLA                    // (preparar_version.py la pasa con -DFW_CONSOLA=N)
#define FW_CONSOLA        1
#endif
#define TXT_(x)           #x
#define TXT(x)            TXT_(x)
#define VERSION_CONSOLA   TXT(FW_CONSOLA)

// ---------- Identidad y MQTT ----------
#define GRUPO             "II16"              // prefijo obligatorio de los topics
// Topics (GRUPO + sufijo): ver Plan/CONTRATO-MQTT.md
#define SUF_CONFIG        "/juego/config"     // Node-RED -> consola (retenido)
#define SUF_ORDEN         "/juego/orden"      // Node-RED -> consola
#define SUF_ACK           "/juego/ack"        // Node-RED -> consola (partida guardada)
#define SUF_ESTADO        "/juego/estado"     // consola -> Node-RED (retenido)
#define SUF_EVENTO        "/juego/evento"     // consola -> Node-RED (log)
#define SUF_RESULTADO     "/juego/resultado"  // consola -> Node-RED (al final de cada partida)
#define SUF_CONEXION      "/juego/conexion"   // consola -> Node-RED (retenido)
// Topics obligatorios de cada placa: GRUPO/<CHIPID>/conexion (retenido; el de la consola lleva el LWT),
// /datos, /config, /orden y GRUPO/all/... (ver nodos.h). Los de los mandos los publica la consola.

// ---------- Pines de la placa base ----------
#define PIN_BOTON_BASE    9      // BOOT: pulsar = iniciar / parar partida sin Node-RED
#ifdef RGB_BUILTIN
#define PIN_LED_BASE      RGB_BUILTIN
#else
#define PIN_LED_BASE      8
#endif
#define BRILLO_LED        25     // 0-255

// ---------- Tiempos ----------
#define PERIODO_JUEGO_MS      20     // 50 Hz: lógica del juego
#define WEB_CADA_N            2      // al navegador 1 de cada N fotos (2 = 25 Hz): menos carga para una WiFi floja
#define TX_POTENCIA_CONECTADO WIFI_POWER_15dBm   // tras conectar (para conectar se usa 8,5 dBm). Si se reinicia o no conecta, probad WIFI_POWER_11dBm
#define CUENTA_ATRAS_MS       3000   // 3, 2, 1... antes de empezar
#define MANDO_PERDIDO_MS      600    // sin datos de un mando -> desconectado
#define ESTADO_JUGANDO_MS     1000   // estado por MQTT mientras se juega
#define ESTADO_REPOSO_MS      5000   // estado por MQTT el resto del tiempo
#define REINTENTO_RESULTADO_MS 5000  // reenviar el resultado hasta recibir el ack
#define RESULTADOS_PENDIENTES 4      // partidas sin confirmar que se guardan en flash

#define DATOS_PERIODO_S       300    // "datos" de cada placa cada N s (lo cambia GRUPO/<id>/config {"envia":N})
#define NODOS_VIGILAR_MS      250    // temporizador que revisa si un mando se ha caído / vuelto (RTOS)
#define LIMPIAR_WEB_MS        1000   // temporizador que cierra WebSockets muertos (RTOS)
#define NODO_PERDIDO_MS       3000   // sin paquetes de un mando -> su conexion pasa a online:false

// ---------- Cazador: recarga y mira ----------
#define RECARGA_PITCH_GRADOS  -45    // recarga = apuntar al suelo: pitch por debajo de esto (grados)
#define MIRA_CONGELA_PITCH    -40    // con pitch por debajo de esto la mira se congela (el yaw de Euler es inestable cerca de -90)

// ---------- Opciones ----------
#define MANDO_VIRTUAL     1      // 1 = la página acepta ratón/teclado si no hay mando real (?virtual=1)
#define USAR_NTP          1      // 1 = fecha real en los resultados (la WiFi tiene internet)
#define ZONA_HORARIA      "CET-1CEST,M3.5.0,M10.5.0/3"

// ---------- FOTA (etapa 9). La URL del servidor va en secrets.h (FOTA_URL) ----------
#define FOTA_AL_ARRANCAR      1      // 1 = comprobar si hay versión nueva de la consola al encender
#define FOTA_PERIODO_MIN      0      // comprobar cada N minutos (consola y mandos); 0 = nunca
#define FOTA_PULSACION_MS     2000   // mantener BOOT este tiempo = actualizar todo
#define FOTA_ESPERA_MANDO_MS  120000 // lo que se espera a que un mando vuelva con la versión nueva
#define FOTA_HTTPS            0      // 1 = admite FOTA_URL "https://..." (TLS ocupa ~100 KB: puede que haga falta Partition Scheme "Minimal SPIFFS")

// ---------- Mundo del juego (coordenadas lógicas; la página las escala) ----------
#define ANCHO_MUNDO       900
#define ALTO_MUNDO        520
