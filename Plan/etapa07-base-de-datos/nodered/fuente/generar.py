# Genera flujo_consola.json (Node-RED) a partir de las plantillas .vue
import json, sys, os
AQUI = os.path.dirname(os.path.abspath(__file__))
SALIDA = sys.argv[1] if len(sys.argv) > 1 else os.path.join(AQUI, 'flujo_consola.json')
P = 'II16'   # prefijo de los topics

nodes = []
cont = [0]
def nid(_=''):
    cont[0] += 1
    return 'c0501e' + format(cont[0], '010x')

TAB = nid(); BRK = nid(); CLI = nid(); BASE = nid(); THEME = nid()
PG_PARTIDA = nid(); PG_RANK = nid(); GR_PARTIDA = nid(); GR_RANK = nid()
TPL_PARTIDA = nid(); TPL_RANK = nid()
LI_RANK = nid(); LI_LOG = nid(); LI_JUG = nid(); LI_TODO = nid()
TAB_TG = nid(); LI_TG_PARTIDA = nid(); LI_TG_CONEX = nid(); LI_TG_EV = nid(); LI_CFG_TG = nid(); LI_ORD_TG = nid()

def add(n):
    n.setdefault('z', TAB)
    nodes.append(n)
    return n['id']

def nodo(tipo, x, y, wires, id=None, **kw):
    n = {'id': id or nid(), 'type': tipo, 'x': x, 'y': y}
    n.update(kw)
    n['wires'] = wires
    return add(n)

def comentario(texto, x, y, info=''):
    return nodo('comment', x, y, [], name=texto, info=info)

def funcion(nombre, codigo, x, y, wires, id=None):
    return nodo('function', x, y, wires, id=id, name=nombre, func=codigo, outputs=len(wires), timeout=0, noerr=0,
                initialize='', finalize='', libs=[])

def mqtt_in(topic, x, y, wires):
    return nodo('mqtt in', x, y, wires, name=topic, topic=topic, qos='1', datatype='json', broker=BRK,
                nl=False, rap=True, rh=0, inputs=0)

def mqtt_out(topic, x, y, retener=False, nombre=None):
    return nodo('mqtt out', x, y, [], name=nombre or topic, topic=topic, qos='1', retain='true' if retener else 'false',
                respTopic='', contentType='', userProps='', correl='', expiry='', broker=BRK)

def mongo(nombre, coleccion, operacion, x, y, wires, id=None):
    return nodo('mongodb4', x, y, wires, id=id, clientNode=CLI, mode='collection', collection=coleccion, operation=operacion,
                output='toArray', maxTimeMS='0', handleDocId=False, name=nombre)

def link_out(nombre, x, y, destino, id=None):
    return add({'id': id or nid(), 'type': 'link out', 'name': nombre, 'mode': 'link', 'links': [destino], 'x': x, 'y': y, 'wires': []})

def link_in(id, nombre, x, y, wires):
    return add({'id': id, 'type': 'link in', 'name': nombre, 'links': [], 'x': x, 'y': y, 'wires': wires})

def leer(f):
    with open(os.path.join(AQUI, f), encoding='utf-8') as h:
        return h.read()

# =====================================================================================
# 1) PARTIDAS: la consola manda el resultado al terminar -> MongoDB -> ack
# =====================================================================================
comentario('1) La consola (ESP32) manda cada partida al terminar -> MongoDB -> ack', 330, 40,
           'La consola guarda la partida en su flash y la reenvía cada 5 s hasta recibir el ack con su partida_id.\n'
           'Se guarda con updateOne + upsert ($setOnInsert) por partida_id: si llega repetida, ni se duplica ni se modifica.')

