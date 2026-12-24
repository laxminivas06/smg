#include "Controls.h"
#include "Config.h"
#include "Sensors.h"
#include "DisplayUI.h"
#include "Storage.h"
#include "Calibration.h"
#include <Keypad.h>

extern SensorData sensor;

static Keypad keypad = Keypad(
    makeKeymap((char (*)[KEYPAD_COLS])KEYMAP),
    (byte *)ROW_PINS,
    (byte *)COL_PINS,
    KEYPAD_ROWS,
    KEYPAD_COLS);

static String statusMessage = "Ready";
static String lastActiveKey = "-";
static uint32_t lastKeyTimeMs = 0;
static uint32_t lastCalibKeyMs = 0;
static char lastAcceptedKey = 0;
static bool wasCalibActive = false;
static bool wasDiagRunning = false;
static bool wasTestRecActive = false;

void initControls() {
  keypad.setDebounceTime(45);
  keypad.setHoldTime(500);
  statusMessage = "Ready";
  lastActiveKey = "-";
}

char readKeypad() {
  char rawKey = keypad.getKey();
  if (!rawKey) return 0;

  // Completely ignore the 9 disabled keys
  if (!isActiveKeypadKey(rawKey)) {
    return 0;
  }

  uint32_t now = millis();
  if (rawKey == 'C' && lastCalibKeyMs != 0 && (now - lastCalibKeyMs < CALIB_COOLDOWN_MS)) {
    return 0;
  }
  if (lastKeyTimeMs != 0) {
    if (rawKey == lastAcceptedKey && (now - lastKeyTimeMs < KEY_COOLDOWN_MS)) {
      return 0;
    }
    if (now - lastKeyTimeMs < 120) {
      return 0;
    }
  }

  lastAcceptedKey = rawKey;
  lastKeyTimeMs = now;
  if (rawKey == 'C') {
    lastCalibKeyMs = now;
  }
  lastActiveKey = String(rawKey);
  return rawKey;
}

