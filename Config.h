#pragma once
#include <Arduino.h>

// ESP32 DevKit V1 pin map. OLED + MPU share I2C.
static const uint8_t PIN_I2C_SDA = 21;
static const uint8_t PIN_I2C_SCL = 22;
static const uint8_t PIN_FSR1 = 34;
static const uint8_t PIN_FSR2 = 35;
static const uint8_t PIN_SD_CS = 33;
static const uint8_t PIN_SD_SCK = 18;
static const uint8_t PIN_SD_MISO = 19;
static const uint8_t PIN_SD_MOSI = 23;

// 4x4 keypad: rows 1,2,3,A / 4,5,6,B / 7,8,9,C / *,0,#,D
static const byte KEYPAD_ROWS = 4;
static const byte KEYPAD_COLS = 4;
static const byte ROW_PINS[KEYPAD_ROWS] = {13, 14, 16, 17};
static const byte COL_PINS[KEYPAD_COLS] = {25, 26, 27, 32};
static const char KEYMAP[KEYPAD_ROWS][KEYPAD_COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

static const char *WIFI_SSID = "SmartGlove";
static const char *WIFI_PASSWORD = "glove1234";
static const uint32_t SENSOR_INTERVAL_MS = 50;
static const uint32_t LOG_INTERVAL_MS = 100;
static const uint32_t DISPLAY_INTERVAL_MS = 250;
static const uint32_t STARTUP_SCREEN_MS = 12000;
static const uint32_t WIFI_IP_SCREEN_MS = 30000;
