# Mando en U ("pinza"): chasis imprimible definitivo

Es el único diseño de mando del proyecto: el mismo chasis sirve para el cazador y para el pájaro.

Tiene forma de **U tumbada**: el mango es la base de la U y los dos brazos salen hacia delante, como los dedos de la pinza de un manipulador. La mano entra dentro de la U. El powerbank va atado debajo del brazo inferior.

| Conjunto | Trasera del mango |
|---|---|
| ![](fotos/f1_conjunto.png) | ![](fotos/f5_trasera.png) |
| **Interior (opción A, dupont directos)** | **Brazo superior: placa, IMU y visor** |
| ![](fotos/f2_interior_dupont.png) | ![](fotos/f6_detalle_placa.png) |

![Perfil lateral acotado](fotos/plano_lateral.png)

- **Medidas:** 198 × 162 × 36 mm (163,5 con los labios de la cuna), con 100 mm libres dentro de la U para los cuatro dedos.
- **Las dos puntas de la pinza** llegan al mismo punto, y las dos esquinas traseras están redondeadas igual (R 8).
- **Peso estimado:** ~200 g impreso; ~360 g con un powerbank de 120 g y ~440 g con uno de 200 g.
- **Piezas:** 2 mitades de carcasa y 5 piezas interiores pequeñas, en 2 camas de la Bambu Lab A1.
- **Tornillos:** 9 M3 × 30 (8 cosen las dos mitades y 1 es el eje del gatillo).

## Archivos

| Archivo o carpeta | Qué es |
|---|---|
| `mando_pinza.py` | El modelo paramétrico en CadQuery. Todas las medidas están arriba del archivo. |
| `stl/` | Piezas ya giradas para imprimir. |
| `camas/` | Un STL por cama, con las piezas ya colocadas. |
| `step/` y `stl_montaje/` | Piezas en su posición de montaje. |
| `fotos/` | Renders, plano acotado y camas. |
| `comprobar.py` | Choques entre piezas y componentes. |
| `resistencia.py` | Resistencia del brazo inferior y de los anclajes de la batería. |
| `plano.py`, `camas.py`, `componentes.py` | Plano lateral, camas y componentes simulados (placa, IMU, motor, powerbank…). |

## Conexión de la placa y alto del brazo superior

El alto del brazo superior lo decide cómo se conecta la ESP32-C3, no la estructura. `mando_pinza.py` lo calcula solo (`HT`) según `CONEXION`:

| `CONEXION` | Debajo de la ESP32-C3 | Alto del brazo | Altura total |
|---|---|---|---|
| `dupont` (por defecto) | dupont rectos: pin 2,5 + funda 14 + curva 5,5 | **40 mm** | 162 |
| `perforada` (opción B) | tiras hembra sobre la perforada | **34 mm** | 156 |
| `acodado` | cables **soldados** a los pines, o fundas dupont hembra de 90° | **27 mm** | 149 |

- **Con dupont rectos no se puede bajar:** la funda de 14 mm mide lo mismo que el hueco que sobra.
- **Una tira de pines acodada normal no sirve** para la opción de 27 mm: los dupont saldrían por los lados de la placa y no caben en los 36 mm de ancho.
- Con 27 mm el mando pesa menos y queda más equilibrado. Su plano está en [fotos/plano_lateral_acodado.png](fotos/plano_lateral_acodado.png).

## Cómo se sujeta el powerbank

Se ata **como un paquete**, para que valga cualquier batería (de hasta unos 150 × 70 mm):

| Dirección | Qué la sujeta |
|---|---|
| Hacia abajo (que no se caiga) | Las cintas transversales |
| De lado | Las transversales y la cuna de dos labios |
| A lo largo (al girar la muñeca) | **La cinta longitudinal**, que abraza los dos extremos de la batería |

