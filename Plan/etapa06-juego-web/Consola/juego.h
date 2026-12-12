// ============================================================================
//  JUEGO: toda la lógica de "Cazador vs. Pájaro" (Plan/etapa06-juego-web/REGLAS.md)
// ============================================================================
//  C++ puro, sin WiFi, sin Arduino, sin MQTT: recibe la entrada de los dos
//  mandos y el tiempo, y devuelve el estado (Foto), los eventos y las
//  estadísticas de la partida. Así se puede reutilizar tal cual en otra placa
//  o probar en un PC.
#pragma once
#include <stdint.h>
#include "config.h"      // ANCHO_MUNDO, ALTO_MUNDO

#define MAX_IMPACTOS   16
#define MAX_EVENTOS    16
#define LONG_NOMBRE    24

struct ConfigJuego {
  char     cazador[LONG_NOMBRE];
  char     pajaro[LONG_NOMBRE];
  char     escenario[16];          // tema visual de la página: cielo, bosque, noche
  uint16_t duracion_s;
  uint8_t  vidas_pajaro;
  uint8_t  balas_cargador;
  uint16_t radio_impacto_px;
  float    invulnerable_s;
  float    cadencia_s;             // tiempo mínimo entre disparos
  float    recarga_s;              // tiempo apuntando al suelo para recargar
  float    turbo_s;
  float    turbo_espera_s;
  float    sensibilidad_px_grado;  // cuánto se mueve el punto de mira por grado
  uint16_t velocidad_pajaro;       // px/s con el mando inclinado 30°

  void porDefecto();
  void limitar();                  // corrige valores fuera de rango
};

struct EntradaMando {
  float yaw = 0, pitch = 0, roll = 0;
  bool  boton = false;
  bool  conectado = false;
  bool  recentrado = false;   // el mando acaba de recentrarse (bit 4 de `botones`, ~300 ms): el pájaro vuelve al centro
};

enum Fase : uint8_t { FASE_ESPERANDO, FASE_CUENTA_ATRAS, FASE_JUGANDO, FASE_FIN };
enum Motivo : uint8_t { MOTIVO_NINGUNO, MOTIVO_MUERTE, MOTIVO_TIEMPO, MOTIVO_PARADA };
enum Ganador : uint8_t { GANA_NADIE, GANA_CAZADOR, GANA_PAJARO };

enum TipoEvento : uint8_t {
  EV_CUENTA_ATRAS,  // a = segundos
  EV_INICIO,
  EV_DISPARO,       // a = 1 acierto, 0 fallo, 2 pájaro protegido; b = balas que quedan
  EV_IMPACTO,       // a = puntos del impacto, b = vidas que quedan
  EV_SIN_BALAS,
  EV_RECARGA,
  EV_TURBO,
  EV_TURBO_LISTO,
  EV_APUNTADO,      // el punto de mira está cerca del pájaro
  EV_FIN            // a = motivo, b = ganador
};

struct Evento {
  TipoEvento tipo;
  float      t;     // segundos de partida
  int16_t    a, b;
};

// Lo que la página necesita para dibujar (50 Hz)
struct Foto {
  Fase    fase;
  float   restante_s;      // tiempo de partida (o de cuenta atrás)
  int16_t cx, cy;          // punto de mira
  int16_t px, py;          // pájaro
  float   inclinacion;     // roll del pájaro, para dibujarlo
  uint8_t vidas, balas;
  int16_t puntos_cazador, puntos_pajaro;
  bool    invulnerable, turbo, turbo_listo;
  float   recarga;         // 0..1 progreso de la recarga
  uint16_t disparos;       // contador: la página detecta disparos nuevos
};

// Todo lo que se guarda de la partida
struct Estadisticas {
  uint16_t disparos, impactos, recargas, sin_balas, turbos, apuntado_veces;
  float    t_impacto[MAX_IMPACTOS];
  int16_t  puntos_impacto[MAX_IMPACTOS];
  int16_t  bonus;
  int16_t  puntos_cazador, puntos_pajaro;
  uint8_t  vidas_restantes;
  float    segundos_vivo;
  float    duracion_real_s;
  float    segundos_apuntado;   // tiempo con el punto de mira encima del pájaro
  Motivo   motivo;
  Ganador  ganador;
};

class Juego {
public:
  void configurar(const ConfigJuego &c);       // solo se aplica si no se está jugando
  const ConfigJuego &config() const { return cfg; }

  bool iniciar(uint32_t ahora);                 // false si ya hay una partida en marcha
  void parar(uint32_t ahora);                   // termina la partida (motivo PARADA)
  void reiniciar();                             // vuelve a ESPERANDO
  void actualizar(uint32_t ahora, const EntradaMando &caz, const EntradaMando &paj);

  Fase fase() const { return faseAct; }
  void foto(Foto &f, uint32_t ahora) const;
  const Estadisticas &estadisticas() const { return est; }
  bool sacarEvento(Evento &e);                  // eventos pendientes (FIFO)

private:
  ConfigJuego cfg;
  Fase faseAct = FASE_ESPERANDO;
  Estadisticas est = {};
  uint32_t tCuenta = 0, tInicio = 0, tUltimoDisparo = 0, tInvulnerableHasta = 0;
  uint32_t tTurboHasta = 0, tTurboDisponible = 0, tInicioRecarga = 0, tUltimoAviso = 0, tUltimoTick = 0;
  int8_t   ultimaCuenta = -1;
  float    px = 0, py = 0, cx = ANCHO_MUNDO / 2, cy = ALTO_MUNDO / 2, inclinacion = 0;   // mira al centro hasta la primera lectura
  uint8_t  vidas = 0, balas = 0;
  bool     recentradoPajAnt = false;
  bool     botonCazAnt = false, botonPajAnt = false, avisadoTurbo = true, recargando = false;
  Evento   cola[MAX_EVENTOS];
  uint8_t  colaIni = 0, colaN = 0;

  float segundos(uint32_t ahora) const;
  void  emitir(TipoEvento t, uint32_t ahora, int16_t a = 0, int16_t b = 0);
  void  terminar(uint32_t ahora, Motivo m);
  void  moverPajaro(const EntradaMando &paj, float dt, uint32_t ahora);
  void  disparar(uint32_t ahora);
};

const char *nombreFase(Fase f);
const char *nombreMotivo(Motivo m);
const char *nombreGanador(Ganador g);
const char *nombreEvento(TipoEvento t);
