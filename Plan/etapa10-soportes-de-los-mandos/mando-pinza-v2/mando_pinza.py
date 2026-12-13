"""
Mando en U ("pinza") para Cazador vs. Pájaro — v2, modelo paramétrico en CadQuery.

Forma: una U tumbada. El mango es la base de la U y los dos brazos salen hacia delante, como los
dedos de la pinza de un manipulador. La mano entra dentro de la U.
  - brazo superior: ESP32-C3 del laboratorio (LED hacia arriba, bajo una ventana transparente) e IMU en la punta;
  - mango ergonómico: hendiduras para los dedos, abultamiento para la palma, motor de vibración y gatillo;
  - brazo inferior: bandeja atornillada para un powerbank genérico sujeto con velcro o bridas.

Ejes: X hacia delante (0 = cara delantera del mango a la altura del brazo superior), Z hacia arriba,
Y lateral (Y > 0 = derecha). Las carcasas se parten por el plano Y = 0, casan con un machihembrado y se
imprimen tumbadas sobre su cara exterior, sin soportes (Bambu Lab A1, PLA). Unidades: mm.

Medidas de los componentes: hojas de datos y fichas de los fabricantes (ver README). Las marcadas con
[COMPROBAR] dependen del modelo exacto: comprobadlas con el calibre antes de imprimir.

Uso:  python3 mando_pinza.py   -> step/ (posición de montaje), stl/ (girados para imprimir), stl_montaje/
"""
import math, os
import numpy as np
import cadquery as cq
from shapely.geometry import Polygon, Point
from shapely import affinity

# ============================================================================ versión
# "v2"        : la v2.1 (bandeja atornillada, brazo inferior corto, esquinas traseras como en la v2)
# "integrada" : puntas de las dos mandíbulas a la misma altura, powerbank sujeto con cintas que pasan por
#               túneles del propio brazo inferior (sin bandeja) y las dos esquinas traseras redondeadas igual
VERSION = os.environ.get("VERSION", "v2")
OUT     = "." if VERSION == "v2" else "version_integrada"     # carpeta de salida (stl/, step/, fotos/...)

# ============================================================================ parámetros generales
W      = 36.0    # ancho del mando (Y)
T      = 2.4     # pared
CH     = 4.0     # chaflán de las aristas laterales (redondea el tacto del mango y evita el pie de elefante)
RF     = 6.0     # radio de los acuerdos del perfil
HOLG   = 0.3     # holgura de encaje (taller: +0,3 ajuste, +0,4 holgado)

# perfil lateral (plano XZ)
TILT   = 15.0    # inclinación del mango (0 = vertical, U simétrica de pinza)
GRIP_D = 42.0    # fondo del mango (X), sin contar el abultamiento de la palma
INNER  = 100.0   # alto libre dentro de la U para los cuatro dedos
# Conexión de la ESP32-C3 (decide el alto del brazo superior, ver HT más abajo):
#   "dupont"    pines hacia abajo con dupont rectos (14 mm de funda + curva del cable)  -> 40 mm
#   "perforada" opción B: perforada con tiras hembra                                    -> 34 mm
#   "acodado"   dupont hembra acodados 90° en la placa y en la IMU                       -> 28 mm
CONEXION = os.environ.get("CONEXION", "dupont")
HB     = 22.0    # alto del brazo inferior
X_TIP  = 124.0   # punta del brazo superior
X_BACK_EXTRA = 6.0    # cola del brazo superior por detrás del mango (apoyo del pliegue pulgar-índice)
R_COLA = 3.0          # acuerdo cóncavo entre la trasera del mango y la cola (sin muesca)
X_BOT  = 74.0 if VERSION == "v2" else X_TIP    # punta del brazo inferior (integrada: llega hasta la de arriba)
R_ESQ  = 0.0 if VERSION == "v2" else 8.0       # radio (más, y el techo interior toca el botón A) de las dos esquinas traseras (cola de arriba y pie de abajo)
# integrada: el powerbank se ata "como un paquete": 1 cinta longitudinal (abraza los dos extremos de la batería y
# la centra sola, sea cual sea su largo) + 1 a 3 cintas transversales (la sujetan hacia arriba y de lado)
C_BAT   = 25.0                                 # centro de la cara de abajo del brazo inferior (x): ahí queda la batería
TUNELES = [C_BAT - 45, C_BAT, C_BAT + 45]      # túneles transversales: batería ≥ 120 mm, los de fuera (o los 3); corta, el del centro
TUNEL   = (22.0, 3.6)                          # largo (velcro de 20 mm o bridas) × alto
ANCLAS  = [C_BAT - 82, C_BAT + 82]             # anclajes de la cinta longitudinal (pie y punta): batería de hasta ~150 mm
ANCLA_W = 26.0                                 # ancho del paso (lo que deja la pared): velcro de 20 mm ±3, o una brida donde convenga
PUENTE  = (8.0, 10.0)                          # barra del anclaje: ancho (x) × alto (z). La junta la parte en dos voladizos
                                               # que trabajan ENTRE capas: con 6 × 3,5 se rompía (ver resistencia.py)
