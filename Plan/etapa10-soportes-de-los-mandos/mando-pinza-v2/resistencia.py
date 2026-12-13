"""Comprobación de resistencia del brazo inferior con la batería colgada (versión integrada).

Usa las secciones REALES de las dos mitades (stl_montaje), cortadas cada 2 mm a lo largo del brazo, y teoría de
vigas. Las mitades se imprimen tumbadas (capas en el plano XZ), así que:
  - flexión del brazo en vertical o de lado: tensión a lo largo de X, DENTRO de la capa  (fuerte)
  - piezas que cruzan la junta a lo largo de Y (puentes de los anclajes): tensión ENTRE capas (débil)

    VERSION=integrada python resistencia.py
"""
import math, os
import numpy as np, trimesh
from shapely.geometry import box as sbox, Polygon
from shapely.geometry.polygon import orient
import mando_pinza as m

g = 9.81
# ------------------------------------------------------------------ cargas de diseño
M_BAT  = 0.40      # kg: powerbank de 20 000 mAh (los de 5 000–10 000 pesan 110–230 g)
N_G    = 10.0      # aceleraciones: 10 g en vertical o de lado (sacudir el mando con fuerza son 3–5 g)
T_PRE  = 20.0      # N: tensión de una cinta de velcro apretada a mano
E_BAT  = 25.0      # mm: del centro del brazo al centro de la batería (palanca de la torsión)
# ------------------------------------------------------------------ PLA impreso (valores de diseño, ya rebajados)
S_CAPA  = 30.0     # MPa: a lo largo de la capa (rotura típica 45–55)
S_ENTRE = 12.0     # MPa: entre capas (rotura típica 15–30 según la impresión)
S_FATIGA = 10.0    # MPa: por debajo, aguanta millones de ciclos dentro de la capa
S_ACERO = 450.0    # MPa: límite elástico de un tornillo M3 inoxidable A2-70 (8.8: 640)


def momentos(poly):
    """área, centroide y momentos de inercia (respecto a ejes por el centroide) de un polígono con agujeros"""
    A = Sy = Sz = Iyy = Izz = 0.0
    p = orient(poly, 1.0)
    for ring in [p.exterior] + list(p.interiors):
        c = np.array(ring.coords)
        y0, z0, y1, z1 = c[:-1, 0], c[:-1, 1], c[1:, 0], c[1:, 1]
        k = y0 * z1 - y1 * z0
        A += k.sum() / 2
        Sy += ((y0 + y1) * k).sum() / 6
        Sz += ((z0 + z1) * k).sum() / 6
        Izz += ((y0 ** 2 + y0 * y1 + y1 ** 2) * k).sum() / 12    # ∫y²
        Iyy += ((z0 ** 2 + z0 * z1 + z1 ** 2) * k).sum() / 12    # ∫z²
    return A, Sy, Sz, Iyy, Izz


def seccion(mitades, x):
    """polígonos del brazo inferior en el plano x = cte (coordenadas y, z), por mitad"""
    out = []
    clip = sbox(-100, -500, 100, -60)                          # solo el brazo inferior
    for me in mitades:
        s = me.section(plane_origin=[x, 0, 0], plane_normal=[1, 0, 0])
        g_ = Polygon()
        for c in ([] if s is None else s.discrete):            # contornos cerrados; los de dentro son huecos
            if len(c) > 3:
                g_ = g_.symmetric_difference(Polygon(c[:, 1:3]).buffer(0))
        g_ = g_.intersection(clip)
        out.append([] if g_.is_empty else [g_])
    return out


def props(polys):
    """propiedades de la sección: juntas (si la junta transmite cortante) y separadas (mitades sueltas)"""
    tot = np.zeros(5); sep_izz = 0.0; per = 0.0
    for half in polys:
        h = np.zeros(5)
        for q in half:
            for qq in (q.geoms if hasattr(q, "geoms") else [q]):
                h += momentos(qq); per += qq.length
        if h[0] > 0:
            sep_izz += h[4] - h[1] ** 2 / h[0]
        tot += h
    A, Sy, Sz, Iyy, Izz = tot
    yc, zc = Sy / A, Sz / A
    zs = [c[1] for half in polys for q in half for qq in (q.geoms if hasattr(q, "geoms") else [q]) for c in qq.exterior.coords]
    ys = [c[0] for half in polys for q in half for qq in (q.geoms if hasattr(q, "geoms") else [q]) for c in qq.exterior.coords]
    t = 2 * A / per                                             # espesor medio de pared
    return dict(A=A, zc=zc, Iv=Iyy - A * zc ** 2, cz=max(max(zs) - zc, zc - min(zs)),
                Il=Izz - A * yc ** 2, Il_sep=sep_izz, cy=max(max(ys) - yc, yc - min(ys)),
                J_abierta=per / 2 * t ** 3 / 3, t=t)


def momento_vertical(x, F):
    """peor caso de reparto de la carga entre los túneles (batería centrada en C_BAT por la cinta longitudinal)"""
    T = m.TUNELES
    casos = [[(m.C_BAT, F)],                                   # 1 cinta (o la batería entera) en el centro
             [(T[0], F / 2), (T[2], F / 2)],                   # las dos de fuera
             [(t_, F / 3) for t_ in T]]                        # las tres
    return max(sum(f * (xf - x) for xf, f in c if xf > x) for c in casos)