VALIDAR = r'''// Comprueba la partida que manda la consola y le pone fechas de verdad
const p = msg.payload;
if (!p || typeof p !== 'object' || !p.partida_id || !p.cazador || !p.pajaro || !p.ganador) {
    node.warn(['Partida no válida, se ignora', p]);
    return null;
}
p.fecha = p.inicio ? new Date(p.inicio) : new Date();   // inicio (NTP de la consola) o ahora
if (isNaN(p.fecha)) p.fecha = new Date();
p.guardado = new Date();
if (p.valida === undefined) p.valida = p.motivo !== 'parada';
msg.partida = p;
// $setOnInsert: si la consola la reenvía (ack perdido), la primera copia se queda tal cual
msg.payload = [ { partida_id: p.partida_id }, { $setOnInsert: p }, { upsert: true } ];
node.status({ fill: 'blue', shape: 'dot', text: p.partida_id });
return msg;'''

TRAS_GUARDAR = r'''// Ya está en MongoDB: ack a la consola, aviso al dashboard, alta de jugadores, log y ranking
const p = msg.partida;
const nueva = !!(msg.payload && msg.payload.upsertedCount);
flow.set('ultimo', p);
node.status({ fill: 'green', shape: 'dot', text: p.partida_id + (nueva ? ' guardada' : ' (repetida, no se duplica)') });
return [
    { payload: { partida_id: p.partida_id, guardado: true } },
    { topic: 'ultimo', payload: p },
    { payload: [p.cazador.nombre, p.pajaro.nombre] },
    { payload: { tipo: 'partida_guardada', origen: 'node-red', partida_id: p.partida_id,
                 datos: { cazador: p.cazador.nombre, pajaro: p.pajaro.nombre, ganador: p.ganador,
                          puntos_cazador: p.cazador.puntos, puntos_pajaro: p.pajaro.puntos, repetida: !nueva } } },
    { topic: 'actualizar' },
    nueva ? { payload: p } : null        // solo las nuevas van al canal de Telegram
];'''

FN_TRAS = nid()
MDB_PART = mongo('updateOne partidas (upsert)', 'partidas', 'updateOne', 700, 100, [[FN_TRAS]])
FN_VAL = funcion('Validar y fechar partida', VALIDAR, 440, 100, [[MDB_PART]])
mqtt_in(f'{P}/juego/resultado', 180, 100, [[FN_VAL]])
OUT_ACK = mqtt_out(f'{P}/juego/ack', 1220, 60)
LO = [nid() for _ in range(5)]
funcion('ack + avisos', TRAS_GUARDAR, 960, 100, [[OUT_ACK], [LO[0]], [LO[1]], [LO[2]], [LO[3]], [LO[4]]], id=FN_TRAS)
link_out('al dashboard Partida', 1185, 100, LI_TODO, id=LO[0])
link_out('alta de jugadores', 1185, 140, LI_JUG, id=LO[1])
link_out('al log', 1185, 180, LI_LOG, id=LO[2])
link_out('refrescar ranking', 1185, 220, LI_RANK, id=LO[3])
link_out('Telegram: partida nueva', 1185, 260, LI_TG_PARTIDA, id=LO[4])
DBG_ERR = nodo('debug', 560, 170, [], name='Error de MongoDB (sin ack: la consola reintentará)', active=True, tosidebar=True,
               console=False, tostatus=False, complete='true', targetType='full', statusVal='', statusType='auto')
nodo('catch', 180, 170, [[DBG_ERR]], name='Errores al guardar', scope=[MDB_PART], uncaught=False)

# =====================================================================================
# 2) LOG DE EVENTOS
# =====================================================================================
comentario('2) Log de eventos con fecha y origen (colección log_eventos)', 300, 280,
           'Disparos, impactos, recargas, turbos, inicio/fin, mandos (des)conectados, órdenes, config, cambios de fase, '
           'conexión de la consola y partidas guardadas.')
