# API REST en el proyecto (etapa 13)

La API REST se usa en **los dos sentidos** y todo vive en una sola pestaña de Node-RED, **"Consola II16 - API REST"** ([nodered/api_rest.json](nodered/api_rest.json), también incluida al final de [flujo_consola.json](../etapa07-base-de-datos/nodered/flujo_consola.json)):

- **A) Node-RED expone su propia API REST** (`http in` / `http response`) que lee de MongoDB: partidas (JSON o CSV), ranking, estadísticas y log.
- **B) Node-RED consume la API REST de la consola**: cada 10 s hace `GET http://<ip de la consola>/api/estado` y lo pinta en el dashboard.

```
   Navegador / curl / Excel            Node-RED (:1880)                    MongoDB
 ┌──────────────────────┐   GET    ┌─────────────────────────┐  find /   ┌─────────────┐
 │ /api/partidas        │ ───────► │ http in → validar → BD  │ aggregate │ partidas    │
 │ /api/ranking         │ ◄─────── │ → formato → http resp.  │ ◄───────► │ log_eventos │
 │ /api/estadisticas    │ JSON/CSV └─────────────────────────┘           └─────────────┘
 │ /api/log             │
 └──────────────────────┘

        Node-RED                                     Consola ESP32
 ┌────────────────────────────┐   GET /api/estado   ┌───────────────────────┐
 │ inject cada 10 s           │ ──────────────────► │ servidor web (puerto  │
 │ → http request (timeout 3s)│ ◄────────────────── │ 80): fase, versión,   │
 │ → tarjeta del dashboard    │   JSON del estado   │ RSSI, heap, mandos... │
 │                            │                     │                       │
 │ flow.consola_ip  ◄─────────┼── MQTT II16/juego/conexion · estado · <CHIPID>/datos (campo ip / Wifi.IP)
 └────────────────────────────┘
```

## A) La API REST que ofrece Node-RED

Base: `http://localhost:1880` (o la IP del PC/Docker). Solo `GET`. Fechas en **UTC** (`YYYY-MM-DD`; `hasta` incluye todo ese día) y respuestas JSON con fechas ISO 8601. Cabecera `Cache-Control: no-store`.

Parámetros de rango comunes (`partidas`, `estadisticas`, `log`): `desde`, `hasta` o el acceso rápido `rango=dia|semana|mes|todo` (`dia` = hoy, `semana` = últimos 7 días, `mes` = últimos 30 días, `todo` = desde 2000-01-01). No se pueden mezclar `rango` y `desde/hasta`. Sin parámetros: **últimos 7 días**. Si solo hay `desde`, `hasta` = hoy; si solo hay `hasta`, `desde` = 6 días antes.

| Método | Ruta | Parámetros | Respuesta | Errores |
|---|---|---|---|---|
| GET | `/api/partidas` | `desde`, `hasta` o `rango`; `formato=json\|csv` (def. `json`); `jugador` (opcional, nombre como cazador o pájaro, **sin distinguir mayúsculas ni tildes**: `Iván` = `ivan` = `IVÁN`, `José` = `jose`) | JSON `{desde,hasta,jugador,total,partidas[]}` (más recientes primero) o CSV (cronológico) con `Content-Disposition: attachment; filename="partidas_<desde>_<hasta>.csv"` | 400, 503 |
| GET | `/api/ranking` | `papel=general\|cazador\|pajaro` (def. `general`), `limite` 1-100 (def. 10) | `{papel,criterio,limite,total,ranking[]}`. Mismo criterio que el ranking del dashboard (solo partidas válidas): general = victorias y luego puntos totales; cazador/pájaro = mejor puntuación | 400, 503 |
| GET | `/api/estadisticas` | `desde`, `hasta` o `rango` | Nº de partidas, victorias por papel y media / desviación típica (poblacional) / máximo / mínimo de los puntos de cada papel y de la precisión | 400, 503 |
| GET | `/api/log` | `desde`, `hasta` o `rango`; `limite` 1-1000 (def. 100); `tipo` (opcional, p. ej. `fin`, `impacto`) | `{desde,hasta,limite,tipo,total,eventos[]}` de la colección `log_eventos`, más recientes primero | 400, 503 |

**Códigos de error:** `400` parámetro inválido, siempre `{"error":"..."}`; `503` MongoDB no disponible (`{"error":"Base de datos no disponible, ..."}`); `404` ruta inexistente (respuesta estándar de Node-RED). El máximo de partidas por petición es 5000.

### Ejemplos reales (obtenidos con la BD local `II16_pruebas`)

`GET /api/ranking?papel=general&limite=3`

