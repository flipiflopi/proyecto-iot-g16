#include "registro.h"
#include "config.h"
#include <ArduinoJson.h>
#include <Preferences.h>
#include <time.h>

namespace {
  Preferences nvs;
  String consola;
  // Anillo de pendientes en flash: claves p0..pN (id) y r0..rN (json)
  String ids[RESULTADOS_PENDIENTES];

  String clave(char letra, int i) { return String(letra) + i; }

  void copiar(char *dst, size_t n, JsonVariantConst v) {
    if (!v.is<const char *>()) return;
    strlcpy(dst, v.as<const char *>(), n);
  }
  float redondear(float v, int dec) { float f = powf(10, dec); return roundf(v * f) / f; }
}

namespace Registro {
  void iniciar(const char *idConsola) {
    consola = idConsola;
    nvs.begin("consola", false);
    for (int i = 0; i < RESULTADOS_PENDIENTES; i++) ids[i] = nvs.getString(clave('p', i).c_str(), "");
  }

  // ---------- Configuración ----------
  bool configDesdeJson(const char *json, size_t len, ConfigJuego &c) {
    JsonDocument d;
    if (deserializeJson(d, json, len)) return false;
    if (!d.is<JsonObject>()) return false;
    copiar(c.cazador, sizeof(c.cazador), d["cazador"]);
    copiar(c.pajaro, sizeof(c.pajaro), d["pajaro"]);
    copiar(c.escenario, sizeof(c.escenario), d["escenario"]);
    if (d["duracion_s"].is<float>())            c.duracion_s = d["duracion_s"].as<float>();
    if (d["vidas_pajaro"].is<float>())          c.vidas_pajaro = d["vidas_pajaro"].as<float>();
    if (d["balas_cargador"].is<float>())        c.balas_cargador = d["balas_cargador"].as<float>();
    if (d["radio_impacto_px"].is<float>())      c.radio_impacto_px = d["radio_impacto_px"].as<float>();
    if (d["invulnerable_s"].is<float>())        c.invulnerable_s = d["invulnerable_s"];
    if (d["cadencia_s"].is<float>())            c.cadencia_s = d["cadencia_s"];
    if (d["recarga_s"].is<float>())             c.recarga_s = d["recarga_s"];
    if (d["turbo_s"].is<float>())               c.turbo_s = d["turbo_s"];
    if (d["turbo_espera_s"].is<float>())        c.turbo_espera_s = d["turbo_espera_s"];
    if (d["sensibilidad_px_grado"].is<float>()) c.sensibilidad_px_grado = d["sensibilidad_px_grado"];
    if (d["velocidad_pajaro"].is<float>())      c.velocidad_pajaro = d["velocidad_pajaro"].as<float>();
    c.limitar();
    return true;
  }

  static void configAObjeto(const ConfigJuego &c, JsonObject o, bool conNombres) {
    if (conNombres) {
      o["cazador"] = c.cazador;
      o["pajaro"] = c.pajaro;
    }
    o["escenario"] = c.escenario;
    o["duracion_s"] = c.duracion_s;
    o["vidas_pajaro"] = c.vidas_pajaro;
    o["balas_cargador"] = c.balas_cargador;
    o["radio_impacto_px"] = c.radio_impacto_px;
    o["invulnerable_s"] = redondear(c.invulnerable_s, 2);
    o["cadencia_s"] = redondear(c.cadencia_s, 2);
    o["recarga_s"] = redondear(c.recarga_s, 2);
    o["turbo_s"] = redondear(c.turbo_s, 2);
    o["turbo_espera_s"] = redondear(c.turbo_espera_s, 2);
    o["sensibilidad_px_grado"] = redondear(c.sensibilidad_px_grado, 2);
    o["velocidad_pajaro"] = c.velocidad_pajaro;
  }

  String configAJson(const ConfigJuego &c) {
    JsonDocument d;
    configAObjeto(c, d.to<JsonObject>(), true);
    String s;
    serializeJson(d, s);
    return s;
  }

  void guardarConfig(const ConfigJuego &c) { nvs.putString("cfg", configAJson(c)); }

  bool cargarConfig(ConfigJuego &c) {
    String s = nvs.getString("cfg", "");
    if (s.isEmpty()) return false;
    return configDesdeJson(s.c_str(), s.length(), c);
  }

  // ---------- Partidas ----------
  String nuevaPartidaId() {
    uint32_t n = nvs.getUInt("n", 0) + 1;
    nvs.putUInt("n", n);
    char b[40];
    snprintf(b, sizeof(b), "%s-%04lu", consola.c_str(), (unsigned long)n);
    return String(b);
  }

  String fechaIso() {
    time_t ahora = time(nullptr);
    if (ahora < 1700000000) return "";       // sin NTP todavía
    struct tm t;
    gmtime_r(&ahora, &t);
    char b[25];
    strftime(b, sizeof(b), "%Y-%m-%dT%H:%M:%SZ", &t);
    return String(b);
  }

