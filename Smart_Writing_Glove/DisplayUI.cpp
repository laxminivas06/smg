#include "DisplayUI.h"
#include "Config.h"
#include "Storage.h"
#include "WebUI.h"
#include "Calibration.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

enum DisplayPhase {
  PHASE_STARTUP,
  PHASE_WIFI_IP,
  PHASE_DASHBOARD
};

enum DiagOverlayMode {
  DIAG_NONE = 0,
  DIAG_PROGRESS,
  DIAG_RESULT
};

static const uint32_t SD_DIAG_RESULT_HOLD_MS = 5000;

static Adafruit_SH1106G *oled = nullptr;
static uint8_t oledAddr = 0;
static bool ready = false;
static uint8_t page = 0;  // 0..4 (5 OLED dashboard pages)
static DisplayPhase phase = PHASE_STARTUP;
static uint32_t phaseStartMs = 0;
static uint8_t animFrame = 0;

// Temporary OLED diagnostic overlay state
static DiagOverlayMode diagOverlay = DIAG_NONE;
static SdDiagOledStage diagStage = SdDiagOledStage::CHECKING;
static bool diagPassed = false;
static uint32_t diagOverlayStartMs = 0;
static uint32_t diagResultStartMs = 0;
static DisplayPhase savedPhase = PHASE_DASHBOARD;
static uint8_t savedPage = 0;
static bool refreshPending = false;

