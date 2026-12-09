# Pestaña "Consola II16 - Telegram" (etapa 8). Lo ejecuta generar.py: usa sus funciones y variables.
# Necesita el nodo node-red-contrib-telegrambot. El token del bot va en las credenciales del nodo
# de configuración (no se guarda en el flujo ni en el repositorio).

TAB_PRINCIPAL = TAB
TAB = TAB_TG            # los nodos que se creen a partir de aquí van a la pestaña de Telegram

BOT = nid()
FN_CMD, FN_FMT_RANK, FN_FMT_ULT, FN_FMT_PART, FN_RESP_ORDEN, FN_CANAL_EV, FN_CANAL_CON, LI_ENVIAR, FN_CFG_TG, FN_FOTA = (nid() for _ in range(10))

comentario('⚙ Configuración de Telegram: canal y quién puede controlar la consola (editad esta función)', 330, 40,
           'Pon el token del bot en el nodo de configuración "Bot de la consola" (doble clic en "Mensajes al bot" -> lápiz).\n'
           'Solo una instancia de Node-RED con el token real a la vez: si no, el bot responde dos veces.')
CFG_TG = r'''// ====== EDITAD AQUÍ ======
// Canal de difusión: '@nombre_del_canal' (público) o el id numérico -100XXXXXXXXXX (privado).
// El bot tiene que ser ADMINISTRADOR del canal. '' = no publicar en el canal.
flow.set('tg_canal', '');
// chatId de quien puede CONTROLAR la consola (/partida, /iniciar, /parar, /vibrar, /led, /actualizar).
// Cada uno escribe /id al bot para saber el suyo. Consultar (/estado, /ranking...) lo puede cualquiera.
flow.set('tg_autorizados', []);
// =========================
node.status({ fill: 'green', shape: 'dot', text: 'canal: ' + (flow.get('tg_canal') || 'ninguno') + ' · ' + flow.get('tg_autorizados').length + ' autorizado(s)' });
return null;'''
funcion('⚙ Configuración de Telegram', CFG_TG, 420, 80, [[]], id=FN_CFG_TG)
nodo('inject', 150, 80, [[FN_CFG_TG]], name='al arrancar', props=[], repeat='', crontab='', once=True, onceDelay='0.5', topic='')