  String resultadoAJson(const char *partidaId, const char *inicioIso, const ConfigJuego &c,
                        const Estadisticas &e, const EstadisticasMando &caz, const EstadisticasMando &paj) {
    JsonDocument d;
    d["partida_id"] = partidaId;
    d["consola"] = consola;
    d["version"] = VERSION_CONSOLA;
    d["origen"] = "consola";
    if (inicioIso && inicioIso[0]) d["inicio"] = inicioIso; else d["inicio"] = nullptr;
    d["escenario"] = c.escenario;
    d["duracion_s"] = c.duracion_s;
    d["duracion_real_s"] = redondear(e.duracion_real_s, 2);
    d["motivo"] = nombreMotivo(e.motivo);
    d["ganador"] = nombreGanador(e.ganador);
    d["valida"] = e.motivo != MOTIVO_PARADA;    // las paradas a mano no cuentan para el ranking
    configAObjeto(c, d["config"].to<JsonObject>(), false);

    JsonObject cz = d["cazador"].to<JsonObject>();
    cz["nombre"] = c.cazador;
    cz["puntos"] = e.puntos_cazador;
    cz["impactos"] = e.impactos;
    cz["disparos"] = e.disparos;
    cz["precision_pct"] = e.disparos ? (int)lroundf(100.0f * e.impactos / e.disparos) : 0;
    cz["recargas"] = e.recargas;
    cz["sin_balas"] = e.sin_balas;
    cz["bonus"] = e.bonus;
    cz["segundos_apuntado"] = redondear(e.segundos_apuntado, 1);
    JsonArray ti = cz["tiempos_impacto_s"].to<JsonArray>();
    JsonArray pi = cz["puntos_impacto"].to<JsonArray>();
    for (int i = 0; i < e.impactos && i < MAX_IMPACTOS; i++) { ti.add(redondear(e.t_impacto[i], 2)); pi.add(e.puntos_impacto[i]); }

    JsonObject pj = d["pajaro"].to<JsonObject>();
    pj["nombre"] = c.pajaro;
    pj["puntos"] = e.puntos_pajaro;
    pj["vidas_iniciales"] = c.vidas_pajaro;
    pj["vidas_restantes"] = e.vidas_restantes;
    pj["segundos_vivo"] = redondear(e.segundos_vivo, 2);
    pj["turbos"] = e.turbos;
    pj["veces_apuntado"] = e.apuntado_veces;

    JsonObject md = d["mandos"].to<JsonObject>();
    const EstadisticasMando *ms[2] = {&caz, &paj};
    const char *nom[2] = {"cazador", "pajaro"};
    for (int i = 0; i < 2; i++) {
      JsonObject o = md[nom[i]].to<JsonObject>();
      o["paquetes"] = ms[i]->paquetes;
      o["perdidos"] = ms[i]->perdidos;
      o["virtual"] = ms[i]->virtual_;
      o["mac"] = ms[i]->mac;
    }
    String s;
    serializeJson(d, s);
    return s;
  }

  // ---------- Pendientes ----------
  void guardarPendiente(const String &partidaId, const String &json) {
    int libre = -1;
    for (int i = 0; i < RESULTADOS_PENDIENTES; i++) if (ids[i].isEmpty()) { libre = i; break; }
    if (libre < 0) {
      // Lleno: se sustituye el más antiguo (número de partida más bajo)
      libre = 0;
      for (int i = 1; i < RESULTADOS_PENDIENTES; i++) if (ids[i] < ids[libre]) libre = i;
      Serial.printf("[REGISTRO] Sin hueco: se descarta %s\n", ids[libre].c_str());
    }
    nvs.putString(clave('r', libre).c_str(), json);
    nvs.putString(clave('p', libre).c_str(), partidaId);
    ids[libre] = partidaId;
  }

  bool siguientePendiente(String &partidaId, String &json) {
    int mejor = -1;
    for (int i = 0; i < RESULTADOS_PENDIENTES; i++)
      if (!ids[i].isEmpty() && (mejor < 0 || ids[i] < ids[mejor])) mejor = i;
    if (mejor < 0) return false;
    partidaId = ids[mejor];
    json = nvs.getString(clave('r', mejor).c_str(), "");
    if (json.isEmpty()) { confirmar(partidaId.c_str()); return false; }
    return true;
  }

  void confirmar(const char *partidaId) {
    for (int i = 0; i < RESULTADOS_PENDIENTES; i++) {
      if (ids[i].isEmpty() || ids[i] != partidaId) continue;
      nvs.remove(clave('r', i).c_str());
      nvs.remove(clave('p', i).c_str());
      ids[i] = "";
    }
  }

  uint8_t pendientes() {
    uint8_t n = 0;
    for (int i = 0; i < RESULTADOS_PENDIENTES; i++) if (!ids[i].isEmpty()) n++;
    return n;
  }
}
