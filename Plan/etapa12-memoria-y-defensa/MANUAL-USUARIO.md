# Cazador vs. Pájaro — Manual de usuario

Juego para dos personas. **El cazador** apunta con su mando y dispara; **el pájaro** vuela inclinando el suyo e intenta sobrevivir.
El juego se ve en el navegador de cualquier PC o móvil conectado a la misma WiFi.

## 1. Qué hace falta
- La **consola** (ESP32 con cable USB a un cargador o al PC) y los dos **mandos** (cazador y pájaro, con su batería).
- Una **WiFi de 2,4 GHz** (hotspot del móvil o router), la que se configuró en la consola y en los mandos.
- Un PC o móvil con navegador en esa WiFi.
- *Opcional:* Node-RED (dashboards y ranking) y Telegram (bot y canal).

## 2. Encender
1. **Consola:** enchufadla.
   - LED morado = conectando a la WiFi.
   - LED **azul** = lista, esperando una partida.
   - LED rojo = no encuentra la WiFi (revisad que el hotspot esté encendido y sea de 2,4 GHz).
2. **Mandos:** encendedlos **apoyados en la mesa y quietos**.

   | LED del mando | Qué está haciendo |
   |---|---|
   | Amarillo | Calibrando: no los mováis |
   | Azul | Buscando la consola |
   | Amarillo | Estabilizándose (~10 s) |
   | Verde (con 2 vibraciones) | Listo y recentrado |

3. **Pantalla:** abrid en el navegador la dirección de la consola, `http://<IP de la consola>/`.
   - La IP sale en el dashboard «Partida», en `/estado` de Telegram y en el monitor serie de la consola.
   - En la pantalla se ve si cada mando está conectado.

## 3. Jugar
### Empezar una partida
Hay tres formas:
- **Dashboard «Partida»** (`http://<PC con Node-RED>:1880/dashboard/partida`): elegid cazador y pájaro, la duración y la dificultad → *Enviar a la consola* → **Iniciar**.
- **Telegram:** `/partida Ana Luis 60` (cazador, pájaro y segundos) o `/iniciar`.
- **Sin nada más:** pulsad una vez el botón **BOOT** de la consola. Usa los últimos jugadores y opciones guardados.

Hay una cuenta atrás de 3 s (LED amarillo) y empieza (LED verde).

### Cazador 🎯
- **Apuntar:** moved la mano; la mira sigue al mando.
- **Disparar:** apretad el gatillo. Hay 5 balas y una cadencia mínima.
- **Recargar:** apuntad **al suelo** durante 1 s.
- Si se acaban las balas, el mando vibra dos veces.
- Si se impacta al pájaro, el mando vibra (corta).

### Pájaro 🐦
- **Volar:** inclinad el mando: izquierda/derecha para moveros a los lados, adelante/atrás para bajar y subir.
- **Turbo:** botón. Durante 1 s va el doble de rápido; después hay que esperar 5 s. LED verde = turbo listo, rojo = recargando.
- Vibración larga = os han dado. Después de un impacto, 1,5 s invulnerables (el pájaro parpadea).
- Vibración suave = **os están apuntando**.

### Recentrar
Si la mira o el pájaro se han ido hacia un lado: apuntad al centro de la pantalla y **mantened el gatillo 2 s** (dos vibraciones).

### Quién gana y puntos
- **Gana el cazador** si quita todas las vidas al pájaro (3) antes de que acabe el tiempo.
- **Gana el pájaro** si llega al final con al menos una vida.
- **Puntos del cazador:** cada impacto vale más cuanto antes llega, y matar al pájaro da un bonus.
- **Puntos del pájaro:** 10 puntos por segundo vivo, más 100 por cada vida si sobrevive.
- Al terminar, los dos mandos vibran tres veces y el LED de la consola muestra el ganador:

  | LED de la consola | Resultado |
  |---|---|
  | Naranja | Gana el cazador |
  | Celeste | Gana el pájaro |
  | Morado | Partida parada |

- **Parar la partida:** botón *Parar* del dashboard, `/parar` o una pulsación del BOOT de la consola. Una partida parada no cuenta para el ranking.

### Sin mandos
Abrid `http://<IP de la consola>/?virtual=1` y jugad con el ratón o el teclado.

