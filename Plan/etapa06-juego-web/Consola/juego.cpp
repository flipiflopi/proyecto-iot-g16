#include "juego.h"
#include "config.h"
#include <math.h>
#include <string.h>

// ---------------- Configuración ----------------
void ConfigJuego::porDefecto() {
  strcpy(cazador, "Cazador");
  strcpy(pajaro, "Pájaro");
  strcpy(escenario, "cielo");
  duracion_s = 60;
  vidas_pajaro = 3;
  balas_cargador = 5;
  radio_impacto_px = 40;
  invulnerable_s = 1.5f;
  cadencia_s = 0.4f;
  recarga_s = 1.0f;
  turbo_s = 1.0f;
  turbo_espera_s = 5.0f;
  sensibilidad_px_grado = 8.0f;
  velocidad_pajaro = 260;
}

static float entre(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

void ConfigJuego::limitar() {
  cazador[LONG_NOMBRE - 1] = 0;
  pajaro[LONG_NOMBRE - 1] = 0;
  escenario[sizeof(escenario) - 1] = 0;
  if (!cazador[0]) strcpy(cazador, "Cazador");
  if (!pajaro[0]) strcpy(pajaro, "Pájaro");
  if (!escenario[0]) strcpy(escenario, "cielo");
  duracion_s       = (uint16_t)entre(duracion_s, 15, 300);
  vidas_pajaro     = (uint8_t)entre(vidas_pajaro, 1, 10);
  balas_cargador   = (uint8_t)entre(balas_cargador, 1, 30);
  radio_impacto_px = (uint16_t)entre(radio_impacto_px, 10, 150);
  invulnerable_s   = entre(invulnerable_s, 0, 5);
  cadencia_s       = entre(cadencia_s, 0.1f, 3);
  recarga_s        = entre(recarga_s, 0.2f, 5);
  turbo_s          = entre(turbo_s, 0.2f, 5);
  turbo_espera_s   = entre(turbo_espera_s, 0, 30);
  sensibilidad_px_grado = entre(sensibilidad_px_grado, 2, 30);
  velocidad_pajaro = (uint16_t)entre(velocidad_pajaro, 50, 800);
}

void Juego::configurar(const ConfigJuego &c) {
  if (faseAct == FASE_CUENTA_ATRAS || faseAct == FASE_JUGANDO) return;
  cfg = c;
  cfg.limitar();
  vidas = cfg.vidas_pajaro;
  balas = cfg.balas_cargador;
}

// ---------------- Eventos ----------------
void Juego::emitir(TipoEvento t, uint32_t ahora, int16_t a, int16_t b) {
  if (colaN == MAX_EVENTOS) { colaIni = (colaIni + 1) % MAX_EVENTOS; colaN--; }   // se pierde el más viejo
  Evento &e = cola[(colaIni + colaN) % MAX_EVENTOS];
  e.tipo = t; e.t = segundos(ahora); e.a = a; e.b = b;
  colaN++;
}

bool Juego::sacarEvento(Evento &e) {
  if (!colaN) return false;
  e = cola[colaIni];
  colaIni = (colaIni + 1) % MAX_EVENTOS;
  colaN--;
  return true;
}

float Juego::segundos(uint32_t ahora) const {
  if (faseAct != FASE_JUGANDO && faseAct != FASE_FIN) return 0;
  if (faseAct == FASE_FIN) return est.duracion_real_s;
  return (ahora - tInicio) / 1000.0f;
}

// ---------------- Partida ----------------
bool Juego::iniciar(uint32_t ahora) {
  if (faseAct == FASE_CUENTA_ATRAS || faseAct == FASE_JUGANDO) return false;
  if (cfg.duracion_s == 0) cfg.porDefecto();
  est = {};
  vidas = cfg.vidas_pajaro;
  balas = cfg.balas_cargador;
  px = ANCHO_MUNDO * 0.75f; py = ALTO_MUNDO * 0.5f; inclinacion = 0;
  tUltimoDisparo = 0; tInvulnerableHasta = 0; tTurboHasta = 0; tTurboDisponible = 0;
  tInicioRecarga = 0; recargando = false; avisadoTurbo = true; ultimaCuenta = -1;
  faseAct = FASE_CUENTA_ATRAS;
  tCuenta = ahora;
  tUltimoTick = ahora;
  return true;
}

void Juego::reiniciar() {
  if (faseAct == FASE_CUENTA_ATRAS || faseAct == FASE_JUGANDO) return;
  faseAct = FASE_ESPERANDO;
  vidas = cfg.vidas_pajaro;
  balas = cfg.balas_cargador;
}

void Juego::parar(uint32_t ahora) {
  if (faseAct == FASE_CUENTA_ATRAS) { faseAct = FASE_ESPERANDO; return; }   // no llegó a empezar: no cuenta
  if (faseAct == FASE_JUGANDO) terminar(ahora, MOTIVO_PARADA);
}

void Juego::terminar(uint32_t ahora, Motivo m) {
  float t = (ahora - tInicio) / 1000.0f;
  if (t > cfg.duracion_s) t = cfg.duracion_s;
  est.duracion_real_s = t;
  est.vidas_restantes = vidas;
  est.motivo = m;
  if (m == MOTIVO_TIEMPO) {
    // El pájaro sobrevive: 10 puntos por segundo + 100 por vida
    est.segundos_vivo = cfg.duracion_s;
    est.puntos_pajaro = 10 * cfg.duracion_s + 100 * vidas;
    est.ganador = GANA_PAJARO;
  } else {
    est.segundos_vivo = t;
    est.puntos_pajaro = (int16_t)lroundf(10.0f * t);
    est.ganador = (m == MOTIVO_MUERTE) ? GANA_CAZADOR : GANA_NADIE;
  }
  if (m == MOTIVO_MUERTE) {
    est.bonus = (int16_t)lroundf(300.0f * (cfg.duracion_s - t) / cfg.duracion_s);
    est.puntos_cazador += est.bonus;
  }
  faseAct = FASE_FIN;
  emitir(EV_FIN, ahora, m, est.ganador);
}

void Juego::moverPajaro(const EntradaMando &paj, float dt, uint32_t ahora) {
  // Inclinar a los lados (roll) = izquierda/derecha; morro arriba/abajo (pitch) = subir/bajar
  auto eje = [](float grados) {
    if (fabsf(grados) < 3) return 0.0f;                 // zona muerta
    return entre(grados / 30.0f, -1, 1);
  };
  float v = cfg.velocidad_pajaro * (ahora < tTurboHasta ? 2.0f : 1.0f);
  px += eje(paj.roll) * v * dt;
  py -= eje(paj.pitch) * v * dt;
  const float m = 30;
  px = entre(px, m, ANCHO_MUNDO - m);
  py = entre(py, m, ALTO_MUNDO - m);
  inclinacion = entre(paj.roll, -45, 45);
}

void Juego::disparar(uint32_t ahora) {
  if (tUltimoDisparo && ahora - tUltimoDisparo < (uint32_t)(cfg.cadencia_s * 1000)) return;
  if (balas == 0) { est.sin_balas++; emitir(EV_SIN_BALAS, ahora); return; }
  tUltimoDisparo = ahora;
  balas--;
  est.disparos++;
  float d = hypotf(cx - px, cy - py);
  if (d > cfg.radio_impacto_px) { emitir(EV_DISPARO, ahora, 0, balas); return; }
  if (ahora < tInvulnerableHasta) { emitir(EV_DISPARO, ahora, 2, balas); return; }

  // ¡Impacto! vale 100 × tiempo restante / duración
  float t = segundos(ahora);
  int16_t pts = (int16_t)lroundf(100.0f * (cfg.duracion_s - t) / cfg.duracion_s);
  if (est.impactos < MAX_IMPACTOS) { est.t_impacto[est.impactos] = t; est.puntos_impacto[est.impactos] = pts; }
  est.impactos++;
  est.puntos_cazador += pts;
  vidas--;
  tInvulnerableHasta = ahora + (uint32_t)(cfg.invulnerable_s * 1000);
  emitir(EV_DISPARO, ahora, 1, balas);
  emitir(EV_IMPACTO, ahora, pts, vidas);
  if (vidas == 0) terminar(ahora, MOTIVO_MUERTE);
}

void Juego::actualizar(uint32_t ahora, const EntradaMando &caz, const EntradaMando &paj) {
  float dt = (ahora - tUltimoTick) / 1000.0f;
  if (dt > 0.1f) dt = 0.1f;
  tUltimoTick = ahora;

  // Punto de mira: yaw -> x, pitch -> y (siempre, para poder apuntar antes de empezar)
  // Con el mando casi vertical hacia el suelo (recarga) el yaw se vuelve inestable: la mira se queda
  // donde estaba y al subir el mando vuelve a seguir el yaw real (sin saltos acumulados).
  if (caz.pitch >= MIRA_CONGELA_PITCH) {
    cx = entre(ANCHO_MUNDO / 2 + caz.yaw * cfg.sensibilidad_px_grado, 0, ANCHO_MUNDO);
    cy = entre(ALTO_MUNDO / 2 - caz.pitch * cfg.sensibilidad_px_grado, 0, ALTO_MUNDO);
  }

  bool flancoCaz = caz.boton && !botonCazAnt;
  bool flancoPaj = paj.boton && !botonPajAnt;
  botonCazAnt = caz.boton;
  botonPajAnt = paj.boton;

  // El pájaro se ha recentrado (flanco de subida del bit 4): su sprite salta al centro de la pantalla.
  // El movimiento es posicional (sin velocidad ni inercia), así que basta con fijar px/py.
  if (paj.recentrado && !recentradoPajAnt) { px = ANCHO_MUNDO / 2; py = ALTO_MUNDO / 2; }
  recentradoPajAnt = paj.recentrado;

  if (faseAct == FASE_CUENTA_ATRAS) {
    int8_t quedan = (int8_t)((CUENTA_ATRAS_MS - (ahora - tCuenta) + 999) / 1000);
    if (ahora - tCuenta >= CUENTA_ATRAS_MS) {
      faseAct = FASE_JUGANDO;
      tInicio = ahora;
      emitir(EV_INICIO, ahora);
    } else if (quedan != ultimaCuenta) {
      ultimaCuenta = quedan;
      emitir(EV_CUENTA_ATRAS, ahora, quedan);
    }
    return;
  }
  if (faseAct != FASE_JUGANDO) return;

  // Tiempo agotado: gana el pájaro
  if (ahora - tInicio >= (uint32_t)cfg.duracion_s * 1000) { terminar(ahora, MOTIVO_TIEMPO); return; }

  // Pájaro: turbo y movimiento
  if (flancoPaj && ahora >= tTurboDisponible) {
    tTurboHasta = ahora + (uint32_t)(cfg.turbo_s * 1000);
    tTurboDisponible = tTurboHasta + (uint32_t)(cfg.turbo_espera_s * 1000);
    est.turbos++;
    avisadoTurbo = false;
    emitir(EV_TURBO, ahora);
  }
  if (!avisadoTurbo && ahora >= tTurboDisponible) { avisadoTurbo = true; emitir(EV_TURBO_LISTO, ahora); }
  moverPajaro(paj, dt, ahora);

  // Cazador: recarga apuntando al suelo
  if (caz.pitch < RECARGA_PITCH_GRADOS && balas < cfg.balas_cargador) {
    if (!recargando) { recargando = true; tInicioRecarga = ahora; }
    else if (ahora - tInicioRecarga >= (uint32_t)(cfg.recarga_s * 1000)) {
      balas = cfg.balas_cargador;
      recargando = false;
      est.recargas++;
      emitir(EV_RECARGA, ahora);
    }
  } else recargando = false;

  if (flancoCaz && !recargando) disparar(ahora);
  if (faseAct != FASE_JUGANDO) return;   // el disparo pudo acabar la partida

  // "Te están apuntando": el punto de mira está a menos de 2 radios del pájaro
  float d = hypotf(cx - px, cy - py);
  if (d <= cfg.radio_impacto_px) est.segundos_apuntado += dt;
  if (d <= 2.0f * cfg.radio_impacto_px && ahora - tUltimoAviso >= 1000) {
    tUltimoAviso = ahora;
    est.apuntado_veces++;
    emitir(EV_APUNTADO, ahora);
  }
}

void Juego::foto(Foto &f, uint32_t ahora) const {
  f.fase = faseAct;
  if (faseAct == FASE_CUENTA_ATRAS) {
    uint32_t pas = ahora - tCuenta;
    f.restante_s = pas >= CUENTA_ATRAS_MS ? 0 : (CUENTA_ATRAS_MS - pas) / 1000.0f;
  } else if (faseAct == FASE_JUGANDO) {
    float r = cfg.duracion_s - (ahora - tInicio) / 1000.0f;
    f.restante_s = r < 0 ? 0 : r;
  } else if (faseAct == FASE_FIN) {
    f.restante_s = cfg.duracion_s - est.duracion_real_s;
  } else f.restante_s = cfg.duracion_s;
  f.cx = (int16_t)cx; f.cy = (int16_t)cy;
  f.px = (int16_t)px; f.py = (int16_t)py;
  f.inclinacion = inclinacion;
  f.vidas = vidas;
  f.balas = balas;
  f.puntos_cazador = est.puntos_cazador;
  f.puntos_pajaro = faseAct == FASE_FIN ? est.puntos_pajaro
                  : (faseAct == FASE_JUGANDO ? (int16_t)lroundf(10.0f * (ahora - tInicio) / 1000.0f) : 0);
  f.invulnerable = faseAct == FASE_JUGANDO && ahora < tInvulnerableHasta;
  f.turbo = faseAct == FASE_JUGANDO && ahora < tTurboHasta;
  f.turbo_listo = ahora >= tTurboDisponible;
  f.recarga = recargando ? entre((ahora - tInicioRecarga) / (cfg.recarga_s * 1000.0f), 0, 1) : 0;
  f.disparos = est.disparos;
}

const char *nombreFase(Fase f) {
  static const char *n[] = {"esperando", "cuenta_atras", "jugando", "fin"};
  return f <= FASE_FIN ? n[f] : "?";
}
const char *nombreMotivo(Motivo m) {
  static const char *n[] = {"ninguno", "muerte", "tiempo", "parada"};
  return m <= MOTIVO_PARADA ? n[m] : "?";
}
const char *nombreGanador(Ganador g) {
  static const char *n[] = {"ninguno", "cazador", "pajaro"};
  return g <= GANA_PAJARO ? n[g] : "?";
}
const char *nombreEvento(TipoEvento t) {
  static const char *n[] = {"cuenta_atras", "inicio", "disparo", "impacto", "sin_balas", "recarga",
                            "turbo", "turbo_listo", "apuntado", "fin"};
  return t <= EV_FIN ? n[t] : "?";
}
