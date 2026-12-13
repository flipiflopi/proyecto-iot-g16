/*
  ============================================================================
  CONSOLA "CAZADOR vs. PÁJARO" (ESP32-C3 base)
  ============================================================================
  La consola ES el juego: guarda la partida en su memoria, decide los impactos
  y los puntos, manda la vibración a los mandos y sirve la página web. El PC
  solo dibuja (navegador) y Node-RED solo configura y guarda en MongoDB.

     mandos --ESP-NOW-->  CONSOLA  --WebSocket 50 Hz--> navegador (dibuja)
                          (juego)  <--MQTT config/orden/ack-- Node-RED (dashboards)
                                   --MQTT estado/evento/resultado--> Node-RED -> MongoDB

  Módulos (cada uno en su archivo, se pueden cambiar por separado):
    config.h      lo que se cambia para otro equipo (grupo, pines, opciones)
    protocolo.h   mensajes ESP-NOW (el mismo archivo en MandoConsola)
    juego.*       la lógica del juego, C++ puro (sin WiFi ni Arduino)
    mandos.*      ESP-NOW: emparejamiento, orientación, vibración, mando virtual
    red.*         WiFi + MQTT
    registro.*    JSON de configuración y resultados; partidas pendientes en flash
    web.* pagina.h servidor web + WebSocket + página
    fota.*        actualizar consola y mandos por WiFi (etapa 9)
    nodos.*       topics obligatorios de cada placa (GRUPO/<CHIPID>/...), también en nombre de los mandos
    rtos.*        EventGroup + bits con los que los temporizadores despiertan a loop() (etapa 13)
  Contrato MQTT: Plan/CONTRATO-MQTT.md

  Librerías: "ESP Async WebServer" y "Async TCP" (ESP32Async), "PubSubClient",
  "ArduinoJson" (7.x). Copiad secrets.example.h como secrets.h y rellenadlo.
  Monitor serie (115200): i = iniciar, p = parar, r = reiniciar, s = estado, u = FOTA.
  ============================================================================
*/
#include <WiFi.h>
#include <ArduinoJson.h>
#include <time.h>
#include "config.h"
#include "protocolo.h"
#include "juego.h"
#include "mandos.h"
#include "red.h"
#include "registro.h"
#include "web.h"
#include "fota.h"
#include "nodos.h"
#include "rtos.h"

// ---------------- FreeRTOS en la consola ----------------
//  TAREAS:          tareaJuego (50 Hz), tareaMandos (ESP-NOW) y loop() = tarea de red/MQTT
//  COLAS:           colaOrdenes (loop -> juego), colaSalida (juego -> loop), colaRx (ESP-NOW -> mandos)
//  MUTEX/SECCIONES: cerrojo del WebSocket (web.cpp), taskENTER_CRITICAL en la foto compartida
//  EVENT GROUP:     Rtos::eventos (rtos.h): loop() duerme en xEventGroupWaitBits() hasta que
//                   un temporizador o una tarea le pone un bit
//  TEMPORIZADORES (xTimerCreate, software, tarea "Tmr Svc"). Su callback solo pone un bit:
//                   estado MQTT 1 s / 5 s  -> EV_PUBLICAR_ESTADO     (aquí abajo)
//                   reintento de resultado -> EV_REINTENTO_RESULTADO (aquí abajo)
//                   limpiar WebSockets     -> EV_LIMPIAR_WEB         (aquí abajo)
//                   datos de cada placa    -> EV_DATOS_*             (nodos.cpp, periodo "envia")
//                   vigilar mandos         -> EV_VIGILAR_NODOS       (nodos.cpp)
//                   FOTA periódica         -> EV_FOTA_PERIODICA      (fota.cpp)
//                   Detalle en Plan/etapa13-api-rest-y-temporizadores/TEMPORIZADORES.md
// ---------------- Comunicación entre tareas ----------------
// loop() (MQTT, botón)  --colaOrdenes-->  tareaJuego (50 Hz)  --colaSalida-->  loop() (MQTT)
enum TipoOrden : uint8_t { ORD_INICIAR, ORD_PARAR, ORD_REINICIAR, ORD_CONFIG };
struct Orden {
  TipoOrden tipo;
  char partidaId[40];
  char inicio[25];
  ConfigJuego cfg;
};

enum TipoSalida : uint8_t { SAL_EVENTO, SAL_MANDO, SAL_RESULTADO };
struct Salida {
  TipoSalida tipo;
  Evento ev;              // SAL_EVENTO
  uint8_t mando;          // SAL_MANDO: 1/2
  bool conectado, virt;   // SAL_MANDO
  String *json;           // SAL_RESULTADO (lo libera loop)
  char partidaId[40];
};