- **Cinta longitudinal:** dos anclajes centrados bajo el brazo, uno junto al pie y otro junto a la punta (x = −57 y 107).
  - **Cómo se pasa:** cada anclaje son dos ranuras con una barra de 8 × 10 mm entre ellas. La cinta sube por una, pasa por encima de la barra por un canal cerrado (no abre el interior) y baja por la otra, como en la hebilla de una mochila.
  - **La barra lleva dentro un tornillo de unión.** Cose las dos mitades de la barra y, si el plástico cediera, la cinta seguiría abrazando el acero.
  - **Centra la batería:** tira de los dos extremos a la vez, así que la batería queda centrada sea cual sea su largo.
  - **Paso de 26 mm:** es lo máximo que dejan las paredes del brazo. Con velcro de 20 mm, la cinta se puede correr ±3 mm para no tapar el puerto USB de la batería. Si coincide con el puerto, con un cable USB acodado la cinta pasa por encima de la clavija y además impide que se suelte.
- **Cintas transversales:** 3 túneles pasantes de 22 × 3,6 mm, simétricos respecto al centro del brazo (x = −20, 25 y 70), cada uno con su forro.
  - Batería de 120 mm o más: los dos de fuera (o los tres).
  - Batería corta: el del centro. Con la longitudinal forma una cruz y basta.
- **Cuna:** dos labios de 1,5 mm a ±10 mm, entre los dos anclajes. Las baterías planas apoyan en ellos y las cilíndricas quedan encajadas.
- **Cable:** sale por detrás, por el pie, **encima** del anclaje trasero y centrado como él (a 13–17 mm del fondo). Queda escondido bajo la muñeca, lejos de los dedos, y baja hasta la batería sin quedar pisado por la cinta.
- **Material:** velcro de doble cara de 20 mm (se ajusta y se reutiliza). Con bridas, la longitudinal necesita una de 370 mm o más, y se tiran cada vez que se cambia la batería.

| Por debajo: anclajes, túneles y labios | Con la batería atada | Anclaje: ranuras, barra y tuerca |
|---|---|---|
| ![](fotos/f9_bajo_sin_bateria.png) | ![](fotos/f10_bajo_con_bateria.png) | ![](fotos/f11_anclaje.png) |

## Resistencia del brazo inferior y los anclajes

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

