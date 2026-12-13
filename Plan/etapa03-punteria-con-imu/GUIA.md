# Etapa 3 — Prototipo de puntería con IMU (MPU6050) + gatillo + vibración

> **Estado:** código completo ✅ · compilado para ESP32-C3 ✅ · pruebas en placa ✅ (cazador y pájaro, 12/12; IMU del pájaro recalibrada ya soldada el 13/12, PR #17). Queda revisar el `WHO_AM_I` del cazador (da `0x00` a ratos: soldaduras SDA/SCL).
> **Necesita los componentes 🔴** (ya han llegado). Es el **mayor riesgo técnico** del proyecto.

Objetivo: comprobar que con el **MPU6050** se sabe hacia dónde apunta la mano con precisión y poca deriva,
y dejar funcionando el **gatillo** y el **motor de vibración**. Al final, los dos mandos reales mueven
el cursor y el avión en la página de la base (la de la prueba 09 de la etapa 2).

| # | Prueba | Qué valida | Placas | Estado |
|---|---|---|---|---|
| 01 | [Escáner I2C](#01--escáner-i2c) | Cableado de la IMU y qué chip es de verdad (copias) | 1 por IMU | ✅ |
| 02 | [Lectura con DMP](#02--lectura-con-dmp-calibración-y-deriva) | Ángulos estables, calibración guardada, **deriva del yaw**, efecto del motor | 1 por mando | ✅ |
| 03 | [Vibración + gatillo](#03--motor-de-vibración--gatillo) | Cableado del motor y del microinterruptor, patrones de vibración | 1 por mando | ✅ |
| 04 | [Mando real → base → web](#04--mando-real--base--web) | La mano mueve el cursor (cazador) y el avión (pájaro) en la página de la base | 3 | ✅ |

Orden: **montar un mando completo** (conexionado) → 01 → 02 (con su calibración `a`) → 03 → montar el segundo mando → 01, 02, 03 → **04**.

---

## Material
| Nodo | Lleva |
|---|---|
| **Cazador** | ESP32-C3 + MPU6050 (GY-521) + módulo de vibración + microinterruptor (gatillo) |
| **Pájaro** | ESP32-C3 + MPU6050 (GY-521) + módulo de vibración + microinterruptor (turbo) |
| **Base** | ESP32-C3 sola, por USB al PC (nada que conectar) |

Habéis comprado **3 IMU y 3 motores**: el tercero de cada uno es **de repuesto** (por si uno se estropea al soldar).
La base no necesita ninguno.

---

## Conexionado (igual en los dos mandos)

> ⚠️ **Haced todas las conexiones con la placa DESCONECTADA del USB** (y sin powerbank). Revisad antes de enchufar.

| Componente | Pin del módulo | → ESP32-C3 | Notas |
|---|---|---|---|
| **MPU6050 (GY-521)** | VCC | **3V3** | El módulo lleva regulador; a 3V3 funciona |
| | GND | **GND** | |
| | SDA | **GPIO6** | |
| | SCL | **GPIO7** | |
| | XDA, XCL, AD0, INT | *sin conectar* | AD0 sin conectar = dirección `0x68` |
| **Módulo de vibración** | VCC (+) | **3V3** | El motor es de ~3 V |
| | GND (−) | **GND** | |
| | IN (S / SIG) | **GPIO5** | |
| **Microinterruptor KW11** | **COM** | **GND** | Pata común |
| | **NO** | **GPIO4** | Normalmente abierto. En el código: `INPUT_PULLUP` (sin resistencia) |
| | NC | *sin conectar* | |
| **LED RGB** | — | GPIO8 | Ya está en la placa, no se conecta nada |

```
            ESP32-C3                     GY-521 (MPU6050)
         ┌───────────┐                 ┌──────────────┐
         │       3V3 ├──────┬──────────┤ VCC          │
         │       GND ├────┬─┼──────────┤ GND          │
         │     GPIO6 ├────┼─┼──────────┤ SDA          │
         │     GPIO7 ├────┼─┼──────────┤ SCL          │
         │           │    │ │          └──────────────┘
         │           │    │ │          Módulo vibración
         │           │    │ └──────────┤ VCC          │
         │           │    ├────────────┤ GND          │
         │     GPIO5 ├────┼────────────┤ IN           │
         │           │    │            └──────────────┘
         │           │    │            Microinterruptor
         │           │    └────────────┤ COM          │
         │     GPIO4 ├─────────────────┤ NO           │
         └───────────┘                 └──────────────┘
```

**Por qué esos pines** (la C3 tiene pocos libres):
- **No usar** GPIO8 (LED RGB) ni GPIO9 (BOOT): son los I2C "por defecto" de la C3, por eso se usa `Wire.begin(6, 7)`.
- **No usar** GPIO2, 8 y 9 (arranque), 12-17 (flash), 18-19 (USB) ni 20-21 (puerto serie).
- Quedan libres 0, 1, 3, 4, 5, 6, 7 y 10. Si vuestra placa no tiene alguno de los elegidos, cambiad la constante `PIN_...` al principio de cada sketch.
- **Comprobad la serigrafía de vuestra placa** antes de soldar: el orden de los pines cambia entre modelos.

**⚠️ Para no romper nada**
- **El motor NUNCA directo a un GPIO**: siempre a través del módulo (lleva transistor y diodo). Un GPIO da ~20 mA y el motor pide ~60-100 mA.
- **No conectéis el 5V del USB al pin 3V3** ni la IMU a 5 V "a ojo" sin mirar el módulo. Con 3V3 en todo no hay riesgo.
- Si al vibrar el motor **la placa se reinicia**, el motor tira demasiado del 3V3: pasad el VCC del módulo de vibración al pin **5V** de la placa (el IN sigue en GPIO5; funciona igual con 3,3 V de lógica). Anotadlo.
- Soldad con cuidado: el GY-521 es pequeño y un puente entre SDA y SCL hace que no aparezca en el escáner.
- Cables cortos (< 15-20 cm) para el I2C.

---

## Preparación (una sola vez)
1. Todo lo de la [preparación de la etapa 2](../etapa02-validacion-de-tecnologias/GUIA.md#preparación-una-sola-vez) (Arduino IDE, placa *ESP32C3 Dev Module*, *USB CDC On Boot*, BOOT si falla la subida).
2. **Librería:** Gestor de librerías → buscad **`MPU6050`** → instalad la de **Electronic Cats** (probada con la 1.4.5).
   No instaléis otras con el mismo nombre (Adafruit, tockn…): tienen otras funciones.
3. Para la prueba 04: las librerías de la prueba 09 (ESP32Async *ESP Async WebServer* y *Async TCP*, y `PubSubClient`) y el **hotspot**.
4. **Marcad cada IMU**: **C** = cazador → es la que lleva la **correa negra**; **P** = pájaro (la otra). La calibración es **de la IMU, no del ESP32**: sus offsets van escritos en el código (tabla `OFFSETS_IMU`), así que se puede usar **cualquier ESP32-C3** del laboratorio en cada clase. Lo que no se puede es intercambiar las IMUs entre mandos.

---

## 01 · Escáner I2C
**Carpeta:** `01_escaner_i2c/EscanerI2C/` · **Placas:** 1 (repetir con cada IMU, también la de repuesto) · **Sin librerías**

**Qué hace:** busca dispositivos en el bus I2C, lee el registro `WHO_AM_I` para saber qué chip es de verdad y
muestra la aceleración en *g*.

**Pasos**
1. Conectad la IMU (tabla de arriba) y subid `EscanerI2C.ino`. Monitor serie a **115200**.
2. Cada 2 s debe salir algo así:
   ```
   --- Buscando dispositivos I2C ---
     Encontrado en 0x68  (IMU con AD0 a GND o sin conectar)
       WHO_AM_I = 0x68 -> MPU6050 (auténtico)
       Acel: x=+0.01  y=-0.02  z=+1.00 g   |a|=1.00 g   temp=24.3 ºC
   ```
3. Con la placa **quieta y plana**: `z ≈ +1` y `|a| ≈ 1`. **Inclinadla**: tiene que cambiar `x` o `y` y `|a|` seguir ≈ 1.
4. **Apuntad el `WHO_AM_I` de cada IMU** en la tabla de resultados.

**✅ Superada si:** aparece en `0x68`, `|a| ≈ 1 g` quieta y los valores cambian al moverla.

**Problemas típicos**
- *"Nada":* VCC/GND mal, SDA y SCL cambiados (intercambiadlos), soldadura fría o pin equivocado en la placa.
- *Aparece en `0x69`:* AD0 está a 3,3 V. Dejadlo sin conectar (o cambiad la dirección en el código).
- *`WHO_AM_I` = `0x70` u otro:* es un MPU6500 o una copia. Seguid con la 02: si el DMP arranca, sirve.
- *`|a|` muy lejos de 1 g:* sensor dañado → usad la IMU de repuesto.

---

## 02 · Lectura con DMP, calibración y deriva
**Carpeta:** `02_lectura_dmp/LecturaDMP/` · **Placas:** cada mando, con su IMU · **Librería:** MPU6050 (Electronic Cats)

**Qué hace:** el **DMP** (un procesador dentro del MPU6050) fusiona acelerómetro y giroscopio y da la
orientación (cuaternión → yaw / pitch / roll) a 100 Hz. Al calibrar, el sketch **imprime una línea con los
offsets de esa IMU** para copiarla en la tabla `OFFSETS_IMU` del código (de este sketch, de `MandoIMU` y del
firmware final). **No se guarda nada en el ESP32**: los offsets son de la IMU, y la IMU es siempre la misma.

```cpp
#define IMU_CONECTADA 0      // 0 = sin calibrar, 1 = IMU "C" (cazador), 2 = IMU "P" (pájaro)
const int16_t OFFSETS_IMU[3][6] = {
  {     0,     0,    0,  0,  0,  0 },   // 0
  { -1054, -1939, 3384, 79, 27, 34 },   // 1 = cazador (ya calibrada)
  { -1138, -5513, 2814,  8, -48, 28 },   // 2 = pájaro (recalibrada ya soldada, 2026-12-13)
};
```

| Orden | Qué hace |
|---|---|
| `a` | **Calibración completa**: placa sobre una mesa **plana**, chip hacia arriba, quieta. Imprime la línea `{ ... },` para copiar |
| `g` | Recalibrar solo el giroscopio (quieta, en cualquier posición). Se hace sola en cada arranque |
| `z` | Recentrar: el punto actual pasa a ser yaw = 0, pitch = 0 |
| `d` | Empezar / terminar la **medida de deriva** |
| `v` | Motor de vibración ON / OFF |
| `s` | Silenciar / reanudar los ángulos |

**Pasos**
1. **Calibración (una sola vez por IMU):** con `IMU_CONECTADA 0`, subid `LecturaDMP.ino`. Dejad la placa **plana, con el
   chip del GY-521 hacia arriba y quieta**; esperad ~15 s, escribid `a` + Enter y no la toquéis (~10 s). Sale:
   ```
   ========== OFFSETS DE ESTA IMU: copiad esta línea en OFFSETS_IMU ==========
     { -1054, -1939, 3384, 79, 27, 34 },
   ```
2. **Copiad esa línea** en la fila de su IMU (1 = C, 2 = P) de `OFFSETS_IMU`, **en `LecturaDMP.ino` y en `MandoIMU.ino`**, y subidlo a git.
   Comprobación: poned `IMU_CONECTADA` a esa IMU, subid otra vez y pulsad RST → `Offsets de la IMU ... aplicados`, y con la
   placa plana pitch y roll en **±0,5°**.
3. **Ver los ángulos:** cerrad el monitor y abrid *Herramientas → Serial Plotter* (115200). Saldrán 3 líneas: yaw, pitch y roll.
   - Girad la placa a izquierda/derecha → cambia **yaw**. Arriba/abajo → **pitch**. Inclinadla a los lados → **roll**.
   - Girad 90° (contra el borde de la mesa, por ejemplo) → debe marcar ~90°.
   - Moved rápido y volved a la posición inicial → los ángulos deben volver a lo de antes (sin "quedarse" desviados).
4. **Recentrar:** apuntad a algo, `z`: yaw y pitch pasan a 0.
5. **Asentamiento:** fijaos en los **primeros 10-15 s** tras arrancar: el yaw del DMP se mueve aunque la placa esté quieta.
   Anotad cuánto tarda en quedarse quieto (la prueba 04 espera `ESTABILIZAR_MS` = 10 s antes de recentrar).
6. **Deriva (la medida importante):** dejad la placa **quieta**, esperad 15 s desde el arranque, escribid `d`.
   Cada 30 s sale `[deriva] t = ... min   desvío del yaw = ...   ->  ... °/min`. Dejadlo **10 min** y escribid `d` otra vez.
   **Apuntad los °/min**. Repetid con el otro mando.
7. **Efecto del motor:** con la placa quieta, `v` (motor ON) durante 30 s mirando el Trazador, y `v` otra vez.
   Anotad si los ángulos tiemblan o se desvían. Repetidlo con el motor pegado a la IMU y separado unos cm.

**✅ Superada si:**
- Los ángulos siguen a la mano sin saltos raros y vuelven a su sitio.
- **Deriva del yaw ≲ 2-3 °/min** con la placa quieta → en una partida de 60 s son ≲ 2-3°, que se corrigen con el recentrado.
- El motor no mueve los ángulos más de 1-2° (si los mueve: separarlo de la IMU en el soporte, etapa 10).

**Problemas típicos**
- *`Error iniciando el DMP (código 1/2)`:* I2C inestable (cables largos, soldadura) o copia sin DMP. Probad la IMU de repuesto.
- *El yaw no para de girar:* la calibración `g` se hizo moviendo la placa; pulsad RST y dejadla quieta al arrancar.
- *Pitch o roll con un error fijo de varios grados estando plana:* repetid `a` sobre una mesa bien plana.
- *Pitch "se vuelve loco" cerca de ±90°:* es normal con yaw/pitch/roll (bloqueo de cardán). En el juego no se apunta tan arriba.
- *El Trazador no muestra nada:* tiene que estar cerrado el monitor serie (y al revés).

---

## 03 · Motor de vibración + gatillo
**Carpeta:** `03_actuadores/PruebaActuadores/` · **Placas:** cada mando · **Sin librerías**

**Qué hace:** deja hechos los **patrones de vibración del juego** ([REGLAS.md](../etapa06-juego-web/REGLAS.md)) con
una **tarea FreeRTOS** (no bloquea el resto del programa) y lee el gatillo con antirrebote.
El motor va por **PWM** a 20 kHz, para poder hacer vibración "suave".

| Orden | Patrón | En el juego |
|---|---|---|
| `1` | corta (80 ms) | impacto en el cazador / turbo |
| `2` | larga (400 ms) | impacto en el pájaro |
| `3` | triple | pájaro muerto / fin |
| `4` | suave 2 s (35 %) | "te están apuntando" (pájaro) |
| `5` | dos cortas | cargador vacío |
| `c` | continua 10 s | prueba de alimentación |
| `i N` | intensidad máxima 0-255 | ajustar la fuerza |

**Pasos**
1. Subid `PruebaActuadores.ino`. Monitor a **115200** (con *Nueva línea* como fin de línea).
2. Escribid `1` … `5`: cada patrón se tiene que **notar distinto** en la mano.
3. Probad `i 150` y `4`: ¿se nota aún la suave? Buscad la intensidad mínima que se nota y apuntadla.
4. **`c` (10 s seguidos) con el mando en el powerbank** (no en el PC): la placa **no se debe reiniciar**.
5. **Gatillo:** pulsad 20 veces seguidas. Cada pulsación = una línea `[GATILLO] pulsado (#N ...)` y una vibración corta.
   Mantenedlo 1 s → `pulsación LARGA` y vibración larga. Mirad que el número de pulsaciones coincide con las que habéis hecho.

**✅ Superada si:** los 5 patrones se distinguen, 20 de 20 pulsaciones detectadas sin dobles, y 10 s de vibración sin reinicios en el powerbank.

**Problemas típicos**
- *No vibra:* IN en otro pin, o VCC/GND del módulo sin conectar. Probad `c` y medid con el polímetro en IN (≈3,3 V).
- *Vibra siempre:* el módulo es de lógica inversa (raro). Avisad: se cambia en el código.
- *Se reinicia al vibrar:* VCC del módulo al pin **5V** (ver *Conexionado*).
- *El gatillo no hace nada:* estáis usando la pata **NC** en lugar de **NO**, o la COM no va a GND.
- *Pulsaciones dobles:* subid `ANTIRREBOTE_MS` a 50.

---

## 04 · Mando real → base → web
**Carpeta:** `04_mando_imu/MandoIMU/` · **Placas:** 3 (base + cazador + pájaro) · **Librerías:** MPU6050 + las de la prueba 09

**Qué hace:** es el `MandoWeb` de la prueba 09 con la **orientación real**. La **base es la misma de la prueba 09**
(`etapa02-validacion-de-tecnologias/09_base_web/BaseWeb`), **sin cambios**: el cursor del cazador y el avión del
pájaro de su página se mueven ahora con la mano.

| LED del mando | Significa |
|---|---|
| 🟡 amarillo | Calibrando el giroscopio (¡quieto!) o esperando a que se asiente el DMP (10 s) |
| 🔵 azul | Buscando la base |
| 🟢 verde | Enviando a 50 Hz, recentrado |
| 🔴 rojo | La IMU no responde |

- **Gatillo:** pulsar = disparo (cazador) / turbo (pájaro) + vibración corta. **Mantener 2 s = recentrar** (apuntad antes al centro de la pantalla) + 2 vibraciones.
- Monitor serie: `z` recentrar, `g` recalibrar el giroscopio, `b` buscar la base.
- `#define SENSOR_SIMULADO 1` → funciona sin IMU (orientación falsa), por si una IMU falla y queréis seguir probando la radio.

**Pasos**
1. **Base:** como en la [prueba 09](../etapa02-validacion-de-tecnologias/GUIA.md#09--base-con-esp-now--web--mqtt-a-la-vez) (hotspot en 2,4 GHz, `secrets.h`, subir `BaseWeb.ino`, apuntar la IP).
2. **Cazador:** subid `MandoIMU.ino` con `#define ID_MANDO 1`. **Dejadlo quieto sobre la mesa al arrancar** (LED amarillo).
3. **Pájaro:** subidlo con `#define ID_MANDO 2` a la otra placa (después dejadlo en 1). También quieto al arrancar.
4. En el monitor de cada mando, cada 5 s: `5 s: 250 confirmados, 0 sin ACK | IMU ~100 lecturas/s | yaw ... pitch ... roll ...`.
5. Abrid `http://<IP de la base>/` en el PC. Tras los 10 s de estabilización (2 vibraciones, LED verde):
   - **Cazador:** apuntad a la pantalla y moved la mano → el **punto de mira** sigue a la mano (izquierda/derecha = yaw, arriba/abajo = pitch). Gatillo → destello.
   - **Pájaro:** inclinad la mano a los lados → el **avión se inclina**; hacia delante/atrás → sube y baja.
6. **Recentrado:** apuntad al centro de la pantalla y mantened el gatillo 2 s → el cursor vuelve al centro.
7. **Si un eje va al revés** (moveis a la derecha y el cursor va a la izquierda): cambiad `SIGNO_YAW`, `SIGNO_PITCH` o `SIGNO_ROLL` a `-1`
   en `MandoIMU.ino`. Apuntad qué signos hacen falta: dependen de cómo va la IMU en la mano (se fijan en la etapa 10, con el soporte).
8. **Prueba de partida:** jugad 60 s apuntando por la pantalla. Al final apuntad al centro y mirad cuántos grados se ha ido
   (sale en el monitor). Eso es la deriva real de una partida.
9. **Motor + IMU juntos:** disparad muchas veces seguidas: el cursor **no debe dar saltos** con cada vibración.

**✅ Superada si:** el cursor y el avión siguen a la mano con fluidez, el gatillo se ve en la página, tras 60 s de juego
el centro se ha ido ≲ 3-5°, y la vibración no hace saltar el cursor.

**Problemas típicos**
- *LED azul sin parar:* la base no está arrancada o no conectó a la WiFi (mirad su monitor).
- *El cursor se va solo hacia un lado:* el mando se movió durante la calibración del giroscopio. RST con el mando quieto, o `g`.
- *El cursor se mueve muy poco o demasiado:* es la escala de la página (`GRADOS_A_PIXELES = 8` en `pagina.h` de la base). Se ajusta en el juego (etapa 6); anotad qué os parece cómodo.
- *`IMU 0 lecturas/s`:* el DMP se ha colgado (I2C). Revisad cables y soldaduras.
- *Los ejes del pájaro están cambiados (inclinar = sube):* la IMU va girada 90° en la mano. Anotadlo para el soporte (etapa 10).

---

## Resultados (rellenar en el laboratorio)

| Dato | Cazador | Pájaro | Repuesto |
|---|---|---|---|
| `WHO_AM_I` (01) | `0x68` (MPU6050 auténtico) | | |
| Offsets en `OFFSETS_IMU` (02) | `{ -1054, -1939, 3384, 79, 27, 34 }` | | — |
| Tiempo de asentamiento del yaw (02) | con offsets: el yaw se mueve ±1° los primeros ~20 s (sin offsets: 9,5° en 15 s) | s | — |
| **Deriva del yaw**, 10 min quieto (02) | −0,32 °/min (4,9 min, antes de los offsets de acel.) | °/min | — |
| ¿El motor mueve los ángulos? (02) | | | — |
| Intensidad mínima que se nota (03) | /255 | /255 | — |
| ¿Reinicio con `c` en powerbank? (03) | | | — |
| Pulsaciones detectadas (03) | /20 | /20 | — |
| Signos necesarios (04) | yaw ±1, pitch ±1 | pitch ±1, roll ±1 | — |
| Desvío del centro tras 60 s de juego (04) | ° | — | — |
| Escala cómoda del cursor (04) | | | — |

**Problemas encontrados y soluciones:**
- *Cazador, IMU boca abajo* (pitch ≈ 163°, roll ≈ −179°, unos 25 s hasta estabilizarse): el chip miraba a la mesa.
  Se calibró con `a` con el chip hacia arriba; después pitch y roll se quedan en 0,0 ± 0,2° sobre la mesa.
- *Cazador, dos arranques con `WHO_AM_I = 0x00`* después de dar la vuelta a la placa: un dupont con falso contacto.
  En el mando final, los cables de la IMU van soldados.
- *Con el DMP a 100 paquetes/s y la deriva < 0,5 °/min*, el MPU6050 sobra para el cazador: < 0,5° por partida de 60 s.
- Encended los mandos **apoyados en la mesa**: así el DMP se estabiliza antes de que pasen los 10 s del recentrado automático (`ESTABILIZAR_MS`).

---

## Terminada cuando
Las 4 pruebas superadas con los dos mandos. Si la deriva del yaw del cazador fuera inaceptable incluso con
recentrado (≫ 5° por partida), **replantear antes de seguir** (opciones: recentrado automático más frecuente,
partidas más cortas o una IMU con magnetómetro).

**Lo que pasa a la etapa 4 (firmware común):** `leerOrientacion()`, la tabla `OFFSETS_IMU` (offsets por IMU en el código),
la tarea de vibración con sus patrones, el gatillo con antirrebote y los signos de cada mando.
