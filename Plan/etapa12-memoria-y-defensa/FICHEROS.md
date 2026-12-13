# Lista y descripción de ficheros

Rutas desde la raíz del repositorio. Los `secrets.h` (WiFi, MQTT, FOTA) **no se entregan**: cada carpeta que los necesita tiene un `secrets.example.h` para copiar y rellenar.

## Versión final (lo que se usa en la demo)
### Firmware de la consola: `Plan/etapa06-juego-web/Consola/`
| Fichero | Descripción |
|---|---|
| `Consola.ino` | Programa principal: une los módulos, tarea del juego a 50 Hz y `loop()` (MQTT, botón, LED, FOTA, topics de placa) |
| `config.h` | Configuración de la consola: grupo de los topics, pines, tiempos, opciones, versión del firmware |
| `secrets.example.h` | Plantilla de `secrets.h`: WiFi, broker MQTT y URL del servidor FOTA |
| `protocolo.h` | Mensajes ESP-NOW consola ↔ mandos (el mismo archivo en `MandoConsola`) |
| `juego.h`, `juego.cpp` | Lógica del juego en C++ puro: fases, mira, pájaro, disparos, recarga, turbo, impactos, puntos, eventos |
| `mandos.h`, `mandos.cpp` | ESP-NOW: emparejamiento, orientación de los mandos, órdenes de vibración/LED/FOTA, mando virtual, versión de cada mando |
| `registro.h`, `registro.cpp` | Configuración JSON ↔ flash, identificador de partida, JSON del resultado, partidas pendientes en flash |
| `red.h`, `red.cpp` | WiFi y MQTT con LWT |
| `web.h`, `web.cpp`, `pagina.h` | Servidor web asíncrono, WebSocket `/ws`, `/api/estado`, `/api/config` y la página del juego (HTML/JS) |
| `nodos.h`, `nodos.cpp` | Topics obligatorios de las 3 placas (`II16/<CHIPID>/conexion, datos, config, orden` y `II16/all/...`) |
| `fota.h`, `fota.cpp` | Actualización por WiFi de la consola y los mandos |
| `rtos.h`, `rtos.cpp` | Temporizadores software de FreeRTOS (`xTimerCreate`) y `EventGroup` que avisan a `loop()` (etapa 13) |

### Firmware de los mandos: `Plan/etapa06-juego-web/MandoConsola/`
| Fichero | Descripción |
|---|---|
| `MandoConsola.ino` | Mando del cazador (`ID_MANDO 1`) o del pájaro (`ID_MANDO 2`): IMU MPU6050 con DMP y offsets propios de cada IMU, gatillo, envío a 50 Hz, vibración y LED que manda la consola, FOTA |
| `protocolo.h` | Copia del de la consola |
| `secrets.example.h` | Plantilla de `secrets.h` (WiFi y URL FOTA; solo para la FOTA) |

### Node-RED: `Plan/etapa07-base-de-datos/nodered/`
| Fichero | Descripción |
|---|---|
| `flujo_consola.json` | **Flujo para importar.** Pestaña «Consola II16 - BD y dashboards» (MongoDB, log, dashboards «Partida» y «Ranking», placas) pestaña «Consola II16 - Telegram» (bot, canal y lenguaje natural con LLM) y pestaña «Consola II16 - API REST» |
| `fuente/generar.py` | Genera `flujo_consola.json` a partir de las plantillas |
| `fuente/telegram.py` | Parte del generador: la pestaña de Telegram |
| `fuente/tpl_partida.vue`, `fuente/tpl_ranking.vue` | Plantillas de los dashboards (Dashboard 2.0) |
| `simulador_consola.py` | Consola simulada en Python con el mismo contrato MQTT: probar Node-RED, Telegram, FOTA y topics de placa sin placas |

### API REST, temporizadores y bot con IA: `Plan/etapa13-api-rest-y-temporizadores/`
| Fichero | Descripción |
|---|---|
| `GUIA.md` | Resumen de la etapa y estado |
| `TEMPORIZADORES.md` | Temporizadores FreeRTOS y `EventGroup` (`Consola/rtos.h`, `rtos.cpp`) |
| `API-REST.md` | API REST de Node-RED (endpoints, ejemplos con curl) y consumo de `/api/estado` |
| `TELEGRAM-LLM.md` | Bot de Telegram con LLM (Groq): diseño, seguridad y pruebas |
| `nodered/api_rest.json` | Pestaña «Consola II16 - API REST» para importar |
| `nodered/telegram_llm.json` | Pestaña «Consola II16 - Telegram» con el bot de IA (sin la clave de Groq) |