EVENTO = r'''// Evento de la consola -> documento del log
const e = msg.payload || {};
const { consola, tipo, partida_id, ...datos } = e;
msg.payload = { fecha: new Date(), tipo: tipo || 'desconocido', origen: consola || 'consola', partida_id: partida_id || null, datos };
return msg;'''
LOG_DOC = r'''// Aviso interno -> documento del log (fecha + tipo + origen)
const e = msg.payload || {};
msg.payload = { fecha: new Date(), tipo: e.tipo || 'desconocido', origen: e.origen || 'node-red', partida_id: e.partida_id || null, datos: e.datos || {} };
return msg;'''
MDB_LOG = mongo('insertOne log_eventos', 'log_eventos', 'insertOne', 700, 320, [[]])
FN_EV = funcion('Evento al log', EVENTO, 440, 320, [[MDB_LOG]])
LO_TGEV = nid()
mqtt_in(f'{P}/juego/evento', 180, 320, [[FN_EV, LO_TGEV]])
link_out('Telegram: eventos', 445, 280, LI_TG_EV, id=LO_TGEV)
FN_LOGDOC = funcion('Formato del log', LOG_DOC, 440, 360, [[MDB_LOG]])
link_in(LI_LOG, 'log', 235, 360, [[FN_LOGDOC]])

# =====================================================================================
# 3) ESTADO Y CONEXIÓN DE LA CONSOLA
# =====================================================================================
comentario('3) Estado en directo de la consola (dashboard) y cambios de fase al log', 320, 420)
ESTADO = r'''// Guarda el último estado; al log solo los cambios de fase (no cada segundo)
const e = msg.payload;
if (!e || typeof e !== 'object') return null;
const antes = flow.get('estado');
flow.set('estado', e);
flow.set('conexion', { online: true, consola: e.consola, ip: e.ip });
global.set('consola_estado', e);              // para la pestaña de Telegram
if (!global.get('consola_conexion')) global.set('consola_conexion', { online: true, consola: e.consola, ip: e.ip });   // lo normal: lo dice el topic conexion
let log = null;
if (!antes || antes.fase !== e.fase)
    log = { payload: { tipo: 'fase', origen: e.consola, partida_id: e.partida_id || null, datos: { fase: e.fase, cazador: e.cazador, pajaro: e.pajaro } } };
node.status({ fill: e.fase === 'jugando' ? 'green' : 'blue', shape: 'dot', text: e.fase + ' ' + (e.restante_s ?? '') });
return [{ topic: 'estado', payload: e }, log];'''
CONEXION = r'''// Consola en línea / fuera de línea (LWT del broker)
const c = msg.payload || {};
const antes = global.get('consola_conexion');
flow.set('conexion', c);
global.set('consola_conexion', c);
node.status({ fill: c.online ? 'green' : 'red', shape: 'dot', text: c.online ? 'en línea ' + (c.ip || '') : 'sin conexión' });
return [{ topic: 'conexion', payload: c },
        { payload: { tipo: c.online ? 'consola_conectada' : 'consola_desconectada', origen: c.consola || 'consola', datos: c } },
        (!antes || !!antes.online !== !!c.online) ? { payload: c } : null];   // al canal solo si cambia'''
LO_EST, LO_L2, LO_L3, LO_TGC = nid(), nid(), nid(), nid()
FN_EST = funcion('Estado', ESTADO, 440, 460, [[LO_EST], [LO_L2]])
mqtt_in(f'{P}/juego/estado', 180, 460, [[FN_EST]])
FN_CON = funcion('Conexión', CONEXION, 440, 510, [[LO_EST], [LO_L3], [LO_TGC]])
link_out('Telegram: conexión', 645, 570, LI_TG_CONEX, id=LO_TGC)
mqtt_in(f'{P}/juego/conexion', 180, 510, [[FN_CON]])

