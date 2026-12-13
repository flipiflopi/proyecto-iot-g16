# Plan del proyecto por etapas

Entrega: **~20 de diciembre**. Sin estimaciones por semanas: se avanza lo antes posible.
Código en casa, pruebas en el laboratorio con sus ESP32-C3.

**Arquitectura:** ver [ARQUITECTURA.md](ARQUITECTURA.md) (decisión del 2026-11-23: el juego corre en la base; Node-RED para dashboard y BD).
**Consola ↔ Node-RED:** [CONTRATO-MQTT.md](CONTRATO-MQTT.md) (2026-12-03: firmware de la consola, etapa 6, y flujo con dashboards y MongoDB, etapa 7).

Cada etapa tiene su carpeta `etapaN/` con su código y una **GUIA.md** detallada (qué hacer y cómo probarlo).
**Estado a 13/12/2026:** etapas 1-9 y 13 hechas y probadas con las placas reales · etapa 11 en pruebas (faltan la robustez G y el bloque I) · etapa 10 con el diseño hecho (faltan imprimir y montar) · etapa 12 con la documentación en borrador.
**Lo que falta para la entrega está en una lista única:** [README → Pendiente para la entrega (20/12)](../README.md#pendiente-para-la-entrega-2012).

Leyenda: ✅ hecho · 🟡 en curso · ⬜ pendiente · ➖ no aplica · 🔀 se podía repartir entre los 3
(Los iconos 🟢/🔴 de las primeras versiones, «sin sensores» / «con sensores», ya no hacen falta: los sensores llegaron y todo se ha probado con las placas reales.)

---

## Mientras llegan los sensores: qué se puede hacer (histórico)

> **Resuelto:** los sensores llegaron y desde el 10-13/12 todo se ha probado con las placas reales. Esta sección se conserva como historia de cómo se desarrolló sin ellos (mando simulado y mando virtual).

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

## Etapa 1 — Organización y compras ✅
📁 Carpeta y guía: [etapa01-organizacion-y-compras/GUIA.md](etapa01-organizacion-y-compras/GUIA.md)
- ✅ Hacer el pedido de AliExpress (los componentes ya llegaron) → ver [etapa01-organizacion-y-compras/COMPRAS.md](etapa01-organizacion-y-compras/COMPRAS.md) (lo primero: tarda en llegar)
- ✅ Repositorio GitHub privado creado
- ✅ Invitar a los otros 2 integrantes (y al profesor si lo pide) como colaboradores
- ✅ Cada uno: clonar el repo, Arduino IDE con core ESP32 3.x, Node-RED en Docker
- ✅ Recoger las credenciales del grupo **II16** del Campus Virtual (MQTT y MongoDB) → van en `secrets.h`, **nunca** al repo
- ✅ Crear el **bot de Telegram** (@BotFather) y el **canal de difusión**: `@cazador_pajaro_bot` y `@cazador_pajaro_ii16` (10/12)
- ✅ **Visto bueno de los profesores (13/12):** el enunciado de SCADA es solo un ejemplo y basta con usar las tecnologías de la asignatura (Node-RED, JSON, MQTT, MongoDB, Arduino/ESP32-C3, FreeRTOS, API REST, FOTA, ESP-NOW y Telegram)
- ⬜ Preguntar si la universidad tiene **impresora 3D** que podamos usar (ver etapa 10: sigue pendiente imprimir)

**Hecho cuando:** pedido hecho, los 3 con el entorno funcionando y el visto bueno de los profesores (13/12).

## Etapa 2 — Validación de tecnologías ✅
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

## Etapa 3 — Prototipo de puntería con IMU ✅
📁 Carpeta y guía: [etapa03-punteria-con-imu/GUIA.md](etapa03-punteria-con-imu/GUIA.md) · **código completo y probado en placa (cazador y pájaro, 12/12)**
- ✅ **Conexionado** de cada mando: MPU6050 (SDA 6, SCL 7), vibración (GPIO5), gatillo (GPIO4)
- ✅ 01 Escáner I2C: `WHO_AM_I = 0x68` en las dos IMU (el cazador da `0x00` a ratos: ver [Pendiente](../README.md#pendiente-para-la-entrega-2012))
- ✅ 02 Lectura con DMP: calibración (offsets por IMU en el código), **deriva del yaw**, efecto del motor — cazador 0,32 °/min; pájaro recalibrada ya soldada el 13/12 (PR #17), yaw estable (≈1° los primeros minutos; la deriva larga del pájaro no se ha medido)
- ✅ 03 Vibración + gatillo: patrones del juego (tarea FreeRTOS) y antirrebote; vibraciones nuevas más largas probadas el 12/12
- ✅ 04 Mando real → base → web: el cursor y el avión siguen a la mano; recentrado con el gatillo (pájaro: turbo mantenido 2 s)

**Hecho cuando:** el cursor sigue bien a la mano y la deriva es aceptable con recentrado.
✅ Era el **mayor riesgo técnico** y está superado: la deriva es aceptable con el recentrado.

## Etapa 4 — Firmware común de los nodos ✅
📁 Carpeta y guía: [etapa04-firmware-comun/GUIA.md](etapa04-firmware-comun/GUIA.md)
Hecho dentro de la consola y del mando (`Consola/` y `MandoConsola/`): el rol de cada mando se elige con `ID_MANDO`.
- ✅ Estructura FreeRTOS: tareas de sensor, comunicaciones, actuadores y botón; colas entre ellas
- ✅ Sensor con modo **simulado** (`SENSOR_SIMULADO`) y modo **real** (MPU6050 en los dos mandos)
- ✅ Protocolo de mensajes ESP-NOW (posición, disparo, impacto, órdenes, latido, versión)
- ➖ **LED RGB** con cambios graduales (±1 % cada X ms, configurable): *no aplica (ejemplo SCADA)*
- ➖ **GPIO5** con lógica normal/inversa configurable: *no aplica (ejemplo SCADA)*; GPIO5 se usa como motor de vibración
- ➖ **Botón doble** y topics `led`/`switch`: *no aplica (ejemplo SCADA)*; el botón BOOT sí se usa (pulsación larga = FOTA o iniciar partida)
- ✅ Configuración por mensaje (`config`) y guardada en flash (persistente)

*No aplica: el enunciado de SCADA es solo un ejemplo y los profesores confirmaron el 13/12 que basta con usar las tecnologías de la asignatura.*

## Etapa 5 — Base / pasarela (y servidor del juego) ✅
📁 Carpeta y guía: [etapa05-base-pasarela/GUIA.md](etapa05-base-pasarela/GUIA.md)
- ✅ ESP-NOW ↔ MQTT: publica en nombre de los mandos con los **topics obligatorios** (`II16/esp32c3-XXXX/conexion`, `datos`, `config`, `orden`) — `Consola/nodos.cpp`
- ✅ Latido de los mandos → `conexion` `online:false` si dejan de responder (equivalente a LWT); la consola tiene LWT de verdad
- ⬜ ~~Reenvío en tiempo real al PC por USB serie~~ → **servidor web + WebSocket 50 Hz** en la propia base (ver [ARQUITECTURA.md](ARQUITECTURA.md))
- ✅ LED RGB de la base con el estado de la partida (esperando, jugando, fin) — `ledFase()` en `Consola.ino`
- ✅ Órdenes individuales (`II16/<CHIPID>/orden`, `config`) y **de grupo** (`II16/all/...`)
- ✅ Probado en las placas (12/12: `conexion` y `datos` de las 3 placas y online/offline); antes, con el simulador (`--envia 5 --corte-pajaro 8`)

**Se probó con** las 3 placas reales.

## Etapa 6 — Juego (lógica y web en la base) + dashboard en Node-RED ✅
📁 Carpeta y guía: [etapa06-juego-web/GUIA.md](etapa06-juego-web/GUIA.md) · **código completo (consola + mando) y probado con los dos mandos (12/12)**
- ✅ **Consola**: el juego entero en la ESP32 base (`Consola/`, módulos separados); la página solo dibuja (WebSocket 50 Hz)
- ✅ Detección de impacto en un solo sitio (la consola) → vibración en los mandos por ESP-NOW (`MandoConsola/`)
- ✅ Partida según [REGLAS.md](etapa06-juego-web/REGLAS.md): cargador y recarga, turbo, invulnerabilidad, puntos según el tiempo
- ✅ Registro de cada partida en la consola y envío garantizado a Node-RED (flash + reintentos + ack)
- ✅ Mando virtual con ratón y teclado (`http://<ip>/?virtual=1`)
- ✅ Probado en placa: consola sola con `?virtual=1` y con los dos mandos (partidas completas, 0 paquetes perdidos, vibraciones, 12/12)

**Se probó con** el mando virtual (ratón) y con los dos mandos reales.

## Etapa 7 — Base de datos (Node-RED + MongoDB) ✅
📁 Carpeta y guía: [etapa07-base-de-datos/GUIA.md](etapa07-base-de-datos/GUIA.md) · **flujo probado con la consola real** (partidas guardadas el 10/12 y el 12/12)
- ✅ **Log** de eventos con fecha y origen (disparos, impactos, recargas, turbos, mandos, órdenes, fases, conexión)
- ✅ **Partidas** completas (sin duplicados), **jugadores** y última **configuración**
- ✅ **Dashboard "Partida"**: jugadores, opciones de juego, dificultad, iniciar/parar, consola en directo
- ✅ **Dashboard "Ranking"**: general, por papel, últimas partidas con gráfico y ficha de jugador
- ✅ Probado con la consola real (10/12 y 12/12) y con el broker `iot.ac.uma.es`; el MongoDB es el del Docker del PC servidor (base `II16_pruebas`)
- ✅ Opcional: [Node-RED + MongoDB local de pruebas](etapa07-base-de-datos/nodered/local/README.md) (otro Docker en el puerto 1881)

Se probó antes con la consola simulada (`nodered/simulador_consola.py`), sin placas.

## Etapa 8 — Telegram ✅
📁 Carpeta y guía: [etapa08-telegram/GUIA.md](etapa08-telegram/GUIA.md)
- ✅ Bot: `/estado`, `/partida`, `/ranking`, `/ultimas`, `/iniciar`, `/parar`, `/vibrar`, `/led`, `/actualizar` (lanza la FOTA de la etapa 9)
- ✅ Canal: resultados de partidas, récords, consola conectada/desconectada, mando desconectado en partida
- ✅ Bot `@cazador_pajaro_bot` y canal `@cazador_pajaro_ii16` creados y funcionando en el Node-RED online (10/12)
- ✅ Probado con las 3 placas (13/12): consultas, `/vibrar`, `/led`, `/partida` con el resultado en el canal, avisos de consola desconectada/en línea y `/actualizar`. El bot tiene que ser **administrador** del canal

Se probó antes con la consola simulada y los inject de la pestaña de Telegram, sin token ni placas.

## Etapa 9 — FOTA completo ✅
📁 Carpeta y guía: [etapa09-fota/GUIA.md](etapa09-fota/GUIA.md)
- ✅ Consola: por MQTT/Telegram (`/actualizar`), al arrancar, pulsación larga de BOOT y periódica (configurable, 0 = no)
- ✅ Mandos: orden por ESP-NOW desde la consola → WiFi temporal → descarga → vuelta a ESP-NOW
- ✅ Versión de cada placa en `/estado`; no se actualiza durante una partida
- ✅ `servidor/preparar_version.py`: compila la versión N de las 3 placas para el servidor del PC
- ✅ Probado en las 3 placas (12/12): consola v2→v3 (~20 s) y mandos v1→v3 (~22-25 s); por Telegram (`/actualizar`) mandos v3→v4; con el servidor parado: `0 actualizados, 3 errores` y todo sigue igual. Los mandos reintentan 3 veces leer la versión (en el código)
- ⬜ Opcional: adaptar al servidor de la universidad (ejemplo del Campus Virtual); hoy se usa el servidor del PC
- ⬜ Demo el día de la defensa: preparar una versión nueva (`preparar_version.py 6`) y `/actualizar` (ver [Pendiente](../README.md#pendiente-para-la-entrega-2012))

Se probó antes sin placas con `simulador_consola.py --fota 2` (solo Node-RED/Telegram).

## Etapa 10 — Soportes de los mandos 🟡 (diseño hecho, falta imprimir y montar)
📁 Carpeta y guía: [etapa10-soportes-de-los-mandos/GUIA.md](etapa10-soportes-de-los-mandos/GUIA.md)
Ver la sección [Soportes de los mandos](#soportes-de-los-mandos) más abajo.
- ✅ Elegir opción: **impresión 3D**, un único mando en U («pinza») para los dos jugadores (13/12)
- ⬜ Medir la placa y los módulos MPU6050 (parámetros a comprobar en el README del mando)
- ✅ Diseñar los soportes: CadQuery + STL en [`mando/`](etapa10-soportes-de-los-mandos/mando/README.md)
- ⬜ Imprimir, montar y cablear; comprobar acceso al USB, al botón y que el LED se ve
- ✅ `.stl` en `mando/stl/` y en [FICHEROS.md](etapa12-memoria-y-defensa/FICHEROS.md)

## Etapa 11 — Integración y robustez 🟡 (en pruebas; faltan G e I)
📁 Carpeta y guía: [etapa11-integracion-y-robustez/GUIA.md](etapa11-integracion-y-robustez/GUIA.md): **hoja de pruebas del día de las placas**, en orden (bloques A-I) y con tabla de resultados
- ✅ 10/12: consola real + mando del cazador + Node-RED/MongoDB con el broker de la universidad: 2 partidas guardadas, 0 paquetes perdidos ([resultados](etapa11-integracion-y-robustez/GUIA.md#resultados))
- ✅ 12-13/12, las 3 placas en casa: IMU del pájaro recalibrada ya soldada (13/12, PR #17) y partidas completas con los dos mandos, vibraciones nuevas y **0 paquetes perdidos** (bloques A y C)
- ✅ Topics de placa, **Telegram** (bot + canal con las 3 placas) y **FOTA** de las 3 placas (bloques E, F y H)
- 🟡 Pruebas de fallo **G1-G9**: **G3, G4, G6, G8 y G9 sin hacer; G1, G2 y G5 parciales; G7 (varias pantallas) ✅**. G3 y G9 prueban además los temporizadores FreeRTOS de la consola v5
- ⬜ Bloque I: 5 partidas seguidas, autonomía con powerbank y vídeo de la demo

## Etapa 12 — Memoria y defensa 🟡 (borrador)
📁 Carpeta y guía: [etapa12-memoria-y-defensa/GUIA.md](etapa12-memoria-y-defensa/GUIA.md)
- 🟡 Memoria: [borrador completo](etapa12-memoria-y-defensa/MEMORIA.md) (introducción, HW, SW, FreeRTOS, robustez, librerías, resultados, conclusiones). Faltan: integrantes y fecha, foto y esquema del conexionado, soportes, datos del pájaro, resultados de integración y robustez, y conclusiones de la demo
- ⬜ Generar el PDF: `python generar_pdf.py`
- ✅ **Manual de usuario**: [MANUAL-USUARIO.md](etapa12-memoria-y-defensa/MANUAL-USUARIO.md)
- ✅ Lista de ficheros: [FICHEROS.md](etapa12-memoria-y-defensa/FICHEROS.md)
- 🟡 Presentación de la defensa con el guion en las notas (en Claude; ver la [guía](etapa12-memoria-y-defensa/GUIA.md)); faltan los datos de las pruebas, repartir ponentes y ensayar
- ⬜ Vídeo de respaldo de la demo (por si algo falla el día de la defensa)
- ⬜ Preparar el día de la defensa: qué Node-RED se usa, clave de Groq, red WiFi y servidor FOTA

## Etapa 13 — API REST, temporizadores FreeRTOS y bot con IA ✅
📁 Carpeta y guía: [etapa13-api-rest-y-temporizadores/GUIA.md](etapa13-api-rest-y-temporizadores/GUIA.md)
- ✅ Temporizadores software y `EventGroup` de FreeRTOS en la consola ([TEMPORIZADORES.md](etapa13-api-rest-y-temporizadores/TEMPORIZADORES.md)), probados en placa el 13/12
- ✅ API REST en los dos sentidos: Node-RED ofrece `/api/partidas` (JSON/CSV), `/api/ranking`, `/api/estadisticas`, `/api/log` y consume `/api/estado` de la consola ([API-REST.md](etapa13-api-rest-y-temporizadores/API-REST.md))
- ✅ Bot de Telegram con lenguaje natural (LLM de Groq por API REST, memoria, `/olvidar`) ([TELEGRAM-LLM.md](etapa13-api-rest-y-temporizadores/TELEGRAM-LLM.md)), probado por el usuario desde el móvil el 13/12
- ✅ Arreglos del bot: límite gratuito de Groq de 8000 tokens/min con reintentos (PR #19) y datos exactos con frases ya calculadas por Node-RED (PR #20 y #22)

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

## Riesgos y decisiones (estado a 13/12/2026)
Los marcados con ✅ están resueltos; los ⬜ se recogen en la [lista de pendientes](../README.md#pendiente-para-la-entrega-2012).
- ✅ **Puntería con IMU (deriva)** → validada en la etapa 3 con las dos IMU reales; basta con el recentrado.
- 🟡 **Vibración vs. IMU**: el motor puede meter ruido en la lectura → separarlos en el soporte (etapa 10, pendiente de imprimir) y comprobarlo. **Pájaro:** se colgó una vez con la vibración encendida (13/12); vigilar y, si se repite, alimentar el módulo a 5V.
- ⬜ **Cazador:** el `WHO_AM_I` da `0x00` a ratos (se recupera solo); revisar las soldaduras de SDA/SCL.
- ✅ **Deriva del yaw del cazador** (MPU6050, sin magnetómetro): ~1-2° por partida de 30-60 s → calibración al arrancar y recentrado.
- ⬜ **Node-RED en Docker en los 3 PCs** (decisión para la defensa): si los 3 están conectados a la vez al mismo broker y a la
  misma base de datos, se duplicarán registros y mensajes de Telegram. Solo una instancia debe
  ser la "oficial" y **solo una debe tener el token del bot** (13/12: respuestas dobles por dos Node-RED con el mismo token). Hoy el de Iván es el Docker del puerto 1880 (`iot-docker-nodered-1`); el de [`nodered/local/`](etapa07-base-de-datos/nodered/local/README.md) es otro, en el 1881, para pruebas.
- ✅ **Botón BOOT**: el gatillo es un pulsador aparte (GPIO4); BOOT solo se usa para iniciar la partida y la FOTA.
- ✅ **WiFi**: `infind` no conectó en la etapa 2 (sí el 10/12, con la clave buena); eduroam no vale. **Decidido:** hotspot del móvil o router propio (2,4 GHz, WPA2); la base, el PC y el navegador en esa red (opción A de [ARQUITECTURA.md](ARQUITECTURA.md)).
- ~~**Base sobrecargada** (ESP-NOW + web + MQTT a la vez)~~ → descartado: la prueba 09 funcionó. Plan B si hiciera falta: juego en Node-RED por USB (la 08).
- ⬜ **Impresora 3D**: si no hay, opción B (cartón/contrachapado sobre el powerbank). Sigue pendiente imprimir y montar (etapa 10).
- ✅ **Requisitos del enunciado (SCADA):** los profesores dijeron el 13/12 que es solo un ejemplo; basta con usar las tecnologías de la asignatura.
