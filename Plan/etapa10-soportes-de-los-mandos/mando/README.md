# Mando genérico "barra" (cazador y pájaro)

Los dos mandos son iguales. En vertical, con una mano, la punta apunta (cazador). De lado, con las dos manos, se inclina (pájaro y otros juegos).

| Todo montado | Por debajo (gatillo y tornillos) |
|---|---|
| ![](fotos/1_conjunto.png) | ![](fotos/2_debajo_gatillo.png) |
| **Abierto** | **Despiece** |
| ![](fotos/3_abierto.png) | ![](fotos/4_despiece.png) |

## Archivos
- `mando.scad`: el modelo paramétrico en OpenSCAD. Todas las medidas están arriba del archivo.
- `stl/`: las piezas listas para imprimir, ya orientadas.

| Pieza | Cuántas por mando | Notas |
|---|---|---|
| `inferior.stl` | 1 | Lleva la IMU, la placa, el gatillo, el motor y el powerbank |
| `superior.stl` | 1 | La tapa de arriba, con los 3 botones y la ventana del LED |
| `tapa.stl` | 1 | Tapón trasero a presión, con un agujero para el cable USB |
| `boton.stl` | 3 | Botones A, 1 y 2 |
| `gatillo.stl` | 1 | |

Imprimir en PLA, capa de 0,2 mm, relleno del 15-20 %, sin soportes (las caras planas van a la cama). Para dos mandos, todo ×2.

## Montaje: todo se desmonta y se fija sin pegamento
- **Las dos mitades se unen con 6 tornillos M3 × 16** (autorroscantes), por debajo. Un labio interior las centra.
- **ESP32-C3:** encaja a presión ("clic") entre 4 pestañas, apoyada en los extremos. Sale tirando de las pestañas hacia fuera, así que se puede llevar al laboratorio y devolverla.
- **IMU:** 2 tornillos M2,5 en sus agujeros, plana y con el chip hacia arriba. Soldar los cables directos, sin pines.
- **Gatillo y botones:** microinterruptores KW11-3Z, cada uno con 2 tornillos M2 a una costilla.
- **Motor:** 2 bridas pequeñas a la pared.
- **Alimentación, a elegir:**
  - Powerbank de pintalabios (Ø23 × 92 mm) dentro, en su hueco, con un cable USB-C corto hasta la placa. Se cambia quitando el tapón trasero.
  - Cable USB al PC o a cualquier powerbank, sacado por el agujero del tapón. El hueco del powerbank queda vacío.

## Pines (todos los botones a GND con `INPUT_PULLUP`)
| Elemento | Pin |
|---|---|
| Gatillo (abajo) | 4 |
| Botón A (arriba, delante) | 3 |
| Botón 1 | 0 |
| Botón 2 | 1 |
| Motor | 5 |
| IMU SDA / SCL | 6 / 7 |
| LED de la placa | 8 |

## ⚠️ Antes de imprimir: medir
Las medidas marcadas con `[MEDIR]` en `mando.scad` son estimaciones: placa, IMU, powerbank, motor y altura de los pines.

Para cambiar una:
1. Cambiar el número en `mando.scad`.
2. Volver a generar los STL. Por ejemplo, para el cuerpo de abajo:

```powershell
& "C:\Program Files\OpenSCAD\openscad.com" -o stl/inferior.stl -D 'pieza="inferior"' mando.scad
```

Conviene imprimir primero **solo `inferior.stl`** y comprobar que encajan la placa y la IMU.

> **Pendiente de decidir:** el diseño supone un powerbank de pintalabios (cilíndrico, con una 18650 dentro). Los nuestros son rectangulares (~14 × 7 × 1,5 cm) y no caben dentro. Opciones: (1) powerbank fuera, con el cable por el tapón, y el mando más corto; (2) una bandeja con clip debajo del mando; (3) comprar dos de pintalabios.

Medidas del mando con los valores actuales: **217 × 36 × 32 mm**. Lo que más alarga el mando es el powerbank; si se usa uno más corto, el mando sale más corto.
