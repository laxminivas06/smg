#pragma once
#include <Arduino.h>

enum class ActivityState : uint8_t {
  IDLE = 0,
  PRESSURE_ONLY = 1,
  MOVEMENT_ONLY = 2,
  POSSIBLE_WRITING = 3
};

enum class CalibTask : uint8_t {
  IDLE = 0,
  GYRO_BIAS,
  FSR_ZERO,
  FSR_REF
};

struct CalibrationConfig {
  // Gyroscope zero-rate offsets (raw LSB at configured gyro full-scale)
  float gyroOffsetX = 0.0f;
  float gyroOffsetY = 0.0f;
  float gyroOffsetZ = 0.0f;
  bool gyroCalibrated = false;

  // Independent FSR calibration (ADC counts: no-pressure zero -> comfortable reference grip)
  uint16_t fsr1Zero = 40;
  uint16_t fsr1Ref  = 2600;
  bool fsr1ZeroCalibrated = false;
  bool fsr1RefCalibrated  = false;

  uint16_t fsr2Zero = 40;
  uint16_t fsr2Ref  = 2600;
  bool fsr2ZeroCalibrated = false;
  bool fsr2RefCalibrated  = false;

  // Configurable activity detection thresholds with hysteresis
  float pressureOnPct  = 12.0f;
  float pressureOffPct = 6.0f;
  float gyroOnDps      = 10.0f;
  float gyroOffDps     = 5.0f;
  float accOnG         = 0.08f;
  float accOffG        = 0.04f;
  uint32_t activityHoldMs = 350;
};

struct ActivitySnapshot {
  ActivityState state = ActivityState::IDLE;
  bool touch1 = false;
  bool touch2 = false;
  bool pressureActive = false;
  bool gripDetected = false;
  bool movementActive = false;
};

void initCalibration();
const CalibrationConfig &getCalibrationConfig();

// Non-blocking calibration triggers
bool startGyroCalibration(bool mpuReady);
bool startFsrZeroCalibration();
bool startFsrRefCalibration();
bool resetCalibrationDefaults();

// Called from 100 Hz sensor sampling loop; completes asynchronously without blocking
void updateCalibrationStep(int16_t rawGx, int16_t rawGy, int16_t rawGz,
                           uint16_t fsr1Raw, uint16_t fsr2Raw, bool mpuValid);

bool isCalibrationActive();
CalibTask getActiveCalibTask();
const char *getCalibTaskName();
bool didLastCalibSucceed();
const String &getCalibStatusMessage();
bool consumeGyroCalCompleted();

// Pressure scaling (relative percentage 0..100% between zero baseline and reference grip)
float computeFsrPercent(uint16_t raw, uint16_t zeroAdc, uint16_t refAdc);

// Activity classification with hysteresis & hold window
ActivitySnapshot updateActivityDetector(float fsr1Pct, float fsr2Pct,
                                        float gyroMagDps, float dynAccG,
                                        uint32_t nowMs);
void resetActivityDetector();
const char *activityStateLabel(ActivityState state);

// Threshold management (persisted via ESP32 Preferences)
bool updateActivityThresholds(float pOn, float pOff,
                              float gOn, float gOff,
                              float aOn, float aOff,
                              uint32_t holdMs, String &outMsg);