- **Batería en reposo:** todo es 10 veces menor. No hay fluencia (creep) apreciable.
- **Torsión y flexión de lado:** se han calculado como si las dos mitades pudieran deslizar entre sí, que es el peor caso. Los tornillos y el machihembrado lo impiden.
- **Si la barra de un anclaje se rompiera:** el tornillo M3 sigue sujetando la cinta (margen 1,1× en inoxidable A2-70 y 1,5× en acero 8.8 a 10 g; sobrado a 1 g). La batería no se cae.
- **El cálculo supone las barras macizas:** por eso hay que imprimir con 4 paredes (ver [Piezas e impresión](#piezas-e-impresión)).

**Prueba antes de usarlo:** cogido por el mango, colgar 2 kg (una botella de agua atada como la batería) durante 1 minuto. Equivale a la batería de 400 g sacudida a 5 g. Después, sacudirlo fuerte. No debe crujir ni abrirse la junta.

## Tornillos de la junta

Son 8 M3 que cosen las dos mitades, más el eje del gatillo:
- **Brazo superior:** cola, detrás de la placa y punta.
- **Mango:** delante abajo y detrás arriba.
- **Brazo inferior:** uno en medio, entre los túneles, y los del pie y la punta dentro de las barras de los anclajes de la cinta.

**Por qué no menos:** el machihembrado alinea las mitades, pero no impide que se abran. Por encima de unos 100–120 mm de junta sin tornillo, la junta se abre con el uso. Además, el motor y la placa ocupan los huecos donde se podrían poner menos tornillos más separados.

## Interior

- **ESP32-C3 del laboratorio, sin placa de expansión**, con dos formas de montarla (soportes intercambiables):
  - **A (`soporte_placa_dupont`):** la placa con sus pines hacia abajo y los cables dupont pinchados directamente. Se apoya por los dos extremos (USB y antena) y quedan 22 mm libres debajo para las fundas y la curva de los cables.
  - **B (`soporte_placa_perforada`):** una perforada recortada a 46 × 30 con los cables soldados y dos tiras de pines hembra donde se pincha la ESP32-C3. Va atornillada con 4 × M2 a separadores de 4 mm.
- **Ventana del LED sin pegamento:** el visor transparente (36 × 20 × 1,5) queda preso en una ranura entre las dos mitades. Hueco visto de 30 × 12, que cubre la placa por el centro.
- **IMU girada 90°:** la GY-521 tiene los 8 pines en un lado largo y acodados en el plano de la placa, y sus dupont necesitan unos 20 mm en ese plano. Por eso va con el lado largo a lo ancho y los pines **hacia atrás**, mirando a la ESP32, con los dupont tumbados hacia la placa.
  - ⚠ **Firmware:** la flecha X de la IMU queda hacia un lado. Al leerla hay que **intercambiar pitch y roll** y revisar el signo; el yaw no cambia.
- **Motor de vibración:** a la pared izquierda del mango. Su conector de 3 pines sale hacia arriba, a lo largo del mango, sin tocar el gatillo.
- **Mango ergonómico** (idea de los mangos FAB Defense AG-43/AG-44): hendiduras para el corazón y el anular, abultamiento para la palma, apoyo de 12 mm por detrás para el pliegue entre pulgar e índice y base que se ensancha. Las caras laterales se imprimen contra la placa PEI texturizada y salen rugosas, así que agarran bien.
- **Mango inclinado 15°** (`TILT`), como el de una pistola: la muñeca queda recta al apuntar.
- **Anclajes de brida para los cables:** 2 en el brazo superior, 1 en el mango y 2 para el motor.

## Medidas de los componentes (buscadas en las fichas)

| Componente | Medida usada | Fuente |
|---|---|---|
| ESP32-C3-DevKitM-1 y clones | 48,26 × 25,4 × 1,6; 2 × 15 pines a 2,54, filas a 22,86; micro-USB | Espressif / Ai-Thinker ESP-C3-M1-Kit |
| MPU6050 GY-521 | ~21 × 16 × 1,6; 2 agujeros Ø3 | fichas de vendedores (≈20,5 × 15,5 – 21 × 16) |
| KW11-3Z | cuerpo 12,8 × 5,8 × 6,5; agujeros Ø2 a 6,5 | hojas de datos de microinterruptores 12,8 × 5,8 |
| Módulo de vibración | envolvente 35 × 25 × 8 (los habituales miden 30 × 22) | DFRobot DFR0440 y similares |
| Dupont hembra | funda 2,54 × 2,54 × 14 | estándar |

**Comprobad antes de imprimir** (son los parámetros de arriba de `mando_pinza.py`):
- que la ESP32-C3 del laboratorio sea una DevKitM-1 o similar de 48 × 25,4 (`PCB_L`, `PCB_W`). Si es otra, basta con cambiar esas dos medidas;
- la posición del LED (`LED_DX`): la ventana ya cubre ±15 mm alrededor del centro de la placa;
- la separación de los agujeros de la IMU (`IMU_HOLE`).

## Comprobado en el modelo

- **Choques (`comprobar.py`):** ninguno entre las piezas ni con los componentes simulados (ESP32-C3, LED, micro-USB y su clavija, pines y fundas dupont o la perforada, IMU con sus dupont, los dos KW11, el motor, el powerbank y las cintas).
  - Incluye un cubo de control que **tiene** que chocar, y choca: confirma que el método detecta los choques de verdad.
  - Se detiene si una malla no se puede cruzar, en vez de darla por buena.
- **Holguras mínimas:** placa a las carcasas 2,9 mm; módulo al pisador 0,6 mm; dupont al soporte 0,5 mm.
- **Gatillo:** gira libre unos 7° hasta el soporte del KW11 (tope trasero). No pasa del reposo (tope delantero).
- **Impresión:** todas las piezas son estancas y caben en 2 camas de 256 × 256.
- **Peso:** el centro de gravedad cae entre los dedos, a ~40 mm por delante del eje del mango.

## Piezas e impresión

PLA negro, capa de 0,2, **4 paredes**, relleno del 15 %, **sin soportes**. Las 4 paredes hacen que las barras de los anclajes salgan macizas, como supone el cálculo de resistencia.

| Pieza | Cama | Cómo va en la cama |
|---|---|---|
| `carcasa_izquierda` | 1 | tumbada sobre la cara exterior |
| `carcasa_derecha` | 2 | tumbada sobre la cara exterior (la lengüeta del machihembrado hacia arriba) |
| `soporte_placa_dupont` **o** `soporte_placa_perforada` | 2 | plano |
| `placa_imu`, `boton` | 2 | planos |
| `gatillo` | 2 | de pie sobre su cara trasera |
| `visor_led` | 2 | plano (mejor de metacrilato de 1,5 mm cortado; si se imprime, en PETG o PLA natural) |

![Camas](fotos/camas.png)

Por mando: 2 camas, unas **7 h** y ~200 g de PLA (orientativo; Bambu Studio da la cifra exacta). Si Bambu Studio avisa de voladizos, son los puentes de los túneles y los rebajes: **no activéis los soportes**.

Conviene imprimir primero **solo la carcasa derecha** (cama 2) y probar que encajan la placa, la IMU, el gatillo y el KW11 antes de imprimir el resto.

## Tornillería y material (por mando)

| Qué | Cant. | Dónde |
|---|---|---|
| M3 × 30 + tuerca | 9 | 8 para unir las carcasas y 1 de eje del gatillo (cabeza a la izquierda, tuerca a la derecha) |
| M2 × 10 autorroscante | 4 | los dos KW11 |
| M2 × 8 autorroscante | 4 | perforada a su soporte (solo opción B; taladrar las esquinas a Ø2,2) |
| M2,5 × 6 autorroscante | 2 | IMU a su placa |
| Bridas de 2,5–3,6 mm | 5 | 2 para el motor y 3 para los cables |
| Velcro de doble cara de 20 mm | ~40 cm + 2 × ~25 cm | cinta longitudinal y transversales del powerbank |
| Metacrilato 36 × 20 × 1,5 | 1 | visor del LED |
| Cable USB-A a micro-USB corto y fino (~30 cm) | 1 | powerbank → placa |

## Montaje

1. **IMU:** atornillarla a `placa_imu` (2 × M2,5), con el chip hacia arriba y los pines hacia atrás (hacia la ESP32).
2. **KW11 del gatillo:** al soporte de la carcasa derecha, con la patilla hacia delante (2 × M2). **KW11 del botón:** al soporte de la carcasa izquierda, con la patilla hacia arriba.
3. **Motor:** a la pared izquierda del mango con 2 bridas.
4. **Placa:**
   - **Opción A:** meter la ESP32-C3 inclinada por el lado del USB en `soporte_placa_dupont` y bajarla sobre la repisa del lado de la antena. Pinchar los dupont.
   - **Opción B:** atornillar la perforada a su soporte y pinchar la ESP32-C3 en las tiras hembra.
5. Colocar en la carcasa derecha el soporte de la placa y la placa de la IMU en sus ranuras, el gatillo en su eje, el botón y el visor en su ranura.
6. Recoger los cables con bridas en sus anclajes. El cable USB baja por la parte trasera del mango y sale por el pie.
7. Cerrar con la carcasa izquierda (el machihembrado centra las mitades) y poner los 9 M3 × 30.
8. **Powerbank:** pasar la cinta longitudinal por los dos anclajes y las transversales por los túneles que toquen según su largo; apoyarlo en los labios y apretar.

**Para la demo:** se desmonta quitando los 8 tornillos de la junta. La placa sale sin herramientas y sin pegamento.

## Pines

| Elemento | Pin |
|---|---|
| Gatillo | 4 |
| Botón A (pulgar) | 3 |
| Motor | 5 |
| IMU SDA / SCL | 6 / 7 |
| LED de la placa | 8 |

## Regenerar

```bash
pip install cadquery trimesh shapely matplotlib pymeshfix manifold3d networkx
python mando_pinza.py   # step/, stl/ y stl_montaje/
python comprobar.py     # choques entre piezas y componentes
python resistencia.py   # resistencia del brazo inferior y los anclajes
python plano.py         # fotos/plano_lateral.png
python camas.py         # camas/ y fotos/camas.png
# brazo superior de 27 mm (cables soldados): CONEXION=acodado (PowerShell: $env:CONEXION="acodado")
```
