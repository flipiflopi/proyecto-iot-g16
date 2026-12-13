# Etapa 13 — API REST, temporizadores FreeRTOS y bot con IA

## Objetivo
Cubrir **todas las tecnologías de la asignatura**: Node-RED, JSON, MQTT, MongoDB, Arduino/ESP32-C3, FreeRTOS, **API REST**, FOTA, ESP-NOW y Telegram.
Los profesores dijeron que el enunciado de SCADA es solo un ejemplo y que basta con usar esas tecnologías, así que esta etapa añade las que faltaban o estaban a medias: API REST (en los dos sentidos), temporizadores y grupos de eventos de FreeRTOS, y un bot de Telegram con lenguaje natural que consume la API REST de un LLM.

## Las 3 partes
| Parte | Qué es | Documento |
|---|---|---|
| 1 · Temporizadores FreeRTOS | `xTimerCreate` + `EventGroup` en la consola (`Consola/rtos.h`, `rtos.cpp`): estado, datos de placa, reenvío de resultados, FOTA, vigilancia de mandos | [TEMPORIZADORES.md](TEMPORIZADORES.md) |
| 2 · API REST | Node-RED **ofrece** `/api/partidas` (JSON/CSV), `/api/ranking`, `/api/estadisticas`, `/api/log` y **consume** `GET /api/estado` de la consola; página `/dashboard/api-rest` | [API-REST.md](API-REST.md) · [nodered/api_rest.json](nodered/api_rest.json) |
| 3 · Bot de Telegram con IA | Frases en lenguaje natural → comandos del bot o consultas a la API REST propia, con el LLM de Groq (API REST externa) y memoria de conversación (`/olvidar`) | [TELEGRAM-LLM.md](TELEGRAM-LLM.md) · [nodered/telegram_llm.json](nodered/telegram_llm.json) |

Las pestañas de Node-RED de las partes 2 y 3 ya están incluidas en [flujo_consola.json](../etapa07-base-de-datos/nodered/flujo_consola.json).

## Estado
- ✅ **Temporizadores probados en placa (13/12)**, consola v5: al iniciar una partida sale por serie `[RTOS] Temporizador de estado: ahora cada 1 s`, al parar vuelve a 5 s y el resultado se envía.
- ✅ **API REST probada con curl** y con el dashboard `/dashboard/api-rest` (descarga CSV incluida). `?jugador=` no distingue mayúsculas ni tildes (Iván = ivan = IVÁN, José = jose).
- ✅ **Bot con IA probado con Telegram real, por el usuario desde el móvil el 13/12**: las frases de la tabla de [TELEGRAM-LLM.md](TELEGRAM-LLM.md#pruebas-reales-sin-telegram-con-los-inject-de-la-pestaña-chat-autorizado) (estado, vibrar, LED, memoria, consultas de partidas, `/olvidar`) se traducen a los comandos esperados y el bot responde con datos reales.

- ✅ **Arreglos posteriores del bot:**
  - **PR #19:** aguanta el límite gratuito de Groq (8000 tokens por minuto): recorta el contexto y reintenta.
  - **PR #20 y #22:** da **datos exactos** de cada jugador. Node-RED precalcula las frases (última partida, anterior, mejor, etc.) y el bot las copia en vez de calcular con la IA.

## Pendiente
Nada crítico para el código. Para la demo y la defensa (lista completa en el [README](../../README.md#pendiente-para-la-entrega-2012)):
- [ ] **En la demo, preguntas de datos sencillas** («¿cuál fue mi última partida?», «¿quién va primero?»): la IA puede fallar en cálculos complejos (sumas, medias, comparaciones largas).
- [ ] **La clave de Groq se pone a mano en el Node-RED que se use el día de la defensa** (nodo «Groq: chat/completions», autenticación Bearer): no está en el repositorio ni en los JSON exportados. Sin clave, el bot sigue funcionando con los comandos de siempre.
- [ ] **El Node-RED de David no debe tener el token del bot a la vez** que el que se use en la defensa: con dos Node-RED con el mismo token, el bot responde doble (pasó el 13/12).
