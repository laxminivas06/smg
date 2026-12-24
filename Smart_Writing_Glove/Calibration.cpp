#include "Calibration.h"
#include "Config.h"
#include <Preferences.h>
#include <math.h>

static const char *PREF_NAMESPACE = "smartglove";
static const uint16_t GYRO_CAL_SAMPLES = 100;       // ~1.0 s at 100 Hz
static const uint16_t FSR_CAL_SAMPLES  = 50;        // ~0.5 s at 100 Hz
static const int32_t  GYRO_STILL_MAX_SPAN = 1300;   // ~20 dps peak-to-peak tolerance
static const uint16_t FSR_MIN_SPAN_ADC = 60;

static CalibrationConfig cfg;
static CalibTask activeTask = CalibTask::IDLE;
static bool lastCalSuccess = true;
static String calibMessage = "Defaults/saved cal loaded";
static bool gyroCalCompletedFlag = false;

// Accumulators for non-blocking calibration
static uint16_t calSampleCount = 0;
static int64_t sumGx = 0, sumGy = 0, sumGz = 0;
static int16_t minGx = 0, maxGx = 0, minGy = 0, maxGy = 0, minGz = 0, maxGz = 0;
static uint32_t sumFsr1 = 0, sumFsr2 = 0;

// Hysteresis state for activity detection
static bool touch1State = false;
static bool touch2State = false;
static bool moveState = false;
static uint32_t lastActiveMoveMs = 0;

static void applyDefaults() {
  cfg.gyroOffsetX = 0.0f;
  cfg.gyroOffsetY = 0.0f;
  cfg.gyroOffsetZ = 0.0f;
  cfg.gyroCalibrated = false;

  cfg.fsr1Zero = DEFAULT_FSR_ZERO;
  cfg.fsr1Ref  = DEFAULT_FSR_REF_GRIP;
  cfg.fsr1ZeroCalibrated = false;
  cfg.fsr1RefCalibrated  = false;

  cfg.fsr2Zero = DEFAULT_FSR_ZERO;
  cfg.fsr2Ref  = DEFAULT_FSR_REF_GRIP;
  cfg.fsr2ZeroCalibrated = false;
  cfg.fsr2RefCalibrated  = false;

  cfg.pressureOnPct  = DEFAULT_PRESSURE_ON_PCT;
  cfg.pressureOffPct = DEFAULT_PRESSURE_OFF_PCT;
  cfg.gyroOnDps      = DEFAULT_GYRO_ON_DPS;
  cfg.gyroOffDps     = DEFAULT_GYRO_OFF_DPS;
  cfg.accOnG         = DEFAULT_ACC_ON_G;
  cfg.accOffG        = DEFAULT_ACC_OFF_G;
  cfg.activityHoldMs = DEFAULT_ACTIVITY_HOLD_MS;
}

static bool saveAllToPreferences() {
  Preferences prefs;
  if (!prefs.begin(PREF_NAMESPACE, false)) {
    return false;
  }
  prefs.putFloat("gxOff", cfg.gyroOffsetX);
  prefs.putFloat("gyOff", cfg.gyroOffsetY);
  prefs.putFloat("gzOff", cfg.gyroOffsetZ);
  prefs.putBool("gCal", cfg.gyroCalibrated);

  prefs.putUShort("f1Zero", cfg.fsr1Zero);
  prefs.putUShort("f1Ref", cfg.fsr1Ref);
  prefs.putBool("f1ZCal", cfg.fsr1ZeroCalibrated);
  prefs.putBool("f1RCal", cfg.fsr1RefCalibrated);

  prefs.putUShort("f2Zero", cfg.fsr2Zero);
  prefs.putUShort("f2Ref", cfg.fsr2Ref);
  prefs.putBool("f2ZCal", cfg.fsr2ZeroCalibrated);
  prefs.putBool("f2RCal", cfg.fsr2RefCalibrated);

  prefs.putFloat("pOn", cfg.pressureOnPct);
  prefs.putFloat("pOff", cfg.pressureOffPct);
  prefs.putFloat("gOn", cfg.gyroOnDps);
  prefs.putFloat("gOff", cfg.gyroOffDps);
  prefs.putFloat("aOn", cfg.accOnG);
  prefs.putFloat("aOff", cfg.accOffG);
  prefs.putUInt("holdMs", cfg.activityHoldMs);
  prefs.end();
  return true;
}

