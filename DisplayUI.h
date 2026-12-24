#pragma once
#include "Sensors.h"
void initDisplay();
void updateDisplay(const SensorData &d, bool recording, const String &status, const String &lastKey);
void pageNext();
void pagePrevious();
void cycleDisplayPage();
void setDisplayPage(uint8_t page);