ANCLA_TORNILLO = True                          # un tornillo de unión atraviesa la barra: la cose y, si el plástico
                                               # cediera, la cinta sigue abrazando el acero
ANCLA_RAN = 3.0                                # ranuras y canal de la cinta (velcro de ~2 mm)
JAW    = 8.0     # altura de las "mordazas" de las puntas
DEDOS  = [(-52.0, 13.0, 2.6), (-73.0, 12.0, 2.4)]   # hendiduras delanteras: (z centro, radio, profundidad)
# Trasera del mango: fondo (perpendicular al eje) según la altura z. Curva suave con el abultamiento de la palma
# hacia la mitad y ensanche en la base (la misma forma que la propuesta "Pinza" de OpenSCAD).
FONDO  = [(0.0, 40.0), (-35.0, 44.0), (-80.0, 39.5), (-100.0, 40.5), (-122.0, 44.0)]   # medidos en el contorno de la "Pinza" de OpenSCAD

# ============================================================================ componentes
# ESP32-C3-DevKitM-1 (Espressif) y clones tipo ESP-C3-M1-Kit: 48,26 × 25,4, 2 × 15 pines a 22,86, micro-USB
PCB_L, PCB_W, PCB_T = 48.3, 25.4, 1.6     # [COMPROBAR] si la del laboratorio es otra (p. ej. DevKitC-02), cambiar
PCB_TOP  = 3.5      # altura de los componentes por encima de la placa (módulo, USB, botones)
PIN_ROW  = 22.86    # separación entre las dos filas de pines
DUPONT   = 22.0     # bajo la placa: plástico del pin 2,5 + funda dupont 14 + curva del cable
PERF     = (46.0, 30.0, 1.6)  # placa perforada recortada (opción B): largo, ancho, grueso
PERF_GAP = 11.0     # opción B: de la perforada a la placa = tira hembra 8,5 + plástico del pin macho 2,5
LED_DX   = 0.0      # [COMPROBAR] LED RGB respecto al centro de la placa (la ventana cubre ±15 mm)
PCB_X0   = 24.0     # extremo del USB de la placa (detrás quedan ~25 mm para la clavija micro-USB)
# GY-521 (MPU6050): ~21 × 16 × 1,6, dos agujeros Ø3 en el borde sin pines
IMU_L, IMU_W, IMU_T = 21.2, 16.0, 1.6
IMU_HOLE = 15.24    # [COMPROBAR] separación de los agujeros (en el lado largo opuesto a los pines)
# Los 8 pines salen por el lado largo, ACODADOS EN EL PLANO de la placa. La IMU va girada: lado largo a lo
# ancho (Y), pines mirando hacia atrás (a la ESP32) y los dupont tumbados hacia la placa (~20 mm por detrás).
# ⚠ Así la flecha X de la serigrafía queda hacia un lado: en el firmware, pitch y roll se intercambian.
IMU_DX, IMU_DY = IMU_W, IMU_L   # lo que ocupa en X y en Y
DUP_IMU  = 20.5     # pin acodado 6 + funda 14 + algo de cable, por detrás de la IMU
IMU_X0   = 102.0    # cara trasera (la de los pines)
# KW11-3Z "3P with handle": cuerpo 12,8 × 6,5 × 5,8, 2 agujeros Ø2 a 6,5; palanca recta de ~16 mm
SW_L, SW_H, SW_T = 12.8, 6.5, 5.8
SW_HOLE  = 6.5
# módulo de vibración (PCB con motor de moneda 1027): envolvente generosa
MOT_L, MOT_W, MOT_T = 35.0, 25.0, 8.0

# centro de gravedad calculado con el modelo (para el plano): (x, z, etiqueta)
CDG = []   # (x, z, etiqueta): se recalcula aparte; vacío = no se dibuja

# ============================================================================ derivados
tn = math.tan(math.radians(TILT))
def x_front(z): return z * tn
def fondo(z):
    """interpolación lineal entre los puntos de FONDO: trasera en tramos rectos, como la "Pinza" de OpenSCAD"""
    if z >= FONDO[0][0]: return FONDO[0][1]
    for (z0, d0), (z1, d1) in zip(FONDO, FONDO[1:]):
        if z1 <= z <= z0:
            t = (z0 - z) / (z0 - z1)
            return d0 + (d1 - d0) * t
    return FONDO[-1][1]