static void loadAllFromPreferences() {
  Preferences prefs;
  if (!prefs.begin(PREF_NAMESPACE, false)) {
    calibMessage = "Prefs open failed; using defaults";
    return;
  }

  cfg.gyroOffsetX = prefs.getFloat("gxOff", 0.0f);
  cfg.gyroOffsetY = prefs.getFloat("gyOff", 0.0f);
  cfg.gyroOffsetZ = prefs.getFloat("gzOff", 0.0f);
  cfg.gyroCalibrated = prefs.getBool("gCal", false);

  cfg.fsr1Zero = prefs.getUShort("f1Zero", DEFAULT_FSR_ZERO);
  cfg.fsr1Ref  = prefs.getUShort("f1Ref", DEFAULT_FSR_REF_GRIP);
  cfg.fsr1ZeroCalibrated = prefs.getBool("f1ZCal", false);
  cfg.fsr1RefCalibrated  = prefs.getBool("f1RCal", false);

  cfg.fsr2Zero = prefs.getUShort("f2Zero", DEFAULT_FSR_ZERO);
  cfg.fsr2Ref  = prefs.getUShort("f2Ref", DEFAULT_FSR_REF_GRIP);
  cfg.fsr2ZeroCalibrated = prefs.getBool("f2ZCal", false);
  cfg.fsr2RefCalibrated  = prefs.getBool("f2RCal", false);

  if (cfg.fsr1Ref <= cfg.fsr1Zero + FSR_MIN_SPAN_ADC) {
    cfg.fsr1Zero = DEFAULT_FSR_ZERO;
    cfg.fsr1Ref  = DEFAULT_FSR_REF_GRIP;
    cfg.fsr1ZeroCalibrated = false;
    cfg.fsr1RefCalibrated  = false;
  }
  if (cfg.fsr2Ref <= cfg.fsr2Zero + FSR_MIN_SPAN_ADC) {
    cfg.fsr2Zero = DEFAULT_FSR_ZERO;
    cfg.fsr2Ref  = DEFAULT_FSR_REF_GRIP;
    cfg.fsr2ZeroCalibrated = false;
    cfg.fsr2RefCalibrated  = false;
  }

  cfg.pressureOnPct  = prefs.getFloat("pOn", DEFAULT_PRESSURE_ON_PCT);
  cfg.pressureOffPct = prefs.getFloat("pOff", DEFAULT_PRESSURE_OFF_PCT);
  cfg.gyroOnDps      = prefs.getFloat("gOn", DEFAULT_GYRO_ON_DPS);
  cfg.gyroOffDps     = prefs.getFloat("gOff", DEFAULT_GYRO_OFF_DPS);
  cfg.accOnG         = prefs.getFloat("aOn", DEFAULT_ACC_ON_G);
  cfg.accOffG        = prefs.getFloat("aOff", DEFAULT_ACC_OFF_G);
  cfg.activityHoldMs = prefs.getUInt("holdMs", DEFAULT_ACTIVITY_HOLD_MS);
  prefs.end();

  if (cfg.gyroCalibrated || cfg.fsr1ZeroCalibrated || cfg.fsr2ZeroCalibrated ||
      cfg.fsr1RefCalibrated || cfg.fsr2RefCalibrated) {
    calibMessage = "Saved calibration loaded";
  } else {
    calibMessage = "Using default calibration";
  }
}

void initCalibration() {
  applyDefaults();
  loadAllFromPreferences();
  activeTask = CalibTask::IDLE;
  lastCalSuccess = true;
  gyroCalCompletedFlag = false;
  resetActivityDetector();
}

const CalibrationConfig &getCalibrationConfig() {
  return cfg;
}

