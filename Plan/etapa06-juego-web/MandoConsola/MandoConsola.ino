/*
  ============================================================================
  MANDO DE LA CONSOLA (cazador o pájaro) - etapa 6
  ============================================================================
  Es el MandoIMU de la etapa 3 (prueba 04) con un añadido: OBEDECE A LA CONSOLA.
  La consola decide los impactos y le manda por ESP-NOW (ORDEN_MANDO, ver
  protocolo.h) qué vibración hacer y de qué color poner el LED (turbo del
  pájaro). El mando no sabe nada del juego: solo mide, envía y obedece.

   1) Arranca la IMU: aplica los offsets de SU IMU (tabla OFFSETS_IMU) y calibra el
      giroscopio (¡mando QUIETO 2-3 s!).                       LED amarillo
   2) Busca la base canal por canal (prueba 02).               LED azul
   3) Envía yaw/pitch/roll + gatillo a 50 Hz por ESP-NOW unicast.
      Los primeros ESTABILIZAR_MS el DMP aún se asienta.        LED amarillo
      Después se RECENTRA solo (2 vibraciones cortas).          LED verde
   4) Gatillo (GPIO4): pulsar = disparo/turbo + vibración corta.
      Mantener 2 s = recentrar (apuntad antes al centro de la pantalla).

   5) FOTA (etapa 9): cuando la consola se lo ordena (ACC_FOTA), deja ESP-NOW, se
      conecta a la WiFi, descarga su firmware (cazador.bin / pajaro.bin) y se
      reinicia. Si no hay versión nueva o falla, vuelve a buscar la base.  LED blanco
      Cada 5 s le dice a la consola su versión (FW_MANDO) por ESP-NOW.
      Para la FOTA hace falta secrets.h (copiad secrets.example.h); sin él, todo
      lo demás funciona igual.

  Monitor serie a 115200: z = recentrar, g = recalibrar giroscopio, b = buscar base,
  u = comprobar actualización ahora.
  Librería: "MPU6050" de Electronic Cats.
  ============================================================================
*/
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_idf_version.h>
#include <Wire.h>

#include "I2Cdev.h"
#include "MPU6050_6Axis_MotionApps20.h"
#include "protocolo.h"   // el MISMO archivo que en la consola
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <WiFiClientSecure.h>
#if __has_include("secrets.h")
#include "secrets.h"     // WIFI_SSID, WIFI_PASS, FOTA_URL (solo para la FOTA)
#endif
#ifndef FOTA_URL
#define FOTA_URL ""
#endif

// ---------------- CONFIGURACIÓN ----------------
#ifndef ID_MANDO            // (preparar_version.py los pasa con -DID_MANDO=N -DFW_MANDO=N)
#define ID_MANDO 1          // 1 = cazador, 2 = pájaro (cambiadlo en la segunda placa)
#endif
#define SENSOR_SIMULADO 0   // 1 = sin IMU (orientación falsa, como la prueba 09)
#ifndef FW_MANDO
#define FW_MANDO 1          // versión del firmware: SUBIDLA en cada versión que publiquéis en el servidor FOTA
#endif

const int PIN_SDA     = 6;
const int PIN_SCL     = 7;
const int PIN_MOTOR   = 5;
const int PIN_GATILLO = 4;
#ifdef RGB_BUILTIN
const int PIN_RGB = RGB_BUILTIN;
#else
const int PIN_RGB = 8;
#endif

const uint32_t PERIODO_MS       = 20;      // 50 Hz
const uint32_t ESTABILIZAR_MS   = 10000;   // espera a que se asiente el yaw del DMP antes de recentrar
const uint32_t RECENTRAR_MS     = 2000;    // mantener el gatillo para recentrar
const uint32_t ANTIRREBOTE_MS   = 30;
const uint8_t  FALLOS_PARA_REBUSCAR = 25;
const uint8_t  BRILLO_LED       = 25;      // 0-255

