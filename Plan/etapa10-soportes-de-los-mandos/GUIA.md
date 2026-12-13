# Etapa 10 — Soportes de los mandos

> **Estado: BORRADOR SIN TERMINAR ⚠️** — Falta el código y la guía detallada.
> Hay que revisarla y completarla **cuando se cierre la etapa 3 (cuando se tengan los componentes reales)**, porque depende de sus resultados.

**Diseño 🟢 (ya) · montaje 🔴 (cuando lleguen los sensores).** Opciones detalladas en [Plan.md](../Plan.md#soportes-de-los-mandos).

## Decisión (13/12/2026): un único mando en U ("pinza"), impreso en 3D
Es el diseño definitivo y el único del proyecto: los dos mandos son iguales y cualquiera puede hacer de cazador o de pájaro (sustituye al mando "barra" del 10/12).
- **Forma:** una U tumbada. El mango es la base y los dos brazos salen hacia delante; la mano entra dentro de la U y el índice queda en el gatillo.
- **Brazo superior:** ESP32-C3 (LED arriba, bajo un visor), IMU en la punta y botón A bajo el pulgar.
- **Brazo inferior:** cualquier powerbank, atado en cruz con cintas de velcro que pasan por túneles y anclajes del propio brazo.

Modelo (CadQuery), STL, camas, fotos, resistencia, montaje y pines: **[mando/README.md](mando/README.md)**.

Requisitos que cumple:
- La placa ESP32-C3 encaja en su soporte y sale sin herramientas, para devolverla al laboratorio.
- La IMU, los interruptores y el motor van atornillados o con bridas.
- Las dos mitades se unen con 8 tornillos M3 (más el eje del gatillo).
- Vale para cualquier powerbank de hasta unos 150 × 70 mm; el cable USB sale por detrás, por el pie.

Pendiente de código (no hace falta para imprimir ni soldar):
- **IMU girada 90° en el mando:** al leerla hay que intercambiar pitch y roll y revisar el signo; el yaw no cambia (ver [mando/README.md](mando/README.md#interior)).
- Recalibrar los offsets de la IMU con la IMU ya montada en el mando.

## Tareas previstas
- [x] Elegir: **impresión 3D**, un único mando en U para los dos jugadores
- [ ] Medir la placa y los módulos MPU6050 (los parámetros a comprobar están en el README del mando)
- [x] Diseñar y guardar los `.stl` ([mando/](mando/), CadQuery, sin choques y con la resistencia calculada)
- [ ] Imprimir la carcasa derecha de prueba y comprobar los encajes
- [ ] Imprimir, montar y cablear los dos mandos; prueba de carga con 2 kg colgados

## Terminada cuando
Los dos mandos se cogen con la mano, el sensor no se mueve dentro del soporte y se pueden reprogramar sin desmontarlos.
