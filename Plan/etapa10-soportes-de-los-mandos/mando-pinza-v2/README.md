# Mando en U ("pinza") — chasis imprimible, v2

Mando para el cazador y el pájaro con forma de **U tumbada**: el mango es la base de la U y los dos brazos
salen hacia delante, como los dedos de la pinza de un manipulador. La mano entra dentro de la U.

| Conjunto (integrada) | Trasera del mango (integrada) |
|---|---|
| ![](version_integrada/fotos/f1_conjunto.png) | ![](version_integrada/fotos/f5_trasera.png) |
| **Interior, opción A (dupont directos)** | **Brazo superior: placa, IMU girada y visor** |
| ![](version_integrada/fotos/f2_interior_dupont.png) | ![](version_integrada/fotos/f6_detalle_placa.png) |

![Perfil lateral acotado](fotos/plano_lateral.png)

**Medidas:** 198 × 163,5 × 36 mm la integrada y 200 × 162 × 36 mm la v2.1, con 100 mm libres dentro de la U para los cuatro dedos.
Con `CONEXION=acodado`, las dos bajan 13 mm de alto.

## Propuesta recomendada

**Versión integrada**, con todos los cambios de la v2.1:
- la trasera del mango de la Pinza de OpenSCAD;
- la IMU girada y sus dupont tumbados;
- el cable del powerbank por detrás;
- la comprobación de choques.

Por qué:
- **Forma:** las dos mandíbulas acaban en el mismo punto y las dos esquinas traseras tienen el mismo radio. Se lee como una pinza simétrica, sin "brazo corto".
- **Integridad:** es una sola carcasa de dos mitades. No hay bandeja que se afloje ni 4 tornillos más que se puedan perder.
- **Batería:** se ata como un paquete, con una cinta longitudinal y una a tres transversales. Así queda fija en las tres direcciones sea cual sea la batería, y la cinta longitudinal la centra sola bajo el brazo.
- **Si el powerbank cambia y no cabe** (más de 70 mm de ancho o una forma rara), se vuelve a la v2.1. Basta con imprimir la bandeja; el resto es igual.

**Si soldáis los cables a los pines de la ESP32-C3** (o encontráis fundas dupont hembra de 90°), generadla con `CONEXION=acodado`.
Una tira de pines acodada normal **no** sirve: los dupont saldrían por los lados de la placa y no caben en los 36 mm de ancho. Con esta opción:
- el brazo superior pasa de 40 a 27 mm, más cerca de los 22 mm del de abajo;
- el mando pesa menos y queda más equilibrado;
- es la que mejor aspecto tiene.

Con los dupont rectos que tenéis ahora, la de 40 mm funciona igual.
**Peso estimado:** ~200 g impreso; ~360 g con un powerbank de 120 g y ~440 g con uno de 200 g.

## Dos versiones con el mismo código

Las dos se generan desde `mando_pinza.py` y comparten todo lo de dentro: placa, IMU, gatillo, botón, visor, motor y tornillería.

| | **v2.1** (por defecto) | **Integrada** |
|---|---|---|
| Cómo se genera | `python mando_pinza.py` | `VERSION=integrada python mando_pinza.py` (PowerShell: `$env:VERSION="integrada"`) |
| Dónde se guarda | `stl/`, `step/`, `fotos/`, `camas/` | `version_integrada/…` |
| Puntas de la pinza | La de abajo, más corta (x = 74) | **Las dos llegan a x = 124**, como en la Pinza de OpenSCAD |
| Esquinas traseras | Arriba en ángulo recto, abajo suavizada | **Las dos redondeadas con R 8** (más radio y el techo interior toca el botón A) |
| Powerbank | Bandeja atornillada + velcro | **Atado en cruz:** 1 cinta longitudinal + 1–3 transversales, cuna de dos labios |
| Piezas para imprimir | Carcasa ×2, bandeja, interiores | Carcasa ×2, interiores (sin bandeja ni sus 4 tornillos) |
| Largo × alto | 200 × 162 | 198 × 163,5 |
| Tornillos M3 × 30 (con el eje del gatillo) | 8 (antes 9) | 9 (antes 11) |