bool startGyroCalibration(bool mpuReady) {
  if (!mpuReady) {
    lastCalSuccess = false;
    calibMessage = "Gyro cal failed: MPU6500 not ready";
    return false;
  }
  if (activeTask != CalibTask::IDLE) {
    lastCalSuccess = false;
    calibMessage = "Calibration already in progress";
    return false;
  }
  activeTask = CalibTask::GYRO_BIAS;
  calSampleCount = 0;
  sumGx = sumGy = sumGz = 0;
  minGx = minGy = minGz = 32767;
  maxGx = maxGy = maxGz = -32768;
  calibMessage = "Calibrating gyro: keep hand still...";
  return true;
}

bool startFsrZeroCalibration() {
  if (activeTask != CalibTask::IDLE) {
    lastCalSuccess = false;
    calibMessage = "Calibration already in progress";
    return false;
  }
  activeTask = CalibTask::FSR_ZERO;
  calSampleCount = 0;
  sumFsr1 = sumFsr2 = 0;
  calibMessage = "Sampling no-pressure FSR baseline...";
  return true;
}

bool startFsrRefCalibration() {
  if (activeTask != CalibTask::IDLE) {
    lastCalSuccess = false;
    calibMessage = "Calibration already in progress";
    return false;
  }
  activeTask = CalibTask::FSR_REF;
  calSampleCount = 0;
  sumFsr1 = sumFsr2 = 0;
  calibMessage = "Hold comfortable grip for FSR reference...";
  return true;
}

bool resetCalibrationDefaults() {
  if (activeTask != CalibTask::IDLE) {
    activeTask = CalibTask::IDLE;
  }
  applyDefaults();
  Preferences prefs;
  if (prefs.begin(PREF_NAMESPACE, false)) {
    prefs.clear();
    prefs.end();
  }
  saveAllToPreferences();
  resetActivityDetector();
  lastCalSuccess = true;
  calibMessage = "Calibration reset to defaults";
  return true;
}

