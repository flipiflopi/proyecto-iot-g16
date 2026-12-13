# Etapa 7 — Base de datos y dashboards (Node-RED + MongoDB)

> **Estado: ✅ flujo completo, probado en local (2026-12-03, con la [consola simulada](nodered/simulador_consola.py)) y con la consola real** (10/12 y 12/12/2026: partidas guardadas en MongoDB, sin duplicados y con `ack`).
> Se usa el broker de la universidad (`iot.ac.uma.es`); el MongoDB es el del Docker del PC servidor (base `II16_pruebas`).

## Qué hay
| Archivo | Qué es |
|---|---|
| `nodered/flujo_consola.json` | **El flujo para importar** en Node-RED (una pestaña "Consola II16 - BD y dashboards") |
| `nodered/simulador_consola.py` | Consola simulada en Python: habla el mismo [contrato MQTT](../CONTRATO-MQTT.md) que la ESP32, para probar sin placas |
| `nodered/fuente/` | Plantillas de los dashboards (`.vue`) y `generar.py`, que crea el `flujo_consola.json`. Si cambiáis una plantilla, ejecutad `python generar.py ../flujo_consola.json` |

## Qué hace el flujo
1. **Partidas:** recibe `II16/juego/resultado` al final de cada partida → lo guarda en la colección `partidas` (sin duplicados) →
   responde `II16/juego/ack` para que la consola lo borre de su flash.
2. **Log:** todo lo de `II16/juego/evento` (disparos, impactos, recargas, turbos, inicio/fin, mandos, órdenes) y los cambios de fase y de
   conexión → colección `log_eventos`, con fecha y origen.
3. **Estado en directo** de la consola (`II16/juego/estado`, `II16/juego/conexion`) para el dashboard.
4. **Dashboard "Partida"** (`/dashboard/partida`): elegir cazador y pájaro (lista de `jugadores`, o escribir uno nuevo), intercambiar papeles,
   escenario, dificultad (fácil/normal/difícil), duración, vidas, balas, radio, velocidad y ajustes avanzados (invulnerabilidad, cadencia,
   recarga, turbo, sensibilidad). *Enviar a la consola* la publica retenida en `II16/juego/config` y la guarda en `configuracion`.
   Botones **Iniciar / Parar / Volver a esperar**. A la derecha, la consola en directo: fase, tiempo, marcador, balas, vidas, mandos,
   enlace a la página del juego y la última partida guardada.
5. **Dashboard "Ranking"** (`/dashboard/ranking`): totales (partidas, victorias de cada papel, récords, duración media) y pestañas
   **Jugadores** (ranking general), **Cazadores**, **Pájaros**, **Partidas** (gráfico de puntos + tabla) y **Ficha de jugador**.
   Se actualiza solo al guardarse una partida. Las partidas paradas a mano se ven en gris y **no cuentan**.

