// ============================================================================
//  Mando genérico "barra" (cazador y pájaro usan el mismo) · Grupo 16
//  Se coge en vertical con una mano (apuntar) o de lado con las dos (inclinar).
//
//  Piezas (variable "pieza", o desde la línea de órdenes: -D 'pieza="inferior"'):
//    "conjunto"  todo montado (para ver)       "explosion"  vista despiezada
//    "inferior"  cuerpo de abajo               "superior"   cuerpo de arriba (tapa)
//    "tapa"      tapón trasero (cambiar powerbank / enchufar el USB)
//    "boton"     botón A / 1 / 2 (imprimir 3)  "gatillo"    gatillo de abajo
//  Las piezas sueltas salen ya giradas para imprimir (cara plana en la cama).
//
//  ⚠️ MEDIDAS: las marcadas con  [MEDIR]  son estimadas. Medid vuestras piezas
//  con un calibre y cambiad el número antes de imprimir la versión buena.
//  Unidades: mm. Ejes: X = largo (0 = punta), Y = ancho, Z = alto.
// ============================================================================

pieza = "conjunto";

/* ---------------- Cuerpo ---------------- */
W    = 36;     // ancho exterior
H    = 32;     // alto exterior
R    = 8;      // radio de las esquinas de la sección
t    = 2.4;    // grosor de pared
zs   = H / 2;  // altura del corte entre las dos mitades
holg = 0.3;    // holgura general de encaje

/* ---------------- Componentes [MEDIR] ---------------- */
// ESP32-C3 del laboratorio (placa tumbada, componentes hacia arriba, USB hacia atrás)
pcb_l     = 48.5;  // [MEDIR] largo de la placa
pcb_w     = 25.5;  // [MEDIR] ancho de la placa
pcb_t     = 1.6;   // grosor del PCB
pcb_gap   = 10;    // [MEDIR] hueco bajo la placa (pines soldados hacia abajo ~9)
pcb_comp  = 3.5;   // altura de los componentes sobre la placa (USB-C ~3,2)
led_x     = 18;    // [MEDIR] LED RGB: distancia desde el extremo del USB
led_y     = 6;     // [MEDIR] LED RGB: desplazamiento lateral desde el centro

// MPU6050 GY-521 (tumbada y plana, chip hacia arriba)
imu_l     = 21.2;  // [MEDIR]
imu_w     = 16.0;  // [MEDIR]
imu_hole  = 15.24; // [MEDIR] distancia entre sus 2 agujeros (en el borde sin pines)
imu_edge  = 2.5;   // [MEDIR] de los agujeros al borde
imu_gap   = 4;     // altura de los postes (soldar los cables directos, sin pines)
imu_y     = -3;    // desplazamiento lateral (deja sitio al motor)

// Microinterruptor KW11-3Z con palanca (gatillo y botones)
sw_l      = 12.8;
sw_w      = 5.8;
sw_h      = 6.5;
sw_hole   = 6.5;   // separación de sus 2 agujeros (tornillo M2)
sw_hole_z = 2.2;   // [MEDIR] altura de los agujeros desde la base del interruptor
sw_gap    = 5;     // hueco entre la pared y la cara de la palanca (recorrido del botón)

// Powerbank tipo "pintalabios" (cilíndrico, el que cabe en una barra)
pb_d      = 23;    // [MEDIR] diámetro
pb_l      = 92;    // [MEDIR] largo
cable_l   = 15;    // hueco delante del powerbank para el cable USB corto

// Módulo de vibración: va sujeto con 2 bridas a la pared (sirve cualquier módulo)
mot_l     = 30;    // [MEDIR]
mot_h     = 20;    // [MEDIR]

