"""
Consola simulada: hace de ESP32 consola por MQTT, con el MISMO contrato
(Plan/CONTRATO-MQTT.md), para probar Node-RED, MongoDB y los dashboards sin placas.

  - Escucha  II16/juego/config, II16/juego/orden, II16/juego/ack
  - Publica  II16/juego/conexion (retenido + LWT), II16/juego/estado (retenido),
             II16/juego/evento y II16/juego/resultado (reenvía hasta recibir el ack)

Uso (pip install paho-mqtt):
  python simulador_consola.py                      # obedece al dashboard (Iniciar / Parar)
  python simulador_consola.py --auto 5 --rapido 10 # juega 5 partidas solo, 10 veces más rápido
  python simulador_consola.py --broker iot.ac.uma.es --usuario II16 --clave ...   # broker de la universidad

Los puntos se calculan con las reglas de REGLAS.md, igual que juego.cpp de la consola.
"""
import argparse
import json
import math
import random
import threading
import time
from datetime import datetime, timezone

import paho.mqtt.client as mqtt

JUGADORES = ['Iván', 'David', 'Miguel']


def redondear(x):
    """Como lroundf() de la consola: .5 hacia arriba (round() de Python redondea al par)."""
    return int(math.floor(x + 0.5))
CONFIG_DEF = dict(cazador='Cazador', pajaro='Pájaro', escenario='cielo', duracion_s=60, vidas_pajaro=3, balas_cargador=5,
                  radio_impacto_px=40, invulnerable_s=1.5, cadencia_s=0.4, recarga_s=1.0, turbo_s=1.0, turbo_espera_s=5.0,
                  sensibilidad_px_grado=8.0, velocidad_pajaro=260)


