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
El 13/12, **Telegram con las placas** (también `/actualizar`), los **temporizadores FreeRTOS**, la **API REST** de Node-RED y el **bot con IA** (lenguaje natural). Falta: las pruebas de robustez y la defensa: **[hoja de pruebas de la etapa 11](Plan/etapa11-integracion-y-robustez/GUIA.md)**.

| Etapa | Estado |
|---|---|
| 1 · [Organización y compras](Plan/etapa01-organizacion-y-compras/COMPRAS.md) | ✅ |
| 2 · [Validación de tecnologías](Plan/etapa02-validacion-de-tecnologias/GUIA.md) | ✅ 9 pruebas superadas (latencia ESP-NOW ~2-4 ms) |
| 3 · [Puntería con IMU](Plan/etapa03-punteria-con-imu/GUIA.md) | ✅ código · ✅ probado en placa (cazador y pájaro, 12/12) |
| 4 · [Firmware común](Plan/etapa04-firmware-comun/GUIA.md) | ✅ hecho dentro de la consola |
| 5 · [Topics de cada placa](Plan/etapa05-base-pasarela/GUIA.md) | ✅ código · ✅ probado en placa (estado y online/offline de las 3 placas, 12/12) |
| 6 · [Juego y web en la consola](Plan/etapa06-juego-web/GUIA.md) ([reglas](Plan/etapa06-juego-web/REGLAS.md)) | ✅ código · ✅ probado con los dos mandos (partidas completas y vibraciones, 12/12) |
| 7 · [MongoDB y dashboards](Plan/etapa07-base-de-datos/GUIA.md) | ✅ código · ✅ probado con la consola real (partidas guardadas el 10/12 y el 12/12) |
| 8 · [Telegram](Plan/etapa08-telegram/GUIA.md) | ✅ bot [`@cazador_pajaro_bot`](https://t.me/cazador_pajaro_bot) y canal [`@cazador_pajaro_ii16`](https://t.me/cazador_pajaro_ii16) · ✅ probado con las 3 placas (13/12) |
| 9 · [FOTA](Plan/etapa09-fota/GUIA.md) | ✅ código · ✅ probado en placa (consola v2→v3 y mandos v1→v3; error controlado sin servidor, 12/12) |
| 10 · [Soportes de los mandos](Plan/etapa10-soportes-de-los-mandos/GUIA.md) | ✅ diseño 3D (OpenSCAD + STL) · ⬜ imprimir y montar |
| 11 · [Integración y robustez](Plan/etapa11-integracion-y-robustez/GUIA.md) | 🟡 10/12: consola + cazador + Node-RED/MongoDB · 12-13/12: las 3 placas, vibraciones, FOTA y Telegram · ⬜ robustez (G) y demo (I) |
| 12 · [Memoria y defensa](Plan/etapa12-memoria-y-defensa/GUIA.md) | 🟡 [memoria](Plan/etapa12-memoria-y-defensa/MEMORIA.md), [manual](Plan/etapa12-memoria-y-defensa/MANUAL-USUARIO.md) y presentación en borrador; faltan los datos con placas |
| 13 · [API REST, temporizadores y bot con IA](Plan/etapa13-api-rest-y-temporizadores/GUIA.md) | ✅ temporizadores FreeRTOS probados en placa (13/12) · ✅ API REST probada con curl y dashboard · ✅ bot de Telegram con IA (Groq) probado con Telegram real |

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
