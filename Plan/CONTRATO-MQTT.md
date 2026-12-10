# Contrato MQTT de la consola (consola ↔ Node-RED)

> Lo que se dicen la **consola** (ESP32-C3 base, que tiene el juego) y **Node-RED** (dashboards + MongoDB).
> Mientras los dos respeten este contrato, cada parte se puede cambiar o llevar a otro equipo sin tocar la otra:
> otra placa, otro PC con Node-RED, otro broker o el [simulador](etapa07-base-de-datos/nodered/simulador_consola.py).

## Reparto de papeles
| Quién | Qué hace | Qué NO hace |
|---|---|---|
| **Consola (ESP32)** | Tiene el juego en su memoria: reglas, tiempo, impactos, puntos, vibración de los mandos. Sirve la página y le manda el estado a 50 Hz. Guarda la config y las partidas sin confirmar en su flash. Genera el registro completo de cada partida | No depende del PC: si se cae Node-RED o la WiFi, la partida sigue y el resultado se envía después |
| **Navegador (PC)** | Dibuja lo que le manda la consola (`http://<ip>/`) | No decide nada |
| **Node-RED** | Dashboard **Partida** (jugadores, opciones, iniciar/parar) y dashboard **Ranking**. Guarda en MongoDB y confirma | No interviene en el tiempo real |

## Topics
Todos empiezan por el grupo (`GRUPO` en `config.h` de la consola; `II16`).

| Topic | Sentido | Retenido | Cuándo | Contenido |
|---|---|---|---|---|
| `II16/juego/config` | Node-RED → consola | **sí** | Al pulsar *Enviar a la consola* | Jugadores y opciones de juego (abajo) |
| `II16/juego/orden` | Node-RED → consola | no | Botones del dashboard y bot de Telegram | `{"orden":"iniciar"}` · `parar` · `reiniciar` · `estado` · `reiniciar_consola` (también vale el texto solo) · `{"orden":"vibrar","mando":"cazador","patron":"triple"}` (`corta` · `doble` · `larga` · `triple` · `suave`) · `{"orden":"led","mando":"pajaro","color":"rojo"}` (`verde` · `rojo` · `azul` · `amarillo` · `blanco` · `apagado` · `auto`) · `actualizar` (FOTA de consola y mandos, etapa 9; si no se puede, el evento `orden` lleva `ok:false` y el motivo en `valor`). Campo opcional `origen` (`telegram`, `dashboard`) |
| `II16/juego/ack` | Node-RED → consola | no | Partida ya guardada en MongoDB | `{"partida_id":"esp32c3-A1B2C3-0007","guardado":true}` |
| `II16/juego/estado` | consola → Node-RED | **sí** | Cada 1 s jugando, cada 5 s en reposo y al cambiar de fase | Fase, tiempo, marcador, mandos (abajo) |
| `II16/juego/evento` | consola → Node-RED | no | Cada cosa que pasa | Para el log (abajo) |
| `II16/juego/resultado` | consola → Node-RED | no | Al terminar cada partida; **se reenvía cada 5 s hasta recibir el ack** | Registro completo de la partida (abajo) |
| `II16/juego/conexion` | consola → Node-RED | **sí** | Al conectar. Si la consola cae, Node-RED lo pone a `online:false` al ver el LWT de `II16/<CHIPID>/conexion` (abajo) | `{"online":true,"consola":"esp32c3-A1B2C3","ip":"192.168.1.40","version":"1.0.0","grupo":"II16"}` |

### `config` (Node-RED → consola)
Todos los campos son opcionales: lo que no venga se queda como estaba. La consola corrige lo que esté fuera de rango
y lo guarda en su flash (al reiniciarse sigue con la última config).
```json
{ "cazador": "Iván", "pajaro": "Miguel", "escenario": "bosque",
  "duracion_s": 60, "vidas_pajaro": 3, "balas_cargador": 5, "radio_impacto_px": 40,
  "invulnerable_s": 1.5, "cadencia_s": 0.4, "recarga_s": 1, "turbo_s": 1, "turbo_espera_s": 5,
  "sensibilidad_px_grado": 8, "velocidad_pajaro": 260 }
```
| Campo | Rango | Qué es |
|---|---|---|
| `escenario` | `cielo` · `bosque` · `noche` | Fondo de la página |
| `duracion_s` | 15-300 | Duración de la partida |
| `vidas_pajaro` | 1-10 | |
| `balas_cargador` | 1-30 | Se recarga apuntando al suelo (pitch < −60°) durante `recarga_s` |
| `radio_impacto_px` | 10-150 | Tamaño de la mira (mundo de 900 × 520 px) |
| `invulnerable_s` | 0-5 | Tras cada impacto |
| `cadencia_s` | 0,1-3 | Mínimo entre disparos |
| `turbo_s` / `turbo_espera_s` | 0,2-5 / 0-30 | Turbo del pájaro (botón) |
| `sensibilidad_px_grado` | 2-30 | Píxeles que se mueve la mira por grado de giro |
| `velocidad_pajaro` | 50-800 | px/s con el mando inclinado 30° |