# ---------------- Bot: comandos ----------------
comentario('Bot: comandos (cualquier mensaje al bot entra por "Mensajes al bot" o por los inject de prueba)', 370, 160)
COMANDOS = r'''// Comandos del bot. Entrada: msg.payload = { chatId, type, content } (nodo "telegram receiver")
const p = msg.payload || {};
if (p.type && p.type !== 'message') return null;
const texto = String(p.content || '').trim();
if (!texto.startsWith('/')) return null;
const chatId = p.chatId;
const [cmdBruto, ...args] = texto.split(/\s+/);
const cmd = cmdBruto.split('@')[0].toLowerCase();          // /ranking@MiBot -> /ranking
const esc = (s) => String(s ?? '').replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
const resp = (t) => ({ payload: { chatId, type: 'message', content: t, options: { parse_mode: 'HTML' } } });
const estado = global.get('consola_estado');
const conex = global.get('consola_conexion') || { online: false };
const cfg = global.get('consola_config') || {};
const jugando = estado && conex.online && (estado.fase === 'jugando' || estado.fase === 'cuenta_atras');
const autorizados = (flow.get('tg_autorizados') || []).map(String);
const control = ['/partida', '/iniciar', '/parar', '/vibrar', '/led', '/actualizar'];
const orden = (o, extra) => ({ payload: Object.assign({ orden: o, origen: 'telegram' }, extra || {}) });
const pendiente = (o) => { const pend = flow.get('tg_pendientes') || {}; pend[o] = { chatId, t: Date.now() }; flow.set('tg_pendientes', pend); };
// salidas: 1 respuesta · 2 orden a la consola · 3 config a la consola · 4 ranking · 5 últimas partidas
// · 6 orden que tiene que llegar DESPUÉS de la config (pasa por un retardo de 0,5 s)
const S = (r, o, c, rk, ul, tras) => [r || null, o || null, c || null, rk || null, ul || null, tras || null];

const necesitaPermiso = cmd === '/partida' ? args.length > 0 : control.includes(cmd);   // /partida sin nada solo consulta
if (necesitaPermiso) {
    if (!autorizados.includes(String(chatId)))
        return S(resp('⛔ No tienes permiso para controlar la consola.\nTu chatId es <code>' + esc(chatId) + '</code>: pide que lo añadan en «⚙ Configuración de Telegram».'));
}

switch (cmd) {
case '/start':
case '/ayuda':
case '/help':
    return S(resp('🎯🐦 <b>Consola Cazador vs. Pájaro</b>\n\n' +
        '<b>Consultar</b>\n/estado – cómo está la consola y la partida\n/partida – configuración actual\n' +
        '/ranking – ranking general (o <code>/ranking cazador</code>, <code>/ranking pajaro</code>)\n/ultimas – últimas 5 partidas\n/placas – las 3 placas (CHIPID, conexión, versión, señal)\n/id – tu chatId\n\n' +
        '<b>Controlar</b> (solo autorizados)\n<code>/partida Iván Miguel 60</code> – cazador, pájaro y segundos; empieza la partida\n' +
        '/iniciar · /parar\n<code>/vibrar cazador triple</code> – corta, doble, larga, triple, suave\n' +
        '<code>/led pajaro rojo</code> – verde, rojo, azul, amarillo, blanco, apagado, auto\n/actualizar – actualizar el firmware (FOTA)'));
case '/placas': {
    const placas = global.get('placas') || {};
    const orden = { consola: 0, cazador: 1, pajaro: 2 };
    const icono = { consola: '🕹', cazador: '🎯', pajaro: '🐦' };
    const lista = Object.values(placas).sort((a, b) => (orden[a.tipo] ?? 9) - (orden[b.tipo] ?? 9));
    if (!lista.length) return S(resp('Aún no ha publicado ninguna placa (topics <code>II16/&lt;CHIPID&gt;/...</code>).'));
    const lineas = lista.map(p => {
        const d = p.datos || {};
        const rssi = d.RSSI ?? (d.Wifi && d.Wifi.RSSI);
        const hace = p.t_datos ? Math.round((Date.now() - p.t_datos) / 60000) : null;
        return (icono[p.tipo] || '•') + ' <b>' + esc(p.tipo || '?') + '</b> <code>' + esc(p.CHIPID) + '</code> ' + (p.online ? '🟢' : '🔴') +
            (p.version || d.version ? ' · v' + esc(p.version || d.version) : '') +
            (rssi !== undefined ? ' · ' + rssi + ' dBm' : '') +
            (d.perdidos !== undefined ? ' · ' + d.perdidos + '/' + d.paquetes + ' perdidos' : '') +
            (hace !== null ? ' · datos hace ' + hace + ' min' : '');
    });
    return S(resp('<b>Placas</b>\n' + lineas.join('\n')));
}
case '/id':
    return S(resp('Tu chatId es <code>' + esc(chatId) + '</code>'));
case '/estado': {
    if (!conex.online || !estado) return S(resp('🔴 La consola está <b>sin conexión</b>.'));
    const fase = { esperando: '⏸ esperando', cuenta_atras: '⏳ cuenta atrás', jugando: '▶️ jugando', fin: '🏁 terminada' }[estado.fase] || estado.fase;
    const m = estado.mandos || {};
    const mando = (x) => x && x.conectado ? (x.virtual ? 'virtual' : '✅') : '❌';
    const ver = (x) => x && x.version ? 'v' + x.version : '?';
    const min = Math.floor((estado.uptime_s || 0) / 60);
    return S(resp('🟢 <b>Consola</b> ' + esc(estado.consola) + ' (v' + esc(estado.version) + ')\n' +
        'Partida: ' + fase + (estado.partida_id ? ' · ' + esc(estado.partida_id) : '') + '\n' +
        '🎯 ' + esc(estado.cazador) + ': <b>' + estado.puntos_cazador + '</b>  ·  🐦 ' + esc(estado.pajaro) + ': <b>' + estado.puntos_pajaro + '</b>\n' +
        'Tiempo: ' + Math.ceil(estado.restante_s || 0) + ' s · vidas ' + estado.vidas + ' · balas ' + estado.balas + '\n' +
        'Mandos: cazador ' + mando(m.cazador) + ' · pájaro ' + mando(m.pajaro) + '\n' +
        'Firmware: consola v' + esc(estado.version) + ' · cazador ' + ver(m.cazador) + ' · pájaro ' + ver(m.pajaro) +
        (estado.fota && estado.fota !== 'inactiva' ? ' · 🔄 actualizando' : '') + '\n' +
        'WiFi ' + estado.rssi + ' dBm · ' + estado.navegadores + ' pantalla(s) · encendida hace ' + min + ' min' +
        (estado.pendientes ? '\n⚠️ ' + estado.pendientes + ' partida(s) sin guardar todavía' : '') +
        (estado.url ? '\nJuego: ' + esc(estado.url) : '')));
}
case '/partida': {
    if (!args.length)
        return S(resp('<b>Configuración actual</b>\n🎯 Cazador: ' + esc(cfg.cazador || '—') + '\n🐦 Pájaro: ' + esc(cfg.pajaro || '—') + '\n' +
            'Duración ' + (cfg.duracion_s || 60) + ' s · vidas ' + (cfg.vidas_pajaro || 3) + ' · balas ' + (cfg.balas_cargador || 5) +
            ' · escenario ' + esc(cfg.escenario || 'cielo') + '\n\nPara jugar: <code>/partida Cazador Pájaro [segundos]</code>'));
    if (!conex.online) return S(resp('🔴 La consola está sin conexión.'));
    if (jugando) return S(resp('⚠️ Ya hay una partida en marcha. Usa /parar primero.'));
    if (args.length < 2) return S(resp('Uso: <code>/partida Cazador Pájaro [segundos]</code>'));
    const dur = args[2] ? parseInt(args[2], 10) : (cfg.duracion_s || 60);
    if (!(dur >= 15 && dur <= 300)) return S(resp('La duración tiene que estar entre 15 y 300 s.'));
    const nueva = Object.assign({}, cfg, { cazador: args[0].slice(0, 23), pajaro: args[1].slice(0, 23), duracion_s: dur });
    return S(resp('▶️ Partida: 🎯 <b>' + esc(nueva.cazador) + '</b> contra 🐦 <b>' + esc(nueva.pajaro) + '</b>, ' + dur + ' s. ¡Empieza en 3 s!'),
             null, { payload: nueva, origen: 'telegram' }, null, null, orden('iniciar'));
}
case '/iniciar':
    if (!conex.online) return S(resp('🔴 La consola está sin conexión.'));
    if (jugando) return S(resp('⚠️ Ya hay una partida en marcha.'));
    return S(resp('▶️ Iniciando la partida: 🎯 ' + esc(cfg.cazador || 'Cazador') + ' contra 🐦 ' + esc(cfg.pajaro || 'Pájaro') + '.'), orden('iniciar'));
case '/parar':
    if (!jugando) return S(resp('No hay ninguna partida en marcha.'));
    return S(resp('⏹ Parando la partida (no contará para el ranking).'), orden('parar'));
case '/vibrar':
case '/led': {
    const quien = (args[0] || '').toLowerCase().replace('á', 'a');
    if (!['cazador', 'pajaro'].includes(quien)) return S(resp('Uso: <code>' + cmd + ' cazador|pajaro ' + (cmd === '/vibrar' ? '[corta|doble|larga|triple|suave]' : 'verde|rojo|azul|amarillo|blanco|apagado|auto') + '</code>'));
    const valor = (args[1] || (cmd === '/vibrar' ? 'corta' : 'auto')).toLowerCase();
    const validos = cmd === '/vibrar' ? ['corta', 'doble', 'larga', 'triple', 'suave'] : ['verde', 'rojo', 'azul', 'amarillo', 'blanco', 'apagado', 'auto'];
    if (!validos.includes(valor)) return S(resp('Valores: ' + validos.join(', ')));
    if (!conex.online) return S(resp('🔴 La consola está sin conexión.'));
    const o = cmd.slice(1);
    pendiente(o);
    return S(null, orden(o, cmd === '/vibrar' ? { mando: quien, patron: valor } : { mando: quien, color: valor }));
}
case '/actualizar':
    if (!conex.online) return S(resp('🔴 La consola está sin conexión.'));
    if (jugando) return S(resp('⚠️ No se actualiza durante una partida. Espera a que termine.'));
    pendiente('actualizar');
    flow.set('tg_fota_chat', { chatId, t: Date.now() });       // recibe los pasos de la FOTA
    return S(resp('🔄 Pidiendo la actualización a la consola...'), orden('actualizar'));
case '/ranking': {
    const papel = (args[0] || '').toLowerCase().replace('á', 'a');
    msg.chatId = chatId;
    msg.papel = ['cazador', 'pajaro'].includes(papel) ? papel : 'general';
    const valida = { $match: { valida: { $ne: false } } };
    if (msg.papel === 'general')
        msg.payload = [[ valida,
            { $project: { ganador: 1, j: [ { nombre: '$cazador.nombre', papel: 'cazador', puntos: '$cazador.puntos' },
                                           { nombre: '$pajaro.nombre', papel: 'pajaro', puntos: '$pajaro.puntos' } ] } },
            { $unwind: '$j' },
            { $group: { _id: '$j.nombre', partidas: { $sum: 1 }, victorias: { $sum: { $cond: [{ $eq: ['$ganador', '$j.papel'] }, 1, 0] } },
                        puntos: { $sum: '$j.puntos' } } },
            { $sort: { victorias: -1, puntos: -1 } }, { $limit: 5 } ]];
    else
        msg.payload = [[ valida,
            { $group: { _id: '$' + msg.papel + '.nombre', mejor: { $max: '$' + msg.papel + '.puntos' }, partidas: { $sum: 1 },
                        victorias: { $sum: { $cond: [{ $eq: ['$ganador', msg.papel] }, 1, 0] } } } },
            { $sort: { mejor: -1 } }, { $limit: 5 } ]];
    return S(null, null, null, msg);
}
case '/ultimas':
    msg.chatId = chatId;
    msg.payload = [ {}, { sort: { fecha: -1 }, limit: 5, projection: { _id: 0, fecha: 1, ganador: 1, motivo: 1, valida: 1,
                    'cazador.nombre': 1, 'cazador.puntos': 1, 'pajaro.nombre': 1, 'pajaro.puntos': 1 } } ];
    return S(null, null, null, null, msg);
default:
    return S(resp('No conozco ' + esc(cmd) + '. Escribe /ayuda.'));
}'''
FMT_RANK = r'''// Ranking -> texto
const esc = (s) => String(s ?? '').replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
const filas = msg.payload || [];
const med = (i) => ['🥇', '🥈', '🥉'][i] || (i + 1) + '.';
const titulo = { general: '🏆 <b>Ranking general</b> (victorias)', cazador: '🎯 <b>Mejores cazadores</b>', pajaro: '🐦 <b>Mejores pájaros</b>' }[msg.papel];
const lineas = filas.map((f, i) => msg.papel === 'general'
    ? med(i) + ' ' + esc(f._id) + ' — ' + f.victorias + '/' + f.partidas + ' victorias, ' + f.puntos + ' pts'
    : med(i) + ' ' + esc(f._id) + ' — <b>' + f.mejor + '</b> pts (' + f.victorias + '/' + f.partidas + ' ganadas)');
return { payload: { chatId: msg.chatId, type: 'message', options: { parse_mode: 'HTML' },
    content: titulo + '\n' + (lineas.length ? lineas.join('\n') : 'Aún no hay partidas.') } };'''
