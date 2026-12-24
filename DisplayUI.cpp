#include "DisplayUI.h"
#include "Config.h"
#include "Storage.h"
#include "WebUI.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

enum DisplayPhase {
  PHASE_STARTUP,
  PHASE_WIFI_IP,
  PHASE_DASHBOARD
};

static Adafruit_SH1106G *oled = nullptr;
static uint8_t page = 0;
static bool ready = false;
static DisplayPhase phase = PHASE_STARTUP;
static uint32_t phaseStartMs = 0;
static uint8_t animFrame = 0;
static bool ipScreenDrawn = false;

static void drawStartupScreen(const SensorData &d, uint32_t elapsed) {
  if (!ready) return;
  static const char spinner[] = {'|', '/', '-', '\\'};
  uint32_t pct = (elapsed >= STARTUP_SCREEN_MS) ? 100 : (elapsed * 100) / STARTUP_SCREEN_MS;
  char spin = spinner[animFrame % 4];
  animFrame++;

  oled->clearDisplay();
  oled->setTextSize(1);
  oled->setTextColor(SH110X_WHITE);
  oled->setCursor(0, 0);
  oled->println("SMART WRITING GLOVE");

  oled->setCursor(0, 11);
  oled->printf("MPU6500: %s", d.mpuOK ? "OK" : "ERROR");
  oled->setCursor(0, 20);
  oled->printf("FSR 1/2: OK");
  oled->setCursor(0, 29);
  oled->printf("MicroSD: %s", storageReady() ? "OK" : "NOT READY");
  oled->setCursor(0, 38);
  oled->printf("WiFi AP: %s", isWifiReady() ? "OK" : "ERROR");

  oled->drawRect(0, 52, 92, 10, SH110X_WHITE);
  oled->fillRect(2, 54, (88 * pct) / 100, 6, SH110X_WHITE);
  oled->setCursor(96, 53);
  oled->printf("%c%3lu%%", spin, (unsigned long)pct);
  oled->display();
}

static void drawWifiIpScreen() {
  if (!ready) return;
  oled->clearDisplay();
  oled->setTextSize(1);
  oled->setTextColor(SH110X_WHITE);

  oled->setCursor(0, 0);
  oled->println("SMART WRITING GLOVE");

  if (!isWifiReady()) {
    oled->setCursor(0, 20);
    oled->println("WIFI ERROR");
    oled->setCursor(0, 34);
    oled->println("Hotspot start failed");
    oled->display();
    return;
  }

  oled->setCursor(0, 16);
  oled->println("WiFi: CONNECTED");
  oled->setCursor(0, 24);
  oled->println("IP ADDRESS:");
  oled->setCursor(0, 40);
  oled->println(getWifiIP());
  oled->setCursor(0, 56);
  oled->println("Open in browser");
  oled->display();
}

void initDisplay() {
  oled = new Adafruit_SH1106G(128, 64, &Wire, -1);
  ready = oled->begin(0x3C, true);
  if (!ready) { ready = oled->begin(0x3D, true); }
  if (!ready) { Serial.println("OLED not found at 0x3C/0x3D"); return; }

  phase = PHASE_STARTUP;
  phaseStartMs = millis();
  ipScreenDrawn = false;

  oled->clearDisplay();
  oled->setTextColor(SH110X_WHITE);
  oled->setTextSize(1);
  oled->setCursor(0, 0);
  oled->println("SMART WRITING GLOVE");
  oled->setCursor(0, 16);
  oled->println("Initializing...");
  oled->display();
}

void pageNext(){ page=(page+1)%3; }
void pagePrevious(){ page=(page+2)%3; }
void cycleDisplayPage(){ pageNext(); }
void setDisplayPage(uint8_t p){ page=p%3; }

void updateDisplay(const SensorData &d, bool recording, const String &status, const String &lastKey) {
  if (!ready) return;
  uint32_t now = millis();

  if (phase == PHASE_STARTUP) {
    uint32_t elapsed = now - phaseStartMs;
    if (elapsed >= STARTUP_SCREEN_MS) {
      phase = PHASE_WIFI_IP;
      phaseStartMs = now;
      ipScreenDrawn = false;
    } else {
      drawStartupScreen(d, elapsed);
      return;
    }
  }

  if (phase == PHASE_WIFI_IP) {
    if (now - phaseStartMs >= WIFI_IP_SCREEN_MS) {
      phase = PHASE_DASHBOARD;
    } else {
      if (!ipScreenDrawn) {
        drawWifiIpScreen();
        ipScreenDrawn = true;
      }
      return;
    }
  }

  oled->clearDisplay(); oled->setTextSize(1); oled->setTextColor(SH110X_WHITE); oled->setCursor(0,0);
  if (page==0) {
    oled->println("SMART GLOVE | MOTION");
    oled->printf("ACC X %6.2f g\n",d.ax); oled->printf("ACC Y %6.2f g\n",d.ay); oled->printf("ACC Z %6.2f g\n",d.az);
    oled->printf("GYR X %6.1f\n",d.gx); oled->printf("GYR Y %6.1f\n",d.gy); oled->printf("GYR Z %6.1f\n",d.gz);
  } else if (page==1) {
    oled->println("SMART GLOVE | INPUT");
    oled->printf("FSR 1: %d\n",d.fsr1); oled->printf("FSR 2: %d\n",d.fsr2);
    oled->printf("TEMP : %.1f C\n",d.temperature);
    oled->printf("KEY  : %s\n",lastKey.c_str());
    oled->println("---------------------");
    oled->printf("RECORD: %s\n",recording?"ON":"OFF");
    oled->printf("MPU: %s\n",d.mpuOK?"OK":"NOT FOUND");
  } else {
    oled->println("SMART GLOVE | STATUS");
    oled->printf("MPU: %s @%02X\n",d.mpuOK?"OK":"ERROR",d.mpuAddress);
    oled->printf("SD: %s\n",storageReady()?"READY":"NOT READY");
    oled->printf("REC: %s\n",recording?"ACTIVE":"STOPPED");
    oled->println("---------------------");
    oled->println(status.substring(0,21));
    oled->print("WiFi: "); oled->println(WIFI_SSID);
    oled->println(isWifiReady() ? getWifiIP() : "WIFI ERROR");
  }
  oled->display();
}