![](version_integrada/fotos/f1_conjunto.png)

### Versión integrada: cómo se sujeta el powerbank
Se ata **como un paquete**, para que valga cualquier batería:

| Dirección | Qué la sujeta |
|---|---|
| Hacia abajo (que no se caiga) | Las cintas transversales |
| De lado | Las transversales y la cuna de dos labios |
| A lo largo (al girar la muñeca) | **La cinta longitudinal**, que abraza los dos extremos de la batería |

- **Cinta longitudinal:** dos anclajes centrados bajo el brazo, uno junto al pie y otro junto a la punta (x = −57 y 107).
  - **Cómo se pasa:** cada anclaje son dos ranuras con una barra de 8 × 10 mm entre ellas. La cinta sube por una, pasa por encima de la barra por un canal cerrado (no abre el interior) y baja por la otra, como en la hebilla de una mochila.
  - **La barra lleva dentro un tornillo de unión** (el del pie y el de la punta). Cose las dos mitades de la barra y, si el plástico cediera, la cinta seguiría abrazando el acero. Ver [Resistencia](#resistencia-del-brazo-inferior-y-los-anclajes).
  - **Centra la batería:** tira de los dos extremos a la vez, así que la batería queda centrada sea cual sea su largo.
  - **Largo máximo:** unos 150 mm.
  - **Paso de 26 mm:** es lo máximo que dejan las paredes del brazo de 36 mm. Con velcro de 20 mm, la cinta se puede correr ±3 mm para no tapar el puerto USB de la batería. Con una brida (4,8 mm), donde haga falta. Si coincide con el puerto, con un cable USB acodado la cinta pasa por encima de la clavija y además impide que se suelte.
- **Cintas transversales:** 3 túneles pasantes de 22 × 3,6 mm, simétricos respecto al centro del brazo (x = −20, 25 y 70), cada uno con su forro.
  - Batería de 120 mm o más: los dos de fuera (o los tres).
  - Batería corta: el del centro. Con la longitudinal forma una cruz y basta.
- **Cuna:** dos labios de 1,5 mm a ±10 mm, entre los dos anclajes. Las baterías planas apoyan en ellos y las cilíndricas quedan encajadas.
- **Cable:** sale por detrás, por el pie, **encima** del anclaje trasero y centrado como él (a 13–17 mm del fondo). Así baja hasta la batería sin quedar pisado por la cinta.
- **Material:** velcro de doble cara de 20 mm (recomendado: se ajusta y se reutiliza). Con bridas, la longitudinal necesita una de 370 mm o más, y se tiran cada vez que se cambia la batería.

| Plano lateral | Por debajo: anclajes, túneles y labios | Con la batería atada |
|---|---|---|
| ![](version_integrada/fotos/plano_lateral.png) | ![](version_integrada/fotos/f9_bajo_sin_bateria.png) | ![](version_integrada/fotos/f10_bajo_con_bateria.png) |

### Resistencia del brazo inferior y los anclajes
Calculado con `resistencia.py` sobre las secciones **reales** de las dos mitades (cortes cada 2 mm a lo largo del brazo) y teoría de vigas.

**Cargas de diseño (exageradas a propósito):**
- powerbank de **400 g** (uno de 20 000 mAh; los de 5 000–10 000 mAh pesan 110–230 g);
- sacudido a **10 g**, hacia abajo o de lado (sacudir el mando con fuerza son 3–5 g): 39 N;
- cintas apretadas a mano: 20 N cada una.

**Material:** PLA, con valores de diseño ya rebajados: 30 MPa a lo largo de la capa y 12 MPa entre capas. Las mitades se imprimen tumbadas, así que el brazo trabaja **a lo largo de la capa** (su dirección fuerte). Lo que cruza la junta de lado a lado trabaja **entre capas** (la débil).

| Pieza | Tensión máxima | Margen |
|---|---|---|
| Brazo, flexión vertical (raíz, x ≈ −15) | 1,1 MPa | **27×** |
| Brazo, flexión de lado, mitades sueltas | 3,2 MPa | **9×** |
| Brazo, torsión (batería colgada 25 mm), mitades sueltas | 6,4 MPa | **2,4×** |
| Labio de los túneles | 7,4 MPa | **4×** |
| Barra de los anclajes (8 × 10 mm), entre capas | 3,6 MPa | **3,4×** |
| ~~Puente anterior (6 × 3,5 mm), entre capas~~ | 39 MPa | **0,3×: se rompía** |

- **Batería en reposo:** todo es 10 veces menor. No hay fluencia (creep) apreciable.
- **Torsión y flexión de lado:** se ha calculado como si las dos mitades pudieran deslizar entre sí, que es el peor caso. Los tornillos y el machihembrado lo impiden.
- **Si la barra de un anclaje se rompiera:** el tornillo M3 sigue sujetando la cinta (margen 1,1× en inoxidable A2-70 y 1,5× en acero 8.8 a 10 g; sobrado a 1 g). La batería no se cae.

**Prueba antes de usarlo:** cogido por el mango, colgar 2 kg (una botella de agua atada como la batería) durante 1 minuto. Equivale a la batería de 400 g sacudida a 5 g. Después, sacudirlo fuerte. No debe crujir ni abrirse la junta.

| Anclaje: ranuras, barra y tuerca del tornillo |
|---|
| ![](version_integrada/fotos/f11_anclaje.png) |

### Tornillos: de 11 a 9 (integrada) y de 9 a 8 (v2.1)
Cuentan también el eje del gatillo, que es un M3 que cose las dos mitades.
- **Quitado el de detrás abajo del mango:** el del pie queda a 20 mm.
- **Brazo inferior largo:** los dos del medio se quedan en uno, entre túneles.
- **El del pie y el de la punta** (integrada) van dentro de las barras de los anclajes de la cinta.

**Por qué no menos:** el machihembrado alinea las mitades, pero no impide que se abran. Por encima de unos 100–120 mm de junta sin tornillo, la junta se abre con el uso. Además, el motor y la placa ocupan los huecos donde se podrían poner menos tornillos más separados.

**Qué elegir:**
- **Integrada:** más compacta y de una pieza; nada que se afloje y una pieza menos. Va bien si el powerbank ya está decidido y mide hasta unos 70 mm de ancho.
- **v2.1:** si la batería va a cambiar o es muy ancha, porque basta con reimprimir la bandeja.

Las dos admiten `CONEXION=acodado` (brazo superior de 27 mm). Su plano está en `version_integrada/fotos/plano_lateral_acodado.png`.

## v2.1: cambios y evaluación

| Conjunto | Trasera (nueva forma del mango) |
|---|---|
| ![](fotos/f1_conjunto.png) | ![](fotos/f5_trasera.png) |

> Regeneradas: `f1`, `f2` (interior), `f5`, `f6` (brazo superior), el plano y las camas.
> `f3`, `f4`, `f7` y `f8` son de la v2 original: no muestran la trasera nueva ni la IMU girada.

### 1. Trasera del mango
La trasera es ahora la de la propuesta "Pinza" de OpenSCAD:
- **Perfil:** sube en diagonal casi recta hasta la palma (44 mm de fondo) y baja recta hasta la base, que se ensancha un poco.
- **Sin muesca bajo la cola:** se quita la elipse de la palma, que era la que dejaba la muesca.
- **Delante, nada cambia:** las hendiduras de los dedos y el gatillo siguen igual.

Los valores están en `FONDO` (fondo del mango según la altura), medidos sobre el contorno del modelo OpenSCAD.

### 2. Alto del brazo superior
**El alto lo decide la conexión de la placa**, no la estructura. Ahora `HT` se calcula solo:
`placa + componentes + visor + techo`, y además lo que suba la IMU. Se elige con `CONEXION`.

| `CONEXION` | Debajo de la ESP32-C3 | Alto del brazo | Altura total |
|---|---|---|---|
| `dupont` (actual) | dupont rectos: pin 2,5 + funda 14 + curva 5,5 | **40 mm** (ya es el mínimo: 39,3) | 162 |
| `perforada` (opción B) | tiras hembra sobre la perforada | **34 mm** | 156 |
| `acodado` | dupont hembra **acodados 90°**: pin + funda tumbada + cable | **27 mm** (−13) | 149 |

- **Con dupont rectos no se puede bajar:** la funda de 14 mm mide lo mismo que el hueco que sobra.
- **Para rebajarlo de verdad hay que cambiar la conexión:**
  - acodados de 90° (o cables soldados directamente a los pines): queda el brazo más fino y equilibrado;
  - si no, la perforada.
- **Se ha comprobado:** la variante de 27 mm también sale sin choques (`CONEXION=acodado python mando_pinza.py`). Su plano está en [fotos/plano_lateral_acodado.png](fotos/plano_lateral_acodado.png).
- **Para que sea posible a 27 mm se han hecho dos cambios:**
  - el tornillo de la cola baja con el KW11 del botón;
  - el de la punta se pone a una altura relativa al techo.

### 3. Pines de la IMU y del motor hacia el lateral
La GY-521 tiene los 8 pines **en un lado largo y acodados en el plano de la placa**. Los dupont necesitan unos 20 mm en ese plano.
- **Problema:** con la IMU a lo largo del mando, los dupont apuntaban a la pared lateral, donde solo hay 7 mm.
- **Solución:**
  - la IMU va **girada 90°**: lado largo a lo ancho y pines **hacia atrás**, mirando a la ESP32;
  - los dupont van tumbados hacia la placa;
  - sus dos agujeros quedan en el lado de delante.
- **Ventaja:** la IMU ya no limita el alto del brazo.
- ⚠ **Firmware:** la flecha X queda hacia un lado. Al leer la IMU hay que **intercambiar pitch y roll** y revisar el signo; el yaw no cambia. Si preferís que no haya que tocar nada, los dupont acodados permiten dejarla con la X hacia delante.

El módulo de vibración tiene el conector de 3 pines en un extremo. Su dupont sale **hacia arriba, a lo largo del mango**, y cabe sin tocar el gatillo.

### 4. Cable al powerbank: ¿por delante o por detrás? → **por detrás**
| | Por delante (punta del brazo inferior) | **Por detrás (pie del mango)** |
|---|---|---|
| Visual | La clavija sale por la "mordaza" y rompe la forma de pinza | Escondido bajo la muñeca; la pinza queda limpia |
| Recorrido interior | Baja por el mango **y** recorre todo el brazo inferior (~35 cm de cable) | Baja por el mango y sale (~20 cm) |
| Al jugar | La clavija apunta a la pantalla y se engancha al mover | Queda detrás de la mano, protegida |
| Con los dedos | Pasa cerca del meñique | Lejos de los dedos |
| Pulsador y LEDs del powerbank | Quedan delante (se ven) | Quedan detrás (se ven girando el mando) |

La salida está en `XS` (pie trasero del brazo inferior): una ranura de 8 × 4 mm para el cable. Con un USB-A acodado, la clavija queda pegada a la batería.

### 5. Sujeción del powerbank: bandeja atornillada (v2) frente a túneles en el brazo (Pinza OpenSCAD) → **bandeja**
| | Bandeja de 70 mm + velcro (v2) | Túneles en un brazo de 30 mm (OpenSCAD) |
|---|---|---|
| Baterías planas anchas (10 000 mAh, 70 mm) | **Apoyan enteras**, no cabecean | Apoyan en 30 mm y cabecean de lado |
| Baterías cilíndricas (pintalabios) | Rodaban → **añadidos dos labios** de 1,5 mm en la bandeja | Labios de la cuna |
| Cambiar de batería o de sujeción | Se reimprime solo la bandeja (2 h) | Hay que reimprimir la carcasa |
| Resistencia | 4 M3 autorroscantes en torretas: sobra para ≤ 250 g | Una sola pieza, más robusta |
| De pie en la mesa | Con tacos de goma | Apoya en la batería |
| Piezas | Una más y 4 tornillos | Ninguna extra |

La bandeja gana porque el mando tiene que valer para powerbanks **genéricos**. Mejora aplicada: dos labios longitudinales de 1,5 mm en la cara de abajo, a ±10 mm. Así un pintalabios apoya en dos líneas y no rueda.

### Comprobación
Con `python comprobar.py` (nuevo):
- cruza todas las piezas con los componentes simulados (incluidos los dupont tumbados de la IMU y el del motor);
- incluye un cubo de control que **tiene** que chocar, y choca: confirma que el método detecta los choques de verdad.

Resultado: **sin choques** en las cuatro combinaciones (v2.1 e integrada, con `dupont` y con `acodado`).
`comprobar.py` se detiene si una malla no se puede cruzar, en vez de darla por buena.
Antes un error se contaba como "0 mm³": un falso "sin choques".

## Qué cambia respecto a la v1

- **Mango ergonómico**, con la idea de los mangos FAB Defense AG-43/AG-44:
  - hendiduras para el corazón y el anular;
  - abultamiento para la palma;
  - apoyo de 12 mm por detrás para el pliegue entre pulgar e índice;
  - el mango se ensancha hacia la base;
  - aristas con chaflán de 4 mm.

  Las caras laterales se imprimen contra la placa PEI texturizada y salen rugosas, así que agarran como las
  zonas punteadas de esos mangos.
- **ESP32-C3 del laboratorio, sin placa de expansión**, con dos formas de montarla (soportes intercambiables):
  - **A (`soporte_placa_dupont`):** la placa con sus pines hacia abajo y los cables dupont pinchados
    directamente. Se apoya por los dos extremos (USB y antena) y quedan 22 mm libres debajo para las fundas y la
    curva de los cables.
  - **B (`soporte_placa_perforada`):** una perforada recortada a 46 × 30 con los cables soldados y dos tiras de
    pines hembra donde se pincha la ESP32-C3. Va atornillada con 4 × M2 a separadores de 4 mm.
- **Brazo superior más alto (40 mm)** para que quepan los dupont, y **mando más ancho (36 mm)** para la
  perforada.
- **Ventana del LED sin pegamento:** el visor transparente (36 × 20 × 1,5) queda preso en una ranura entre las
  dos mitades. Hueco visto de 30 × 12, que cubre la placa por el centro.
- **Reglas de impresión del taller aplicadas** (las mismas que en el chasis del robot):
  - machihembrado de 1,2 × 1,5 en toda la junta, con 0,15 de holgura;
  - chaflanes de entrada en el botón, los soportes y las ranuras;
  - pasantes de Ø3,4 para repasar a 3,5, tuercas M3 de 5,8 entre caras y pilotos de Ø2,6 (M3), Ø2,1 (M2,5)
    y Ø1,7 (M2);
  - sin voladizos: los soportes apoyan en repisas pegadas a las paredes y los techos son puentes de ≤6 mm (los
    túneles de las bridas y los rebajes de las cabezas);
  - chaflán de 4 mm en la arista que apoya en la cama (evita el pie de elefante).
- **Estructura interior:**
  - **Brazo superior:** soporte de la placa, pisador del techo, placa de la IMU, botón A y 2 anclajes de brida
    para los cables.
  - **Mango:** gatillo, motor de vibración (2 anclajes de brida) y 1 anclaje de brida para los cables.
  - **Brazo inferior:** 4 torretas para la bandeja y la salida del cable USB.

## Medidas de los componentes (buscadas en las fichas)

| Componente | Medida usada | Fuente |
|---|---|---|
| ESP32-C3-DevKitM-1 y clones | 48,26 × 25,4 × 1,6; 2 × 15 pines a 2,54, filas a 22,86; micro-USB | Espressif / Ai-Thinker ESP-C3-M1-Kit |
| MPU6050 GY-521 | ~21 × 16 × 1,6; 2 agujeros Ø3 | fichas de vendedores (≈20,5 × 15,5 – 21 × 16) |
| KW11-3Z | cuerpo 12,8 × 5,8 × 6,5; agujeros Ø2 a 6,5 | hojas de datos de microinterruptores 12,8 × 5,8 |
| Módulo de vibración | envolvente 35 × 25 × 8 (los habituales miden 30 × 22) | DFRobot DFR0440 y similares; motor de moneda 1027 (Ø10 × 2,7) |
| Dupont hembra | funda 2,54 × 2,54 × 14 | estándar |

**Comprobad antes de imprimir** (son los parámetros de arriba de `mando_pinza.py`):
- que la ESP32-C3 del laboratorio sea una DevKitM-1 o similar de 48 × 25,4 (`PCB_L`, `PCB_W`). Si es otra
  (p. ej. una DevKitC-02), basta con cambiar esas dos medidas;
- la posición del LED (`LED_DX`): la ventana ya cubre ±15 mm alrededor del centro de la placa;
- la separación de los agujeros de la IMU (`IMU_HOLE`).

## Comprobado en el modelo

- **Choques:** ninguno entre las 9 piezas ni con los componentes simulados, en las dos opciones de montaje:
  - ESP32-C3, módulo, LED, micro-USB y su clavija;
  - pines y fundas dupont, o la perforada con sus tiras hembra;
  - IMU con sus dupont, los dos KW11 y el motor.
- **Holguras mínimas:**
  - placa a las carcasas: 2,9 mm; módulo al pisador: 0,6 mm; dupont al soporte: 0,5 mm;
  - motor: apoyado en la pared, como debe ir.
- **Gatillo:** gira libre unos 7° hasta el soporte del KW11 (tope trasero). No pasa del reposo (tope delantero).
- **Impresión:** todas las piezas son estancas y caben en 2 camas de 256 × 256 por mando.
- **Peso:** el centro de gravedad cae entre los dedos, a ~40 mm por delante del eje del mango.

## Piezas e impresión

PLA negro, capa de 0,2, 4 paredes, relleno del 15 %, **sin soportes**. Los STL de `stl/` ya están girados
para imprimir. En `step/` están en la posición de montaje, y en `camas/` hay un STL por cama ya colocado.

| Pieza | Cama | Cómo va en la cama |
|---|---|---|
| `carcasa_izquierda` | 1 | tumbada sobre la cara exterior |
| `bandeja_bateria` | 1 | plana, con los tacos y las cabezas hacia la cama |
| `carcasa_derecha` | 2 | tumbada sobre la cara exterior (la lengüeta del machihembrado hacia arriba) |
| `soporte_placa_dupont` **o** `soporte_placa_perforada` | 2 | plano |
| `placa_imu`, `boton` | 2 | planos |
| `gatillo` | 2 | de pie sobre su cara trasera |
| `visor_led` | 2 | plano (mejor de metacrilato de 1,5 mm cortado; si se imprime, en PETG o PLA natural) |

![Camas](fotos/camas.png)

Por mando: 2 camas, unas **7 h** y ~200 g de PLA (orientativo; Bambu Studio da la cifra exacta). Si Bambu
Studio avisa de voladizos, son los puentes de arriba: **no activéis los soportes**.

## Tornillería y material (por mando)

| Qué | Cant. | Dónde |
|---|---|---|
| M3 × 30 + tuerca | 8 (integrada: 9) | 7 para unir las carcasas (integrada: 8) y 1 de eje del gatillo (cabeza a la izquierda, tuerca a la derecha) |
| M3 × 12 autorroscante | 4 | bandeja al brazo inferior |
| M2 × 10 autorroscante | 4 | los dos KW11 |
| M2 × 8 autorroscante | 4 | perforada a su soporte (solo opción B; taladrar las esquinas a Ø2,2) |
| M2,5 × 6 autorroscante | 2 | IMU a su placa |
| Bridas de 2,5–3,6 mm | 5 | 2 para el motor y 3 para los cables |
| Velcro de 20 mm × ~25 cm | 2 | powerbank (o bridas) |
| Metacrilato 36 × 20 × 1,5 | 1 | visor del LED |
| Tacos de goma Ø10 × 1 | 4 | bajo la bandeja (opcional) |
| Cable USB-A a micro-USB corto y fino (~30 cm) | 1 | powerbank → placa |

## Montaje

1. **IMU:** atornillarla a `placa_imu` (2 × M2,5), con el chip hacia arriba y los pines hacia atrás (hacia la ESP32).
2. **KW11 del gatillo:** al soporte de la carcasa derecha, con la patilla hacia delante (2 × M2). **KW11 del
   botón:** al soporte de la carcasa izquierda, con la patilla hacia arriba.
3. **Motor:** a la pared izquierda del mango con 2 bridas.
4. **Placa:**
   - **Opción A:** meter la ESP32-C3 inclinada por el lado del USB en `soporte_placa_dupont` y bajarla sobre la
     repisa del lado de la antena. Pinchar los dupont.
   - **Opción B:** atornillar la perforada a su soporte y pinchar la ESP32-C3 en las tiras hembra.
5. Colocar en la carcasa derecha:
   - el soporte de la placa y la placa de la IMU en sus ranuras;
   - el gatillo en su eje;
   - el botón;
   - el visor en su ranura.
6. Recoger los cables con bridas en sus anclajes. El cable USB baja por la parte trasera del mango y sale por
   el pie trasero del brazo inferior.
7. Cerrar con la carcasa izquierda (el machihembrado centra las mitades) y poner los M3 × 30 (8; en la integrada, 9).
8. Atornillar la bandeja (4 × M3 × 12) y sujetar el powerbank con los velcros.

**Para la demo:** se desmonta quitando los tornillos de la junta (7; en la integrada, 8). La placa sale sin herramientas y sin
pegamento.

## Pines (sin cambios en el firmware)

| Elemento | Pin |
|---|---|
| Gatillo | 4 |
| Botón A (pulgar) | 3 |
| Motor | 5 |
| IMU SDA / SCL | 6 / 7 |
| LED de la placa | 8 |

## Mango vertical

`TILT = 15` deja el mango inclinado como el de una pistola, con la muñeca recta al apuntar. Con `TILT = 0`, el
mango queda vertical y la U simétrica, más parecida a una pinza; para el peso de la batería da igual. Basta con
cambiar el parámetro y volver a ejecutar `mando_pinza.py`.

## Regenerar

```bash
pip install cadquery trimesh shapely matplotlib pymeshfix manifold3d networkx
python mando_pinza.py   # step/, stl/ y stl_montaje/
python camas.py         # camas/ y fotos/camas.png
python plano.py         # fotos/plano_lateral.png
python comprobar.py     # choques entre piezas y componentes
VERSION=integrada python resistencia.py   # resistencia del brazo inferior y los anclajes (integrada)
# versión integrada: lo mismo con VERSION=integrada (sale en version_integrada/)
# brazo de 27 mm: añadir CONEXION=acodado
```

Conviene imprimir primero **solo la carcasa derecha** (cama 2) y probar que encajan la placa, la IMU, el
gatillo y el KW11 antes de imprimir el resto.