FMT_ULT = r'''// Últimas partidas -> texto
const esc = (s) => String(s ?? '').replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
const f = (d) => new Date(d).toLocaleString('es-ES', { timeZone: 'Europe/Madrid', day: '2-digit', month: '2-digit', hour: '2-digit', minute: '2-digit' });
const lineas = (msg.payload || []).map(p => f(p.fecha) + ' · 🎯 ' + esc(p.cazador.nombre) + ' ' + p.cazador.puntos + ' – ' + p.pajaro.puntos + ' ' + esc(p.pajaro.nombre) + ' 🐦 ' +
    (p.valida === false ? '(parada)' : p.ganador === 'cazador' ? '→ 🎯' : '→ 🐦'));
return { payload: { chatId: msg.chatId, type: 'message', options: { parse_mode: 'HTML' },
    content: '🕑 <b>Últimas partidas</b>\n' + (lineas.length ? lineas.join('\n') : 'Aún no hay partidas.') } };'''

MDB_RANK = mongo('aggregate ranking', 'partidas', 'aggregate', 720, 300, [[FN_FMT_RANK]])
MDB_ULT = mongo('find últimas 5', 'partidas', 'find', 720, 340, [[FN_FMT_ULT]])
LO_CFG, LO_ORD, RETARDO = nid(), nid(), nid()
funcion('Comandos del bot', COMANDOS, 450, 260, [[LI_ENVIAR], [LO_ORD], [LO_CFG], [MDB_RANK], [MDB_ULT], [RETARDO]], id=FN_CMD)
nodo('delay', 700, 180, [[LO_ORD]], id=RETARDO, name='0,5 s (después de la config)', pauseType='delay', timeout='500', timeoutUnits='milliseconds',
     rate='1', nbRateUnits='1', rateUnits='second', randomFirst='1', randomLast='5', randomUnits='seconds', drop=False,
     allowrate=False, outputs=1)
