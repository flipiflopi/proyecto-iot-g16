"""Componentes simulados (con sus medidas de catálogo) para comprobar choques y para los renders."""
import numpy as np, trimesh
import mando_pinza as m

def caja(x0, y0, z0, x1, y1, z1):
    b = trimesh.creation.box(extents=[x1 - x0, y1 - y0, z1 - z0]); b.apply_translation([(x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2]); return b

def componentes(opcion="dupont"):
    c = {}
    x0 = m.PCB_X0
    if opcion == "dupont":
        zb = m.Z_PCB
    else:
        zb = m.Z_PLATE + 4.0 + m.PERF[2] + m.PERF_GAP
        PL, PW, PT = m.PERF
        xp = x0 + m.PCB_L / 2 - PL / 2
        c["perforada"] = (caja(xp, -PW / 2, m.Z_PLATE + 4.0, xp + PL, PW / 2, m.Z_PLATE + 4.0 + PT), "#c9a24a")
        c["soldaduras"] = (caja(xp + 6, -PW / 2 + 1, m.Z_PLATE + 1.0, xp + PL - 6, PW / 2 - 1, m.Z_PLATE + 4.0), "#9a9a9a")
        for s in (1, -1):
            y = s * m.PIN_ROW / 2
            c[f"tira hembra {s}"] = (caja(x0 + 3.8, y - 1.27, m.Z_PLATE + 4.0 + PT, x0 + 44.5, y + 1.27, zb - 2.5), "#222222")
    c["ESP32-C3"] = (caja(x0, -m.PCB_W / 2, zb, x0 + m.PCB_L, m.PCB_W / 2, zb + m.PCB_T), "#1d5fbf")
    c["módulo"] = (caja(x0 + m.PCB_L - 19.7, -6.6, zb + m.PCB_T, x0 + m.PCB_L, 6.6, zb + m.PCB_T + 2.6), "#c0c0c0")
    c["micro-USB"] = (caja(x0 - 1.0, -3.9, zb + m.PCB_T, x0 + 5, 3.9, zb + m.PCB_T + 3.0), "#bbbbbb")
    c["clavija USB"] = (caja(x0 - 25, -5.5, zb - 2.5, x0 - 1.0, 5.5, zb + m.PCB_T + 5.5), "#333333")
    c["LED"] = (caja(x0 + m.PCB_L / 2 + m.LED_DX - 2.5, -2.5, zb + m.PCB_T, x0 + m.PCB_L / 2 + m.LED_DX + 2.5, 2.5, zb + m.PCB_T + 1.5), "#ff2d55")
    for s in (1, -1):                         # pines macho bajo la placa (+ fundas dupont en la opción A)
        y = s * m.PIN_ROW / 2
        c[f"pines {s}"] = (caja(x0 + 3.8, y - 1.27, zb - 2.5, x0 + 44.5, y + 1.27, zb), "#111111")
        if opcion == "dupont":
            alto = 2.6 + 2.0 if m.CONEXION == "acodado" else 14 + 5        # funda tumbada + cable, o funda recta + curva
            c[f"dupont {s}"] = (caja(x0 + 3.8, y - 1.3, zb - 2.5 - alto, x0 + 44.5, y + 1.3, zb - 2.5), "#e83e8c")
    zi = m.Z_PLATE + 4.0
    c["MPU6050"] = (caja(m.IMU_X0, -m.IMU_DY / 2, zi, m.IMU_X0 + m.IMU_DX, m.IMU_DY / 2, zi + m.IMU_T), "#2a9d5c")
    c["dupont IMU"] = (caja(m.IMU_X0 - m.DUP_IMU, -10.2, zi + m.IMU_T, m.IMU_X0 + 2.5, 10.2, zi + m.IMU_T + 2.8), "#e83e8c")   # tumbados hacia atrás
    sx1 = m.SWG_X1
    c["KW11 gatillo"] = (caja(sx1 - m.SW_H, -m.SW_T / 2, m.SWG_Z - m.SW_L / 2, sx1, m.SW_T / 2, m.SWG_Z + m.SW_L / 2), "#e0e0e0")
    c["KW11 botón"] = (caja(m.BX - m.SW_L / 2, -m.SW_T / 2, m.Z_SWA, m.BX + m.SW_L / 2, m.SW_T / 2, m.Z_SWA + m.SW_H), "#e0e0e0")
    xm = m.x_back(m.ZM) + m.T + 4.5
    mot = caja(xm, -m.YI + 4.6, m.ZM - m.MOT_L / 2, xm + m.MOT_W, -m.YI + 4.6 + m.MOT_T, m.ZM + m.MOT_L / 2)
    mot.apply_transform(trimesh.transformations.rotation_matrix(np.radians(m.TILT), [0, 1, 0], [xm, 0, m.ZM]))
    c["vibración"] = (mot, "#f2b416")
    # conector de 3 pines acodado en el plano del módulo: el dupont sale hacia arriba, a lo largo del mango
    dm = caja(xm + m.MOT_W / 2 - 4, -m.YI + 4.6, m.ZM + m.MOT_L / 2, xm + m.MOT_W / 2 + 4, -m.YI + 4.6 + 3.0, m.ZM + m.MOT_L / 2 + 18)
    dm.apply_transform(trimesh.transformations.rotation_matrix(np.radians(m.TILT), [0, 1, 0], [xm, 0, m.ZM]))
    c["dupont motor"] = (dm, "#e83e8c")
    L, Wb, H = 140, 70, 15
    xa = m.x_back(m.Z_BB) + 2 if m.VERSION == "v2" else m.C_BAT - L / 2   # integrada: la cinta longitudinal la centra
    zt = m.Z_BB - (6.0 if m.VERSION == "v2" else 1.5)         # apoya en los labios (de la bandeja o del brazo)
    c["powerbank"] = (caja(xa, -Wb / 2, zt - H, xa + L, Wb / 2, zt), "#8d949c")
    for xc in ((-12, 42) if m.VERSION == "v2" else (m.TUNELES[0], m.TUNELES[2])):
        c[f"velcro {xc}"] = (caja(xc - 10, -Wb / 2 - 1.5, zt - H - 1.5, xc + 10, Wb / 2 + 1.5, m.Z_BB - 2.6 if m.VERSION == "v2" else zt), "#151515")
    if m.VERSION != "v2":   # cinta longitudinal: por debajo de la batería y por sus dos extremos
        c["velcro longitudinal"] = (caja(xa - 1.5, -10, zt - H - 1.5, xa + L + 1.5, 10, zt - H), "#151515")
        for x0 in (xa - 1.5, xa + L):
            c[f"velcro extremo {x0:.0f}"] = (caja(x0, -10, zt - H - 1.5, x0 + 1.5, 10, zt), "#151515")
    return c
