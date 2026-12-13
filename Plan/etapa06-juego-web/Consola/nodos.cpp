#include "nodos.h"
#include "config.h"
#include "mandos.h"
#include "red.h"
#include "rtos.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include <Preferences.h>

namespace {
  const char *TIPO[3] = {"consola", "cazador", "pajaro"};
  void (*eventoFn)(const char *, const char *) = nullptr;

  uint32_t envia[3];                      // periodo de "datos" de cada placa (s)
  bool     datosYa[3];                    // true = publicar los datos en cuanto se pueda (al arrancar, al cambiar "envia", al volver un mando)
  TimerHandle_t tmrDatos[3];              // temporizador periódico de "datos" de cada placa (periodo = envia[i] s)
  TimerHandle_t tmrVigilar = nullptr;     // temporizador que revisa la conexión de los mandos
  char     idPub[3][24];                  // id con el que se publicó la conexión
  bool     onlinePub[3];
  bool     republicar = false;

  // Callbacks de los temporizadores: se ejecutan en la tarea "Tmr Svc". NO publican nada
  // (MQTT bloquearía esa tarea): solo avisan a loop() con un bit del EventGroup.
  void cbDatos(TimerHandle_t t) { Rtos::avisar(EV_DATOS_CONSOLA << (uint8_t)(uintptr_t)pvTimerGetTimerID(t)); }
  void cbVigilar(TimerHandle_t) { Rtos::avisar(EV_VIGILAR_NODOS); }

  // Cambia el periodo de "datos" de la placa i y reinicia su temporizador (se llama desde loop(), no desde una ISR)
  void periodoDatos(uint8_t i) {
    if (tmrDatos[i]) xTimerChangePeriod(tmrDatos[i], pdMS_TO_TICKS(envia[i] * 1000UL), pdMS_TO_TICKS(10));
  }

  void chipId(const uint8_t *mac, char *b) { snprintf(b, 24, "esp32c3-%02X%02X%02X", mac[3], mac[4], mac[5]); }

  String sufijo(const char *id, const char *tipo) { return String("/") + id + "/" + tipo; }

  void guardarEnvia(uint8_t i) {
    Preferences p;
    p.begin("nodos", false);
    char k[4] = {'e', char('0' + i), 0};
    p.putUInt(k, envia[i]);
    p.end();
  }

  void publicarConexionMando(uint8_t id, const char *chip, bool online) {
    JsonDocument d;
    d["CHIPID"] = chip;
    d["online"] = online;
    d["tipo"] = TIPO[id];
    d["via"] = Red::idConsola();          // la consola publica en su nombre
    String s;
    serializeJson(d, s);
    Red::publicar(sufijo(chip, "conexion").c_str(), s.c_str(), true);
  }

  void publicarDatos(uint8_t i, uint32_t ahora, const char *fase) {
    JsonDocument d;
    if (i == 0) {
      d["CHIPID"] = Red::idConsola();
      d["tipo"] = "consola";
      d["Uptime"] = ahora;
      JsonObject w = d["Wifi"].to<JsonObject>();
      w["SSId"] = WiFi.SSID();
      w["IP"] = WiFi.localIP().toString();
      w["RSSI"] = WiFi.RSSI();
      d["version"] = FW_CONSOLA;
      d["fase"] = fase;
      d["heap"] = ESP.getFreeHeap();
    } else {
      InfoMando m;
      if (!Mandos::info(i, m)) return;
      d["CHIPID"] = idPub[i];
      d["tipo"] = TIPO[i];
      d["via"] = Red::idConsola();
      d["online"] = onlinePub[i];
      d["version"] = m.version;
      d["RSSI"] = m.rssi;                 // del último paquete ESP-NOW
      d["visto_hace_ms"] = m.tUltimo ? max((int32_t)(ahora - m.tUltimo), (int32_t)0) : -1;   // el paquete puede ser posterior a "ahora"
      d["paquetes"] = m.paquetes;
      d["perdidos"] = m.perdidos;
      d["yaw"] = roundf(m.yaw * 10) / 10;
      d["pitch"] = roundf(m.pitch * 10) / 10;
      d["roll"] = roundf(m.roll * 10) / 10;
    }
    d["envia"] = envia[i];
    String s;
    serializeJson(d, s);
    Red::publicar(sufijo(i == 0 ? Red::idConsola() : idPub[i], "datos").c_str(), s.c_str());
  }