link_out('orden a la consola', 700, 220, LI_ORD_TG, id=LO_ORD)
link_out('config a la consola', 700, 260, LI_CFG_TG, id=LO_CFG)
funcion('texto del ranking', FMT_RANK, 940, 300, [[LI_ENVIAR]], id=FN_FMT_RANK)
funcion('texto de las partidas', FMT_ULT, 940, 340, [[LI_ENVIAR]], id=FN_FMT_ULT)

NO_AUT = r'''// El nodo de configuración del bot tiene una lista de usuarios/chats y este no está
return { payload: { chatId: msg.originalMessage ? msg.originalMessage.chat.id : msg.payload.chatId, type: 'message',
    content: 'Este bot es privado del grupo II16.' } };'''
FN_NOAUT = funcion('no autorizado', NO_AUT, 450, 320, [[LI_ENVIAR]])
nodo('telegram receiver', 170, 260, [[FN_CMD], [FN_NOAUT]], name='Mensajes al bot', bot=BOT, saveDataDir='', filterCommands=False)

# Pruebas sin Telegram: simulan un mensaje del chat 1 (añadidlo a tg_autorizados para probar el control)
comentario('Probar sin Telegram (sin token): pulsad un inject y mirad la pestaña de depuración', 340, 400)
for i, c in enumerate(['/ayuda', '/estado', '/partida', '/ranking', '/ranking cazador', '/ultimas', '/vibrar cazador triple', '/partida Iván Miguel 30', '/placas', '/actualizar']):
    nodo('inject', 170, 440 + i * 40, [[FN_CMD]], name=c, props=[{'p': 'payload'}], repeat='', crontab='', once=False, onceDelay='0.1',
         topic='', payload=json.dumps({'chatId': 1, 'type': 'message', 'content': c}, ensure_ascii=False), payloadType='json')

