"""Coloca las piezas de un mando en 2 camas de la Bambu Lab A1 (256 × 256): un STL por cama y una imagen."""
import trimesh, matplotlib, os
import mando_pinza as m
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection
CAMAS = {1: [("carcasa_izquierda", (128, 90)), ("bandeja_bateria", (128, 214))],
         2: [("carcasa_derecha", (128, 90)), ("soporte_placa_dupont", (40, 214)), ("soporte_placa_perforada", (100, 214)),
             ("placa_imu", (146, 214)), ("gatillo", (183, 214)), ("boton", (214, 226)), ("visor_led", (232, 205))]}
fig, axs = plt.subplots(1, 2, figsize=(13, 6.5))
for (k, items), ax in zip(CAMAS.items(), axs):
    ax.add_patch(plt.Rectangle((0, 0), 256, 256, fc="#eeeeee", ec="k")); ax.set_aspect("equal"); ax.axis("off")
    ms = []
    for n, (cx, cy) in items:
        if not os.path.exists(f"{m.OUT}/stl/{n}.stl"): continue
        me = trimesh.load(f"{m.OUT}/stl/{n}.stl")
        if n == "visor_led": me.apply_transform(trimesh.transformations.rotation_matrix(1.5708, [0, 0, 1]))
        me.apply_translation([cx - me.bounds.mean(0)[0], cy - me.bounds.mean(0)[1], -me.bounds[0][2]]); ms.append(me)
        b = me.bounds; assert b[0][0] >= 1 and b[0][1] >= 1 and b[1][0] <= 255 and b[1][1] <= 255, (n, b)
        ax.add_collection(PolyCollection(me.vertices[me.faces][:, :, :2], facecolors="#e8662a" if "carcasa" in n else "#2b2b2b", edgecolors="none"))
        if "carcasa" in n: ax.text(cx, cy, n.replace("_", " "), ha="center", fontsize=8, color="white")
    for i, a in enumerate(ms):
        for b2 in ms[i + 1:]:
            assert a.intersection(b2).volume < 0.01
    trimesh.util.concatenate(ms).export(f"{m.OUT}/camas/cama{k}.stl")
    ax.set_xlim(-5, 261); ax.set_ylim(-5, 261); ax.set_title(f"Cama {k} (Bambu Lab A1, 256 × 256)")
axs[1].text(128, 248, "soportes de la placa (A y B), placa IMU, gatillo, botón y visor", ha="center", fontsize=7.5)
axs[0].text(128, 248, "bandeja de la batería" if m.VERSION == "v2" else "", ha="center", fontsize=7.5)
fig.savefig(f"{m.OUT}/fotos/camas.png", dpi=130, bbox_inches="tight")