QueueHandle_t colaOrdenes, colaSalida;
Juego juego;                       // SOLO lo toca tareaJuego
portMUX_TYPE cerrojoFoto = portMUX_INITIALIZER_UNLOCKED;
Foto fotoCompartida;               // copia para loop() (estado MQTT)
char partidaActual[40] = "";
ConfigJuego cfgActual;             // copia de la config para loop()
// Aviso "la fase ha cambiado, publica el estado ya": ahora es un bit del EventGroup (antes un volatile bool)
inline void avisarCambioFase() { Rtos::avisar(EV_PUBLICAR_ESTADO); }

TimerHandle_t tmrEstado, tmrReintento, tmrLimpiarWeb;
uint32_t periodoEstadoMs = ESTADO_REPOSO_MS;   // periodo actual del temporizador de estado (solo lo toca loop())

// Callbacks: se ejecutan en la tarea "Tmr Svc"; NO publican, solo avisan a loop()
void cbEstado(TimerHandle_t)     { Rtos::avisar(EV_PUBLICAR_ESTADO); }
void cbReintento(TimerHandle_t)  { Rtos::avisar(EV_REINTENTO_RESULTADO); }
void cbLimpiarWeb(TimerHandle_t) { Rtos::avisar(EV_LIMPIAR_WEB); }

// ---------------- LED y botón de la consola ----------------
void led(uint8_t r, uint8_t g, uint8_t b) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  rgbLedWrite(PIN_LED_BASE, r, g, b);
#else
  neopixelWrite(PIN_LED_BASE, r, g, b);
#endif
}

void ledFase(Fase f, Ganador g) {
  const uint8_t B = BRILLO_LED;
  switch (f) {
    case FASE_ESPERANDO:    led(0, 0, B); break;                       // azul
    case FASE_CUENTA_ATRAS: led(B, B * 0.7, 0); break;                 // amarillo
    case FASE_JUGANDO:      led(0, B, 0); break;                       // verde
    case FASE_FIN:          if (g == GANA_CAZADOR) led(B, B / 4, 0);   // naranja: gana el cazador
                            else if (g == GANA_PAJARO) led(0, B / 2, B); // celeste: gana el pájaro
                            else led(B / 2, 0, B / 2);                 // morado: parada
                            break;
  }
}

// ---------------- Tarea del juego: 50 Hz ----------------
void vibrar(uint8_t id, PatronVibracion p) { Mandos::ordenar(id, ACC_VIBRAR, p); }

void salida(const Salida &s) {
  if (xQueueSend(colaSalida, &s, 0) != pdTRUE && s.tipo == SAL_RESULTADO) {
    // No debería pasar (cola de 24), pero el resultado nunca se pierde: se guarda directamente
    Registro::guardarPendiente(s.partidaId, *s.json);
    delete s.json;
  }
}

void enviarInfo() {
  const ConfigJuego &c = juego.config();
  String j = Registro::configAJson(c);
  JsonDocument d;
  deserializeJson(d, j);
  d["t"] = "info";
  d["partida_id"] = partidaActual;
  d["W"] = ANCHO_MUNDO;
  d["H"] = ALTO_MUNDO;
  d["version"] = VERSION_CONSOLA;
  d["virtual"] = MANDO_VIRTUAL;
  String s;
  serializeJson(d, s);
  Web::enviar(s.c_str());
}