# ---------------- Respuesta de la consola a las órdenes (vibrar, led, actualizar) ----------------
RESP_ORDEN = r'''// La consola confirma cada orden con un evento "orden" (ok = llegó al mando / se pudo hacer)
const e = msg.payload || {};
if (e.tipo !== 'orden' || e.origen !== 'telegram') return null;
const pend = flow.get('tg_pendientes') || {};
const p = pend[e.orden];
if (!p || Date.now() - p.t > 10000) return null;
delete pend[e.orden];
flow.set('tg_pendientes', pend);
let t;
if (e.orden === 'actualizar') t = e.ok ? '🔄 Actualización en marcha: os voy contando.' : '⚠️ No se puede actualizar: ' + (e.valor || 'error') + '.';
else if (e.ok) t = e.orden === 'vibrar' ? '📳 Vibración «' + e.valor + '» enviada al ' + e.mando + '.' : '💡 LED del ' + e.mando + ' en «' + e.valor + '».';
else t = '❌ El mando ' + e.mando + ' no está conectado (o no respondió).';
return { payload: { chatId: p.chatId, type: 'message', content: t } };'''
funcion('respuesta a la orden', RESP_ORDEN, 450, 800, [[LI_ENVIAR]], id=FN_RESP_ORDEN)

# ---------------- Canal: avisos ----------------
comentario('Canal de difusión: resultados, récords, consola y mandos desconectados', 330, 880)
PREP_REC = r'''// Partida nueva: buscar los récords anteriores (sin contar esta) para saber si ha batido alguno
msg.partida = msg.payload;
msg.payload = [[ { $match: { valida: { $ne: false }, partida_id: { $ne: msg.partida.partida_id } } },
                 { $group: { _id: null, caz: { $max: '$cazador.puntos' }, paj: { $max: '$pajaro.puntos' } } } ]];
return msg;'''
CANAL_PART = r'''// Resultado (y récords) al canal
const canal = flow.get('tg_canal');
if (!canal) return null;
const esc = (s) => String(s ?? '').replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
const p = msg.partida, r = (msg.payload && msg.payload[0]) || {};
const c = p.cazador, j = p.pajaro;
let t;
if (p.valida === false) t = '⏹ Partida parada: 🎯 ' + esc(c.nombre) + ' ' + c.puntos + ' – ' + j.puntos + ' ' + esc(j.nombre) + ' 🐦 (no cuenta)';
else {
    t = (p.ganador === 'cazador' ? '🎯 <b>¡' + esc(c.nombre) + ' caza al pájaro!</b>' : '🐦 <b>¡' + esc(j.nombre) + ' sobrevive!</b>') + '\n' +
        '🎯 ' + esc(c.nombre) + ': <b>' + c.puntos + '</b> pts (' + c.impactos + (c.disparos !== undefined ? '/' + c.disparos : '') + ' impactos)\n' +
        '🐦 ' + esc(j.nombre) + ': <b>' + j.puntos + '</b> pts (' + j.vidas_restantes + (j.vidas_restantes === 1 ? ' vida, ' : ' vidas, ') + Math.round(j.segundos_vivo) + ' s)';
    if (r.caz === undefined || c.puntos > r.caz) t += '\n🏆 <b>¡Nuevo récord de cazador!</b> ' + c.puntos + ' pts';
    if (r.paj === undefined || j.puntos > r.paj) t += '\n🏆 <b>¡Nuevo récord de pájaro!</b> ' + j.puntos + ' pts';
}
return { payload: { chatId: canal, type: 'message', content: t, options: { parse_mode: 'HTML', disable_notification: p.valida === false } } };'''
CANAL_CON = r'''// Consola conectada / desconectada (solo cuando cambia)
const canal = flow.get('tg_canal');
if (!canal) return null;
const c = msg.payload || {};
return { payload: { chatId: canal, type: 'message', content: c.online ? '🟢 La consola ' + (c.consola || '') + ' está en línea (v' + (c.version || '?') + ').'
                                                              : '🔴 La consola ' + (c.consola || '') + ' se ha desconectado.' } };'''