if __name__ == "__main__":
    assert m.VERSION != "v2", "este cálculo es para la versión integrada: VERSION=integrada"
    mit = [trimesh.load(f"{m.OUT}/stl_montaje/carcasa_{n}.stl") for n in ("izquierda", "derecha")]
    F = M_BAT * g * N_G
    x0 = m.x_front(m.Z_BT) + 2                                 # raíz: donde el brazo sale del mango (tras el acuerdo)
    print(f"Batería {M_BAT * 1000:.0f} g × {N_G:.0f} g = {F:.1f} N, en x = {m.C_BAT:.0f} (raíz del brazo en x = {x0:.1f})\n")
    print("   x   | I vert  S vert | M vert  σ vert | I lat sep  σ lat | τ torsión")
    print("  mm   |  mm⁴     mm³   |  N·mm    MPa   |    mm⁴      MPa  |   MPa")
    peor = dict(v=(0, 0), l=(0, 0), t=(0, 0))
    for x in np.arange(x0, m.TUNELES[2] + 1, 2.0):
        p = props(seccion(mit, x))
        Mv = momento_vertical(x, F)
        sv = Mv * p["cz"] / p["Iv"]
        Ml = F * max(m.C_BAT - x, 0) if x < m.C_BAT else momento_vertical(x, F)
        sl = Ml * p["cy"] / p["Il_sep"]
        tau = F * E_BAT * p["t"] / p["J_abierta"] if x < m.C_BAT else 0.0
        for k, v in (("v", sv), ("l", sl), ("t", tau)):
            if v > peor[k][1]: peor[k] = (x, v)
        if abs((x - x0) % 10) < 1e-6 or abs(x - m.TUNELES[0]) < 1.01:
            print(f"{x:6.1f} | {p['Iv']:6.0f}  {p['Iv'] / p['cz']:6.0f} | {Mv:6.0f}  {sv:6.2f} | {p['Il_sep']:8.0f}  {sl:6.2f} | {tau:6.2f}")
    print()
    for k, nom in (("v", "flexión vertical"), ("l", "flexión lateral, mitades sueltas"), ("t", "torsión, sección abierta")):
        x, s = peor[k]
        lim = S_CAPA if k != "t" else S_CAPA / 2
        print(f"  {nom:38s} máx {s:5.2f} MPa en x = {x:5.1f}  →  margen {lim / s:5.1f}× (fatiga: {S_FATIGA / s if k != 't' else S_FATIGA / 2 / s:4.1f}×)")
    print(f"  con la batería en reposo (1 g) todo es {N_G:.0f} veces menor: sin fluencia (creep) apreciable\n")

    # -------------------------------------------------------- puentes de los anclajes de la cinta longitudinal
    T = T_PRE + M_BAT * g * N_G                               # una punta de la cinta frena la batería a 10 g
    P = 2 * T                                                 # la cinta da la vuelta al puente: dos ramales
    b_c = 20.0                                                # ancho de la cinta (velcro)
    L = m.ANCLA_W / 2                                         # cada mitad del puente es un voladizo desde su pared
    brazo = L - b_c / 4                                       # palanca hasta el centro de la carga de su mitad
    bx, bz = m.PUENTE                                         # ancho (x) y alto (z) del puente de plástico
    Sp = bx * bz ** 2 / 6
    s_p = (P / 2) * brazo / Sp
    print(f"Anclaje de la cinta longitudinal: tensión {T:.0f} N por ramal, {P:.0f} N sobre el puente")
    print(f"  puente de plástico {bx:.0f} × {bz:.1f} mm, dos voladizos de {L:.0f} mm (la junta lo parte): "
          f"σ = {s_p:.1f} MPa ENTRE capas  →  margen {S_ENTRE / s_p:.1f}×")
    if m.ANCLA_TORNILLO:
        d1 = 2.387                                            # diámetro de núcleo de la rosca M3
        Ls = m.ANCLA_W + 3
        Mt = P / 2 * Ls / 2 - P / 2 * b_c / 4
        s_t = Mt / (math.pi * d1 ** 3 / 32)
        print(f"  y si el plástico se rompiera, el tornillo M3 solo (apoyado en las paredes, {Ls:.0f} mm): "
              f"σ = {s_t:.0f} MPa  →  margen {S_ACERO / s_t:.1f}× (A2-70; 8.8: {640 / s_t:.1f}×)")
    # -------------------------------------------------------- túneles de las cintas transversales
    Tt = T_PRE + M_BAT * g * N_G / 2                          # dos cintas reparten la batería
    h_l = m.Z_TUN - m.TUNEL[1] / 2 - m.Z_BB                   # labio bajo el túnel (en el plano de la capa)
    Ml = Tt * m.TUNEL[0] / 8
    s_l = Ml / (5.0 * h_l ** 2 / 6)                            # 5 mm de pared efectiva junto a la salida
    print(f"\nTúneles: {Tt:.0f} N por salida sobre el labio inferior ({m.TUNEL[0]:.0f} × {h_l:.1f} mm, dentro de la capa): "
          f"σ = {s_l:.1f} MPa  →  margen {S_CAPA / s_l:.1f}×")
