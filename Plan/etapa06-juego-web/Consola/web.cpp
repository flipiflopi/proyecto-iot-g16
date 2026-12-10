#include "web.h"
#include "config.h"
#include "mandos.h"
#include "pagina.h"
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>

namespace {
  AsyncWebServer servidor(80);
  AsyncWebSocket ws("/ws");
  volatile bool infoPedida = false;
  SemaphoreHandle_t cerrojo = nullptr;
  String estadoJson = "{}", configJson = "{}";

  // Mando virtual: "v,<id>,<yaw>,<pitch>,<roll>,<boton>"
  void mandoVirtual(const char *s) {
    int id, b;
    float yaw, pitch, roll;
    if (sscanf(s, "v,%d,%f,%f,%f,%d", &id, &yaw, &pitch, &roll, &b) == 5)
      Mandos::inyectarVirtual(id, yaw, pitch, roll, b != 0, millis());
  }

  void alEvento(AsyncWebSocket *s, AsyncWebSocketClient *c, AwsEventType tipo, void *arg, uint8_t *d, size_t len) {
    if (tipo == WS_EVT_CONNECT) {
      Serial.printf("[WEB] Navegador #%u conectado desde %s\n", c->id(), c->remoteIP().toString().c_str());
      infoPedida = true;
    } else if (tipo == WS_EVT_DISCONNECT) {
      Serial.printf("[WEB] Navegador #%u desconectado\n", c->id());
    } else if (tipo == WS_EVT_DATA) {
      AwsFrameInfo *info = (AwsFrameInfo *)arg;
      if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT && len < 64) {
        char b[64];
        memcpy(b, d, len);
        b[len] = 0;
        if (b[0] == 'v') mandoVirtual(b);
        else if (b[0] == 'i') infoPedida = true;
      }
    }
  }

  // El cerrojo se crea al primer uso: setup() llama a fijarConfig() ANTES de Web::iniciar()
  // y con el cerrojo aún sin crear la consola se reiniciaba (assert en xQueueSemaphoreTake).
  void asegurarCerrojo() {
    if (!cerrojo) cerrojo = xSemaphoreCreateMutex();
  }

  String leer(const String &s) {
    asegurarCerrojo();
    xSemaphoreTake(cerrojo, portMAX_DELAY);
    String copia = s;
    xSemaphoreGive(cerrojo);
    return copia;
  }
}

namespace Web {
  void iniciar() {
    asegurarCerrojo();
    ws.onEvent(alEvento);
    servidor.addHandler(&ws);
    servidor.on("/", HTTP_GET, [](AsyncWebServerRequest *r) { r->send(200, "text/html; charset=utf-8", PAGINA); });
    servidor.on("/api/estado", HTTP_GET, [](AsyncWebServerRequest *r) {
      AsyncWebServerResponse *res = r->beginResponse(200, "application/json", leer(estadoJson));
      res->addHeader("Access-Control-Allow-Origin", "*");
      r->send(res);
    });
    servidor.on("/api/config", HTTP_GET, [](AsyncWebServerRequest *r) {
      AsyncWebServerResponse *res = r->beginResponse(200, "application/json", leer(configJson));
      res->addHeader("Access-Control-Allow-Origin", "*");
      r->send(res);
    });
    servidor.onNotFound([](AsyncWebServerRequest *r) { r->send(404, "text/plain", "No existe"); });
    servidor.begin();
  }

  void enviar(const char *texto) {
    if (ws.count() == 0 || !ws.availableForWriteAll()) return;
    ws.textAll(texto);
  }

  bool pideInfo() {
    bool p = infoPedida;
    infoPedida = false;
    return p;
  }

  uint8_t navegadores() { return ws.count(); }
  void limpiar() { ws.cleanupClients(); }

  void fijarEstado(const String &json) {
    asegurarCerrojo();
    xSemaphoreTake(cerrojo, portMAX_DELAY);
    estadoJson = json;
    xSemaphoreGive(cerrojo);
  }
  void fijarConfig(const String &json) {
    asegurarCerrojo();
    xSemaphoreTake(cerrojo, portMAX_DELAY);
    configJson = json;
    xSemaphoreGive(cerrojo);
  }
}
