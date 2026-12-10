# Etapa 11 — Integración y robustez

> **Estado: en pruebas 🟠.** Primera sesión con placas el **10/12**: consola + cazador jugando, con Node-RED y Telegram (resultados abajo). Falta el pájaro (cuando esté soldado), G1-G4 y H.
> Todo lo de las etapas 5 a 9 estaba hecho y probado **sin placas** (con la consola simulada).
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
- [ ] `/estado` y `/placas` muestran las 3 placas con su versión.
- [ ] `/partida Ana Luis 30` configura y empieza; al acabar, el resultado llega al **canal**.
- [ ] `/vibrar cazador triple` y `/led pajaro rojo` funcionan en los mandos de verdad.
- [ ] Desenchufar la consola → el canal avisa «consola desconectada» (tarda lo que el LWT, ~20 s); al volver, «en línea».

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

## H · FOTA real (etapa 9)
Seguid [«Probarlo en las placas» de la etapa 9](../etapa09-fota/GUIA.md#probarlo-en-las-placas-servidor-en-el-pc). Resumen:
1. Las 3 placas en v1 por USB (`/estado` o `s`).
2. Cambiad algo visible (p. ej. un color del LED) y `python preparar_version.py 2` en `Plan/etapa09-fota/servidor/`.
3. `python -m http.server 8000` en `servidor/`.
4. `/actualizar` (o BOOT de la consola 2 s, o `u`): mandos en **blanco** → se reinician → luego la consola. `/estado` = v2 en las tres.
- [ ] Apuntad cuánto tarda cada placa.
- [ ] Fallos: servidor parado, partida en marcha → avisa y se sigue jugando con la versión que había.

## I · Varias partidas seguidas, autonomía y vídeo
- [ ] **5 partidas seguidas** sin reiniciar nada (alternando papeles). Todas en el ranking.
- [ ] **Desvío de la mira** tras 60 s jugando (apuntad al centro al acabar: ¿cuántos grados se ha ido?).
- [ ] **Autonomía:** hora de encendido de los mandos con el powerbank y, al final del día, si siguen.
- [ ] **Grabad el vídeo de la demo** (pantalla + manos + mandos vibrando) por si algo falla el día de la defensa.

---

## Resultados (rellenar el día de la prueba)
| Dato | Valor | Notas |
|---|---|---|
### Sesión 1 — 10/12/2026 (laboratorio)
Iván con las placas; Miguel con Node-RED, MongoDB y el dashboard en su PC; David con Telegram (lo suyo lo documentan ellos).
Broker: el de la universidad (`iot.ac.uma.es`, usuario II16). WiFi: primero la del laboratorio (`infind`) y después, al cambiar de clase, el hotspot `mercadona`.

| Dato | Valor | Notas |
|---|---|---|
| Fecha / quién | 10/12/2026 · Iván (placas) | Miguel: Node-RED/MongoDB · David: Telegram |
| Placas | Consola = MAC `58:CF:79:D9:D8:78` (`esp32c3-D9D878`) · Cazador = `58:CF:79:D6:FF:BC` (`esp32c3-D6FFBC`) | Papeles cambiados, ver problema 1 |
| IMU P: `WHO_AM_I`, offsets | `0x68` · `{ -1044, -5477, 2870, 17, -52, 18 }` **provisionales** | Se recalibra cuando esté todo soldado; por eso aún no se suben al repo |
| IMU P: deriva del yaw / asentamiento | pendiente | Con la recalibración |
| IMU C (cazador) | `0x68`, 100 lecturas/s, offsets de siempre | Funciona |
| Paquetes perdidos (cazador / pájaro) | 0 % / — | ~251 confirmados cada 5 s (50 Hz) con la WiFi estable; solo se pierden cuando el hotspot cambia de canal (G5) |
| Ajustes que quedan bien (sensibilidad, velocidad, radio) | por defecto (sensibilidad 8) | La mira se movía bien; sin ajustar todavía |
| Desvío de la mira tras 60 s | — | Ver problema 9 (recarga) |
| Partidas seguidas sin fallos | 1 /5 | Solo con el cazador |
| Autonomía de los mandos | — | Con USB todo el rato |
| FOTA: tiempo por placa | — | No probado: no había servidor FOTA (la consola avisa `no se pudo leer la version del servidor` y sigue) |
| Uso de memoria (consola / mando) | 93 % / 77 % | Ya medido al compilar |
| Primera compilación | ~10 min por sketch | El núcleo del ESP32 se compila entero la primera vez; las siguientes tardan mucho menos |

| Prueba | ✅ / ❌ | Qué pasó |
|---|---|---|
| B Consola sola | ✅ | Tras arreglar el reinicio en bucle (problema 3). Web en `http://<IP>/`, API `/api/estado` responde, MQTT conectado |
| C Con los mandos | ✅ (solo cazador) | El cazador encuentra la consola sola (canal 11 y luego 10). La mira se mueve antes y durante la partida, recarga, recentrado con el gatillo 2 s. Pájaro pendiente |
| D Node-RED / MongoDB | 🟡 | El dashboard de Miguel ve la consola y la orden **Iniciar** llega (`[MQTT] Orden: iniciar (dashboard)`). Resto: lo documenta Miguel |
| E Topics de placa | 🟡 | La consola publica la `conexion` del cazador en su nombre; salía online/OFFLINE sin parar (problema 4, arreglado) |
| F Telegram | 🟡 | Las consultas funcionan (probado por David, lo documenta él) |
| G1 Mando apagado | | |
| G2 Consola reiniciada | | |
| G3 Broker caído | | |
| G4 Pendiente + reinicio | | |
| G5 WiFi caída | ✅ (sin provocarla) | Pasó sola con el hotspot: `[WIFI] Conexión perdida` → `Reconectada (canal 10)` + MQTT OK. El cazador perdió la consola unos segundos («La base no responde»), la volvió a buscar y siguió solo |
| G6 IMU desconectada | ⚠️ | Si se suelta **en marcha**, el mando sigue conectado pero con `IMU 0 lecturas/s` y la mira congelada; **no se recupera sin RESET**. Al arrancar con la IMU bien: `WHO_AM_I = 0x68` y vuelve a ir |
| G7 Varias pantallas | ✅ | Dos navegadores a la vez (PC de Iván y de Miguel) |
| G8 Otros grupos | | |
| H FOTA | | |

**Problemas encontrados y soluciones** (para la memoria):
1. **El I2C de la placa del pájaro no funciona.** `WHO_AM_I = 0x00` y el escáner no encuentra nada en ningún pin, con dos IMUs y varios cables; las mismas IMUs dan `0x68` en otra placa. **Solución:** se cambian los papeles: esa placa hace de **consola** (no usa I2C) y la que era consola, con otra IMU, hace de pájaro. Ojo: esa IMU dio `0x68` de forma intermitente al principio (contacto flojo): soldar.
2. **WiFi del laboratorio:** la clave de `infind` que teníamos era la del **usuario MQTT** del ejemplo de clase, no la de la WiFi; con ella la consola se quedaba en `wifi:Set status to INIT`. Con la clave buena conecta. Las claves solo van en `secrets.h` (no se sube).
3. **La consola se reiniciaba en bucle** al arrancar: `assert failed: xQueueSemaphoreTake queue.c:1709 (( pxQueue ))`. `setup()` llama a `Web::fijarConfig()` antes de `Web::iniciar()`, que era quien creaba el cerrojo (mutex): se usaba sin existir. **Solución** (`Consola/web.cpp`): el cerrojo se crea al primer uso (`asegurarCerrojo()`), en cualquier orden.
4. **El cazador salía online/OFFLINE sin parar** en el serie y en MQTT (y alguna vez «Cazador DESCONECTADO»), aunque llegaban todos los paquetes. La consola toma `ahora = millis()` al principio de la vuelta y el paquete de ESP-NOW puede llegar justo después: `tUltimo > ahora` y la resta sin signo `ahora - tUltimo` daba ~4.000 millones → «perdido». **Solución** (`Consola/mandos.cpp` y `nodos.cpp`): comparar con signo, `(int32_t)(ahora - t) < LIMITE`. Comprobado: tras subirlo sale `online` una sola vez.
5. **Basura en el monitor serie** del mando: estaba a otra velocidad; va a **115200**.
6. **Sketch pegado en un sketch nuevo → `config.h: No such file`.** Los sketches de varios ficheros se abren desde su carpeta del repo (Archivo → Abrir), no copiando el `.ino`.
7. **El hotspot del móvil cambia de canal** (del 11 al 10) y corta un momento la WiFi: la consola se reconecta sola y los mandos la vuelven a buscar (unos segundos con la mira quieta). Con la WiFi del laboratorio no pasó. Mejor un router o el hotspot fijo en 2,4 GHz y el móvil quieto.
8. **La IMU no se recupera si se suelta en marcha** (G6): el mando la prepara solo al arrancar. **Pendiente:** que el mando la vuelva a iniciar solo si pasa ~1 s sin lecturas.
9. **Al recargar, la mira se descoloca.** La recarga pide apuntar al suelo (`pitch < -60°`, 1 s). Muy cerca de la vertical los ángulos de Euler se vuelven inestables (el yaw salta) y, al volver, la mira quedaba desviada a un lado; manteniendo el gatillo 2 s se recentra y vuelve a ir bien. **Pendiente:** bajar el ángulo de recarga (p. ej. -45°) y/o recentrar el yaw al terminar la recarga, y explicarlo en el manual de usuario.

## Terminada cuando
Varias partidas seguidas sin fallos, las partidas en MongoDB y el sistema se recupera solo de los fallos probados (G1-G6).