CommandResult executeCommand(GloveCommand cmd, const char *source) {
  CommandResult res;
  res.ok = true;

  switch (cmd) {
    case GloveCommand::START_RECORDING:
      if (isRecording()) {
        res.message = "Already recording " + getCurrentSessionName();
      } else if (startRecording()) {
        res.message = "Recording " + getCurrentSessionName();
      } else {
        res.ok = false;
        res.message = "Start failed: " + storageErrorText();
      }
      break;

    case GloveCommand::STOP_RECORDING:
      if (!isRecording()) {
        res.message = "Recording already stopped";
      } else if (stopRecording()) {
        res.message = "Stopped (" + String((unsigned long)getSessionSampleCount()) + " samples)";
      } else {
        res.ok = false;
        res.message = "Stop error: " + storageErrorText();
      }
      break;

    case GloveCommand::SAVE_SESSION:
      if (!storageReady()) {
        res.ok = false;
        res.message = "Save failed: " + storageErrorText();
      } else if (saveSession()) {
        res.message = "Saved " + getCurrentSessionName() +
                      " (" + String((unsigned long)getSessionSampleCount()) + " rows)";
      } else {
        res.ok = false;
        res.message = "No active session to save";
      }
      break;

    case GloveCommand::NEW_SESSION:
      if (newSession()) {
        res.message = "Created " + getCurrentSessionName();
      } else {
        res.ok = false;
        res.message = "New session failed: " + storageErrorText();
      }
      break;

    case GloveCommand::CALIBRATE_GYRO:
      wasCalibActive = startGyroCalibration(sensor.mpuOK);
      res.ok = wasCalibActive;
      res.message = getCalibStatusMessage();
      break;

    case GloveCommand::CALIBRATE_FSR_ZERO:
      wasCalibActive = startFsrZeroCalibration();
      res.ok = wasCalibActive;
      res.message = getCalibStatusMessage();
      break;

    case GloveCommand::CALIBRATE_FSR_REF:
      wasCalibActive = startFsrRefCalibration();
      res.ok = wasCalibActive;
      res.message = getCalibStatusMessage();
      break;

    case GloveCommand::CALIBRATE_RESET:
      res.ok = resetCalibrationDefaults();
      res.message = getCalibStatusMessage();
      break;

    case GloveCommand::OLED_NEXT_PAGE:
      pageNext();
      res.message = "OLED page " + String(getDisplayPage() + 1) + "/" + String(OLED_PAGE_COUNT);
      break;

    case GloveCommand::OLED_PREV_PAGE:
      pagePrevious();
      res.message = "OLED page " + String(getDisplayPage() + 1) + "/" + String(OLED_PAGE_COUNT);
      break;

    case GloveCommand::OLED_HOME_PAGE:
      setDisplayPage(0);
      res.message = "OLED home (1/" + String(OLED_PAGE_COUNT) + ")";
      break;

    case GloveCommand::CLEAR_DASHBOARD_VIS:
      resetOrientationEstimate();
      resetActivityDetector();
      res.message = "Visualization & relative yaw cleared";
      break;

    case GloveCommand::RETRY_STORAGE:
      if (isRecording() || isTestRecordingActive() || isSdDiagRunning()) {
        res.ok = false;
        res.message = "Blocked during active recording or SD test";
      } else {
        res.ok = reinitStorage();
        res.message = res.ok ? ("MicroSD ready (" + String((unsigned long)getSavedSessionCount()) + " files)")
                             : ("MicroSD error: " + storageErrorText());
      }
      break;

    case GloveCommand::RUN_SD_DIAG: {
      String msg;
      res.ok = startSdDiagTest(&msg);
      res.message = msg;
      break;
    }

    case GloveCommand::REFRESH_SD_INFO: {
      String msg;
      res.ok = refreshStorageInfo(&msg);
      res.message = msg;
      break;
    }

    case GloveCommand::RUN_TEST_RECORDING: {
      String msg;
      res.ok = startTestRecording(&msg);
      res.message = msg;
      break;
    }

    default:
      res.ok = false;
      res.message = "Unknown command";
      break;
  }

  statusMessage = res.message;
  Serial.printf("[%s] %s (%s)\n", source ? source : "CMD",
                res.message.c_str(), res.ok ? "OK" : "ERR");
  return res;
}

CommandResult executeKeypadKey(char key) {
  switch (key) {
    case '1': return executeCommand(GloveCommand::SAVE_SESSION, "KEY_1");
    case '2': return executeCommand(GloveCommand::OLED_NEXT_PAGE, "KEY_2");
    case '3': return executeCommand(GloveCommand::OLED_PREV_PAGE, "KEY_3");
    case 'A': return executeCommand(GloveCommand::START_RECORDING, "KEY_A");
    case 'B': return executeCommand(GloveCommand::STOP_RECORDING, "KEY_B");
    case 'C': return executeCommand(GloveCommand::CALIBRATE_GYRO, "KEY_C");
    case '0': return executeCommand(GloveCommand::OLED_HOME_PAGE, "KEY_0");
    default: {
      CommandResult ignored;
      ignored.ok = false;
      ignored.message = "Disabled key";
      return ignored;
    }
  }
}

const String &getLastStatusMessage() { return statusMessage; }
void setStatusMessage(const String &msg) { statusMessage = msg; }
const String &getLastActiveKey() { return lastActiveKey; }

void syncCalibrationStatus() {
  bool active = isCalibrationActive();
  if (wasCalibActive && !active) {
    statusMessage = getCalibStatusMessage();
    Serial.printf("[CALIB] %s\n", statusMessage.c_str());
  }
  wasCalibActive = active;

  bool diagNow = isSdDiagRunning();
  if (wasDiagRunning && !diagNow) {
    statusMessage = getSdDiagResult().summary;
  }
  wasDiagRunning = diagNow;

  bool testRecNow = isTestRecordingActive();
  if (wasTestRecActive && !testRecNow) {
    statusMessage = getTestRecResult().summary;
    Serial.printf("[TEST_REC] %s\n", statusMessage.c_str());
  }
  wasTestRecActive = testRecNow;
}
