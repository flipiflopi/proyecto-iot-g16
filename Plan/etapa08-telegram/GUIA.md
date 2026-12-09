# Etapa 8 — Telegram

> **Estado:** programado y probado con la consola simulada (sin token). Falta crear el bot y el canal reales y probarlo con la consola en placa.

Bot y canal de Telegram hechos en Node-RED. Están en la pestaña **«Consola II16 - Telegram»** del mismo flujo que la base de datos
([`../etapa07-base-de-datos/nodered/flujo_consola.json`](../etapa07-base-de-datos/nodered/flujo_consola.json)).
Esa pestaña habla con la principal por *link nodes* y lee el estado de la consola del contexto global, así que se puede quitar sin romper nada.

## Qué hace

### Bot (cualquiera puede consultar; controlar, solo los autorizados)
| Comando | Qué hace |
|---|---|
| `/ayuda` (`/start`) | Lista de comandos |
| `/estado` | Consola en línea o no, fase, marcador, tiempo, vidas, balas, mandos, WiFi, partidas sin guardar |
| `/partida` | Configuración actual |
| `/ranking` · `/ranking cazador` · `/ranking pajaro` | Top 5 general (victorias) o por papel (mejor puntuación) |
| `/ultimas` | Últimas 5 partidas |
| `/placas` | Las 3 placas: CHIPID, conexión, versión, señal y paquetes perdidos (topics `II16/<CHIPID>/...`) |
| `/id` | Tu chatId (para que te autoricen) |
| `/partida Iván Miguel 60` 🔒 | Envía la config (cazador, pájaro, segundos 15–300) y empieza la partida |
| `/iniciar` · `/parar` 🔒 | Como los botones del dashboard |
| `/vibrar cazador triple` 🔒 | Vibra un mando: `corta`, `doble`, `larga`, `triple`, `suave`. Responde si llegó o si el mando no está conectado |
| `/led pajaro rojo` 🔒 | LED de un mando: `verde`, `rojo`, `azul`, `amarillo`, `blanco`, `apagado`, `auto` |
| `/actualizar` 🔒 | FOTA de las 3 placas ([etapa 9](../etapa09-fota/GUIA.md)): el bot cuenta cada paso |

No deja empezar una partida si ya hay una en marcha, ni actualizar durante una partida.

### Canal de difusión
- Resultado de cada partida nueva (las repetidas por reenvío no), con aviso de **récord** de cazador o de pájaro.
- Partidas paradas, sin notificación sonora.
- Consola en línea / desconectada (solo cuando cambia).
- Mando desconectado en mitad de una partida.

## Montarlo
1. **Crear el bot** (una persona del grupo): en Telegram, hablar con `@BotFather` → `/newbot` → nombre y usuario (acabado en `bot`). Guarda el **token**: no se sube al repositorio ni se pega en el chat del grupo.
2. **Canal:** crear un canal, añadir el bot como **administrador** (con permiso para publicar). Si es público, su nombre es `@nombre`; si es privado, hace falta el id `-100…` (reenviad un mensaje del canal a `@userinfobot` o similar).
3. **Node-RED:** instalar `node-red-contrib-telegrambot` (Menú → Manage palette → Install) e importar/desplegar `flujo_consola.json`.
4. Doble clic en **«Mensajes al bot»** → lápiz junto a «Bot de la consola II16» → pegar el token en *Token* → Update → **Deploy**. El token se guarda en las credenciales de Node-RED, no en el flujo.
5. Escribid `/id` al bot. Abrid la función **«⚙ Configuración de Telegram»** y poned el canal y los chatId autorizados:
   ```js
   flow.set('tg_canal', '@canal_cazador_pajaro');
   flow.set('tg_autorizados', [123456789, 987654321]);
   ```
   Deploy. El estado del nodo muestra el canal y cuántos autorizados hay.

> ⚠️ **Solo un Node-RED con el token a la vez.** Si dos ordenadores tienen el bot con el mismo token, Telegram reparte los mensajes entre ellos y el bot responde raro o dos veces. En los demás, dejad el token vacío.

## Probarlo sin token ni placas
1. Arrancad la consola simulada: `python simulador_consola.py --rapido 4` (en `etapa07-base-de-datos/nodered`).
2. En «⚙ Configuración de Telegram» poned `tg_autorizados = [1]` y un canal cualquiera, p. ej. `'PRUEBA'`.
3. Pulsad los **inject** de la pestaña (`/estado`, `/ranking`, `/partida Iván Miguel 30`, …): simulan mensajes del chat 1.
   Lo que se enviaría a Telegram sale en la pestaña de depuración («Lo que se envía a Telegram»). Sin token, el nodo de envío avisa de que el bot no está inicializado; es normal.

Probado así el 9/12/2026: todos los comandos responden, `/partida` cambia la config y empieza la partida, y al acabar llega el resultado al canal.

## Cómo está hecho
- `fuente/telegram.py` genera la pestaña (lo llama `fuente/generar.py`; para cambiar algo, editad ahí y ejecutad `python fuente/generar.py flujo_consola.json`).
- La consola recibe las órdenes por `II16/juego/orden` y contesta con un evento `orden` con `ok` ([contrato](../CONTRATO-MQTT.md)). El bot espera ese evento (10 s) para decir si la vibración/LED llegó.
- `/partida` manda la config y, 0,5 s después, `iniciar`, para que la consola ya tenga los nombres nuevos.
- La config que se cambia desde Telegram se guarda en MongoDB y aparece en el dashboard «Partida».

## Pendiente
- [ ] Crear el bot y el canal reales; probar con la consola en placa (vibración/LED de verdad).
- [x] `/actualizar` y versión de cada placa en `/estado` (etapa 9).
