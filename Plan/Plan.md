# Plan del proyecto por etapas

Entrega: **~20 de diciembre**. Sin estimaciones por semanas: se avanza lo antes posible.
Código en casa, pruebas en el laboratorio con sus ESP32-C3.

**Arquitectura:** ver [ARQUITECTURA.md](ARQUITECTURA.md) (decisión del 2026-11-23: el juego corre en la base; Node-RED para dashboard y BD).
**Consola ↔ Node-RED:** [CONTRATO-MQTT.md](CONTRATO-MQTT.md) (2026-12-03: firmware de la consola, etapa 6, y flujo con dashboards y MongoDB, etapa 7).

Cada etapa tiene su carpeta `etapaN/` con su código y una **GUIA.md** detallada (qué hacer y cómo probarlo).
Estado de las guías: **etapa 1** en curso · **etapa 2** completa y superada (01-09) · **etapa 3** código + guía completos, pruebas en placa pendientes · **etapas 4-13** borradores pendientes de revisar.

Leyenda: ✅ hecho · ⬜ pendiente · 🟢 se puede hacer **sin los sensores** · 🔴 necesita los sensores · 🔀 se puede repartir entre los 3

---

## Mientras llegan los sensores: qué se puede hacer

**Casi todo.** Solo necesitan las IMU (2 × MPU6050) la **etapa 3** (puntería real) y el **montaje final**.
El resto se hace con las ESP32 del laboratorio, que ya traen todo lo necesario para probar:

| Lo que habrá en el proyecto | Cómo se prueba sin comprarlo |
|---|---|
| IMU MPU6050 (cazador y pájaro) | **Mando simulado**: el ESP32 genera una orientación falsa (círculos, barridos) y la envía igual que el real. O un **mando virtual** con el ratón del PC |
| Gatillo / turbo | Botón **BOOT** de la placa (GPIO9) |
| Motor de vibración (GPIO5) | La salida GPIO5 funciona igual sin nada conectado; se ve en el monitor serie o con un LED si el laboratorio tiene |
| Estado / respuesta visual | **LED RGB** integrado de la placa |

### La clave: separar el sensor del resto del código
El firmware leerá la orientación a través de **una sola función**, por ejemplo:
```cpp
bool leerOrientacion(Orientacion &o);   // devuelve el cuaternión / ángulos actuales
```
Con dos versiones, elegidas con una constante:
- `SENSOR_SIMULADO`: genera movimiento falso (p. ej. un círculo lento para el cazador y un balanceo para el pájaro).
- `SENSOR_REAL`: lee el sensor real: **MPU6050** en los dos mandos (se programa cuando lleguen).

Así, **todo lo demás** (ESP-NOW, base, juego, Node-RED, Telegram, FOTA) se desarrolla y se prueba
ahora, y cuando llegue el sensor solo se cambia esa constante.

### Mando virtual con el ratón (para el juego)
Una página o un nodo de Node-RED que convierte el movimiento del ratón en "orientación del mando"
y la inyecta en el mismo sitio por el que llegarán los datos reales. Permite hacer y probar el juego
**en casa, sin ninguna placa**.

---

## Etapa 1 — Organización y compras 🟢
📁 Carpeta y guía: [etapa01-organizacion-y-compras/GUIA.md](etapa01-organizacion-y-compras/GUIA.md)
- ⬜ Hacer el pedido de AliExpress → ver [etapa01-organizacion-y-compras/COMPRAS.md](etapa01-organizacion-y-compras/COMPRAS.md) (lo primero: tarda en llegar)
- ✅ Repositorio GitHub privado creado
- ⬜ Invitar a los otros 2 integrantes (y al profesor si lo pide) como colaboradores
- ⬜ Cada uno: clonar el repo, Arduino IDE con core ESP32 3.x, Node-RED en Docker
- ⬜ Recoger las credenciales del grupo **II16** del Campus Virtual (MQTT y MongoDB) → van en `secrets.h`, **nunca** al repo
- ✅ Crear el **bot de Telegram** (@BotFather) y el **canal de difusión**: `@cazador_pajaro_bot` y `@cazador_pajaro_ii16` (10/12)
- ⬜ Enviar al profesor la propuesta final **por escrito** (correo) y guardar su respuesta
- ⬜ Preguntar si la universidad tiene **impresora 3D** que podamos usar (ver etapa 10)