class ConsolaSimulada:
    def __init__(self, a):
        self.a = a
        self.g = a.grupo
        self.id = a.id
        self.cfg = dict(CONFIG_DEF)
        self.fase = 'esperando'
        self.partida_id = ''
        self.n = 0
        self.pendientes = {}          # partida_id -> json (como la flash de la consola)
        self.parar_pedido = False
        self.foto = dict(restante_s=60, vidas=3, balas=5, puntos_cazador=0, puntos_pajaro=0)
        self.lock = threading.Lock()
        self.t0 = time.monotonic()
        self.versiones = {'consola': 1, 'cazador': 1, 'pajaro': 1}   # firmware de cada equipo (FOTA)
        self.fota = 'inactiva'
        self.reiniciando = False                                       # reinicio simulado tras la FOTA
        # Topics obligatorios de cada placa (II16/<CHIPID>/...): la consola y dos mandos "reales" simulados
        self.placas = {'consola': self.id, 'cazador': self.id + 'C', 'pajaro': self.id + 'P'}
        self.envia = {k: a.envia for k in self.placas}
        self.t_datos = {k: 0 for k in self.placas}
        self.online = {'cazador': True, 'pajaro': True}
        self.cli = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=self.id + '-' + str(random.randint(0, 9999)))
        if a.usuario:
            self.cli.username_pw_set(a.usuario, a.clave)
        # LWT en el topic obligatorio de la consola (como red.cpp)
        self.cli.will_set(self.t(f'/{self.id}/conexion'), json.dumps({'CHIPID': self.id, 'online': False, 'tipo': 'consola'}), qos=1, retain=True)
        self.cli.on_connect = self.al_conectar
        self.cli.on_message = self.al_mensaje

    def t(self, suf):
        return self.g + suf

    def pub(self, suf, obj, retener=False):
        self.cli.publish(self.t(suf), json.dumps(obj, ensure_ascii=False), qos=1, retain=retener)

    # ---------------- MQTT ----------------
    def al_conectar(self, cli, ud, flags, rc, props=None):
        print(f'[MQTT] Conectado a {self.a.broker} (rc={rc})')
        for s in ('/+/config', '/+/orden', '/juego/ack'):
            cli.subscribe(self.t(s), qos=1)
        self.publicar_conexion_placas()
        self.pub('/juego/conexion', {'online': True, 'consola': self.id, 'ip': '127.0.0.1', 'version': str(self.versiones['consola']), 'grupo': self.g}, True)
        self.publicar_estado()

    def al_mensaje(self, cli, ud, m):
        txt = m.payload.decode('utf-8', 'replace').strip()
        suf = m.topic[len(self.g):]
        if not suf.startswith('/juego/'):
            self.mensaje_placa(suf.split('/')[1], suf.split('/')[-1], txt)
            return
        if suf == '/juego/config':
            try:
                c = json.loads(txt)
            except ValueError:
                return print('[MQTT] config no válida')
            if self.fase in ('jugando', 'cuenta_atras'):
                return print('[MQTT] config ignorada: hay una partida en marcha')
            self.cfg.update({k: v for k, v in c.items() if k in CONFIG_DEF})
            print(f"[MQTT] Config: {self.cfg['cazador']} (cazador) vs {self.cfg['pajaro']} (pájaro), {self.cfg['duracion_s']} s")
            self.evento({'tipo': 'config', 'config': self.cfg})
            self.publicar_estado()
        elif suf == '/juego/orden':
            d = {}
            if txt.startswith('{'):
                try:
                    d = json.loads(txt)
                except ValueError:
                    pass
            orden = str(d.get('orden', txt)).lower()
            print('[MQTT] Orden:', orden, d.get('mando', ''), d.get('patron', d.get('color', '')))
            ok = True
            if orden in ('iniciar', 'start'):
                self.iniciar()
            elif orden in ('parar', 'stop'):
                self.parar_pedido = True
            elif orden in ('reiniciar', 'reset') and self.fase == 'fin':
                self.fase = 'esperando'
                self.publicar_estado()
            elif orden in ('vibrar', 'led'):
                ok = d.get('mando') in ('cazador', 'pajaro')       # mandos virtuales: siempre "llegan"
            elif orden == 'actualizar':
                if self.fase in ('jugando', 'cuenta_atras'):
                    ok, d['patron'] = False, 'partida en marcha'
                elif not self.a.fota:
                    ok, d['patron'] = False, 'sin FOTA_URL en secrets.h'
                elif self.fota != 'inactiva':
                    ok, d['patron'] = False, 'ya hay una actualizacion en marcha'
                else:
                    self.fota = 'pedida'
                    threading.Thread(target=self.simular_fota, args=(d.get('origen', 'node-red'),), daemon=True).start()
            ev = {'tipo': 'orden', 'orden': orden, 'origen': d.get('origen', 'node-red'), 'ok': ok}
            if d.get('mando'):
                ev['mando'] = d['mando']
            if d.get('patron') or d.get('color'):
                ev['valor'] = d.get('patron') or d.get('color')
            self.evento(ev)
        elif suf == '/juego/ack':
            try:
                pid = json.loads(txt).get('partida_id')
            except ValueError:
                return
            if self.pendientes.pop(pid, None) is not None:
                print(f'[MQTT] Node-RED confirma {pid} guardada en MongoDB (pendientes: {len(self.pendientes)})')
                self.publicar_estado()

    def simular_fota(self, origen):
        # Mismos eventos que Consola/fota.cpp; el "servidor" tiene la versión --fota de todo
        nueva = self.a.fota
        f = lambda paso, **k: self.evento({'tipo': 'fota', 'paso': paso, 'origen': origen, **k})
        time.sleep(0.5)
        f('comprobando')
        self.fota = 'mandos'
        bien = 0
        for m in ('cazador', 'pajaro'):
            v = self.versiones[m]
            if v >= nueva:
                f('al_dia', equipo=m, version=v)
                continue
            f('mando_actualizando', equipo=m, version=v, nueva=nueva)
            time.sleep(3)
            self.versiones[m] = nueva
            f('mando_ok', equipo=m, version=nueva)
            bien += 1
        v = self.versiones['consola']
        if v >= nueva:
            f('al_dia', equipo='consola', version=v)
            f('fin', detalle=f'{bien} actualizados, 0 errores')
            self.fota = 'inactiva'
            self.publicar_estado()
            return
        f('descargando', equipo='consola', version=v, nueva=nueva)
        time.sleep(1)
        print('[FOTA] Reinicio simulado de la consola')
        self.reiniciando = True
        self.pub(f'/{self.id}/conexion', {'CHIPID': self.id, 'online': False, 'tipo': 'consola'}, True)   # como el LWT
        time.sleep(3)
        self.versiones['consola'] = nueva
        self.fota = 'inactiva'
        self.reiniciando = False
        self.pub('/juego/conexion', {'online': True, 'consola': self.id, 'ip': '127.0.0.1', 'version': str(nueva), 'grupo': self.g}, True)
        self.publicar_conexion_placas()
        f('actualizada', equipo='consola', version=v, nueva=nueva)
        self.publicar_estado()

    # ---------------- Topics obligatorios de cada placa (como nodos.cpp) ----------------
    def publicar_conexion_placas(self):
        self.pub(f'/{self.id}/conexion', {'CHIPID': self.id, 'online': True, 'tipo': 'consola',
                                          'version': self.versiones['consola'], 'IP': '127.0.0.1'}, True)
        for m in ('cazador', 'pajaro'):
            self.pub(f"/{self.placas[m]}/conexion", {'CHIPID': self.placas[m], 'online': self.online[m], 'tipo': m, 'via': self.id}, True)
        for k in self.t_datos:
            self.t_datos[k] = 0

    def publicar_datos(self, k):
        chip = self.placas[k]
        if k == 'consola':
            d = {'CHIPID': chip, 'tipo': k, 'Uptime': int((time.monotonic() - self.t0) * 1000),
                 'Wifi': {'SSId': 'simulador', 'IP': '127.0.0.1', 'RSSI': -50}, 'version': self.versiones[k], 'fase': self.fase}
        else:
            d = {'CHIPID': chip, 'tipo': k, 'via': self.id, 'online': self.online[k], 'version': self.versiones[k],
                 'RSSI': random.randint(-70, -40), 'visto_hace_ms': 20, 'paquetes': random.randint(1000, 9000), 'perdidos': random.randint(0, 20),
                 'yaw': 0.0, 'pitch': 0.0, 'roll': 0.0}
        d['envia'] = self.envia[k]
        self.pub(f'/{chip}/datos', d)

    def bucle_placas(self):
        t_corte = time.time()
        while True:
            time.sleep(0.5)
            if self.reiniciando:
                continue
            ahora = time.time()
            if self.a.corte_pajaro and ahora - t_corte >= self.a.corte_pajaro:    # el pájaro "se apaga" o "vuelve"
                t_corte = ahora
                self.online['pajaro'] = not self.online['pajaro']
                print('[NODOS] pájaro', 'online' if self.online['pajaro'] else 'OFFLINE')
                self.pub(f"/{self.placas['pajaro']}/conexion", {'CHIPID': self.placas['pajaro'], 'online': self.online['pajaro'], 'tipo': 'pajaro', 'via': self.id}, True)
                self.t_datos['pajaro'] = 0
            for k in self.placas:
                if k != 'consola' and not self.online[k]:
                    continue
                if ahora - self.t_datos[k] >= self.envia[k]:
                    self.t_datos[k] = ahora
                    self.publicar_datos(k)

    def mensaje_placa(self, nodo, tipo, txt):
        dest = [k for k, chip in self.placas.items() if nodo in ('all', chip)]
        if not dest:
            return
        try:
            d = json.loads(txt) if txt else {}
        except ValueError:
            print(f'[NODOS] {nodo}/{tipo}: JSON no válido')
            return
        if tipo == 'config' and isinstance(d.get('envia'), int):
            if not 1 <= d['envia'] <= 3600:
                print(f"[NODOS] envia={d['envia']} fuera de rango (1..3600)")
                return
            for k in dest:
                self.envia[k] = d['envia']
                self.t_datos[k] = 0
                print(f"[NODOS] {self.placas[k]} ({k}): datos cada {d['envia']} s")
            self.evento({'tipo': 'config_nodo', 'nodo': nodo, 'envia': d['envia']})
        elif tipo == 'orden' and d.get('orden') in ('vibrar', 'led'):
            for k in dest:
                if k != 'consola':
                    self.evento({'tipo': 'orden', 'orden': d['orden'], 'origen': 'all' if nodo == 'all' else 'nodo', 'ok': self.online[k],
                                 'mando': k, 'valor': d.get('patron', 'corta') if d['orden'] == 'vibrar' else d.get('color', 'auto')})

    def evento(self, e):
        self.pub('/juego/evento', {'consola': self.id, **e})

    def publicar_estado(self):
        with self.lock:
            f = dict(self.foto)
        self.pub('/juego/estado', {
            'consola': self.id, 'version': str(self.versiones['consola']), 'fase': self.fase, 'partida_id': self.partida_id,
            'cazador': self.cfg['cazador'], 'pajaro': self.cfg['pajaro'], 'escenario': self.cfg['escenario'],
            'duracion_s': self.cfg['duracion_s'], **f,
            'mandos': {'cazador': {'conectado': True, 'virtual': True, 'version': self.versiones['cazador']},
                       'pajaro': {'conectado': True, 'virtual': True, 'version': self.versiones['pajaro']}},
            'fota': self.fota, 'navegadores': 0, 'ip': '127.0.0.1', 'url': '', 'rssi': 0, 'heap': 0,
            'uptime_s': int(time.monotonic() - self.t0), 'pendientes': len(self.pendientes)}, True)

    # ---------------- Partida simulada ----------------
    def iniciar(self):
        if self.fase in ('jugando', 'cuenta_atras'):
            return False
        self.n += 1
        self.partida_id = f'{self.id}-{self.n:04d}'
        threading.Thread(target=self.jugar, daemon=True).start()
        return True

    def jugar(self):
        c, rap = self.cfg, self.a.rapido
        D = float(c['duracion_s'])
        inicio = datetime.now(timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ')
        self.parar_pedido = False
        self.fase = 'cuenta_atras'
        self.publicar_estado()
        time.sleep(3 / rap)
        self.fase = 'jugando'
        self.evento({'tipo': 'inicio', 'partida_id': self.partida_id, 't': 0})

        vidas, balas = c['vidas_pajaro'], c['balas_cargador']
        disp = imp = rec = sinb = turbos = 0
        t_imp, p_imp = [], []
        pts_c = 0
        t = t_ult_disp = t_invul = t_sin = -99.0
        t = 0.0
        t_estado = 0.0
        motivo = 'tiempo'
        dt = 0.05
        # Habilidad aleatoria de esta partida
        p_disparo = random.uniform(0.04, 0.10)            # probabilidad de disparar en cada tick
        p_acierto = random.uniform(0.06, 0.22)
        while True:
            time.sleep(dt / rap)
            t += dt
            if self.parar_pedido:
                motivo = 'parada'
                break
            if t >= D:
                t = D
                break
            if balas == 0 and t - t_sin >= c['recarga_s'] + 0.5:        # se tarda un poco en apuntar al suelo
                if t_sin < 0:
                    t_sin = t
                else:
                    balas = c['balas_cargador']
                    rec += 1
                    t_sin = -99.0
                    self.evento({'tipo': 'recarga', 'partida_id': self.partida_id, 't': round(t, 2)})
            if random.random() < 0.01 and turbos < D / (c['turbo_s'] + c['turbo_espera_s']):
                turbos += 1
                self.evento({'tipo': 'turbo', 'partida_id': self.partida_id, 't': round(t, 2)})
            if random.random() < p_disparo and t - t_ult_disp >= c['cadencia_s']:
                if balas == 0:
                    sinb += 1
                    self.evento({'tipo': 'sin_balas', 'partida_id': self.partida_id, 't': round(t, 2)})
                    t_ult_disp = t
                    continue
                balas -= 1
                disp += 1
                t_ult_disp = t
                cerca = random.random() < p_acierto
                protegido = cerca and t < t_invul
                acierto = cerca and not protegido
                self.evento({'tipo': 'disparo', 'partida_id': self.partida_id, 't': round(t, 2),
                             'acierto': acierto, 'protegido': protegido, 'balas': balas})
                if acierto:
                    p = redondear(100 * (D - t) / D)
                    imp += 1
                    t_imp.append(round(t, 2))
                    p_imp.append(p)
                    pts_c += p
                    vidas -= 1
                    t_invul = t + c['invulnerable_s']
                    self.evento({'tipo': 'impacto', 'partida_id': self.partida_id, 't': round(t, 2), 'puntos': p, 'vidas': vidas})
                    if vidas == 0:
                        motivo = 'muerte'
                        break
            with self.lock:
                self.foto = dict(restante_s=round(D - t, 1), vidas=vidas, balas=balas, puntos_cazador=pts_c, puntos_pajaro=redondear(10 * t))
            if t - t_estado >= 1:
                t_estado = t
                self.publicar_estado()

        # ---- Fin: mismas reglas que juego.cpp ----
        bonus = 0
        if motivo == 'tiempo':
            seg_vivo, pts_p, ganador = D, int(10 * D + 100 * vidas), 'pajaro'
        else:
            seg_vivo, pts_p = round(t, 2), redondear(10 * t)
            ganador = 'cazador' if motivo == 'muerte' else 'ninguno'
        if motivo == 'muerte':
            bonus = redondear(300 * (D - t) / D)
            pts_c += bonus
        self.fase = 'fin'
        with self.lock:
            self.foto = dict(restante_s=round(D - t, 1), vidas=vidas, balas=balas, puntos_cazador=pts_c, puntos_pajaro=pts_p)
        self.evento({'tipo': 'fin', 'partida_id': self.partida_id, 't': round(t, 2), 'motivo': motivo, 'ganador': ganador})
        conf = {k: v for k, v in c.items() if k not in ('cazador', 'pajaro')}
        res = {
            'partida_id': self.partida_id, 'consola': self.id, 'version': 'simulador', 'origen': 'simulador',
            'inicio': inicio, 'escenario': c['escenario'], 'duracion_s': int(D), 'duracion_real_s': round(t, 2),
            'motivo': motivo, 'ganador': ganador, 'valida': motivo != 'parada', 'config': conf,
            'cazador': {'nombre': c['cazador'], 'puntos': pts_c, 'impactos': imp, 'disparos': disp,
                        'precision_pct': redondear(100 * imp / disp) if disp else 0, 'recargas': rec, 'sin_balas': sinb,
                        'bonus': bonus, 'segundos_apuntado': round(random.uniform(0, t / 4), 1),
                        'tiempos_impacto_s': t_imp, 'puntos_impacto': p_imp},
            'pajaro': {'nombre': c['pajaro'], 'puntos': pts_p, 'vidas_iniciales': c['vidas_pajaro'], 'vidas_restantes': vidas,
                       'segundos_vivo': seg_vivo, 'turbos': turbos, 'veces_apuntado': random.randint(0, int(t / 3) + 1)},
            'mandos': {'cazador': {'paquetes': int(50 * t), 'perdidos': 0, 'virtual': True, 'mac': 'simulado'},
                       'pajaro': {'paquetes': int(50 * t), 'perdidos': 0, 'virtual': True, 'mac': 'simulado'}}}
        self.pendientes[self.partida_id] = res             # primero a la "flash"
        self.pub('/juego/resultado', res)
        self.publicar_estado()
        print(f"[PARTIDA] {self.partida_id}: {c['cazador']} {pts_c} pts vs {c['pajaro']} {pts_p} pts -> gana {ganador} ({motivo})")

    def bucle_reintentos(self):
        while True:
            time.sleep(5)
            for pid, res in list(self.pendientes.items()):
                print('[PARTIDA] Reenviando', pid, '(sin confirmar)')
                self.pub('/juego/resultado', res)
                break                                       # de uno en uno, como la consola

    def ejecutar(self):
        self.cli.connect(self.a.broker, self.a.puerto, keepalive=15)
        self.cli.loop_start()
        threading.Thread(target=self.bucle_reintentos, daemon=True).start()
        threading.Thread(target=self.bucle_placas, daemon=True).start()
        try:
            if self.a.auto:
                time.sleep(1)
                for _ in range(self.a.auto):
                    caz, paj = random.sample(JUGADORES, 2)
                    self.cfg.update(cazador=caz, pajaro=paj, escenario=random.choice(['cielo', 'bosque', 'noche']))
                    self.iniciar()
                    while self.fase != 'fin':
                        time.sleep(0.1)
                    time.sleep(0.5)
                limite = time.time() + 30
                while self.pendientes and time.time() < limite:
                    time.sleep(0.5)
                print('Pendientes sin confirmar:', len(self.pendientes))
            else:
                print('Esperando órdenes del dashboard (Ctrl+C para salir)...')
                while True:
                    time.sleep(1)
                    if self.fase != 'jugando':
                        self.publicar_estado() if int(time.time()) % 5 == 0 and not self.reiniciando else None
        except KeyboardInterrupt:
            pass
        finally:
            self.pub('/juego/conexion', {'online': False, 'consola': self.id}, True)
            self.pub(f'/{self.id}/conexion', {'CHIPID': self.id, 'online': False, 'tipo': 'consola'}, True)
            for m in ('cazador', 'pajaro'):
                self.pub(f"/{self.placas[m]}/conexion", {'CHIPID': self.placas[m], 'online': False, 'tipo': m, 'via': self.id}, True)
            time.sleep(0.3)
            self.cli.loop_stop()
            self.cli.disconnect()


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description='Consola simulada (ESP32) por MQTT')
    ap.add_argument('--broker', default='localhost')
    ap.add_argument('--puerto', type=int, default=1883)
    ap.add_argument('--usuario', default='')
    ap.add_argument('--clave', default='')
    ap.add_argument('--grupo', default='II16', help='prefijo de los topics')
    ap.add_argument('--id', default='esp32c3-SIM001', help='identificador de la consola simulada')
    ap.add_argument('--auto', type=int, default=0, help='jugar N partidas solo y salir')
    ap.add_argument('--rapido', type=float, default=1.0, help='acelerar el tiempo (10 = 10 veces más rápido)')
    ap.add_argument('--fota', type=int, default=0, help='versión que "hay en el servidor FOTA" (0 = consola sin FOTA)')
    ap.add_argument('--envia', type=int, default=300, help='periodo de II16/<CHIPID>/datos en s (lo cambia .../config {"envia":N})')
    ap.add_argument('--corte-pajaro', type=float, default=0, help='el mando del pájaro se desconecta/reconecta cada N s (0 = nunca)')
    ConsolaSimulada(ap.parse_args()).ejecutar()
