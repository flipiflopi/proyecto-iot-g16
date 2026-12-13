#include "fota.h"
#include "config.h"
#include "secrets.h"
#include "mandos.h"
#include <WiFi.h>
#if FOTA_HTTPS
#include <WiFiClientSecure.h>
#endif
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <Preferences.h>

#ifndef FOTA_URL
#define FOTA_URL ""          // secrets.h antiguo, sin FOTA: la consola funciona igual
#endif

namespace {
  enum Estado : uint8_t { INACTIVA, MANDOS };
  const char *NOMBRE[3] = {"consola", "cazador", "pajaro"};

  void (*publicarFn)(const char *) = nullptr;
  Estado estado = INACTIVA;
  bool pedida = false, conMandos = false;
  char origen[16] = "";
  int32_t vServidor[3];
  bool esperando[3];
  uint32_t tInicio[3];
  uint8_t correctos, fallos;

  String urlVersion(const char *equipo)  { return String(FOTA_URL) + "/" + equipo + ".txt"; }
  String urlFirmware(const char *equipo) { return String(FOTA_URL) + "/" + equipo + ".bin"; }
  bool esHttps() { return strncmp(FOTA_URL, "https", 5) == 0; }

  // Cliente HTTP o HTTPS según la URL (HTTPS solo si FOTA_HTTPS = 1)
  struct Cliente {
    WiFiClient normal;
#if FOTA_HTTPS
    WiFiClientSecure seguro;
    Cliente() { seguro.setInsecure(); }        // sin comprobar el certificado (el firmware no lleva la CA)
    WiFiClient &get() { return esHttps() ? (WiFiClient &)seguro : normal; }
#else
    WiFiClient &get() { return normal; }
#endif
  };

  void publicar(const char *paso, const char *equipo, int32_t version = -1, int32_t nueva = -1, const char *detalle = nullptr) {
    char b[220];
    int n = snprintf(b, sizeof(b), "\"paso\":\"%s\",\"origen\":\"%s\"", paso, origen);
    if (equipo) n += snprintf(b + n, sizeof(b) - n, ",\"equipo\":\"%s\"", equipo);
    if (version >= 0) n += snprintf(b + n, sizeof(b) - n, ",\"version\":%ld", (long)version);
    if (nueva >= 0) n += snprintf(b + n, sizeof(b) - n, ",\"nueva\":%ld", (long)nueva);
    if (detalle) snprintf(b + n, sizeof(b) - n, ",\"detalle\":\"%s\"", detalle);
    Serial.printf("[FOTA] %s %s %ld -> %ld %s\n", paso, equipo ? equipo : "", (long)version, (long)nueva, detalle ? detalle : "");
    if (publicarFn) publicarFn(b);
  }

  // Versión publicada en el servidor para un equipo (-1 si no se puede leer)
  int32_t leerVersion(const char *equipo) {
    Cliente c;
    HTTPClient http;
    http.setTimeout(5000);
    if (!http.begin(c.get(), urlVersion(equipo))) return -1;
    int codigo = http.GET();
    int32_t v = -1;
    if (codigo == HTTP_CODE_OK) {
      String t = http.getString();
      t.trim();
      if (t.length() && isDigit(t[0])) v = t.toInt();
    }
    http.end();
    return v;
  }

  void actualizarConsola() {
    if (vServidor[0] < 0) { publicar("error", "consola", FW_CONSOLA, -1, "no se pudo leer la version del servidor"); fallos++; return; }
    if (vServidor[0] <= FW_CONSOLA) { publicar("al_dia", "consola", FW_CONSOLA); return; }
    publicar("descargando", "consola", FW_CONSOLA, vServidor[0]);
    Preferences p;                      // para decir "actualizada" al volver a arrancar
    p.begin("fota", false);
    p.putInt("antes", FW_CONSOLA);
    p.putString("origen", origen);
    p.end();
    delay(300);                         // que salga el evento por MQTT
    Cliente c;
    httpUpdate.rebootOnUpdate(true);
    httpUpdate.onProgress([](int actual, int total) {
      static int ultimo = -10;
      int pct = total > 0 ? actual * 100 / total : 0;
      if (pct >= ultimo + 10) { ultimo = pct; Serial.printf("[FOTA] consola %d %%\n", pct); }
    });
    // Si sale bien, se reinicia dentro de update() y no se vuelve aquí
    t_httpUpdate_return r = httpUpdate.update(c.get(), urlFirmware("consola"), VERSION_CONSOLA);
    p.begin("fota", false);
    p.clear();
    p.end();
    fallos++;
    publicar("error", "consola", FW_CONSOLA, vServidor[0],
             r == HTTP_UPDATE_NO_UPDATES ? "el servidor no tiene actualizacion" : httpUpdate.getLastErrorString().c_str());
  }

  void terminar() {
    estado = INACTIVA;
    char d[40];
    snprintf(d, sizeof(d), "%u actualizados, %u errores", correctos, fallos);
    publicar("fin", nullptr, -1, -1, d);
  }