**Hecho cuando:** pedido hecho, los 3 con el entorno funcionando y el visto bueno por escrito.

## Etapa 2 — Validación de tecnologías 🟢 🔀
📁 Carpeta y guía: [etapa02-validacion-de-tecnologias/GUIA.md](etapa02-validacion-de-tecnologias/GUIA.md)
Pruebas pequeñas e independientes, cada una en su carpeta dentro de `etapa02-validacion-de-tecnologias/`. Estado al 2026-11-23:
- ✅ **Latencia ESP-NOW** (mando → base → PC): ~4 ms de media. Ver `etapa02-validacion-de-tecnologias/01_latencia_espnow`
- ✅ **ESP-NOW unicast con ACK + canal automático** (02): el mando encuentra solo a la base y los disparos no se pierden (ráfaga 1000/1000, 100 %)
- ✅ **MQTT** con el broker `iot.ac.uma.es` (usuario II16) (03)
- ✅ **FOTA básica** (04; la completa, en la etapa 9)
- ✅ **FreeRTOS** (05), **botón BOOT** (06), **LED RGB** (07)
- ✅ **Mandos → base → PC → Node-RED → web** (08): ~100 msg/s, pérdidas ≤ 0,4 %
- ✅ **Base con ESP-NOW + web (WebSocket 50 Hz) + MQTT a la vez** (09, nueva por el cambio de arquitectura): funciona; arquitectura validada

**Hecho cuando:** cada prueba funciona sola y queda documentada.

## Etapa 3 — Prototipo de puntería con IMU 🔴 (componentes ya recibidos)
📁 Carpeta y guía: [etapa03-punteria-con-imu/GUIA.md](etapa03-punteria-con-imu/GUIA.md) · **código completo, pruebas en placa pendientes**
- ⬜ **Conexionado** de cada mando: MPU6050 (SDA 6, SCL 7), vibración (GPIO5), gatillo (GPIO4)
- ⬜ 01 Escáner I2C: cableado y `WHO_AM_I` de cada IMU
- ⬜ 02 Lectura con DMP: calibración (offsets por IMU en el código), **deriva del yaw**, efecto del motor — cazador ✅ (0,32 °/min), pájaro pendiente
- ⬜ 03 Vibración + gatillo: patrones del juego (tarea FreeRTOS) y antirrebote
- ⬜ 04 Mando real → base (prueba 09) → web: el cursor y el avión siguen a la mano; recentrado con el gatillo

**Hecho cuando:** el cursor sigue bien a la mano y la deriva es aceptable con recentrado.
⚠️ Es el **mayor riesgo técnico**: si la deriva fuera inaceptable, se replantea antes de seguir.

## Etapa 4 — Firmware común de los nodos 🟢 🔀
📁 Carpeta y guía: [etapa04-firmware-comun/GUIA.md](etapa04-firmware-comun/GUIA.md)
Un único firmware; el rol (BASE / CAZADOR / PÁJARO) se decide por configuración (MAC o memoria).
- ⬜ Estructura FreeRTOS: tareas de sensor, comunicaciones, actuadores y botón; colas entre ellas
- ⬜ Sensor detrás de `leerOrientacion()` con modo **simulado** y modo **real** (MPU6050 en los dos mandos)
- ⬜ Protocolo de mensajes ESP-NOW (posición, disparo, impacto, órdenes, latido, versión)
- ⬜ **LED RGB** con cambios graduales (±1 % cada X ms, configurable)
- ⬜ **GPIO5** = motor de vibración, con lógica normal/inversa configurable
- ⬜ **Botón**: simple / doble / largo, con antirrebote
- ⬜ Configuración por mensaje (`config`) y guardada en flash (persistente)

