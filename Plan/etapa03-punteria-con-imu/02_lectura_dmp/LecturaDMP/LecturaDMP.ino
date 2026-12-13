/*
  ============================================================================
  ETAPA 3 - PRUEBA 02: LECTURA DE ORIENTACIÓN CON EL DMP DEL MPU6050
  ============================================================================
  Lee yaw / pitch / roll calculados DENTRO del MPU6050 (DMP) y permite:
   - calibrar la IMU (una vez, sobre la mesa): imprime una línea con sus offsets
     para COPIARLA en la tabla OFFSETS_IMU (de este sketch, de MandoIMU y del
     firmware final). Los offsets son de la IMU, NO del ESP32: no se guardan en
     la placa, así que da igual qué ESP32-C3 del laboratorio se use;
   - calibrar el giroscopio al arrancar (mando quieto 2-3 s);
   - recentrar (el punto actual pasa a ser el 0, 0);
   - MEDIR LA DERIVA del yaw (mando quieto varios minutos);
   - encender el motor de vibración para ver si ensucia la lectura.

  Librería: "MPU6050" de Electronic Cats (Gestor de librerías).
  Monitor serie a 115200 (o Trazador serie: Herramientas -> Serial Plotter).

  Órdenes por el monitor serie (escribir la letra + Enter):
    a  calibración COMPLETA sobre una mesa plana, con el chip hacia arriba -> línea para copiar
    g  recalibrar solo el giroscopio (mando quieto, en cualquier posición)
    z  recentrar (yaw y pitch actuales = 0)
    d  empezar / terminar la medida de deriva
    v  motor de vibración ON / OFF
    s  silenciar / reanudar la impresión de ángulos
    ?  ayuda
  ============================================================================
*/
#include <Wire.h>
#include "I2Cdev.h"
#include "MPU6050_6Axis_MotionApps20.h"

// ---------------- CONFIGURACIÓN ----------------
const int PIN_SDA   = 6;
const int PIN_SCL   = 7;
const int PIN_MOTOR = 5;                    // módulo de vibración (entrada IN)
const uint32_t PERIODO_IMPRESION_MS = 50;   // 20 Hz por el monitor
const uint32_t PERIODO_DERIVA_MS    = 30000;// informe de deriva cada 30 s

// Qué IMU está conectada, para aplicar sus offsets ya medidos (misma tabla que MandoIMU):
// 0 = IMU sin calibrar, 1 = IMU "C" del cazador, 2 = IMU "P" del pájaro.
#define IMU_CONECTADA 0
const int16_t OFFSETS_IMU[3][6] = {       // acel X, Y, Z, giro X, Y, Z
  {     0,     0,    0,  0,  0,  0 },     // 0 = sin calibrar
  { -1054, -1939, 3384, 79, 27, 34 },     // 1 = IMU "C" del cazador: la de la CORREA NEGRA (calibrada 2026-12-03)
  { -1138, -5513, 2814,  8, -48, 28 },     // 2 = IMU "P" del pájaro (recalibrada soldada, 2026-12-13)
};

// Signos según cómo vaya montada la IMU en el mando (cambiarlos si un eje va al revés)
const float SIGNO_YAW = 1, SIGNO_PITCH = 1, SIGNO_ROLL = 1;

// ---------------- ESTADO ----------------
MPU6050 mpu;                 // con el include de MotionApps20, "MPU6050" ya trae el DMP
uint8_t fifo[64];
bool imuLista = false;

float yaw = 0, pitch = 0, roll = 0;        // grados, absolutos (del DMP)
float yaw0 = 0, pitch0 = 0;                // origen del recentrado
float yawAnterior = 0, yawAcumulado = 0;   // yaw "desenrollado" (sin saltos de ±180)
bool  hayAnterior = false;

bool silencio = false, motorOn = false;
bool midiendoDeriva = false;
uint32_t tDerivaInicio = 0, tDerivaInforme = 0;
float yawDerivaInicio = 0;
uint32_t paquetes = 0;