void tareaJuego(void *) {
  TickType_t siguiente = xTaskGetTickCount();
  EntradaMando caz, paj;
  bool conCaz = false, conPaj = false;
  char inicioIso[25] = "";
  EstadisticasMando base1 = {}, base2 = {};   // contadores al empezar la partida
  char buf[256];

  while (true) {
    vTaskDelayUntil(&siguiente, pdMS_TO_TICKS(PERIODO_JUEGO_MS));
    uint32_t ahora = millis();
    Fase antes = juego.fase();

    // 1) Órdenes desde loop() (MQTT o botón)
    Orden o;
    while (xQueueReceive(colaOrdenes, &o, 0) == pdTRUE) {
      if (o.tipo == ORD_CONFIG) {
        juego.configurar(o.cfg);
        enviarInfo();
      } else if (o.tipo == ORD_INICIAR) {
        if (juego.iniciar(ahora)) {
          strlcpy(partidaActual, o.partidaId, sizeof(partidaActual));
          strlcpy(inicioIso, o.inicio, sizeof(inicioIso));
          Mandos::estadisticas(1, base1, ahora);
          Mandos::estadisticas(2, base2, ahora);
          enviarInfo();
        }
      } else if (o.tipo == ORD_PARAR) juego.parar(ahora);
      else if (o.tipo == ORD_REINICIAR) juego.reiniciar();
    }

    // 2) Mandos
    Mandos::leer(MANDO_CAZADOR, caz, ahora);
    Mandos::leer(MANDO_PAJARO, paj, ahora);
    if (caz.conectado != conCaz || paj.conectado != conPaj) {
      for (uint8_t id = 1; id <= 2; id++) {
        bool ahoraCon = id == 1 ? caz.conectado : paj.conectado;
        bool &previo = id == 1 ? conCaz : conPaj;
        if (ahoraCon == previo) continue;
        previo = ahoraCon;
        EstadisticasMando em;
        Mandos::estadisticas(id, em, ahora);
        Salida s = {};
        s.tipo = SAL_MANDO; s.mando = id; s.conectado = ahoraCon; s.virt = em.virtual_;
        salida(s);
      }
    }

    // 3) Lógica del juego
    juego.actualizar(ahora, caz, paj);

    // 4) Eventos: vibración en los mandos, efectos en la página y log por MQTT
    Evento e;
    while (juego.sacarEvento(e)) {
      switch (e.tipo) {
        case EV_IMPACTO:     vibrar(MANDO_CAZADOR, VIB_CORTA); vibrar(MANDO_PAJARO, VIB_LARGA); break;
        case EV_SIN_BALAS:   vibrar(MANDO_CAZADOR, VIB_DOBLE); break;
        case EV_APUNTADO:    vibrar(MANDO_PAJARO, VIB_SUAVE); break;
        case EV_TURBO:       Mandos::ordenar(MANDO_PAJARO, ACC_LED, LED_ROJO); break;
        case EV_TURBO_LISTO: Mandos::ordenar(MANDO_PAJARO, ACC_LED, LED_VERDE); break;
        case EV_INICIO:      vibrar(MANDO_CAZADOR, VIB_CORTA); vibrar(MANDO_PAJARO, VIB_CORTA);
                             Mandos::ordenar(MANDO_PAJARO, ACC_LED, LED_VERDE); break;
        case EV_FIN:         vibrar(MANDO_CAZADOR, VIB_TRIPLE); vibrar(MANDO_PAJARO, VIB_TRIPLE);
                             Mandos::ordenar(MANDO_PAJARO, ACC_LED, LED_AUTO); break;
        default: break;
      }
      if (e.tipo == EV_FIN) {
        snprintf(buf, sizeof(buf), "{\"t\":\"ev\",\"e\":\"fin\",\"motivo\":\"%s\",\"ganador\":\"%s\"}",
                 nombreMotivo((Motivo)e.a), nombreGanador((Ganador)e.b));
      } else {
        snprintf(buf, sizeof(buf), "{\"t\":\"ev\",\"e\":\"%s\",\"a\":%d,\"b\":%d}", nombreEvento(e.tipo), e.a, e.b);
      }
      Web::enviar(buf);
      if (e.tipo != EV_APUNTADO && e.tipo != EV_CUENTA_ATRAS) {   // estos dos no van al log (demasiados)
        Salida s = {};
        s.tipo = SAL_EVENTO; s.ev = e;
        strlcpy(s.partidaId, partidaActual, sizeof(s.partidaId));
        salida(s);
      }

      // 5) Fin de partida: la consola genera el registro completo y lo manda a loop() para MQTT
      if (e.tipo == EV_FIN) {
        EstadisticasMando m1, m2;
        Mandos::estadisticas(1, m1, ahora);
        Mandos::estadisticas(2, m2, ahora);
        m1.paquetes -= base1.paquetes; m1.perdidos -= base1.perdidos;
        m2.paquetes -= base2.paquetes; m2.perdidos -= base2.perdidos;
        Salida s = {};
        s.tipo = SAL_RESULTADO;
        s.json = new String(Registro::resultadoAJson(partidaActual, inicioIso, juego.config(), juego.estadisticas(), m1, m2));
        strlcpy(s.partidaId, partidaActual, sizeof(s.partidaId));
        salida(s);
      }
    }

    // 6) Estado para la página (50 Hz) y para loop()
    Foto f;
    juego.foto(f, ahora);
    if (Web::pideInfo()) enviarInfo();
    snprintf(buf, sizeof(buf),
             "{\"t\":\"f\",\"f\":%u,\"r\":%.1f,\"cx\":%d,\"cy\":%d,\"px\":%d,\"py\":%d,\"i\":%.0f,\"v\":%u,\"b\":%u,"
             "\"pc\":%d,\"pp\":%d,\"inv\":%u,\"tu\":%u,\"tl\":%u,\"re\":%.2f,\"d\":%u,\"m1\":%u,\"m2\":%u}",
             f.fase, f.restante_s, f.cx, f.cy, f.px, f.py, f.inclinacion, f.vidas, f.balas,
             f.puntos_cazador, f.puntos_pajaro, f.invulnerable, f.turbo, f.turbo_listo, f.recarga, f.disparos,
             caz.conectado, paj.conectado);
    static uint8_t nWeb = 0;
    if (++nWeb >= WEB_CADA_N) { nWeb = 0; Web::enviar(buf); }   // los eventos (disparo, impacto...) van aparte y no se saltan

    taskENTER_CRITICAL(&cerrojoFoto);
    fotoCompartida = f;
    cfgActual = juego.config();
    taskEXIT_CRITICAL(&cerrojoFoto);
    if (juego.fase() != antes) avisarCambioFase();
  }
}

