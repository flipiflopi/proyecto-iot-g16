# Bot de Telegram con lenguaje natural (LLM por API REST de Groq)

Pestaña de Node-RED: **«Consola II16 - Telegram»** (export en `nodered/telegram_llm.json`).

El bot sigue entendiendo los comandos `/xxx` exactamente igual que antes. Si el mensaje **no** empieza por `/`, se lo pasa a un LLM (modelo `openai/gpt-oss-120b` en Groq, por REST) que **traduce** la frase a comandos del bot, o redacta una respuesta con datos reales de nuestra API REST.

Idea de diseño: **el LLM no ejecuta nada ni publica en MQTT**. Solo devuelve JSON. Todo lo que cambia el mundo pasa por el mismo camino que un comando escrito a mano.

## Cómo funciona

```
 Usuario (Telegram)
      │  "haz que vibre el pájaro tres veces"
      ▼
 [Mensajes al bot] ──► ¿empieza por "/"? ──sí──► [Comandos del bot] (como siempre)
      │ no
      ▼
 [LLM: preparar petición]  system + historial (memoria por chatId) + mensaje
      │  (en paralelo: acción "escribiendo…" a Telegram)
      ▼
 [Groq: chat/completions]  POST https://api.groq.com/openai/v1/chat/completions   (http request, bearer)
      │  JSON: {"respuesta":..., "comandos":[...], "consultas":[...]}
      ▼
 [LLM: interpretar respuesta, memoria y comandos]
      │                    │                          │
      │ texto              │ comandos (máx. 3)        │ consultas (lista blanca, máx. 3)
      ▼                    ▼                          ▼
  Telegram        [Comandos del bot]        [API REST propia GET 127.0.0.1:1880/api/...]
                   (mismo chatId:                     │ recortar datos (20 filas, campos útiles)
                   autorización tg_autorizados)       ▼
                        │                    [LLM: preparar 2ª llamada: pregunta + datos]
                        ▼                             │
                 MQTT ─► consola ─► evento "orden"    ▼
                        │ (ok)                  [Groq] (2ª llamada, fase "final")
                        ▼                             │
              [respuesta a la orden] ─► Telegram      ▼
                                                  texto ─► Telegram (y a la memoria)
```

Tres tipos de resultado de la 1ª llamada (se pueden combinar):

1. **Texto** (`respuesta`): charla, dudas sobre el juego, o una pregunta de aclaración si falta un dato.
2. **Comandos** (`comandos`): hasta 3, uno por mensaje. Cada uno se inyecta en «Comandos del bot» con el **mismo `chatId`** que el mensaje original, como si lo hubiera escrito el usuario. Por eso se mantienen intactos: la autorización (`tg_autorizados`), las validaciones (consola sin conexión, partida en curso…), la espera de confirmación de la consola (evento `orden` con `ok`) y las respuestas de siempre. No se duplica ninguna lógica de comandos.
3. **Consultas** (`consultas`): hasta 3 peticiones a nuestra API REST (patrón «consulta + respuesta»), para preguntas sobre datos («¿cuál es la puntuación de Iván en las últimas partidas?»). Las puede hacer cualquiera (solo leen).

### Formato JSON que debe devolver el LLM