float envolver(float a) {               // lleva un ángulo a [-180, 180)
  while (a >= 180) a -= 360;
  while (a < -180) a += 360;
  return a;
}

uint8_t leerWhoAmI() {
  uint8_t b = 0;
  I2Cdev::readByte(0x68, 0x75, &b);
  return b;
}

// ---------- Offsets de la IMU (tabla en el código) ----------
bool aplicarOffsets() {
  const int16_t *o = OFFSETS_IMU[IMU_CONECTADA];
  if (IMU_CONECTADA == 0 || (o[0] == 0 && o[1] == 0 && o[2] == 0)) return false;
  mpu.setXAccelOffset(o[0]); mpu.setYAccelOffset(o[1]); mpu.setZAccelOffset(o[2]);
  mpu.setXGyroOffset(o[3]);  mpu.setYGyroOffset(o[4]);  mpu.setZGyroOffset(o[5]);
  return true;
}

void imprimirOffsets() {
  int16_t o[6] = { mpu.getXAccelOffset(), mpu.getYAccelOffset(), mpu.getZAccelOffset(),
                   mpu.getXGyroOffset(),  mpu.getYGyroOffset(),  mpu.getZGyroOffset() };
  Serial.println("\n========== OFFSETS DE ESTA IMU: copiad esta línea en OFFSETS_IMU ==========");
  Serial.printf("  { %d, %d, %d, %d, %d, %d },\n", o[0], o[1], o[2], o[3], o[4], o[5]);
  Serial.println("============================================================================");
  Serial.println("(Ya están aplicados en esta sesión: pitch y roll deben quedarse en ~0 sobre la mesa.)");
}

// ---------- Calibraciones ----------
void calibrarGiro() {
  Serial.println("\nCalibrando el giroscopio: NO MOVÁIS el mando (2-3 s)...");
  mpu.setDMPEnabled(false);
  mpu.CalibrateGyro(6);
  mpu.resetFIFO();
  mpu.setDMPEnabled(true);
  hayAnterior = false;
  Serial.println("\nGiroscopio calibrado.");
}

void calibrarTodo() {
  Serial.println("\nCalibración COMPLETA: placa sobre una mesa PLANA, con el chip hacia arriba y quieta.");
  Serial.println("Empieza en 3 s...");
  delay(3000);
  mpu.setDMPEnabled(false);
  mpu.CalibrateAccel(6);
  mpu.CalibrateGyro(6);
  imprimirOffsets();
  mpu.resetFIFO();
  mpu.setDMPEnabled(true);
  hayAnterior = false;
}

void recentrar() {
  yaw0 = yaw;
  pitch0 = pitch;
  Serial.printf("\nRecentrado: nuevo origen yaw=%.1f pitch=%.1f\n", yaw0, pitch0);
}

void ayuda() {
  Serial.println("\nÓrdenes: a=calibración completa (mesa)  g=calibrar giro  z=recentrar");
  Serial.println("         d=medir deriva  v=motor ON/OFF  s=silencio  ?=ayuda");
}

// ---------- Medida de deriva ----------
void empezarDeriva() {
  midiendoDeriva = true;
  tDerivaInicio = tDerivaInforme = millis();
  yawDerivaInicio = yawAcumulado;
  Serial.println("\n=== MEDIDA DE DERIVA: dejad el mando QUIETO. Informe cada 30 s. 'd' para terminar ===");
}