def x_back(z):  return z * tn - fondo(z) / math.cos(math.radians(TILT))
X_BACK = x_back(-R_COLA) - R_COLA - X_BACK_EXTRA + R_COLA
Z_BT, Z_BB = -INNER, -INNER - HB
YI = W / 2 - T
Z_FLOOR = T
Z_RAIL  = Z_FLOOR + 1.6                  # los soportes apoyan en dos carriles (la ranura queda por encima del chaflán exterior)
Z_PLATE = Z_RAIL + 2.2                   # cara superior de los soportes que van en las ranuras
DUPONT  = {"dupont": DUPONT, "acodado": 9.0}.get(CONEXION, DUPONT)    # acodado: pin 2,5 + funda tumbada 2,6 + cable
Z_PCB   = Z_PLATE + (4.0 + PERF[2] + PERF_GAP if CONEXION == "perforada" else DUPONT)   # cara inferior de la ESP32-C3
# Alto mínimo del brazo superior: placa + componentes + marco del visor (VIS_T + 1,6) + techo, con 0,4 de margen
# y lo que suben los dupont de la IMU (pin 2,5 + funda 14 + curva 4, o acodados: pin 2,5 + funda tumbada 2,6 + cable 2)
Z_IMU_TOP = Z_PLATE + 4.0 + IMU_T + 3.0      # chip y plástico de los pines acodados (los dupont van tumbados)
HT      = math.ceil(max(Z_PCB + PCB_T + PCB_TOP + 0.4 + 1.5 + 1.6 + T, Z_IMU_TOP + 0.5 + T))

# ============================================================================ utilidades
def box(x0, y0, z0, x1, y1, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))

def cyl_y(x, z, d, y0, y1):
    return cq.Workplane("XZ").center(x, z).circle(d / 2).extrude(-(y1 - y0)).translate((0, y0, 0))

def cyl_z(x, y, d, z0, z1):
    return cq.Workplane("XY").center(x, y).circle(d / 2).extrude(z1 - z0).translate((0, 0, z0))

def hex_y(x, z, af, y0, y1):
    return cq.Workplane("XZ").center(x, z).polygon(6, af / math.cos(math.pi / 6)).extrude(-(y1 - y0)).translate((0, y0, 0))

def acuerdo(a, c, b, R, n=12):
    """arco de radio R tangente a los segmentos a-c y c-b (sustituye la esquina c)"""
    u = np.subtract(a, c); u = u / np.hypot(*u)
    v = np.subtract(b, c); v = v / np.hypot(*v)
    th = math.acos(max(-1.0, min(1.0, float(np.dot(u, v)))))
    d = R / math.tan(th / 2)                                   # de la esquina al punto de tangencia
    bis = (u + v) / np.hypot(*(u + v)); o = np.add(c, bis * R / math.sin(th / 2))
    p1, p2 = np.add(c, u * d), np.add(c, v * d)
    a1, a2 = math.atan2(p1[1] - o[1], p1[0] - o[0]), math.atan2(p2[1] - o[1], p2[0] - o[0])
    da = (a2 - a1 + math.pi) % (2 * math.pi) - math.pi
    return [(o[0] + R * math.cos(a1 + da * k / n), o[1] + R * math.sin(a1 + da * k / n)) for k in range(n + 1)]

def perfil():
    """perfil lateral (shapely, plano XZ) con mordazas, hendiduras de los dedos y abultamiento de la palma"""
    p = [(X_BACK, HT), (X_TIP - 6, HT), (X_TIP, HT - 6), (X_TIP, -JAW), (X_TIP - 8, -JAW), (X_TIP - 16, 0),
         (x_front(0), 0), (x_front(Z_BT), Z_BT), (X_BOT - 16, Z_BT), (X_BOT - 8, Z_BT + JAW), (X_BOT, Z_BT + JAW),
         (X_BOT, Z_BB + 5), (X_BOT - 5, Z_BB)]
    if R_ESQ:   # esquina viva donde la trasera (prolongada) corta la base; se redondea abajo, como la de arriba
        z1, z2 = Z_BB + 12, Z_BB + 30
        xpie = x_back(z1) - (z1 - Z_BB) * (x_back(z2) - x_back(z1)) / (z2 - z1)
        p += [(xpie, Z_BB)]
    else:
        p += [(x_back(Z_BB) - 2, Z_BB), (x_back(Z_BB) - 2, Z_BB + 4)]
    p += [(x_back(z), z) for z in [Z_BB + 12 + i * 2.0 for i in range(int((-R_COLA - Z_BB - 12) / 2))]]
    xb = x_back(-R_COLA)                                                     # acuerdo cóncavo de radio R_COLA
    p += [(xb - R_COLA + R_COLA * math.cos(math.radians(a)), -R_COLA + R_COLA * math.sin(math.radians(a))) for a in range(0, 91, 10)]
    p += [(X_BACK, 0)]
    if R_ESQ:   # redondeo R_ESQ de las dos esquinas traseras (cola arriba y pie abajo), con arcos en el contorno
        for c in ((X_BACK, HT), (xpie, Z_BB)):
            i = p.index(c)
            p[i:i + 1] = acuerdo(p[i - 1], c, p[(i + 1) % len(p)], R_ESQ)
    g = Polygon(p)
    n = (math.cos(math.radians(TILT)), -math.sin(math.radians(TILT)))       # normal hacia delante del mango
    for zc, r, d in DEDOS:                                                    # hendiduras para corazón y anular
        g = g.difference(Point(x_front(zc) + n[0] * (r - d), zc + n[1] * (r - d)).buffer(r, quad_segs=16))
        g = g.buffer(0.01, join_style=2).buffer(-0.01, join_style=2).simplify(0.05)   # sin astillas en las costuras
    r = RF
    return g.buffer(r, quad_segs=8).buffer(-2 * r, quad_segs=8).buffer(r, quad_segs=8)