static bool probeI2CAddress(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

static const char *shortActivity(ActivityState s) {
  switch (s) {
    case ActivityState::PRESSURE_ONLY:    return "Pressure only";
    case ActivityState::MOVEMENT_ONLY:    return "Movement only";
    case ActivityState::POSSIBLE_WRITING: return "Writing poss.";
    default:                              return "Idle";
  }
}

static void drawHeader(const char *title) {
  oled->setCursor(0, 0);
  oled->println(title);
  oled->drawFastHLine(0, 9, OLED_WIDTH, SH110X_WHITE);
}

static void drawSdDiagProgress() {
  oled->clearDisplay();
  oled->setTextSize(1);
  oled->setTextColor(SH110X_WHITE);
  drawHeader("MICROSD TEST");

  uint8_t s = (uint8_t)diagStage;
  oled->setCursor(0, 14);
  if (s == 0) oled->print(">Checking card...");
  else        oled->print("Checking card... OK");

  oled->setCursor(0, 25);
  if (s == 1)      oled->print(">Writing...");
  else if (s > 1)  oled->print("Writing... OK");
  else             oled->print(" Writing...");

  oled->setCursor(0, 36);
  if (s == 2)      oled->print(">Reading...");
  else if (s > 2)  oled->print("Reading... OK");
  else             oled->print(" Reading...");

  oled->setCursor(0, 47);
  if (s == 3)      oled->print(">Verifying...");
  else             oled->print(" Verifying...");

  oled->display();
}

static void drawSdDiagResult(uint32_t remainingMs) {
  oled->clearDisplay();
  oled->setTextSize(1);
  oled->setTextColor(SH110X_WHITE);

  if (diagPassed) {
    drawHeader("MICROSD TEST PASS");
    oled->setCursor(0, 16);
    oled->println("READ: OK");
    oled->setCursor(0, 27);
    oled->println("WRITE: OK");
  } else {
    drawHeader("MICROSD TEST FAIL");
    oled->setCursor(0, 18);
    oled->println("Check web dashboard");
  }

  oled->setCursor(0, 52);
  oled->printf("Back in %lus", (unsigned long)((remainingMs + 999) / 1000));
  oled->display();
}

static void drawStartupScreen(const SensorData &d, uint32_t elapsed) {
  static const char spinner[] = {'|', '/', '-', '\\'};
  uint32_t pct = (elapsed >= STARTUP_SCREEN_MS) ? 100 : (elapsed * 100) / STARTUP_SCREEN_MS;
  char spin = spinner[animFrame % 4];
  animFrame++;

  oled->clearDisplay();
  oled->setTextSize(1);
  oled->setTextColor(SH110X_WHITE);

  oled->setCursor(0, 0);
  oled->println("SMART WRITING GLOVE");
  oled->setCursor(0, 9);
  oled->println("System initializing");

  oled->setCursor(0, 19);
  if (d.mpuOK) {
    oled->printf("MPU6500: OK @0x%02X", d.mpuAddress);
  } else {
    oled->print("MPU6500: ERROR");
  }

  oled->setCursor(0, 28);
  oled->print("FSR 1/2: OK (ADC1)");

  oled->setCursor(0, 37);
  oled->printf("MicroSD: %s", storageReady() ? "OK" : "ERROR");

  oled->setCursor(0, 46);
  oled->printf("WiFi AP: %s", isWifiReady() ? "OK" : "ERROR");

  oled->drawRect(0, 55, 92, 9, SH110X_WHITE);
  oled->fillRect(2, 57, (88 * pct) / 100, 5, SH110X_WHITE);
  oled->setCursor(96, 55);
  oled->printf("%c%3lu%%", spin, (unsigned long)pct);
  oled->display();
}

static void drawWifiIpScreen(uint32_t remainingMs) {
  oled->clearDisplay();
  oled->setTextSize(1);
  oled->setTextColor(SH110X_WHITE);

  oled->setCursor(0, 0);
  oled->println("SMART WRITING GLOVE");
  oled->drawFastHLine(0, 9, OLED_WIDTH, SH110X_WHITE);

  if (!isWifiReady()) {
    oled->setCursor(0, 18);
    oled->println("WIFI AP ERROR");
    oled->setCursor(0, 30);
    oled->println("SoftAP start failed");
    oled->setCursor(0, 52);
    oled->printf("Dash in %lus", (unsigned long)((remainingMs + 999) / 1000));
    oled->display();
    return;
  }

  String ip = getWifiIP();
  oled->setCursor(0, 13);
  oled->printf("WiFi: %s", WIFI_SSID);

  oled->setCursor(0, 23);
  oled->printf("Pass: %s", WIFI_PASSWORD);

  oled->setCursor(0, 33);
  oled->printf("IP  : %s", ip.c_str());

  oled->setCursor(0, 43);
  oled->printf("http://%s", ip.c_str());

  oled->setCursor(0, 55);
  oled->printf("Dashboard in %lus", (unsigned long)((remainingMs + 999) / 1000));
  oled->display();
}

static void drawPageOverview(const SensorData &d, bool recording, const String &status) {
  drawHeader("1/5 SYSTEM OVERVIEW");

  oled->setCursor(0, 12);
  oled->printf("REC : %s", recording ? "RECORDING" : "STOPPED");

  oled->setCursor(0, 21);
  if (d.mpuOK) {
    oled->printf("MPU : OK @0x%02X", d.mpuAddress);
  } else {
    oled->print("MPU : ERROR");
  }

  oled->setCursor(0, 30);
  oled->printf("SD  : %s", storageReady() ? "READY" : "ERROR");

  oled->setCursor(0, 39);
  if (isWifiReady()) {
    oled->printf("WiFi: AP OK (%u)", (unsigned)getWifiClientCount());
  } else {
    oled->print("WiFi: ERROR");
  }

  oled->setCursor(0, 48);
  oled->printf("Act : %s", shortActivity(d.activity));

  oled->setCursor(0, 56);
  oled->print(status.substring(0, 21));
}

static void drawPageMotion(const SensorData &d) {
  drawHeader("2/5 MOTION (IMU)");

  if (!d.mpuOK) {
    oled->setCursor(0, 22);
    oled->println("MPU6500 NOT DETECTED");
    oled->setCursor(0, 34);
    oled->println("Check SDA21/SCL22");
    oled->setCursor(0, 46);
    oled->println("Auto-recovery active");
    return;
  }

  oled->setCursor(0, 12);
  oled->printf("AX:%+6.3f g", d.ax);
  oled->setCursor(0, 21);
  oled->printf("AY:%+6.3f g", d.ay);
  oled->setCursor(0, 30);
  oled->printf("AZ:%+6.3f g", d.az);

  oled->setCursor(0, 39);
  oled->printf("GX:%+7.2f dps", d.gx);
  oled->setCursor(0, 48);
  oled->printf("GY:%+7.2f dps", d.gy);
  oled->setCursor(0, 56);
  oled->printf("GZ:%+7.2f dps", d.gz);
}

static void drawPagePressure(const SensorData &d) {
  drawHeader("3/5 FINGER PRESSURE");

  oled->setCursor(0, 12);
  oled->printf("FSR1:%4d (%5.1f%%)", d.fsr1, d.fsr1Pct);
  oled->drawRect(0, 21, 128, 5, SH110X_WHITE);
  int w1 = (int)((d.fsr1Pct * 124.0f) / 100.0f);
  if (w1 > 0) oled->fillRect(2, 23, w1, 2, SH110X_WHITE);

  oled->setCursor(0, 29);
  oled->printf("FSR2:%4d (%5.1f%%)", d.fsr2, d.fsr2Pct);
  oled->drawRect(0, 38, 128, 5, SH110X_WHITE);
  int w2 = (int)((d.fsr2Pct * 124.0f) / 100.0f);
  if (w2 > 0) oled->fillRect(2, 40, w2, 2, SH110X_WHITE);

  oled->setCursor(0, 47);
  const char *touchStr = d.gripDetected ? "BOTH (GRIP)" :
                         (d.touch1 ? "THUMB" : (d.touch2 ? "INDEX" : "NONE"));
  oled->printf("Touch: %s", touchStr);

  oled->setCursor(0, 56);
  oled->printf("Act  : %s", shortActivity(d.activity));
}

static void drawPageOrientation(const SensorData &d) {
  drawHeader("4/5 ORIENTATION");

  if (!d.mpuOK) {
    oled->setCursor(0, 24);
    oled->println("MPU6500 NOT DETECTED");
    oled->setCursor(0, 36);
    oled->println("Orientation offline");
    return;
  }

  oled->setCursor(0, 13);
  oled->printf("Roll : %+6.1f deg", d.roll);
  oled->setCursor(0, 23);
  oled->printf("Pitch: %+6.1f deg", d.pitch);
  oled->setCursor(0, 33);
  oled->printf("Yaw* : %+6.1f deg", d.relYaw);
  oled->setCursor(0, 43);
  oled->printf("Temp : %5.1f C", d.temperature);
  oled->setCursor(0, 55);
  oled->print("*Rel yaw (drifts)");
}

static void drawPageNetworkStorage(bool recording) {
  drawHeader("5/5 NET & STORAGE");

  String ip = getWifiIP();
  oled->setCursor(0, 12);
  oled->printf("SSID : %s", WIFI_SSID);
  oled->setCursor(0, 21);
  oled->printf("http://%s", ip.c_str());

  oled->setCursor(0, 31);
  oled->printf("Sess : %s", getCurrentSessionName().c_str());

  oled->setCursor(0, 41);
  oled->printf("Saved: %lu CSV", (unsigned long)getSavedSessionCount());

  oled->setCursor(0, 52);
  oled->printf("SD:%s Rec:%s",
               storageReady() ? "OK " : "ERR",
               recording ? "ON" : "OFF");
}

void initDisplay() {
  uint8_t detected = 0;
  if (probeI2CAddress(OLED_ADDR_PRIMARY)) {
    detected = OLED_ADDR_PRIMARY;
  } else if (probeI2CAddress(OLED_ADDR_ALT)) {
    detected = OLED_ADDR_ALT;
  }

  if (!detected) {
    ready = false;
    oledAddr = 0;
    Serial.println("SH1106 OLED not found at 0x3C or 0x3D");
    return;
  }

  oled = new Adafruit_SH1106G(OLED_WIDTH, OLED_HEIGHT, &Wire, -1, 400000, 100000);
  ready = oled->begin(detected, true);
  if (!ready) {
    oledAddr = 0;
    Serial.printf("SH1106 OLED init failed at 0x%02X\n", detected);
    return;
  }

  oledAddr = detected;
  oled->setTextWrap(false);
  phase = PHASE_STARTUP;
  phaseStartMs = millis();
  diagOverlay = DIAG_NONE;
  refreshPending = false;
  Serial.printf("SH1106 OLED ready at 0x%02X\n", oledAddr);

  oled->clearDisplay();
  oled->setTextSize(1);
  oled->setTextColor(SH110X_WHITE);
  oled->setCursor(0, 0);
  oled->println("SMART WRITING GLOVE");
  oled->setCursor(0, 14);
  oled->println("System initializing");
  oled->display();
}

bool isDisplayReady() { return ready; }
uint8_t getDisplayAddress() { return oledAddr; }
uint8_t getDisplayPage() { return page; }

void pageNext() {
  if (phase == PHASE_WIFI_IP) phase = PHASE_DASHBOARD;
  page = (page + 1) % OLED_PAGE_COUNT;
  if (diagOverlay == DIAG_RESULT) diagOverlay = DIAG_NONE;
  refreshPending = true;
}

void pagePrevious() {
  if (phase == PHASE_WIFI_IP) phase = PHASE_DASHBOARD;
  page = (page + OLED_PAGE_COUNT - 1) % OLED_PAGE_COUNT;
  if (diagOverlay == DIAG_RESULT) diagOverlay = DIAG_NONE;
  refreshPending = true;
}

void setDisplayPage(uint8_t p) {
  if (phase == PHASE_WIFI_IP) phase = PHASE_DASHBOARD;
  page = p % OLED_PAGE_COUNT;
  if (diagOverlay == DIAG_RESULT) diagOverlay = DIAG_NONE;
  refreshPending = true;
}

void showSdDiagProgress(SdDiagOledStage stage) {
  if (diagOverlay == DIAG_NONE) {
    savedPhase = phase;
    savedPage = page;
    diagOverlayStartMs = millis();
  }
  diagStage = stage;
  diagOverlay = DIAG_PROGRESS;
  refreshPending = true;
}

void showSdDiagResult(bool passed) {
  if (diagOverlay == DIAG_NONE) {
    savedPhase = phase;
    savedPage = page;
    diagOverlayStartMs = millis();
  }
  diagPassed = passed;
  diagResultStartMs = millis();
  diagOverlay = DIAG_RESULT;
  refreshPending = true;
}

bool hasPendingDisplayRefresh() {
  return refreshPending;
}

void updateDisplay(const SensorData &d, bool recording, const String &status) {
  if (!ready) return;
  refreshPending = false;
  uint32_t now = millis();

  if (diagOverlay == DIAG_PROGRESS) {
    drawSdDiagProgress();
    return;
  }

  if (diagOverlay == DIAG_RESULT) {
    uint32_t elapsed = now - diagResultStartMs;
    if (elapsed < SD_DIAG_RESULT_HOLD_MS) {
      drawSdDiagResult(SD_DIAG_RESULT_HOLD_MS - elapsed);
      return;
    }
    // Restore exact previous OLED phase and page after 5 seconds
    diagOverlay = DIAG_NONE;
    phase = savedPhase;
    page = savedPage;
    if (phase != PHASE_DASHBOARD) {
      phaseStartMs += (now - diagOverlayStartMs);
    }
  }

  if (phase == PHASE_STARTUP) {
    uint32_t elapsed = now - phaseStartMs;
    if (elapsed >= STARTUP_SCREEN_MS) {
      phase = PHASE_WIFI_IP;
      phaseStartMs = now;
    } else {
      drawStartupScreen(d, elapsed);
      return;
    }
  }

  if (phase == PHASE_WIFI_IP) {
    uint32_t elapsed = now - phaseStartMs;
    if (elapsed >= WIFI_IP_SCREEN_MS) {
      phase = PHASE_DASHBOARD;
    } else {
      drawWifiIpScreen(WIFI_IP_SCREEN_MS - elapsed);
      return;
    }
  }

  oled->clearDisplay();
  oled->setTextSize(1);
  oled->setTextColor(SH110X_WHITE);

  switch (page) {
    case 0: drawPageOverview(d, recording, status); break;
    case 1: drawPageMotion(d); break;
    case 2: drawPagePressure(d); break;
    case 3: drawPageOrientation(d); break;
    default: drawPageNetworkStorage(recording); break;
  }
  oled->display();
}
