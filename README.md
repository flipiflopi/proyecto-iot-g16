# Proyecto IoT — Grupo 16 (Informática Industrial)

Juego IoT "**Cazador vs. Pájaro**" con 3 ESP32-C3: el cazador apunta moviendo la mano y dispara; el pájaro vuela inclinando su mando.
El juego se ve en el navegador de cualquier PC o móvil de la misma WiFi.

| Nodo | Función |
|---|---|
| **Consola (base / pasarela)** | **Ejecuta el juego** (reglas, impactos, puntos, vibración), **sirve la página web** (WebSocket 25 Hz), hace de pasarela ESP-NOW ↔ MQTT, publica los topics de las 3 placas, guarda las partidas en flash hasta que llegan a MongoDB y actualiza las placas por FOTA; LED RGB con el estado de la partida |
| **Cazador** | Apunta con la mano (IMU MPU6050 con DMP) y dispara con un microinterruptor; vibración |
| **Pájaro** | Pilota el objetivo inclinando la mano (IMU MPU6050) y tiene un turbo; vibración |

```
 [Cazador] --ESP-NOW 50 Hz-->                     --WiFi (WebSocket)--> navegador: juego (servido por la consola)
                              [CONSOLA: juego + web]
 [Pájaro]  --ESP-NOW 50 Hz-->                     --WiFi/MQTT--> broker (Mosquitto local o iot.ac.uma.es)
            <--ESP-NOW-- (vibración, LED, FOTA)                     |
                                      Node-RED (PC): dashboards Partida y Ranking, MongoDB, bot y canal de Telegram
```
Todo en la misma WiFi de 2,4 GHz (hotspot del móvil o router propio). Detalle y motivos: [Plan/ARQUITECTURA.md](Plan/ARQUITECTURA.md).

