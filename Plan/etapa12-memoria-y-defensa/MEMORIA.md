# Cazador vs. Pájaro — Memoria del proyecto

**Informática Industrial · Proyecto IoT · Grupo 16 (II16)**
*Integrantes: ⬜ (completar)* · *Fecha: ⬜*

> **Borrador.** Está escrito con lo implementado y probado hasta el 13/12/2026.
> Las marcas ⬜ son datos que faltan y se rellenan cuando terminen las pruebas de la etapa 11 (robustez G y bloque I): resultados de la integración y de la robustez, fotos y esquema, diseño final de los soportes y conclusiones de la demo.
> El manual de usuario está en [MANUAL-USUARIO.md](MANUAL-USUARIO.md) y la lista de ficheros en [FICHEROS.md](FICHEROS.md).

---

## 1. Introducción y objetivos
*Cazador vs. Pájaro* es un juego para dos personas con tres ESP32-C3:
- **El cazador** apunta moviendo la mano (IMU en el mando) y dispara con un gatillo.
- **El pájaro** pilota el objetivo inclinando su mando y tiene un turbo.

El juego se ve en el navegador de cualquier PC o móvil de la misma WiFi.

El objetivo no es solo el juego: es montar un **sistema IoT completo** con lo que pide la asignatura:
- **Nodos con sensores y actuadores:** IMU, gatillo, motor de vibración y LED RGB.
- **Comunicación entre nodos sin infraestructura:** ESP-NOW.
- **Pasarela a la nube por MQTT** con los topics obligatorios del grupo.
- **Base de datos:** MongoDB.
- **Paneles de control:** Node-RED Dashboard.
- **Bot y canal de Telegram**, con un modo de lenguaje natural mediante un LLM.
- **Actualización remota del firmware:** FOTA.
- **API REST:** Node-RED ofrece una API sobre MongoDB y consume la de la consola.
- **Firmware multitarea:** FreeRTOS (tareas, colas, mutex, temporizadores y grupos de eventos), con técnicas de robustez.

Una decisión de diseño guía todo el proyecto: **la ESP32 base es la "consola"**.
- La consola tiene el juego en su memoria: reglas, tiempo, impactos y puntos.
- Decide qué vibración hace cada mando.
- Registra todos los datos de cada partida y los envía a la base de datos al terminar.
- El PC solo **dibuja**, y Node-RED solo **configura y guarda**.
- La consola funciona aunque Node-RED no esté.
- La consola es **modular**: para otro grupo o equipo solo se cambia `config.h` y `secrets.h` (apartado 4.1).

## 2. Arquitectura del sistema

```mermaid
flowchart LR
    CAZ["CAZADOR (mando)<br/>ESP32-C3 + MPU6050<br/>gatillo · vibración · LED"]
    PAJ["PÁJARO (mando)<br/>ESP32-C3 + MPU6050<br/>turbo · vibración · LED"]
    BASE["CONSOLA (ESP32-C3)<br/>juego · servidor web + WebSocket<br/>pasarela ESP-NOW ↔ MQTT<br/>FOTA · LED de estado"]
    NAV["Navegador (PC / móvil)<br/>solo dibuja"]
    BRK["Broker MQTT<br/>topics II16/..."]
    NR["Node-RED<br/>dashboards Partida y Ranking<br/>bot y canal de Telegram"]
    DB[("MongoDB")]
    TG["Telegram"]
    OTA["Servidor FOTA<br/>(los mandos se conectan<br/>a la WiFi solo para actualizarse)"]
    CAZ <-- "ESP-NOW 50 Hz / órdenes" --> BASE
    PAJ <-- "ESP-NOW 50 Hz / órdenes" --> BASE
    BASE -- "HTTP + WebSocket 50 Hz" --> NAV
    BASE <-- "MQTT" --> BRK
    BRK <-- "MQTT" --> NR
    NR <--> DB
    NR <--> TG
    OTA -- "firmware (HTTP)" --> BASE
    OTA -.-> CAZ
    OTA -.-> PAJ
```

**Red.** Todo va en la misma WiFi de 2,4 GHz (hotspot del móvil o router propio, WPA2-Personal). eduroam no sirve para el ESP32 y la red del laboratorio no conectó (etapa 2).
- ESP-NOW usa el **canal de esa WiFi**: los mandos lo buscan solos, canal por canal.
- Si la WiFi se reconecta en otro canal, los mandos dejan de recibir confirmaciones y vuelven a buscar la consola.

