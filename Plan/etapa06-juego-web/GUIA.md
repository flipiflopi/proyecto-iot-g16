# Etapa 6 — La consola: el juego dentro de la ESP32 base

> **Estado: ✅ código completo y probado en placa (12/12/2026).** El firmware de la consola y el del mando compilan
> (ESP32-C3, core 3.3) y se han jugado partidas completas con los dos mandos (0 paquetes perdidos, vibraciones, guardado en MongoDB). Antes se probó con la [consola simulada](../etapa07-base-de-datos/nodered/simulador_consola.py).
> Resultados en la [etapa 11](../etapa11-integracion-y-robustez/GUIA.md#resultados).

## Idea: una "consola" de verdad
La ESP32 base **es el juego**: tiene las reglas, el tiempo, los impactos y los puntos en su memoria, manda la vibración
a los mandos y **registra todos los datos de cada partida**, que envía a la base de datos al terminar. El PC solo **muestra** el juego
(navegador) y Node-RED solo **configura y guarda** (dashboards + MongoDB). Contrato entre las partes: [CONTRATO-MQTT.md](../CONTRATO-MQTT.md).

```
 Cazador --ESP-NOW-->  ┌──────────── CONSOLA (ESP32-C3 base) ────────────┐  --WebSocket 50 Hz-->  Navegador (solo dibuja)
 Pájaro  --ESP-NOW-->  │ juego.cpp  reglas, tiempo, impactos, puntos     │
         <-vibración-  │ mandos.cpp ESP-NOW, vibración/LED, mando virtual│  <--config/orden/ack--  Node-RED
                       │ registro   config y partidas en flash, JSON     │  --estado/evento/resultado-->  (dashboards + MongoDB)
                       │ web.cpp    página, WebSocket, /api/estado        │
                       │ red.cpp    WiFi + MQTT                           │
                       └──────────────────────────────────────────────────┘
```

## Archivos
| Carpeta / archivo | Qué es |
|---|---|
| `Consola/Consola.ino` | Solo une los módulos: tarea del juego a 50 Hz + `loop()` con MQTT, botón y LED |
| `Consola/config.h` | **Lo único que se toca para otro equipo**: grupo (`II16`), pines, tiempos, opciones |
| `Consola/protocolo.h` | Mensajes ESP-NOW (el mismo archivo está en `MandoConsola`) |
| `Consola/juego.h/.cpp` | Toda la lógica del juego, **C++ puro** (sin WiFi ni Arduino): se puede llevar a otra placa o probar en un PC |
| `Consola/mandos.h/.cpp` | Emparejamiento, orientación, órdenes de vibración/LED, mando virtual |
| `Consola/registro.h/.cpp` | Config (JSON ↔ flash), registro de la partida, partidas pendientes de confirmar |
| `Consola/red.h/.cpp` | WiFi (cliente del hotspot/router) y MQTT con LWT |
| `Consola/web.h/.cpp`, `pagina.h` | Servidor web, WebSocket `/ws`, `/api/estado`, `/api/config` y la página que dibuja |
| `MandoConsola/` | El `MandoIMU` de la etapa 3 + obedece a la consola (vibración y LED). Sin juego dentro |
| [REGLAS.md](REGLAS.md) | Reglas y puntuación |

## Qué hace la consola
- **Partida:** cuenta atrás de 3 s → juego → fin por muerte del pájaro, por tiempo o parada a mano.
- **Cazador:** la mira sigue al yaw/pitch; gatillo = disparo (cadencia mínima, cargador). **Recarga** apuntando al suelo 1 s.
- **Pájaro:** se pilota inclinando el mando (roll = izquierda/derecha, pitch = subir/bajar); botón = **turbo** (su LED: verde listo, rojo recargando).
- **Vibración** (la decide la consola): impacto (corta en el cazador, larga en el pájaro), cargador vacío (doble),
  "te están apuntando" (suave en el pájaro), fin (triple en los dos).
- **LED de la consola:** azul esperando · amarillo cuenta atrás · verde jugando · naranja gana el cazador · celeste gana el pájaro · morado parada.
- **Sin Node-RED también funciona:** botón **BOOT** de la consola = iniciar/parar, con la última config guardada en la flash. Mantenerlo 2 s = actualizar las placas ([FOTA, etapa 9](../etapa09-fota/GUIA.md)).
- **Registro:** al terminar, genera el JSON completo de la partida (jugadores, puntos, impactos con su segundo, disparos, precisión,
  recargas, turbos, vidas, ganador, config usada, paquetes perdidos de cada mando), lo guarda en la flash y lo manda por MQTT
  hasta que Node-RED confirma que está en MongoDB.

## Cómo probarlo
**Librerías** (Gestor de librerías): *ESP Async WebServer* y *Async TCP* (de **ESP32Async**), *PubSubClient*, *ArduinoJson* 7 y,
para los mandos, *MPU6050* de Electronic Cats.
Si el Arduino IDE da errores de ruta larga, copiad las carpetas `Consola` y `MandoConsola` a `Documentos\Arduino\`.

### 1. Consola sola, sin mandos (mando virtual)
1. En `Consola/`, copiad `secrets.example.h` como `secrets.h` y rellenadlo (hotspot 2,4 GHz WPA2; MQTT del grupo o el Mosquitto del PC).
2. Subid `Consola.ino` a la placa base. Monitor serie (115200): sale la IP.
3. En el PC (misma WiFi) abrid `http://<IP>/?virtual=1`: **ratón** = mira del cazador (clic = disparar, tecla **R** = recargar),
   **flechas/WASD** = pájaro, **espacio** = turbo.
4. Monitor serie: `i` = iniciar, `p` = parar, `s` = estado, `u` = FOTA. O el botón BOOT.
5. ✅ Se juega una partida completa y al final sale `[PARTIDA] ... terminada -> resultado enviado` con el JSON.

### 2. Con los mandos
1. Subid `MandoConsola.ino` a cada mando con `ID_MANDO 1` (cazador) y `2` (pájaro). `SENSOR_SIMULADO 1` si aún no tiene IMU.
2. Encended la consola primero; los mandos la encuentran solos (LED azul → verde).
3. Abrid `http://<IP>/` (sin `?virtual`): la página muestra "Mandos: cazador ✔ pájaro ✔".
4. ✅ Al acertar vibran los dos mandos; el LED del pájaro cambia con el turbo.

### 3. Con Node-RED y MongoDB
Ver [etapa 7](../etapa07-base-de-datos/GUIA.md): dashboard **Partida** para elegir jugadores y opciones e iniciar, y **Ranking**.

## Tareas
- [x] Lógica del juego en la consola (REGLAS.md), página servida por la consola, mando virtual con ratón/teclado
- [x] Impacto decidido en un solo sitio (la consola) → vibración en los mandos por ESP-NOW
- [x] Registro de la partida y envío garantizado a Node-RED (flash + reintentos + ack)
- [x] Configuración desde Node-RED (retenida) guardada en la flash de la consola
- [x] Probar en placa: consola sola con `?virtual=1`, después con los dos mandos (pasos 1 y 2): hecho el 12/12, partidas completas, vibraciones y 0 paquetes perdidos
- [ ] Ajustar jugando (opcional; los valores finales no se han apuntado): sensibilidad de la mira, velocidad del pájaro, radio (se cambian desde el dashboard, sin recompilar)

## Terminada cuando
Se juega una partida completa con los mandos (o el ratón) y la partida aparece en MongoDB y en el ranking.