## Estado (13/12/2026)
Todo el software está hecho. El 12/12 se probó en casa con **las 3 placas reales**: partidas completas con cazador y pájaro (0 paquetes perdidos), vibraciones, guardado en MongoDB y **FOTA de las 3 placas por WiFi**.
El 13/12, **Telegram con las placas** (también `/actualizar`), los **temporizadores FreeRTOS**, la **API REST** de Node-RED y el **bot con IA** (lenguaje natural). Los profesores dijeron el 13/12 que el enunciado de SCADA es solo un ejemplo y que basta con usar las tecnologías de la asignatura (Node-RED, JSON, MQTT, MongoDB, Arduino/ESP32-C3, FreeRTOS, API REST, FOTA, ESP-NOW y Telegram): las funciones del ejemplo (LED gradual, GPIO5 con lógica inversa, botón doble, topics `led`/`switch`) **no aplican**.
Falta: las pruebas de robustez, los soportes, la memoria y la defensa: [lista de pendientes](#pendiente-para-la-entrega-2012) y [hoja de pruebas de la etapa 11](Plan/etapa11-integracion-y-robustez/GUIA.md).

| Etapa | Estado |
|---|---|
| 1 · [Organización y compras](Plan/etapa01-organizacion-y-compras/GUIA.md) ([compras](Plan/etapa01-organizacion-y-compras/COMPRAS.md)) | ✅ pedido recibido · ✅ visto bueno de los profesores (13/12: el enunciado es un ejemplo; basta con las tecnologías de la asignatura) · ⬜ preguntar por la impresora 3D |
| 2 · [Validación de tecnologías](Plan/etapa02-validacion-de-tecnologias/GUIA.md) | ✅ 9 pruebas superadas (latencia ESP-NOW ~2-4 ms) |
| 3 · [Puntería con IMU](Plan/etapa03-punteria-con-imu/GUIA.md) | ✅ código · ✅ probado en placa (cazador y pájaro, 12/12) |
| 4 · [Firmware común](Plan/etapa04-firmware-comun/GUIA.md) | ✅ hecho dentro de la consola y el mando · ➖ LED gradual, GPIO5 inverso, botón doble y topics `led`/`switch`: no aplica (ejemplo SCADA) |
| 5 · [Topics de cada placa](Plan/etapa05-base-pasarela/GUIA.md) | ✅ código · ✅ probado en placa (estado y online/offline de las 3 placas, 12/12) |
| 6 · [Juego y web en la consola](Plan/etapa06-juego-web/GUIA.md) ([reglas](Plan/etapa06-juego-web/REGLAS.md)) | ✅ código · ✅ probado con los dos mandos (partidas completas y vibraciones, 12/12) |
| 7 · [MongoDB y dashboards](Plan/etapa07-base-de-datos/GUIA.md) | ✅ código · ✅ probado con la consola real (partidas guardadas el 10/12 y el 12/12) · [Node-RED local de pruebas](Plan/etapa07-base-de-datos/nodered/local/README.md) (puerto 1881) |
| 8 · [Telegram](Plan/etapa08-telegram/GUIA.md) | ✅ bot [`@cazador_pajaro_bot`](https://t.me/cazador_pajaro_bot) y canal [`@cazador_pajaro_ii16`](https://t.me/cazador_pajaro_ii16) · ✅ probado con las 3 placas (13/12) |
| 9 · [FOTA](Plan/etapa09-fota/GUIA.md) | ✅ código · ✅ probado con las 3 placas (consola v2→v3 y mandos v1→v3; por Telegram `/actualizar`; error controlado sin servidor; 12-13/12) · ⬜ demo de la defensa |
| 10 · [Soportes de los mandos](Plan/etapa10-soportes-de-los-mandos/GUIA.md) | 🟡 ✅ diseño 3D definitivo (mando en U, CadQuery + STL) · ⬜ imprimir y montar |
| 11 · [Integración y robustez](Plan/etapa11-integracion-y-robustez/GUIA.md) | 🟡 10/12: consola + cazador + Node-RED/MongoDB · 12-13/12: las 3 placas, IMU del pájaro soldada, vibraciones, FOTA y Telegram · ⬜ robustez G1-G9 (G3, G4, G6, G8, G9 sin hacer; G1, G2, G5 parciales; G7 ✅) y bloque I (demo) |
| 12 · [Memoria y defensa](Plan/etapa12-memoria-y-defensa/GUIA.md) | 🟡 [memoria](Plan/etapa12-memoria-y-defensa/MEMORIA.md) y presentación en borrador, ✅ [manual](Plan/etapa12-memoria-y-defensa/MANUAL-USUARIO.md) · ⬜ datos que faltan, PDF, ensayo y vídeo de respaldo |
| 13 · [API REST, temporizadores y bot con IA](Plan/etapa13-api-rest-y-temporizadores/GUIA.md) | ✅ temporizadores FreeRTOS (consola v5) probados en placa · ✅ API REST en los dos sentidos probada · ✅ bot de Telegram con IA (Groq) probado desde el móvil; arreglos: límite de 8000 tokens/min (PR #19) y datos exactos (PR #20, #22) |

## Pendiente para la entrega (20/12)
Lista única de lo que falta (a 13/12/2026). Lo demás está hecho y probado.

**Pruebas de robustez G1-G9** ([etapa 11, bloque G](Plan/etapa11-integracion-y-robustez/GUIA.md#g--pruebas-de-fallo-robustez))
- [ ] **G3** (broker o Node-RED caído), **G4** (resultado pendiente + reinicio), **G6** (IMU desconectada al arrancar), **G8** (mandos de otros grupos, si coinciden en el laboratorio) y **G9** (cambio de `envia` por MQTT): sin hacer. G7 (varias pantallas) ✅. G3 y G9 prueban además los temporizadores FreeRTOS.
- [ ] **G1** (mando apagado), **G2** (consola reiniciada) y **G5** (WiFi caída): parciales; completarlas durante una partida.

**Bloque I** ([etapa 11](Plan/etapa11-integracion-y-robustez/GUIA.md#i--varias-partidas-seguidas-autonomía-y-vídeo))
- [ ] 5 partidas seguidas sin reiniciar nada.
- [ ] Autonomía con el powerbank.
- [ ] Vídeo de la demo.

**Hardware**
- [ ] **Cazador:** el `WHO_AM_I` da `0x00` a ratos (se recupera solo); revisar las soldaduras de SDA/SCL ([etapa 3](Plan/etapa03-punteria-con-imu/GUIA.md)).
- [ ] **Pájaro:** se quedó colgado una vez con la vibración encendida; vigilar y, si se repite, alimentar el módulo de vibración a 5V ([etapa 11, problema 15](Plan/etapa11-integracion-y-robustez/GUIA.md#resultados)).

**Soportes** ([etapa 10](Plan/etapa10-soportes-de-los-mandos/GUIA.md))
- [ ] Imprimir y montar los soportes.

**Memoria y defensa** ([etapa 12](Plan/etapa12-memoria-y-defensa/GUIA.md))
- [ ] En la [memoria](Plan/etapa12-memoria-y-defensa/MEMORIA.md): integrantes y fecha, foto y esquema del conexionado, soportes, datos del pájaro, resultados de integración y robustez, y conclusiones de la demo.
- [ ] Generar el PDF (`python Plan/etapa12-memoria-y-defensa/generar_pdf.py`).
- [ ] Presentación y ensayo (repartir ponentes).
- [ ] Vídeo de respaldo de la demo.

**Día de la defensa** ([etapa 12](Plan/etapa12-memoria-y-defensa/GUIA.md#preparar-el-día-de-la-defensa), [etapa 13](Plan/etapa13-api-rest-y-temporizadores/GUIA.md#pendiente))
- [ ] Decidir qué Node-RED se usa (el Docker de Iván o el online de David) y que **solo uno** tenga el token del bot de Telegram.
- [ ] Poner la clave de Groq en ese Node-RED; en la demo del bot, preguntas de datos sencillas (la IA puede fallar en cálculos complejos).
- [ ] La red WiFi de la sala en las 3 placas y en el PC.
- [ ] Servidor FOTA con una versión nueva (`python Plan/etapa09-fota/servidor/preparar_version.py 6`) si se hace la demo de FOTA.

No aplica (ejemplo SCADA, confirmado por los profesores el 13/12): LED gradual ±1 %, GPIO5 con lógica inversa, botón doble y topics `led`/`switch` ([etapa 4](Plan/etapa04-firmware-comun/GUIA.md)).

Plan completo: [Plan/Plan.md](Plan/Plan.md) · Contrato MQTT y protocolo ESP-NOW: [Plan/CONTRATO-MQTT.md](Plan/CONTRATO-MQTT.md)

## Dónde está lo principal
| Qué | Dónde |
|---|---|
| Firmware de la consola | [`Plan/etapa06-juego-web/Consola/`](Plan/etapa06-juego-web/Consola/) (`config.h` es lo único que se toca para otro equipo) |
| Firmware de los mandos | [`Plan/etapa06-juego-web/MandoConsola/`](Plan/etapa06-juego-web/MandoConsola/) (`ID_MANDO 1` cazador, `2` pájaro) |
| Flujo de Node-RED para importar | [`Plan/etapa07-base-de-datos/nodered/flujo_consola.json`](Plan/etapa07-base-de-datos/nodered/flujo_consola.json) |
| API REST, temporizadores FreeRTOS y bot con IA | [`Plan/etapa13-api-rest-y-temporizadores/`](Plan/etapa13-api-rest-y-temporizadores/GUIA.md) |
| Consola simulada (probar sin placas) | [`Plan/etapa07-base-de-datos/nodered/simulador_consola.py`](Plan/etapa07-base-de-datos/nodered/simulador_consola.py) |
| Preparar una versión para la FOTA | [`Plan/etapa09-fota/servidor/preparar_version.py`](Plan/etapa09-fota/servidor/preparar_version.py) |
| Memoria en PDF | `python Plan/etapa12-memoria-y-defensa/generar_pdf.py` |
| Lista y descripción de todos los ficheros | [FICHEROS.md](Plan/etapa12-memoria-y-defensa/FICHEROS.md) |

## Estructura
| Carpeta | Contenido |
|---|---|
| `Plan/Plan.md` | Plan general por etapas |
| `Plan/etapaNN-descripcion/` | Código de esa etapa (sketches `.ino`, scripts, flujos Node-RED `.json`, diseños 3D) y su `GUIA.md` |

## Secretos (¡importante!)
Las contraseñas (WiFi, MQTT/MongoDB del grupo II16, token del bot de Telegram) **nunca** se suben.
- En el firmware: en cada sketch que lo necesite hay un `secrets.example.h`; copiadlo como `secrets.h` en la misma carpeta (está en `.gitignore`).
- En Node-RED: usad credenciales de nodo / variables de entorno, no las escribáis en los flujos.

## Cómo trabajamos con Git
1. `git pull` antes de empezar.
2. Una rama por tarea: `git switch -c etapa2-mqtt`.
3. Commits pequeños con mensajes claros.
4. `git push` y abrid un **Pull Request** a `main`; otro integrante lo revisa y lo fusiona.
5. Nunca trabajéis directamente sobre `main`.