# ---------------- Topics obligatorios de cada placa: II16/<CHIPID>/conexion y /datos ----------------
comentario('Placas (topics obligatorios II16/<CHIPID>/...): la consola publica también en nombre de los mandos', 380, 1020)
PLACAS_CON = r'''// II16/<CHIPID>/conexion de cada placa (consola: LWT del broker; mandos: los publica la consola)
const c = msg.payload || {};
const chip = msg.topic.split('/')[1];
if (chip === 'juego' || chip === 'all' || typeof c !== 'object') return null;
const placas = global.get('placas') || {};
placas[chip] = Object.assign(placas[chip] || {}, { CHIPID: chip, tipo: c.tipo, online: !!c.online, via: c.via, version: c.version, t_conexion: Date.now() });
global.set('placas', placas);
node.status({ fill: c.online ? 'green' : 'red', shape: 'dot', text: chip + ' ' + (c.tipo || '') + (c.online ? ' online' : ' OFFLINE') });
if (c.tipo !== 'consola' || c.online) return null;
// La consola se ha caído (LWT): II16/juego/conexion también a false, y sus mandos (que publicaba ella) a false
const out = [{ topic: 'II16/juego/conexion', payload: { online: false, consola: chip } }];
for (const id in placas)
    if (placas[id].via === chip && placas[id].online) {
        placas[id].online = false;
        out.push({ topic: 'II16/' + id + '/conexion', payload: { CHIPID: id, online: false, tipo: placas[id].tipo, via: chip } });
    }
return [out];'''
PLACAS_DAT = r'''// II16/<CHIPID>/datos de cada placa: se guardan para Telegram (/placas)
const d = msg.payload || {};
const chip = msg.topic.split('/')[1];
if (chip === 'juego' || chip === 'all' || typeof d !== 'object') return null;
const placas = global.get('placas') || {};
placas[chip] = Object.assign(placas[chip] || {}, { CHIPID: chip, tipo: d.tipo || (placas[chip] || {}).tipo, datos: d, t_datos: Date.now() });
global.set('placas', placas);
node.status({ fill: 'blue', shape: 'ring', text: chip + ' datos' });
return null;'''
OUT_PLACAS = mqtt_out('', 700, 1060, retener=True, nombre='conexion (retenido)')
FN_PCON = funcion('Conexión de las placas', PLACAS_CON, 440, 1060, [[OUT_PLACAS]])
FN_PDAT = funcion('Datos de las placas', PLACAS_DAT, 440, 1100, [[]])
mqtt_in(f'{P}/+/conexion', 180, 1060, [[FN_PCON]])
mqtt_in(f'{P}/+/datos', 180, 1100, [[FN_PDAT]])
link_out('al dashboard Partida', 645, 460, LI_TODO, id=LO_EST)
link_out('al log', 645, 490, LI_LOG, id=LO_L2)
link_out('al log', 645, 530, LI_LOG, id=LO_L3)

# =====================================================================================
# 4) DASHBOARD "PARTIDA"
# =====================================================================================
comentario('4) Dashboard "Partida": jugadores, opciones de juego, iniciar/parar (-> consola por MQTT)', 360, 600,
           'La plantilla manda: config (se guarda en MongoDB y se publica retenida en II16/juego/config), '
           'orden (iniciar/parar/reiniciar), nuevo_jugador y cargar (al abrir la página).')
RUTA = r'''// Lo que pide la página "Partida"
switch (msg.topic) {
    case 'config': return [msg, null, null, null];
    case 'orden': return [null, { payload: { orden: msg.payload, origen: 'dashboard' } }, null, null];
    case 'nuevo_jugador': return [null, null, { payload: [msg.payload] }, null];
    case 'cargar': return [null, null, null, msg];
}
return null;'''
CONFIG = r'''// Config elegida en el dashboard: se guarda (flow + MongoDB) y va a la consola (retenida)
const c = msg.payload;
flow.set('config', c);
global.set('consola_config', c);
return [
    { payload: c },
    { payload: [ { _id: 'actual' }, { $set: { ...c, actualizada: new Date() } }, { upsert: true } ] },
    { payload: [c.cazador, c.pajaro] },
    { payload: { tipo: 'config_enviada', origen: msg.origen || 'dashboard', datos: c } },
    { topic: 'config', payload: c }      // todos los dashboards abiertos ven la config nueva
];'''
CARGAR = r'''// Al abrir la página: pedir los jugadores a MongoDB
msg.payload = [ {}, { sort: { nombre: 1 }, projection: { _id: 0, nombre: 1 } } ];
return msg;'''
TODO = r'''// Junta todo lo que necesita la página en un solo mensaje
const jugadores = (msg.payload || []).map(j => j.nombre);
return { topic: 'todo', payload: {
    jugadores,
    config: flow.get('config') || null,
    estado: flow.get('estado') || null,
    conexion: flow.get('conexion') || { online: false },
    ultimo: flow.get('ultimo') || null } };'''