CANAL_EV = r'''// Mando desconectado en mitad de una partida
const canal = flow.get('tg_canal');
const e = msg.payload || {};
if (!canal || e.tipo !== 'mando_desconectado') return null;
const est = global.get('consola_estado');
if (!est || (est.fase !== 'jugando' && est.fase !== 'cuenta_atras')) return null;
return { payload: { chatId: canal, type: 'message', content: '⚠️ El mando del ' + (e.mando === 'pajaro' ? 'pájaro' : 'cazador') + ' se ha desconectado durante la partida.' } };'''
FN_PART2 = funcion('resultado al canal', CANAL_PART, 940, 920, [[LI_ENVIAR]])
MDB_REC = mongo('récords anteriores', 'partidas', 'aggregate', 700, 920, [[FN_PART2]])
FN_PREP = funcion('buscar récords', PREP_REC, 450, 920, [[MDB_REC]])
link_in(LI_TG_PARTIDA, 'Telegram: partida nueva', 175, 920, [[FN_PREP]])
funcion('consola al canal', CANAL_CON, 450, 960, [[LI_ENVIAR]], id=FN_CANAL_CON)
link_in(LI_TG_CONEX, 'Telegram: conexión', 175, 960, [[FN_CANAL_CON]])
funcion('mando desconectado al canal', CANAL_EV, 450, 1000, [[LI_ENVIAR]], id=FN_CANAL_EV)
FOTA_JS = r'''// Pasos de la FOTA (evento "fota" de la consola) -> chat que la pidió y canal
const e = msg.payload || {};
if (e.tipo !== 'fota') return null;
const nombre = { consola: 'la consola', cazador: 'el mando del cazador', pajaro: 'el mando del pájaro' }[e.equipo] || '';
const Nombre = nombre ? nombre[0].toUpperCase() + nombre.slice(1) : '';
let t = null, alCanal = false;
switch (e.paso) {
case 'comprobando':        t = '🔎 Buscando versiones nuevas' + (e.origen && e.origen !== 'telegram' ? ' (' + e.origen + ')' : '') + '...'; break;
case 'al_dia':             t = '✔️ ' + Nombre + ' ya tiene la última versión (v' + e.version + ').'; break;
case 'no_conectado':       t = '➖ ' + Nombre + ' no está conectado: no se actualiza.'; break;
case 'mando_actualizando': t = '⬇️ Actualizando ' + nombre + ': v' + e.version + ' → v' + e.nueva + '...'; break;
case 'mando_ok':           t = '✅ ' + Nombre + ' actualizado a la v' + e.version + '.'; alCanal = true; break;
case 'descargando':        t = '⬇️ Actualizando ' + nombre + ': v' + e.version + ' → v' + e.nueva + '. Se reinicia; vuelve en unos segundos.'; break;
case 'actualizada':        t = '✅ ' + Nombre + ' actualizada: v' + e.version + ' → v' + e.nueva + '.'; alCanal = true; break;
case 'error':              t = '❌ ' + (Nombre ? Nombre + ': ' : 'FOTA: ') + (e.detalle || 'error') + '.'; alCanal = !!nombre; break;
case 'fin':                t = '🏁 Actualización terminada: ' + (e.detalle || '') + '.'; break;
}
if (!t) return null;
const out = [];
const c = flow.get('tg_fota_chat');
// la consola se reinicia en mitad: se deja 10 min para el aviso de "actualizada"
if (c && Date.now() - c.t < 600000) out.push({ payload: { chatId: c.chatId, type: 'message', content: t } });
const canal = flow.get('tg_canal');
if (alCanal && canal) out.push({ payload: { chatId: canal, type: 'message', content: t, options: { disable_notification: true } } });
return [out];'''
funcion('pasos de la FOTA', FOTA_JS, 450, 840, [[LI_ENVIAR]], id=FN_FOTA)
link_in(LI_TG_EV, 'Telegram: eventos', 175, 800, [[FN_RESP_ORDEN, FN_CANAL_EV, FN_FOTA]])

