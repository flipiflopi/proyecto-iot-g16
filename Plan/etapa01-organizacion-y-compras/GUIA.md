# Etapa 1 — Organización y compras

> **Estado:** ✅ casi todo hecho (a 13/12/2026). Sin código: es una lista de tareas. Solo queda preguntar por la impresora 3D (etapa 10).

## Tareas
- [x] **Pedido de AliExpress** (los componentes ya llegaron) → [COMPRAS.md](COMPRAS.md). Es lo primero: tarda en llegar.
- [x] Repositorio GitHub privado `flipiflopi/proyecto-iot-g16`
- [x] Invitar a los otros 2 integrantes como colaboradores (GitHub → *Settings → Collaborators*)
- [x] Cada uno: `git clone`, Arduino IDE 2 con esp32 3.x, librerías y Python (ver [etapa 2](../etapa02-validacion-de-tecnologias/GUIA.md#preparación-una-sola-vez)), Node-RED en Docker
- [x] Credenciales del grupo **II16** (Campus Virtual → "Credenciales del grupo"): usuario/clave para MQTT y MongoDB → solo en `secrets.h`, nunca en el repo
- [x] **Bot de Telegram**: `@cazador_pajaro_bot` (creado con `@BotFather`; el token está fuera del repo)
- [x] **Canal de difusión** de Telegram, `@cazador_pajaro_ii16`, con el bot como administrador (obligatorio, si no da `403`)
- [x] **Visto bueno de los profesores (13/12/2026):** los profesores confirmaron el 13/12 que el enunciado de SCADA es solo un ejemplo y que basta con usar las tecnologías de la asignatura (Node-RED, JSON, MQTT, MongoDB, Arduino/ESP32-C3, FreeRTOS, API REST, FOTA, ESP-NOW y Telegram). Las funciones del ejemplo SCADA (LED gradual, GPIO5 con lógica inversa, botón doble, topics `led`/`switch`) quedan como *no aplica*.
- [ ] Preguntar si la universidad tiene **impresora 3D** (etapa 10)

## Cómo trabajamos con Git
1. `git pull` antes de empezar.
2. Una rama por tarea: `git switch -c etapa2-mqtt`.
3. Commits pequeños con mensajes claros.
4. `git push` y **Pull Request** a `main`; otro integrante lo revisa y lo fusiona.
5. Nunca trabajar directamente sobre `main`. Nunca subir `secrets.h`.

## Terminada cuando
Pedido hecho, los 3 con el entorno funcionando, bot y canal creados, y visto bueno de los profesores (hecho el 13/12; falta solo la pregunta de la impresora 3D).