ALTA = r'''// Da de alta (si no existen) los nombres de msg.payload (array)
const nombres = [...new Set((msg.payload || []).map(n => String(n || '').trim()).filter(Boolean))];
if (!nombres.length) return null;
return [nombres.map(n => ({ payload: [ { nombre: n }, { $setOnInsert: { nombre: n, alta: new Date() } }, { upsert: true } ] }))];'''
RECARGAR = r'''// Tras dar de alta, volver a mandar la lista a la página (cuando acaba el último)
return { topic: 'cargar' };'''

OUT_CFG = mqtt_out(f'{P}/juego/config', 1080, 640, retener=True, nombre=f'{P}/juego/config (retenido)')
OUT_ORD = mqtt_out(f'{P}/juego/orden', 1080, 690)
MDB_CFG = mongo('guardar config actual', 'configuracion', 'updateOne', 1080, 730, [[]])
FN_ALTA, FN_CARGAR, MDB_JUGF, FN_TODO, LO_L4, MDB_ALTA, FN_RECARGA, TRIG = (nid() for _ in range(8))
FN_CFG = funcion('Guardar y enviar config', CONFIG, 820, 680, [[OUT_CFG], [MDB_CFG], [FN_ALTA], [LO_L4], [TPL_PARTIDA]])
link_in(LI_CFG_TG, 'config desde Telegram', 645, 640, [[FN_CFG]])
link_in(LI_ORD_TG, 'orden desde Telegram', 925, 730, [[OUT_ORD]])
link_out('al log', 1015, 770, LI_LOG, id=LO_L4)
FN_RUTA = funcion('Según lo que pida', RUTA, 600, 680, [[FN_CFG], [OUT_ORD], [FN_ALTA], [FN_CARGAR]])
add({'id': TPL_PARTIDA, 'type': 'ui-template', 'group': GR_PARTIDA, 'page': '', 'ui': '', 'name': 'Configurar y controlar la partida',
     'order': 1, 'width': '0', 'height': '0', 'head': '', 'format': leer('tpl_partida.vue'), 'storeOutMessages': True,
     'passthru': False, 'resendOnRefresh': True, 'templateScope': 'local', 'className': '', 'x': 360, 'y': 680, 'wires': [[FN_RUTA]]})
link_in(LI_TODO, 'dashboard Partida', 115, 680, [[TPL_PARTIDA]])

funcion('Alta de jugadores', ALTA, 360, 820, [[MDB_ALTA]], id=FN_ALTA)
mongo('upsert jugadores', 'jugadores', 'updateOne', 580, 820, [[TRIG]], id=MDB_ALTA)
nodo('trigger', 780, 820, [[FN_RECARGA]], id=TRIG, name='espera 300 ms', op1='', op2='', op1type='nul', op2type='payl',
     duration='300', extend=True, overrideDelay=False, units='ms', reset='', bytopic='all', topic='topic', outputs=1)
funcion('volver a cargar', RECARGAR, 960, 820, [[FN_CARGAR]], id=FN_RECARGA)
link_in(LI_JUG, 'alta de jugadores', 115, 820, [[FN_ALTA]])
funcion('Pedir jugadores', CARGAR, 360, 880, [[MDB_JUGF]], id=FN_CARGAR)
mongo('find jugadores', 'jugadores', 'find', 580, 880, [[FN_TODO]], id=MDB_JUGF)
funcion('Todo para la página', TODO, 800, 880, [[TPL_PARTIDA]], id=FN_TODO)

