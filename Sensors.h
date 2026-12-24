#pragma once
#include <Arduino.h>

struct SensorData {
  bool mpuOK = false;
  uint8_t mpuAddress = 0;
  float ax = 0, ay = 0, az = 0;
  float gx = 0, gy = 0, gz = 0;
  float temperature = 0;
  int fsr1 = 0, fsr2 = 0;
};

void initSensors();
void readSensors(SensorData &data);
void calibrateSensors();