void updateCalibrationStep(int16_t rawGx, int16_t rawGy, int16_t rawGz,
                           uint16_t fsr1Raw, uint16_t fsr2Raw, bool mpuValid) {
  if (activeTask == CalibTask::IDLE) return;

  if (activeTask == CalibTask::GYRO_BIAS) {
    if (!mpuValid) {
      activeTask = CalibTask::IDLE;
      lastCalSuccess = false;
      calibMessage = "Gyro cal aborted: MPU read error";
      return;
    }
    sumGx += rawGx;
    sumGy += rawGy;
    sumGz += rawGz;
    if (rawGx < minGx) minGx = rawGx;
    if (rawGx > maxGx) maxGx = rawGx;
    if (rawGy < minGy) minGy = rawGy;
    if (rawGy > maxGy) maxGy = rawGy;
    if (rawGz < minGz) minGz = rawGz;
    if (rawGz > maxGz) maxGz = rawGz;
    calSampleCount++;

    if (calSampleCount >= GYRO_CAL_SAMPLES) {
      int32_t spanX = (int32_t)maxGx - (int32_t)minGx;
      int32_t spanY = (int32_t)maxGy - (int32_t)minGy;
      int32_t spanZ = (int32_t)maxGz - (int32_t)minGz;
      activeTask = CalibTask::IDLE;

      if (spanX > GYRO_STILL_MAX_SPAN || spanY > GYRO_STILL_MAX_SPAN || spanZ > GYRO_STILL_MAX_SPAN) {
        lastCalSuccess = false;
        calibMessage = "Hand moved during gyro cal; retry still";
        return;
      }

      cfg.gyroOffsetX = (float)sumGx / (float)calSampleCount;
      cfg.gyroOffsetY = (float)sumGy / (float)calSampleCount;
      cfg.gyroOffsetZ = (float)sumGz / (float)calSampleCount;
      cfg.gyroCalibrated = true;
      gyroCalCompletedFlag = true;
      lastCalSuccess = true;
      bool saved = saveAllToPreferences();
      calibMessage = saved ? "Gyro calibrated & saved" : "Gyro calibrated (RAM only)";
    }
    return;
  }

  if (activeTask == CalibTask::FSR_ZERO) {
    sumFsr1 += fsr1Raw;
    sumFsr2 += fsr2Raw;
    calSampleCount++;

    if (calSampleCount >= FSR_CAL_SAMPLES) {
      uint16_t avg1 = (uint16_t)(sumFsr1 / calSampleCount);
      uint16_t avg2 = (uint16_t)(sumFsr2 / calSampleCount);
      activeTask = CalibTask::IDLE;

      cfg.fsr1Zero = (avg1 > 3500) ? 3500 : avg1;
      cfg.fsr2Zero = (avg2 > 3500) ? 3500 : avg2;
      if (cfg.fsr1Ref < cfg.fsr1Zero + 200) {
        uint32_t r = (uint32_t)cfg.fsr1Zero + 1500;
        cfg.fsr1Ref = (r > 4095) ? 4095 : (uint16_t)r;
      }
      if (cfg.fsr2Ref < cfg.fsr2Zero + 200) {
        uint32_t r = (uint32_t)cfg.fsr2Zero + 1500;
        cfg.fsr2Ref = (r > 4095) ? 4095 : (uint16_t)r;
      }
      cfg.fsr1ZeroCalibrated = true;
      cfg.fsr2ZeroCalibrated = true;
      lastCalSuccess = true;
      saveAllToPreferences();
      calibMessage = "FSR zero saved (" + String(cfg.fsr1Zero) + ", " + String(cfg.fsr2Zero) + ")";
    }
    return;
  }

  if (activeTask == CalibTask::FSR_REF) {
    sumFsr1 += fsr1Raw;
    sumFsr2 += fsr2Raw;
    calSampleCount++;

    if (calSampleCount >= FSR_CAL_SAMPLES) {
      uint16_t avg1 = (uint16_t)(sumFsr1 / calSampleCount);
      uint16_t avg2 = (uint16_t)(sumFsr2 / calSampleCount);
      activeTask = CalibTask::IDLE;

      bool updated1 = false, updated2 = false;
      if (avg1 > cfg.fsr1Zero + FSR_MIN_SPAN_ADC) {
        cfg.fsr1Ref = avg1;
        cfg.fsr1RefCalibrated = true;
        updated1 = true;
      }
      if (avg2 > cfg.fsr2Zero + FSR_MIN_SPAN_ADC) {
        cfg.fsr2Ref = avg2;
        cfg.fsr2RefCalibrated = true;
        updated2 = true;
      }

      if (!updated1 && !updated2) {
        lastCalSuccess = false;
        calibMessage = "Press FSR1/FSR2 comfortably & retry";
        return;
      }

      lastCalSuccess = true;
      saveAllToPreferences();
      calibMessage = "FSR ref saved (" +
                     String(updated1 ? String(cfg.fsr1Ref) : String("keep")) + ", " +
                     String(updated2 ? String(cfg.fsr2Ref) : String("keep")) + ")";
    }
  }
}

bool isCalibrationActive() { return activeTask != CalibTask::IDLE; }
CalibTask getActiveCalibTask() { return activeTask; }

const char *getCalibTaskName() {
  switch (activeTask) {
    case CalibTask::GYRO_BIAS: return "gyro_bias";
    case CalibTask::FSR_ZERO:  return "fsr_zero";
    case CalibTask::FSR_REF:   return "fsr_ref";
    default:                   return "idle";
  }
}

bool didLastCalibSucceed() { return lastCalSuccess; }
const String &getCalibStatusMessage() { return calibMessage; }

bool consumeGyroCalCompleted() {
  if (!gyroCalCompletedFlag) return false;
  gyroCalCompletedFlag = false;
  return true;
}

float computeFsrPercent(uint16_t raw, uint16_t zeroAdc, uint16_t refAdc) {
  if (refAdc <= zeroAdc + 10) return 0.0f;
  if (raw <= zeroAdc) return 0.0f;
  float pct = ((float)(raw - zeroAdc) * 100.0f) / (float)(refAdc - zeroAdc);
  if (pct < 0.0f) pct = 0.0f;
  if (pct > 100.0f) pct = 100.0f;
  return pct;
}

