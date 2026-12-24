#include "Config.h"
#include "Sensors.h"
#include <Wire.h>

static uint8_t addr = 0;
static int32_t offsetGX = 0, offsetGY = 0, offsetGZ = 0;

static bool writeReg(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(addr); Wire.write(reg); Wire.write(value);
  return Wire.endTransmission() == 0;
}
static bool readBlock(uint8_t reg, uint8_t *buf, uint8_t len) {
  Wire.beginTransmission(addr); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(addr, len) != len) return false;
  for (uint8_t i=0; i<len; i++) buf[i] = Wire.read();
  return true;
}
static int16_t be16(uint8_t h, uint8_t l) { return (int16_t)(((uint16_t)h << 8) | l); }

void initSensors() {
  Wire.beginTransmission(0x68);
  if (Wire.endTransmission() == 0) addr = 0x68;
  else { Wire.beginTransmission(0x69); if (Wire.endTransmission() == 0) addr = 0x69; }
  if (!addr) { Serial.println("MPU not detected at 0x68/0x69; check wiring/AD0."); return; }
  writeReg(0x6B, 0x00); delay(100);       // wake sensor
  writeReg(0x1C, 0x00);                  // accelerometer +/-2g
  writeReg(0x1B, 0x00);                  // gyro +/-250 dps
  writeReg(0x1A, 0x03);                  // DLPF
  Serial.printf("MPU responding at 0x%02X\n", addr);
}

void readSensors(SensorData &d) {
  d.fsr1 = analogRead(PIN_FSR1);
  d.fsr2 = analogRead(PIN_FSR2);
  d.mpuAddress = addr;
  if (!addr) { d.mpuOK = false; return; }
  uint8_t b[14];
  if (!readBlock(0x3B, b, 14)) { d.mpuOK = false; return; }
  int16_t ax = be16(b[0],b[1]), ay = be16(b[2],b[3]), az = be16(b[4],b[5]);
  int16_t tr = be16(b[6],b[7]);
  int16_t gx = be16(b[8],b[9]), gy = be16(b[10],b[11]), gz = be16(b[12],b[13]);
  d.ax = ax / 16384.0f; d.ay = ay / 16384.0f; d.az = az / 16384.0f;
  d.gx = (gx - offsetGX) / 131.0f; d.gy = (gy - offsetGY) / 131.0f; d.gz = (gz - offsetGZ) / 131.0f;
  d.temperature = tr / 333.87f + 21.0f;
  d.mpuOK = true;
}

void calibrateSensors() {
  if (!addr) return;
  int64_t sx=0, sy=0, sz=0;
  for (int i=0; i<100; i++) {
    uint8_t b[14];
    if (readBlock(0x3B,b,14)) { sx += be16(b[8],b[9]); sy += be16(b[10],b[11]); sz += be16(b[12],b[13]); }
    delay(5);
  }
  offsetGX = sx/100; offsetGY = sy/100; offsetGZ = sz/100;
}