comentario('Al arrancar Node-RED: recupera de MongoDB la última config y la última partida', 340, 950)
INI_CFG = r'''msg.payload = [ { _id: 'actual' }, { projection: { _id: 0, actualizada: 0 } } ];
return msg;'''
SET_CFG = r'''if (msg.payload && msg.payload[0]) { flow.set('config', msg.payload[0]); global.set('consola_config', msg.payload[0]); }
return null;'''
INI_ULT = r'''msg.payload = [ {}, { sort: { fecha: -1 }, limit: 1, projection: { _id: 0 } } ];
return msg;'''
SET_ULT = r'''if (msg.payload && msg.payload[0]) flow.set('ultimo', msg.payload[0]);
return null;'''
FN_SETCFG = funcion('flow.config', SET_CFG, 820, 990, [[]])
MDB_INICFG = mongo('find configuracion', 'configuracion', 'find', 600, 990, [[FN_SETCFG]])
FN_INICFG = funcion('Config guardada', INI_CFG, 380, 990, [[MDB_INICFG]])
FN_SETULT = funcion('flow.ultimo', SET_ULT, 820, 1030, [[]])
MDB_INIULT = mongo('find última partida', 'partidas', 'find', 600, 1030, [[FN_SETULT]])
FN_INIULT = funcion('Última partida', INI_ULT, 380, 1030, [[MDB_INIULT]])
nodo('inject', 150, 1010, [[FN_INICFG, FN_INIULT]], name='al arrancar', props=[], repeat='', crontab='', once=True, onceDelay='2', topic='')

# =====================================================================================
# 5) DASHBOARD "RANKING"
# =====================================================================================
comentario('5) Dashboard "Ranking": consultas a MongoDB (las partidas paradas a mano no cuentan)', 360, 1100)
CONSULTAS = r'''// Lanza las 5 consultas del ranking; el join las junta por msg.topic
const valida = { $match: { valida: { $ne: false } } };
const ultimas = [ {}, { sort: { fecha: -1 }, limit: 30, projection: { _id: 0, partida_id: 1, fecha: 1, escenario: 1, origen: 1,
    duracion_real_s: 1, motivo: 1, ganador: 1, valida: 1, 'cazador.nombre': 1, 'cazador.puntos': 1, 'cazador.impactos': 1,
    'cazador.disparos': 1, 'pajaro.nombre': 1, 'pajaro.puntos': 1, 'pajaro.vidas_restantes': 1 } } ];
const cazadores = [[ valida,
    { $group: { _id: '$cazador.nombre', mejor: { $max: '$cazador.puntos' }, media: { $avg: '$cazador.puntos' }, partidas: { $sum: 1 },
                victorias: { $sum: { $cond: [{ $eq: ['$ganador', 'cazador'] }, 1, 0] } },
                impactos: { $sum: '$cazador.impactos' }, disparos: { $sum: { $ifNull: ['$cazador.disparos', 0] } } } },
    { $sort: { mejor: -1 } }, { $limit: 20 } ]];
const pajaros = [[ valida,
    { $group: { _id: '$pajaro.nombre', mejor: { $max: '$pajaro.puntos' }, media: { $avg: '$pajaro.puntos' }, partidas: { $sum: 1 },
                victorias: { $sum: { $cond: [{ $eq: ['$ganador', 'pajaro'] }, 1, 0] } }, vivo_medio: { $avg: '$pajaro.segundos_vivo' } } },
    { $sort: { mejor: -1 } }, { $limit: 20 } ]];
const jugadores = [[ valida,
    { $project: { fecha: 1, ganador: 1, j: [ { nombre: '$cazador.nombre', papel: 'cazador', puntos: '$cazador.puntos' },
                                             { nombre: '$pajaro.nombre', papel: 'pajaro', puntos: '$pajaro.puntos' } ] } },
    { $unwind: '$j' },
    { $group: { _id: '$j.nombre', partidas: { $sum: 1 }, victorias: { $sum: { $cond: [{ $eq: ['$ganador', '$j.papel'] }, 1, 0] } },
                puntos_total: { $sum: '$j.puntos' }, ultima: { $max: '$fecha' } } },
    { $sort: { victorias: -1, puntos_total: -1 } } ]];
const totales = [[
    { $group: { _id: null, partidas: { $sum: 1 }, validas: { $sum: { $cond: [{ $ne: ['$valida', false] }, 1, 0] } },
                gana_cazador: { $sum: { $cond: [{ $eq: ['$ganador', 'cazador'] }, 1, 0] } },
                gana_pajaro: { $sum: { $cond: [{ $eq: ['$ganador', 'pajaro'] }, 1, 0] } },
                record_caz: { $max: '$cazador.puntos' }, record_paj: { $max: '$pajaro.puntos' },
                duracion_media: { $avg: '$duracion_real_s' } } } ]];
return [ { topic: 'ultimas', payload: ultimas }, { topic: 'cazadores', payload: cazadores }, { topic: 'pajaros', payload: pajaros },
         { topic: 'jugadores', payload: jugadores }, { topic: 'totales', payload: totales } ];'''
