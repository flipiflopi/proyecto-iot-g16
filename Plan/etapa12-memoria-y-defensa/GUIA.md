# Etapa 12 — Memoria y defensa

> **Estado:** memoria, manual y lista de ficheros escritos en borrador (10/12/2026) con todo lo implementado.
> Faltan los datos de las pruebas con las placas (marcas ⬜) y pasarla a PDF al final.

| Documento | Estado |
|---|---|
| [MEMORIA.md](MEMORIA.md) | Borrador completo. Faltan: integrantes, resultados de la etapa 11, datos del pájaro (etapa 3), fotos, soportes |
| [MANUAL-USUARIO.md](MANUAL-USUARIO.md) | Completo (revisarlo tras jugar con las placas) |
| [FICHEROS.md](FICHEROS.md) | Completo salvo los `.stl` |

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
Lo que hay entre corchetes (integrantes, fecha, resultados de la etapa 11) se rellena tras las pruebas con las placas.

## Entregables (según el enunciado)
- [ ] Memoria PDF ([borrador](MEMORIA.md)): introducción y objetivos, diseño HW (esquema y pines), diseño SW (diagramas, FreeRTOS, técnicas de robustez, librerías), resultados (incluida la latencia de la etapa 2), conclusiones
- [x] **Manual de usuario** ([MANUAL-USUARIO.md](MANUAL-USUARIO.md))
- [x] Lista y descripción de ficheros ([FICHEROS.md](FICHEROS.md)): `.ino`, flujos Node-RED `.json`, diseños 3D `.stl`
- [ ] Vídeo de la demo (por si algo falla el día de la defensa)
- [ ] Ensayo de la defensa (presentación y guion hechos; falta repartir los ponentes y ensayar)

## Terminada cuando
Memoria entregada y defensa ensayada.