def cara(g, off=0.0):
    if off:
        g = g.buffer(off, quad_segs=8)
    g = g.simplify(0.08, preserve_topology=True)
    c = list(g.exterior.coords)[:-1]
    return cq.Face.makeFromWires(cq.Wire.makePolygon([cq.Vector(x, y, 0) for x, y in c], close=True))

def prisma(face, y0, y1):
    s = cq.Solid.extrudeLinear(face, cq.Vector(0, 0, y1 - y0))
    s = s.rotate(cq.Vector(0, 0, 0), cq.Vector(1, 0, 0), 90)      # (x, y, z) -> (x, -z, y)
    return cq.Workplane("XY").add(s.translate(cq.Vector(0, y1, 0)))

# ============================================================================ cuerpo
def prisma_achaflanado(g, w, ch):
    """prisma del perfil g, de ancho w, con las aristas de las dos caras laterales achaflanadas ch × 45°.
    Se construye como una superficie reglada entre el perfil y su desplazamiento (más robusto que chamfer())."""
    import numpy as np
    from shapely.geometry.polygon import orient
    P = np.array(orient(g.simplify(0.08, preserve_topology=True), 1.0).exterior.coords)[:-1]
    def inglete(P, d):
        out = []
        for i in range(len(P)):
            a, b, c = P[i - 1], P[i], P[(i + 1) % len(P)]
            e1 = (b - a) / np.linalg.norm(b - a); e2 = (c - b) / np.linalg.norm(c - b)
            n1 = np.array([e1[1], -e1[0]]); n2 = np.array([e2[1], -e2[0]])
            nb = (n1 + n2) / np.linalg.norm(n1 + n2)
            out.append(b + nb * d / max(np.dot(nb, n1), 0.3))
        return np.array(out)
    Q = inglete(P, -ch)
    wire = lambda A, y: cq.Wire.makePolygon([cq.Vector(x, y, z) for x, z in A], close=True)
    return cq.Workplane("XY").add(cq.Solid.makeLoft([wire(Q, -w / 2), wire(P, -w / 2 + ch), wire(P, w / 2 - ch), wire(Q, w / 2)], True))

G = perfil()
cuerpo = prisma_achaflanado(G, W, CH)
cuerpo = cuerpo.cut(prisma(cara(G, -T), -YI, YI))

# ----------------------------------------------------------------- brazo superior: ranuras de los soportes
RAN_D, RAN_H = 1.0, 2.6
for x0, x1 in ((PCB_X0 - 9, PCB_X0 + PCB_L + 9), (IMU_X0 - 3, IMU_X0 + IMU_DX + 4)):
    for s in (1, -1):
        y0, y1 = sorted((s * YI, s * (YI + RAN_D)))
        cuerpo = cuerpo.cut(box(x0, y0, Z_RAIL, x1, y1, Z_RAIL + RAN_H))
    for y0, y1 in ((-YI - 0.1, -8.0), (8.0, YI + 0.1)):                  # repisas de apoyo, pegadas a las paredes
        cuerpo = cuerpo.union(box(x0, y0, Z_FLOOR - 0.1, x1, y1, Z_RAIL))
for xr in (PCB_X0 - 10.5, PCB_X0 + PCB_L + 8.5, IMU_X0 - 5):             # topes en X (nervios en el suelo)
    cuerpo = cuerpo.union(box(xr, -YI, Z_FLOOR - 0.1, xr + 2, YI, Z_RAIL + RAN_H + 1.5))

# ----------------------------------------------------------------- ventana del LED: transparente preso entre las mitades
WIN_L, WIN_W = 30.0, 12.0                    # hueco visto
VIS_L, VIS_W, VIS_T = 36.0, 20.0, 1.5        # pieza transparente (metacrilato, PETG o PLA natural de 0,6)
cx = PCB_X0 + PCB_L / 2 + LED_DX
zt = HT - T                                  # cara interior del techo
cuerpo = cuerpo.union(box(cx - VIS_L / 2 - 2.5, -YI - 0.1, zt - VIS_T - 1.6, cx + VIS_L / 2 + 2.5, YI + 0.1, zt))   # hasta las paredes: sin voladizo al imprimir
cuerpo = cuerpo.cut(box(cx - VIS_L / 2 - HOLG, -VIS_W / 2 - HOLG, zt - VIS_T - 0.2, cx + VIS_L / 2 + HOLG, VIS_W / 2 + HOLG, zt))
cuerpo = cuerpo.cut(box(cx - WIN_L / 2, -WIN_W / 2, zt - VIS_T - 3, cx + WIN_L / 2, WIN_W / 2, HT + 1))
cuerpo = cuerpo.cut(box(cx - WIN_L / 2 + 0.8, -WIN_W / 2 - 0.8, HT - 0.8, cx + WIN_L / 2 - 0.8, WIN_W / 2 + 0.8, HT + 1)
                    .edges("|Z").fillet(0.5))       # bisel exterior del hueco