ActivitySnapshot updateActivityDetector(float fsr1Pct, float fsr2Pct,
                                        float gyroMagDps, float dynAccG,
                                        uint32_t nowMs) {
  // Independent per-finger touch hysteresis
  if (!touch1State && fsr1Pct >= cfg.pressureOnPct) touch1State = true;
  else if (touch1State && fsr1Pct <= cfg.pressureOffPct) touch1State = false;

  if (!touch2State && fsr2Pct >= cfg.pressureOnPct) touch2State = true;
  else if (touch2State && fsr2Pct <= cfg.pressureOffPct) touch2State = false;

  // Hand movement detection with hysteresis + hold window
  bool aboveMoveOn  = (gyroMagDps >= cfg.gyroOnDps) || (dynAccG >= cfg.accOnG);
  bool belowMoveOff = (gyroMagDps <= cfg.gyroOffDps) && (dynAccG <= cfg.accOffG);

  if (aboveMoveOn) {
    moveState = true;
    lastActiveMoveMs = nowMs;
  } else if (moveState) {
    if (!belowMoveOff) {
      lastActiveMoveMs = nowMs;
    } else if (nowMs - lastActiveMoveMs >= cfg.activityHoldMs) {
      moveState = false;
    }
  }

  ActivitySnapshot snap;
  snap.touch1 = touch1State;
  snap.touch2 = touch2State;
  snap.pressureActive = touch1State || touch2State;
  snap.gripDetected = touch1State && touch2State;
  snap.movementActive = moveState;

  // Never classify finger pressure alone as confirmed/possible writing
  if (snap.pressureActive && snap.movementActive) {
    snap.state = ActivityState::POSSIBLE_WRITING;
  } else if (snap.pressureActive) {
    snap.state = ActivityState::PRESSURE_ONLY;
  } else if (snap.movementActive) {
    snap.state = ActivityState::MOVEMENT_ONLY;
  } else {
    snap.state = ActivityState::IDLE;
  }
  return snap;
}

void resetActivityDetector() {
  touch1State = false;
  touch2State = false;
  moveState = false;
  lastActiveMoveMs = 0;
}

const char *activityStateLabel(ActivityState state) {
  switch (state) {
    case ActivityState::PRESSURE_ONLY:    return "Finger pressure detected";
    case ActivityState::MOVEMENT_ONLY:    return "Hand movement detected";
    case ActivityState::POSSIBLE_WRITING: return "Possible writing activity";
    default:                              return "Idle";
  }
}

bool updateActivityThresholds(float pOn, float pOff,
                              float gOn, float gOff,
                              float aOn, float aOff,
                              uint32_t holdMs, String &outMsg) {
  if (pOn < 2.0f || pOn > 90.0f || pOff < 0.5f || pOff >= pOn) {
    outMsg = "Invalid pressure thresholds (require 0.5 <= off < on <= 90)";
    return false;
  }
  if (gOn < 1.0f || gOn > 200.0f || gOff < 0.2f || gOff >= gOn) {
    outMsg = "Invalid gyro thresholds (require 0.2 <= off < on <= 200)";
    return false;
  }
  if (aOn < 0.01f || aOn > 1.5f || aOff < 0.005f || aOff >= aOn) {
    outMsg = "Invalid accel thresholds (require 0.005 <= off < on <= 1.5)";
    return false;
  }
  if (holdMs > 3000) {
    outMsg = "Hold time must be <= 3000 ms";
    return false;
  }

  cfg.pressureOnPct  = pOn;
  cfg.pressureOffPct = pOff;
  cfg.gyroOnDps      = gOn;
  cfg.gyroOffDps     = gOff;
  cfg.accOnG         = aOn;
  cfg.accOffG        = aOff;
  cfg.activityHoldMs = holdMs;

  saveAllToPreferences();
  outMsg = "Activity thresholds updated & saved";
  return true;
}