/* ---------------- Distribución a lo largo (X) ---------------- */
x_imu   = 6;                         // IMU
x_trig  = 40;                        // gatillo (abajo)
x_A     = 40;                        // botón A (arriba)
x_pcb0  = 52.5;                      // la placa empieza aquí
x_div   = x_pcb0 + pcb_l + 0.5;      // tabique con la ventana del USB
x_pb0   = x_div + t + cable_l;       // el powerbank empieza aquí
cap_in  = 6;                         // lo que entra el tapón
L       = x_pb0 + pb_l + cap_in + 0.5;
x_b1    = x_pcb0 + 10;               // botón 1
x_b2    = x_pcb0 + 26;               // botón 2
bosses  = [8, 47, x_div + t/2];      // tornillos M3 que unen las mitades (a ±yb)
yb      = W/2 - t - 3.1;

$fn = 48;
eps = 0.01;

/* ============================== Formas base ============================== */
module sec(o = 0) {               // sección (Y,Z) del cuerpo, desplazada "o"
    translate([0, H/2]) offset(r = R + o) square([W - 2*R, H - 2*R], center = true);
}
module prisma(o, x0, x1) {        // sección extruida a lo largo de X
    translate([x0, 0, 0]) rotate([90, 0, 90]) linear_extrude(x1 - x0) sec(o);
}
module exterior() {
    hull() { prisma(-3, 0, eps); prisma(0, 6, 7); }       // punta biselada
    prisma(0, 6, L);
}
module interior() {
    hull() { prisma(-t - 3, t, t + eps); prisma(-t, t + 6, t + 7); }
    prisma(-t, t + 6, L + 1);                              // abierto por detrás
}
module mitad_abajo() { translate([-1, -W, -1]) cube([L + 2, 2*W, zs + 1]); }
module mitad_arriba() { translate([-1, -W, zs]) cube([L + 2, 2*W, H]); }

// Labio de centrado (en la mitad de abajo, entra en la de arriba)
module labio(e = 0) {             // e = holgura extra (para vaciar la otra mitad)
    translate([t + 6 - e, 0, zs - eps]) rotate([90, 0, 90]) linear_extrude(x_pb0 + pb_l - 6 - (t + 6) + 2*e)
        difference() {
            translate([0, -zs]) sec(-t - holg + e);
            translate([0, -zs]) sec(-t - holg - 1.2 - e);
            translate([-W, -H]) square([2*W, H]);          // solo por encima del corte
            translate([-W, 2 + e]) square([2*W, H]);       // 2 mm de alto
        }
}

/* ================== Soporte de microinterruptor (costilla) ==================
   Interruptor atornillado (2 × M2) a una costilla vertical. Local: la pared
   está en z=0, el botón empuja hacia +z; la palanca mira a la pared. */
module costilla(ancho_boton) {
    rl = max(sw_l + 7, ancho_boton + 5);
    zf = sw_gap + sw_h;                   // hasta la base del interruptor
    difference() {
        translate([-rl/2, -sw_w/2 - 1.8, -0.6]) cube([rl, 1.8, zf + 0.6]);   // se hunde 0,6 en la pared
        // hueco para la pestaña del botón junto a la pared
        translate([-ancho_boton/2 - 0.6, -sw_w/2 - 2, 0]) cube([ancho_boton + 1.2, 3, 1.2 + 2.8 + 0.5]);
        // agujeros M2 (se atornilla el interruptor desde el otro lado)
        for (s = [-1, 1]) translate([s * sw_hole/2, 0, zf - sw_hole_z]) rotate([90, 0, 0]) cylinder(d = 2.2, h = 10, center = true);
    }
}
module interruptor_fantasma() {        // solo para las fotos
    zf = sw_gap + sw_h;
    color("#2b2b2b") translate([-sw_l/2, -sw_w/2, sw_gap]) cube([sw_l, sw_w, sw_h]);
    color("#c8c8c8") translate([-sw_l/2, -1, sw_gap - 0.8]) cube([sw_l + 2, 2, 0.6]);
}