// ---------------- loop(): MQTT, órdenes, botón, LED ----------------
void ordenar(TipoOrden t, const ConfigJuego *cfg = nullptr) {
  Orden o = {};
  o.tipo = t;
  if (t == ORD_INICIAR) {
    Fase f;
    taskENTER_CRITICAL(&cerrojoFoto);
    f = fotoCompartida.fase;
    taskEXIT_CRITICAL(&cerrojoFoto);
    if (f == FASE_CUENTA_ATRAS || f == FASE_JUGANDO) return;     // ya hay una partida
    strlcpy(o.partidaId, Registro::nuevaPartidaId().c_str(), sizeof(o.partidaId));
    strlcpy(o.inicio, Registro::fechaIso().c_str(), sizeof(o.inicio));
  }
  if (cfg) o.cfg = *cfg;
  xQueueSend(colaOrdenes, &o, pdMS_TO_TICKS(50));
}

void publicarEventoSimple(const char *tipo, const char *extra) {
  char b[300];
  snprintf(b, sizeof(b), "{\"consola\":\"%s\",\"tipo\":\"%s\"%s%s}", Red::idConsola(), tipo, extra && extra[0] ? "," : "", extra ? extra : "");
  Red::publicar(SUF_EVENTO, b);
}

String estadoJson() {
  Foto f;
  ConfigJuego c;
  taskENTER_CRITICAL(&cerrojoFoto);
  f = fotoCompartida;
  c = cfgActual;
  taskEXIT_CRITICAL(&cerrojoFoto);
  uint32_t ahora = millis();
  EstadisticasMando m1, m2;
  Mandos::estadisticas(1, m1, ahora);
  Mandos::estadisticas(2, m2, ahora);
  JsonDocument d;
  d["consola"] = Red::idConsola();
  d["version"] = VERSION_CONSOLA;
  d["fase"] = nombreFase(f.fase);
  d["partida_id"] = partidaActual;
  d["restante_s"] = roundf(f.restante_s * 10) / 10;
  d["cazador"] = c.cazador;
  d["pajaro"] = c.pajaro;
  d["escenario"] = c.escenario;
  d["duracion_s"] = c.duracion_s;
  d["vidas"] = f.vidas;
  d["balas"] = f.balas;
  d["puntos_cazador"] = f.puntos_cazador;
  d["puntos_pajaro"] = f.puntos_pajaro;
  JsonObject md = d["mandos"].to<JsonObject>();
  md["cazador"]["conectado"] = m1.conectado; md["cazador"]["virtual"] = m1.virtual_;
  md["pajaro"]["conectado"] = m2.conectado;  md["pajaro"]["virtual"] = m2.virtual_;
  md["cazador"]["version"] = m1.version;     md["pajaro"]["version"] = m2.version;   // 0 = no la ha dicho
  md["cazador"]["id"] = Nodos::idMando(1);  md["pajaro"]["id"] = Nodos::idMando(2);   // CHIPID ("" = nunca visto)
  d["fota"] = Fota::paso();
  d["navegadores"] = Web::navegadores();
  d["ip"] = Red::ip();
  d["url"] = String("http://") + Red::ip() + "/";
  d["rssi"] = Red::rssi();
  d["heap"] = ESP.getFreeHeap();
  d["uptime_s"] = millis() / 1000;
  d["pendientes"] = Registro::pendientes();
  String s;
  serializeJson(d, s);
  return s;
}