// Offsets de cada IMU (acel X, Y, Z, giro X, Y, Z), medidos con LecturaDMP (etapa 3, orden 'a').
// Van con la IMU, NO con el ESP32: da igual qué ESP32-C3 del laboratorio se use.
// Cada IMU lleva su marca: C = cazador, P = pájaro. ¡No las intercambiéis!
const int16_t OFFSETS_IMU[3][6] = {
  {     0,     0,    0,  0,  0,  0 },   // (sin uso)
  { -1054, -1939, 3384, 79, 27, 34 },   // 1 = IMU "C" del cazador: la de la CORREA NEGRA (calibrada 2026-12-03)
  {     0,     0,    0,  0,  0,  0 },   // 2 = IMU "P" del pájaro  (PENDIENTE: pegad aquí su línea)
};

// Signos según el montaje de la IMU en el mando (ajustar en la etapa 10 si un eje va al revés)
const float SIGNO_YAW = 1, SIGNO_PITCH = 1, SIGNO_ROLL = 1;

const uint32_t MAGIC = MAGIC_PROTOCOLO;
uint8_t BROADCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// ---------------- PROTOCOLO: protocolo.h ----------------

// ---------------- ESTADO ----------------
volatile bool baseEncontrada = false;
uint8_t macBase[6];
volatile uint8_t canalBase = 0;
volatile uint32_t enviosOK = 0, enviosFallo = 0;
volatile uint8_t  fallosSeguidos = 0;
volatile uint8_t  colorConsola = LED_AUTO;   // LED pedido por la consola (LED_AUTO = el del mando)
volatile bool     colorCambiado = false;
volatile bool     fotaPedida = false;        // la consola ha mandado ACC_FOTA
uint8_t           ultimoFota = FOTA_NADA;    // resultado del último intento (se lo decimos a la consola)

struct Orientacion { float yaw, pitch, roll; };
Orientacion abs_ = {0, 0, 0};     // última lectura absoluta
Orientacion cero = {0, 0, 0};     // origen del recentrado
uint32_t paquetesIMU = 0;

MPU6050 mpu;
uint8_t fifo[64];

// ---------- LED ----------
void led(uint8_t r, uint8_t g, uint8_t b) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  rgbLedWrite(PIN_RGB, r, g, b);
#else
  neopixelWrite(PIN_RGB, r, g, b);
#endif
}
void ledAmarillo() { led(BRILLO_LED, BRILLO_LED * 0.7, 0); }
void ledAzul()     { led(0, 0, BRILLO_LED); }
void ledVerde()    { led(0, BRILLO_LED, 0); }
void ledRojo()     { led(BRILLO_LED, 0, 0); }

// ---------- Vibración (tarea + cola, como la prueba 03) ----------
struct Paso { uint8_t intensidad; uint16_t ms; };
const Paso P_CORTA[] = { {255, 80}, {0, 0} };
const Paso P_DOBLE[] = { {255, 60}, {1, 80}, {255, 60}, {0, 0} };
const Paso P_LARGA[] = { {255, 400}, {0, 0} };
const Paso P_TRIPLE[] = { {255, 120}, {1, 100}, {255, 120}, {1, 100}, {255, 120}, {0, 0} };
const Paso P_SUAVE[] = { {120, 60}, {0, 0} };
const Paso *PATRONES[] = { nullptr, P_CORTA, P_DOBLE, P_LARGA, P_TRIPLE, P_SUAVE };   // índices = PatronVibracion
QueueHandle_t colaVibracion;

void tareaVibracion(void *) {
  uint8_t id;
  while (true) {
    if (xQueueReceive(colaVibracion, &id, portMAX_DELAY) != pdTRUE) continue;
    bool interrumpido;
    do {
      interrumpido = false;
      for (const Paso *p = PATRONES[id]; p->ms != 0; p++) {
        ledcWrite(PIN_MOTOR, p->intensidad > 1 ? p->intensidad : 0);
        if (xQueueReceive(colaVibracion, &id, pdMS_TO_TICKS(p->ms)) == pdTRUE) { interrumpido = true; break; }
      }
      ledcWrite(PIN_MOTOR, 0);
    } while (interrumpido);
  }
}
void vibrar(uint8_t patron) {
  if (patron < 1 || patron > VIB_SUAVE) return;
  xQueueSend(colaVibracion, &patron, 0);
}

