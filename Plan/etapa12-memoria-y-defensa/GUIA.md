# Etapa 12 — Memoria y defensa

> **Estado (13/12/2026):** memoria, manual y lista de ficheros escritos en borrador con todo lo implementado (incluida la etapa 13).
> Faltan los datos que aún no existen (marcas ⬜ de la memoria), pasarla a PDF al final, ensayar la defensa y el vídeo de respaldo. Lista única de pendientes: [README](../../README.md#pendiente-para-la-entrega-2012).

| Documento | Estado |
|---|---|
| [MEMORIA.md](MEMORIA.md) | Borrador completo. Faltan: integrantes y fecha, foto y esquema del conexionado, soportes (etapa 10), deriva del pájaro, resultados de integración y robustez (etapa 11: G, I) y conclusiones de la demo |
| [MANUAL-USUARIO.md](MANUAL-USUARIO.md) | Completo (revisarlo tras jugar con las placas) |
| [FICHEROS.md](FICHEROS.md) | Completo salvo los `.stl` (se añaden cuando se impriman los soportes) |

Se escriben en Markdown para que el grupo los edite y se vean en GitHub (los diagramas Mermaid se dibujan solos).

### Pasar la memoria a PDF
```powershell
pip install markdown
python generar_pdf.py
```
Genera `Memoria_G16.pdf` en esta carpeta: portada, la memoria y, como anexos, el manual de usuario y la lista de ficheros.
Usa Edge (viene con Windows) y necesita Internet para dibujar el diagrama. Las marcas ⬜ salen como etiquetas naranjas «pendiente».
Cada vez que se rellenen datos en los `.md`, se vuelve a ejecutar. El PDF no se sube al repositorio (se genera).

### Presentación de la defensa
15 diapositivas en Claude (se descargan como PowerPoint o PDF): portada, el juego, objetivos, arquitectura, «la ESP32 base es la consola»,
hardware, FreeRTOS, comunicaciones, robustez, Node-RED/Telegram, FOTA, resultados, demo, conclusiones y preguntas.
**El guion va en las notas del orador de cada diapositiva**, con `[Ponente N]` para repartir quién cuenta qué y las preguntas que pueden caer.
Lo que hay entre corchetes (integrantes, fecha, resultados de robustez y de la demo) se rellena cuando se terminen las pruebas de la etapa 11.

## Entregables (según el enunciado)
- [ ] Memoria PDF ([borrador](MEMORIA.md)): introducción y objetivos, diseño HW (esquema y pines), diseño SW (diagramas, FreeRTOS, técnicas de robustez, librerías), resultados (incluida la latencia de la etapa 2), conclusiones. Falta:
  - [ ] Integrantes y fecha (portada).
  - [ ] Foto de los mandos montados y esquema del conexionado.
  - [ ] Soportes (etapa 10): diseño, material y `.stl`.
  - [ ] Datos del pájaro (deriva del yaw; el resto ya está).
  - [ ] Resultados de integración y robustez (etapa 11: bloques G e I).
  - [ ] Conclusiones de la integración y de la demo.
  - [ ] Generar el PDF (`python generar_pdf.py`) al final.
- [x] **Manual de usuario** ([MANUAL-USUARIO.md](MANUAL-USUARIO.md))
- [x] Lista y descripción de ficheros ([FICHEROS.md](FICHEROS.md)): `.ino`, flujos Node-RED `.json`, diseños 3D `.stl`
- [ ] Presentación: rellenar con los datos finales (integrantes, fecha, resultados)
- [ ] Vídeo de respaldo de la demo (por si algo falla el día de la defensa; es el del bloque I de la etapa 11)
- [ ] Ensayo de la defensa (presentación y guion hechos; falta repartir los ponentes y ensayar)

## Preparar el día de la defensa
- [ ] **Decidir qué Node-RED se usa:** el Docker de Iván (puerto 1880, `iot-docker-nodered-1`) o el online de David. **Solo uno puede tener el token del bot de Telegram** (si no, respuestas dobles).
- [ ] **Poner la clave de Groq** en ese Node-RED (nodo «Groq: chat/completions»); en la demo del bot, preguntas de datos sencillas.
- [ ] **La red WiFi** de la sala (2,4 GHz, sin portal cautivo): la misma en las 3 placas (`secrets.h`) y en el PC.
- [ ] **Servidor FOTA** con una versión nueva (`python preparar_version.py 6` en `Plan/etapa09-fota/servidor/`) si se hace la demo de FOTA.

## Terminada cuando
Memoria entregada y defensa ensayada.
