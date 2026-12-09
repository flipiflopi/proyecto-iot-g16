// Copia este archivo como "secrets.h" en esta misma carpeta y rellénalo.
// secrets.h está en .gitignore: NUNCA se sube al repositorio.
#pragma once

#define WIFI_SSID   "NOMBRE_DE_LA_WIFI"   // Hotspot del móvil o router propio: 2,4 GHz, WPA2-Personal (NO eduroam)
#define WIFI_PASS   "CLAVE_DE_LA_WIFI"

#define MQTT_SERVER "iot.ac.uma.es"
#define MQTT_PORT   1883
#define MQTT_USER   "II16"                // Usuario del grupo
#define MQTT_PASS   "CLAVE_DEL_GRUPO"     // Campus Virtual: "Credenciales del grupo"

// Servidor FOTA (etapa 9): carpeta con consola.txt/.bin, cazador.txt/.bin y pajaro.txt/.bin.
// Prueba en el PC: "http://IP_DEL_PC:8000/II16" (ver Plan/etapa09-fota/GUIA.md). "" = sin FOTA.
#define FOTA_URL    ""