  // ¿A qué placas va dirigido? bit0 consola, bit1 cazador, bit2 pájaro
  uint8_t destino(const char *nodo) {
    if (strcmp(nodo, "all") == 0) return 0b111;
    if (strcmp(nodo, Red::idConsola()) == 0) return 0b001;
    uint8_t r = 0;
    for (uint8_t i = 1; i <= 2; i++) if (idPub[i][0] && strcmp(nodo, idPub[i]) == 0) r |= 1 << i;
    return r;
  }

  uint8_t patron(const char *t) {
    static const char *n[] = {"", "corta", "doble", "larga", "triple", "suave"};
    for (uint8_t i = 1; i <= VIB_SUAVE; i++) if (t && strcmp(t, n[i]) == 0) return i;
    return VIB_CORTA;
  }
  uint8_t color(const char *t) {
    static const char *n[] = {"auto", "verde", "rojo", "azul", "amarillo", "blanco", "apagado"};
    for (uint8_t i = 0; i <= LED_APAGADO; i++) if (t && strcmp(t, n[i]) == 0) return i;
    return LED_AUTO;
  }
}

namespace Nodos {
  void iniciar(void (*publicarEvento)(const char *, const char *)) {
    eventoFn = publicarEvento;
    Preferences p;
    p.begin("nodos", true);
    for (uint8_t i = 0; i < 3; i++) {
      char k[4] = {'e', char('0' + i), 0};
      envia[i] = p.getUInt(k, DATOS_PERIODO_S);
      datosYa[i] = true;                  // primera publicación en cuanto haya MQTT
      idPub[i][0] = 0;
      onlinePub[i] = false;
    }
    p.end();

    // Temporizadores software (auto-recarga): uno por placa para "datos" y uno para vigilar la conexión de los mandos
    for (uint8_t i = 0; i < 3; i++) {
      tmrDatos[i] = xTimerCreate("datos", pdMS_TO_TICKS(envia[i] * 1000UL), pdTRUE, (void *)(uintptr_t)i, cbDatos);
      if (tmrDatos[i]) xTimerStart(tmrDatos[i], 0);
    }
    tmrVigilar = xTimerCreate("nodos", pdMS_TO_TICKS(NODOS_VIGILAR_MS), pdTRUE, nullptr, cbVigilar);
    if (tmrVigilar) xTimerStart(tmrVigilar, 0);
  }

  uint32_t periodoDatosS(uint8_t i) { return i < 3 ? envia[i] : 0; }

  void alConectarMQTT() { republicar = true; }

  const char *idMando(uint8_t id) { return (id >= 1 && id <= 2) ? idPub[id] : ""; }

