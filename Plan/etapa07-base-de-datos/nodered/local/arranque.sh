#!/bin/sh
# Primer arranque: si /data/flows.json no existe, copia el flujo del proyecto
# cambiando el broker MQTT "mqtt" (Mosquitto del Docker de Miguel) por iot.ac.uma.es.
# El host de Mongo ("mongodb") ya coincide con el nombre del servicio en compose.
if [ ! -f /data/flows.json ]; then
  echo "[arranque] Primer arranque: importando flujo_consola.json"
  sed 's/"broker": *"mqtt"/"broker": "iot.ac.uma.es"/' /usr/src/node-red/flujo_inicial.json > /data/flows.json
fi
exec /usr/src/node-red/entrypoint.sh "$@"
