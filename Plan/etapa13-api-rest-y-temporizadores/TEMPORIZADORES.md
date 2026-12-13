# Temporizadores software de FreeRTOS en la consola (etapa 13)

La consola (ESP32-C3, `Plan/etapa06-juego-web/Consola/`) ya tenía **tareas** (`xTaskCreate`),
**colas** (`xQueueCreate`) y **mutex / secciones críticas**. Esta etapa añade los
**temporizadores software** (`xTimerCreate`) y un **EventGroup** que los une con la tarea que trabaja.
Antes, las acciones periódicas se hacían comparando `millis()` en `loop()`
(`if (ahora - tEstado >= periodo) ...`); ahora cada una tiene su temporizador.
El bucle del juego a 50 Hz (`vTaskDelayUntil`) y la lógica del juego no se han tocado.

## Temporizadores

Todos son de **auto-recarga** (`pdTRUE`) y arrancan en `setup()`. Su callback solo hace
`xEventGroupSetBits()`; el trabajo lo hace `loop()` (la tarea de red/MQTT).

| Temporizador | Periodo | Quién lo cambia | Bit que pone | Qué hace `loop()` al despertar |
|---|---|---|---|---|
| `estado` (Consola.ino) | 1 s jugando / cuenta atrás, 5 s el resto (`ESTADO_JUGANDO_MS`, `ESTADO_REPOSO_MS`) | `loop()` con `xTimerChangePeriod` al cambiar de fase; `xTimerReset` en cada publicación | `EV_PUBLICAR_ESTADO` | Publica `GRUPO/juego/estado` (retenido), actualiza la página y el LED |
| `datos` x3 (nodos.cpp): consola, cazador, pájaro | `envia` de cada placa (300 s por defecto) | `loop()` al recibir `GRUPO/<id>/config` o `GRUPO/all/config` con `{"envia":N}` (`null`/ausente = sin cambio): `xTimerChangePeriod` | `EV_DATOS_CONSOLA`, `EV_DATOS_CAZADOR`, `EV_DATOS_PAJARO` | Publica `GRUPO/<id>/datos` (los mandos solo si están online) |
| `reintento` (Consola.ino) | 5 s (`REINTENTO_RESULTADO_MS`) | `loop()` lo reinicia (`xTimerReset`) al guardar un resultado nuevo | `EV_REINTENTO_RESULTADO` | Si hay MQTT y resultados sin `ack`, reenvía el más antiguo a `GRUPO/juego/resultado` |
| `fota` (fota.cpp) | `FOTA_PERIODO_MIN` min; si es 0 no se crea | Nadie (fijo en `config.h`) | `EV_FOTA_PERIODICA` | Llama a `Fota::pedir("periodica", ...)`; la descarga la hace luego `Fota::bucle` en `loop()` |
| `nodos` (nodos.cpp) | 250 ms (`NODOS_VIGILAR_MS`) | Nadie | `EV_VIGILAR_NODOS` | Revisa si algún mando se ha caído (`NODO_PERDIDO_MS` = 3 s) o ha vuelto y publica su `conexion` |
| `limpiaweb` (Consola.ino) | 1 s (`LIMPIAR_WEB_MS`) | Nadie | `EV_LIMPIAR_WEB` | `Web::limpiar()` cierra WebSockets muertos |

Además `EV_PUBLICAR_ESTADO` lo pone también `tareaJuego` cuando cambia la fase (y `loop()` al recibir el `ack`
de Node-RED): así el estado se publica al momento, igual que antes con la variable `cambioFase`.

Lo que **no** se ha pasado a temporizador: el juego a 50 Hz (ya usa `vTaskDelayUntil`), el antirrebote y la
pulsación larga del botón BOOT (necesitan sondear el pin en cada vuelta), y el reintento de conexión MQTT cada 5 s
(`red.cpp`, necesita estar junto a `mqtt.loop()`).

## Por qué el callback no publica directamente

Los callbacks de los `xTimer` se ejecutan todos en **una única tarea de FreeRTOS, "Tmr Svc"** (servicio de
temporizadores). Si un callback se bloquea, se retrasan **todos** los demás temporizadores, y la cola de
comandos de temporizadores puede llenarse. Publicar por MQTT (`PubSubClient`) usa un socket TCP que puede
tardar hasta `setSocketTimeout` (3 s) y no es seguro llamarlo desde dos tareas a la vez: ya lo usa `loop()`,
y `PubSubClient` no es thread-safe. Lo mismo vale para HTTP (FOTA), `Serial` extenso o escribir en flash.
Por eso el callback solo **avisa** (microsegundos) y la tarea dueña del recurso (`loop()`, la única que toca MQTT)
hace el trabajo. Efecto secundario bueno: si dos avisos coinciden, se atienden en la misma vuelta.