## Etapa 5 — Base / pasarela (y servidor del juego) 🟢 🔀
📁 Carpeta y guía: [etapa05-base-pasarela/GUIA.md](etapa05-base-pasarela/GUIA.md)
- ✅ ESP-NOW ↔ MQTT: publica en nombre de los mandos con los **topics obligatorios** (`II16/esp32c3-XXXX/conexion`, `datos`, `config`, `orden`) — `Consola/nodos.cpp`
- ✅ Latido de los mandos → `conexion` `online:false` si dejan de responder (equivalente a LWT); la consola tiene LWT de verdad
- ⬜ ~~Reenvío en tiempo real al PC por USB serie~~ → **servidor web + WebSocket 50 Hz** en la propia base (ver [ARQUITECTURA.md](ARQUITECTURA.md))
- ✅ LED RGB de la base con el estado de la partida (esperando, jugando, fin) — `ledFase()` en `Consola.ino`
- ✅ Órdenes individuales (`II16/<CHIPID>/orden`, `config`) y **de grupo** (`II16/all/...`)
- ⬜ Probarlo en las placas (con el simulador ya está probado: `--envia 5 --corte-pajaro 8`)

**Se prueba con** 3 placas del laboratorio: base + 2 mandos simulados.

## Etapa 6 — Juego (lógica y web en la base) + dashboard en Node-RED 🟢 🔀
📁 Carpeta y guía: [etapa06-juego-web/GUIA.md](etapa06-juego-web/GUIA.md) · **código completo (consola + mando), pruebas en placa pendientes**
- ✅ **Consola**: el juego entero en la ESP32 base (`Consola/`, módulos separados); la página solo dibuja (WebSocket 50 Hz)
- ✅ Detección de impacto en un solo sitio (la consola) → vibración en los mandos por ESP-NOW (`MandoConsola/`)
- ✅ Partida según [REGLAS.md](etapa06-juego-web/REGLAS.md): cargador y recarga, turbo, invulnerabilidad, puntos según el tiempo
- ✅ Registro de cada partida en la consola y envío garantizado a Node-RED (flash + reintentos + ack)
- ✅ Mando virtual con ratón y teclado (`http://<ip>/?virtual=1`)
- ⬜ Probar en placa: consola sola con `?virtual=1` y después con los dos mandos

**Se prueba con** el mando virtual (ratón) en casa y con los mandos simulados en el laboratorio.

## Etapa 7 — Base de datos (Node-RED + MongoDB) 🟢 🔀
📁 Carpeta y guía: [etapa07-base-de-datos/GUIA.md](etapa07-base-de-datos/GUIA.md) · **flujo probado en local con la consola simulada**
- ✅ **Log** de eventos con fecha y origen (disparos, impactos, recargas, turbos, mandos, órdenes, fases, conexión)
- ✅ **Partidas** completas (sin duplicados), **jugadores** y última **configuración**
- ✅ **Dashboard "Partida"**: jugadores, opciones de juego, dificultad, iniciar/parar, consola en directo
- ✅ **Dashboard "Ranking"**: general, por papel, últimas partidas con gráfico y ficha de jugador
- ⬜ Probar con la consola real y pasar a `iot.ac.uma.es` (broker y MongoDB del grupo)

**Se prueba con** la consola simulada (`nodered/simulador_consola.py`), sin placas.

## Etapa 8 — Telegram 🟢 🔀
📁 Carpeta y guía: [etapa08-telegram/GUIA.md](etapa08-telegram/GUIA.md)
- ✅ Bot: `/estado`, `/partida`, `/ranking`, `/ultimas`, `/iniciar`, `/parar`, `/vibrar`, `/led`, `/actualizar` (este responde que falta la etapa 9)
- ✅ Canal: resultados de partidas, récords, consola conectada/desconectada, mando desconectado en partida
- ✅ Bot `@cazador_pajaro_bot` y canal `@cazador_pajaro_ii16` creados y funcionando en el Node-RED online (10/12)
- ⬜ Probarlo con la consola real

**Se prueba con** la consola simulada y los inject de la pestaña de Telegram, sin token ni placas.