### `estado` (consola → Node-RED)
```json
{ "consola": "esp32c3-A1B2C3", "version": "1.0.0", "fase": "jugando", "partida_id": "esp32c3-A1B2C3-0007",
  "restante_s": 41.2, "cazador": "Iván", "pajaro": "Miguel", "escenario": "bosque", "duracion_s": 60,
  "vidas": 2, "balas": 3, "puntos_cazador": 68, "puntos_pajaro": 190,
  "mandos": { "cazador": { "conectado": true, "virtual": false }, "pajaro": { "conectado": true, "virtual": false } },
  "navegadores": 1, "ip": "192.168.1.40", "url": "http://192.168.1.40/", "rssi": -52, "heap": 180000,
  "uptime_s": 734, "pendientes": 0 }
```
`fase`: `esperando` → `cuenta_atras` (3 s) → `jugando` → `fin`. `pendientes` = partidas en la flash sin confirmar.
El mismo JSON se puede leer por HTTP en `http://<ip>/api/estado` (y la config en `/api/config`).

### `evento` (consola → Node-RED → colección `log_eventos`)
```json
{ "consola": "esp32c3-A1B2C3", "partida_id": "esp32c3-A1B2C3-0007", "tipo": "impacto", "t": 18.4, "puntos": 69, "vidas": 2 }
```
| `tipo` | Campos extra |
|---|---|
| `inicio`, `recarga`, `turbo`, `turbo_listo`, `sin_balas` | — |
| `disparo` | `acierto`, `protegido` (pájaro invulnerable), `balas` |
| `impacto` | `puntos`, `vidas` |
| `fin` | `motivo` (`muerte` · `tiempo` · `parada`), `ganador` (`cazador` · `pajaro` · `ninguno`) |
| `mando_conectado`, `mando_desconectado` | `mando`, `virtual` |
| `orden` | `orden`, `origen` (`node-red` · `boton` · `telegram`), `ok` (si se pudo hacer: p. ej. `false` si el mando no está conectado), `mando` y `valor` en vibrar/led |
| `config` | `config` |
| `fota` | `paso` (`comprobando` · `al_dia` · `no_conectado` · `mando_actualizando` · `mando_ok` · `descargando` · `actualizada` · `error` · `fin`), `origen` (`telegram` · `boton` · `arranque` · `periodica` · `serie`), `equipo` (`consola` · `cazador` · `pajaro`), `version`, `nueva`, `detalle` |

Node-RED añade al log sus propios eventos: `fase`, `consola_conectada`/`consola_desconectada`, `config_enviada`, `partida_guardada`.

### `resultado` (consola → Node-RED → colección `partidas`)
```json
{ "partida_id": "esp32c3-A1B2C3-0007", "consola": "esp32c3-A1B2C3", "version": "1.0.0", "origen": "consola",
  "inicio": "2026-12-03T17:05:12Z", "escenario": "bosque", "duracion_s": 60, "duracion_real_s": 42.3,
  "motivo": "muerte", "ganador": "cazador", "valida": true,
  "config": { "escenario": "bosque", "duracion_s": 60, "vidas_pajaro": 3, "...": "..." },
  "cazador": { "nombre": "Iván", "puntos": 259, "impactos": 3, "disparos": 9, "precision_pct": 33, "recargas": 1,
               "sin_balas": 0, "bonus": 89, "segundos_apuntado": 6.2,
               "tiempos_impacto_s": [10.1, 25.6, 42.3], "puntos_impacto": [83, 57, 30] },
  "pajaro": { "nombre": "Miguel", "puntos": 423, "vidas_iniciales": 3, "vidas_restantes": 0, "segundos_vivo": 42.3,
              "turbos": 4, "veces_apuntado": 11 },
  "mandos": { "cazador": { "paquetes": 2110, "perdidos": 3, "virtual": false, "mac": "58:CF:79:D6:F5:D0" },
              "pajaro":  { "paquetes": 2108, "perdidos": 1, "virtual": false, "mac": "..." } } }
```
- **Puntos** ([REGLAS.md](etapa06-juego-web/REGLAS.md)): cada impacto `round(100 × (duración − t) / duración)`; si mata, bonus
  `round(300 × (duración − t) / duración)`. Pájaro: `round(10 × segundos vivo)` y, si sobrevive, `10 × duración + 100 × vidas`.
