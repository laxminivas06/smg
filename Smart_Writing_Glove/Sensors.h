#pragma once
#include <Arduino.h>
#include "Calibration.h"

struct SensorData {
  bool mpuOK = false;
  uint8_t mpuAddress = 0;
  uint8_t mpuWhoAmI = 0;
  uint32_t mpuErrorCount = 0;

  float ax = 0.0f, ay = 0.0f, az = 0.0f;
  float gx = 0.0f, gy = 0.0f, gz = 0.0f;
  int16_t rawGx = 0, rawGy = 0, rawGz = 0;

  float roll = 0.0f;
  float pitch = 0.0f;
  float relYaw = 0.0f;       // Unreferenced relative yaw (subject to gyro integration drift)
  float temperature = 0.0f;

  int fsr1 = 0;
  int fsr2 = 0;
  float fsr1Pct = 0.0f;      // Calibrated relative pressure %
  float fsr2Pct = 0.0f;      // Calibrated relative pressure %

  bool touch1 = false;
  bool touch2 = false;
  bool gripDetected = false;

  float gyroMag = 0.0f;
  float dynAcc = 0.0f;
  ActivityState activity = ActivityState::IDLE;
  uint32_t sampleCount = 0;
};

void initSensors();
void readSensors(SensorData &data);
void resetOrientationEstimate();