void alMensajeMQTT(const char *sufijo, const uint8_t *datos, unsigned int len) {
  // GRUPO/<nodo>/<tipo> que no es del juego: topics de cada placa o de grupo (nodos.cpp)
  if (strncmp(sufijo, "/juego/", 7) != 0) {
    char nodo[32];
    const char *barra = strchr(sufijo + 1, '/');
    if (!barra || barra - sufijo - 1 >= (int)sizeof(nodo)) return;
    memcpy(nodo, sufijo + 1, barra - sufijo - 1);
    nodo[barra - sufijo - 1] = 0;
    Nodos::alMensaje(nodo, barra + 1, (const char *)datos, len);
    return;
  }
  String txt((const char *)datos, len);
  txt.trim();
  if (strcmp(sufijo, SUF_CONFIG) == 0) {
    ConfigJuego c;
    taskENTER_CRITICAL(&cerrojoFoto);
    c = cfgActual;
    taskEXIT_CRITICAL(&cerrojoFoto);
    if (!Registro::configDesdeJson(txt.c_str(), txt.length(), c)) { Serial.println("[MQTT] config con JSON no válido"); return; }
    Registro::guardarConfig(c);
    Web::fijarConfig(Registro::configAJson(c));
    ordenar(ORD_CONFIG, &c);
    Serial.printf("[MQTT] Config: %s (cazador) vs %s (pájaro), %u s, escenario %s\n", c.cazador, c.pajaro, c.duracion_s, c.escenario);
    publicarEventoSimple("config", (String("\"config\":") + Registro::configAJson(c)).c_str());
  } else if (strcmp(sufijo, SUF_ORDEN) == 0) {
    // Acepta texto ("iniciar") o JSON ({"orden":"iniciar"}). Vibrar y LED necesitan JSON:
    //   {"orden":"vibrar","mando":"cazador","patron":"triple"}   {"orden":"led","mando":"pajaro","color":"rojo"}
    String orden = txt, mando = "", valor = "", origen = "node-red";
    if (txt.startsWith("{")) {
      JsonDocument d;
      if (!deserializeJson(d, txt)) {
        if (d["orden"].is<const char *>()) orden = d["orden"].as<const char *>();
        if (d["mando"].is<const char *>()) mando = d["mando"].as<const char *>();
        if (d["patron"].is<const char *>()) valor = d["patron"].as<const char *>();
        if (d["color"].is<const char *>()) valor = d["color"].as<const char *>();
        if (d["origen"].is<const char *>()) origen = d["origen"].as<const char *>();
      }
    }
    orden.toLowerCase(); mando.toLowerCase(); valor.toLowerCase();
    Serial.printf("[MQTT] Orden: %s %s %s (%s)\n", orden.c_str(), mando.c_str(), valor.c_str(), origen.c_str());
    uint8_t idMando = mando == "cazador" ? MANDO_CAZADOR : (mando == "pajaro" || mando == "pájaro") ? MANDO_PAJARO : 0;
    bool ok = true;
    if (orden == "iniciar" || orden == "start") ordenar(ORD_INICIAR);
    else if (orden == "parar" || orden == "stop") ordenar(ORD_PARAR);
    else if (orden == "reiniciar" || orden == "reset") ordenar(ORD_REINICIAR);
    else if (orden == "estado") Red::publicar(SUF_ESTADO, estadoJson().c_str(), true);
    else if (orden == "reiniciar_consola") { delay(200); ESP.restart(); }
    else if (orden == "vibrar") {
      static const char *pat[] = {"", "corta", "doble", "larga", "triple", "suave"};
      uint8_t p = VIB_CORTA;
      for (uint8_t i = 1; i <= VIB_SUAVE; i++) if (valor == pat[i]) p = i;
      ok = idMando && Mandos::ordenar(idMando, ACC_VIBRAR, p);
    } else if (orden == "led") {
      static const char *col[] = {"auto", "verde", "rojo", "azul", "amarillo", "blanco", "apagado"};
      uint8_t c = LED_AUTO;
      for (uint8_t i = 0; i <= LED_APAGADO; i++) if (valor == col[i]) c = i;
      ok = idMando && Mandos::ordenar(idMando, ACC_LED, c);
    } else if (orden == "actualizar") {
      Fase f;
      taskENTER_CRITICAL(&cerrojoFoto);
      f = fotoCompartida.fase;
      taskEXIT_CRITICAL(&cerrojoFoto);
      const char *motivo = Fota::pedir(origen.c_str(), true, f == FASE_JUGANDO || f == FASE_CUENTA_ATRAS);
      ok = motivo == nullptr;
      if (motivo) valor = motivo;       // va en el evento como "valor"
    } else { Serial.println("[MQTT] Orden desconocida"); return; }
    String extra = String("\"orden\":\"") + orden + "\",\"origen\":\"" + origen + "\",\"ok\":" + (ok ? "true" : "false");
    if (mando.length()) extra += String(",\"mando\":\"") + mando + "\"";
    if (valor.length()) extra += String(",\"valor\":\"") + valor + "\"";
    publicarEventoSimple("orden", extra.c_str());
  } else if (strcmp(sufijo, SUF_ACK) == 0) {
    JsonDocument d;
    const char *id = nullptr;
    if (!deserializeJson(d, txt) && d["partida_id"].is<const char *>()) id = d["partida_id"];
    if (!id) return;
    Registro::confirmar(id);
    avisarCambioFase();         // publicar el estado ya (pendientes actualizado)
    Serial.printf("[MQTT] Node-RED confirma %s guardada en MongoDB (pendientes: %u)\n", id, Registro::pendientes());
  }
}

