// ============================================================================
//  REGISTRO: la consola guarda en su flash la configuración y los resultados
//  que aún no ha confirmado Node-RED, y genera los JSON de MQTT.
// ============================================================================
//  Cada partida terminada se guarda en flash ANTES de enviarla; se reenvía cada
//  pocos segundos hasta que Node-RED responde en GRUPO/juego/ack con su
//  partida_id (ya está en MongoDB). Si se corta la WiFi o se reinicia la
//  consola, no se pierde ninguna partida.
#pragma once
#include <Arduino.h>
#include "juego.h"
#include "mandos.h"

namespace Registro {
  void iniciar(const char *idConsola);

  // Configuración del juego (JSON <-> struct) y su copia en flash
  bool configDesdeJson(const char *json, size_t len, ConfigJuego &c);   // parte de la actual
  String configAJson(const ConfigJuego &c);
  void guardarConfig(const ConfigJuego &c);
  bool cargarConfig(ConfigJuego &c);

  // Partidas
  String nuevaPartidaId();                      // esp32c3-XXXXXX-0001, contador en flash
  String fechaIso();                            // "" si aún no hay hora (NTP)
  String resultadoAJson(const char *partidaId, const char *inicioIso, const ConfigJuego &c,
                        const Estadisticas &e, const EstadisticasMando &caz, const EstadisticasMando &paj);

  // Resultados pendientes de confirmar
  void   guardarPendiente(const String &partidaId, const String &json);
  bool   siguientePendiente(String &partidaId, String &json);   // el más antiguo
  void   confirmar(const char *partidaId);
  uint8_t pendientes();
}
