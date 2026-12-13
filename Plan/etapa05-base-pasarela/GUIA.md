# Etapa 5 — Base / pasarela

> **Estado: ✅ hecho dentro de la consola** ([etapa 6](../etapa06-juego-web/GUIA.md)) y probado con la consola simulada y **con las 3 placas reales** (12/12/2026: `conexion` y `datos` de las 3 placas, online/offline de los mandos).

## Objetivo
La base (la consola) une el mundo ESP-NOW (los mandos) con el navegador (servidor web + WebSocket en la propia placa) y con MQTT (Node-RED). Ver [../ARQUITECTURA.md](../ARQUITECTURA.md).

## Qué hace y dónde está
| Tarea | Estado | Dónde |
|---|---|---|
| Servidor web + WebSocket a 50 Hz hacia el navegador | ✅ | `Consola/web.cpp`, `pagina.h` |
| Órdenes MQTT → mandos por ESP-NOW (vibrar, LED, FOTA) | ✅ | `II16/juego/orden` ([contrato](../CONTRATO-MQTT.md)), `mandos.cpp` |
| **Topics obligatorios en nombre de los mandos** (`II16/<CHIPID>/conexion`, `datos`, `config`, `orden`) | ✅ | `Consola/nodos.cpp` |
| Latido de los mandos → `conexion` `online:false` si dejan de enviar 3 s | ✅ | `nodos.cpp` (`NODO_PERDIDO_MS`) |
| LWT de verdad para la consola (`II16/<CHIPID>/conexion`) | ✅ | `red.cpp`; Node-RED lo refleja en `II16/juego/conexion` |
| Órdenes **de grupo** (`II16/all/config`, `II16/all/orden`) | ✅ | `nodos.cpp` |
| LED RGB de la base con el estado de la partida | ✅ | `ledFase()` en `Consola.ino` |

### Topics de cada placa
`<CHIPID>` = `esp32c3-XXXXXX` (últimos 3 bytes de la MAC, como la prueba 03). Detalle de los JSON en el [contrato MQTT](../CONTRATO-MQTT.md#topics-obligatorios-de-cada-placa-ii16chipid).
- `II16/<CHIPID>/conexion`: **retenido**. Consola, con LWT. Mandos: los publica la consola (`"via"`).
- `II16/<CHIPID>/datos`: cada `envia` s (300 por defecto) y al conectar.
- `II16/<CHIPID>/config`: `{"envia":N}` (1..3600). Se guarda en la flash de la consola.
- `II16/<CHIPID>/orden` (mandos): `{"orden":"vibrar","patron":"triple"}`, `{"orden":"led","color":"rojo"}`.
- `II16/all/config` y `II16/all/orden`: para todas a la vez.

## Probarlo sin placas
En `etapa07-base-de-datos/nodered`, con el broker local de Docker:
```powershell
python simulador_consola.py --envia 5 --corte-pajaro 8
```
Publica la consola y dos mandos simulados (`<id>C` y `<id>P`). Datos cada 5 s; el pájaro se desconecta y vuelve cada 8 s.
Para ver los mensajes: MQTT Explorer o `mosquitto_sub -t "II16/#" -v`. Para probar:
- `II16/all/config` → `{"envia":3}`: las 3 placas pasan a publicar `datos` cada 3 s.
- `II16/<id>C/orden` → `{"orden":"vibrar","patron":"triple"}`: evento `orden` en `II16/juego/evento`.
- Cerrad el simulador a la fuerza (Administrador de tareas): el broker publica el LWT `online:false` de la consola, y Node-RED pone a `online:false` `II16/juego/conexion` y los mandos.
- `/placas` en Telegram (o su inject de prueba).

Probado así el 10/12/2026: todo lo anterior funciona. El LWT salta en cuanto se corta la conexión TCP; si la consola desaparece sin cortarla, tarda ~1,5 × keepalive (15 s).

## Probarlo en las placas
1. Consola + 2 mandos encendidos. En MQTT Explorer (`iot.ac.uma.es` o el broker local), `II16/#`.
2. Deben aparecer 3 `conexion` retenidos con `online:true` (el de los mandos con `"via"`) y sus `datos`.
3. Apagad un mando: a los 3 s, su `conexion` pasa a `online:false`. Encendedlo: vuelve a `true`.
4. Desenchufad la consola: el broker publica su LWT (~20 s) y Node-RED pone los mandos a `online:false`.
5. `II16/all/config {"envia":10}` y `II16/<CHIPID del cazador>/orden {"orden":"vibrar","patron":"triple"}` (tiene que vibrar).

## Terminada cuando
Con los 2 mandos, todo lo que pasa en ellos aparece en MQTT (en sus propios topics y en los del juego) y las órdenes MQTT llegan a los mandos.
