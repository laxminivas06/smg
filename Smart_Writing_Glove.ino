#include <Wire.h>
#include "Config.h"
#include "Sensors.h"
#include "DisplayUI.h"
#include "Storage.h"
#include "Controls.h"
#include "WebUI.h"

SensorData sensor;
String lastKey = "-";
String statusMessage = "Ready";

void handleKey(char key) {
  lastKey = String(key);
  switch (key) {
    case '1': saveMarker("KEY_SAVE"); statusMessage = "Marker saved"; break;
    case '2': pageNext(); statusMessage = "Next page"; break;
    case '3': pagePrevious(); statusMessage = "Previous page"; break;
    case '4': startRecording(); statusMessage = "Recording started"; break;
    case '5': stopRecording(); statusMessage = "Recording stopped"; break;
    case '6': newSession(); statusMessage = "New session"; break;
    case '7': statusMessage = "Session list: use web"; break;
    case '8': saveMarker("MARK"); statusMessage = "Event marked"; break;
    case '9': cycleDisplayPage(); statusMessage = "Display page changed"; break;
    case '*': statusMessage = "Back"; break;
    case '0': setDisplayPage(0); statusMessage = "Home"; break;
    case '#': saveMarker("CONFIRM"); statusMessage = "Confirmed / marker saved"; break;
    case 'A': startRecording(); statusMessage = "Recording started"; break;
    case 'B': stopRecording(); statusMessage = "Recording stopped"; break;
    case 'C': calibrateSensors(); statusMessage = "Sensor offsets reset"; break;
    case 'D': statusMessage = "System status"; setDisplayPage(2); break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nSmart Writing Glove booting...");
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);
  initDisplay();
  initSensors();
  readSensors(sensor);
  initStorage();
  initControls();
  initWeb();
  Serial.print("Connect to Wi-Fi: ");
  Serial.print(WIFI_SSID);
  Serial.print(" / ");
  Serial.println(WIFI_PASSWORD);
  Serial.print("Open http://");
  Serial.println(getWifiIP());
}

void loop() {
  webLoop();
  char key = readKeypad();
  if (key) {
    Serial.printf("KEY: %c\n", key);
    handleKey(key);
  }

  static uint32_t lastSample = 0;
  static uint32_t lastLog = 0;
  static uint32_t lastDisplay = 0;
  uint32_t now = millis();

  if (now - lastSample >= SENSOR_INTERVAL_MS) {
    lastSample = now;
    readSensors(sensor);
  }
  if (now - lastLog >= LOG_INTERVAL_MS) {
    lastLog = now;
    if (isRecording()) appendSample(sensor, lastKey);
  }
  if (now - lastDisplay >= DISPLAY_INTERVAL_MS) {
    lastDisplay = now;
    updateDisplay(sensor, isRecording(), statusMessage, lastKey);
  }
}