// ---------- IMU ----------
float envolver(float a) {
  while (a >= 180) a -= 360;
  while (a < -180) a += 360;
  return a;
}

void calibrarGiro() {
  ledAmarillo();
  Serial.println("Calibrando el giroscopio: NO MOVÁIS el mando...");
  mpu.setDMPEnabled(false);
  mpu.CalibrateGyro(6);
  mpu.resetFIFO();
  mpu.setDMPEnabled(true);
  Serial.println("\nGiroscopio calibrado.");
}

bool iniciarIMU() {
#if SENSOR_SIMULADO
  Serial.println("SENSOR_SIMULADO = 1: orientación falsa, sin IMU.");
  return true;
#else
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  mpu.initialize();
  uint8_t who = 0;
  I2Cdev::readByte(0x68, 0x75, &who);
  Serial.printf("IMU WHO_AM_I = 0x%02X\n", who);
  if (who == 0x00 || who == 0xFF) return false;
  if (mpu.dmpInitialize() != 0) return false;

  const int16_t *o = OFFSETS_IMU[ID_MANDO];
  mpu.setXAccelOffset(o[0]); mpu.setYAccelOffset(o[1]); mpu.setZAccelOffset(o[2]);
  mpu.setXGyroOffset(o[3]);  mpu.setYGyroOffset(o[4]);  mpu.setZGyroOffset(o[5]);
  if (o[0] == 0 && o[1] == 0 && o[2] == 0)
    Serial.println("⚠️  Esta IMU aún no tiene offsets en OFFSETS_IMU: calibradla con LecturaDMP ('a', etapa 3).");
  else
    Serial.printf("Offsets de la IMU %s aplicados: %d %d %d / %d %d %d\n",
                  ID_MANDO == 1 ? "C (cazador)" : "P (pájaro)", o[0], o[1], o[2], o[3], o[4], o[5]);
  calibrarGiro();                     // el giro se recalibra igualmente en cada arranque
  return true;
#endif
}

// Devuelve true si hay una lectura nueva (absoluta) en 'o'
bool leerOrientacion(Orientacion &o) {
#if SENSOR_SIMULADO
  float t = millis() / 1000.0f;
  o.yaw = 25.0f * cosf(t * 0.8f);
  o.pitch = 15.0f * sinf(t * 0.8f);
  o.roll = 35.0f * sinf(t * 0.9f);
  return true;
#else
  if (!mpu.dmpGetCurrentFIFOPacket(fifo)) return false;
  Quaternion q;
  VectorFloat gravedad;
  float ypr[3];
  mpu.dmpGetQuaternion(&q, fifo);
  mpu.dmpGetGravity(&gravedad, &q);
  mpu.dmpGetYawPitchRoll(ypr, &q, &gravedad);
  o.yaw = ypr[0] * 180.0f / M_PI;
  o.pitch = ypr[1] * 180.0f / M_PI;
  o.roll = ypr[2] * 180.0f / M_PI;
  return true;
#endif
}

void recentrar(const char *motivo) {
  cero = abs_;
  vibrar(VIB_DOBLE);
  ledVerde();
  Serial.printf("Recentrado (%s): el punto actual es ahora el centro.\n", motivo);
}