### Colecciones (base de datos `II16_pruebas` en local, `II16` en la universidad)
| Colección | Un documento por | Campos principales |
|---|---|---|
| `partidas` | partida | `partida_id`, `fecha`, `cazador{nombre, puntos, impactos, disparos, precision_pct, tiempos_impacto_s...}`, `pajaro{nombre, puntos, vidas_restantes, segundos_vivo...}`, `ganador`, `motivo`, `valida`, `config`, `mandos` (ver [contrato](../CONTRATO-MQTT.md#resultado-consola--node-red--colección-partidas)) |
| `log_eventos` | evento | `fecha`, `tipo`, `origen` (consola o node-red), `partida_id`, `datos` |
| `jugadores` | jugador | `nombre`, `alta` (se dan de alta solos al jugar o desde el dashboard) |
| `configuracion` | — (`_id: "actual"`) | La última config enviada (Node-RED la recupera al arrancar) |

## Qué Node-RED es cuál
- **El que usa Iván** es el Docker de la asignatura (`iot-docker`): Node-RED en el **puerto 1880**, contenedor `iot-docker-nodered-1`. Es el que se ha usado en las pruebas con las placas.
- **[`nodered/local/`](nodered/local/README.md)** levanta **otro** Node-RED (con su propio MongoDB) en el **puerto 1881**, solo para pruebas en cualquier PC sin tocar el anterior: `docker compose up -d --build`. No hay que usarlo a la vez que otro con el token del bot de Telegram.

## Cómo ponerlo en marcha (en local, con el Docker de la asignatura)
1. Docker Desktop abierto (`iot-docker`: Node-RED, Mosquitto y MongoDB).
2. Node-RED → *Manage palette* → que estén `@flowfuse/node-red-dashboard` y `node-red-contrib-mongodb4`.
3. *Import* → `nodered/flujo_consola.json` → *Deploy*.
   **Si ya tenéis un Dashboard 2.0** (otra práctica): el flujo trae su propio `ui-base` "Consola II16" en `/dashboard`.
   Abrid las páginas **Partida** y **Ranking** (barra lateral → Dashboard 2.0), cambiadles el *UI* al vuestro y borrad el `ui-base` sobrante.
4. Probad sin placas con la consola simulada (`pip install paho-mqtt`):
   ```
   python simulador_consola.py                       # obedece al dashboard: elegid jugadores, Enviar, Iniciar
   python simulador_consola.py --auto 5 --rapido 10  # juega 5 partidas solo, 10 veces más rápido
   ```
5. Abrid `http://localhost:1880/dashboard/partida` y `http://localhost:1880/dashboard/ranking`.
6. Con la consola real: en su `secrets.h`, `MQTT_SERVER` = IP del PC (Mosquitto del Docker, puerto 1883) o el broker de la universidad.

### Pasar a la universidad
Solo cambian los dos **nodos de configuración** (doble clic en cualquier nodo MQTT o MongoDB → lápiz):
- **Broker:** `iot.ac.uma.es`, 1883, usuario `II16` y su clave (pestaña *Security*).
- **MongoDB:** `iot.ac.uma.es`, 27017, base de datos `II16`, usuario y clave del grupo.
Las claves se quedan en el `flows_cred.json` de cada uno: **no se suben al repositorio**.

**Comprobado con la consola real (2026-12-10):** con el broker de `iot.ac.uma.es` (MongoDB en el Docker del PC servidor, base `II16_pruebas`), 2 partidas iniciadas desde el dashboard se guardaron completas, sin duplicados y confirmadas a la consola. Funcionó tanto en `infind` como en el hotspot del móvil. Detalle en la [etapa 11](../etapa11-integracion-y-robustez/GUIA.md#resultados).

## Comprobado (2026-12-03)
- 10 partidas de la consola simulada (`--auto`) + 1 desde el dashboard: todas guardadas y confirmadas (ack); la consola queda con 0 pendientes.
- Puntos coherentes con REGLAS.md en todas (suma de impactos + bonus = puntos del cazador).
- Reenviar 3 veces una partida ya guardada: sigue habiendo 1 copia, sin cambios, y llegan los 3 ack.
- Log: disparos, impactos, recargas, turbos, sin balas, inicio, fin, fases, conexión de la consola y partidas guardadas.
- Dashboards sin errores en la consola del navegador.

## Tareas
- [x] Flujo Node-RED → MongoDB con log de eventos, partidas, jugadores y config
- [x] Consultas para el ranking (general y por papel) y ficha de jugador
- [x] Dashboard de configuración de la partida y dashboard de ranking (Dashboard 2.0)
- [x] Colecciones de prueba propias (`II16_pruebas`) para no mezclar datos
- [x] Probar con la consola real (etapa 6): 10/12 y 12/12
- [x] Cambiar al broker `iot.ac.uma.es` (10/12); el MongoDB se queda en el Docker del PC servidor
- [x] Telegram (etapa 8): pestaña «Consola II16 - Telegram» del mismo flujo, ver [../etapa08-telegram/GUIA.md](../etapa08-telegram/GUIA.md)

## Terminada cuando
Cada evento y cada partida de la consola real quedan guardados con fecha y se ven en el ranking.
