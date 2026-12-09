// Copia este archivo como "secrets.h" en esta misma carpeta y rellénalo.
// secrets.h está en .gitignore: NUNCA se sube al repositorio.
// Solo hace falta para la FOTA (etapa 9): sin secrets.h el mando funciona igual,
// pero no se puede actualizar por WiFi.
#pragma once

#define WIFI_SSID   "NOMBRE_DE_LA_WIFI"   // la MISMA WiFi que la consola (2,4 GHz, WPA2-Personal)
#define WIFI_PASS   "CLAVE_DE_LA_WIFI"

// Carpeta del servidor FOTA (la misma que en la consola). Ver Plan/etapa09-fota/GUIA.md
#define FOTA_URL    "http://IP_DEL_PC:8000/II16"
