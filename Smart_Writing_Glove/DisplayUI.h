#pragma once
#include <Arduino.h>
#include "Sensors.h"

enum class SdDiagOledStage : uint8_t {
  CHECKING = 0,
  WRITING = 1,
  READING = 2,
  VERIFYING = 3
};

void initDisplay();
bool isDisplayReady();
uint8_t getDisplayAddress();
uint8_t getDisplayPage();

void updateDisplay(const SensorData &d, bool recording, const String &status);
void pageNext();
void pagePrevious();
void setDisplayPage(uint8_t page);

// Temporary MicroSD diagnostic OLED overlays (auto-restores previous page after 5 s)
void showSdDiagProgress(SdDiagOledStage stage);
void showSdDiagResult(bool passed);
bool hasPendingDisplayRefresh();