  bool alMensaje(const char *nodo, const char *tipo, const char *txt, unsigned int len) {
    uint8_t dest = destino(nodo);
    if (!dest) return false;              // otra placa del grupo (o un mando que aún no conocemos)
    JsonDocument d;
    if (len && deserializeJson(d, txt, len)) { Serial.printf("[NODOS] %s/%s: JSON no válido\n", nodo, tipo); return true; }
    char extra[160];

    if (strcmp(tipo, "config") == 0) {
      if (!d["envia"].is<int>()) return true;               // null o ausente: no cambia
      int e = d["envia"].as<int>();
      if (e < 1 || e > 3600) { Serial.printf("[NODOS] %s: envia=%d fuera de rango (1..3600)\n", nodo, e); return true; }
      for (uint8_t i = 0; i < 3; i++) {
        if (!(dest & (1 << i))) continue;
        envia[i] = e;
        guardarEnvia(i);
        datosYa[i] = true;                // publicar ya los datos con el periodo nuevo
        periodoDatos(i);                  // xTimerChangePeriod: el temporizador arranca de nuevo con el periodo nuevo
        Serial.printf("[NODOS] %s (%s): datos cada %d s\n", i == 0 ? Red::idConsola() : idPub[i], TIPO[i], e);
      }
      snprintf(extra, sizeof(extra), "\"nodo\":\"%s\",\"envia\":%d", nodo, e);
      if (eventoFn) eventoFn("config_nodo", extra);
    } else if (strcmp(tipo, "orden") == 0) {
      const char *o = d["orden"] | "";
      bool vib = strcmp(o, "vibrar") == 0, led = strcmp(o, "led") == 0;
      if (!vib && !led) { Serial.printf("[NODOS] %s: orden \"%s\" desconocida (vibrar, led)\n", nodo, o); return true; }
      for (uint8_t i = 1; i <= 2; i++) {
        if (!(dest & (1 << i))) continue;
        bool ok = vib ? Mandos::ordenar(i, ACC_VIBRAR, patron(d["patron"])) : Mandos::ordenar(i, ACC_LED, color(d["color"]));
        snprintf(extra, sizeof(extra), "\"orden\":\"%s\",\"origen\":\"%s\",\"ok\":%s,\"mando\":\"%s\",\"valor\":\"%s\"",
                 o, strcmp(nodo, "all") == 0 ? "all" : "nodo", ok ? "true" : "false", TIPO[i],
                 vib ? (const char *)(d["patron"] | "corta") : (const char *)(d["color"] | "auto"));
        if (eventoFn) eventoFn("orden", extra);
      }
    }
    return true;
  }

  // "ev" = bits del EventGroup que han despertado a loop() (los activan los temporizadores)
  void bucle(uint32_t ahora, const char *fase, EventBits_t ev) {
    if (!Red::mqttOk()) return;

    // Conexión de los mandos (en su nombre): cambia de id, se pierde o vuelve.
    // Solo cuando lo pide el temporizador (cada NODOS_VIGILAR_MS) o al (re)conectar MQTT.
    for (uint8_t i = 1; (republicar || (ev & EV_VIGILAR_NODOS)) && i <= 2; i++) {
      InfoMando m;
      if (!Mandos::info(i, m)) continue;  // nunca visto
      char chip[24];
      chipId(m.mac, chip);
      // Con signo: si llega un paquete DESPUÉS de tomar "ahora", tUltimo > ahora y la resta sin
      // signo daba ~4.000 millones -> OFFLINE falso (el cazador parpadeaba online/OFFLINE sin parar)
      bool online = m.tUltimo && (int32_t)(ahora - m.tUltimo) < (int32_t)NODO_PERDIDO_MS;
      if (strcmp(chip, idPub[i]) != 0) {  // otra placa hace ahora de este mando
        if (idPub[i][0]) publicarConexionMando(i, idPub[i], false);
        strlcpy(idPub[i], chip, sizeof(idPub[i]));
        onlinePub[i] = !online;           // fuerza publicar abajo
      }
      if (online != onlinePub[i] || republicar) {
        onlinePub[i] = online;
        publicarConexionMando(i, chip, online);
        Serial.printf("[NODOS] %s (%s) %s\n", chip, TIPO[i], online ? "online" : "OFFLINE");
        if (online) datosYa[i] = true;
      }
    }

    // Datos periódicos (la consola siempre; los mandos solo si están conectados).
    // Se publican cuando el temporizador de esa placa avisa (bit EV_DATOS_*) o si hay una petición "ya".
    for (uint8_t i = 0; i < 3; i++) {
      if (i > 0 && !onlinePub[i]) continue;
      if (republicar || datosYa[i] || (ev & (EV_DATOS_CONSOLA << i))) {
        datosYa[i] = false;
        publicarDatos(i, ahora, fase);
      }
    }
    republicar = false;
  }
}