**Reparto de papeles.**

| Parte | Hace | No hace |
|---|---|---|
| Consola | Reglas, impactos, puntos, tiempo, vibración, registro de la partida, página web, pasarela MQTT, topics de las 3 placas | — |
| Mandos | Medir la orientación, enviarla a 50 Hz, obedecer vibración/LED, actualizarse | No saben nada del juego |
| Navegador | Dibujar lo que manda la consola | No calcula nada |
| Node-RED | Configurar la partida, guardar en MongoDB, rankings, Telegram | No interviene en el juego |

¿Por qué el juego va en la base y no en Node-RED o en el navegador?
- La latencia mando → consola → mando (vibración) no pasa por la red ni por el PC.
- El juego sigue aunque se caiga Node-RED o la WiFi: los mandos van por ESP-NOW y el resultado se guarda en flash.
- El PC puede ser cualquiera. La prueba 09 de la etapa 2 demostró que una ESP32-C3 aguanta ESP-NOW, el servidor web y MQTT a la vez.

### Tecnologías de la asignatura y dónde se usan
| Tecnología | Dónde / cómo se usa |
|---|---|
| Arduino / ESP32-C3 | Firmware de la consola y los mandos: `Plan/etapa06-juego-web/Consola/`, `MandoConsola/` |
| FreeRTOS | Tareas, colas, mutex, **temporizadores software y `EventGroup`**: `Consola/Consola.ino`, `Consola/rtos.h/.cpp` (apartado 4.1) |
| ESP-NOW | Mandos ↔ consola: `protocolo.h`, `mandos.cpp` (apartado 4.3) |
| MQTT | Consola ↔ Node-RED, topics `II16/...`: `red.cpp`, `nodos.cpp`, `Plan/CONTRATO-MQTT.md` (apartado 4.4) |
| JSON | Configuración, estado, resultados y respuestas de la API: `registro.cpp`, nodos de Node-RED |
| Node-RED | Dashboards y lógica: `Plan/etapa07-base-de-datos/nodered/flujo_consola.json` (apartado 4.5) |
| MongoDB | Partidas, log, jugadores y configuración (apartado 4.5) |
| API REST | Node-RED ofrece `/api/partidas`, `/api/ranking`, `/api/estadisticas`, `/api/log`, consume `/api/estado` de la consola y llama a la API de Groq: `Plan/etapa13-api-rest-y-temporizadores/API-REST.md` |
| FOTA | Actualización por WiFi de las 3 placas: `fota.cpp`, `Plan/etapa09-fota/` (apartado 4.7) |
| Telegram | Bot, canal y bot con IA: pestaña «Consola II16 - Telegram» (apartado 4.6) |

## 3. Diseño hardware

### 3.1 Componentes
| Nodo | Componentes |
|---|---|
| Consola | ESP32-C3 (LED RGB integrado en GPIO8, botón BOOT en GPIO9), alimentada por USB |
| Cazador | ESP32-C3 + MPU6050 (GY-521) + módulo de vibración + microinterruptor KW11 (gatillo) + powerbank |
| Pájaro | Igual que el cazador; el pulsador es el turbo |

Se eligió el **MPU6050** (6 ejes con DMP) para los dos mandos.
- **Ventaja:** el DMP da los cuaterniones a 100 Hz sin cálculo en el ESP32.
- **Inconveniente:** al no tener magnetómetro, el yaw deriva. Se mide en la etapa 3 (apartado 6.2) y se corrige con calibración y recentrado.

### 3.2 Conexionado de los mandos (igual en los dos)
| Componente | Pin del módulo | ESP32-C3 | Notas |
|---|---|---|---|
| MPU6050 (GY-521) | VCC / GND | 3V3 / GND | Dirección I²C `0x68` (AD0 sin conectar) |
| | SDA / SCL | **GPIO6 / GPIO7** | `Wire.begin(6, 7)` a 400 kHz |
| Módulo de vibración | VCC / GND | 3V3 (o 5V) / GND | Lleva transistor y diodo: el motor nunca va directo a un GPIO |
| | IN | **GPIO5** | PWM a 20 kHz (`ledcWrite`) |
| Microinterruptor KW11 | COM / NO | GND / **GPIO4** | `INPUT_PULLUP`, antirrebote de 30 ms |
| LED RGB | — | GPIO8 | Integrado en la placa |

