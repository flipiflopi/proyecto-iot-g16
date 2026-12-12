#include "red.h"
#include "config.h"
#include "secrets.h"     // WIFI_SSID, WIFI_PASS, MQTT_SERVER, MQTT_PORT, MQTT_USER, MQTT_PASS
#include <WiFi.h>
#include <PubSubClient.h>

namespace {
  WiFiClient clienteWiFi;
  PubSubClient mqtt(clienteWiFi);
  char id[24] = "";
  AlMensajeMQTT cbMensaje = nullptr;
  AlConectarMQTT cbConectar = nullptr;
  const size_t LONG_GRUPO = strlen(GRUPO);

  String topic(const char *sufijo) { return String(GRUPO) + sufijo; }

  void alRecibir(char *t, byte *datos, unsigned int len) {
    if (!cbMensaje || strncmp(t, GRUPO, LONG_GRUPO) != 0) return;
    cbMensaje(t + LONG_GRUPO, datos, len);
  }

  void intentarMQTT() {
    static uint32_t tIntento = 0;
    if (mqtt.connected() || WiFi.status() != WL_CONNECTED) return;
    if (tIntento && millis() - tIntento < 5000) return;      // reintento cada 5 s sin bloquear
    tIntento = millis();
    // LWT en el topic obligatorio de la placa: si la consola se cae, el broker publica esto (retenido)
    String tConexion = String(GRUPO) + "/" + id + "/conexion";
    String will = String("{\"CHIPID\":\"") + id + "\",\"online\":false,\"tipo\":\"consola\"}";
    Serial.printf("[MQTT] Conectando a %s como %s... ", MQTT_SERVER, id);
    if (!mqtt.connect(id, MQTT_USER, MQTT_PASS, tConexion.c_str(), 1, true, will.c_str())) {
      Serial.printf("FALLO (estado %d)\n", mqtt.state());
      return;
    }
    Serial.println("OK");
    // GRUPO/+/config y GRUPO/+/orden: los del juego (GRUPO/juego/...), los de cada placa y los de grupo (GRUPO/all/...)
    mqtt.subscribe((String(GRUPO) + "/+/config").c_str(), 1);
    mqtt.subscribe((String(GRUPO) + "/+/orden").c_str(), 1);
    mqtt.subscribe(topic(SUF_ACK).c_str(), 1);
    String hola = String("{\"online\":true,\"consola\":\"") + id + "\",\"ip\":\"" + WiFi.localIP().toString() +
                  "\",\"version\":\"" VERSION_CONSOLA "\",\"grupo\":\"" GRUPO "\"}";
    mqtt.publish(topic(SUF_CONEXION).c_str(), hola.c_str(), true);
    String holaPlaca = String("{\"CHIPID\":\"") + id + "\",\"online\":true,\"tipo\":\"consola\",\"version\":" + FW_CONSOLA +
                       ",\"IP\":\"" + WiFi.localIP().toString() + "\"}";
    mqtt.publish(tConexion.c_str(), holaPlaca.c_str(), true);
    if (cbConectar) cbConectar();
  }
}

namespace Red {
  bool conectarWiFi(uint32_t esperaMaxMs) {
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);                  // si duerme, pierde paquetes ESP-NOW
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);    // muchas ESP32-C3 conectan mejor con potencia reducida
    uint8_t mac[6];
    WiFi.macAddress(mac);
    snprintf(id, sizeof(id), "esp32c3-%02X%02X%02X", mac[3], mac[4], mac[5]);
    Serial.printf("Conectando a la WiFi \"%s\"", WIFI_SSID);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED) {
      delay(300);
      Serial.print(".");
      if (millis() - t0 > esperaMaxMs) { Serial.println(" NO conecta"); return false; }
    }
    WiFi.setTxPower(TX_POTENCIA_CONECTADO);  // ya conectada: más potencia para que el router la oiga bien
    Serial.printf(" OK. IP %s, canal %u, RSSI %d dBm\n", WiFi.localIP().toString().c_str(), WiFi.channel(), WiFi.RSSI());
    return true;
  }

  bool wifiOk() { return WiFi.status() == WL_CONNECTED; }
  uint8_t canal() { return WiFi.channel(); }
  String ip() { return WiFi.localIP().toString(); }
  int rssi() { return WiFi.RSSI(); }
  const char *idConsola() { return id; }

  void iniciarMQTT(AlMensajeMQTT alMensaje, AlConectarMQTT alConectar) {
    cbMensaje = alMensaje;
    cbConectar = alConectar;
    mqtt.setServer(MQTT_SERVER, MQTT_PORT);
    mqtt.setCallback(alRecibir);
    mqtt.setBufferSize(2048);              // el resultado de una partida ocupa ~1 KB
    mqtt.setKeepAlive(15);
    mqtt.setSocketTimeout(3);
  }

  void bucle() {
    intentarMQTT();
    mqtt.loop();
  }

  bool mqttOk() { return mqtt.connected(); }

  bool publicar(const char *sufijo, const char *texto, bool retenido) {
    if (!mqtt.connected()) return false;
    return mqtt.publish(topic(sufijo).c_str(), texto, retenido);
  }
}
