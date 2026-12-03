# Proyecto IoT — Grupo 16 (Informática Industrial)

Juego IoT "**Cazador vs. Pájaro**" con 3 ESP32-C3:

| Nodo | Función |
|---|---|
| **Base / pasarela** | Recibe los mandos por ESP-NOW, **ejecuta la lógica del juego y sirve la página web** (WebSocket 50 Hz); habla con Node-RED por MQTT; LED RGB con el estado de la partida |
| **Cazador** | Apunta con la mano (IMU 6 ejes MPU6050) y dispara; vibración de retroceso |
| **Pájaro** | Pilota el objetivo inclinando la mano (IMU 6 ejes MPU6050); vibración al recibir un impacto |

```
 [Cazador] --ESP-NOW-->                     --WiFi (WebSocket)--> navegador: juego (servido por la base)
                         [BASE: juego + web]
 [Pájaro]  --ESP-NOW-->                     --WiFi/MQTT--> broker iot.ac.uma.es
            <--ESP-NOW-- (vibración, órdenes, FOTA)            |
                                      Node-RED (PC): dashboard (jugadores, partidas), MongoDB, Telegram
```
Todo en la misma WiFi (hotspot del móvil o router propio). Detalle y motivos: [Plan/ARQUITECTURA.md](Plan/ARQUITECTURA.md).

- **Plan por etapas:** [Plan/Plan.md](Plan/Plan.md) (cada etapa en `Plan/etapaNN-descripcion/` con su código y su GUIA.md)
- **Lista de compra:** [Plan/etapa01-organizacion-y-compras/COMPRAS.md](Plan/etapa01-organizacion-y-compras/COMPRAS.md)
- **Etapa 2, validación de tecnologías:** [Plan/etapa02-validacion-de-tecnologias/GUIA.md](Plan/etapa02-validacion-de-tecnologias/GUIA.md) (01-09 superadas)
- **Etapa 3, puntería con IMU (ahora):** [Plan/etapa03-punteria-con-imu/GUIA.md](Plan/etapa03-punteria-con-imu/GUIA.md) (conexionado de los mandos y 4 pruebas)

## Estructura
| Carpeta | Contenido |
|---|---|
| `Plan/Plan.md` | Plan general por etapas |
| `Plan/etapaNN-descripcion/` | Código de esa etapa (sketches `.ino`, scripts, flujos Node-RED `.json`, diseños 3D) y su `GUIA.md` |

## Secretos (¡importante!)
Las contraseñas (WiFi, MQTT/MongoDB del grupo II16, token del bot de Telegram) **nunca** se suben.
- En el firmware: en cada sketch que lo necesite hay un `secrets.example.h`; copiadlo como `secrets.h` en la misma carpeta (está en `.gitignore`).
- En Node-RED: usad credenciales de nodo / variables de entorno, no las escribáis en los flujos.

## Cómo trabajamos con Git
1. `git pull` antes de empezar.
2. Una rama por tarea: `git switch -c etapa2-mqtt`.
3. Commits pequeños con mensajes claros.
4. `git push` y abrid un **Pull Request** a `main`; otro integrante lo revisa y lo fusiona.
5. Nunca trabajéis directamente sobre `main`.