No se usan los GPIO2, 8 y 9 (arranque), 12-17 (flash), 18-19 (USB) ni 20-21 (serie). Esquema completo en [la guía de la etapa 3](../etapa03-punteria-con-imu/GUIA.md#conexionado-igual-en-los-dos-mandos).

⬜ *Foto de los mandos montados y esquema dibujado (etapa 10).*

### 3.3 Soportes
⬜ *Diseño de los soportes (pistola del cazador y mando del pájaro), material y `.stl` (etapa 10).*

## 4. Diseño software

### 4.1 Consola (`Plan/etapa06-juego-web/Consola/`)
Cada módulo está en su archivo y se puede cambiar por separado.

| Módulo | Función |
|---|---|
| `config.h` | **Lo único que se cambia para otro equipo:** grupo de los topics, pines, tiempos, opciones, versión |
| `protocolo.h` | Mensajes ESP-NOW (el mismo archivo en los mandos) |
| `juego.h/.cpp` | Toda la lógica del juego en **C++ puro** (sin Arduino ni WiFi): se puede llevar a otra placa o probar en un PC |
| `mandos.h/.cpp` | ESP-NOW: emparejamiento, orientación, órdenes de vibración/LED/FOTA, mando virtual (ratón/teclado) |
| `registro.h/.cpp` | Configuración JSON ↔ flash (NVS), registro de la partida, partidas pendientes de confirmar |
| `red.h/.cpp` | WiFi + MQTT (con LWT) |
| `web.h/.cpp`, `pagina.h` | Servidor web asíncrono, WebSocket `/ws`, API `/api/estado` y `/api/config`, y la página |
| `nodos.h/.cpp` | Topics obligatorios de las 3 placas (`II16/<CHIPID>/...`) |
| `fota.h/.cpp` | Actualización por WiFi de la consola y los mandos |
| `rtos.h/.cpp` | Temporizadores software y grupo de eventos de FreeRTOS (apartado «Tareas de FreeRTOS») |

#### Tareas de FreeRTOS
| Tarea | Prioridad | Periodo | Hace |
|---|---|---|---|
| `tareaMandos` | 5 | por evento (cola de 32) | Saca los paquetes ESP-NOW que deja el callback, responde al emparejamiento y guarda la orientación y versión de cada mando |
| `tareaJuego` | 4 | **50 Hz** (`vTaskDelayUntil`) | Lee las órdenes, lee los mandos, ejecuta `juego.actualizar()`, manda la vibración, envía el fotograma al navegador y pasa eventos y resultados a `loop()` |
| `loop()` (loopTask) | 1 | ~5 ms | MQTT (PubSubClient no es multitarea), reintentos de resultados, estado, botón BOOT, LED, FOTA, topics de placa |
| AsyncTCP / WiFi | (de las librerías) | — | Servidor web y pila de red |

**Comunicación entre tareas.**
- **Colas:**
  - `colaRx` (callback ESP-NOW → `tareaMandos`).
  - `colaOrdenes` (`loop` → juego: iniciar, parar, configurar).
  - `colaSalida` (juego → `loop`: eventos, cambios de mando, resultado).
- **Secciones críticas** (`portMUX`) para la "foto" del estado que lee `loop()` y para los datos de cada mando.
- Los **callbacks** de ESP-NOW solo copian y salen; el trabajo se hace en las tareas.

**Temporizadores software y grupo de eventos** (etapa 13, [TEMPORIZADORES.md](../etapa13-api-rest-y-temporizadores/TEMPORIZADORES.md)). Las acciones periódicas (publicar el estado cada 1 s jugando o 5 s en reposo, publicar los `datos` de cada placa cada `envia` segundos, reenviar los resultados sin confirmar cada 5 s, comprobar la FOTA y vigilar los mandos) ya no comparan `millis()` en `loop()`, sino que usan temporizadores `xTimerCreate` de auto-recarga cuyo periodo se cambia con `xTimerChangePeriod` (por ejemplo al empezar o parar una partida, o al llegar `envia` por MQTT).
- Los callbacks corren en la tarea de servicio de temporizadores y no pueden bloquearse: solo ponen un bit en un **`EventGroup`** (`EV_PUBLICAR_ESTADO`, `EV_DATOS_*`...).
- `loop()` espera con `xEventGroupWaitBits` y es quien hace la publicación MQTT.
- Probado en placa el 13/12 (consola v5): al iniciar una partida sale `[RTOS] Temporizador de estado: ahora cada 1 s` y al parar vuelve a 5 s.

#### Lógica del juego (`juego.cpp`)
- **Fases y mundo:**
  - Fases: esperando → cuenta atrás (3 s) → jugando → fin.
  - Mundo lógico de 900 × 520; la página lo escala.
- **Cazador:**
  - La mira sigue al yaw/pitch.
  - Disparo con cadencia mínima y cargador de 5 balas.
  - **Recarga** apuntando al suelo (pitch < −60°) durante 1 s.
- **Pájaro:**
  - Se mueve con roll/pitch.
  - **Turbo** de 1 s, con 5 s de espera.
  - Invulnerable 1,5 s tras cada impacto.
- **Puntos** (D = duración, t = segundo del impacto):

  | Quién | Puntos |
  |---|---|
  | Cada impacto (cazador) | `round(100·(D−t)/D)` |
  | Bonus por matar al pájaro | `round(300·(D−t)/D)` |
  | Pájaro, si muere | `round(10·t)` |
  | Pájaro, si sobrevive | `10·D + 100·vidas` |

- **Eventos:** se ponen en una cola de eventos (disparo, impacto, recarga, turbo, "te están apuntando", fin…). La tarea del juego los convierte en vibración, en efectos en la página y en el log MQTT.
- **Reglas completas:** [REGLAS.md](../etapa06-juego-web/REGLAS.md).

#### LED de la consola
| Color | Estado |
|---|---|
| Azul | Esperando |
| Amarillo | Cuenta atrás |
| Verde | Jugando |
| Naranja | Gana el cazador |
| Celeste | Gana el pájaro |
| Morado | Partida parada |

### 4.2 Mandos (`Plan/etapa06-juego-web/MandoConsola/`)
1. Arranca la IMU, aplica los **offsets propios de cada IMU** (tabla `OFFSETS_IMU`) y calibra el giroscopio.
2. Busca la consola **canal por canal** (BUSCAR_BASE / SOY_BASE).
3. Envía yaw/pitch/roll y el gatillo a **50 Hz** por ESP-NOW unicast, con ACK.
4. Tras 10 s de estabilización del DMP se **recentra** solo. Mantener el gatillo 2 s también recentra.
5. Obedece las órdenes de la consola:
   - **Vibración:** una tarea de FreeRTOS con cola reproduce patrones de 5 tipos y deja interrumpir un patrón con otro.
   - **LED.**
   - **FOTA.**
6. Si la consola deja de confirmar 25 envíos seguidos, vuelve a buscarla.
7. Cada 5 s le dice a la consola su versión de firmware.

### 4.3 Protocolo ESP-NOW (`protocolo.h`)
| Mensaje | Sentido | Contenido |
|---|---|---|
| `BUSCAR_BASE` (1) / `SOY_BASE` (2) | emparejamiento | El mando pregunta por broadcast en cada canal; la consola contesta con su canal |
| `ORIENTACION` (10) | mando → consola, 50 Hz | id (1 cazador, 2 pájaro), número de secuencia (para contar pérdidas), yaw/pitch/roll, gatillo |
| `VERSION_MANDO` (11) | mando → consola, cada 5 s | id, versión del firmware, resultado de la última FOTA |
| `ORDEN_MANDO` (20) | consola → mando, unicast con ACK | acción (vibrar, LED, FOTA) y parámetro |

Todos llevan un número mágico (`0x1A7E2026`) para ignorar los paquetes de otros grupos. En el laboratorio había mandos de otros grupos en el mismo canal.

### 4.4 MQTT ([contrato completo](../CONTRATO-MQTT.md))
**Topics del juego.**

| Topic | Sentido | Retenido | Contenido |
|---|---|---|---|
| `II16/juego/config` | Node-RED → consola | sí | Jugadores y opciones de la partida (la consola los guarda en flash) |
| `II16/juego/orden` | Node-RED → consola | no | iniciar, parar, reiniciar, estado, vibrar, LED, actualizar |
| `II16/juego/estado` | consola → Node-RED | sí | Fase, tiempo, marcador, mandos, versiones (1 s jugando, 5 s en reposo) |
| `II16/juego/evento` | consola → Node-RED | no | Cada cosa que pasa (para el log) |
| `II16/juego/resultado` | consola → Node-RED | no | Registro completo de la partida |
| `II16/juego/ack` | Node-RED → consola | no | Partida guardada en MongoDB |
| `II16/juego/conexion` | consola → Node-RED | sí | En línea / fuera de línea |

**Topics obligatorios de cada placa** (`II16/<CHIPID>/...`, como la prueba 03).
- Los mandos no tienen MQTT, así que la consola publica en su nombre:
  - `conexion`: retenido. La consola lleva **LWT** de verdad. Los mandos pasan a `online:false` si dejan de enviar 3 s.
  - `datos`: cada `envia` segundos, 300 por defecto.
  - `config`: `{"envia":N}`, guardado en flash.
  - `orden`: vibrar o LED.
- `II16/all/...` manda una orden a todas las placas a la vez (grupo).
- Si la consola se cae, Node-RED marca también como desconectados sus mandos.

### 4.5 Node-RED y MongoDB (`Plan/etapa07-base-de-datos/nodered/`)
El flujo `flujo_consola.json` tiene tres pestañas.

**Pestaña de la base de datos y los dashboards** (Dashboard 2.0 + `node-red-contrib-mongodb4`):
- **Colecciones:**

  | Colección | Contenido |
  |---|---|
  | `partidas` | Un documento por partida: jugadores, puntos, impactos con su segundo, disparos, precisión, vidas, ganador, configuración usada, paquetes perdidos de cada mando |
  | `log_eventos` | Todo lo que pasa, con fecha y origen |
  | `jugadores` | Se dan de alta solos al jugar |
  | `configuracion` | La última configuración enviada |

- **Dashboard «Partida»:**
  - Elegir cazador y pájaro, intercambiarlos, escenario y dificultad (presets), duración, vidas, balas, radio, sensibilidad…
  - Botones iniciar / parar.
  - La consola en directo.
- **Dashboard «Ranking»:**
  - Totales y récords.
  - Ranking general y por papel.
  - Gráfico y tabla de partidas.
  - Ficha de cada jugador.
- **Resultado sin duplicados:** se guarda con `updateOne` + `upsert` + `$setOnInsert` por `partida_id`, así que un reenvío nunca duplica ni modifica una partida guardada.

**Pestaña de Telegram** (`node-red-contrib-telegrambot`): apartado 4.6.

**Pestaña «Consola II16 - API REST»** ([API-REST.md](../etapa13-api-rest-y-temporizadores/API-REST.md)): la API REST se usa en los dos sentidos.
- **Node-RED como servidor** (`http in` / `http response`): `GET /api/partidas` (filtros por fechas y jugador, sin distinguir mayúsculas ni tildes; JSON o CSV descargable), `/api/ranking`, `/api/estadisticas` y `/api/log`. Validan los parámetros (400 en JSON) y responden 503 si MongoDB no está disponible.
- **Node-RED como cliente:** cada 10 s hace `GET /api/estado` a la consola (timeout de 3 s) y lo pinta en el dashboard `/dashboard/api-rest`; la IP no está fija, se aprende de los mensajes MQTT de la propia consola, y si no responde se muestra «sin respuesta» sin romper el flujo.
- MQTT sirve para los eventos en tiempo real y REST para las consultas bajo demanda: se complementan.

El flujo se genera con `fuente/generar.py` a partir de plantillas, así que se puede regenerar para otro grupo cambiando el prefijo.

### 4.6 Telegram
- **Bot.** Cualquiera puede consultar; controlar solo lo pueden hacer los chatId autorizados.

  | Tipo | Comandos |
  |---|---|
  | Consultar | `/estado`, `/partida`, `/ranking` (general o por papel), `/ultimas`, `/placas` |
  | Controlar (autorizados) | `/partida Cazador Pájaro [s]` (configura y empieza), `/iniciar`, `/parar`, `/vibrar`, `/led`, `/actualizar` |

- **Canal de difusión:**
  - El resultado de cada partida, con aviso de récord.
  - La consola conectada o desconectada.
  - Un mando desconectado en mitad de una partida.
  - Las placas actualizadas por FOTA.
- **Token:** va en las credenciales del nodo de Node-RED, nunca en el flujo ni en el repositorio.
- **Bot con IA** ([TELEGRAM-LLM.md](../etapa13-api-rest-y-temporizadores/TELEGRAM-LLM.md)):
  - Los mensajes que no empiezan por `/` van a un LLM (`openai/gpt-oss-120b`) a través de la **API REST de Groq** (nodo `http request`). El LLM no controla nada: solo traduce la frase a comandos del bot (o a una respuesta o consulta) en un JSON estricto.
  - Los comandos se reinyectan por el mismo camino que los escritos a mano, así que se conservan la autorización por chatId y la confirmación de la consola.
  - Para preguntas sobre datos, el LLM pide consultas a nuestra propia API REST (lista blanca de endpoints y parámetros) y una segunda llamada redacta la respuesta usando solo esos datos.
  - Memoria por chat (ventana de 5 interacciones) y `/olvidar` para borrarla.
  - La clave de Groq es una credencial cifrada del nodo (no está en el repositorio) y los fallos dan un mensaje amable y un aviso en depuración.

### 4.7 FOTA
**Cuándo se lanza:**
- `/actualizar` (o la orden MQTT `actualizar`).
- Pulsación larga del BOOT de la consola (2 s).
- Al arrancar la consola.
- Periódicamente (configurable; 0 = nunca).

**Secuencia:**
1. La consola lee en el servidor la versión de cada equipo (`<equipo>.txt`).
2. A cada mando con versión vieja le manda `ACC_FOTA` por ESP-NOW. El mando se conecta a la WiFi, descarga su `.bin` y se reinicia. Al volver se empareja otra vez y dice su versión nueva.
3. Por último se actualiza la consola. Al volver, publica que se ha actualizado (guarda la versión anterior en NVS).

**Reglas:**
- Nunca durante una partida.
- Si algo falla, cada placa sigue con su versión.
- Cada paso sale como evento por MQTT y el bot lo cuenta.
- El script `servidor/preparar_version.py` compila la versión N de las tres placas y la deja lista para el servidor.

### 4.8 Técnicas de robustez
- **Partidas que no se pierden:**
  - El resultado se guarda en la **flash** antes de enviarlo (hasta 4 pendientes).
  - Se **reenvía cada 5 s** hasta que Node-RED confirma que está en MongoDB, también tras un reinicio.
  - Node-RED **no duplica** las partidas (upsert idempotente).
- **Detección de caídas:**
  - **LWT** de la consola.
  - **Latido** de los mandos: la orientación a 50 Hz. Sin paquetes durante 600 ms el mando cuenta como desconectado en el juego; durante 3 s, en MQTT.
- **Reconexión automática:**
  - WiFi y MQTT, sin bloquear el juego (reintento cada 5 s).
  - Los mandos vuelven a buscar la consola si deja de confirmar.
  - ESP-NOW sigue el canal de la WiFi.
- **Envíos con ACK:** disparos y órdenes en **unicast con ACK**. Los botones se **acumulan** entre lecturas, así que no se pierde una pulsación corta.
- **Validación de entradas:** se revisa toda la configuración que llega (JSON con rangos, `ConfigJuego::limitar`). Los mensajes ESP-NOW se filtran por número mágico, tamaño y MAC de la consola.
- **Tareas con prioridades** y tiempo real con `vTaskDelayUntil`.
- **Callbacks cortos:** solo copian a una cola.
- **Sin memoria dinámica en el bucle del juego.** La única excepción es el JSON del resultado, que se libera en `loop()`.
- **Antirrebote** en el gatillo (30 ms) y en el BOOT (300 ms).
- **Botón BOOT seguro:** una pulsación larga no se confunde con una corta.
- **FOTA segura:**
  - Versión entera comparada antes de descargar.
  - Partición OTA doble: una descarga fallida no estropea la placa.
  - No se actualiza durante una partida.
- **Secretos fuera del repositorio:** `secrets.h` está en `.gitignore`, y el token de Telegram va en las credenciales de Node-RED.

### 4.9 Librerías y herramientas
| Librería / herramienta | Versión | Uso |
|---|---|---|
| Core Arduino-ESP32 (Espressif) | 3.3.12 | ESP-NOW, WiFi, FreeRTOS, `HTTPUpdate`, `Preferences` |
| ESP Async WebServer / Async TCP (ESP32Async) | 3.12.1 / 3.6.1 | Servidor web y WebSocket (las originales fallan con el core 3.x) |
| PubSubClient | 2.8 | MQTT |
| ArduinoJson | 7.4.3 | JSON de configuración, estado y resultados |
| MPU6050 (Electronic Cats) | 1.4.5 | IMU con DMP |
| Node-RED + @flowfuse/node-red-dashboard | 2.0 (1.31) | Dashboards |
| node-red-contrib-mongodb4 / MongoDB | — | Base de datos |
| node-red-contrib-telegrambot | 19.0.5 | Bot y canal |
| Mosquitto, Docker | — | Broker y entorno local de pruebas |
| Python (paho-mqtt, reportlab) | 3.14 | Consola simulada, generadores del flujo y de los PDF |

**Memoria de programa:**
- Consola: **93 %** (1 226 787 de 1 310 720 bytes). La FOTA va sin HTTPS; con HTTPS haría falta el reparto *Minimal SPIFFS*.
- Mando: **77 %**.

## 5. Desarrollo por etapas
El trabajo se dividió en 13 etapas ([Plan.md](../Plan.md)). Lo más importante:
1. **Organización y compras.**
2. **Validación de tecnologías (9 pruebas):** latencia y emparejamiento ESP-NOW, MQTT, FOTA, FreeRTOS, botón, LED y servidor web en la base.
3. **Puntería con IMU:** conexionado, calibración, deriva y mando completo.
4. **Firmware común y base:** hechos dentro de la consola.
5. **Topics obligatorios** de cada placa.
6. **Consola** (juego y web).
7. **MongoDB y dashboards.**
8. **Telegram.**
9. **FOTA.**
10. **Soportes.**
11. **Integración.**
12. **Memoria.**
13. **API REST, temporizadores FreeRTOS y bot con IA.**

Para avanzar sin depender del hardware se hizo una **consola simulada** en Python (`simulador_consola.py`):
- Habla exactamente el mismo contrato MQTT que la ESP32, incluidos los topics de placa, la FOTA y el LWT.
- Con ella se probaron Node-RED, MongoDB, los dashboards y Telegram de principio a fin sin placas.
- La consola tiene además un **mando virtual**: se juega con ratón y teclado desde `?virtual=1`.

## 6. Resultados

### 6.1 Validación de tecnologías (etapa 2)
**Latencia de ESP-NOW** (1000 paquetes a 100 Hz, 1 m, ESP32-C3):

| Prueba | Pérdidas | Ida media | Ida p99 |
|---|---|---|---|
| Solo ESP-NOW | 0 % | 1,8 ms | 5 ms |
| ESP-NOW + USB + PC | 2,0 % | 3,8 ms | 8,8 ms |
| Lo anterior + base conectada a la WiFi | 1,3-2,2 % | 3,7-4,1 ms | 6-16 ms |

El sistema añade unos 4 ms de media; con la pantalla y el navegador, unos 15-40 ms en total, imperceptible al jugar. Las pérdidas (~2 %) no afectan a la posición, porque llega otra a los 20 ms. Los eventos importantes van con ACK.

| Prueba | Resultado |
|---|---|
| 02 Emparejamiento | 100 %: el mando encuentra la base en el canal correcto con y sin WiFi. Ráfaga de 1000 disparos: 1000 confirmados, 0 duplicados. Se recupera solo al reconectar la base |
| 03 MQTT | Topics del enunciado (`conexion` retenido + LWT, `datos`, `config`) y reconexión automática |
| 05 FreeRTOS | 605 s sin reinicios; sensor a 100 Hz y envíos a 50 Hz estables; heap constante (sin fugas) |
| 06 Botón / 07 LED | Pulsación simple/doble/larga sin eventos duplicados; LED con cambios graduales |
| 08 Base + 2 mandos → Node-RED | ~250 paquetes por mando cada 5 s (50 Hz), ≤ 0,4 % perdidos |
| 09 Servidor web en la base | ESP-NOW + web fluida + MQTT a la vez; recuperación de mandos y de la base |

### 6.2 Puntería con IMU (etapa 3)
| Dato | Cazador | Pájaro |
|---|---|---|
| `WHO_AM_I` | `0x68` (MPU6050 auténtico) | `0x68` |
| Offsets (acel. X, Y, Z, giro X, Y, Z) | −1054, −1939, 3384, 79, 27, 34 | −1138, −5513, 2814, 8, −48, 28 (recalibrada ya soldada, 13/12) |
| Deriva del yaw en reposo | −0,32 °/min (< 0,5° por partida de 60 s) | ⬜ |
| Asentamiento del yaw tras arrancar | ±1° los primeros ~20 s (con offsets) | yaw estable, ≈1° en los primeros minutos |

Con el DMP a 100 Hz y esa deriva, el MPU6050 sobra para apuntar. El recentrado automático y el manual (gatillo 2 s) corrigen lo que quede.

### 6.3 Pruebas sin placas (consola simulada)
| Qué | Resultado |
|---|---|
| Guardar partidas | 10 partidas simuladas + 1 desde el dashboard: todas guardadas y confirmadas; puntuaciones coherentes con las reglas |
| Reenvío sin duplicados | 3 reenvíos de la misma partida → 1 documento y 3 confirmaciones |
| Telegram | Todos los comandos; `/partida` configura y juega; resultado y récords al canal |
| FOTA | `/actualizar` actualiza los dos mandos y la consola a la v2 y lo cuenta paso a paso; una segunda orden responde «al día» |
| Topics de placa | `conexion`/`datos` de las 3 placas, `all/config`, órdenes por placa, mando que se desconecta y vuelve. LWT al matar la consola: Node-RED lo refleja en menos de 2 s |

### 6.4 Integración con las placas (etapa 11)
Partidas completas con los dos mandos (12-13/12/2026, router de casa, Node-RED en Docker):
- **Paquetes perdidos por mando:** 3150 paquetes por mando y **0 perdidos**; en la sesión del 10/12 (cazador), 3064 y 2558 paquetes sin ninguna pérdida.
- **FOTA real de las 3 placas:** consola v2→v3 en ~20 s, mandos v1→v3 en ~22-25 s; por Telegram (`/actualizar`) mandos v3→v4; con el servidor parado, `0 actualizados, 3 errores` y todo sigue igual.
- **Telegram con las 3 placas:** consultas, `/vibrar`, `/led`, `/partida` con el resultado en el canal, aviso de consola desconectada y en línea, y `/actualizar`.
- **Temporizadores FreeRTOS (consola v5)** y **API REST**: probados en placa y con curl el 13/12.
- **Caídas de WiFi:** el cambio de canal del hotspot (G5) corta unos segundos; consola y mando se recuperan solos.

⬜ *Pendiente (etapa 11, bloques G e I):*
- *Latencia percibida.*
- *Desvío de la mira tras 60 s.*
- *Autonomía con el powerbank.*
- *Pruebas de robustez G3, G4, G6 y G7 (y completar G1, G2 y G5).*
- *5 partidas seguidas.*

## 7. Conclusiones
- La arquitectura de **consola** (juego en la ESP32 base) funciona y da un sistema robusto:
  - La partida no depende del PC ni de Node-RED.
  - Ninguna partida se pierde aunque se caiga la red.
- **ESP-NOW** da latencias de pocos milisegundos, de sobra para un juego en tiempo real.
- Una sola ESP32-C3 puede con ESP-NOW, el servidor web y MQTT a la vez.
- El **MPU6050** con DMP es suficiente para apuntar con la mano si se calibra cada IMU y se recentra.
- **Separar las piezas** con contratos claros (protocolo ESP-NOW, contrato MQTT) permitió desarrollar y probar cada una por su lado: Node-RED y Telegram con la consola simulada, y la lógica del juego en C++ puro.
- ⬜ *Conclusiones de la integración y de la demo.*

**Trabajo futuro:**
- FOTA con HTTPS (reparto de memoria con más espacio).
- Más escenarios y modos de juego.
- Partidas de más jugadores.
- Soporte del servidor FOTA de la universidad (pendiente de su formato).

## Anexo A. Ficheros entregados
Ver [FICHEROS.md](FICHEROS.md).

## Anexo B. Cómo reproducirlo
Ver el [manual de usuario](MANUAL-USUARIO.md) (uso) y las guías de cada etapa en [Plan.md](../Plan.md) (montaje y pruebas).
