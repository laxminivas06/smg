#include <Wire.h>
#include "Config.h"
#include "Calibration.h"
#include "Sensors.h"
#include "DisplayUI.h"
#include "Storage.h"
#include "Controls.h"
#include "WebUI.h"

SensorData sensor;

void setup() {
  Serial.begin(115200);
  delay(250);
  Serial.println("\n=== Smart Writing Glove V1 Booting ===");

  String gpioReport;
  bool gpioValid = validateGpioConfig(&gpioReport);
  Serial.printf("GPIO validation: %s (%s)\n", gpioValid ? "PASS" : "FAIL", gpioReport.c_str());

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);

  initCalibration();
  initDisplay();
  initSensors();
  readSensors(sensor);
  initStorage();
  initControls();
  initWeb();

  if (!gpioValid) {
    setStatusMessage("GPIO validation error");
  } else if (!sensor.mpuOK) {
    setStatusMessage("MPU6500 not ready (retry active)");
  } else if (!storageReady()) {
    setStatusMessage("MicroSD error (live mode OK)");
  } else {
    setStatusMessage("System ready");
  }

  Serial.print("Wi-Fi AP SSID: ");
  Serial.print(WIFI_SSID);
  Serial.print(" | Password: ");
  Serial.println(WIFI_PASSWORD);
  Serial.print("Dashboard URL: http://");
  Serial.println(getWifiIP());
}

void loop() {
  webLoop();

  char key = readKeypad();
  if (key) {
    Serial.printf("KEY: %c\n", key);
    executeKeypadKey(key);
  }

  static uint32_t lastSampleMs = 0;
  static uint32_t lastLogMs = 0;
  static uint32_t lastDisplayMs = 0;
  uint32_t now = millis();

  if (now - lastSampleMs >= SENSOR_INTERVAL_MS) {
    lastSampleMs = now;
    readSensors(sensor);
    syncCalibrationStatus();
  }

  if (now - lastLogMs >= LOG_INTERVAL_MS) {
    lastLogMs = now;
    if (isRecording()) {
      appendSample(sensor);
    }
  }

  updateStorageTasks(sensor);

  if ((now - lastDisplayMs >= DISPLAY_INTERVAL_MS) || hasPendingDisplayRefresh()) {
    lastDisplayMs = now;
    updateDisplay(sensor, isRecording(), getLastStatusMessage());
  }
}