// ---------- ESP-NOW (igual que la prueba 09) ----------
#if ESP_ARDUINO_VERSION_MAJOR >= 3
void alRecibir(const esp_now_recv_info_t *info, const uint8_t *datos, int len) {
  const uint8_t *mac = info->src_addr;
#else
void alRecibir(const uint8_t *mac, const uint8_t *datos, int len) {
#endif
  if (len != sizeof(Msg)) return;
  Msg m;
  memcpy(&m, datos, sizeof(m));
  if (m.magic != MAGIC) return;
  // Órdenes de la consola (solo de NUESTRA base): vibrar o color del LED
  if (m.tipo == ORDEN_MANDO) {
    if (!baseEncontrada || memcmp(mac, macBase, 6) != 0) return;
    if (m.canal == ACC_VIBRAR) vibrar((uint8_t)m.dato);              // xQueueSend vale desde aquí
    else if (m.canal == ACC_LED) { colorConsola = (uint8_t)m.dato; colorCambiado = true; }
    else if (m.canal == ACC_FOTA) fotaPedida = true;                 // se hace en loop()
    return;
  }
  if (m.tipo != SOY_BASE || baseEncontrada) return;
  memcpy(macBase, mac, 6);
  canalBase = m.canal;
  baseEncontrada = true;
}

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 5, 0)
void alEnviar(const esp_now_send_info_t *info, esp_now_send_status_t estado) {
#else
void alEnviar(const uint8_t *mac, esp_now_send_status_t estado) {
#endif
  if (estado == ESP_NOW_SEND_SUCCESS) { enviosOK++; fallosSeguidos = 0; }
  else                                { enviosFallo++; if (fallosSeguidos < 255) fallosSeguidos++; }
}

void anadirPeer(const uint8_t *mac) {
  if (esp_now_is_peer_exist(mac)) return;
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, mac, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_now_add_peer(&peer);
}

void buscarBase() {
  ledAzul();
  baseEncontrada = false;
  if (esp_now_is_peer_exist(macBase)) esp_now_del_peer(macBase);
  Serial.println("\nBuscando la base...");
  Msg m = {};
  m.magic = MAGIC;
  m.tipo  = BUSCAR_BASE;
  while (!baseEncontrada) {
    for (uint8_t ch = 1; ch <= 13 && !baseEncontrada; ch++) {
      esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
      for (int i = 0; i < 3 && !baseEncontrada; i++) {
        esp_now_send(BROADCAST, (uint8_t *)&m, sizeof(m));
        delay(40);
      }
    }
  }
  esp_wifi_set_channel(canalBase, WIFI_SECOND_CHAN_NONE);
  anadirPeer(macBase);
  fallosSeguidos = 0;
  Serial.printf("Base encontrada en el canal %u. Enviando a 50 Hz.\n", canalBase);
  ledVerde();
}

// ---------- FOTA ----------
void enviarVersion() {
  if (!baseEncontrada) return;
  Msg v = {};
  v.magic = MAGIC;
  v.tipo  = VERSION_MANDO;
  v.canal = ID_MANDO;
  v.seq   = ultimoFota;
  v.dato  = FW_MANDO;
  esp_now_send(macBase, (uint8_t *)&v, sizeof(v));
}

// Deja ESP-NOW, se conecta a la WiFi y se actualiza. Si todo va bien se reinicia
// dentro de httpUpdate.update(); si no, devuelve el resultado y vuelve a ESP-NOW.
EstadoFota actualizarFirmware() {
#ifndef WIFI_SSID
  Serial.println("[FOTA] Sin secrets.h (WIFI_SSID/WIFI_PASS/FOTA_URL): no puedo actualizarme.");
  return FOTA_SIN_CONFIG;
#else
  if (!strlen(FOTA_URL)) { Serial.println("[FOTA] FOTA_URL vacía en secrets.h"); return FOTA_SIN_CONFIG; }
  const char *equipo = ID_MANDO == 1 ? "cazador" : "pajaro";
  led(BRILLO_LED, BRILLO_LED, BRILLO_LED);   // blanco: actualizando
  ledcWrite(PIN_MOTOR, 0);
  Serial.printf("\n[FOTA] Conectando a la WiFi \"%s\" para actualizar (v%d)...\n", WIFI_SSID, FW_MANDO);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);        // como la consola (la C3 SuperMini va mejor así)
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) delay(200);
  if (WiFi.status() != WL_CONNECTED) { Serial.println("[FOTA] La WiFi no conecta"); WiFi.disconnect(); return FOTA_FALLO; }

  bool https = strncmp(FOTA_URL, "https", 5) == 0;
  WiFiClient normal;
  WiFiClientSecure seguro;
  seguro.setInsecure();
  WiFiClient &cliente = https ? (WiFiClient &)seguro : normal;

  // ¿Qué versión hay en el servidor?
  HTTPClient http;
  http.setTimeout(5000);
  int32_t v = -1;
  if (http.begin(cliente, String(FOTA_URL) + "/" + equipo + ".txt") && http.GET() == HTTP_CODE_OK) {
    String t = http.getString();
    t.trim();
    if (t.length() && isDigit(t[0])) v = t.toInt();
  }
  http.end();
  Serial.printf("[FOTA] Versión en el servidor: %ld (tengo la %d)\n", (long)v, FW_MANDO);
  if (v < 0)        { WiFi.disconnect(); return FOTA_FALLO; }
  if (v <= FW_MANDO) { WiFi.disconnect(); return FOTA_AL_DIA; }

  httpUpdate.rebootOnUpdate(true);
  httpUpdate.onProgress([](int actual, int total) {
    static int ultimo = -10;
    int pct = total > 0 ? actual * 100 / total : 0;
    if (pct >= ultimo + 10) { ultimo = pct; Serial.printf("[FOTA] %d %%\n", pct); }
  });
  httpUpdate.update(cliente, String(FOTA_URL) + "/" + equipo + ".bin", String(FW_MANDO));
  Serial.printf("[FOTA] ERROR: %s\n", httpUpdate.getLastErrorString().c_str());
  WiFi.disconnect();
  return FOTA_FALLO;
