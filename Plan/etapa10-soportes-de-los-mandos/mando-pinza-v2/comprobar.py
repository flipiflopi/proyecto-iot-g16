"""Comprueba choques entre las piezas impresas y los componentes simulados (componentes.py).
Uso: python comprobar.py   (después de python mando_pinza.py)"""
import itertools, trimesh, sys
import componentes as comp
sys.stdout.reconfigure(encoding="utf-8")
PIEZAS = ["carcasa_izquierda", "carcasa_derecha", "soporte_placa_dupont", "placa_imu", "gatillo", "boton", "bandeja_bateria", "visor_led"]
import os, mando_pinza as m
PIEZAS = [n for n in PIEZAS if os.path.exists(f"{m.OUT}/stl_montaje/{n}.stl")]
M = {n: trimesh.load(f"{m.OUT}/stl_montaje/{n}.stl") for n in PIEZAS}
print("Versión:", m.VERSION, "· conexión:", m.CONEXION, "· alto del brazo:", m.HT)
C = {k: v[0] for k, v in comp.componentes("dupont").items()}
import manifold3d
def _mf(t):
    r = manifold3d.Manifold(manifold3d.Mesh(vert_properties=t.vertices.astype("float32"), tri_verts=t.faces.astype("uint32")))
    if r.status() != manifold3d.Error.NoError:      # nunca dar por buena una pieza que no se ha podido cruzar
        raise SystemExit(f"malla no válida para comprobar: {r.status()}")
    return r
def vol(a, b):
    return (_mf(a) ^ _mf(b)).volume()
fallos = 0
for (na, a), (nb, b) in itertools.combinations(list(M.items()) + list(C.items()), 2):
    if na in C and nb in C: continue
    if "velcro" in na + nb and "bandeja" in na + nb: continue    # la cinta abraza la bandeja a propósito                     # entre componentes no se comprueba (velcro/powerbank se tocan a propósito)
    v = vol(a, b)
    if v > 0.5:
        fallos += 1; print(f"  CHOCA  {na} ↔ {nb}: {v:.1f} mm³")
# control: un cubo que atraviesa la pared del mango TIENE que chocar
cubo = trimesh.creation.box(extents=[10, 60, 10]); cubo.apply_translation([-40, 0, -60])
print("control (debe chocar):", "choca ✔" if vol(M["carcasa_izquierda"], cubo) > 1 else "NO choca ✘")
print("Sin choques" if fallos == 0 else f"{fallos} choques")