RUTA_R = r'''// Lo que pide la página "Ranking"
if (msg.topic === 'actualizar') return [msg, null];
if (msg.topic === 'ficha') return [null, msg];
return null;'''
FICHA = r'''// Partidas de un jugador (como cazador o como pájaro)
const n = msg.payload;
msg.jugador = n;
msg.payload = [ { $or: [ { 'cazador.nombre': n }, { 'pajaro.nombre': n } ] },
                { sort: { fecha: -1 }, limit: 100, projection: { _id: 0, config: 0, mandos: 0 } } ];
return msg;'''
FICHA2 = r'''return { topic: 'ficha', payload: { jugador: msg.jugador, partidas: msg.payload } };'''
FIN_R = r'''return { topic: 'ranking', payload: msg.payload };'''

JOIN, FN_FINR = nid(), nid()
mdbs = [mongo(f'{op} {nom}', 'partidas', op, 860, 1140 + i * 40, [[JOIN]])
        for i, (nom, op) in enumerate([('ultimas', 'find'), ('cazadores', 'aggregate'), ('pajaros', 'aggregate'),
                                       ('jugadores', 'aggregate'), ('totales', 'aggregate')])]
FN_CONS = funcion('5 consultas', CONSULTAS, 620, 1220, [[m] for m in mdbs])
nodo('join', 1050, 1220, [[FN_FINR]], id=JOIN, name='juntar', mode='custom', build='object', property='payload',
     propertyType='msg', key='topic', joiner='\\n', joinerType='str', useparts=False, accumulate=False,
     timeout='5', count='5', reduceRight=False, reduceExp='', reduceInit='', reduceInitType='', reduceFixup='')
funcion('al dashboard', FIN_R, 1200, 1220, [[TPL_RANK]], id=FN_FINR)
FN_FICHA2 = funcion('ficha', FICHA2, 1050, 1360, [[TPL_RANK]])
MDB_FICHA = mongo('find partidas del jugador', 'partidas', 'find', 860, 1360, [[FN_FICHA2]])
FN_FICHA = funcion('Partidas del jugador', FICHA, 620, 1360, [[MDB_FICHA]])
FN_RUTAR = funcion('Según lo que pida', RUTA_R, 400, 1290, [[FN_CONS], [FN_FICHA]])
add({'id': TPL_RANK, 'type': 'ui-template', 'group': GR_RANK, 'page': '', 'ui': '', 'name': 'Ranking y partidas',
     'order': 1, 'width': '0', 'height': '0', 'head': '', 'format': leer('tpl_ranking.vue'), 'storeOutMessages': True,
     'passthru': False, 'resendOnRefresh': True, 'templateScope': 'local', 'className': '', 'x': 1240, 'y': 1290, 'wires': [[FN_RUTAR]]})
link_in(LI_RANK, 'refrescar ranking', 435, 1180, [[FN_CONS]])

exec(open(os.path.join(AQUI, 'telegram.py'), encoding='utf-8').read())

# ---------------- Nodos de configuración ----------------
BP = [{'name': 'Default', 'px': '0', 'cols': '3'}, {'name': 'Tablet', 'px': '576', 'cols': '6'},
      {'name': 'Small Desktop', 'px': '768', 'cols': '9'}, {'name': 'Desktop', 'px': '1024', 'cols': '12'}]
