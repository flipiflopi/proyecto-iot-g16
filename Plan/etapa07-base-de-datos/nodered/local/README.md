# Node-RED + MongoDB local (pruebas)

Levanta en tu PC un Node-RED con el flujo del proyecto (`../flujo_consola.json`, incluida la pestaña de Telegram) y un MongoDB con la base `II16_pruebas`. El MQTT va contra el broker de la universidad (`iot.ac.uma.es:1883`, usuario `II16`); no hay Mosquitto local.

Requisito: Docker Desktop abierto.

## Qué Node-RED es este
- **El Node-RED que usa Iván** (el de las pruebas con las placas) es el **Docker de la asignatura** (`iot-docker`): Node-RED en el **puerto 1880**, contenedor `iot-docker-nodered-1`. No se toca desde aquí.
- **Esta carpeta levanta otro Node-RED distinto**, con su propio MongoDB, en el **puerto 1881** (contenedores `iot-nodered` e `iot-mongodb`), para probar sin tocar el anterior. Los dos pueden estar encendidos a la vez porque usan puertos distintos, pero **no deben compartir el token del bot de Telegram ni guardar las mismas partidas** (ver los avisos de abajo).

## Arrancar

```powershell
cd Plan\etapa07-base-de-datos\nodered\local
docker compose up -d --build
docker compose logs -f nodered      # Ctrl+C para salir de los logs
```

- Editor: http://localhost:1881
- Dashboard: http://localhost:1881/dashboard

En el primer arranque el flujo se copia solo a `flows.json` (cambiando el broker `mqtt` por `iot.ac.uma.es`). Mongo ya apunta a `mongodb:27017` (nombre del servicio), no hay que tocar nada. Si cambias el flujo en el repo y quieres reimportarlo, borra los volúmenes (ver abajo).

## Credenciales a meter a mano (una vez, luego quedan en el volumen)

1. **MQTT:** en el editor, doble clic en un nodo MQTT, lápiz del broker, pestaña *Security*: usuario `II16` y la contraseña que está en `Plan\etapa06-juego-web\Consola\secrets.h`. Update, **Deploy**. No la copies a ningún fichero del repo.
2. **Telegram (opcional):** pestaña «Consola II16 - Telegram», doble clic en «Mensajes al bot», lápiz, pegar el token. Pídeselo a David.
   **Solo un Node-RED con el bot a la vez:** David debe parar su Node-RED o vaciar su token mientras uses este. Sin token, el flujo funciona igual y el nodo de envío solo avisa de que el bot no está inicializado.

Aviso: si hay otro Node-RED (el Docker de Iván en el 1880, el de David o el de Miguel) conectado al broker `II16` a la vez, cada partida se guardará en las dos bases de datos. Para la defensa se usa **un solo** Node-RED con el token del bot y la clave de Groq (ver el [README del proyecto](../../../../README.md#pendiente-para-la-entrega-2012)).

## Parar y borrar

```powershell
docker compose stop                 # para, conserva datos
docker compose start                # vuelve a arrancar
docker compose down                 # quita contenedores, conserva datos
docker compose down -v              # quita TODO (flujo, credenciales, BD): vuelve a importar al próximo up
```
