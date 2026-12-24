#pragma once
#include <Arduino.h>

enum class GloveCommand : uint8_t {
  NONE = 0,
  START_RECORDING,
  STOP_RECORDING,
  SAVE_SESSION,
  NEW_SESSION,
  CALIBRATE_GYRO,
  CALIBRATE_FSR_ZERO,
  CALIBRATE_FSR_REF,
  CALIBRATE_RESET,
  OLED_NEXT_PAGE,
  OLED_PREV_PAGE,
  OLED_HOME_PAGE,
  CLEAR_DASHBOARD_VIS,
  RETRY_STORAGE,
  RUN_SD_DIAG,
  REFRESH_SD_INFO,
  RUN_TEST_RECORDING
};

struct CommandResult {
  bool ok = false;
  String message;
};

void initControls();
char readKeypad();

// Unified command dispatcher shared by physical keypad and Web UI
CommandResult executeCommand(GloveCommand cmd, const char *source);
CommandResult executeKeypadKey(char key);

const String &getLastStatusMessage();
void setStatusMessage(const String &msg);
const String &getLastActiveKey();
void syncCalibrationStatus();