configs = [
    {'id': BRK, 'type': 'mqtt-broker', 'name': 'Broker de la consola (local: Mosquitto del Docker)', 'broker': 'mqtt', 'port': '1883',
     'clientid': '', 'autoConnect': True, 'usetls': False, 'protocolVersion': '4', 'keepalive': '60', 'cleansession': True,
     'autoUnsubscribe': True, 'birthTopic': '', 'birthQos': '0', 'birthPayload': '', 'birthMsg': {}, 'closeTopic': '', 'closeQos': '0',
     'closePayload': '', 'closeMsg': {}, 'willTopic': '', 'willQos': '0', 'willPayload': '', 'willMsg': {}, 'userProps': '', 'sessionExpiry': ''},
    {'id': CLI, 'type': 'mongodb4-client', 'name': 'MongoDB de la consola (local: II16_pruebas)', 'protocol': 'mongodb', 'hostname': 'mongodb',
     'port': '27017', 'dbName': 'II16_pruebas', 'appName': 'consola-II16', 'authSource': '', 'authMechanism': 'DEFAULT', 'tls': False,
     'tlsCAFile': '', 'tlsCertificateKeyFile': '', 'tlsInsecure': False, 'connectTimeoutMS': '30000', 'socketTimeoutMS': '0',
     'minPoolSize': '0', 'maxPoolSize': '100', 'maxIdleTimeMS': '0', 'uri': '', 'advanced': '{}', 'uriTabActive': 'tab-uri-simple'},
    {'id': BASE, 'type': 'ui-base', 'name': 'Consola II16', 'path': '/dashboard', 'appIcon': '', 'includeClientData': True,
     'acceptsClientConfig': ['ui-notification', 'ui-control'], 'showPathInSidebar': False, 'headerContent': 'page',
     'navigationStyle': 'default', 'titleBarStyle': 'default', 'showReconnectNotification': True, 'notificationDisplayTime': 1,
     'showDisconnectNotification': True},
    {'id': THEME, 'type': 'ui-theme', 'name': 'Tema de la consola',
     'colors': {'surface': '#1b2a41', 'primary': '#e8572a', 'bgPage': '#eef1f6', 'groupBg': '#ffffff', 'groupOutline': '#d5dbe5'},
     'sizes': {'density': 'default', 'pagePadding': '12px', 'groupGap': '12px', 'groupBorderRadius': '6px', 'widgetGap': '12px'}},
    {'id': PG_PARTIDA, 'type': 'ui-page', 'name': 'Partida', 'ui': BASE, 'path': '/partida', 'icon': 'gamepad-variant', 'layout': 'grid',
     'theme': THEME, 'breakpoints': BP, 'order': 1, 'className': '', 'visible': 'true', 'disabled': 'false'},
    {'id': PG_RANK, 'type': 'ui-page', 'name': 'Ranking', 'ui': BASE, 'path': '/ranking', 'icon': 'trophy', 'layout': 'grid',
     'theme': THEME, 'breakpoints': BP, 'order': 2, 'className': '', 'visible': 'true', 'disabled': 'false'},
    {'id': GR_PARTIDA, 'type': 'ui-group', 'name': 'Partida', 'page': PG_PARTIDA, 'width': '12', 'height': '1', 'order': 1,
     'showTitle': False, 'className': '', 'visible': 'true', 'disabled': 'false', 'groupType': 'default'},
    {'id': GR_RANK, 'type': 'ui-group', 'name': 'Ranking', 'page': PG_RANK, 'width': '12', 'height': '1', 'order': 1,
     'showTitle': False, 'className': '', 'visible': 'true', 'disabled': 'false', 'groupType': 'default'},
]

tab = {'id': TAB, 'type': 'tab', 'label': 'Consola II16 - BD y dashboards', 'disabled': False,
       'info': 'Node-RED de la consola "Cazador vs. Pájaro" (Plan/etapa07-base-de-datos/GUIA.md).\n'
               'La ESP32 consola tiene el juego; aquí solo se configura (dashboard Partida), se guarda en MongoDB '
               'y se consulta (dashboard Ranking).\nContrato MQTT: Plan/CONTRATO-MQTT.md', 'env': []}
flujo = [tab, tab_tg] + nodes + configs + configs_tg
with open(SALIDA, 'w', encoding='utf-8') as f:
    json.dump(flujo, f, ensure_ascii=False, indent=1)
print('nodos:', len(flujo), '->', SALIDA)