## Etapa 9 — FOTA completo 🟢 (código) / 🔴 (prueba)
📁 Carpeta y guía: [etapa09-fota/GUIA.md](etapa09-fota/GUIA.md)
- ✅ Consola: por MQTT/Telegram (`/actualizar`), al arrancar, pulsación larga de BOOT y periódica (configurable, 0 = no)
- ✅ Mandos: orden por ESP-NOW desde la consola → WiFi temporal → descarga → vuelta a ESP-NOW
- ✅ Versión de cada placa en `/estado`; no se actualiza durante una partida
- ✅ `servidor/preparar_version.py`: compila la versión N de las 3 placas para el servidor del PC
- ⬜ Probarlo en las placas; adaptar al servidor de la universidad (ejemplo del Campus Virtual)
- ⬜ Demo: cambiar el color del LED en la v2 y `/actualizar`

**Se prueba sin placas** con `simulador_consola.py --fota 2` (solo Node-RED/Telegram).

## Etapa 10 — Soportes de los mandos 🟢 (diseño) / 🔴 (montaje final)
📁 Carpeta y guía: [etapa10-soportes-de-los-mandos/GUIA.md](etapa10-soportes-de-los-mandos/GUIA.md)
Ver la sección [Soportes de los mandos](#soportes-de-los-mandos) más abajo.
- ⬜ Elegir opción: impresión 3D o cartón / contrachapado
- ⬜ Medir el powerbank, la placa y los módulos MPU6050 (medidas del anuncio hasta que lleguen)
- ⬜ Diseñar (Tinkercad / Fusion 360) o recortar los soportes
- ⬜ Montar y cablear; comprobar acceso al USB, al botón y que el LED se ve

## Etapa 11 — Integración y robustez 🟡 (en pruebas)
📁 Carpeta y guía: [etapa11-integracion-y-robustez/GUIA.md](etapa11-integracion-y-robustez/GUIA.md): **hoja de pruebas del día de las placas**, en orden (bloques A-I) y con tabla de resultados
- ✅ 10/12: consola real + mando del cazador + Node-RED/MongoDB con el broker de la universidad: 2 partidas guardadas, 0 paquetes perdidos ([resultados](etapa11-integracion-y-robustez/GUIA.md#resultados))
- ⬜ IMU del pájaro calibrada y partida con los dos mandos (bloques A y C)
- ⬜ Topics de placa, Telegram y FOTA con las placas (bloques E, F, H)
- ⬜ Pruebas de fallo G1-G8: mando apagado, consola reiniciada, broker caído, pendiente + reinicio, WiFi caída, IMU desconectada…
- ⬜ 5 partidas seguidas, autonomía y vídeo de la demo (bloque I)

## Etapa 12 — Memoria y defensa 🟢 (casi todo)
📁 Carpeta y guía: [etapa12-memoria-y-defensa/GUIA.md](etapa12-memoria-y-defensa/GUIA.md)
- 🟡 Memoria: [borrador completo](etapa12-memoria-y-defensa/MEMORIA.md) (introducción, HW, SW, FreeRTOS, robustez, librerías, resultados, conclusiones). Faltan los resultados con placas. PDF: `python generar_pdf.py`
- ✅ **Manual de usuario**: [MANUAL-USUARIO.md](etapa12-memoria-y-defensa/MANUAL-USUARIO.md)
- ✅ Lista de ficheros: [FICHEROS.md](etapa12-memoria-y-defensa/FICHEROS.md) (faltan los `.stl`)
- 🟡 Presentación de la defensa con el guion en las notas (en Claude; ver la [guía](etapa12-memoria-y-defensa/GUIA.md))
- ⬜ Vídeo de la demo (por si algo falla el día de la defensa) y ensayo 🔴

## Etapa 13 — API REST, temporizadores FreeRTOS y bot con IA ✅
📁 Carpeta y guía: [etapa13-api-rest-y-temporizadores/GUIA.md](etapa13-api-rest-y-temporizadores/GUIA.md)
- ✅ Temporizadores software y `EventGroup` de FreeRTOS en la consola ([TEMPORIZADORES.md](etapa13-api-rest-y-temporizadores/TEMPORIZADORES.md)), probados en placa el 13/12
- ✅ API REST en los dos sentidos: Node-RED ofrece `/api/partidas` (JSON/CSV), `/api/ranking`, `/api/estadisticas`, `/api/log` y consume `/api/estado` de la consola ([API-REST.md](etapa13-api-rest-y-temporizadores/API-REST.md))
- ✅ Bot de Telegram con lenguaje natural (LLM de Groq por API REST, memoria, `/olvidar`) ([TELEGRAM-LLM.md](etapa13-api-rest-y-temporizadores/TELEGRAM-LLM.md))

---

## Soportes de los mandos

### Opción A — Impresión 3D
**Cazador: forma de pistola**
- **Mango:** hueco a medida del powerbank (se mete por abajo; tapa o ajuste a presión).
  El cable USB sube por dentro hasta la placa.
- **Cuerpo / "cañón":** la placa ESP32-C3 y el MPU6050.
  - El MPU6050 **bien fijo** (tornillos o encaje) y **alineado con el cañón**: su orientación es la de la pistola.
  - Lo más lejos posible del motor de vibración, para que la vibración no ensucie la lectura.
- **Gatillo:** el pulsador donde va el dedo índice.
- **Motor de vibración:** en el mango o en la parte trasera, para notar el retroceso en la mano.
- **Aberturas:** USB de la placa (para programar sin desmontar), botón BOOT y ventana para ver el LED RGB.
- Que se vea claramente como **un juguete** (colores llamativos, forma simplificada).

**Pájaro: otra forma**
- Opción "avión": pieza plana con forma de **ala delta** que se sujeta en la palma con una correa
  o un velcro; el powerbank va debajo, como "fuselaje".
- Opción "mando": pieza tipo **volante / mando horizontal** que se coge con las dos manos y se
  inclina; el powerbank en el centro.
- El MPU6050 en el centro y **plano**: su inclinación es la del avión.
- El botón de turbo bajo el pulgar.

**Notas:** preguntad si la universidad tiene impresora 3D. Primero imprimid una versión rápida y
de baja calidad para comprobar medidas. Guardad los `.stl` en `etapa10-soportes-de-los-mandos/`.

### Opción B — Rápida: base sobre el powerbank (sin impresora)
- Un trozo de **cartón duro, contrachapado fino o metacrilato** del tamaño del powerbank.
- Se pega **encima del powerbank** con cinta de doble cara o bridas.
- Encima, la placa y la IMU (MPU6050) fijos con cinta de doble cara o bridas, y el motor de vibración.
- Para el cazador, el pulsador en el lateral, donde caiga el dedo.
- Para la demo funciona igual de bien; la opción A es solo más vistosa.

**Mismas reglas en las dos opciones:** IMU rígida y bien orientada, motor separado de la IMU,
USB y botón accesibles, LED visible, y cables sujetos para que no se suelten al mover la mano.

---

## Riesgos y decisiones pendientes
- **Puntería con IMU (deriva)** → se valida en la etapa 3 en cuanto lleguen los sensores.
- **Vibración vs. IMU**: el motor puede meter ruido en la lectura → separarlos en el soporte y comprobarlo.
- **Deriva del yaw del cazador** (MPU6050, sin magnetómetro): ~1-2° por partida de 30-60 s → calibración al arrancar y recentrado.
- **Node-RED en Docker en los 3 PCs**: si los 3 están conectados a la vez al mismo broker y a la
  misma base de datos, se duplicarán registros y mensajes de Telegram. Solo una instancia debe
  ser la "oficial"; para desarrollar, usad topics/colecciones de prueba propios o un bot distinto.
- **Botón BOOT**: el enunciado le asigna funciones fijas; si se usa como gatillo, pedir permiso o usar un pulsador aparte.
- **WiFi**: `infind` no conectó; eduroam no vale. **Decidido:** hotspot del móvil o router propio (2,4 GHz, WPA2); la base, el PC y el navegador en esa red (opción A de [ARQUITECTURA.md](ARQUITECTURA.md)).
- ~~**Base sobrecargada** (ESP-NOW + web + MQTT a la vez)~~ → descartado: la prueba 09 funcionó. Plan B si hiciera falta: juego en Node-RED por USB (la 08).
- **Impresora 3D**: si no hay, opción B (cartón/contrachapado sobre el powerbank).
