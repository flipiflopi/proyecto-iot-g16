"""Plano lateral acotado del mando en U (v2) con los componentes y el centro de gravedad."""
import numpy as np, matplotlib, trimesh
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Polygon as MP, Rectangle
import mando_pinza as m, componentes as comp2

def dim(ax, p0, p1, t, off=(0, 0), fs=8):
    ax.annotate("", xy=p0, xytext=p1, arrowprops=dict(arrowstyle="<->", lw=0.7))
    ax.text((p0[0] + p1[0]) / 2 + off[0], (p0[1] + p1[1]) / 2 + off[1], t, ha="center", va="center", fontsize=fs,
            bbox=dict(fc="white", ec="none", pad=0.5))

fig, ax = plt.subplots(figsize=(13, 11)); ax.set_aspect("equal"); ax.axis("off")
ax.add_patch(MP(np.array(m.G.exterior.coords), fc="#e8662a", ec="k", lw=1.2))
ax.add_patch(MP(np.array(m.G.buffer(-m.T, quad_segs=8).exterior.coords), fc="#fbe3d6", ec="#b5502a", lw=0.6))
xa = m.x_back(m.Z_BB) - 6
if m.VERSION == "v2":
    ax.add_patch(Rectangle((xa, m.Z_BB - 4.5), m.X_BOT - xa, 4.5, fc="#2b2b2b"))
else:   # túneles de las cintas en el brazo inferior
    zt_ = m.Z_BB + m.T + 3.6
    for xt in m.TUNELES:
        ax.add_patch(Rectangle((xt - m.TUNEL[0] / 2, zt_ - m.TUNEL[1] / 2), m.TUNEL[0], m.TUNEL[1], fc="white", ec="#7a2e0e", lw=0.8, zorder=5))
    for xa_ in m.ANCLAS:   # anclajes de la cinta longitudinal: dos ranuras y el puente
        bx, bz, r = m.PUENTE[0] / 2, m.PUENTE[1], m.ANCLA_RAN
        for x0_ in (xa_ - bx - r, xa_ + bx):
            ax.add_patch(Rectangle((x0_, m.Z_BB), r, bz + r, fc="white", ec="#7a2e0e", lw=0.8, zorder=5))
        ax.add_patch(Rectangle((xa_ - bx - r, m.Z_BB + bz), 2 * (bx + r), r, fc="white", ec="#7a2e0e", lw=0.8, zorder=5))
    ax.text(m.C_BAT, zt_ + 5, "túneles de las cintas transversales", ha="center", fontsize=7.5, color="#7a2e0e", zorder=6)
    for xa_, ha_ in zip(m.ANCLAS, ("left", "right")):
        ax.text(xa_, m.Z_BB + m.PUENTE[1] + 6, "anclaje cinta\nlongitudinal", ha="center", fontsize=6.5, color="#7a2e0e", zorder=6)
C = comp2.componentes("dupont")
ROT = {"ESP32-C3": "ESP32-C3 (LED arriba)", "dupont 1": "dupont pinchados\n(opción A)", "MPU6050": "MPU6050",
       "KW11 botón": "botón A", "clavija USB": "micro-USB", "powerbank": "powerbank (ej. 140 × 70 × 15)", "vibración": "motor de\nvibración"}
for k, (me, c) in C.items():
    if k in ("pines -1", "dupont -1"): continue
    sec = me.copy()
    hull = trimesh.path.polygons.projected(sec, normal=[0, 1, 0]) if False else None
    v = me.vertices[:, [0, 2]]
    from shapely.geometry import MultiPoint
    h = MultiPoint(v).convex_hull
    ax.add_patch(MP(np.array(h.exterior.coords), fc=c, ec="k", lw=0.4, alpha=0.95))
    if k in ROT:
        cxy = h.centroid
        ax.text(cxy.x, cxy.y, ROT[k], ha="center", va="center", fontsize=7, color="white" if k in ("dupont 1", "powerbank", "ESP32-C3") else "k")
g = trimesh.load(f"{m.OUT}/stl_montaje/gatillo.stl").section(plane_origin=[0, 0, 0], plane_normal=[0, 1, 0])
for e in g.discrete: ax.fill(e[:, 0], e[:, 2], fc="#2b2b2b")
ax.text(m.x_front(-30) + 24, -20, "gatillo\n(KW11 detrás)", fontsize=7.5, va="center")
ax.add_patch(Rectangle((m.cx - m.VIS_L / 2, m.zt - m.VIS_T), m.VIS_L, m.VIS_T, fc="#9fd8ff", ec="k", lw=0.5))
ax.annotate("visor transparente preso\nentre las dos mitades", xy=(m.cx, m.HT), xytext=(m.cx + 22, m.HT + 16), fontsize=7.5,
            arrowprops=dict(arrowstyle="-", lw=0.6))
ax.text(m.x_front(-62) + 8, -62, "hendiduras\npara los dedos", fontsize=7, va="center", color="#7a2e0e")
ax.text(m.x_back(-48) - 16, -48, "abultamiento\nde la palma", fontsize=7, va="center", ha="right", color="#7a2e0e")
for (x, z, t) in getattr(m, "CDG", []):
    ax.plot(x, z, "o", ms=6, mfc="white", mec="k"); ax.plot(x, z, "+", color="k", ms=6); ax.text(x + 4, z, t, fontsize=7, va="center")
b = m.G.bounds
dim(ax, (b[0], m.HT + 24), (b[2], m.HT + 24), f"{b[2]-b[0]:.0f}")
dim(ax, (m.X_TIP + 16, m.Z_BB), (m.X_TIP + 16, m.HT), f"{m.HT-m.Z_BB:.0f}", off=(7, 0))
dim(ax, (m.X_TIP - 34, 0), (m.X_TIP - 34, m.Z_BT), "100 libres (4 dedos)")
dim(ax, (m.X_TIP + 5, 0), (m.X_TIP + 5, m.HT), f"{m.HT:.0f}", off=(5, 0), fs=7)
dim(ax, (m.X_BOT + 6, m.Z_BB), (m.X_BOT + 6, m.Z_BT), f"{m.HB:.0f}", off=(5, 0), fs=7)
ax.text(b[0] - 4, -95, f"mango {m.fondo(-8):.0f}–{m.fondo(-46):.0f} × {m.W:.0f}\ninclinado {m.TILT:.0f}°", ha="right", fontsize=8)
ax.set_xlim(b[0] - 40, m.X_TIP + 30); ax.set_ylim(m.Z_BB - 30, m.HT + 34)
ax.set_title(f"Mando en U («pinza») {'v2.1' if m.VERSION == 'v2' else 'versión integrada'}: perfil lateral acotado (mm). Ancho: {m.W:.0f}", fontsize=11)
fig.savefig(f"{m.OUT}/fotos/plano_lateral" + ("_acodado" if m.CONEXION == "acodado" else "") + ".png", dpi=150, bbox_inches="tight"); plt.close(fig)
