#include "mandos.h"
#include "config.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

namespace {
  struct Recibido { uint8_t mac[6]; uint8_t len; int8_t rssi; uint8_t datos[32]; };

  struct DatosMando {
    PaqueteOrientacion ultimo;
    uint8_t  botonesAcum;
    uint32_t tReal, tVirtual;
    uint8_t  mac[6];
    bool     macConocida;
    int32_t  ultimoSeq;
    uint32_t paquetes, perdidos;
    EntradaMando virt;
    uint32_t version, tVersion;
    uint8_t  estadoFota;
    int8_t   rssi;
  };

  QueueHandle_t colaRx;
  portMUX_TYPE cerrojo = portMUX_INITIALIZER_UNLOCKED;
  DatosMando m[3];
  volatile uint8_t canal = 0;
  uint16_t seqOrden = 0;

  // Bits de `botones` que cuentan como "botón principal" de cada mando (ver protocolo.h):
  // cazador = gatillo (bit 0); pájaro = gatillo (bit 0) O botón 2 (bit 3), porque se coge de lado con dos manos.
  uint8_t mascaraBoton(uint8_t id) { return id == MANDO_PAJARO ? 0x09 : 0x01; }

  void macATexto(const uint8_t *mac, char *b) {
    snprintf(b, 18, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  }

  void asegurarPeer(const uint8_t *mac) {
    if (esp_now_is_peer_exist(mac)) return;
    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, mac, 6);
    peer.channel = 0;            // el canal actual (el de la WiFi)
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = false;
    esp_now_add_peer(&peer);
  }

  // Callback de la tarea WiFi: solo copiar y salir
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  void alRecibir(const esp_now_recv_info_t *info, const uint8_t *datos, int len) {
    const uint8_t *mac = info->src_addr;
#else
  void alRecibir(const uint8_t *mac, const uint8_t *datos, int len) {
#endif
    if (len < 5 || len > 32) return;
    Recibido r;
    memcpy(r.mac, mac, 6);
    r.len = len;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    r.rssi = info->rx_ctrl ? info->rx_ctrl->rssi : 0;
#else
    r.rssi = 0;
#endif
    memcpy(r.datos, datos, len);
    xQueueSend(colaRx, &r, 0);
  }

  void tareaMandos(void *) {
    Recibido r;
    while (true) {
      if (xQueueReceive(colaRx, &r, portMAX_DELAY) != pdTRUE) continue;
      uint32_t magic;
      memcpy(&magic, r.datos, 4);
      if (magic != MAGIC_PROTOCOLO) continue;
      uint8_t tipo = r.datos[4];

      if (tipo == BUSCAR_BASE && r.len == sizeof(Msg)) {
        asegurarPeer(r.mac);
        Msg resp = {};
        resp.magic = MAGIC_PROTOCOLO;
        resp.tipo = SOY_BASE;
        resp.canal = canal;
        esp_now_send(r.mac, (uint8_t *)&resp, sizeof(resp));
        char t[18]; macATexto(r.mac, t);
        Serial.printf("[MANDOS] %s me busca -> canal %u\n", t, canal);

      } else if (tipo == ORIENTACION && r.len == sizeof(PaqueteOrientacion)) {
        PaqueteOrientacion p;
        memcpy(&p, r.datos, sizeof(p));
        if (p.id < 1 || p.id > 2) continue;
        DatosMando &d = m[p.id];
        taskENTER_CRITICAL(&cerrojo);
        if (d.ultimoSeq >= 0) {
          uint16_t salto = (uint16_t)(p.seq - (uint16_t)d.ultimoSeq);
          if (salto > 1 && salto < 1000) d.perdidos += salto - 1;
        }
        d.ultimoSeq = p.seq;
        d.paquetes++;
        d.ultimo = p;
        d.botonesAcum |= p.botones;
        d.tReal = millis();
        d.rssi = r.rssi;
        bool nuevaMac = !d.macConocida || memcmp(d.mac, r.mac, 6) != 0;
        memcpy(d.mac, r.mac, 6);
        d.macConocida = true;
        taskEXIT_CRITICAL(&cerrojo);
        if (nuevaMac) asegurarPeer(r.mac);

      } else if (tipo == VERSION_MANDO && r.len == sizeof(Msg)) {
        Msg v;
        memcpy(&v, r.datos, sizeof(v));
        if (v.canal < 1 || v.canal > 2) continue;
        taskENTER_CRITICAL(&cerrojo);
        bool cambia = m[v.canal].version != v.dato || m[v.canal].estadoFota != v.seq;
        m[v.canal].version = v.dato;
        m[v.canal].estadoFota = (uint8_t)v.seq;
        m[v.canal].tVersion = millis();
        taskEXIT_CRITICAL(&cerrojo);
        if (cambia) Serial.printf("[MANDOS] %s: firmware v%lu (FOTA: %u)\n", v.canal == 1 ? "Cazador" : "Pájaro", (unsigned long)v.dato, v.seq);
      }
    }
  }
}

namespace Mandos {
  bool iniciar(uint8_t canalWiFi) {
    canal = canalWiFi;
    for (int i = 0; i < 3; i++) { m[i] = {}; m[i].ultimoSeq = -1; }
    if (esp_now_init() != ESP_OK) return false;
    colaRx = xQueueCreate(32, sizeof(Recibido));
    esp_now_register_recv_cb(alRecibir);
    xTaskCreate(tareaMandos, "mandos", 4096, nullptr, 5, nullptr);
    return true;
  }

  void cambiarCanal(uint8_t canalWiFi) { canal = canalWiFi; }

