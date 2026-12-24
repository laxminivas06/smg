#include "Config.h"
#include "Sensors.h"
#include "Calibration.h"
#include <Wire.h>
#include <math.h>

static uint8_t mpuAddr = 0;
static uint8_t mpuWho = 0;
static uint8_t consecutiveErrors = 0;
static uint32_t lastRecoveryAttemptMs = 0;

static bool filterSeeded = false;
static uint32_t lastFusionUs = 0;
static float estRoll = 0.0f;
static float estPitch = 0.0f;
static float estRelYaw = 0.0f;

static bool writeReg(uint8_t devAddr, uint8_t reg, uint8_t value) {
  Wire.beginTransmission(devAddr);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

static bool readBlock(uint8_t devAddr, uint8_t reg, uint8_t *buf, uint8_t len) {
  Wire.beginTransmission(devAddr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(devAddr, len) != len) return false;
  for (uint8_t i = 0; i < len; i++) {
    buf[i] = Wire.read();
  }
  return true;
}

static int16_t be16(uint8_t h, uint8_t l) {
  return (int16_t)(((uint16_t)h << 8) | l);
}

static float unwrapAngleDelta(float target, float current) {
  float diff = target - current;
  while (diff > 180.0f) diff -= 360.0f;
  while (diff < -180.0f) diff += 360.0f;
  return diff;
}

static float wrapAngle180(float angle) {
  while (angle > 180.0f) angle -= 360.0f;
  while (angle < -180.0f) angle += 360.0f;
  return angle;
}

static uint16_t readFsrAveraged(uint8_t pin) {
  uint32_t acc = 0;
  for (int i = 0; i < 4; i++) {
    acc += (uint32_t)analogRead(pin);
  }
  return (uint16_t)(acc >> 2);
}

static bool probeAndConfigureMpu(bool allowResetDelay) {
  const uint8_t candidates[2] = {MPU_ADDR_PRIMARY, MPU_ADDR_ALT};
  mpuAddr = 0;
  mpuWho = 0;

  for (uint8_t i = 0; i < 2; i++) {
    uint8_t addr = candidates[i];
    uint8_t who = 0;
    if (readBlock(addr, MPU_WHO_AM_I_REG, &who, 1)) {
      mpuWho = who;
      if (who == MPU_WHO_AM_I_EXPECTED) {
        mpuAddr = addr;
        break;
      } else {
        Serial.printf("I2C device at 0x%02X returned unexpected WHO_AM_I=0x%02X (expected 0x%02X)\n",
                      addr, who, MPU_WHO_AM_I_EXPECTED);
      }
    }
  }

  if (!mpuAddr) {
    return false;
  }

  if (allowResetDelay) {
    writeReg(mpuAddr, 0x6B, 0x80);  // Device reset
    delay(50);
  }

  bool ok = true;
  ok &= writeReg(mpuAddr, 0x6B, 0x01);                 // Wake with PLL X gyro clock
  if (allowResetDelay) delay(15);
  ok &= writeReg(mpuAddr, 0x19, 0x09);                 // SMPLRT_DIV = 9 (100 Hz internal)
  ok &= writeReg(mpuAddr, 0x1A, 0x03);                 // DLPF ~41 Hz
  ok &= writeReg(mpuAddr, 0x1B, MPU_GYRO_FS_CFG);      // Gyro +/-500 dps
  ok &= writeReg(mpuAddr, 0x1C, MPU_ACCEL_FS_CFG);     // Accel +/-2g
  ok &= writeReg(mpuAddr, 0x1D, 0x03);                 // Accel DLPF ~41 Hz
  return ok;
}

void initSensors() {
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_FSR1, ADC_11db);
  analogSetPinAttenuation(PIN_FSR2, ADC_11db);

  filterSeeded = false;
  lastFusionUs = micros();
  consecutiveErrors = 0;

  if (probeAndConfigureMpu(true)) {
    Serial.printf("MPU6500 verified at 0x%02X (WHO_AM_I=0x%02X)\n", mpuAddr, mpuWho);
  } else {
    Serial.println("MPU6500 not detected/verified at 0x68 or 0x69; check SDA/SCL/AD0 wiring.");
  }
}

void resetOrientationEstimate() {
  filterSeeded = false;
  estRelYaw = 0.0f;
}