void informeDeriva(bool final) {
  float minutos = (millis() - tDerivaInicio) / 60000.0f;
  float delta = yawAcumulado - yawDerivaInicio;
  Serial.printf("%s t = %5.1f min   desvío del yaw = %+6.2f°   ->  %+.2f °/min\n",
                final ? "\n=== FIN DERIVA ===" : "[deriva]", minutos, delta,
                minutos > 0 ? delta / minutos : 0);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  pinMode(PIN_MOTOR, OUTPUT);
  digitalWrite(PIN_MOTOR, LOW);           // motor parado al arrancar

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);

  Serial.println("\n=== LECTURA DMP MPU6050 ===");
  mpu.initialize();
  uint8_t who = leerWhoAmI();
  Serial.printf("WHO_AM_I = 0x%02X %s\n", who,
                who == 0x68 ? "(MPU6050)" : who == 0x70 ? "(MPU6500)" : "(¿copia? se intenta igualmente)");
  if (who == 0x00 || who == 0xFF) {
    Serial.println("No responde la IMU: revisad los cables (VCC, GND, SDA=6, SCL=7) y pulsad RST.");
    while (true) delay(1000);
  }

  uint8_t estado = mpu.dmpInitialize();
  if (estado != 0) {
    Serial.printf("Error iniciando el DMP (código %u). 1 = fallo de memoria, 2 = fallo de configuración.\n", estado);
    while (true) delay(1000);
  }

  if (aplicarOffsets()) {
    Serial.printf("Offsets de la IMU %s aplicados (tabla OFFSETS_IMU).\n",
                  IMU_CONECTADA == 1 ? "C (cazador)" : "P (pájaro)");
  } else {
    Serial.println("IMU sin offsets (IMU_CONECTADA = 0 o fila vacía): haced la calibración con 'a' sobre la mesa.");
  }
  calibrarGiro();                       // el giroscopio se recalibra en cada arranque (cambia con la temperatura)
  imuLista = true;
  ayuda();
  Serial.println("Ojo: los primeros ~10-15 s el yaw del DMP aún se está asentando.");
}

void loop() {
  static uint32_t tImpresion = 0, tRitmo = millis();

  // ----- Órdenes por serie -----
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'a') calibrarTodo();
    else if (c == 'g') calibrarGiro();
    else if (c == 'z') recentrar();
    else if (c == 'd') { if (midiendoDeriva) { informeDeriva(true); midiendoDeriva = false; } else empezarDeriva(); }
    else if (c == 'v') { motorOn = !motorOn; digitalWrite(PIN_MOTOR, motorOn ? HIGH : LOW);
                         Serial.printf("\nMotor %s\n", motorOn ? "ON" : "OFF"); }
    else if (c == 's') silencio = !silencio;
    else if (c == '?') ayuda();
  }

  // ----- Leer el último paquete del DMP (100 Hz) -----
  if (imuLista && mpu.dmpGetCurrentFIFOPacket(fifo)) {
    Quaternion q;
    VectorFloat gravedad;
    float ypr[3];
    mpu.dmpGetQuaternion(&q, fifo);
    mpu.dmpGetGravity(&gravedad, &q);
    mpu.dmpGetYawPitchRoll(ypr, &q, &gravedad);
    yaw   = ypr[0] * 180.0f / M_PI;
    pitch = ypr[1] * 180.0f / M_PI;
    roll  = ypr[2] * 180.0f / M_PI;
    paquetes++;

    if (hayAnterior) yawAcumulado += envolver(yaw - yawAnterior);
    yawAnterior = yaw;
    hayAnterior = true;
  }

  // ----- Imprimir a 20 Hz (formato válido para el Trazador serie) -----
  if (!silencio && !midiendoDeriva && millis() - tImpresion >= PERIODO_IMPRESION_MS) {
    tImpresion = millis();
    Serial.printf("yaw:%.1f\tpitch:%.1f\troll:%.1f\n",
                  SIGNO_YAW * envolver(yaw - yaw0), SIGNO_PITCH * (pitch - pitch0), SIGNO_ROLL * roll);
  }

  // ----- Deriva -----
  if (midiendoDeriva && millis() - tDerivaInforme >= PERIODO_DERIVA_MS) {
    tDerivaInforme += PERIODO_DERIVA_MS;
    informeDeriva(false);
  }

  // ----- Ritmo del DMP cada 10 s (debe salir ~100 paquetes/s) -----
  if (millis() - tRitmo >= 10000) {
    if (silencio || midiendoDeriva) Serial.printf("[DMP] %.0f paquetes/s\n", paquetes / 10.0f);
    paquetes = 0;
    tRitmo = millis();
  }
  delay(1);   // deja correr a las demás tareas (la C3 tiene un solo núcleo)
}
