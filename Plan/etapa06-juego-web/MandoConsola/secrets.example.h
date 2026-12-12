// Copia este archivo como "secrets.h" en esta misma carpeta y rellénalo.
// secrets.h está en .gitignore: NUNCA se sube al repositorio.
// Solo hace falta para la FOTA (etapa 9): sin secrets.h el mando funciona igual,
// pero no se puede actualizar por WiFi.
#pragma once

#define WIFI_SSID   "ALFIL_PISOS"         // WiFi de casa de Iván (2,4 GHz, WPA2). Para otra red, cambiadla aquí
#define WIFI_PASS   "alfil2020"

// Carpeta del servidor FOTA (la misma que en la consola). Ver Plan/etapa09-fota/GUIA.md
#define FOTA_URL    "http://IP_DEL_PC:8000/II16"
