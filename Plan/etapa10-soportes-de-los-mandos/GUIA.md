# Etapa 10 — Soportes de los mandos

> **Estado: BORRADOR SIN TERMINAR ⚠️** — Falta el código y la guía detallada.
> Hay que revisarla y completarla **cuando se cierre la etapa 3 (cuando se tengan los componentes reales)**, porque depende de sus resultados.

**Diseño 🟢 (ya) · montaje 🔴 (cuando lleguen los sensores).** Opciones detalladas en [Plan.md](../Plan.md#soportes-de-los-mandos).

## Decisión (10/12/2026): dos mandos iguales tipo "barra", impresos en 3D
Inspirado en la idea de un mando alargado que sirve de dos formas (diseño propio, sin copiar ninguno comercial):
- **En vertical, con una mano:** la punta apunta (cazador), con el índice en el gatillo de abajo.
- **De lado, con las dos manos:** se inclina (pájaro y juegos futuros), con los pulgares en los botones 1 y 2.
- Cualquiera de los dos mandos puede hacer de cazador o de pájaro.

Modelo, STL, fotos, montaje y pines: **[mando/README.md](mando/README.md)**.

Requisitos que cumple:
- La placa ESP32-C3 encaja a presión y sale sin herramientas, para devolverla al laboratorio.
- La IMU, los interruptores y el motor van atornillados o con bridas.
- Las dos mitades se unen con tornillos.
- Funciona con el powerbank dentro (se cambia quitando el tapón) o con un cable USB que sale por el tapón.

Pendiente de código (no hace falta para imprimir ni soldar):
- **Orientación libre:** hoy se usan ángulos de Euler (yaw/pitch/roll). En vertical, el pitch está cerca de ±90° y ahí los ángulos de Euler fallan, el mismo problema que el de la recarga. Al recentrar (mantener el gatillo 2 s), el mando debería guardar el **cuaternión actual como referencia** y calcular los ángulos relativos a él. Así se puede recentrar en cualquier postura, vertical o de lado, y los ejes salen bien sin elegir el modo a mano.
- **Turbo del pájaro:** pasarlo del gatillo (pin 4) al botón 2 (pin 1), que de lado queda bajo el pulgar. Leer los botones nuevos y ponerlos en los bits de `botones`.
- Recalibrar los offsets de la IMU con la IMU ya montada en el mando.

Pendiente de decidir: **el powerbank**. Los nuestros son rectangulares y no caben en la barra (ver [mando/README.md](mando/README.md)).

## Tareas previstas
- [x] Elegir: **impresión 3D**, dos mandos iguales tipo barra
- [ ] Medir el powerbank, la placa y los módulos MPU6050
- [x] Diseñar y guardar los `.stl` ([mando/](mando/), OpenSCAD, con medidas estimadas)
- [ ] Ajustar las medidas `[MEDIR]`, imprimir `inferior.stl` de prueba y comprobar los encajes
- [ ] Montar: IMU rígida y bien orientada, motor lejos de la IMU, USB y botón accesibles, LED visible

## Terminada cuando
Los dos mandos se cogen con la mano, el sensor no se mueve dentro del soporte y se pueden reprogramar sin desmontarlos.
