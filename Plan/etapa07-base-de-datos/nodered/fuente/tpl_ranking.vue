<template>
  <div class="consola-ranking">
    <!-- Totales -->
    <v-row dense>
      <v-col v-for="c in tarjetas" :key="c.t" cols="6" md="2">
        <v-card variant="outlined" class="pa-3 text-center">
          <div class="text-caption text-medium-emphasis">{{ c.t }}</div>
          <div class="text-h5">{{ c.v }}</div>
        </v-card>
      </v-col>
    </v-row>

    <v-card variant="outlined" class="mt-3">
      <div class="d-flex align-center px-3 pt-2">
        <v-tabs v-model="pestana" density="compact" color="primary">
          <v-tab value="jugadores">Jugadores</v-tab>
          <v-tab value="cazadores">🎯 Cazadores</v-tab>
          <v-tab value="pajaros">🐦 Pájaros</v-tab>
          <v-tab value="partidas">Partidas</v-tab>
          <v-tab value="ficha">Ficha de jugador</v-tab>
        </v-tabs>
        <v-spacer></v-spacer>
        <span class="text-caption text-medium-emphasis mr-2">{{ actualizado }}</span>
        <v-btn size="small" variant="tonal" @click="actualizar">Actualizar</v-btn>
      </div>

      <div class="pa-3">
        <!-- Ranking general -->
        <table v-if="pestana === 'jugadores'" class="tabla">
          <thead><tr><th>#</th><th>Jugador</th><th class="text-right">Partidas</th><th class="text-right">Victorias</th><th class="text-right">% victorias</th><th class="text-right">Puntos totales</th><th>Última partida</th></tr></thead>
          <tbody>
            <tr v-for="(j, i) in d.jugadores" :key="j._id" @click="verFicha(j._id)" style="cursor:pointer">
              <td>{{ medalla(i) }}</td><td><b>{{ j._id }}</b></td><td class="text-right">{{ j.partidas }}</td><td class="text-right">{{ j.victorias }}</td>
              <td class="text-right">{{ pct(j.victorias, j.partidas) }}</td><td class="text-right">{{ j.puntos_total }}</td><td>{{ fecha(j.ultima) }}</td>
            </tr>
            <tr v-if="!d.jugadores.length"><td colspan="7" class="text-medium-emphasis">Aún no hay partidas guardadas.</td></tr>
          </tbody>
        </table>

        <!-- Ranking cazadores -->
        <table v-if="pestana === 'cazadores'" class="tabla">
          <thead><tr><th>#</th><th>Cazador</th><th class="text-right">Mejor</th><th class="text-right">Media</th><th class="text-right">Partidas</th><th class="text-right">Pájaros cazados</th><th class="text-right">Puntería</th></tr></thead>
          <tbody>
            <tr v-for="(j, i) in d.cazadores" :key="j._id" @click="verFicha(j._id)" style="cursor:pointer">
              <td>{{ medalla(i) }}</td><td><b>{{ j._id }}</b></td><td class="text-right"><b>{{ j.mejor }}</b></td><td class="text-right">{{ Math.round(j.media) }}</td>
              <td class="text-right">{{ j.partidas }}</td><td class="text-right">{{ j.victorias }}</td><td class="text-right">{{ pct(j.impactos, j.disparos) }}</td>
            </tr>
          </tbody>
        </table>

        <!-- Ranking pájaros -->
        <table v-if="pestana === 'pajaros'" class="tabla">
          <thead><tr><th>#</th><th>Pájaro</th><th class="text-right">Mejor</th><th class="text-right">Media</th><th class="text-right">Partidas</th><th class="text-right">Sobrevivió</th><th class="text-right">Segundos vivo (media)</th></tr></thead>
          <tbody>
            <tr v-for="(j, i) in d.pajaros" :key="j._id" @click="verFicha(j._id)" style="cursor:pointer">
              <td>{{ medalla(i) }}</td><td><b>{{ j._id }}</b></td><td class="text-right"><b>{{ j.mejor }}</b></td><td class="text-right">{{ Math.round(j.media) }}</td>
              <td class="text-right">{{ j.partidas }}</td><td class="text-right">{{ j.victorias }}</td><td class="text-right">{{ Math.round(j.vivo_medio || 0) }}</td>
            </tr>
          </tbody>
        </table>

        <!-- Últimas partidas + gráfico -->
        <div v-if="pestana === 'partidas'">
          <div class="text-subtitle-2 mb-1">Puntos de las últimas {{ grafico.length }} partidas <span class="leyenda caz"></span> cazador <span class="leyenda paj"></span> pájaro</div>
          <svg :viewBox="'0 0 ' + (grafico.length * 34 + 10) + ' 170'" class="grafico" preserveAspectRatio="xMinYMid meet">
            <g v-for="(p, i) in grafico" :key="p.partida_id">
              <rect :x="8 + i * 34" :y="150 - alto(p.cazador.puntos)" width="12" :height="alto(p.cazador.puntos)" class="caz"><title>{{ p.cazador.nombre }}: {{ p.cazador.puntos }}</title></rect>
              <rect :x="21 + i * 34" :y="150 - alto(p.pajaro.puntos)" width="12" :height="alto(p.pajaro.puntos)" class="paj"><title>{{ p.pajaro.nombre }}: {{ p.pajaro.puntos }}</title></rect>
              <text :x="20 + i * 34" y="165" text-anchor="middle" font-size="9">{{ p.ganador === 'cazador' ? '🎯' : p.ganador === 'pajaro' ? '🐦' : '·' }}</text>
            </g>
          </svg>
          <table class="tabla mt-2">
            <thead><tr><th>Fecha</th><th>🎯 Cazador</th><th class="text-right">Pts</th><th>🐦 Pájaro</th><th class="text-right">Pts</th><th>Ganador</th><th>Final</th><th>Escenario</th></tr></thead>
            <tbody>
              <tr v-for="p in d.ultimas" :key="p.partida_id" :class="{ parada: p.valida === false }">
                <td>{{ fecha(p.fecha) }}</td><td>{{ p.cazador.nombre }}</td><td class="text-right">{{ p.cazador.puntos }}</td>
                <td>{{ p.pajaro.nombre }}</td><td class="text-right">{{ p.pajaro.puntos }}</td>
                <td>{{ p.ganador === 'cazador' ? '🎯 ' + p.cazador.nombre : p.ganador === 'pajaro' ? '🐦 ' + p.pajaro.nombre : '—' }}</td>
                <td>{{ motivo(p) }}</td><td>{{ p.escenario }}{{ p.origen === 'simulador' ? ' (sim.)' : '' }}</td>
              </tr>
            </tbody>
          </table>
        </div>

        <!-- Ficha de un jugador -->
        <div v-if="pestana === 'ficha'">
          <v-select v-model="jugador" :items="nombres" label="Jugador" density="compact" variant="outlined" style="max-width:300px" @update:model-value="verFicha"></v-select>
          <div v-if="ficha && ficha.jugador === jugador">
            <div class="text-body-2 mb-2">{{ ficha.partidas.length }} partidas · ganadas {{ ficha.partidas.filter(ganada).length }} ·
              mejor como cazador {{ mejor('cazador') }} · mejor como pájaro {{ mejor('pajaro') }}</div>
            <table class="tabla">
              <thead><tr><th>Fecha</th><th>Papel</th><th class="text-right">Pts</th><th>Rival</th><th class="text-right">Pts rival</th><th>Resultado</th></tr></thead>
              <tbody>
                <tr v-for="p in ficha.partidas" :key="p.partida_id" :class="{ parada: p.valida === false }">
                  <td>{{ fecha(p.fecha) }}</td><td>{{ papel(p) === 'cazador' ? '🎯 cazador' : '🐦 pájaro' }}</td>
                  <td class="text-right">{{ p[papel(p)].puntos }}</td><td>{{ p[otro(p)].nombre }}</td><td class="text-right">{{ p[otro(p)].puntos }}</td>
                  <td>{{ p.valida === false ? 'parada' : ganada(p) ? '✅ ganada' : '❌ perdida' }}</td>
                </tr>
              </tbody>
            </table>
          </div>
        </div>
      </div>
    </v-card>
  </div>