void readSensors(SensorData &d) {
  uint32_t nowMs = millis();
  uint32_t nowUs = micros();
  float dt = (float)(nowUs - lastFusionUs) * 1e-6f;
  lastFusionUs = nowUs;
  if (dt < 0.001f || dt > 0.25f) {
    dt = (float)SENSOR_INTERVAL_MS * 0.001f;
  }

  // Always sample FSRs on ADC1 even if MPU6500 is temporarily disconnected
  const CalibrationConfig &cal = getCalibrationConfig();
  d.fsr1 = (int)readFsrAveraged(PIN_FSR1);
  d.fsr2 = (int)readFsrAveraged(PIN_FSR2);
  d.fsr1Pct = computeFsrPercent((uint16_t)d.fsr1, cal.fsr1Zero, cal.fsr1Ref);
  d.fsr2Pct = computeFsrPercent((uint16_t)d.fsr2, cal.fsr2Zero, cal.fsr2Ref);

  d.mpuAddress = mpuAddr;
  d.mpuWhoAmI = mpuWho;

  bool mpuSampleValid = false;
  if (mpuAddr != 0) {
    uint8_t b[14];
    if (readBlock(mpuAddr, 0x3B, b, 14)) {
      consecutiveErrors = 0;
      mpuSampleValid = true;
      d.mpuOK = true;

      int16_t rawAx = be16(b[0], b[1]);
      int16_t rawAy = be16(b[2], b[3]);
      int16_t rawAz = be16(b[4], b[5]);
      int16_t rawTr = be16(b[6], b[7]);
      d.rawGx = be16(b[8], b[9]);
      d.rawGy = be16(b[10], b[11]);
      d.rawGz = be16(b[12], b[13]);

      d.ax = (float)rawAx / MPU_ACCEL_LSB_PER_G;
      d.ay = (float)rawAy / MPU_ACCEL_LSB_PER_G;
      d.az = (float)rawAz / MPU_ACCEL_LSB_PER_G;

      // Update non-blocking calibration state machine before applying offsets
      updateCalibrationStep(d.rawGx, d.rawGy, d.rawGz,
                            (uint16_t)d.fsr1, (uint16_t)d.fsr2, true);
      if (consumeGyroCalCompleted()) {
        estRelYaw = 0.0f;
        filterSeeded = false;
      }

      const CalibrationConfig &calNow = getCalibrationConfig();
      d.gx = ((float)d.rawGx - calNow.gyroOffsetX) / MPU_GYRO_LSB_PER_DPS;
      d.gy = ((float)d.rawGy - calNow.gyroOffsetY) / MPU_GYRO_LSB_PER_DPS;
      d.gz = ((float)d.rawGz - calNow.gyroOffsetZ) / MPU_GYRO_LSB_PER_DPS;
      d.temperature = ((float)rawTr / 333.87f) + 21.0f;

      // Complementary filter for roll & pitch + relative yaw integration
      float accNorm = sqrtf(d.ax * d.ax + d.ay * d.ay + d.az * d.az);
      d.dynAcc = fabsf(accNorm - 1.0f);
      d.gyroMag = sqrtf(d.gx * d.gx + d.gy * d.gy + d.gz * d.gz);

      float accRoll = atan2f(d.ay, d.az) * 57.2957795f;
      float accPitch = atan2f(-d.ax, sqrtf(d.ay * d.ay + d.az * d.az)) * 57.2957795f;

      if (!filterSeeded) {
        estRoll = accRoll;
        estPitch = accPitch;
        filterSeeded = true;
      } else {
        float predRoll = estRoll + d.gx * dt;
        float predPitch = estPitch + d.gy * dt;

        // Only blend accelerometer tilt when linear acceleration is moderate
        if (accNorm >= 0.72f && accNorm <= 1.28f) {
          const float tau = 0.48f;
          float alpha = tau / (tau + dt);
          estRoll = wrapAngle180(predRoll + (1.0f - alpha) * unwrapAngleDelta(accRoll, predRoll));
          estPitch = predPitch + (1.0f - alpha) * (accPitch - predPitch);
        } else {
          estRoll = wrapAngle180(predRoll);
          estPitch = predPitch;
        }
      }

      // Deadbanded relative yaw (unreferenced; drifts over time without magnetometer)
      float gzEff = (fabsf(d.gz) < 0.35f) ? 0.0f : d.gz;
      estRelYaw = wrapAngle180(estRelYaw + gzEff * dt);

      d.roll = estRoll;
      d.pitch = estPitch;
      d.relYaw = estRelYaw;
    } else {
      d.mpuErrorCount++;
      if (consecutiveErrors < 255) consecutiveErrors++;
      if (consecutiveErrors >= 5) {
        d.mpuOK = false;
        d.gyroMag = 0.0f;
        d.dynAcc = 0.0f;
      }
      updateCalibrationStep(0, 0, 0, (uint16_t)d.fsr1, (uint16_t)d.fsr2, false);
    }
  } else {
    d.mpuOK = false;
    updateCalibrationStep(0, 0, 0, (uint16_t)d.fsr1, (uint16_t)d.fsr2, false);
  }

  // Non-blocking I2C recovery when MPU6500 is absent or drops communication
  if (!mpuSampleValid && (mpuAddr == 0 || consecutiveErrors >= 5)) {
    if (nowMs - lastRecoveryAttemptMs >= 1000) {
      lastRecoveryAttemptMs = nowMs;
      if (probeAndConfigureMpu(false)) {
        consecutiveErrors = 0;
        d.mpuOK = true;
        d.mpuAddress = mpuAddr;
        d.mpuWhoAmI = mpuWho;
        Serial.printf("MPU6500 recovered at 0x%02X\n", mpuAddr);
      }
    }
  }

  ActivitySnapshot act = updateActivityDetector(
      d.fsr1Pct, d.fsr2Pct,
      d.mpuOK ? d.gyroMag : 0.0f,
      d.mpuOK ? d.dynAcc : 0.0f,
      nowMs);
  d.touch1 = act.touch1;
  d.touch2 = act.touch2;
  d.gripDetected = act.gripDetected;
  d.activity = act.state;
  d.sampleCount++;
}
