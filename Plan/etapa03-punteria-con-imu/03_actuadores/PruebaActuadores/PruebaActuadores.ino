/*
  ============================================================================
  ETAPA 3 - PRUEBA 03: MOTOR DE VIBRACIÓN + GATILLO (MICROINTERRUPTOR)
  ============================================================================
  Comprueba el cableado y deja hechos los PATRONES DE VIBRACIÓN del juego
  (ver Plan/etapa06-juego-web/REGLAS.md):

     1 corta   (80 ms)          impacto (cazador) / turbo
     2 larga   (400 ms)         impacto (pájaro) / pulsación larga
     3 triple                   pájaro muerto / fin de partida
     4 suave   (2 s, 35 %)      "te están apuntando" (pájaro)
     5 dos cortas               cargador vacío (cazador)

  - El motor va por PWM (ledc) para poder vibrar "suave".
  - Una TAREA FreeRTOS ejecuta los patrones: el resto del programa no se bloquea
    (es como irá en el firmware final, etapa 4).
  - Gatillo en GPIO4 (COM -> GND, NO -> GPIO4) con antirrebote:
      pulsación corta -> patrón 1 · mantener >= 1 s -> patrón 2

  Órdenes por el monitor serie (115200): 1..5 = patrón, 'i N' = intensidad máx. (0-255),
  'c' = 10 s seguidos (prueba de alimentación), '?' = ayuda.
  ============================================================================
*/

// ---------------- CONFIGURACIÓN ----------------
const int PIN_MOTOR   = 5;     // IN del módulo de vibración
const int PIN_GATILLO = 4;     // NO del microinterruptor (COM a GND)
const uint32_t FREQ_PWM_MOTOR = 20000;   // 20 kHz: no se oye pitido
const uint8_t  BITS_PWM_MOTOR = 8;       // 0-255
const uint32_t ANTIRREBOTE_MS = 30;
const uint32_t LARGA_MS       = 1000;

// ---------------- PATRONES ----------------
// Cada patrón: lista de {intensidad (0-255), duración ms}. Termina en {0,0}.
struct Paso { uint8_t intensidad; uint16_t ms; };
const Paso P_CORTA[]   = { {255, 80}, {0, 0} };
const Paso P_LARGA[]   = { {255, 400}, {0, 0} };
const Paso P_TRIPLE[]  = { {255, 150}, {1, 120}, {255, 150}, {1, 120}, {255, 150}, {0, 0} };
const Paso P_SUAVE[]   = { {90, 2000}, {0, 0} };
const Paso P_DOBLE[]   = { {255, 60}, {1, 80}, {255, 60}, {0, 0} };
const Paso P_CONTINUA[]= { {255, 10000}, {0, 0} };
// {1, ms} = pausa (motor parado) dentro del patrón; {0, 0} = fin
const Paso *PATRONES[] = { nullptr, P_CORTA, P_LARGA, P_TRIPLE, P_SUAVE, P_DOBLE, P_CONTINUA };
const char *NOMBRES[]  = { "", "corta", "larga", "triple", "suave", "dos cortas", "continua 10 s" };

QueueHandle_t colaVibracion;
volatile uint8_t intensidadMax = 255;

void motor(uint8_t valor) {
  ledcWrite(PIN_MOTOR, (uint32_t)valor * intensidadMax / 255);
}

// Tarea: ejecuta los patrones que llegan por la cola. Un patrón nuevo corta al anterior.
void tareaVibracion(void *) {
  uint8_t id;
  while (true) {
    if (xQueueReceive(colaVibracion, &id, portMAX_DELAY) != pdTRUE) continue;
    bool interrumpido = false;
    do {
      interrumpido = false;
      const Paso *p = PATRONES[id];
      for (; p->ms != 0; p++) {
        motor(p->intensidad > 1 ? p->intensidad : 0);
        // Esperar el paso, pero atendiendo a un patrón nuevo si llega
        if (xQueueReceive(colaVibracion, &id, pdMS_TO_TICKS(p->ms)) == pdTRUE) { interrumpido = true; break; }
      }
      motor(0);
    } while (interrumpido);
  }
}

void vibrar(uint8_t patron) {
  if (patron < 1 || patron > 6) return;
  xQueueSend(colaVibracion, &patron, 0);
  Serial.printf("Vibración: %s\n", NOMBRES[patron]);
}

void ayuda() {
  Serial.println("\n1=corta 2=larga 3=triple 4=suave 5=dos cortas  c=continua 10 s  i N=intensidad máx  ?=ayuda");
  Serial.println("Gatillo: pulsación corta -> corta · mantener 1 s -> larga");
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  ledcAttach(PIN_MOTOR, FREQ_PWM_MOTOR, BITS_PWM_MOTOR);
  ledcWrite(PIN_MOTOR, 0);                 // motor parado al arrancar
  pinMode(PIN_GATILLO, INPUT_PULLUP);

  colaVibracion = xQueueCreate(4, sizeof(uint8_t));
  xTaskCreate(tareaVibracion, "vibracion", 2048, nullptr, 3, nullptr);

  Serial.println("\n=== PRUEBA DE ACTUADORES: vibración (GPIO5) + gatillo (GPIO4) ===");
  ayuda();
}

void loop() {
  // ----- Gatillo con antirrebote -----
  static bool estable = HIGH, lecturaAnterior = HIGH;
  static uint32_t tCambio = 0, tPulsado = 0;
  static bool largaAvisada = false;
  static uint32_t pulsaciones = 0, rebotes = 0;

  bool lectura = digitalRead(PIN_GATILLO);
  if (lectura != lecturaAnterior) {
    if (millis() - tCambio < ANTIRREBOTE_MS) rebotes++;
    tCambio = millis();
    lecturaAnterior = lectura;
  }
  if (millis() - tCambio >= ANTIRREBOTE_MS && lectura != estable) {
    estable = lectura;
    if (estable == LOW) {                 // pulsado
      tPulsado = millis();
      largaAvisada = false;
      pulsaciones++;
      Serial.printf("[GATILLO] pulsado (#%lu, rebotes filtrados: %lu)\n", pulsaciones, rebotes);
      vibrar(1);
    } else {
      Serial.printf("[GATILLO] soltado tras %lu ms\n", millis() - tPulsado);
    }
  }
  if (estable == LOW && !largaAvisada && millis() - tPulsado >= LARGA_MS) {
    largaAvisada = true;
    Serial.println("[GATILLO] pulsación LARGA");
    vibrar(2);
  }

  // ----- Órdenes por serie -----
  if (Serial.available()) {
    String l = Serial.readStringUntil('\n');
    l.trim();
    if (l.length() == 1 && l[0] >= '1' && l[0] <= '5') vibrar(l[0] - '0');
    else if (l == "c") vibrar(6);
    else if (l.startsWith("i ")) {
      int v = l.substring(2).toInt();
      intensidadMax = constrain(v, 0, 255);
      Serial.printf("Intensidad máxima = %u/255\n", intensidadMax);
    }
    else if (l == "?") ayuda();
  }
  delay(2);
}
