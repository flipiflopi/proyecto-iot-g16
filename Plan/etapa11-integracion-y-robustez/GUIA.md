# Etapa 11 — Integración y robustez

> **Estado: en pruebas 🟡.** 10/12/2026: primera sesión con la consola real y el mando del cazador. 12-13/12/2026: las 3 placas en casa: partidas con los dos mandos, vibraciones, **FOTA (H)** y **Telegram (F)** superados ([resultados](#resultados)). Faltan G (robustez) e I.
> Esta guía es la **hoja de pruebas del día de las placas**: en orden, con lo que hay que ver en cada paso y dónde apuntarlo.
> Lo que se apunte aquí va a la memoria (apartados 6.2 y 6.4 de [MEMORIA.md](../etapa12-memoria-y-defensa/MEMORIA.md)).

## Objetivo
Juntar todo con los sensores reales y comprobar que aguanta los fallos: varias partidas seguidas sin problemas y el sistema se recupera solo.

## Orden del día (≈ 3-4 h)
| Bloque | Qué | Tiempo | Necesita |
|---|---|---|---|
| **0** | Preparación (en casa o al llegar, **antes** de sacar las placas) | 30 min | PC |
| **A** | IMU del pájaro: calibrarla y pegar sus offsets (etapa 3) | 20 min | 1 mando |
| **B** | Consola sola con el ratón (etapa 6, paso 1) | 15 min | consola |
| **C** | Consola + 2 mandos: jugar (etapas 3-04 y 6) | 30 min | las 3 |
| **D** | Node-RED, MongoDB y dashboards con la consola real (etapa 7) | 20 min | las 3 + PC |
| **E** | Topics de cada placa (etapa 5) | 15 min | las 3 + PC |
| **F** | Telegram de verdad (etapa 8) | 15 min | las 3 + PC + móvil |
| **G** | Pruebas de fallo (robustez) | 40 min | todo |
| **H** | FOTA real de las 3 placas (etapa 9) | 30 min | todo |
| **I** | Varias partidas seguidas, autonomía y vídeo | 30 min | todo |

Si hay poco tiempo: **A → B → C → D → G** es lo imprescindible. E, F y H se pueden hacer otro día.
Repartíos: una persona con el PC (Node-RED, MQTT Explorer, Telegram), otra con la consola y el monitor serie, y otra con los mandos.

---

## 0 · Preparación (sin placas)
- [ ] `git pull`. Arduino IDE con el core **esp32 3.3.x** y las librerías: *ESP Async WebServer* y *Async TCP* (de **ESP32Async**), *PubSubClient*, *ArduinoJson* 7 y *MPU6050* (Electronic Cats).
      Si da errores de ruta larga: copiad `Consola` y `MandoConsola` a `Documentos\Arduino\`.
- [ ] **Hotspot del móvil** a 2,4 GHz, WPA2-Personal. Conectad el PC y apuntad su **IP** en el hotspot (`ipconfig` → *Dirección IPv4*).
- [ ] `Consola/secrets.h` (copia de `secrets.example.h`): WiFi del hotspot; `MQTT_SERVER` = **IP del PC** (Mosquitto del Docker) para empezar
      (el broker de la universidad, después, si da tiempo); `FOTA_URL "http://<IP del PC>:8000/II16"`.
- [ ] `MandoConsola/secrets.h` (copia de su `secrets.example.h`): la misma WiFi y la misma `FOTA_URL`.
- [ ] Compilad (✓ Verificar) `Consola` y `MandoConsola` una vez para que el día no se pierda tiempo: tardan varios minutos.
- [ ] Docker Desktop abierto; Node-RED con `flujo_consola.json` importado y desplegado; `http://localhost:1880/dashboard/partida` se abre.
- [ ] **MQTT Explorer** conectado al broker, suscrito a `II16/#`.
- [ ] Si se hace el bloque F: bot y canal creados y el token puesto en Node-RED ([guía de la etapa 8](../etapa08-telegram/GUIA.md#montarlo)).
- [ ] **Firewall de Windows:** cuando pregunte por Docker/Python, permitid las redes **privadas** (si no, la consola no llega al broker ni al servidor FOTA).

## A · IMU del pájaro (etapa 3, prueba 02)
La del cazador ya está calibrada; la del pájaro (**IMU «P»**, sin correa negra) no.
1. Subid `LecturaDMP` a un mando con la IMU P, placa **plana, chip hacia arriba, quieta**; esperad ~15 s y escribid `a`.
2. Copiad la línea `{ ... },` que sale en la **fila 2** de `OFFSETS_IMU` de **`MandoConsola.ino`** (y en `LecturaDMP.ino` y `MandoIMU.ino`). Commit.
3. Si da tiempo, la deriva: `d`, 5-10 min quieta, `d` otra vez.
- [ ] Anotad en la tabla de resultados: `WHO_AM_I`, offsets, deriva, asentamiento.

## B · Consola sola, con el ratón (etapa 6, paso 1)
1. Subid `Consola.ino` a la placa base. Monitor serie a 115200.
   LED: **morado** conectando → **azul** lista. **Rojo** = no conecta a la WiFi (SSID/clave, 2,4 GHz).
2. Sale la **IP** de la consola. En el PC: `http://<IP>/?virtual=1`.
   Ratón = mira (clic = disparar, **R** = recargar); flechas/WASD = pájaro; espacio = turbo.
3. Serie: `i` iniciar, `p` parar, `s` estado. O el botón BOOT.
- [ ] Partida completa: cuenta atrás (amarillo) → jugando (verde) → fin (naranja/celeste). En el serie: `[PARTIDA] ... terminada -> resultado enviado`.

## C · Consola + 2 mandos (etapas 3-04 y 6, paso 2)
1. Subid `MandoConsola.ino` con `ID_MANDO 1` (cazador, IMU C) y con `ID_MANDO 2` (pájaro, IMU P). `SENSOR_SIMULADO 0`.
2. Consola encendida primero. Mandos **quietos sobre la mesa**: amarillo (calibra) → azul (busca) → amarillo (~10 s) → **verde** + 2 vibraciones.
3. `http://<IP>/` (sin `?virtual`): «Mandos: cazador ✔ pájaro ✔».
4. Comprobad:
   - [ ] La mira sigue a la mano del cazador y el pájaro a la inclinación del suyo. **Si un eje va al revés**: signos en la [prueba 04 de la etapa 3](../etapa03-punteria-con-imu/GUIA.md).
   - [ ] Disparo con el gatillo; impacto → vibran los dos (corta el cazador, larga el pájaro).
   - [ ] Recarga apuntando al suelo 1 s; cargador vacío → 2 pulsos.
   - [ ] Turbo del pájaro: LED rojo mientras recarga, verde cuando está listo.
   - [ ] «Te están apuntando»: vibración suave en el pájaro.
   - [ ] Fin: vibración triple en los dos y LED de la consola con el ganador.
   - [ ] Recentrar: apuntar al centro y mantener el gatillo 2 s.
5. **Ajustar jugando** desde el dashboard «Partida» (sin recompilar): sensibilidad, velocidad del pájaro, radio. Apuntad los valores que queden bien.
6. Al terminar, el JSON del resultado (en el serie de la consola, o en MongoDB, campo `mandos`) trae los **paquetes recibidos y perdidos** de cada mando: apuntadlos.

## D · Node-RED y MongoDB con la consola real (etapa 7)
1. Dashboard «Partida»: elegid cazador y pájaro → *Enviar a la consola* → **Iniciar**. A la derecha se ve la consola en directo.
2. Al terminar: la partida aparece en «Ranking» y en el serie de la consola sale el **ack** (se borra de la flash).
- [ ] Partida en el ranking, con los jugadores y puntos que se vieron en la pantalla.
- [ ] Parar una partida a mano: sale en gris y no cuenta.

## E · Topics de cada placa (etapa 5)
En MQTT Explorer, `II16/#`:
- [ ] 3 `conexion` retenidos con `online:true` (los de los mandos con `"via"`) y sus `datos`.
- [ ] Apagar un mando → a los 3 s su `conexion` pasa a `online:false`; al encenderlo vuelve a `true`.
- [ ] Publicar `II16/all/config` `{"envia":10}` → `datos` cada 10 s. (Dejadlo luego en 300.)
- [ ] Publicar `II16/<CHIPID del cazador>/orden` `{"orden":"vibrar","patron":"triple"}` → vibra.

## F · Telegram (etapa 8)
- [x] `/estado` y `/placas` muestran las 3 placas con su versión.
- [x] `/partida Ana Luis 30` configura y empieza; al acabar, el resultado llega al **canal**.
- [x] `/vibrar cazador triple` y `/led pajaro rojo` funcionan en los mandos de verdad.
- [x] Desenchufar la consola → el canal avisa «consola desconectada» (tarda lo que el LWT, ~20 s); al volver, «en línea».

## G · Pruebas de fallo (robustez)
Para cada una: haced el fallo **durante una partida** (salvo que diga otra cosa), mirad qué pasa y apuntadlo en la tabla de abajo.

| # | Fallo | Cómo provocarlo | Qué debería pasar |
|---|---|---|---|
| G1 | **Mando apagado** | Desenchufar el powerbank del pájaro jugando | La página lo pone gris y quieto; evento `mando_desconectado`; en MQTT `online:false` a los 3 s; Telegram avisa en el canal. Al encenderlo vuelve solo (sin reiniciar nada) y la partida sigue |
| G2 | **Consola reiniciada** | Botón RST de la consola jugando | Los mandos dejan de recibir confirmación, buscan la consola y vuelven solos (azul → verde). La partida en curso se pierde (no estaba terminada); la consola vuelve a «esperando» |
| G3 | **Broker / Node-RED caído** | `docker stop` del Mosquitto (o de Node-RED) y jugar una partida entera | La partida se juega igual. El resultado se queda en la flash (`s` en el serie: `"pendientes":1`). Al arrancar el broker otra vez, se envía solo y aparece **una vez** en el ranking |
| G4 | **Resultado pendiente + reinicio** | Como G3, pero antes de arrancar el broker pulsad RST en la consola | Tras el reinicio la partida sigue pendiente y se envía al volver el broker (no se pierde) |
| G5 | **WiFi caída** | Apagar el hotspot 30 s jugando y volver a encenderlo | El juego y los mandos (ESP-NOW) pueden dar tirones mientras la consola busca la WiFi. Al volver: la consola reconecta WiFi y MQTT sola; si el canal ha cambiado, los mandos la vuelven a buscar. **Apuntad qué pasa de verdad** |
| G6 | **IMU desconectada** | Con el mando **apagado**, soltar un cable de la IMU y encenderlo | LED rojo y «ERROR: la IMU no responde» en el serie; no envía basura. (Soltarla en marcha: opcional, apuntad qué hace) |
| G7 | **Página cerrada / varias pantallas** | Cerrar el navegador jugando; abrir la página en el PC y en un móvil a la vez | La partida no se entera; las dos pantallas ven lo mismo |
| G8 | **Mandos de otros grupos** | (si hay más grupos en el laboratorio) | No interfieren: la consola ignora los paquetes con otro número mágico |
| G9 | **Temporizadores (consola v5)** | Publicar `{"envia":10}` en `II16/esp32c3-D9D878/config` (desde Node-RED) y, al acabar, `{"envia":300}` | Llega un `datos` de la consola enseguida y luego uno cada 10 s (temporizador `xTimer` con `xTimerChangePeriod`); en el serie `[NODOS] ... datos cada 10 s`. Con `300` vuelve a cada 5 min |

## H · FOTA real (etapa 9)
Seguid [«Probarlo en las placas» de la etapa 9](../etapa09-fota/GUIA.md#probarlo-en-las-placas-servidor-en-el-pc). Resumen:
1. Las 3 placas en v1 por USB (`/estado` o `s`).
2. Cambiad algo visible (p. ej. un color del LED) y `python preparar_version.py 2` en `Plan/etapa09-fota/servidor/`.
3. `python -m http.server 8000` en `servidor/`.
4. `/actualizar` (o BOOT de la consola 2 s, o `u`): mandos en **blanco** → se reinician → luego la consola. `/estado` = v2 en las tres.
- [x] Apuntad cuánto tarda cada placa (12/12: consola ~20 s, cada mando ~22-25 s).
- [x] Fallos: servidor parado → `0 actualizados, 3 errores` y las placas siguen con su versión. (Con partida en marcha: sin probar.)

## I · Varias partidas seguidas, autonomía y vídeo
- [ ] **5 partidas seguidas** sin reiniciar nada (alternando papeles). Todas en el ranking.
- [ ] **Desvío de la mira** tras 60 s jugando (apuntad al centro al acabar: ¿cuántos grados se ha ido?).
- [ ] **Autonomía:** hora de encendido de los mandos con el powerbank y, al final del día, si siguen.
- [ ] **Grabad el vídeo de la demo** (pantalla + manos + mandos vibrando) por si algo falla el día de la defensa.

---

## Resultados

### Sesión 1 · 10/12/2026 (laboratorio y después en casa) · PC servidor: Miguel
Primera prueba con la **consola real** (`esp32c3-D9D878`) y el **mando del cazador** (MAC `58:CF:79:D6:FF:BC`) contra el servidor
(Node-RED + MongoDB en Docker), con el **broker de la universidad** `iot.ac.uma.es:1883` (usuario `II16`).
Datos sacados de MongoDB (`partidas` y `log_eventos`, base `II16_pruebas`). Horas en hora local.

**Red**
- **`infind` sí ha funcionado** con la consola (en la etapa 2 no conectaba): IP `10.10.10.24`, conectada al broker de la universidad a las 15:38.
  PC servidor en `infind`: `10.10.10.28`.
- Al acabar la clase se pasó al **hotspot del móvil** (`mercadona`) **manteniendo el broker de la universidad** por los datos del móvil:
  consola `10.26.59.201`, PC servidor `10.26.59.182`. Node-RED se reconectó solo; en el PC no hubo que cambiar nada.
  Las dos partidas se jugaron así.

**Partidas** (iniciadas desde el dashboard «Partida», guardadas en MongoDB y en el ranking, con su `ack`)

| Partida | Hora | Duración | Ganador | Cazador | Pájaro | Paquetes del cazador |
|---|---|---|---|---|---|---|
| `esp32c3-D9D878-0001` | 16:13 | 60 s, por tiempo | Pájaro | 0 puntos · 0 impactos / 3 disparos | 900 puntos · 3 vidas | 3064 recibidos, **0 perdidos** |
| `esp32c3-D9D878-0002` | 16:22 | por muerte del pájaro | Cazador | 234 puntos · 3 impactos / 8 disparos | 482 puntos · 0 vidas | 2558 recibidos, **0 perdidos** |

Las puntuaciones cuadran con las reglas: el pájaro que aguanta 60 s con 3 vidas suma 10 × 60 + 100 × 3 = 900, y el que muere en el s 48,2 suma 482.
El **mando del pájaro no estaba conectado** en ninguna de las dos (0 paquetes, sin MAC).

**Comprobación de la base de datos** (después de la sesión):
- Las 2 partidas están **completas** (los 18 campos: jugadores, puntos, impactos con su segundo, disparos, precisión, recargas, vidas, ganador, motivo, config, mandos) y **sin duplicados**.
- Cuadran con el log: 11 eventos `disparo` (3 + 8), 3 `impacto` (en los s 12,36, 14,26 y 48,16), 1 `recarga`, 2 `sin_balas`, 2 `fin` y 2 `partida_guardada` (las dos confirmadas a la consola).
- Puntos del cazador en la 2.ª: 79 + 76 + 20 por los impactos + 59 de bonus = **234**, como guardó la consola. Precisión 3/8 = 38 %.
- Los jugadores «Cazador» y «Pájaro» se dieron de alta solos: la consola usó los nombres de su flash porque no se envió una config desde el dashboard. La próxima vez, elegir los nombres y pulsar *Enviar a la consola* antes de *Iniciar*.
- `II16_pruebas` también tiene las 25 partidas de las pruebas con el simulador, y salen en el ranking. Para la demo, mejor usar una base de datos limpia (cambiando el nombre en el nodo de MongoDB) o borrar las de prueba.

| Dato | Valor | Notas |
|---|---|---|
| Fecha / quién | 10/12/2026 · Miguel (PC servidor) | Consola y mando del cazador: compañeros |
| IMU P: `WHO_AM_I`, offsets | ⬜ | Pendiente (mando del pájaro sin probar) |
| IMU P: deriva del yaw / asentamiento | ⬜ | |
| Paquetes perdidos (cazador / pájaro) | **0 %** / ⬜ | 3064 y 2558 paquetes del cazador sin ninguna pérdida |
| Ajustes que quedan bien (sensibilidad, velocidad, radio) | ⬜ | |
| Desvío de la mira tras 60 s | ⬜ | |
| Partidas seguidas sin fallos | 2 | Las dos guardadas bien |
| Autonomía de los mandos | ⬜ | |
| FOTA: tiempo por placa | ⬜ | Ver H |
| Uso de memoria (consola / mando) | 93 % / 77 % | Ya medido al compilar |

| Prueba | ✅ / ❌ | Qué pasó |
|---|---|---|
| B Consola sola | ✅ | Conecta a la WiFi (`infind` y hotspot) y al broker de la universidad |
| C Con los mandos | 🟡 | Con el cazador: se empareja, juega y vibra; 0 paquetes perdidos. Falta el pájaro |
| D Node-RED / MongoDB | ✅ | 2 partidas desde el dashboard → MongoDB → ranking, con `ack`. Log de eventos completo (conexión, fases, órdenes, mandos) |
| E Topics de placa | ⬜ | Sin comprobar |
| F Telegram | ⬜ | Lo prepara otro compañero |
| G1 Mando apagado | 🟡 | El cazador se desconectó y volvió solo varias veces (eventos `mando_desconectado` / `mando_conectado`, 4-13 s) |
| G2 Consola reiniciada | 🟡 | 7 arranques de la consola (subidas de código y cambio de red): Node-RED marca la desconexión (LWT) y la reconexión cada vez |
| G3 Broker caído | ⬜ | Con el broker de la universidad no se puede parar: se probará parando Node-RED (`docker stop iot-docker-nodered-1`, partida corta, `docker start`). Comprueba también el temporizador de reintento del resultado (cada 5 s) de la consola v5 |
| G4 Pendiente + reinicio | ⬜ | |
| G5 WiFi caída | 🟡 | Cambio de `infind` al hotspot: la consola se reconectó al broker y Node-RED también, sin tocar nada en el PC |
| G6 IMU desconectada | ⬜ | |
| G7 Varias pantallas | ✅ | Dos navegadores a la vez (PC de Iván y de Miguel), ver abajo |
| G8 Otros grupos | ⬜ | |
| G9 Temporizadores | ⬜ | El de estado (1 s jugando / 5 s fuera) ya probado el 13/12; falta el cambio de `envia` por MQTT |
| H FOTA | ❌ | La comprobación al arrancar da «no se pudo leer la versión del servidor» y **ninguna petición llegó al servidor del PC**: la `FOTA_URL` de la consola no apunta a él. Además falta preparar la v2 |

**Problemas encontrados y soluciones** (para la memoria):
- **IP del PC servidor:** `ipconfig` enseña varias IPv4. La buena es la del adaptador **Wi-Fi**; la `172.19.160.1` es la red virtual de WSL/Docker y desde el hotspot no se ve.
- **Firewall de Windows:** al marcar la red como *privada* y cancelar el aviso de Python, Windows creó reglas que **bloqueaban** Python, y Docker solo tenía permiso en redes *públicas*.
  Solución (PowerShell como administrador):
  `Set-NetFirewallRule -DisplayName "python.exe" -Action Allow` y `Set-NetFirewallRule -DisplayName "com.docker.backend.exe" -Profile Private,Public`.
- **Mensajes retenidos del simulador** (`esp32c3-SIM007`) en el Mosquitto local: habrían salido como placas fantasma. Se borraron publicando un mensaje vacío retenido en cada topic.
- **Paso al broker de la universidad:** solo hubo que cambiar el nodo «Broker de la consola» de Node-RED (servidor `iot.ac.uma.es`, 1883, usuario `II16` y la contraseña en *Security*). La contraseña queda en las credenciales de Node-RED, no en el flujo.
  Antes de hacer Deploy en el editor hay que recargar la página si el flujo se ha cambiado desde fuera.
- **MQTT Explorer** no estaba instalado: `winget install --id thomasnordquist.MQTT-Explorer -e`. Conexión: `iot.ac.uma.es`, 1883, usuario `II16`, topic `II16/#`.
- **FOTA:** pendiente. Poner en el `secrets.h` de la consola y de los mandos `FOTA_URL "http://<IP Wi-Fi del PC servidor>:8000/II16"` (la IP cambia con la red),
  `python preparar_version.py 2` y comprobar que en la terminal del servidor aparecen los `GET /II16/...`.
- **G3/G4 con el broker de la universidad:** no se puede parar el broker; se prueba lo mismo con `docker stop iot-docker-nodered-1` durante la partida y `docker start iot-docker-nodered-1` después
  (la partida tiene que quedar pendiente en la flash de la consola y guardarse una sola vez al volver Node-RED).

#### Lo de las placas (Iván)
Consola y mando del cazador con su monitor serie. Completa las tablas de arriba:

| Dato / prueba | Valor | Notas |
|---|---|---|
| Placas | Consola = `58:CF:79:D9:D8:78` (`esp32c3-D9D878`) · Cazador = `58:CF:79:D6:FF:BC` (`esp32c3-D6FFBC`) | Papeles cambiados, ver problema 1 |
| IMU C (cazador) | `WHO_AM_I = 0x68`, **100 lecturas/s**, offsets de siempre | Calibra el giro, se recentra solo a los 10 s |
| IMU P (pájaro) | `0x68` · `{ -1044, -5477, 2870, 17, -52, 18 }` provisionales → **13/12, ya soldada: `{ -1138, -5513, 2814, 8, -48, 28 }`** | Tras la `a`, pitch y roll en 0,0° sobre la mesa; yaw estable (≈1° en los primeros minutos) |
| Envío del cazador | ~251 confirmados cada 5 s (50 Hz), **0 sin ACK** | Solo hubo pérdidas cuando el hotspot cambió de canal (G5) |
| Primera compilación | ~10 min por sketch | El núcleo del ESP32 se compila entero la primera vez; las siguientes, mucho menos |
| C · mira, recarga, recentrado | ✅ / ⚠️ | La mira se mueve bien antes y durante la partida; la recarga funciona pero descoloca la mira (problema 9); gatillo 2 s = recentrado ✅ |
| E · `conexion` del cazador | ✅ (tras arreglo) | Salía online/OFFLINE sin parar (problema 4); con el arreglo, `online` una sola vez |
| F · Telegram | ✅ | Las consultas funcionan (lo probó David, lo documenta él) |
| G5 · WiFi caída (sola, con el hotspot) | ✅ | `[WIFI] Conexión perdida` → `Reconectada (canal 10)` + MQTT OK. El cazador perdió la consola unos segundos («La base no responde»), la buscó y siguió solo |
| G6 · IMU suelta **en marcha** | ⚠️ | El mando sigue conectado pero con `IMU 0 lecturas/s` y la mira congelada; **no se recupera sin RESET**. Al arrancar con la IMU bien vuelve a ir |
| G7 · Varias pantallas | ✅ | Dos navegadores a la vez (PC de Iván y de Miguel) |

**Problemas de las placas y soluciones:**
1. **El I2C de la placa del pájaro no funciona.** `WHO_AM_I = 0x00` y el escáner no encuentra nada en ningún pin, con dos IMUs y varios cables; las mismas IMUs dan `0x68` en otra placa. **Solución:** se cambian los papeles: esa placa hace de **consola** (no usa I2C) y la que era consola, con otra IMU, hace de pájaro. Esa IMU dio `0x68` de forma intermitente al principio (contacto flojo): soldar.
2. **Clave de `infind`:** la que teníamos era la del **usuario MQTT** del ejemplo de clase, no la de la WiFi; con ella la consola se quedaba en `wifi:Set status to INIT`. Con la buena conecta. Las claves solo van en `secrets.h` (no se sube).
3. **La consola se reiniciaba en bucle** al arrancar: `assert failed: xQueueSemaphoreTake queue.c:1709 (( pxQueue ))`. `setup()` llama a `Web::fijarConfig()` antes de `Web::iniciar()`, que era quien creaba el cerrojo (mutex): se usaba sin existir. **Solución** (`Consola/web.cpp`): el cerrojo se crea al primer uso (`asegurarCerrojo()`).
4. **El cazador salía online/OFFLINE sin parar** en el serie y en MQTT (y alguna vez «Cazador DESCONECTADO», parte de los `mando_desconectado` de G1), aunque llegaban todos los paquetes. La consola toma `ahora = millis()` al principio de la vuelta y el paquete ESP-NOW puede llegar justo después: `tUltimo > ahora` y la resta sin signo `ahora - tUltimo` daba ~4.000 millones → «perdido». **Solución** (`Consola/mandos.cpp` y `nodos.cpp`): comparar con signo, `(int32_t)(ahora - t) < LIMITE`. Comprobado en la placa.
5. **Basura en el monitor serie** del mando: estaba a otra velocidad; va a **115200**.
6. **`config.h: No such file`** al pegar el código en un sketch nuevo: los sketches de varios ficheros se abren desde su carpeta del repo (Archivo → Abrir).
7. **El hotspot del móvil cambia de canal** (del 11 al 10) y corta un momento la WiFi; consola y mando se recuperan solos en unos segundos. Mejor un router, o el hotspot fijo en 2,4 GHz y el móvil quieto.
8. **La IMU no se recupera si se suelta en marcha** (G6): el mando solo la prepara al arrancar. **Arreglado en el código el 12/12** (el mando reinicia el I2C y el DMP cada ~1 s hasta que vuelve); sin repetir la prueba G6 con la placa.
9. **Al recargar, la mira se descoloca.** La recarga pide apuntar al suelo (`pitch < -60°`, 1 s). Cerca de la vertical los ángulos de Euler se vuelven inestables (el yaw salta) y, al volver, la mira quedaba desviada a un lado; manteniendo el gatillo 2 s se recentra. **Arreglado en el código el 12/12:** recarga a -45° y mira congelada mientras tanto (`RECARGA_PITCH_GRADOS`, `MIRA_CONGELA_PITCH`); falta explicarlo en el manual de usuario si no está.

### 12-13/12/2026 — las 3 placas en casa (router `ALFIL_PISOS`, Node-RED en Docker en el PC de Iván)
| Prueba | Resultado | Notas |
|---|---|---|
| C · consola + 2 mandos | ✅ | Partidas completas, 3150 paquetes por mando y **0 perdidos**; resultados guardados en MongoDB |
| Pájaro: ejes y recentrado | ✅ | Ejes de inclinación cambiados (estaban cruzados); turbo mantenido 2 s = recentrar y **el pájaro vuelve al centro** |
| Vibraciones | ✅ | Pulsos de 120-500 ms, golpe a tope al arrancar los suaves y prioridades (el «te apuntan» ya no corta el impacto) |
| H · FOTA | ✅ | BOOT/`u`: consola v2→v3 (~20 s) y mandos v1→v3 (~22-25 s). Por Telegram (`/actualizar`): mandos v3→v4. Servidor parado: `0 actualizados, 3 errores` y todo sigue igual |
| F · Telegram con las placas | ✅ | `/estado`, `/placas`, `/vibrar`, `/led`, `/partida` (resultado en el canal), aviso de consola desconectada / en línea y `/actualizar` contando cada paso |

**Problemas y soluciones:**
10. **«Esperando datos de la consola» / «Sin conexión»** en la web: la consola conectaba a 8,5 dBm y el router apenas la oía (ping al 100 % perdido). **Solución:** sube a 15 dBm tras conectar (`TX_POTENCIA_CONECTADO` en `config.h`), y a la web se mandan 25 fotogramas/s en vez de 50 (`WEB_CADA_N`). Tras subir el firmware hay que desenchufar y enchufar la placa.
11. **La FOTA de los mandos fallaba** (`fallo la descarga en el mando`): el mismo problema, a 8,5 dBm. **Solución:** el mando también sube a 15 dBm al conectarse para la FOTA. Ese arreglo hay que subirlo una vez por cable (la versión vieja no puede descargarlo).
12. **Un `/actualizar` falló en el cazador** (WiFi bien a -72 dBm, pero la primera petición no llegó al servidor); al repetirlo fue bien. **Solución:** el mando reintenta 3 veces leer la versión.
13. **El bot no publicaba en el canal:** `403 Forbidden: bot is not a member of the channel chat`. Hay que añadir `@cazador_pajaro_bot` como **administrador** del canal con permiso para publicar.
14. **Respuestas dobles del bot** («no tienes permiso» + la respuesta buena): el bot estaba en dos Node-RED con el mismo token. Solo uno a la vez.
15. **El pájaro se quedó colgado una vez con el motor vibrando** (sin salida por serie; un reset lo arregló). No se repitió con el registro puesto; si vuelve a pasar, mirar la alimentación del módulo de vibración (mejor a 5V que a 3V3).
16. Al arrancar, la consola solo comprueba **su** versión; los mandos se actualizan con BOOT 2 s, `u`, `/actualizar` o la comprobación periódica. Por cable siempre quedan en v1.

### Siguiente sesión (resumen; la lista única está en el [README](../../README.md#pendiente-para-la-entrega-2012))
- Bloque G (robustez, G1-G9): **G3, G4, G6 y G7 sin hacer; G1, G2 y G5 parciales**. G3 y G9 prueban además los temporizadores FreeRTOS de la consola v5.
- Bloque I: 5 partidas seguidas, autonomía con powerbank y vídeo de la demo.
- Cazador: `WHO_AM_I = 0x00` a ratos (se recupera solo): repasar las soldaduras de SDA/SCL.
- Pájaro: si vuelve a colgarse con la vibración encendida, alimentar el módulo de vibración a 5V.

## Terminada cuando
Varias partidas seguidas sin fallos, las partidas en MongoDB y el sistema se recupera solo de los fallos probados (G1-G9).
