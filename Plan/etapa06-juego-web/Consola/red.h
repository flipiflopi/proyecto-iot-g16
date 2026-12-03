// ============================================================================
//  RED: WiFi (cliente del router/hotspot) + MQTT. Solo desde la tarea loop()
//  (PubSubClient no es multitarea).
// ============================================================================
#pragma once
#include <Arduino.h>

typedef void (*AlMensajeMQTT)(const char *sufijo, const uint8_t *datos, unsigned int len);
typedef void (*AlConectarMQTT)();

namespace Red {
  bool   conectarWiFi(uint32_t esperaMaxMs);    // false si no conecta en ese tiempo
  bool   wifiOk();
  uint8_t canal();
  String ip();
  int    rssi();
  const char *idConsola();                       // esp32c3-XXXXXX (de la MAC)

  void   iniciarMQTT(AlMensajeMQTT alMensaje, AlConectarMQTT alConectar);
  void   bucle();                                // reconecta y atiende MQTT (sin bloquear)
  bool   mqttOk();
  bool   publicar(const char *sufijo, const char *texto, bool retenido = false);
}