#endif
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  ledcAttach(PIN_MOTOR, 20000, 8);
  ledcWrite(PIN_MOTOR, 0);                  // motor parado al arrancar
  pinMode(PIN_GATILLO, INPUT_PULLUP);
  colaVibracion = xQueueCreate(4, sizeof(uint8_t));
  xTaskCreate(tareaVibracion, "vibracion", 2048, nullptr, 3, nullptr);

  Serial.printf("\n=== MANDO DE LA CONSOLA %d (%s) - firmware v%d ===\n", ID_MANDO, ID_MANDO == 1 ? "cazador" : "pájaro", FW_MANDO);
  if (!iniciarIMU()) {
    ledRojo();
    Serial.println("ERROR: la IMU no responde. Pasad la prueba 01 o poned SENSOR_SIMULADO 1.");
    while (true) delay(1000);
  }

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.setSleep(false);
  if (esp_now_init() != ESP_OK) { ledRojo(); Serial.println("Error iniciando ESP-NOW"); while (true) delay(1000); }
  esp_now_register_recv_cb(alRecibir);
  esp_now_register_send_cb(alEnviar);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BROADCAST, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_now_add_peer(&peer);

  buscarBase();
  enviarVersion();
  ledAmarillo();                             // aún estabilizando
  Serial.printf("Estabilizando el DMP %lu s; después se recentra solo.\n", ESTABILIZAR_MS / 1000);
}