```json
{"respuesta": "texto corto para el usuario", "comandos": ["/vibrar pajaro triple"],
 "consultas": [{"endpoint": "/api/partidas", "params": {"jugador": "Iván", "rango": "mes"}}]}
```
`consultas` es opcional; con consultas, `respuesta` es `null` (se redacta después). Se le pide `response_format: json_object`, `temperature: 0.2`, `reasoning_effort: low`. El parseo es tolerante (también acepta el JSON dentro de un bloque ```json o con texto alrededor).

## System prompt (resumen)

- Qué es el juego (cazador dispara, pájaro esquiva; nombres, 15-300 s, ranking; mandos con LED y vibración) y que su trabajo es **traducir**, no ejecutar ni inventar.
- Lista cerrada de comandos con su sintaxis (`/estado /placas /ranking [cazador|pajaro] /ultimas /partida [c p seg] /iniciar /parar /vibrar <quién> <patrón> /led <quién> <color> /actualizar /id /ayuda /olvidar`) y «no existe ningún otro».
- Formato de salida: solo JSON, sin markdown; máx. 3 comandos; para consultas de estado/ranking, generar el comando y dejar la respuesta vacía (no inventar datos).
- Si falta un dato (p. ej. nombres para `/partida`, o a qué mando se refiere) → preguntar con `comandos: []`. Usar el historial para «apágalo», «otra vez».
- Consultas de datos: lista de endpoints y parámetros permitidos (ver abajo); el estado en vivo se pide con `/estado`.
- Ejemplos de frase → JSON. Al final se añade la fecha y hora actuales (para «hoy», «esta semana»).

La **2ª llamada** (con datos) usa otro prompt: «responde en español, 2-5 líneas, SOLO con estos datos; si no hay datos dilo; no inventes; cuenta con cuidado; avisa si están recortados».

### Consultas permitidas (lista blanca)

| Endpoint | Parámetros aceptados |
|---|---|
| `/api/partidas` | `desde`, `hasta` (AAAA-MM-DD), `rango` (dia/semana/mes/todo), `jugador` (≤30 caracteres, letras/números/espacio); se añade `formato=json` |
| `/api/ranking` | `papel` (general/cazador/pajaro) |
| `/api/estadisticas` | `desde`, `hasta`, `rango` |
| `/api/log` | `rango`, `limite` (1-50) |

Cualquier otro endpoint o parámetro, o un valor con formato inválido, descarta la consulta (no se ejecuta). Las URLs se construyen en Node-RED con `encodeURIComponent` y siempre contra `http://127.0.0.1:1880`. Los datos se recortan antes de enviarlos a Groq: máximo 20 filas y, en `/api/partidas`, solo los campos útiles (fecha, ganador, motivo, válida, duración, nombre/puntos/impactos/disparos/precisión de cada jugador).

## Memoria conversacional (ventana deslizante)

- Está en el **flow context** `llm_memoria`: un mapa `chatId → [{role, content}, …]`.
- Se envía al LLM `system + historial + mensaje actual`.
- Se guarda, tras una respuesta correcta, el texto del usuario (`user`) y el JSON devuelto (`assistant`; en el modo con datos, la respuesta final ya redactada). Se conservan las **últimas 5 interacciones** (5 user + 5 assistant = 10 mensajes); las más antiguas se descartan.
- Si Groq falla, no se guarda nada (el historial no se ensucia).
- `/olvidar` (o frases como «borra la conversación») vacía el historial de ese chat.

## Robustez

- `http request` con timeout de 15 s (`msg.requestTimeout`); un nodo `catch` recoge timeouts y errores de red.
- Error de la API (HTTP ≠ 200, p. ej. 401 clave mala o 429), respuesta vacía o JSON inválido → el usuario recibe «No he podido entenderte ahora mismo; prueba con los comandos, /ayuda» y el motivo queda como aviso (`node.warn`) en la pestaña de depuración y en el estado del nodo.
- Máximo 3 comandos y 3 consultas por mensaje; texto del usuario truncado a 500 caracteres.
- Los mensajes que empiezan por `/` no pasan por el LLM. La autorización de los comandos la sigue haciendo «Comandos del bot».
- Mientras Groq piensa se envía la acción «escribiendo…» a Telegram.
- Si falla una consulta a la API REST, se le dice al LLM (`ok:false`) y lo explica.

## Poner la clave de Groq en otro Node-RED (sin escribirla en ningún fichero)

1. Crea una clave en <https://console.groq.com/keys>.
2. Importa `nodered/telegram_llm.json` (o la pestaña completa del flujo).
3. Doble clic en el nodo **«Groq: chat/completions»** → *Autenticación*: **bearer** → *Token*: pega la clave → Hecho → Desplegar.

Node-RED guarda la clave **cifrada** en `flows_cred.json` (credenciales del nodo) y no sale al exportar. El nodo en el repo no lleva credenciales; hay un comentario «pon tu clave de Groq en este nodo (Autenticación: bearer)». Los dos usos (1ª y 2ª llamada) pasan por este mismo nodo, así solo hay que poner la clave una vez.

## Pruebas reales (sin Telegram, con los `inject` de la pestaña, chat autorizado)

| Frase | Comandos / consultas generados | Respuesta del bot |
|---|---|---|
| ¿cómo va la consola? | `/estado` | Estado real: consola v4, partida terminada, mandos conectados, WiFi… |
| haz que vibre el pájaro tres veces | `/vibrar pajaro triple` | «📳 Vibración «triple» enviada al pajaro.» (confirmación de la consola) |
| pon el led del cazador en rojo | `/led cazador rojo` | «💡 LED del cazador en «rojo».» |
| y ahora apágalo *(memoria)* | `/led cazador apagado` (resuelve «lo» = LED del cazador) | «💡 LED del cazador en «apagado».» |
| ¿cuándo fue la última partida y quién ganó? | consulta `/api/partidas?rango=todo` | «La última partida fue el 13/12/2026 a las 11:01:55 UTC y la ganó el pájaro 🐦.» |
| ¿cuál es la puntuación de Iván en las últimas partidas? | `/api/partidas?jugador=Iván` | Lista las puntuaciones de las partidas de `ivan` (la API ignora las tildes) |
| (clave inválida a propósito) | HTTP 401 de Groq | «No he podido entenderte ahora mismo; prueba con los comandos, /ayuda» + aviso en depuración |
| borra la conversación | `/olvidar` | «🧹 Conversación borrada: empezamos de cero.» |

Notas de las pruebas:
- **Tildes**: `/api/partidas?jugador=` no distingue mayúsculas ni tildes (`Iván` = `ivan`, `José` = `jose`), así que el bot ya no necesita ninguna consulta extra con la variante sin tilde.
- Sin `rango`/`desde`, la API usa los últimos 7 días; el prompt lo explica al LLM.
- El LLM es no determinista: alguna vez genera una consulta con parámetros que la lista blanca descarta; entonces se avisa en depuración y el usuario recibe «No he entendido bien…».

## Límite gratuito de Groq (8000 tokens/min)

**Síntoma:** a veces el bot contestaba «No he podido entenderte ahora mismo; prueba con los comandos, /ayuda» justo después de otra pregunta de datos. **Causa:** el plan gratuito de Groq para `openai/gpt-oss-120b` permite **8000 tokens por minuto** (cabeceras `x-ratelimit-limit-tokens: 8000`, `x-ratelimit-remaining-tokens`, `x-ratelimit-reset-tokens`, y `retry-after` en el 429). Una pregunta de datos hace 2 llamadas (1ª: system prompt + memoria; 2ª: datos de la API) y gastaba unos 3000-5000 tokens, así que la siguiente pregunta del mismo minuto recibía un **HTTP 429**.

**Qué se ha cambiado**

- **Diagnóstico:** `fallo()` del nodo «interpretar respuesta» escribe además con `node.log`, y el motivo sale en `docker logs iot-docker-nodered-1` (no solo en la pestaña de depuración).
- **Reintento:** nodo nuevo «LLM: reintento si Groq da 429/503» entre el `http request` de Groq y el intérprete. Espera lo que indique `retry-after` o `x-ratelimit-reset-tokens` (`922ms`, `7.5s`, `1m2s`...; acotado a 1-20 s), manda «escribiendo...» mientras tanto y repite la **misma** petición (copia en `msg.peticion`) hasta 2 veces. Si se agotan, el usuario recibe: «Ahora mismo hay muchas preguntas seguidas (límite gratuito de la IA). Espera unos segundos y repítemela, o usa /ayuda.»
- **Menos tokens:** system prompt de la 1ª llamada de 6,5 kB a 2,9 kB (mismas reglas, sin ejemplos redundantes, comandos y endpoints compactos); `max_completion_tokens` 600 (1ª) y 800 (2ª); memoria guardada en JSON compacto (respuesta de máx. 160 caracteres + comandos/consultas solo si los hay); datos de `/api/partidas` como filas-array con 10 campos, máx. 15 filas, más un `resumen` precalculado en Node-RED (partidas válidas, victorias y mejor puntuación del jugador como cazador y como pájaro, mejores puntuaciones) para que el LLM no tenga que contar. Además la lista blanca tolera `limite` en `/api/partidas` (lo pide el LLM a menudo) y lo ignora en vez de descartar la consulta.

**Medidas** (`usage.total_tokens`, mismo modelo, llamadas reales a Groq ejecutando las funciones del flujo con una memoria simulada):

| Pregunta | Antes (1ª + 2ª) | Después (1ª + 2ª) |
|---|---|---|
| «cuantas partidas ha ganado alex» | 1905 + 1270 = 3175 | 1086 + 936 = 2022 |
| «y como cazador?» (con la anterior en memoria) | 1913 + 1288 = 3201 | 1137 + 928 = 2065 |
| «quien tiene la mejor puntuacion de cazador?» | 1946 (solo 1ª: `/ranking cazador`) | 1136 (solo 1ª) |
| consulta grande (ranking + `rango=todo`, 20 partidas) | 2019 + 3021 = 5040 | 1105 + 1208 = 2313 (últimas partidas, 15 filas) |

El prompt de la 1ª llamada pasa de ~1850 a ~1000 tokens, y la 2ª llamada de 1200-2600 a ~850-1050. Con 8000 tokens/min caben unas 3-4 preguntas de datos por minuto en vez de 2. En una ráfaga de 7 preguntas seguidas aparecieron 4 respuestas 429 (`retry-after` 5-12 s) y **todas** se resolvieron con un único reintento.

**Para saber cuánto queda:** la cabecera `x-ratelimit-remaining-tokens` de cada respuesta, y `x-ratelimit-reset-tokens` indica cuándo se rellena. Si el plan sigue corto, bajar `VENTANA` (memoria) o `MAX_FILAS` del nodo de recorte.

## Datos exactos

**Problema:** el bot daba datos falsos. A «¿qué puntuación ha tenido Iván en su última partida?» contestó «900 puntos como pájaro» (Iván siempre ha jugado de cazador, hizo 0 puntos; los 900 eran de su rival Alex), y a «¿y en su última como cazador?» contestó 467 puntos (es su *mejor* partida, no la última). **Causa:** el nodo «recortar datos» mandaba las partidas como arrays sin nombres de columna más un resumen de «mejores», y el LLM confundía columnas, el papel del jugador y «mejor» con «última».

**Solución:** Node-RED calcula los datos y el LLM solo los lee.

- Con `jugador`, el `resumen` trae objetos **completos y ya resueltos**: `ultima_partida`, `penultima_partida`, `ultima_como_cazador`, `ultima_como_pajaro`, `ultima_victoria`, `mejor_como_cazador` y `mejor_como_pajaro`. Cada uno lleva `fecha` (hora de España), `papel`, `puntos_del_jugador`, `resultado` (ganó/perdió/no válida), `rival`, `puntos_rival` y un `texto` ya redactado («12/12/2026 a las 18:26 · cazador · 49 puntos · perdió contra alex (800)»). Si no existe (p. ej. nunca jugó de cazador) el campo dice «no consta…». También `victorias_texto` («5 en total: 0 como cazador y 5 como pájaro»). Los nombres se comparan sin tildes ni mayúsculas.
- La lista `partidas_recientes` (solo 5, más reciente primero, solo `texto`) sirve para «últimas partidas». Sin jugador, las filas son `{n, fecha, ganador, cazador, pts_cazador, pajaro, pts_pajaro, valida}` (máx. 15).
- La 2ª llamada solo copia los datos del objeto que toca, en una frase natural; no recalcula nada de la lista y no menciona campos internos. Hay un segundo fallo corregido: en una prueba real el bot dijo que el rival hizo 900 en la partida anterior (eran 800) y escribió «(n=2)»; con la lista numerada el LLM mezclaba filas, por eso ahora las preguntas típicas se responden con objetos del resumen y no con la lista.
- Si Groq responde 400 `json_validate_failed` (JSON mal formado, ocurre alguna vez), el nodo de reintento repite la petición (hasta 2 veces).
- Ni la 1ª ni la 2ª llamada deben usar markdown; el nodo «interpretar respuesta» quita `**`, `__`, `` ` `` y `#` y convierte los bloques de código en texto plano.
- El prompt de la 1ª llamada limita el bot a temas del juego: ante algo ajeno responde en una frase y sugiere /ayuda (saludos y gracias sí se contestan).

**Pruebas** (llamadas reales a Groq, memoria encadenada, cada pregunta 3 veces: siempre correcto). Tokens = 1ª + 2ª llamada, unos 2600-2950 por pregunta de datos.

| Pregunta | Respuesta (las 3 veces) |
|---|---|
| «que puntuacion ha tenido ivan en su ultima partida?» | 12/12/2026 21:13, cazador, 0 puntos, perdió contra alex (900) |
| «y en la anterior a esa?» | 12/12/2026 18:26, cazador, 49 puntos, perdió contra alex (800) |
| «cuando fue la ultima partida que gano alex?» | 12/12/2026 21:13, pájaro, 900 puntos, ganó contra ivan (0) |
| «cual es la mejor puntuacion de ivan?» | 467 puntos (12/12/2026 18:19, ganó contra alex) |
| «cuantas partidas ha ganado alex» | 5 (0 como cazador y 5 como pájaro) |

## Para la memoria

Hemos añadido al bot de Telegram un modo de lenguaje natural usando un LLM (`openai/gpt-oss-120b`) a través de la API REST de Groq, llamada con un nodo `http request`. El LLM no controla nada directamente: solo traduce la frase a uno o varios comandos del bot (o a una respuesta o consulta) en un JSON estricto, y esos comandos se reinyectan por el mismo camino que los escritos a mano, por lo que se conservan la autorización por chatId y la confirmación de la consola. Para preguntas sobre datos se usa un patrón de dos pasos: el LLM pide consultas a nuestra propia API REST (con lista blanca de endpoints y parámetros) y una segunda llamada redacta la respuesta usando solo esos datos, sin inventar. Cada chat tiene memoria conversacional en el flow context con una ventana deslizante de 5 interacciones, y `/olvidar` la borra. La clave de Groq se guarda como credencial cifrada del nodo (no aparece en los flujos exportados ni en el repositorio) y los fallos (timeout, error de API, JSON inválido) producen un mensaje amable y un aviso en depuración.