### Node-RED + MongoDB local de pruebas: `Plan/etapa07-base-de-datos/nodered/local/`
| Fichero | Descripción |
|---|---|
| `README.md` | Cómo levantar otro Node-RED (puerto 1881) con su MongoDB para pruebas, sin tocar el Docker de la asignatura (puerto 1880) |
| `docker-compose.yml`, `Dockerfile` | Node-RED con la paleta del proyecto (dashboard, MongoDB, Telegram) y `mongo:7` |
| `arranque.sh`, `.gitattributes` | Copia `flujo_consola.json` en el primer arranque, apuntando al broker de la universidad (`.gitattributes` fuerza fin de línea LF en los `.sh`) |

### FOTA: `Plan/etapa09-fota/servidor/`
| Fichero | Descripción |
|---|---|
| `preparar_version.py` | Compila la versión N de la consola, el cazador y el pájaro y la deja en `servidor/II16/` (`<equipo>.bin` + `<equipo>.txt`) para servirla por HTTP |

### Diseños 3D: `Plan/etapa10-soportes-de-los-mandos/`
| Fichero | Descripción |
|---|---|
| `etapa10-soportes-de-los-mandos/mando/stl/*.stl` | Piezas del mando en U listas para imprimir: `carcasa_izquierda`, `carcasa_derecha`, `soporte_placa_dupont` o `soporte_placa_perforada`, `placa_imu`, `gatillo`, `boton`, `visor_led` |
| `etapa10-soportes-de-los-mandos/mando/camas/*.stl` | Las dos camas de la Bambu Lab A1 con las piezas ya colocadas |
| `etapa10-soportes-de-los-mandos/mando/mando_pinza.py` | Modelo paramétrico en CadQuery (genera STL, STEP y camas) |

### Documentación
| Fichero | Descripción |
|---|---|
| `README.md` | Presentación del proyecto y normas del repositorio |
| `Plan/Plan.md` | Plan por etapas y estado |
| `Plan/ARQUITECTURA.md` | Arquitectura y decisiones |
| `Plan/CONTRATO-MQTT.md` | Contrato MQTT y protocolo ESP-NOW |
| `Plan/etapa06-juego-web/REGLAS.md` | Reglas y puntuación del juego |
| `Plan/etapaNN-*/GUIA.md` | Guía de cada etapa (montaje, pruebas y resultados) |
| `Plan/etapa13-api-rest-y-temporizadores/GUIA.md` | Etapa 13: API REST, temporizadores FreeRTOS y bot con IA |
| `Plan/etapa12-memoria-y-defensa/MEMORIA.md` | Memoria |
| `Plan/etapa12-memoria-y-defensa/MANUAL-USUARIO.md` | Manual de usuario |

## Pruebas de validación (etapas 2 y 3)
| Fichero | Descripción |
|---|---|
| `Plan/etapa02-.../01_latencia_espnow/Base/Base.ino`, `Mando/Mando.ino`, `eco_pc.py` | Latencia y pérdidas de ESP-NOW (también pasando por el PC) |
| `.../02_emparejamiento_espnow/BaseEmparejamiento.ino`, `MandoEmparejamiento.ino` | Emparejamiento con búsqueda de canal, disparos con ACK y recuperación |
| `.../03_mqtt/NodoMQTT/NodoMQTT.ino`, `medir_latencia_mqtt.py` | Topics obligatorios con el broker de la universidad (`conexion` + LWT, `datos`, `config`) y latencia MQTT |
| `.../04_fota/NodoFOTA/NodoFOTA.ino` | FOTA básica con un servidor en el PC |
| `.../05_freertos/EsqueletoFreeRTOS/EsqueletoFreeRTOS.ino` | Tareas, colas, temporizador y mutex |
| `.../06_boton/BotonBoot/BotonBoot.ino` | Pulsación simple / doble / larga con antirrebote |
| `.../07_led_rgb/LedRGB/LedRGB.ino` | LED RGB con cambios graduales |
| `.../08_nodered_web/BaseSerie.ino`, `MandoSimulado.ino`, `flujo_etapa2.json`, `puente_serie_udp.py`, `simular_mandos_udp.py` | Plan B: juego en Node-RED con los datos por USB |
| `.../09_base_web/BaseWeb.ino`, `MandoWeb.ino` | Servidor web + WebSocket en la base con ESP-NOW y MQTT a la vez |
| `Plan/etapa03-.../01_escaner_i2c/EscanerI2C.ino` | Comprobar que la IMU responde (`WHO_AM_I`) |
| `.../02_lectura_dmp/LecturaDMP.ino` | Ángulos con el DMP, calibración de offsets y medida de la deriva |
| `.../03_actuadores/PruebaActuadores.ino` | Motor de vibración, gatillo y LED |
| `.../04_mando_imu/MandoIMU.ino` | Mando completo de prueba (base de `MandoConsola`) |

## Otros
| Fichero | Descripción |
|---|---|
| `Plan/etapa01-.../propuesta/generar_propuesta.py`, `diagrama.mmd`, `mermaid-config.json` | Propuesta del proyecto en PDF y su diagrama |