void loop() {
  static uint32_t siguiente = millis();
  static uint32_t tInicio = millis(), tStats = millis();
  static bool recentradoInicial = false;
  static uint16_t seq = 0;
  // gatillo
  static bool estable = HIGH, lecturaAnterior = HIGH, recentradoPorBoton = false;
  static uint32_t tCambio = 0, tPulsado = 0;

  // --- Base perdida u órdenes por serie ---
  if (fallosSeguidos >= FALLOS_PARA_REBUSCAR) {
    Serial.println("\nLa base no responde (¿apagada o cambió de canal?)");
    buscarBase();
    enviarVersion();
    siguiente = millis();
  }
  // FOTA pedida por la consola (o 'u' por serie)
  if (fotaPedida) {
    fotaPedida = false;
    ultimoFota = actualizarFirmware();       // si hay versión nueva, se reinicia aquí dentro
    buscarBase();                            // no la había o falló: volver con la consola
    enviarVersion();                         // y decirle cómo ha ido
    if (recentradoInicial) ledVerde();
    siguiente = millis();
  }
  // LED pedido por la consola (turbo del pájaro: verde = listo, rojo = recargando)
  if (colorCambiado) {
    colorCambiado = false;
    switch (colorConsola) {
      case LED_VERDE: ledVerde(); break;
      case LED_ROJO: ledRojo(); break;
      case LED_AZUL: ledAzul(); break;
      case LED_AMARILLO: ledAmarillo(); break;
      case LED_BLANCO: led(BRILLO_LED, BRILLO_LED, BRILLO_LED); break;
      case LED_APAGADO: led(0, 0, 0); break;
      default: ledVerde(); break;     // LED_AUTO: verde = conectado y listo
    }
  }

  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'b') { buscarBase(); enviarVersion(); siguiente = millis(); }
    else if (c == 'u') fotaPedida = true;
    else if (c == 'z') recentrar("serie");
    else if (c == 'g') {
#if !SENSOR_SIMULADO
      calibrarGiro();
#endif
      recentrar("tras calibrar");
      siguiente = millis();
    }
  }

  // --- IMU: leer siempre que haya dato (el DMP da 100 Hz) ---
  if (leerOrientacion(abs_)) paquetesIMU++;

  // --- Recentrado automático cuando el DMP se ha asentado ---
  if (!recentradoInicial && millis() - tInicio >= ESTABILIZAR_MS) {
    recentradoInicial = true;
    recentrar("automático al arrancar");
  }

  // --- Gatillo con antirrebote ---
  bool lectura = digitalRead(PIN_GATILLO);
  if (lectura != lecturaAnterior) { tCambio = millis(); lecturaAnterior = lectura; }
  if (millis() - tCambio >= ANTIRREBOTE_MS && lectura != estable) {
    estable = lectura;
    if (estable == LOW) { tPulsado = millis(); recentradoPorBoton = false; }   // la vibración la decide la consola
  }
  if (estable == LOW && !recentradoPorBoton && millis() - tPulsado >= RECENTRAR_MS) {
    recentradoPorBoton = true;
    recentrar("gatillo mantenido 2 s");
  }

  // --- 50 Hz: enviar a la base ---
  if ((int32_t)(millis() - siguiente) < 0) { delay(1); return; }   // delay: deja correr a las demás tareas
  siguiente += PERIODO_MS;
  if ((int32_t)(millis() - siguiente) > 100) siguiente = millis();   // si nos hemos retrasado, no recuperar a ráfagas

  PaqueteOrientacion p = {};
  p.magic   = MAGIC;
  p.tipo    = ORIENTACION;
  p.id      = ID_MANDO;
  p.seq     = seq++;
  p.yaw     = SIGNO_YAW   * envolver(abs_.yaw - cero.yaw);
  p.pitch   = SIGNO_PITCH * (abs_.pitch - cero.pitch);
  p.roll    = SIGNO_ROLL  * (abs_.roll - cero.roll);
  p.botones = (estable == LOW) ? 1 : 0;
  esp_now_send(macBase, (uint8_t *)&p, sizeof(p));

  // --- Estadísticas cada 5 s ---
  if (millis() - tStats >= 5000) {
    tStats += 5000;
    Serial.printf("5 s: %lu confirmados, %lu sin ACK | IMU %lu lecturas/s | yaw %+.1f pitch %+.1f roll %+.1f\n",
                  enviosOK, enviosFallo, paquetesIMU / 5, p.yaw, p.pitch, p.roll);
    enviosOK = 0; enviosFallo = 0; paquetesIMU = 0;
    enviarVersion();
  }
}