- `inicio` es la hora real (NTP) o `null` si la consola aún no la tiene; Node-RED pone `fecha` (= `inicio` o la hora de llegada) y `guardado`.
- `valida: false` = partida **parada a mano**: se guarda, pero no cuenta para el ranking.

### Entrega garantizada de los resultados
1. Al terminar, la consola **guarda el resultado en su flash** (hasta 4 partidas) y lo publica.
2. Node-RED lo guarda con `updateOne` + `upsert` (`$setOnInsert`) por `partida_id` → responde en `II16/juego/ack`.
3. La consola lo borra de la flash al recibir el ack. Si no llega, **lo reenvía cada 5 s** (también tras reiniciarse).
4. Si llega repetido (ack perdido), Node-RED no lo duplica ni lo modifica, pero vuelve a mandar el ack.

## Topics obligatorios de cada placa (`II16/<CHIPID>/...`)
Código: [nodos.cpp](etapa06-juego-web/Consola/nodos.cpp). Los del enunciado, como en la prueba 03, para **las 3 placas**. `<CHIPID>` = `esp32c3-XXXXXX` (últimos 3 bytes de la MAC).
Los mandos no tienen MQTT (solo ESP-NOW), así que **la consola publica en su nombre** (`"via"` = la consola).

| Topic | Sentido | Retenido | Contenido |
|---|---|---|---|
| `II16/<CHIPID>/conexion` | placa → | **sí** | `{"CHIPID","online":true,"tipo":"consola","version":1,"IP":...}`. **Consola:** LWT del broker `{"CHIPID","online":false,"tipo":"consola"}`. **Mandos:** `{"CHIPID","online","tipo":"cazador"/"pajaro","via"}`; `online:false` si dejan de enviar 3 s (`NODO_PERDIDO_MS`; el latido es la orientación a 50 Hz) y `true` cuando vuelven |
| `II16/<CHIPID>/datos` | placa → | no | Cada `envia` s (300 por defecto, `DATOS_PERIODO_S`) y al conectar. Consola: `CHIPID`, `Uptime`, `Wifi{SSId,IP,RSSI}`, `version`, `fase`, `heap`, `envia`. Mando: `CHIPID`, `via`, `online`, `version`, `RSSI` (ESP-NOW), `visto_hace_ms`, `paquetes`, `perdidos`, `yaw/pitch/roll`, `envia` |
| `II16/<CHIPID>/config` | → placa | | `{"envia":N}` (1..3600 s); `null` o ausente = no cambia. Se guarda en la flash de la consola |
| `II16/<CHIPID>/orden` | → mando | | `{"orden":"vibrar","patron":"triple"}` · `{"orden":"led","color":"rojo"}` |
| `II16/all/config` · `II16/all/orden` | → todas | | Lo mismo para las 3 placas a la vez (órdenes de grupo) |

Cada `config`/`orden` de placa deja un evento en `II16/juego/evento` (`config_nodo`, `orden` con `origen` `nodo`/`all`).
Si la consola se cae, Node-RED pone también a `online:false` (retenido) `II16/juego/conexion` y los mandos que publicaba ella.
En Telegram, `/placas` muestra las 3 placas (CHIPID, conexión, versión, señal, paquetes perdidos).

## ESP-NOW consola ↔ mandos ([protocolo.h](etapa06-juego-web/Consola/protocolo.h))
| Tipo | Sentido | Contenido |
|---|---|---|
| `BUSCAR_BASE` (1) / `SOY_BASE` (2) | emparejamiento | El mando busca canal por canal; la consola responde con su canal (prueba 02) |
| `ORIENTACION` (10) | mando → consola, 50 Hz | `id` (1 cazador, 2 pájaro), yaw/pitch/roll recentrados, gatillo |
| `ORDEN_MANDO` (20) | consola → mando, unicast con ACK | `canal` = acción (`1` vibrar, `2` LED, `3` FOTA), `dato` = patrón (`1` corta, `2` doble, `3` larga, `4` triple, `5` suave), color o versión del servidor |
| `VERSION_MANDO` (11) | mando → consola, cada 5 s | `canal` = id, `dato` = versión del firmware, `seq` = resultado de la última FOTA |

## Para usarlo en otro equipo
- **Otro grupo o broker:** `GRUPO` en `config.h` + `secrets.h` en la consola; en Node-RED, buscar y reemplazar `II16/` en los nodos MQTT
  (o regenerar el flujo con `P = '...'` en `nodered/fuente/generar.py`) y cambiar los dos nodos de configuración (broker y MongoDB).
- **Otra placa:** pines en `config.h`. `juego.cpp` es C++ puro: no depende de la placa.
- **Otro PC:** solo necesita un navegador en la misma WiFi (`http://<ip de la consola>/`) y, para gestionar, Node-RED con el flujo importado.