void alConectarMQTT() {
  Red::publicar(SUF_ESTADO, estadoJson().c_str(), true);
  Nodos::alConectarMQTT();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== CONSOLA Cazador vs. Pájaro v" VERSION_CONSOLA " ===");
  pinMode(PIN_BOTON_BASE, INPUT_PULLUP);
  led(BRILLO_LED, 0, BRILLO_LED);

  Rtos::iniciar();     // EventGroup: antes que nada, lo usan los temporizadores y la tarea del juego

  // 1) WiFi (necesaria: ESP-NOW va en su canal y el PC ve la página por ella)
  while (!Red::conectarWiFi(30000)) {
    Serial.println("¿SSID/clave? ¿2,4 GHz y WPA2-Personal? Reintento...");
    led(BRILLO_LED, 0, 0);
    delay(2000);
  }
#if USAR_NTP
  configTzTime(ZONA_HORARIA, "pool.ntp.org", "time.google.com");
#endif

  // 2) Configuración guardada en flash (la última que mandó Node-RED)
  Registro::iniciar(Red::idConsola());
  ConfigJuego c;
  c.porDefecto();
  if (Registro::cargarConfig(c)) Serial.printf("Config de la flash: %s vs %s, %u s\n", c.cazador, c.pajaro, c.duracion_s);
  else Serial.println("Sin config guardada: valores por defecto");
  juego.configurar(c);
  cfgActual = juego.config();
  Web::fijarConfig(Registro::configAJson(cfgActual));
  Serial.printf("Partidas pendientes de guardar en MongoDB: %u\n", Registro::pendientes());

  // 3) Mandos, web y MQTT
  if (!Mandos::iniciar(Red::canal())) { Serial.println("Error iniciando ESP-NOW"); led(BRILLO_LED, 0, 0); while (true) delay(1000); }
  Web::iniciar();
  Red::iniciarMQTT(alMensajeMQTT, alConectarMQTT);
  Fota::iniciar([](const char *extra) { publicarEventoSimple("fota", extra); });
  Nodos::iniciar(publicarEventoSimple);     // crea sus temporizadores (datos de cada placa, vigilar mandos)

  // Temporizadores software de la consola (xTimerCreate, auto-recarga). Arrancan ya; loop() los atiende.
  tmrEstado     = xTimerCreate("estado",   pdMS_TO_TICKS(periodoEstadoMs),         pdTRUE, nullptr, cbEstado);
  tmrReintento  = xTimerCreate("reintento", pdMS_TO_TICKS(REINTENTO_RESULTADO_MS), pdTRUE, nullptr, cbReintento);
  tmrLimpiarWeb = xTimerCreate("limpiaweb", pdMS_TO_TICKS(LIMPIAR_WEB_MS),         pdTRUE, nullptr, cbLimpiarWeb);
  if (!tmrEstado || !tmrReintento || !tmrLimpiarWeb) { Serial.println("Error creando temporizadores"); led(BRILLO_LED, 0, 0); while (true) delay(1000); }
  xTimerStart(tmrEstado, 0);
  xTimerStart(tmrReintento, 0);
  xTimerStart(tmrLimpiarWeb, 0);
  Serial.printf("[RTOS] Temporizadores: estado %u/%u s, datos %u/%u/%u s (consola/cazador/pajaro), reintento resultado %u s, "
                "vigilar mandos %u ms, limpiar web %u ms, FOTA periodica %s\n",
                ESTADO_JUGANDO_MS / 1000, ESTADO_REPOSO_MS / 1000,
                (unsigned)Nodos::periodoDatosS(0), (unsigned)Nodos::periodoDatosS(1), (unsigned)Nodos::periodoDatosS(2),
                REINTENTO_RESULTADO_MS / 1000, NODOS_VIGILAR_MS, LIMPIAR_WEB_MS,
#if FOTA_PERIODO_MIN > 0
                "cada " TXT(FOTA_PERIODO_MIN) " min"
#else
                "desactivada"
#endif
                );

  // 4) Tarea del juego
  colaOrdenes = xQueueCreate(8, sizeof(Orden));
  colaSalida = xQueueCreate(24, sizeof(Salida));
  xTaskCreate(tareaJuego, "juego", 8192, nullptr, 4, nullptr);

  Serial.printf("\n>>> Juego:   http://%s/      (sin mandos: http://%s/?virtual=1)\n", Red::ip().c_str(), Red::ip().c_str());
  Serial.printf(">>> MQTT:    %s/juego/...  (ver Plan/CONTRATO-MQTT.md)\n", GRUPO);
  Serial.printf(">>> FOTA: firmware v%d.  Botón BOOT: iniciar / parar; mantenerlo %u s = actualizar.  Serie: i, p, r, s, u\n\n", FW_CONSOLA, FOTA_PULSACION_MS / 1000);
}