# pisador: nervio del techo que deja la placa sin juego vertical en el extremo de la antena (0,2 mm sobre el módulo)
for s_ in (1, -1):
    y0, y1 = sorted((s_ * 6.0, s_ * 10.0))
    cuerpo = cuerpo.union(box(max(PCB_X0 + PCB_L - 6, cx + VIS_L / 2 + 3.0), y0, Z_PCB + PCB_T + 3.2,   # sin astilla con el rebaje del visor
                              PCB_X0 + PCB_L - 1, y1, zt + 0.1))

# ----------------------------------------------------------------- botón del pulgar (A)
BX = x_back(0) + 9.0
cuerpo = cuerpo.cut(cyl_z(BX, 0, 10.0, HT - T - 1, HT + 1))
cuerpo = cuerpo.cut(cyl_z(BX, 0, 11.0, HT - 0.5, HT + 1))          # chaflán de entrada del botón
Z_SWA = HT - T - 1.6 - 2.0 - SW_H
cuerpo = cuerpo.union(box(BX - SW_L / 2, -YI, Z_SWA - 1, BX + SW_L / 2, -SW_T / 2, Z_SWA + SW_H))
for dx in (-SW_HOLE / 2, SW_HOLE / 2):
    cuerpo = cuerpo.cut(cyl_y(BX + dx, Z_SWA + 2.2, 1.7, -YI, -SW_T / 2 + 0.1))
cuerpo = cuerpo.cut(box(BX - SW_L / 2 - 0.3, -SW_T / 2 - 0.3, Z_SWA, BX + SW_L / 2 + 0.3, SW_T / 2 + 0.3, Z_SWA + SW_H + 3))

# ----------------------------------------------------------------- gatillo
PIV = (x_front(-8) - 7.0, -8.0)
TG_T = 10.0
cuerpo = cuerpo.cut(box(PIV[0] - 6, -TG_T / 2 - 0.6, -44, x_front(-3) + 3, TG_T / 2 + 0.6, -2))
for s in (1, -1):
    y0, y1 = sorted((s * YI, s * (TG_T / 2 + 0.4)))
    cuerpo = cuerpo.union(cyl_y(PIV[0], PIV[1], 8.0, y0, y1))
cuerpo = cuerpo.cut(cyl_y(PIV[0], PIV[1], 3.4, -W, W))
cuerpo = cuerpo.cut(cyl_y(PIV[0], PIV[1], 6.2, -W / 2 - 1, -W / 2 + 5.2))   # cabeza hundida 5,2: M3 × 30 llega justo a la tuerca
cuerpo = cuerpo.cut(hex_y(PIV[0], PIV[1], 5.8, W / 2 - 2.6, W / 2 + 1))
SWG_X1 = PIV[0] - 4.5 - 2.5
SWG_Z = -27.0
cuerpo = cuerpo.union(box(SWG_X1 - SW_H, SW_T / 2, SWG_Z - SW_L / 2, SWG_X1, YI, SWG_Z + SW_L / 2))
for dz in (-SW_HOLE / 2, SW_HOLE / 2):
    cuerpo = cuerpo.cut(cyl_y(SWG_X1 - SW_H + 2.2, SWG_Z + dz, 1.7, SW_T / 2 - 0.1, YI))

# ----------------------------------------------------------------- motor de vibración y anclajes de bridas para los cables
ZM = -58.0
def anclaje(x0, x1, z, lado=-1):
    """puente para una brida de 2,5–3,6 mm, pegado a la pared lateral (túnel a lo largo de X)"""
    global cuerpo
    y0, y1 = sorted((lado * YI, lado * (YI - 4.5)))
    t0, t1 = sorted((lado * (YI - 1.2), lado * (YI - 3.4)))
    cuerpo = cuerpo.union(box(x0, y0, z - 3, x1, y1, z + 3)).cut(box(x0 - 1, t0, z - 2, x1 + 1, t1, z + 2))
for zt_ in (ZM - 11, ZM + 11):                                     # motor: pared izquierda
    anclaje(x_back(zt_) + T + 4, x_back(zt_) + T + 14, zt_, -1)
anclaje(PCB_X0 - 18, PCB_X0 - 8, 14.0, 1)                         # cables: entrada del mango, pared derecha
anclaje(x_back(-30) + T + 4, x_back(-30) + T + 12, -30.0, 1)       # cables: mango, pared derecha
anclaje(IMU_X0 - DUP_IMU + 2, IMU_X0 - DUP_IMU + 8, 22.0, 1)                         # cables hacia la IMU