  void leer(uint8_t id, EntradaMando &e, uint32_t ahora) {
    if (id < 1 || id > 2) return;
    DatosMando &d = m[id];
    taskENTER_CRITICAL(&cerrojo);
    bool real = d.tReal && (int32_t)(ahora - d.tReal) < (int32_t)MANDO_PERDIDO_MS;
    bool virt = d.tVirtual && (int32_t)(ahora - d.tVirtual) < (int32_t)MANDO_PERDIDO_MS;
    if (real) {
      e.yaw = d.ultimo.yaw; e.pitch = d.ultimo.pitch; e.roll = d.ultimo.roll;
      e.boton = ((d.botonesAcum | d.ultimo.botones) & mascaraBoton(id)) != 0;
      e.recentrado = (d.ultimo.botones & 0x10) != 0;   // bit 4: recién recentrado (no es un botón: no entra en mascaraBoton)
      d.botonesAcum = 0;
      e.conectado = true;
    } else if (virt) {
      e = d.virt;
      e.boton = d.virt.boton || (d.botonesAcum & mascaraBoton(id));
      e.recentrado = false;
      d.botonesAcum = 0;
      e.conectado = true;
    } else {
      e.boton = false;
      e.recentrado = false;
      e.conectado = false;
    }
    taskEXIT_CRITICAL(&cerrojo);
  }

  void inyectarVirtual(uint8_t id, float yaw, float pitch, float roll, bool boton, uint32_t ahora) {
#if MANDO_VIRTUAL
    if (id < 1 || id > 2) return;
    DatosMando &d = m[id];
    taskENTER_CRITICAL(&cerrojo);
    d.virt.yaw = yaw; d.virt.pitch = pitch; d.virt.roll = roll; d.virt.boton = boton;
    if (boton) d.botonesAcum |= 1;
    d.tVirtual = ahora;
    taskEXIT_CRITICAL(&cerrojo);
#endif
  }

  bool ordenar(uint8_t id, AccionMando accion, uint32_t parametro) {
    if (id < 1 || id > 2) return false;
    uint8_t mac[6];
    bool ok;
    taskENTER_CRITICAL(&cerrojo);
    ok = m[id].macConocida && (int32_t)(millis() - m[id].tReal) < (int32_t)MANDO_PERDIDO_MS;
    memcpy(mac, m[id].mac, 6);
    taskEXIT_CRITICAL(&cerrojo);
    if (!ok) return false;
    Msg o = {};
    o.magic = MAGIC_PROTOCOLO;
    o.tipo = ORDEN_MANDO;
    o.canal = accion;
    o.seq = seqOrden++;
    o.dato = parametro;
    return esp_now_send(mac, (uint8_t *)&o, sizeof(o)) == ESP_OK;
  }

  void estadisticas(uint8_t id, EstadisticasMando &s, uint32_t ahora) {
    s = {};
    if (id < 1 || id > 2) return;
    DatosMando &d = m[id];
    taskENTER_CRITICAL(&cerrojo);
    s.paquetes = d.paquetes;
    s.perdidos = d.perdidos;
    s.version = d.version;
    bool real = d.tReal && (int32_t)(ahora - d.tReal) < (int32_t)MANDO_PERDIDO_MS;
    bool virt = d.tVirtual && (int32_t)(ahora - d.tVirtual) < (int32_t)MANDO_PERDIDO_MS;
    s.conectado = real || virt;
    s.virtual_ = !real && virt;
    uint8_t mac[6]; memcpy(mac, d.mac, 6);
    bool conocida = d.macConocida;
    taskEXIT_CRITICAL(&cerrojo);
    if (conocida) macATexto(mac, s.mac); else strcpy(s.mac, s.virtual_ ? "virtual" : "-");
  }

  uint32_t version(uint8_t id) {
    if (id < 1 || id > 2) return 0;
    taskENTER_CRITICAL(&cerrojo);
    uint32_t v = m[id].version;
    taskEXIT_CRITICAL(&cerrojo);
    return v;
  }

  EstadoFota estadoFota(uint8_t id, uint32_t *cuando) {
    if (id < 1 || id > 2) return FOTA_NADA;
    taskENTER_CRITICAL(&cerrojo);
    uint8_t e = m[id].estadoFota;
    if (cuando) *cuando = m[id].tVersion;
    taskEXIT_CRITICAL(&cerrojo);
    return (EstadoFota)e;
  }

  bool conectadoReal(uint8_t id, uint32_t ahora) {
    if (id < 1 || id > 2) return false;
    taskENTER_CRITICAL(&cerrojo);
    bool r = m[id].tReal && (int32_t)(ahora - m[id].tReal) < (int32_t)MANDO_PERDIDO_MS;
    taskEXIT_CRITICAL(&cerrojo);
    return r;
  }

  bool info(uint8_t id, InfoMando &i) {
    i = {};
    if (id < 1 || id > 2) return false;
    DatosMando &d = m[id];
    taskENTER_CRITICAL(&cerrojo);
    bool conocida = d.macConocida;
    memcpy(i.mac, d.mac, 6);
    i.tUltimo = d.tReal;
    i.rssi = d.rssi;
    i.version = d.version;
    i.paquetes = d.paquetes;
    i.perdidos = d.perdidos;
    i.yaw = d.ultimo.yaw; i.pitch = d.ultimo.pitch; i.roll = d.ultimo.roll;
    taskEXIT_CRITICAL(&cerrojo);
    return conocida;
  }

  void reiniciarContadores() {
    taskENTER_CRITICAL(&cerrojo);
    for (int i = 1; i <= 2; i++) { m[i].paquetes = 0; m[i].perdidos = 0; }
    taskEXIT_CRITICAL(&cerrojo);
  }
}
