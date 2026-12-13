# Etapa 9 — FOTA (actualizar las 3 placas por WiFi)

> **Estado: ✅ probado con las 3 placas (12-13/12/2026).** Consola v2→v3 (~20 s) y mandos v1→v3 (~22-25 s) con BOOT o `u`; por Telegram (`/actualizar`) mandos v3→v4; con el servidor parado: `0 actualizados, 3 errores` y todo sigue igual; el mando reintenta 3 veces leer la versión (en el código). Detalle en la [etapa 11](../etapa11-integracion-y-robustez/GUIA.md#resultados).
> Falta adaptarlo al servidor de la universidad (opcional, hoy se usa el servidor del PC) y la demo del día de la defensa.

## Qué hace
Con **una orden** se actualizan la consola y los dos mandos:

1. La consola lee en el servidor qué versión hay de cada equipo.
2. A cada **mando** conectado con versión vieja le manda la orden `ACC_FOTA` por ESP-NOW. El mando deja ESP-NOW (LED **blanco**), se conecta a la WiFi, descarga su firmware y se reinicia. Al volver se empareja otra vez y le dice a la consola su versión nueva.
3. Por último se actualiza **la consola** y se reinicia. Al volver publica que se ha actualizado.

Cada paso sale como evento `fota` por MQTT. El bot lo cuenta en el chat de quien escribió `/actualizar`, y el canal anuncia las placas actualizadas.
**Nunca durante una partida**: la orden se rechaza («partida en marcha»).

| Cuándo se comprueba | Qué se actualiza | Dónde se configura |
|---|---|---|
| `/actualizar` en Telegram (orden MQTT `actualizar`) | consola y mandos | — |
| Mantener el botón BOOT de la consola **2 s** | consola y mandos | `FOTA_PULSACION_MS` (`config.h`) |
| Al encender la consola | solo la consola | `FOTA_AL_ARRANCAR` (1/0) |
| Cada N minutos | consola y mandos | `FOTA_PERIODO_MIN` (0 = nunca) |
| `u` por el monitor serie | consola y mandos (en la consola); solo ese mando (en un mando) | — |

`/estado` en Telegram muestra la versión de cada placa: `Firmware: consola v1 · cazador v1 · pájaro v1`.

## Versiones
Cada firmware lleva un **número entero**: `FW_CONSOLA` en `Consola/config.h` y `FW_MANDO` en `MandoConsola.ino`.
Una placa solo se actualiza si el servidor tiene un número **mayor** que el suyo. Lo normal es no tocarlos a mano: `preparar_version.py` los pone al compilar.

## Servidor
Es una carpeta web con dos archivos por equipo:
```
II16/consola.txt  consola.bin
II16/cazador.txt  cazador.bin
II16/pajaro.txt   pajaro.bin      (el .txt solo contiene el número de versión)
```
Cazador y pájaro tienen `.bin` distintos porque `ID_MANDO` va dentro del firmware.
La URL de la carpeta va en **`secrets.h`**, la misma en la consola y en los mandos:
```c
#define FOTA_URL "http://192.168.43.20:8000/II16"
```
Con un `secrets.h` antiguo sin `FOTA_URL`, todo funciona igual, pero `/actualizar` responde «sin FOTA_URL en secrets.h».
Los mandos ahora también tienen `secrets.h` (copiad `MandoConsola/secrets.example.h`): la WiFi y la URL. Sin él, el mando funciona igual pero no se actualiza.

### Servidor de la universidad
El enunciado habla del servidor `https://iot.ac.uma.es:1880/esp8266-ota` y de un ejemplo en el Campus Virtual, que **no está en el repo**.
Para `https://` hay que poner `FOTA_HTTPS 1` en `Consola/config.h` (el firmware no comprueba el certificado). Está a 0 porque TLS ocupa ~100 KB y con él la consola **no cabe** en el reparto de memoria por defecto: haría falta *Partition Scheme → Minimal SPIFFS* (subirla una vez por USB). El mando sí admite `https://` sin cambiar nada.
Si ese servidor no usa el esquema `<equipo>.txt` / `<equipo>.bin`, solo hay que cambiar `urlVersion()` y `urlFirmware()` en `Consola/fota.cpp`, y lo equivalente en `actualizarFirmware()` de `MandoConsola.ino`.
Las descargas ya envían la versión actual en la cabecera `x-ESP32-version`, como hace el `httpUpdate` del ejemplo típico. Un servidor que responda **304** si no hay nada nuevo también vale para la descarga.

## Probarlo en las placas (servidor en el PC)
Las tres placas y el PC, en la **misma WiFi** (hotspot). Antes, copiad `secrets.h` y poned `FOTA_URL` con la IP del PC en la consola y en los dos mandos.

1. **Versión 1 por USB:** subid `Consola` y los dos `MandoConsola` como siempre (`ID_MANDO` 1 y 2). Todos son la v1.
   Comprobad en `/estado` (o con `s` en el monitor serie de la consola) que aparecen las tres versiones.
2. **Preparar la v2** (en `Plan/etapa09-fota/servidor/`):
   ```powershell
   python preparar_version.py 2
   ```
   Compila los tres firmwares con la versión 2 y los deja en `servidor/II16/`. Tarda unos minutos.
   Para ver que ha cambiado algo, podéis cambiar antes un color del LED en el código (el demo que pide el enunciado).
3. **Servir la carpeta** (en `servidor/`):
   ```powershell
   python -m http.server 8000
   ```
   Si Windows pregunta por el firewall, permitid las redes privadas.
4. **Actualizar:** `/actualizar` en Telegram, o mantened BOOT de la consola 2 s, o `u` en su monitor serie.
   - En la terminal del servidor saldrán los `GET /II16/cazador.bin 200`…
   - Los mandos se ponen blancos, se reinician y vuelven.
   - Luego se reinicia la consola.
   - `/estado` debe decir v2 en las tres.
5. **Al arrancar:** `python preparar_version.py 3 --equipos consola` y pulsad RST en la consola: se actualiza sola al encender.
6. **Fallos (que no se cuelgue nada):**
   - Con el servidor parado: «no se pudo leer la versión del servidor».
   - Con un mando sin `secrets.h`: «el mando no tiene WiFi/FOTA_URL».
   - Con una partida en marcha: «partida en marcha».
   - En todos los casos se sigue jugando con la versión que había.

> El reparto de la memoria es el de por defecto de la ESP32-C3 (*Default 4MB with spiffs*): tiene dos particiones de programa de 1,25 MB, que es lo que necesita la FOTA.
> Con `FOTA_HTTPS 0` la consola cabe en el reparto por defecto; con `FOTA_HTTPS 1`, no (ver arriba).

## Probarlo sin placas
- La consola simulada imita la FOTA:
  ```powershell
  python simulador_consola.py --fota 2
  ```
  Se ejecuta en `etapa07-base-de-datos/nodered`. Hace como si el servidor tuviera la v2 de todo.
- En Node-RED, pulsad el inject `/actualizar` de la pestaña de Telegram, después de poner `tg_autorizados = [1]`.
- Probado el 9/12/2026: el chat recibe todos los pasos; el canal recibe «actualizado» de cada mando, la desconexión y vuelta de la consola (v2) y «La consola actualizada: v1 → v2»; una segunda orden responde que todo está al día.

## Cómo está hecho
| Dónde | Qué |
|---|---|
| `Consola/fota.h/.cpp` | Máquina de estados: comprobar → mandos → consola. Guarda en la flash (NVS) la versión de antes para avisar al volver |
| `Consola/mandos.cpp` | Guarda la versión de cada mando (mensaje `VERSION_MANDO`, cada 5 s) |
| `protocolo.h` (los dos) | `VERSION_MANDO = 11`, `ACC_FOTA = 3`, `EstadoFota` |
| `MandoConsola.ino` | `enviarVersion()`, `actualizarFirmware()`: WiFi → `<equipo>.txt` → `httpUpdate` → vuelve a buscar la base si no hay nada nuevo o falla |
| `servidor/preparar_version.py` | Compila con `-DFW_CONSOLA=N` / `-DID_MANDO=N -DFW_MANDO=N` y copia `.bin` + `.txt` |
| Node-RED, pestaña Telegram | «pasos de la FOTA», `/estado` con versiones |
| [Contrato MQTT](../CONTRATO-MQTT.md) | Orden `actualizar` y evento `fota` |

## Pendiente
- [x] Probarlo en las placas (pasos de arriba): hecho el 12/12 y el 13/12, resultados en la etapa 11.
- [ ] (Opcional) Mirar el ejemplo del Campus Virtual y, si se usa el servidor de la universidad, adaptar las URL.
- [ ] Demo el día de la defensa: preparar una versión nueva con `python preparar_version.py 6` (con un cambio visible, p. ej. otro color de LED), servirla y `/actualizar`.