# ----------------------------------------------------------------- tornillos de unión (M3 × 35 + tuerca)
# Separación máxima entre tornillos a lo largo de la junta: ~100–120 mm (el machihembrado alinea, pero no impide
# que las mitades se abran). El eje del gatillo (PIV) también es un M3 que cose las dos mitades.
UNION = [(X_BACK + 9, min(20.0, Z_SWA - 5.5)),   # cola, bajo el KW11 del botón (cuenta si el brazo se rebaja)
         (PCB_X0 + PCB_L + 9, HT - T - 6),       # brazo superior, tras la placa (aprieta el visor)
         (X_TIP - 9.5, HT - T - 7),              # punta de arriba
         (x_front(-88) - 8, -88.0),              # mango, delante abajo
         (x_back(-20) + 7, -20.0),               # mango, detrás arriba (el de detrás abajo sobraba: el del pie está a 20 mm)
         ] + ([(x_back(Z_BB + HB / 2) + 7, Z_BB + HB / 2), (X_BOT - 10, Z_BB + HB / 2)] if VERSION == "v2" else
              [(xa_, Z_BB + PUENTE[1] / 2) for xa_ in ANCLAS] +     # integrada: pie y punta, dentro de las barras de los anclajes
              [(C_BAT + 22.5, Z_BB + HB / 2 + 3)])                  # brazo inferior largo: uno en medio, entre túneles
for (x, z) in UNION:
    cuerpo = cuerpo.union(cyl_y(x, z, 8.0, -YI - 0.1, YI + 0.1))
    cuerpo = cuerpo.cut(cyl_y(x, z, 3.4, -W, W))
    cuerpo = cuerpo.cut(cyl_y(x, z, 6.2, -W / 2 - 1, -W / 2 + 5.2))   # cabeza hundida 5,2: M3 × 30 llega justo a la tuerca
    cuerpo = cuerpo.cut(hex_y(x, z, 5.8, W / 2 - 2.6, W / 2 + 1))

# ----------------------------------------------------------------- brazo inferior: torretas de la bandeja y salida del cable USB
BAND_SCR = [(-22.0, 9.0), (-22.0, -9.0), (50.0, 9.0), (50.0, -9.0)] if VERSION == "v2" else []
for (x, y) in BAND_SCR:
    ys = 1 if y > 0 else -1
    cuerpo = cuerpo.union(cyl_z(x, y, 7.0, Z_BB + 0.1, Z_BB + 12))
    cuerpo = cuerpo.union(box(x - 3.5, min(y, ys * (YI + 0.1)), Z_BB + 0.1, x + 3.5, max(y, ys * (YI + 0.1)), Z_BB + 12))
    cuerpo = cuerpo.cut(cyl_z(x, y, 2.6, Z_BB - 1, Z_BB + 11))
# salida del cable USB por DETRÁS, en el pie del mango (corta, escondida bajo la muñeca, lejos de los dedos)
# (integrada: más arriba, a 13–17 mm, para dejar debajo el anclaje de la cinta longitudinal, centrado como el cable)
XS = x_back(Z_BB) - 2
Z_USB = Z_BB + (2.5 if VERSION == "v2" else 13.0)
cuerpo = cuerpo.cut(box(XS - 3, -4.0, Z_USB, XS + 12, 4.0, Z_USB + 4.0))
if VERSION != "v2":
    # túneles de las cintas: atraviesan el brazo de lado a lado; un forro los separa del hueco interior
    Z_TUN = Z_BB + T + 3.6
    for xt in TUNELES:
        cuerpo = cuerpo.union(box(xt - TUNEL[0] / 2 - 2, -YI - 0.1, Z_BB + T - 0.1, xt + TUNEL[0] / 2 + 2, YI + 0.1, Z_TUN + TUNEL[1] / 2 + 2))
        cuerpo = cuerpo.cut(box(xt - TUNEL[0] / 2, -W, Z_TUN - TUNEL[1] / 2, xt + TUNEL[0] / 2, W, Z_TUN + TUNEL[1] / 2))
    # anclajes de la cinta longitudinal: dos ranuras en la cara de abajo y un puente entre ellas; la cinta sube por
    # una, pasa por encima del puente (por un canal cerrado: no abre el interior) y baja por la otra, como en la
    # hebilla de una mochila
    bx, bz, r = PUENTE[0] / 2, PUENTE[1], ANCLA_RAN
    for xa_ in ANCLAS:
        cuerpo = cuerpo.union(box(xa_ - bx - r - 2, -YI - 0.1, Z_BB + T - 0.1, xa_ + bx + r + 2, YI + 0.1, Z_BB + bz + r + 2.5))
        for x0_ in (xa_ - bx - r, xa_ + bx):
            cuerpo = cuerpo.cut(box(x0_, -ANCLA_W / 2, Z_BB - 2, x0_ + r, ANCLA_W / 2, Z_BB + bz + r))
        cuerpo = cuerpo.cut(box(xa_ - bx - r, -ANCLA_W / 2, Z_BB + bz, xa_ + bx + r, ANCLA_W / 2, Z_BB + bz + r))
    # cuna: dos labios de 1,5 mm a ±10 bajo el brazo, entre los anclajes (un pintalabios apoya en dos líneas;
    # las planas, en los labios)
    for y in (-11.0, 9.0):
        cuerpo = cuerpo.union(box(ANCLAS[0] + 9, y, Z_BB - 1.5, ANCLAS[1] - 9, y + 2, Z_BB + 0.1))

