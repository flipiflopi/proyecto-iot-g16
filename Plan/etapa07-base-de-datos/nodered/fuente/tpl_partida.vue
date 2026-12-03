<template>
  <div class="consola-partida">
    <v-row dense>
      <!-- ============ CONFIGURACIÓN ============ -->
      <v-col cols="12" md="7">
        <v-card variant="outlined" class="pa-4">
          <div class="d-flex align-center mb-3">
            <span class="text-h6">Configurar la partida</span>
            <v-spacer></v-spacer>
            <v-chip v-if="!enviado" color="warning" size="small">cambios sin enviar</v-chip>
            <v-chip v-else color="success" size="small">en la consola</v-chip>
          </div>

          <div class="text-subtitle-1 font-weight-bold mb-1">Jugadores</div>
          <v-row dense>
            <v-col cols="12" sm="6">
              <v-combobox v-model="cfg.cazador" :items="jugadores" label="🎯 Cazador" density="compact" variant="outlined" hide-details></v-combobox>
            </v-col>
            <v-col cols="12" sm="6">
              <v-combobox v-model="cfg.pajaro" :items="jugadores" label="🐦 Pájaro" density="compact" variant="outlined" hide-details></v-combobox>
            </v-col>
          </v-row>
          <div class="d-flex flex-wrap align-center mt-2" style="gap:8px">
            <v-btn size="small" variant="tonal" @click="intercambiar">⇄ Intercambiar papeles</v-btn>
            <v-text-field v-model="nuevo" label="Nuevo jugador" density="compact" variant="outlined" hide-details style="max-width:220px" @keydown="(e) => { if (e.key === 'Enter') anadir(); }"></v-text-field>
            <v-btn size="small" variant="tonal" :disabled="!nuevo.trim()" @click="anadir">Añadir</v-btn>
          </div>
          <div v-if="cfg.cazador && cfg.cazador === cfg.pajaro" class="text-warning text-caption mt-1">El cazador y el pájaro son la misma persona.</div>

          <div class="text-subtitle-1 font-weight-bold mt-4 mb-1">Partida</div>
          <v-row dense>
            <v-col cols="12" sm="6">
              <v-select v-model="cfg.escenario" :items="escenarios" item-title="t" item-value="v" label="Escenario" density="compact" variant="outlined" hide-details></v-select>
            </v-col>
            <v-col cols="12" sm="6">
              <v-select v-model="dificultad" :items="['Fácil', 'Normal', 'Difícil', 'Personalizada']" label="Dificultad" density="compact" variant="outlined" hide-details @update:model-value="aplicarDificultad"></v-select>
            </v-col>
          </v-row>
          <div v-for="p in principales" :key="p.k" class="mt-3">
            <div class="d-flex text-body-2"><span>{{ p.t }}</span><v-spacer></v-spacer><b>{{ cfg[p.k] }} {{ p.u }}</b></div>
            <v-slider v-model="cfg[p.k]" :min="p.min" :max="p.max" :step="p.step" color="primary" density="compact" hide-details @update:model-value="dificultad = 'Personalizada'"></v-slider>
          </div>

          <v-expansion-panels class="mt-3" variant="accordion">
            <v-expansion-panel title="Ajustes avanzados">
              <v-expansion-panel-text>
                <div v-for="p in avanzados" :key="p.k" class="mt-2">
                  <div class="d-flex text-body-2"><span>{{ p.t }}</span><v-spacer></v-spacer><b>{{ cfg[p.k] }} {{ p.u }}</b></div>
                  <v-slider v-model="cfg[p.k]" :min="p.min" :max="p.max" :step="p.step" color="primary" density="compact" hide-details @update:model-value="dificultad = 'Personalizada'"></v-slider>
                </div>
              </v-expansion-panel-text>
            </v-expansion-panel>
          </v-expansion-panels>

          <div class="d-flex flex-wrap mt-4" style="gap:8px">
            <v-btn color="primary" :disabled="!valida" @click="enviar">Enviar a la consola</v-btn>
            <v-btn variant="text" @click="porDefecto">Valores por defecto</v-btn>
          </div>
        </v-card>
      </v-col>

      <!-- ============ ESTADO EN DIRECTO ============ -->
      <v-col cols="12" md="5">
        <v-card variant="outlined" class="pa-4">
          <div class="d-flex align-center mb-2">
            <span class="text-h6">Consola</span>
            <v-spacer></v-spacer>
            <v-chip :color="online ? 'success' : 'error'" size="small">{{ online ? 'en línea' : 'sin conexión' }}</v-chip>
          </div>
          <div v-if="estado" class="text-body-2">
            <div class="d-flex flex-wrap" style="gap:6px">
              <v-chip :color="colorFase" variant="flat" size="small">{{ textoFase }}</v-chip>
              <v-chip :color="mando('cazador') ? 'success' : 'error'" size="small" variant="tonal">🎯 mando {{ mando('cazador') ? (virtual('cazador') ? 'virtual' : 'OK') : 'no' }}</v-chip>
              <v-chip :color="mando('pajaro') ? 'success' : 'error'" size="small" variant="tonal">🐦 mando {{ mando('pajaro') ? (virtual('pajaro') ? 'virtual' : 'OK') : 'no' }}</v-chip>
            </div>
            <div class="marcador mt-3">
              <div><div class="text-caption">🎯 {{ estado.cazador }}</div><div class="text-h5">{{ estado.puntos_cazador }}</div></div>
              <div class="text-center"><div class="text-caption">tiempo</div><div class="text-h5">{{ reloj }}</div></div>
              <div class="text-right"><div class="text-caption">{{ estado.pajaro }} 🐦</div><div class="text-h5">{{ estado.puntos_pajaro }}</div></div>
            </div>
            <div class="d-flex mt-1 text-caption">
              <span>balas {{ estado.balas }}</span><v-spacer></v-spacer><span>vidas {{ '❤'.repeat(estado.vidas || 0) }}</span>
            </div>
            <div class="text-caption mt-2">
              Partida: {{ estado.partida_id || '—' }} · {{ estado.navegadores }} pantalla(s) ·
              <a v-if="estado.url" :href="estado.url" target="_blank">abrir el juego</a>
            </div>
            <div v-if="estado.pendientes" class="text-caption text-warning">{{ estado.pendientes }} partida(s) esperando a guardarse en MongoDB</div>
          </div>
          <div v-else class="text-body-2 text-medium-emphasis">Esperando el estado de la consola...</div>

          <div class="d-flex flex-wrap mt-4" style="gap:8px">
            <v-btn color="success" :disabled="!online || jugando" @click="orden('iniciar')">▶ Iniciar</v-btn>
            <v-btn color="error" :disabled="!online || !jugando" @click="orden('parar')">■ Parar</v-btn>
            <v-btn variant="tonal" :disabled="!online || jugando" @click="orden('reiniciar')">↺ Volver a esperar</v-btn>
          </div>
          <div v-if="!enviado" class="text-caption text-warning mt-2">Envía la configuración antes de iniciar para que se use.</div>
        </v-card>

        <v-card v-if="ultimo" variant="outlined" class="pa-4 mt-3">
          <div class="text-h6 mb-1">Última partida guardada</div>
          <div class="text-body-2">
            <b>{{ textoGanador(ultimo) }}</b><br>
            🎯 {{ ultimo.cazador.nombre }}: {{ ultimo.cazador.puntos }} pts ({{ ultimo.cazador.impactos }}/{{ ultimo.cazador.disparos }} impactos)<br>
            🐦 {{ ultimo.pajaro.nombre }}: {{ ultimo.pajaro.puntos }} pts ({{ ultimo.pajaro.vidas_restantes }} vidas, {{ ultimo.pajaro.segundos_vivo }} s)<br>
            <span class="text-caption">{{ ultimo.partida_id }} · {{ fecha(ultimo.fecha) }}</span>
          </div>
        </v-card>
      </v-col>
    </v-row>
  </div>
