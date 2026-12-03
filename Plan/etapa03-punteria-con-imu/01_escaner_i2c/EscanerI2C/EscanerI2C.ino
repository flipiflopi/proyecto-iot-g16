/*
  ============================================================================
  ETAPA 3 - PRUEBA 01: ESCÁNER I2C + IDENTIFICAR LA IMU
  ============================================================================
  Comprueba el cableado de la IMU (GY-521 / MPU6050) SIN librerías:
   1) Busca dispositivos en el bus I2C (SDA = GPIO6, SCL = GPIO7).
   2) Si hay algo en 0x68 / 0x69, lee WHO_AM_I para saber qué chip es de verdad
      (abundan las copias del MPU6050).
   3) Despierta el sensor y muestra la aceleración en g: si movéis la placa,
      los números tienen que cambiar, y quieta sobre la mesa |a| ≈ 1 g.

  Monitor serie a 115200. Repite cada 2 s.
  NO necesita librerías externas.
  ============================================================================
*/
#include <Wire.h>

// ---------------- CONFIGURACIÓN ----------------
// GPIO8 = LED RGB y GPIO9 = BOOT en la C3: NO usar los pines I2C por defecto (8/9).
const int PIN_SDA = 6;
const int PIN_SCL = 7;

// Registros del MPU6050
const uint8_t REG_PWR_MGMT_1   = 0x6B;
const uint8_t REG_ACCEL_XOUT_H = 0x3B;
const uint8_t REG_WHO_AM_I     = 0x75;

bool leerRegistros(uint8_t dir, uint8_t reg, uint8_t *buf, uint8_t n) {
  Wire.beginTransmission(dir);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(dir, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

bool escribirRegistro(uint8_t dir, uint8_t reg, uint8_t valor) {
  Wire.beginTransmission(dir);
  Wire.write(reg);
  Wire.write(valor);
  return Wire.endTransmission() == 0;
}

const char *nombreChip(uint8_t who) {
  switch (who) {
    case 0x68: return "MPU6050 (auténtico)";
    case 0x70: return "MPU6500 (vale, pero algunas librerías lo rechazan)";
    case 0x71: return "MPU9250";
    case 0x73: return "MPU9255";
    case 0x72: return "copia / clon (probad la prueba 02 igualmente)";
    default:   return "desconocido: copia o no es un MPU (probad la prueba 02 igualmente)";
  }
}

void probarIMU(uint8_t dir) {
  uint8_t who = 0;
  if (!leerRegistros(dir, REG_WHO_AM_I, &who, 1)) {
    Serial.println("    No se pudo leer WHO_AM_I");
    return;
  }
  Serial.printf("    WHO_AM_I = 0x%02X -> %s\n", who, nombreChip(who));

  // Despertar (al encender está dormido) y leer aceleración (±2 g -> 16384 = 1 g)
  escribirRegistro(dir, REG_PWR_MGMT_1, 0x00);
  delay(10);
  uint8_t b[8];
  if (!leerRegistros(dir, REG_ACCEL_XOUT_H, b, 8)) {
    Serial.println("    No se pudo leer la aceleración");
    return;
  }
  int16_t ax = (b[0] << 8) | b[1];
  int16_t ay = (b[2] << 8) | b[3];
  int16_t az = (b[4] << 8) | b[5];
  int16_t t  = (b[6] << 8) | b[7];
  float gx = ax / 16384.0f, gy = ay / 16384.0f, gz = az / 16384.0f;
  float modulo = sqrtf(gx * gx + gy * gy + gz * gz);
  Serial.printf("    Acel: x=%+.2f  y=%+.2f  z=%+.2f g   |a|=%.2f g   temp=%.1f ºC\n",
                gx, gy, gz, modulo, t / 340.0f + 36.53f);
  if (modulo < 0.7f || modulo > 1.3f)
    Serial.println("    ⚠️  |a| debería ser ~1 g con la placa quieta. ¿Sensor dañado o copia rara?");
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000);   // 100 kHz para el escáner: lo más tolerante con cables largos
  Serial.printf("\nEscáner I2C  (SDA = GPIO%d, SCL = GPIO%d)\n", PIN_SDA, PIN_SCL);
}

void loop() {
  int encontrados = 0;
  Serial.println("\n--- Buscando dispositivos I2C ---");
  for (uint8_t dir = 1; dir < 127; dir++) {
    Wire.beginTransmission(dir);
    if (Wire.endTransmission() == 0) {
      encontrados++;
      Serial.printf("  Encontrado en 0x%02X", dir);
      if (dir == 0x68 || dir == 0x69) {
        Serial.printf("  (IMU con AD0 a %s)\n", dir == 0x68 ? "GND o sin conectar" : "3,3 V");
        probarIMU(dir);
      } else {
        Serial.println();
      }
    }
  }
  if (encontrados == 0) {
    Serial.println("  Nada. Revisad: VCC a 3V3, GND, SDA->GPIO6, SCL->GPIO7, soldaduras de los pines.");
    Serial.println("  ¿SDA y SCL cambiados? Probad a intercambiarlos (o a cambiar PIN_SDA/PIN_SCL).");
  }
  delay(2000);
}