/* ============================== Cuerpo de abajo ============================== */
module cuerpo_inferior() {
    difference() {
        union() {
            intersection() {
                union() {
                    difference() { exterior(); interior(); }
                    // torretas de los tornillos
                    for (x = bosses, s = [-1, 1]) translate([x, s*yb, 0]) cylinder(r = 3.2, h = zs);
                    // tabique con la ventana del USB
                    translate([x_div, -W/2, 0]) cube([t, W, zs]);
                    // IMU: 2 postes con tornillo + 2 de apoyo
                    for (s = [-1, 1]) {
                        translate([x_imu + imu_l/2 + s*imu_hole/2, imu_y - imu_w/2 + imu_edge, 0]) cylinder(d = 5.5, h = t + imu_gap);
                        translate([x_imu + 2 + (s > 0 ? imu_l - 4 : 0), imu_y + imu_w/2 - 2, 0]) cylinder(d = 3.5, h = t + imu_gap);
                    }
                    // placa: apoyos en los extremos cortos (los pines van en los lados largos)
                    translate([x_pcb0, -8, 0]) cube([2.5, 16, t + pcb_gap]);
                    translate([x_div - 2.5, -8, 0]) cube([2.5, 16, t + pcb_gap]);
                    for (s = [-1, 1]) translate([x_pcb0 - 1.6, s > 0 ? 7 : -11, 0]) cube([1.6, 4, t + pcb_gap + pcb_t + 1]);   // topes delanteros
                    // placa: 4 pestañas elásticas que hacen "clic"
                    for (xc = [x_pcb0 + 10, x_pcb0 + pcb_l - 22], s = [-1, 1]) pestana(xc, s);
                    // powerbank: 2 cunas
                    for (x = [x_pb0 + 8, x_pb0 + pb_l - 16]) cuna(x);
                    // gatillo: costilla del interruptor
                    translate([x_trig, 0, t]) costilla(19);
                    // motor: 2 anclajes de brida en la pared derecha
                    for (x = [x_imu + 4, x_imu + mot_l - 4]) translate([x, W/2 - t - 1.5, t + 4]) anclaje_brida();
                }
                intersection() { exterior(); mitad_abajo(); }
            }
            labio();
        }
        // ventana del USB en el tabique
        translate([x_div - 1, -7.5, t + pcb_gap + pcb_t - 1]) cube([t + 2, 15, 9]);
        // tornillos: paso y cabeza avellanada por debajo
        for (x = bosses, s = [-1, 1]) translate([x, s*yb, -1]) {
            cylinder(d = 3.4, h = zs + 2);
            cylinder(d = 6.2, h = 1 + 3);
        }
        // agujeros de la IMU (M2,5 autorroscante)
        for (s = [-1, 1]) translate([x_imu + imu_l/2 + s*imu_hole/2, imu_y - imu_w/2 + imu_edge, t]) cylinder(d = 2.2, h = imu_gap + 1);
        // ventana del gatillo
        translate([x_trig - 3 - 8, -5, -1]) cube([16, 10, t + 2]);
    }
}
module pestana(xc, s) {           // pestaña con diente que sujeta la placa
    yi = pcb_w/2 + holg;
    ztop = t + pcb_gap + pcb_t;
    translate([xc, s > 0 ? yi : -yi - 1.6, 0]) cube([10, 1.6, ztop + 1.6]);
    hull() {
        translate([xc, s > 0 ? yi - 0.9 : -yi, ztop + 0.15]) cube([10, 0.9, 0.3]);
        translate([xc, s > 0 ? yi - 0.05 : -yi - 0.05 + 0.0, ztop + 1.5]) cube([10, 0.1, 0.1]);
    }
}
module cuna(x) {                  // apoyo semicircular del powerbank
    difference() {
        translate([x, -W/2, 0]) cube([8, W, zs]);
        translate([x - 1, 0, zs]) rotate([0, 90, 0]) cylinder(d = pb_d + 1, h = 10);
    }
}
module anclaje_brida() {          // puente para pasar una brida de 3-4 mm
    difference() {
        translate([-3, -1.5, 0]) cube([6, 3, 6]);
        translate([-4, -0.5, 1.2]) cube([8, 5, 3.6]);
    }
}