## 4. Ranking y partidas
- **Dashboard «Ranking»** (`/dashboard/ranking`):
  - Totales y récords.
  - Ranking general y por papel.
  - Últimas partidas con gráfico.
  - Ficha de cada jugador.
  - Se actualiza solo al acabar cada partida.
- **Telegram:** `/ranking`, `/ranking cazador`, `/ranking pajaro`, `/ultimas`.
- **Página «API REST»** (`/dashboard/api-rest`, menú ☰ → API REST): estado de la consola leído por REST y, en la tarjeta «Partidas por la API REST», elegir **Hoy / Semana / Mes / Todo** y pulsar **⬇ Descargar CSV** para abrir las partidas en Excel. También se puede consultar directamente, por ejemplo `http://localhost:1880/api/ranking` o `/api/partidas?jugador=ivan` (sin importar mayúsculas ni tildes).

Todas las partidas se guardan en MongoDB. Si la red falla, la consola guarda la partida y la envía cuando vuelve: no se pierde.

## 5. Telegram
| Comando | Qué hace |
|---|---|
| `/ayuda` | Lista de comandos |
| `/estado` | Cómo está la consola: fase, marcador, mandos, versiones |
| `/partida` | Configuración actual |
| `/ranking`, `/ultimas` | Ranking y últimas partidas |
| `/placas` | Las 3 placas: conexión, versión, señal |
| `/id` | Vuestro chatId (para que os autoricen) |
| `/partida Cazador Pájaro [s]` 🔒 | Configura y empieza |
| `/iniciar`, `/parar` 🔒 | Empezar / parar |
| `/vibrar cazador triple` 🔒 | Vibrar un mando (corta, doble, larga, triple, suave) |
| `/led pajaro rojo` 🔒 | Color del LED de un mando |
| `/actualizar` 🔒 | Actualizar el firmware de las 3 placas |

🔒 = solo los chatId autorizados. El **canal** publica los resultados, los récords, si la consola o un mando se desconecta y las actualizaciones.

### Hablar con el bot en lenguaje natural
Además de los comandos, se le puede escribir con frases normales (hace falta la clave de Groq en Node-RED):
- «¿cómo va la consola?», «haz que vibre el pájaro tres veces», «pon el led del cazador en rojo» y luego «y ahora apágalo» (se acuerda de la conversación).
- «¿cuál es la puntuación de Iván en las últimas partidas?» o «¿quién ganó la última partida?» (consulta la base de datos).
- Las órdenes que controlan la consola siguen limitadas a los chatId autorizados 🔒.
- `/olvidar` borra la conversación y empieza de cero. Si el bot no entiende, usad `/ayuda`.

## 6. Actualizar el firmware (FOTA)
- **Cómo lanzarla:** `/actualizar` en Telegram, o **mantener el BOOT de la consola 2 s**.
- **Qué pasa:**
  1. La consola busca versiones nuevas en el servidor.
  2. Actualiza los mandos (su LED se pone **blanco**, se reinician y vuelven solos).
  3. Después se actualiza ella misma.
- **Cuándo no se puede:** no se actualiza durante una partida.
- **Si falla:** cada placa sigue con la versión que tenía.
- **Cómo preparar una versión nueva:** está en la [guía de la etapa 9](../etapa09-fota/GUIA.md).

## 7. Problemas frecuentes
| Problema | Solución |
|---|---|
| La consola se queda en rojo | La WiFi no está o es de 5 GHz / eduroam. Usad un hotspot de 2,4 GHz WPA2 |
| Un mando se queda en azul | No encuentra la consola: encended antes la consola y comprobad que está en verde/azul |
| La mira deriva o no está centrada | Recentrad: apuntad al centro y mantened el gatillo 2 s. Encended los mandos quietos sobre la mesa |
| La página no carga | El PC tiene que estar en la misma WiFi que la consola. Comprobad la IP con `/estado` |
| La partida no aparece en el ranking | Si Node-RED o el broker no estaban, la consola la reenvía sola al volver (`/estado` dice cuántas hay pendientes) |
| `/actualizar` dice «partida en marcha» | Esperad a que termine o paradla |
| El bot responde dos veces | Hay dos Node-RED con el mismo token: dejad solo uno |