```json
{"papel":"general","criterio":"victorias y, en empate, puntos totales","limite":3,"total":3,"ranking":[
 {"posicion":1,"jugador":"lola","partidas":10,"victorias":10,"puntos_total":8700,"ultima_partida":"2026-12-12T16:28:33.000Z"},
 {"posicion":2,"jugador":"alex","partidas":8,"victorias":5,"puntos_total":4805,"ultima_partida":"2026-12-12T20:13:45.000Z"},
 {"posicion":3,"jugador":"ivan","partidas":18,"victorias":3,"puntos_total":1724,"ultima_partida":"2026-12-12T20:13:45.000Z"}]}
```

`GET /api/estadisticas?rango=todo`

```json
{"desde":"2000-01-01","hasta":"2026-12-13","partidas_totales":20,"partidas_validas":20,
 "victorias":{"cazador":3,"pajaro":17},
 "puntos_cazador":{"media":86.2,"desviacion_tipica":148.5,"maximo":467,"minimo":0},
 "puntos_pajaro":{"media":735.25,"desviacion_tipica":243.33,"maximo":900,"minimo":150},
 "precision_pct":{"media":16.7,"desviacion_tipica":27.96,"maximo":100,"minimo":0},
 "duracion_media_s":51.02,"nota":"Estadisticas sobre partidas validas; desviacion tipica poblacional"}
```

`GET /api/log?limite=2&tipo=fin`

```json
{"desde":"2026-12-07","hasta":"2026-12-13","limite":2,"tipo":"fin","total":2,"eventos":[
 {"fecha":"2026-12-13T11:02:28.758Z","tipo":"fin","origen":"esp32c3-D9D878","partida_id":"esp32c3-D9D878-0022","datos":{"t":30,"motivo":"tiempo","ganador":"pajaro"}},
 {"fecha":"2026-12-13T10:46:50.706Z","tipo":"fin","origen":"esp32c3-D9D878","partida_id":"esp32c3-D9D878-0021","datos":{"t":30,"motivo":"tiempo","ganador":"pajaro"}}]}
```

`GET /api/partidas?rango=semana&formato=csv` (cabecera `Content-Type: text/csv; charset=utf-8`, `Content-Disposition: attachment; filename="partidas_2026-12-07_2026-12-13.csv"`)

```csv
fecha,partida_id,escenario,duracion_s,duracion_real_s,motivo,ganador,valida,cazador,puntos_cazador,impactos,disparos,precision_pct,pajaro,puntos_pajaro,vidas_restantes,segundos_vivo,paquetes_mando_cazador,perdidos_mando_cazador,paquetes_mando_pajaro,perdidos_mando_pajaro
2026-12-12T15:34:56.000Z,esp32c3-D9D878-0003,bosque,60,60,tiempo,pajaro,true,ivan,0,0,0,0,lola,900,3,60,3150,0,0,0
```

El CSV lleva BOM UTF-8 (Excel lee bien las tildes) y neutraliza celdas que empiecen por `= + - @` para evitar inyección de fórmulas.

Error (`GET /api/partidas?desde=2026-13-45`): `400 {"error":"desde debe tener el formato YYYY-MM-DD (fecha real)"}`.

**Nota sobre tildes y mayúsculas.** El validador de `/api/partidas` quita las tildes del nombre pedido y convierte cada vocal y la `n` en una clase de caracteres (`a` → `[aAáÁàÀäÄâÂãÃ]`, `n` → `[nNñÑ]`...), escapando el resto de caracteres especiales; con esa expresión regular (`^...$`, flag `i`) MongoDB casa el nombre guardado tenga o no tilde. Probado: `jugador=Iván`, `ivan` e `IVÁN` devuelven las mismas 18 partidas, y `José` y `jose` las mismas 3.

### Ejemplos con curl

```bash
curl "http://localhost:1880/api/partidas?rango=dia"
curl "http://localhost:1880/api/partidas?desde=2026-12-01&hasta=2026-12-13&jugador=lola"
curl -OJ "http://localhost:1880/api/partidas?rango=mes&formato=csv"     # guarda partidas_<desde>_<hasta>.csv
curl "http://localhost:1880/api/ranking?papel=cazador&limite=5"
curl "http://localhost:1880/api/estadisticas?desde=2026-12-12&hasta=2026-12-12"
curl "http://localhost:1880/api/log?rango=dia&limite=50&tipo=impacto"
curl -i "http://localhost:1880/api/partidas?formato=xml"                 # 400 {"error":"formato debe ser json o csv"}
```

### Descargar el CSV desde el dashboard

Abrir `http://localhost:1880/dashboard/api-rest` (menú ☰ → **API REST**), en la tarjeta **"Partidas por la API REST de Node-RED"** elegir **Hoy / Semana / Mes / Todo** y pulsar **⬇ Descargar CSV**. Los botones "Ver JSON", "Ranking JSON" y "Log JSON" abren las otras respuestas. La tabla de estadísticas de esa misma tarjeta se rellena con un `fetch` a `/api/estadisticas?rango=...`, es decir, el propio dashboard consume la API REST.

