// Página del juego: la sirve la consola desde su flash. SOLO DIBUJA lo que la
// consola le envía por WebSocket (estado a 50 Hz). Toda la lógica está en la ESP32.
// Con ?virtual=1 (o ?virtual=cazador / ?virtual=pajaro) el ratón y el teclado
// hacen de mando cuando no hay mando real conectado.
#pragma once

const char PAGINA[] = R"rawliteral(<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Cazador vs. Pájaro</title>
<style>
  html, body { margin: 0; height: 100%; background: #0b0f17; color: #eef2f8; font-family: system-ui, sans-serif; overflow: hidden; }
  canvas { position: absolute; inset: 0; margin: auto; display: block; }
  #barra { position: absolute; left: 8px; bottom: 6px; font: 12px monospace; color: #8b97ab; }
  #ayuda { position: absolute; right: 8px; bottom: 6px; font: 12px sans-serif; color: #8b97ab; text-align: right; }
</style>
</head>
<body>
<canvas id="c"></canvas>
<div id="barra">conectando...</div>
<div id="ayuda"></div>
<script>
const cv = document.getElementById('c'), ctx = cv.getContext('2d');
const $ = (id) => document.getElementById(id);
let W = 900, H = 520, escala = 1;
let info = { cazador: 'Cazador', pajaro: 'Pájaro', escenario: 'cielo', duracion_s: 60, vidas_pajaro: 3, balas_cargador: 5, radio_impacto_px: 40, sensibilidad_px_grado: 8 };
let f = null, ultimoFrame = 0, disparosAnt = 0, fin = null, efectos = [], conectado = false, fps = 0, nFrames = 0;

// ---------- Tamaño: el mundo de la consola se escala a la ventana ----------
function ajustar() {
  escala = Math.min(innerWidth / W, (innerHeight - 4) / H);
  cv.width = Math.round(W * escala * devicePixelRatio);
  cv.height = Math.round(H * escala * devicePixelRatio);
  cv.style.width = Math.round(W * escala) + 'px';
  cv.style.height = Math.round(H * escala) + 'px';
}
addEventListener('resize', ajustar);
ajustar();

// ---------- WebSocket con la consola ----------
let ws;
function conectar() {
  ws = new WebSocket('ws://' + location.host + '/ws');
  ws.onopen = () => { conectado = true; ws.send('i'); };
  ws.onclose = () => { conectado = false; setTimeout(conectar, 1000); };
  ws.onmessage = (ev) => {
    const d = JSON.parse(ev.data);
    if (d.t === 'f') {
      if (d.d > disparosAnt && f) efectos.push({ tipo: 'disparo', x: d.cx, y: d.cy, t: performance.now() });
      disparosAnt = d.d;
      if (d.f !== 3) fin = null;
      f = d; ultimoFrame = performance.now(); nFrames++;
    } else if (d.t === 'info') {
      info = d;
      if (d.W && (d.W !== W || d.H !== H)) { W = d.W; H = d.H; ajustar(); }
    } else if (d.t === 'ev') {
      if (d.e === 'impacto' && f) efectos.push({ tipo: 'impacto', x: f.px, y: f.py, pts: d.a, t: performance.now() });
      if (d.e === 'fin') fin = d;
      if (d.e === 'recarga' && f) efectos.push({ tipo: 'texto', x: f.cx, y: f.cy - 40, txt: '¡Recargado!', t: performance.now() });
      if (d.e === 'sin_balas' && f) efectos.push({ tipo: 'texto', x: f.cx, y: f.cy - 40, txt: 'Sin balas: apunta al suelo', t: performance.now() });
      if (d.e === 'turbo' && f) efectos.push({ tipo: 'texto', x: f.px, y: f.py - 40, txt: '¡Turbo!', t: performance.now() });
    }
  };
}
setInterval(() => { fps = nFrames; nFrames = 0; }, 1000);

// ---------- Mando virtual (solo si se pide en la URL) ----------
const modo = new URLSearchParams(location.search).get('virtual');
const virtCaz = modo === '1' || modo === 'cazador', virtPaj = modo === '1' || modo === 'pajaro';
const raton = { x: W / 2, y: H / 2, boton: false }, teclas = {};
if (virtCaz || virtPaj) {
  $('ayuda').innerHTML = (virtCaz ? 'Cazador: ratón = apuntar, clic = disparar, R = recargar<br>' : '') +
                         (virtPaj ? 'Pájaro: flechas/WASD = volar, espacio = turbo' : '');
  cv.addEventListener('mousemove', (e) => { const r = cv.getBoundingClientRect(); raton.x = (e.clientX - r.left) / escala; raton.y = (e.clientY - r.top) / escala; });
  cv.addEventListener('mousedown', () => raton.boton = true);
  addEventListener('mouseup', () => raton.boton = false);
  addEventListener('keydown', (e) => { teclas[e.code] = true; if (e.code === 'Space' || e.code.startsWith('Arrow')) e.preventDefault(); });
  addEventListener('keyup', (e) => teclas[e.code] = false);
  if (virtCaz) cv.style.cursor = 'none';
  setInterval(() => {
    if (!ws || ws.readyState !== 1) return;
    const s = info.sensibilidad_px_grado || 8;
    if (virtCaz) {
      const yaw = (raton.x - W / 2) / s, pitch = teclas.KeyR ? -70 : -(raton.y - H / 2) / s;
      ws.send('v,1,' + yaw.toFixed(1) + ',' + pitch.toFixed(1) + ',0,' + (raton.boton ? 1 : 0));
    }
    if (virtPaj) {
      const eje = (a, b) => (teclas[a] ? 1 : 0) - (teclas[b] ? 1 : 0);
      const roll = 30 * (eje('ArrowRight', 'ArrowLeft') || eje('KeyD', 'KeyA'));
      const pitch = 30 * (eje('ArrowUp', 'ArrowDown') || eje('KeyW', 'KeyS'));
      ws.send('v,2,0,' + pitch + ',' + roll + ',' + (teclas.Space ? 1 : 0));
    }
  }, 20);
}

// ---------- Dibujo ----------
const estrellas = Array.from({ length: 70 }, () => [Math.random(), Math.random() * 0.7, Math.random() * 1.5 + 0.5]);
function fondo(t) {
  const esc = info.escenario;
  let g = ctx.createLinearGradient(0, 0, 0, H);
  if (esc === 'noche') { g.addColorStop(0, '#060a1c'); g.addColorStop(1, '#1d2547'); }
  else if (esc === 'bosque') { g.addColorStop(0, '#7cc4e8'); g.addColorStop(1, '#d9f0d0'); }
  else { g.addColorStop(0, '#3f8fd8'); g.addColorStop(1, '#bfe3ff'); }
  ctx.fillStyle = g; ctx.fillRect(0, 0, W, H);
  if (esc === 'noche') {
    ctx.fillStyle = '#fff';
    for (const [x, y, r] of estrellas) { ctx.globalAlpha = 0.5 + 0.5 * Math.sin(t / 700 + x * 50); ctx.beginPath(); ctx.arc(x * W, y * H, r, 0, 7); ctx.fill(); }
    ctx.globalAlpha = 1; ctx.fillStyle = '#f4f1d0'; ctx.beginPath(); ctx.arc(W * 0.85, H * 0.15, 30, 0, 7); ctx.fill();
  } else {
    ctx.fillStyle = 'rgba(255,255,255,0.85)';
    for (let i = 0; i < 4; i++) {
      const x = ((t / 60 * (i + 1) * 0.3 + i * 260) % (W + 200)) - 100, y = 60 + i * 45;
      ctx.beginPath(); ctx.ellipse(x, y, 60, 18, 0, 0, 7); ctx.ellipse(x + 35, y - 10, 40, 16, 0, 0, 7); ctx.fill();
    }
  }
  if (esc === 'bosque') {
    ctx.fillStyle = '#3d7a3a'; ctx.beginPath(); ctx.moveTo(0, H);
    for (let x = 0; x <= W; x += 20) ctx.lineTo(x, H - 70 - 25 * Math.sin(x / 90));
    ctx.lineTo(W, H); ctx.fill();
    ctx.fillStyle = '#25522a';
    for (let x = 30; x < W; x += 85) { ctx.beginPath(); ctx.moveTo(x, H - 60); ctx.lineTo(x + 22, H - 140 - (x % 3) * 15); ctx.lineTo(x + 44, H - 60); ctx.fill(); }
  } else {
    ctx.fillStyle = esc === 'noche' ? '#11162b' : '#5c8f55';
    ctx.fillRect(0, H - 28, W, 28);
  }
}

function pajaro(x, y, incl, t, parpadea, turbo) {
  if (parpadea && Math.floor(t / 100) % 2) return;
  ctx.save(); ctx.translate(x, y); ctx.rotate(incl * Math.PI / 180);
  if (turbo) { ctx.fillStyle = 'rgba(255,200,60,0.5)'; for (let i = 1; i <= 3; i++) { ctx.beginPath(); ctx.arc(-18 * i, 0, 10 - 2 * i, 0, 7); ctx.fill(); } }
  const ala = Math.sin(t / (turbo ? 40 : 80)) * 14;
  ctx.fillStyle = '#d94f3d';
  ctx.beginPath(); ctx.ellipse(0, 0, 24, 15, 0, 0, 7); ctx.fill();
  ctx.fillStyle = '#b23a2c';
  ctx.beginPath(); ctx.moveTo(-6, -2); ctx.lineTo(-22, -14 - ala); ctx.lineTo(8, -4); ctx.fill();
  ctx.fillStyle = '#f2b134'; ctx.beginPath(); ctx.moveTo(22, -3); ctx.lineTo(34, 2); ctx.lineTo(22, 6); ctx.fill();
  ctx.fillStyle = '#fff'; ctx.beginPath(); ctx.arc(12, -5, 5, 0, 7); ctx.fill();
  ctx.fillStyle = '#000'; ctx.beginPath(); ctx.arc(13.5, -5, 2.3, 0, 7); ctx.fill();
  ctx.restore();
}

function mira(x, y, r, recarga) {
  ctx.strokeStyle = '#ff3b3b'; ctx.lineWidth = 3;
  ctx.beginPath(); ctx.arc(x, y, r, 0, 7); ctx.stroke();
  ctx.beginPath(); ctx.moveTo(x - r - 10, y); ctx.lineTo(x - 6, y); ctx.moveTo(x + 6, y); ctx.lineTo(x + r + 10, y);
  ctx.moveTo(x, y - r - 10); ctx.lineTo(x, y - 6); ctx.moveTo(x, y + 6); ctx.lineTo(x, y + r + 10); ctx.stroke();
  if (recarga > 0) { ctx.strokeStyle = '#ffd23b'; ctx.lineWidth = 6; ctx.beginPath(); ctx.arc(x, y, r + 8, -Math.PI / 2, -Math.PI / 2 + recarga * 2 * Math.PI); ctx.stroke(); }
}

function texto(t, x, y, tam, color, alin) {
  ctx.font = 'bold ' + tam + 'px system-ui, sans-serif'; ctx.textAlign = alin || 'center'; ctx.textBaseline = 'middle';
  ctx.lineWidth = Math.max(3, tam / 8); ctx.strokeStyle = 'rgba(0,0,0,0.65)'; ctx.strokeText(t, x, y);
  ctx.fillStyle = color || '#fff'; ctx.fillText(t, x, y);
}

function hud(d) {
  ctx.fillStyle = 'rgba(0,0,0,0.35)'; ctx.fillRect(0, 0, W, 46);
  texto('🎯 ' + info.cazador + '  ' + d.pc + ' pts', 12, 16, 18, '#ffd6d6', 'left');
  let balas = ''; for (let i = 0; i < info.balas_cargador; i++) balas += i < d.b ? '▮' : '▯';
  texto(balas, 12, 36, 14, '#ffd23b', 'left');
  texto(d.pp + ' pts  ' + info.pajaro + ' 🐦', W - 12, 16, 18, '#d6ecff', 'right');
  let vidas = ''; for (let i = 0; i < info.vidas_pajaro; i++) vidas += i < d.v ? '❤' : '♡';
  texto(vidas + (d.tl ? '  turbo listo' : '  turbo...'), W - 12, 36, 14, '#ff8a8a', 'right');
  const r = Math.ceil(d.r);
  texto(String(Math.floor(r / 60)) + ':' + String(r % 60).padStart(2, '0'), W / 2, 23, 26, r <= 10 && d.f === 2 ? '#ff5d5d' : '#fff');
}

function dibujar() {
  const t = performance.now();
  ctx.setTransform(escala * devicePixelRatio, 0, 0, escala * devicePixelRatio, 0, 0);
  fondo(t);
  const viejo = !f || t - ultimoFrame > 1000;
  if (f) {
    pajaro(f.px, f.py, f.i, t, f.inv, f.tu);
    if (f.f !== 0 || f.m1) mira(f.cx, f.cy, info.radio_impacto_px || 40, f.re);
    hud(f);
  }
  efectos = efectos.filter((e) => t - e.t < 900);
  for (const e of efectos) {
    const k = (t - e.t) / 900;
    if (e.tipo === 'disparo') { ctx.strokeStyle = 'rgba(255,255,255,' + (1 - k) + ')'; ctx.lineWidth = 4; ctx.beginPath(); ctx.arc(e.x, e.y, 10 + 50 * k, 0, 7); ctx.stroke(); }
    if (e.tipo === 'impacto') { ctx.fillStyle = 'rgba(255,120,40,' + (1 - k) + ')'; ctx.beginPath(); ctx.arc(e.x, e.y, 20 + 40 * k, 0, 7); ctx.fill(); texto('+' + e.pts, e.x, e.y - 40 - 40 * k, 26, '#ffe14d'); }
    if (e.tipo === 'texto') texto(e.txt, e.x, e.y - 30 * k, 18, '#fff');
  }
  if (f) {
    if (f.f === 0) {
      ctx.fillStyle = 'rgba(0,0,0,0.45)'; ctx.fillRect(0, 0, W, H);
      texto('Cazador vs. Pájaro', W / 2, H / 2 - 70, 46, '#fff');
      texto('🎯 ' + info.cazador + '   vs   ' + info.pajaro + ' 🐦', W / 2, H / 2 - 10, 26, '#ffe9a8');
      texto('Mandos: cazador ' + (f.m1 ? '✔' : '✘') + '   pájaro ' + (f.m2 ? '✔' : '✘'), W / 2, H / 2 + 35, 18, f.m1 && f.m2 ? '#8dffb0' : '#ffb0b0');
      texto('Esperando a que empiece la partida (dashboard de Node-RED o botón de la consola)', W / 2, H / 2 + 75, 16, '#cfd8e6');
    } else if (f.f === 1) {
      texto(String(Math.ceil(f.r)), W / 2, H / 2, 140, '#fff');
    } else if (f.f === 3) {
      ctx.fillStyle = 'rgba(0,0,0,0.5)'; ctx.fillRect(0, 0, W, H);
      const g = fin ? fin.ganador : (f.v === 0 ? 'cazador' : 'pajaro');
      const titulo = g === 'cazador' ? '¡Gana ' + info.cazador + ' (cazador)!' : g === 'pajaro' ? '¡Gana ' + info.pajaro + ' (pájaro)!' : 'Partida parada';
      texto(titulo, W / 2, H / 2 - 60, 42, '#ffe14d');
      texto('🎯 ' + info.cazador + ': ' + f.pc + ' pts      🐦 ' + info.pajaro + ': ' + f.pp + ' pts', W / 2, H / 2, 24, '#fff');
      if (fin && fin.motivo) texto(fin.motivo === 'muerte' ? 'El pájaro se quedó sin vidas' : fin.motivo === 'tiempo' ? 'Se acabó el tiempo' : 'Parada desde el dashboard', W / 2, H / 2 + 45, 18, '#cfd8e6');
    }
  }
  if (viejo) { ctx.fillStyle = 'rgba(0,0,0,0.6)'; ctx.fillRect(0, 0, W, H); texto(conectado ? 'Esperando datos de la consola...' : 'Sin conexión con la consola', W / 2, H / 2, 28, '#ffb0b0'); }
  $('barra').textContent = (conectado ? 'consola OK' : 'sin consola') + ' · ' + fps + ' fps de la consola' +
    (f ? ' · mandos: cazador ' + (f.m1 ? 'OK' : '—') + ', pájaro ' + (f.m2 ? 'OK' : '—') : '') + (info.partida_id ? ' · ' + info.partida_id : '');
  requestAnimationFrame(dibujar);
}
conectar();
dibujar();
</script>
</body>
</html>
)rawliteral";