</template>

<script>
export default {
  data() {
    // Valores por defecto (los mismos que ConfigJuego::porDefecto() de la consola)
    const DEF = { cazador: '', pajaro: '', escenario: 'cielo', duracion_s: 60, vidas_pajaro: 3, balas_cargador: 5, radio_impacto_px: 40,
      invulnerable_s: 1.5, cadencia_s: 0.4, recarga_s: 1, turbo_s: 1, turbo_espera_s: 5, sensibilidad_px_grado: 8, velocidad_pajaro: 260 };
    return {
      DEF,
      DIFICULTAD: {
        'Fácil':   { radio_impacto_px: 60, velocidad_pajaro: 200, vidas_pajaro: 3, balas_cargador: 8 },
        'Normal':  { radio_impacto_px: 40, velocidad_pajaro: 260, vidas_pajaro: 3, balas_cargador: 5 },
        'Difícil': { radio_impacto_px: 28, velocidad_pajaro: 340, vidas_pajaro: 3, balas_cargador: 4 }
      },
      cfg: { ...DEF }, enviado: true, cargando: false, dificultad: 'Normal',
      jugadores: [], nuevo: '', estado: null, online: false, ultimo: null,
      escenarios: [{ t: 'Cielo', v: 'cielo' }, { t: 'Bosque', v: 'bosque' }, { t: 'Noche', v: 'noche' }],
      principales: [
        { k: 'duracion_s', t: 'Duración', u: 's', min: 15, max: 300, step: 15 },
        { k: 'vidas_pajaro', t: 'Vidas del pájaro', u: '', min: 1, max: 10, step: 1 },
        { k: 'balas_cargador', t: 'Balas por cargador', u: '', min: 1, max: 30, step: 1 },
        { k: 'radio_impacto_px', t: 'Radio de impacto (tamaño de la mira)', u: 'px', min: 10, max: 150, step: 2 },
        { k: 'velocidad_pajaro', t: 'Velocidad del pájaro', u: 'px/s', min: 50, max: 800, step: 10 }
      ],
      avanzados: [
        { k: 'invulnerable_s', t: 'Invulnerable tras un impacto', u: 's', min: 0, max: 5, step: 0.5 },
        { k: 'cadencia_s', t: 'Tiempo mínimo entre disparos', u: 's', min: 0.1, max: 3, step: 0.1 },
        { k: 'recarga_s', t: 'Tiempo apuntando al suelo para recargar', u: 's', min: 0.2, max: 5, step: 0.1 },
        { k: 'turbo_s', t: 'Duración del turbo', u: 's', min: 0.2, max: 5, step: 0.1 },
        { k: 'turbo_espera_s', t: 'Espera entre turbos', u: 's', min: 0, max: 30, step: 1 },
        { k: 'sensibilidad_px_grado', t: 'Sensibilidad de la mira', u: 'px/°', min: 2, max: 30, step: 0.5 }
      ]
    };
  },
  computed: {
    valida() { return !!(this.cfg.cazador && this.cfg.pajaro); },
    jugando() { return this.estado && (this.estado.fase === 'jugando' || this.estado.fase === 'cuenta_atras'); },
    textoFase() { return { esperando: 'esperando', cuenta_atras: 'cuenta atrás', jugando: 'jugando', fin: 'terminada' }[this.estado.fase] || this.estado.fase; },
    colorFase() { return { esperando: 'info', cuenta_atras: 'warning', jugando: 'success', fin: 'secondary' }[this.estado.fase] || 'grey'; },
    reloj() { const r = Math.ceil(this.estado.restante_s || 0); return Math.floor(r / 60) + ':' + String(r % 60).padStart(2, '0'); }
  },
  watch: {
    cfg: { deep: true, handler() { if (!this.cargando) this.enviado = false; } },
    msg(m) { this.recibir(m); }
  },
  mounted() {
    this.$socket.on('msg-input:' + this.id, this.recibir);
    if (this.msg) this.recibir(this.msg);
    this.send({ topic: 'cargar' });
  },
  unmounted() { this.$socket.off('msg-input:' + this.id, this.recibir); },
  methods: {
    recibir(m) {
      if (!m || !m.topic) return;
      const p = m.payload;
      if (m.topic === 'todo') { ['jugadores', 'config', 'estado', 'conexion', 'ultimo'].forEach((k) => p[k] !== undefined && this.recibir({ topic: k, payload: p[k] })); }
      else if (m.topic === 'jugadores') this.jugadores = p || [];
      else if (m.topic === 'estado') { this.estado = p; if (p) this.online = true; }
      else if (m.topic === 'conexion') this.online = !!(p && p.online);
      else if (m.topic === 'ultimo') this.ultimo = p;
      else if (m.topic === 'config' && p) {
        this.cargando = true;
        this.cfg = { ...this.DEF, ...p };
        this.$nextTick(() => { this.cargando = false; this.enviado = true; });
      }
    },
    enviar() {
      this.cfg.cazador = String(this.cfg.cazador || '').trim();
      this.cfg.pajaro = String(this.cfg.pajaro || '').trim();
      this.send({ topic: 'config', payload: { ...this.cfg } });
      this.enviado = true;
    },
    orden(o) { this.send({ topic: 'orden', payload: o }); },
    intercambiar() { const c = this.cfg.cazador; this.cfg.cazador = this.cfg.pajaro; this.cfg.pajaro = c; },
    anadir() { const n = this.nuevo.trim(); if (!n) return; this.send({ topic: 'nuevo_jugador', payload: n }); this.nuevo = ''; },
    porDefecto() { this.cfg = { ...this.DEF, cazador: this.cfg.cazador, pajaro: this.cfg.pajaro }; this.dificultad = 'Normal'; },
    aplicarDificultad(d) { if (this.DIFICULTAD[d]) Object.assign(this.cfg, this.DIFICULTAD[d]); this.$nextTick(() => { this.dificultad = d; }); },
    mando(r) { return this.estado && this.estado.mandos && this.estado.mandos[r] && this.estado.mandos[r].conectado; },
    virtual(r) { return this.estado && this.estado.mandos && this.estado.mandos[r] && this.estado.mandos[r].virtual; },
    textoGanador(p) { return p.ganador === 'cazador' ? '¡Ganó ' + p.cazador.nombre + ' (cazador)!' : p.ganador === 'pajaro' ? '¡Ganó ' + p.pajaro.nombre + ' (pájaro)!' : 'Partida parada (no cuenta)'; },
    fecha(f) { return f ? new Date(f).toLocaleString('es-ES') : ''; }
  }
};
</script>

<style scoped>
.consola-partida .marcador { display: grid; grid-template-columns: 1fr auto 1fr; gap: 8px; align-items: end; }
</style>