/* ============================== Cuerpo de arriba ============================== */
module cuerpo_superior() {
    difference() {
        intersection() {
            union() {
                difference() { exterior(); interior(); }
                for (x = bosses, s = [-1, 1]) translate([x, s*yb, zs]) cylinder(r = 3.2, h = H - zs);
                translate([x_div, -W/2, zs]) cube([t, W, H - zs]);
                for (x = [x_pb0 + 8, x_pb0 + pb_l - 16]) mirror([0, 0, 1]) translate([0, 0, -H]) cuna(x);
                // costillas de los 3 botones (cuelgan de la tapa)
                for (x = [x_A, x_b1, x_b2]) translate([x, 0, H - t]) mirror([0, 0, 1]) costilla(13);
            }
            intersection() { exterior(); mitad_arriba(); }
        }
        // sitio para el labio de la otra mitad
        labio(0.2);
        // agujeros de los tornillos (M3 autorroscante, sin atravesar)
        for (x = bosses, s = [-1, 1]) translate([x, s*yb, zs - 1]) cylinder(d = 2.6, h = H - zs - 1.2 + 1 - t + 1);
        // botones redondos
        for (x = [x_A, x_b1, x_b2]) translate([x - 3, 0, H - t - 1]) cylinder(d = 10.4, h = t + 2);
        // ventana del LED de la placa
        translate([x_div - led_x, led_y, H - t - 1]) cylinder(d = 5, h = t + 2);
        // ventana del tabique (mitad de arriba)
        translate([x_div - 1, -7.5, t + pcb_gap + pcb_t - 1]) cube([t + 2, 15, 9]);
    }
}

/* ============================== Botones y tapón ============================== */
module boton() {                  // tapa Ø10 que sobresale 2,5 mm + pestaña + vástago
    cylinder(d = 9.8, h = t + 2.5);                       // (impreso boca abajo)
    translate([0, 0, t + 2.5]) cylinder(d = 13, h = 1.2);
    translate([0, 0, t + 2.5 + 1.2]) cylinder(d = 4, h = sw_gap - 1.2 - 1.5);
}
module gatillo() {                // tecla rectangular de abajo
    translate([-7.8, -4.8, 0]) cube([15.6, 9.6, t + 3]);
    translate([-9, -6.4, t + 3]) cube([18, 12.8, 1.2]);
    translate([0, 0, t + 3 + 1.2]) cylinder(d = 4, h = sw_gap - 1.2 - 1.5);
}
module tapa() {                   // tapón trasero: entra 6 mm a presión
    // Tiene un agujero para sacar el cable USB si se juega enchufado al PC
    // (y para tirar de él con un dedo).
    rotate([90, 0, 90]) difference() {
        union() {
            linear_extrude(2.5) translate([0, -H/2]) sec(0);
            translate([0, 0, -cap_in]) linear_extrude(cap_in) difference() {
                translate([0, -H/2]) sec(-t - holg);
                translate([0, -H/2]) sec(-t - holg - 1.6);
            }
        }
        translate([-7, -5, -cap_in - 1]) cube([14, 10, cap_in + 5]);
    }
}