# ---------------- Envío ----------------
DBG_TG = nodo('debug', 1420, 600, [], name='Lo que se envía a Telegram', active=True, tosidebar=True, console=False, tostatus=False,
              complete='payload', targetType='msg', statusVal='', statusType='auto')
SENDER = nodo('telegram sender', 1420, 560, [[]], name='Enviar a Telegram', bot=BOT, haserroroutput=False, outputs=1)
link_in(LI_ENVIAR, 'a Telegram', 1265, 580, [[SENDER, DBG_TG]])

TAB = TAB_PRINCIPAL

tab_tg = {'id': TAB_TG, 'type': 'tab', 'label': 'Consola II16 - Telegram', 'disabled': False, 'env': [],
          'info': 'Bot y canal de Telegram (etapa 8, Plan/etapa08-telegram/GUIA.md). Necesita node-red-contrib-telegrambot.\n'
                  'El token va en el nodo de configuración "Bot de la consola"; el canal y los autorizados, en «⚙ Configuración de Telegram».'}
configs_tg = [{'id': BOT, 'type': 'telegram bot', 'botname': 'Bot de la consola II16', 'usernames': '', 'chatids': '', 'baseapiurl': '',
               'testenvironment': False, 'updatemode': 'polling', 'addressfamily': '', 'pollinterval': '300', 'usesocks': False,
               'sockshost': '', 'socksprotocol': 'socks5', 'socksport': '6667', 'socksusername': 'anonymous', 'sockspassword': '',
               'bothost': '', 'botpath': '', 'localbotport': '8443', 'publicbotport': '8443', 'privatekey': '', 'certificate': '',
               'useselfsignedcertificate': False, 'sslterminated': False, 'verboselogging': False}]