</template>

<script>
export default {
  data() {
    return { d: { totales: {}, jugadores: [], cazadores: [], pajaros: [], ultimas: [] }, pestana: 'jugadores', actualizado: '', jugador: null, ficha: null };
  },
  computed: {
    tarjetas() {
      const t = this.d.totales || {};
      return [
        { t: 'Partidas', v: t.validas || 0 },
        { t: 'Gana el cazador', v: t.gana_cazador || 0 },
        { t: 'Gana el pájaro', v: t.gana_pajaro || 0 },
        { t: 'Récord cazador', v: t.record_caz || 0 },
        { t: 'Récord pájaro', v: t.record_paj || 0 },
        { t: 'Duración media', v: Math.round(t.duracion_media || 0) + ' s' }
      ];
    },
    grafico() { return (this.d.ultimas || []).slice(0, 15).reverse(); },
    maximo() { return Math.max(100, ...this.grafico.map((p) => Math.max(p.cazador.puntos, p.pajaro.puntos))); },
    nombres() { return (this.d.jugadores || []).map((j) => j._id); }
  },
  watch: { msg(m) { this.recibir(m); } },
  mounted() {
    this.$socket.on('msg-input:' + this.id, this.recibir);
    if (this.msg) this.recibir(this.msg);
    this.actualizar();
  },
  unmounted() { this.$socket.off('msg-input:' + this.id, this.recibir); },
  methods: {
    recibir(m) {
      if (!m || !m.payload) return;
      if (m.topic === 'ranking') {
        const p = m.payload;
        this.d = { totales: (p.totales && p.totales[0]) || {}, jugadores: p.jugadores || [], cazadores: p.cazadores || [], pajaros: p.pajaros || [], ultimas: p.ultimas || [] };
        this.actualizado = 'actualizado ' + new Date().toLocaleTimeString('es-ES');
        if (this.jugador) this.verFicha(this.jugador);
      } else if (m.topic === 'ficha') this.ficha = m.payload;
    },
    actualizar() { this.send({ topic: 'actualizar' }); },
    verFicha(n) { if (!n) return; this.jugador = n; this.pestana = 'ficha'; this.send({ topic: 'ficha', payload: n }); },
    medalla(i) { return ['🥇', '🥈', '🥉'][i] || i + 1; },
    pct(a, b) { return b ? Math.round(100 * a / b) + ' %' : '—'; },
    fecha(f) { return f ? new Date(f).toLocaleString('es-ES', { dateStyle: 'short', timeStyle: 'short' }) : ''; },
    alto(v) { return Math.max(1, 140 * (v || 0) / this.maximo); },
    motivo(p) { return { muerte: 'pájaro abatido', tiempo: 'tiempo agotado', parada: 'parada (no cuenta)' }[p.motivo] || p.motivo || ''; },
    papel(p) { return p.cazador.nombre === this.jugador ? 'cazador' : 'pajaro'; },
    otro(p) { return this.papel(p) === 'cazador' ? 'pajaro' : 'cazador'; },
    ganada(p) { return p.ganador === this.papel(p); },
    mejor(r) { const v = this.ficha.partidas.filter((p) => this.papel(p) === r && p.valida !== false).map((p) => p[r].puntos); return v.length ? Math.max(...v) : '—'; }
  }
};
</script>

<style scoped>
.consola-ranking .grafico { width: 100%; max-height: 190px; }
.consola-ranking .caz { fill: #e8572a; }
.consola-ranking .paj { fill: #2a8de8; }
.consola-ranking .leyenda { display: inline-block; width: 10px; height: 10px; margin: 0 2px 0 8px; }
.consola-ranking .leyenda.caz { background: #e8572a; }
.consola-ranking .leyenda.paj { background: #2a8de8; }
.consola-ranking tr.parada td { color: #999; font-style: italic; }
.consola-ranking .tabla { width: 100%; border-collapse: collapse; font-size: 0.875rem; }
.consola-ranking .tabla th { text-align: left; font-weight: 600; color: #555; border-bottom: 2px solid #d5dbe5; padding: 6px 8px; white-space: nowrap; }
.consola-ranking .tabla td { border-bottom: 1px solid #edf0f5; padding: 6px 8px; }
.consola-ranking .tabla th.text-right, .consola-ranking .tabla td.text-right { text-align: right; }
.consola-ranking .tabla tbody tr:hover { background: #f5f7fb; }
</style>