## Diagrama

```
  tarea "Tmr Svc" (callbacks cortos, no bloquean)
 ┌────────────────────────────────────────────┐
 │ tmrEstado     ──► EV_PUBLICAR_ESTADO       │
 │ tmrDatos[0..2]──► EV_DATOS_CONSOLA/CAZ/PAJ │         EventGroup
 │ tmrReintento  ──► EV_REINTENTO_RESULTADO   │───►  Rtos::eventos  ───►  loop() (tarea de red)
 │ tmrFota       ──► EV_FOTA_PERIODICA        │      (xEventGroupSetBits)   xEventGroupWaitBits(..., 5 ms)
 │ tmrNodos      ──► EV_VIGILAR_NODOS         │                              │ publica estado / datos (MQTT)
 │ tmrLimpiaWeb  ──► EV_LIMPIAR_WEB           │                              │ reenvía resultado, FOTA,
 └────────────────────────────────────────────┘                              │ vigila mandos, limpia WebSockets
 tareaJuego (50 Hz) ──► EV_PUBLICAR_ESTADO (cambio de fase) ─────────────────┘
 loop() ──► xTimerChangePeriod / xTimerReset (estado 1↔5 s, envia por MQTT)  (nunca desde una ISR)
```

`loop()` ya no usa `delay(5)`: espera con `xEventGroupWaitBits(..., pdMS_TO_TICKS(5))`, que es la misma pausa
máxima pero se interrumpe en cuanto llega un bit. Con eso sigue atendiendo MQTT, botón y monitor serie cada
5 ms como antes.

## Cómo comprobarlo por el monitor serie (115200)

1. Al arrancar sale una línea nueva, p. ej.:
   `[RTOS] Temporizadores: estado 1/5 s, datos 300/300/300 s (consola/cazador/pajaro), reintento resultado 5 s, vigilar mandos 250 ms, limpiar web 1000 ms, FOTA periodica desactivada`
2. Pulsad `i` (iniciar partida): sale `[RTOS] Temporizador de estado: ahora cada 1 s`; al terminar o con `p`,
   `... ahora cada 5 s`. En MQTT (`mosquitto_sub -t 'II16/juego/estado'`) se ven llegar los estados cada 1 s
   jugando y cada 5 s fuera.
3. Cambiad `envia`: `mosquitto_pub -t 'II16/<id>/config' -m '{"envia":10}'` -> sale `[NODOS] ... datos cada 10 s` y
   llega un `GRUPO/<id>/datos` inmediato y luego cada 10 s. `{"envia":null}` no cambia nada.
4. Reintento: parad el broker o no contestéis el `ack`, terminad una partida: con MQTT activo y sin `ack` aparece
   `[PARTIDA] Reenviando <id> (sin confirmar)` cada 5 s hasta que llega el `ack`.
5. Mandos: apagad un mando y a los ~3 s sale `[NODOS] ... OFFLINE`; al volver, `online`.
6. FOTA periódica: poned `FOTA_PERIODO_MIN` a 1 en `config.h`; la línea de arranque dirá `FOTA periodica cada 1 min`
   y cada minuto se verá el evento `fota` (`comprobando`).

## Para la memoria (FreeRTOS)

> La consola usa FreeRTOS con tareas, colas, mutex, temporizadores y un grupo de eventos. Hay tres tareas: `tareaJuego`
> (50 Hz, `vTaskDelayUntil`), `tareaMandos` (recibe ESP-NOW) y `loop()`, que atiende MQTT, el botón y la FOTA.
> Las tareas se comunican con colas (`colaOrdenes`, `colaSalida`, `colaRx`) y se protegen los datos compartidos con
> un mutex (WebSocket) y secciones críticas (foto compartida del juego). Las acciones periódicas (publicar el
> estado cada 1 s jugando o 5 s en reposo, publicar los `datos` de cada placa cada `envia` segundos, reenviar los
> resultados sin confirmar cada 5 s, la comprobación periódica de FOTA y la vigilancia de los mandos) usan
> temporizadores software `xTimerCreate`, cuyos periodos se cambian con `xTimerChangePeriod` desde la tarea (por
> ejemplo, `envia` llegado por MQTT). Como los callbacks de los temporizadores corren en la tarea de servicio de
> temporizadores y no pueden bloquearse, solo ponen un bit en un `EventGroup` (`EV_PUBLICAR_ESTADO`, `EV_DATOS_*`...)
> y `loop()`, que espera con `xEventGroupWaitBits`, es quien realiza la publicación MQTT.