# ============================================================================ mitades con machihembrado
LAB_H = 1.5          # alto de la lengüeta (mitad derecha) que entra en la ranura (mitad izquierda)
def banda(o0, o1, y0, y1):
    """banda de la pared entre los desplazamientos o0 y o1 (hacia dentro), entre y0 e y1"""
    ext = prisma(cara(G, -o0), y0, y1)
    return ext.cut(prisma(cara(G, -o1), y0 - 1, y1 + 1))
lengueta = banda(1.2, T + 0.3, -LAB_H, 0).intersect(cuerpo)
ranura = banda(1.2 - 0.15, T + 0.5, -LAB_H - 0.25, 0.01)
izq = cuerpo.intersect(box(-300, -60, -300, 300, 0, 300)).cut(ranura)
dcha = cuerpo.intersect(box(-300, 0, -300, 300, 60, 300)).union(lengueta)

# ============================================================================ piezas sueltas
def soporte_base(x0, L):
    wpl = YI * 2 + 2 * RAN_D - 2 * HOLG
    t = cq.Workplane("XY").box(L, wpl, 2.2, centered=(False, True, False)).translate((x0, 0, Z_RAIL))
    return t.faces(">Z").edges("|X").chamfer(0.5)

def soporte_dupont():
    """opción A: la ESP32-C3 con sus pines hacia abajo y los dupont pinchados; la placa se sujeta por los extremos"""
    t = soporte_base(PCB_X0 - 8, PCB_L + 16)
    for xe, ent in ((PCB_X0 - 3, 1), (PCB_X0 + PCB_L, -1)):
        for s in (1, -1):
            y0, y1 = sorted((s * 6.0, s * (PCB_W / 2 + 1.8)))     # deja libre el centro (USB / antena)
            torre = box(xe, y0, Z_PLATE, xe + 3, y1, Z_PCB + PCB_T + 1.8)
            # contrafuerte para que la torre de 24 mm no cimbree
            cf = box(xe - 5 if ent > 0 else xe + 3, y0, Z_PLATE - 0.1, xe if ent > 0 else xe + 8, y1, Z_PLATE + 8)   # hacia fuera: deja libres los dupont
            t = t.union(torre).union(cf)
            xa = xe + 1.0 if ent > 0 else xe - 1                 # ranura de 2 mm donde entra el canto de la placa
            # extremo del USB: ranura cerrada; extremo de la antena: repisa abierta por arriba (la placa entra inclinada
            # por el USB y se baja); al cerrar el mando, un pisador del techo impide que suba
            t = t.cut(box(xa, y0 - 1, Z_PCB - 0.15, xa + 3, y1 + 1, Z_PCB + PCB_T + (0.15 if ent > 0 else 10)))
            t = t.cut(box(xa, y0 - 1, Z_PCB + PCB_T + 0.1, xa + 3, y1 + 1, Z_PCB + PCB_T + 0.8)
                      .union(box(xa, y0 - 1, Z_PCB - 0.8, xa + 3, y1 + 1, Z_PCB - 0.1)).intersect(
                      box(xa + (2 if ent > 0 else 0), y0 - 1, Z_PCB - 0.8, xa + (3 if ent > 0 else 1), y1 + 1, Z_PCB + PCB_T + 0.8)))   # entrada achaflanada
    return t

def soporte_perforada():
    """opción B: perforada con los cables soldados y dos tiras hembra donde se pincha la ESP32-C3"""
    PL, PW, PT = PERF
    x0 = PCB_X0 + PCB_L / 2 - PL / 2
    t = soporte_base(x0 - 2, PL + 4)
    zb = Z_PLATE + 4.0
    for x in (x0 + 2.5, x0 + PL - 2.5):
        for y in (-PW / 2 + 2.5, PW / 2 - 2.5):
            t = t.union(cyl_z(x, y, 5.0, Z_PLATE - 0.1, zb)).cut(cyl_z(x, y, 1.7, Z_PLATE - 1, zb + 1))
    return t

def placa_imu():
    p = soporte_base(IMU_X0 - 2, IMU_DX + 4)
    for s in (1, -1):
        p = p.union(cyl_z(IMU_X0 + IMU_DX - 2.5, s * IMU_HOLE / 2, 5.0, Z_PLATE - 0.1, Z_PLATE + 4))   # agujeros en el lado de delante
        p = p.cut(cyl_z(IMU_X0 + IMU_DX - 2.5, s * IMU_HOLE / 2, 2.1, Z_RAIL, Z_PLATE + 5))
    return p

def gatillo():
    x0, z0 = PIV
    xf = x_front(-30)
    prof = [(x0 - 4.5, z0 + 3), (x0 + 5, z0 + 5), (xf + 4, -14), (xf + 9, -26), (xf + 10, -36),
            (xf + 5, -41), (xf + 1, -40), (x0 - 4.5, -32)]
    g = Polygon(prof).buffer(2, quad_segs=6).buffer(-4, quad_segs=6).buffer(2, quad_segs=6)
    g = prisma(cara(g), -TG_T / 2, TG_T / 2)
    g = g.cut(cyl_y(x0, z0, 3.5, -TG_T, TG_T))
    g = g.union(box(x0 - 4.5, -8.5, -31.0, x_front(-31) - T - 0.2, 8.5, -26.0))   # tope delantero
    g = g.cut(cyl_y(xf + 16, -28, 16, -TG_T, TG_T))                                # apoyo del índice
    return g

