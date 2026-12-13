# Node-RED local de pruebas para el proyecto IoT (G16). Contexto de build: carpeta nodered/ (ver docker-compose.yml)
FROM nodered/node-red:4.1.18-22

# Paleta con versiones fijas: dashboard, MongoDB y Telegram
RUN npm install --no-audit --no-fund --omit=dev \
    @flowfuse/node-red-dashboard@1.39.0 \
    node-red-contrib-mongodb4@3.4.0 \
    node-red-contrib-telegrambot@18.1.0

# Flujo del proyecto + script que lo copia a /data en el primer arranque
COPY --chown=node-red:node-red flujo_consola.json /usr/src/node-red/flujo_inicial.json
COPY --chown=node-red:node-red local/arranque.sh /usr/src/node-red/arranque.sh
USER root
RUN chmod +x /usr/src/node-red/arranque.sh
USER node-red

ENTRYPOINT ["/usr/src/node-red/arranque.sh"]