  void empezar(bool jugando) {
    pedida = false;
    if (jugando) { publicar("error", nullptr, -1, -1, "partida en marcha"); return; }
    correctos = fallos = 0;
    publicar("comprobando", nullptr);
    for (int i = 0; i < 3; i++) { esperando[i] = false; vServidor[i] = (i == 0 || conMandos) ? leerVersion(NOMBRE[i]) : -1; }
    uint32_t ahora = millis();

    for (uint8_t id = 1; conMandos && id <= 2; id++) {
      uint32_t v = Mandos::version(id);
      if (!Mandos::conectadoReal(id, ahora)) { publicar("no_conectado", NOMBRE[id]); continue; }
      if (vServidor[id] < 0) { publicar("error", NOMBRE[id], v, -1, "no se pudo leer la version del servidor"); fallos++; continue; }
      if (v == 0) { publicar("error", NOMBRE[id], -1, vServidor[id], "el mando no dice su version (firmware sin FOTA)"); fallos++; continue; }
      if ((int32_t)v >= vServidor[id]) { publicar("al_dia", NOMBRE[id], v); continue; }
      if (!Mandos::ordenar(id, ACC_FOTA, vServidor[id])) { publicar("error", NOMBRE[id], v, vServidor[id], "no se pudo enviar la orden"); fallos++; continue; }
      esperando[id] = true;
      tInicio[id] = ahora;
      publicar("mando_actualizando", NOMBRE[id], v, vServidor[id]);
    }
    if (esperando[1] || esperando[2]) estado = MANDOS;
    else { actualizarConsola(); terminar(); }
  }

  void vigilarMandos(bool jugando) {
    uint32_t ahora = millis();
    for (uint8_t id = 1; id <= 2; id++) {
      if (!esperando[id]) continue;
      uint32_t cuando;
      EstadoFota e = Mandos::estadoFota(id, &cuando);
      uint32_t v = Mandos::version(id);
      if ((int32_t)v >= vServidor[id]) {
        esperando[id] = false; correctos++;
        publicar("mando_ok", NOMBRE[id], v);
      } else if ((int32_t)(cuando - tInicio[id]) > 0 && e != FOTA_NADA) {
        esperando[id] = false; fallos++;
        publicar("error", NOMBRE[id], v, vServidor[id],
                 e == FOTA_SIN_CONFIG ? "el mando no tiene WiFi/FOTA_URL (secrets.h)" :
                 e == FOTA_AL_DIA ? "el mando no ve una version nueva en el servidor" : "fallo la descarga en el mando");
      } else if (ahora - tInicio[id] > FOTA_ESPERA_MANDO_MS) {
        esperando[id] = false; fallos++;
        publicar("error", NOMBRE[id], v, vServidor[id], "el mando no ha vuelto");
      }
    }
    if (esperando[1] || esperando[2]) return;
    if (jugando) publicar("error", "consola", FW_CONSOLA, vServidor[0], "partida en marcha: la consola no se actualiza");
    else actualizarConsola();
    terminar();
  }
}

namespace Fota {
#if FOTA_PERIODO_MIN > 0
  // Callback del temporizador (tarea "Tmr Svc"): NO hace HTTP, solo avisa a loop()
  static void cbPeriodica(TimerHandle_t) { Rtos::avisar(EV_FOTA_PERIODICA); }
#endif

  void iniciar(void (*fn)(const char *)) {
    publicarFn = fn;
#if FOTA_PERIODO_MIN > 0
    // Temporizador software periódico: cada FOTA_PERIODO_MIN minutos pide la comprobación
    TimerHandle_t t = xTimerCreate("fota", pdMS_TO_TICKS(FOTA_PERIODO_MIN * 60000UL), pdTRUE, nullptr, cbPeriodica);
    if (t) xTimerStart(t, 0);
#endif
  }

  const char *pedir(const char *o, bool mandos, bool jugando) {
    if (!strlen(FOTA_URL)) return "sin FOTA_URL en secrets.h";
#if !FOTA_HTTPS
    if (esHttps()) return "FOTA_URL es https y FOTA_HTTPS = 0 (config.h)";
#endif
    if (jugando) return "partida en marcha";
    if (pedida || estado != INACTIVA) return "ya hay una actualizacion en marcha";
    strlcpy(origen, o, sizeof(origen));
    conMandos = mandos;
    pedida = true;
    return nullptr;
  }

  void bucle(bool jugando, bool mqttOk, EventBits_t ev) {
    static bool avisoHecho = false, arranqueHecho = false;
    uint32_t ahora = millis();

    // Al volver de una actualización: decirlo una vez que haya MQTT
    if (!avisoHecho && (mqttOk || ahora > 20000)) {
      avisoHecho = true;
      Preferences p;
      p.begin("fota", false);
      int antes = p.getInt("antes", -1);
      String o = p.getString("origen", "");
      p.clear();
      p.end();
      if (antes >= 0) {
        strlcpy(origen, o.c_str(), sizeof(origen));
        publicar(antes < FW_CONSOLA ? "actualizada" : "error", "consola", antes, FW_CONSOLA,
                 antes < FW_CONSOLA ? nullptr : "la consola arranco con la version antigua");
      }
    }
#if FOTA_AL_ARRANCAR
    if (avisoHecho && !arranqueHecho) { arranqueHecho = true; pedir("arranque", false, jugando); }
#endif
    // FOTA periódica: la despierta el temporizador (EV_FOTA_PERIODICA), ya no se compara millis()
    if (ev & EV_FOTA_PERIODICA) pedir("periodica", true, jugando);

    if (pedida && estado == INACTIVA) empezar(jugando);
    else if (estado == MANDOS) vigilarMandos(jugando);
  }

  bool ocupada() { return pedida || estado != INACTIVA; }
  const char *paso() { return estado == MANDOS ? "mandos" : pedida ? "pedida" : "inactiva"; }
}