def boton():
    return cyl_z(BX, 0, 9.4, HT - T - 1.6, HT + 1.5).union(cyl_z(BX, 0, 13.0, HT - T - 1.6, HT - T)) \
        .faces(">Z").edges().chamfer(0.8)

def visor():
    """pieza transparente de la ventana (si se imprime: PLA natural o PETG transparente, 0,6–1,5 mm)"""
    return box(cx - VIS_L / 2, -VIS_W / 2, zt - VIS_T, cx + VIS_L / 2, VIS_W / 2, zt)

def bandeja():
    xa, xb = x_back(Z_BB) - 6, X_BOT
    L, Wb, t = xb - xa, 70.0, 4.5
    b = cq.Workplane("XY").box(L, Wb, t, centered=(False, True, False)).translate((xa, 0, Z_BB - t))
    b = b.edges("|Z").fillet(6).faces("<Z").edges().chamfer(0.8)
    for xc in (-12.0, 42.0):
        b = b.cut(box(xc - 11.5, -40, Z_BB - 2.6, xc + 11.5, 40, Z_BB + 1))
    for (x, y) in BAND_SCR:
        b = b.cut(cyl_z(x, y, 3.4, Z_BB - t - 1, Z_BB + 1))
        b = b.cut(cyl_z(x, y, 6.2, Z_BB - t - 1, Z_BB - t + 2.0))
    for y in (-11.0, 9.0):                       # labios: una batería cilíndrica (18650) apoya en dos líneas y no rueda
        b = b.union(box(xa + 24, y, Z_BB - t - 1.5, xb - 24, y + 2, Z_BB - t + 0.1))
    for x in (xa + 14, xb - 14):
        for y in (-24, 24):
            b = b.cut(cyl_z(x, y, 10.4, Z_BB - t - 1, Z_BB - t + 0.8))
    return b

# ============================================================================ exportación
ORIENT = {"carcasa_izquierda": ((1, 0, 0), 90), "carcasa_derecha": ((1, 0, 0), -90),
          "gatillo": ((0, 1, 0), -90), "soporte_placa_dupont": None, "soporte_placa_perforada": None,
          "placa_imu": None, "boton": None, "bandeja_bateria": None, "visor_led": None}

def piezas():
    d = {"carcasa_izquierda": izq, "carcasa_derecha": dcha, "soporte_placa_dupont": soporte_dupont(),
         "soporte_placa_perforada": soporte_perforada(), "placa_imu": placa_imu(), "gatillo": gatillo(),
         "boton": boton(), "bandeja_bateria": bandeja(), "visor_led": visor()}
    if VERSION != "v2":
        del d["bandeja_bateria"]
    return d

def malla(p):
    """teselado estanco de la pieza: si el teselado deja grietas en las caras planas grandes, se cierran con
    pymeshfix, pero solo se acepta si el volumen no cambia (si no, se deja la malla original)"""
    import trimesh, tempfile
    f = tempfile.mktemp(suffix=".stl")
    me = None
    for tol in (0.02, 0.015, 0.03, 0.01):                 # otra tolerancia suele cerrar las grietas del teselado
        cq.exporters.export(p, f, tolerance=tol, angularTolerance=0.1)
        m_ = trimesh.load(f); m_.merge_vertices(digits_vertex=4)
        if me is None or m_.is_watertight:
            me = m_
        if m_.is_watertight:
            break
    if not me.is_watertight:
        try:
            import pymeshfix                      # pip install pymeshfix
            mf = pymeshfix.MeshFix(me.vertices, me.faces); mf.repair(joincomp=False, remove_smallest_components=False)
            m2 = trimesh.Trimesh(mf.points, mf.faces)
            if m2.is_watertight and abs(m2.volume - p.val().Volume()) < 0.005 * p.val().Volume():
                me = m2
        except ImportError:
            pass
    return me

if __name__ == "__main__":
    import numpy as np, trimesh
    os.makedirs(OUT, exist_ok=True); os.chdir(OUT)
    for d in ("stl", "step", "stl_montaje", "fotos", "camas"):
        os.makedirs(d, exist_ok=True)
    for n, p in piezas().items():
        cq.exporters.export(p, f"step/{n}.step")                       # STEP en posición de montaje
        me = malla(p)
        me.export(f"stl_montaje/{n}.stl")
        g = ORIENT[n]
        if g:                                                           # STL girado para imprimir sin soportes
            me.apply_transform(trimesh.transformations.rotation_matrix(np.radians(g[1]), g[0]))
        me.apply_translation([-me.bounds.mean(0)[0], -me.bounds.mean(0)[1], -me.bounds[0][2]])
        me.export(f"stl/{n}.stl")
        print(f"{n}: {me.extents[0]:.1f} x {me.extents[1]:.1f} x {me.extents[2]:.1f}  vol {p.val().Volume()/1000:.1f} cm3  "
              f"malla {me.volume/1000:.1f} cm3  estanca={me.is_watertight}")