/* ============================== Componentes (fotos) ============================== */
module electronica() {
    // ESP32-C3
    color("#1f5fa8") translate([x_pcb0, -pcb_w/2, t + pcb_gap]) cube([pcb_l, pcb_w, pcb_t]);
    color("#b9b9b9") translate([x_div - 7.3, -4.5, t + pcb_gap + pcb_t]) cube([7.5, 9, 3.2]);     // USB-C
    color("#d0d0d0") translate([x_pcb0 + 14, -9, t + pcb_gap + pcb_t]) cube([17, 18, 3]);         // módulo
    color("lime") translate([x_div - led_x, led_y, t + pcb_gap + pcb_t + 0.6]) cylinder(d = 3, h = 1);
    // IMU
    color("#2d6fd1") translate([x_imu, imu_y - imu_w/2, t + imu_gap]) cube([imu_l, imu_w, 1.6]);
    color("#111") translate([x_imu + 8, imu_y - 2, t + imu_gap + 1.6]) cube([4, 4, 0.9]);
    // motor (de pie contra la pared)
    color("#3a8f3a") translate([x_imu, W/2 - t - 3, t + 4]) cube([mot_l, 1.6, mot_h]);
    color("#999") translate([x_imu + mot_l/2, W/2 - t - 6, t + 4 + mot_h/2]) rotate([-90, 0, 0]) cylinder(d = 7, h = 3);
    // powerbank
    color("#d63a3a") translate([x_pb0, 0, zs]) rotate([0, 90, 0]) cylinder(d = pb_d, h = pb_l);
    // interruptores
    translate([x_trig, 0, t]) interruptor_fantasma();
    electronica_arriba();
}
module electronica_arriba() { for (x = [x_A, x_b1, x_b2]) translate([x, 0, H - t]) mirror([0, 0, 1]) interruptor_fantasma(); }
module electronica_abajo() {
    // todo menos los interruptores de la tapa
    color("#1f5fa8") translate([x_pcb0, -pcb_w/2, t + pcb_gap]) cube([pcb_l, pcb_w, pcb_t]);
    color("#b9b9b9") translate([x_div - 7.3, -4.5, t + pcb_gap + pcb_t]) cube([7.5, 9, 3.2]);
    color("#d0d0d0") translate([x_pcb0 + 14, -9, t + pcb_gap + pcb_t]) cube([17, 18, 3]);
    color("lime") translate([x_div - led_x, led_y, t + pcb_gap + pcb_t + 0.6]) cylinder(d = 3, h = 1);
    color("#2d6fd1") translate([x_imu, imu_y - imu_w/2, t + imu_gap]) cube([imu_l, imu_w, 1.6]);
    color("#111") translate([x_imu + 8, imu_y - 2, t + imu_gap + 1.6]) cube([4, 4, 0.9]);
    color("#3a8f3a") translate([x_imu, W/2 - t - 3, t + 4]) cube([mot_l, 1.6, mot_h]);
    color("#d63a3a") translate([x_pb0, 0, zs]) rotate([0, 90, 0]) cylinder(d = pb_d, h = pb_l);
    translate([x_trig, 0, t]) interruptor_fantasma();
}

/* ============================== Montaje ============================== */
c_cuerpo = "#e9e5dc"; c_tapa = "#4a4f57"; c_boton = "#e0533d";

module montado(sep = 0) {
    color(c_cuerpo) cuerpo_inferior();
    electronica();
    translate([0, 0, sep]) color(c_cuerpo, sep > 0 ? 0.92 : 1) cuerpo_superior();
    for (x = [x_A, x_b1, x_b2]) translate([x - 3, 0, H + 2.5 + sep * 1.6]) mirror([0, 0, 1]) color(c_boton) boton();
    translate([x_trig - 3, 0, -3 - sep * 0.6]) color(c_boton) gatillo();
    translate([L + sep * 1.2, 0, H/2]) color(c_tapa) tapa();
}

if (pieza == "conjunto")   montado(0);
if (pieza == "explosion")  montado(28);
if (pieza == "abierto") {
    color(c_cuerpo) cuerpo_inferior(); electronica_abajo();
    translate([0, W + 14, H]) rotate([180, 0, 0]) { color(c_cuerpo) cuerpo_superior(); electronica_arriba(); }
}
if (pieza == "inferior")   cuerpo_inferior();
if (pieza == "superior")   translate([0, 0, H]) rotate([180, 0, 0]) cuerpo_superior();
if (pieza == "tapa")       translate([0, 0, 2.5]) rotate([0, 90, 0]) tapa();
if (pieza == "boton")      boton();
if (pieza == "gatillo")    gatillo();