## B) Node-RED consume la API REST de la consola (`GET /api/estado`)

Flujo en la pestaña: `inject` (cada 10 s y 3 s tras desplegar) → función "Preparar petición" → `http request` GET (timeout 3 s con `msg.requestTimeout`) → "Interpretar respuesta" → tarjeta del dashboard (`ui-template`). El botón **Leer ahora** de la tarjeta lanza una lectura inmediata.

- **La IP no va fija.** Tres `mqtt in` (`II16/juego/conexion`, `II16/juego/estado`, `II16/+/datos`) leen el campo `ip` / `IP` / `Wifi.IP` que ya publica la consola y lo guardan en el contexto de flujo `consola_ip`. Si todavía no se conoce, se usa la constante `IP_POR_DEFECTO = '192.168.150.152'` del nodo **Preparar petición** (comentada para poder cambiarla).
- **Si la consola no responde** (apagada, otra red, timeout de 3 s): el nodo `catch` marca "sin respuesta", la tarjeta pasa a rojo y sigue mostrando el último dato bueno con su hora. No se lanza ninguna excepción ni se detiene el flujo.
- La tarjeta muestra versión, fase, jugadores, mandos (conectado, versión, id), RSSI, heap, uptime, FOTA, navegadores y la hora de la última lectura.

Respuesta real de la consola (`curl http://192.168.150.152/api/estado`):

```json
{"consola":"esp32c3-D9D878","version":"4","fase":"fin","partida_id":"esp32c3-D9D878-0022","restante_s":0,
 "cazador":"Luis","pajaro":"José","escenario":"cielo","duracion_s":30,"vidas":3,"balas":5,
 "puntos_cazador":0,"puntos_pajaro":600,
 "mandos":{"cazador":{"conectado":true,"virtual":false,"version":4,"id":"esp32c3-DA1DF4"},
           "pajaro":{"conectado":true,"virtual":false,"version":4,"id":"esp32c3-D6FFBC"}},
 "fota":"inactiva","navegadores":1,"ip":"192.168.150.152","url":"http://192.168.150.152/",
 "rssi":-64,"heap":148460,"uptime_s":4051,"pendientes":0}
```

## Cómo importarlo

1. Node-RED → menú ☰ → **Import** → pegar o seleccionar [nodered/api_rest.json](nodered/api_rest.json) → importar como **nueva pestaña** → **Deploy**. (Si se importa el flujo completo [flujo_consola.json](../etapa07-base-de-datos/nodered/flujo_consola.json), la pestaña ya viene incluida.)
2. El JSON referencia por id los nodos de configuración del flujo principal: cliente MongoDB `c0501e0000000003`, broker MQTT `c0501e0000000002`, tema `c0501e0000000005` y dashboard `c0501e0000000004`. Si el Node-RED destino tiene otro nodo "Dashboard" (por ejemplo `My Dashboard`), abrir la página **API REST** (config de Dashboard 2.0) y elegirlo en el campo *Dashboard*. En el Node-RED del Docker se desplegó contra `2199050df5addad0`.
3. Requiere `node-red-contrib-mongodb4` y `@flowfuse/node-red-dashboard` (los mismos que el resto del proyecto). No lleva credenciales.
4. Ruta del dashboard: `/dashboard/api-rest`.

## Para la memoria

- Se ha incorporado la tecnología API REST en los dos sentidos: Node-RED actúa como servidor REST y como cliente REST, de modo que el sistema ya no depende solo de MQTT para intercambiar datos.
- Como servidor, Node-RED publica con nodos `http in` / `http response` los endpoints `GET /api/partidas`, `/api/ranking`, `/api/estadisticas` y `/api/log`, que consultan MongoDB, validan los parámetros (error 400 en JSON) y responden 503 si la base de datos no está disponible.
- `/api/partidas` admite filtros por rango de fechas y por jugador y puede devolver JSON o un CSV descargable (`Content-Disposition`), lo que permite analizar las partidas en Excel o en cualquier herramienta externa sin acceder a la base de datos.
- Como cliente, Node-RED hace cada 10 s un `GET /api/estado` a la consola ESP32 (timeout de 3 s) y muestra en el dashboard la versión, fase, RSSI, memoria libre, uptime y estado de los mandos; la IP de la consola no está fija sino que se aprende de los mensajes MQTT que la propia consola publica.
- La lectura REST es tolerante a fallos: si la consola no responde, el dashboard indica "sin respuesta" y conserva el último dato válido, y ambos canales (MQTT para eventos en tiempo real, REST para consultas bajo demanda) se complementan.