void loop() {
  static uint32_t tBoton = 0;
  static bool botonAnt = HIGH;
  static bool wifiAvisado = false;

  // --- Espera de eventos (sustituye al delay(5) de antes) ---
  // Duerme como mucho 5 ms (para seguir atendiendo MQTT, botón y serie) y se despierta antes si un temporizador
  // o una tarea pone un bit. pdTRUE = borrar los bits al salir, pdFALSE = basta con uno cualquiera.
  EventBits_t ev = xEventGroupWaitBits(Rtos::eventos, EV_TODOS, pdTRUE, pdFALSE, pdMS_TO_TICKS(5));
  uint32_t ahora = millis();

  // --- Red ---
  if (!Red::wifiOk()) {
    if (!wifiAvisado) { Serial.println("[WIFI] Conexión perdida, reconectando... (el juego sigue)"); wifiAvisado = true; }
  } else if (wifiAvisado) {
    wifiAvisado = false;
    Mandos::cambiarCanal(Red::canal());
    Serial.printf("[WIFI] Reconectada (canal %u)\n", Red::canal());
  }
  Red::bucle();

  // --- Lo que sale de la tarea del juego ---
  Salida s;
  while (xQueueReceive(colaSalida, &s, 0) == pdTRUE) {
    char b[300];
    if (s.tipo == SAL_EVENTO) {
      const Evento &e = s.ev;
      char extra[120] = "";
      switch (e.tipo) {
        case EV_DISPARO: snprintf(extra, sizeof(extra), ",\"acierto\":%s,\"protegido\":%s,\"balas\":%d", e.a == 1 ? "true" : "false", e.a == 2 ? "true" : "false", e.b); break;
        case EV_IMPACTO: snprintf(extra, sizeof(extra), ",\"puntos\":%d,\"vidas\":%d", e.a, e.b); break;
        case EV_FIN:     snprintf(extra, sizeof(extra), ",\"motivo\":\"%s\",\"ganador\":\"%s\"", nombreMotivo((Motivo)e.a), nombreGanador((Ganador)e.b)); break;
        default: break;
      }
      snprintf(b, sizeof(b), "{\"consola\":\"%s\",\"partida_id\":\"%s\",\"tipo\":\"%s\",\"t\":%.2f%s}",
               Red::idConsola(), s.partidaId, nombreEvento(e.tipo), e.t, extra);
      Red::publicar(SUF_EVENTO, b);
    } else if (s.tipo == SAL_MANDO) {
      Serial.printf("[MANDOS] %s %s%s\n", s.mando == 1 ? "Cazador" : "Pájaro", s.conectado ? "conectado" : "DESCONECTADO", s.virt ? " (virtual)" : "");
      snprintf(b, sizeof(b), "\"mando\":\"%s\",\"virtual\":%s", s.mando == 1 ? "cazador" : "pajaro", s.virt ? "true" : "false");
      publicarEventoSimple(s.conectado ? "mando_conectado" : "mando_desconectado", b);
    } else if (s.tipo == SAL_RESULTADO) {
      // Primero a la flash (no se pierde aunque falle la red) y luego a MQTT
      Registro::guardarPendiente(s.partidaId, *s.json);
      bool ok = Red::publicar(SUF_RESULTADO, s.json->c_str());
      Serial.printf("[PARTIDA] %s terminada -> resultado %s (%u bytes)\n", s.partidaId, ok ? "enviado" : "PENDIENTE (sin MQTT)", s.json->length());
      Serial.println(*s.json);
      delete s.json;
      xTimerReset(tmrReintento, 0);   // el siguiente reintento a los REINTENTO_RESULTADO_MS desde ahora
    }
  }

  // --- Reenvío de resultados que Node-RED aún no ha confirmado (lo despierta el temporizador tmrReintento) ---
  if ((ev & EV_REINTENTO_RESULTADO) && Red::mqttOk() && Registro::pendientes()) {
    String id, json;
    if (Registro::siguientePendiente(id, json)) {
      Serial.printf("[PARTIDA] Reenviando %s (sin confirmar)\n", id.c_str());
      Red::publicar(SUF_RESULTADO, json.c_str());
    }
  }

  // --- Estado: al cambiar de fase (bit puesto por tareaJuego) y periódicamente (temporizador tmrEstado) ---
  Fase fase;
  Ganador gan = juego.estadisticas().ganador;   // solo lectura de un byte
  taskENTER_CRITICAL(&cerrojoFoto);
  fase = fotoCompartida.fase;
  taskEXIT_CRITICAL(&cerrojoFoto);
  uint32_t periodo = (fase == FASE_JUGANDO || fase == FASE_CUENTA_ATRAS) ? ESTADO_JUGANDO_MS : ESTADO_REPOSO_MS;
  if (ev & EV_PUBLICAR_ESTADO) {
    // Si la fase pide otro ritmo (1 s jugando <-> 5 s fuera), se cambia el periodo del temporizador desde esta
    // tarea (xTimerChangePeriod no se usa desde ISR); también lo reinicia. Si no, solo se reinicia (xTimerReset).
    if (periodo != periodoEstadoMs) {
      periodoEstadoMs = periodo;
      xTimerChangePeriod(tmrEstado, pdMS_TO_TICKS(periodo), pdMS_TO_TICKS(10));
      Serial.printf("[RTOS] Temporizador de estado: ahora cada %u s\n", periodo / 1000);
    } else {
      xTimerReset(tmrEstado, 0);
    }
    String est = estadoJson();
    Web::fijarEstado(est);
    Red::publicar(SUF_ESTADO, est.c_str(), true);
    ledFase(fase, gan);
  }

  bool jugando = fase == FASE_JUGANDO || fase == FASE_CUENTA_ATRAS;

  // --- Botón BOOT de la consola: pulsar = iniciar / parar; mantener = FOTA ---
  static bool largaHecha = false;
  bool boton = digitalRead(PIN_BOTON_BASE);
  if (boton == LOW && botonAnt == HIGH && ahora - tBoton > 300) { tBoton = ahora; largaHecha = false; }
  if (boton == LOW && !largaHecha && ahora - tBoton >= FOTA_PULSACION_MS) {
    largaHecha = true;
    const char *motivo = Fota::pedir("boton", true, jugando);
    Serial.printf("[FOTA] Pulsación larga: %s\n", motivo ? motivo : "actualizando");
  }
  static uint32_t tAccion = 0;
  if (boton == HIGH && botonAnt == LOW && !largaHecha && ahora - tBoton > 30 && ahora - tAccion > 300) {   // al soltar una pulsación corta (300 ms de antirrebote, como antes)
    tAccion = ahora;
    if (jugando) ordenar(ORD_PARAR); else ordenar(ORD_INICIAR);
    publicarEventoSimple("orden", (String("\"orden\":\"") + (jugando ? "parar" : "iniciar") + "\",\"origen\":\"boton\",\"ok\":true").c_str());
  }
  botonAnt = boton;

  // --- FOTA (no hace nada si no se ha pedido) ---
  Fota::bucle(jugando, Red::mqttOk(), ev);

  // --- Topics obligatorios de cada placa (conexión de los mandos, datos periódicos) ---
  Nodos::bucle(ahora, nombreFase(fase), ev);

  // --- Monitor serie ---
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == 'i') ordenar(ORD_INICIAR);
    else if (ch == 'p') ordenar(ORD_PARAR);
    else if (ch == 'r') ordenar(ORD_REINICIAR);
    else if (ch == 's') Serial.println(estadoJson());
    else if (ch == 'u') { const char *m = Fota::pedir("serie", true, jugando); Serial.printf("[FOTA] %s\n", m ? m : "actualizando"); }
  }

  if (ev & EV_LIMPIAR_WEB) Web::limpiar();    // lo despierta tmrLimpiarWeb (1 s)
}
