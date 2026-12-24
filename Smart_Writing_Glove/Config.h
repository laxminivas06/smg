#pragma once
#include <Arduino.h>

// ============================================================================
// ESP32 DevKit V1 Verified Hardware Pin Map (preserved across V1 prototype)
// ============================================================================
// Shared I2C Bus: 1.3" SH1106 OLED (0x3C/0x3D) + MPU6500 IMU (0x68/0x69)
static const uint8_t PIN_I2C_SDA = 21;
static const uint8_t PIN_I2C_SCL = 22;

// FSR Pressure Sensors (3V3 -> FSR -> ADC Pin -> 10kOhm -> GND)
// Must stay on ADC1 (GPIO 32-39) so analog reads remain valid while Wi-Fi is active.
static const uint8_t PIN_FSR1 = 34;  // Thumb FSR (ADC1_CH6, input-only)
static const uint8_t PIN_FSR2 = 35;  // Index finger FSR (ADC1_CH7, input-only)

// 6-Pin SPI MicroSD Card Module (VSPI hardware bus + dedicated CS)
static const uint8_t PIN_SD_CS   = 33;
static const uint8_t PIN_SD_SCK  = 18;
static const uint8_t PIN_SD_MISO = 19;
static const uint8_t PIN_SD_MOSI = 23;

// 4x4 Matrix Keypad (physical layout: 1 2 3 A / 4 5 6 B / 7 8 9 C / * 0 # D)
// Row pins require internal INPUT_PULLUP support; column pins are driven OUTPUT.
static const byte KEYPAD_ROWS = 4;
static const byte KEYPAD_COLS = 4;
static const byte ROW_PINS[KEYPAD_ROWS] = {13, 14, 16, 17};
static const byte COL_PINS[KEYPAD_COLS] = {25, 26, 27, 32};

static const char KEYMAP[KEYPAD_ROWS][KEYPAD_COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

// Only 7 keys are active on V1; all others are completely disabled.
inline bool isActiveKeypadKey(char key) {
  switch (key) {
    case '1':  // Save current recording session
    case '2':  // Next OLED page
    case '3':  // Previous OLED page
    case 'A':  // Start recording
    case 'B':  // Stop recording
    case 'C':  // Calibrate sensors
    case '0':  // Return to OLED home screen
      return true;
    default:
      return false;
  }
}

// ============================================================================
// Compile-time ESP32 GPIO Sanity Checks
// ============================================================================
constexpr bool isEsp32InputOnlyPin(uint8_t p) {
  return p == 34 || p == 35 || p == 36 || p == 39;
}
constexpr bool isEsp32Adc1Pin(uint8_t p) {
  return p == 32 || p == 33 || p == 34 || p == 35 || p == 36 || p == 39;
}
constexpr bool isEsp32BootStrapPin(uint8_t p) {
  return p == 0 || p == 2 || p == 5 || p == 12 || p == 15;
}
constexpr bool isEsp32FlashOrUart0Pin(uint8_t p) {
  return (p >= 6 && p <= 11) || p == 1 || p == 3;
}

static_assert(isEsp32Adc1Pin(PIN_FSR1) && isEsp32Adc1Pin(PIN_FSR2),
              "FSR pins must be on ADC1 for Wi-Fi compatibility");
static_assert(!isEsp32InputOnlyPin(PIN_I2C_SDA) && !isEsp32InputOnlyPin(PIN_I2C_SCL),
              "I2C pins cannot be input-only");
static_assert(!isEsp32InputOnlyPin(PIN_SD_CS) && !isEsp32InputOnlyPin(PIN_SD_SCK) &&
              !isEsp32InputOnlyPin(PIN_SD_MOSI) && !isEsp32InputOnlyPin(PIN_SD_MISO),
              "SPI MicroSD pins cannot be input-only");
static_assert(!isEsp32BootStrapPin(PIN_SD_CS) && !isEsp32BootStrapPin(PIN_I2C_SDA) &&
              !isEsp32BootStrapPin(PIN_I2C_SCL),
              "Core peripheral pins must avoid boot-strapping pins");
static_assert(!isEsp32FlashOrUart0Pin(PIN_FSR1) && !isEsp32FlashOrUart0Pin(PIN_FSR2) &&
              !isEsp32FlashOrUart0Pin(PIN_SD_CS),
              "Avoid internal flash and UART0 console pins");

// Runtime GPIO conflict/constraint validator (called once during setup)
inline bool validateGpioConfig(String *report = nullptr) {
  const uint8_t pins[] = {
    PIN_I2C_SDA, PIN_I2C_SCL,
    PIN_FSR1, PIN_FSR2,
    PIN_SD_CS, PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI,
    ROW_PINS[0], ROW_PINS[1], ROW_PINS[2], ROW_PINS[3],
    COL_PINS[0], COL_PINS[1], COL_PINS[2], COL_PINS[3]
  };
  const size_t n = sizeof(pins) / sizeof(pins[0]);

  for (size_t i = 0; i < n; i++) {
    uint8_t p = pins[i];
    if (isEsp32FlashOrUart0Pin(p)) {
      if (report) *report = "GPIO conflict with flash/UART0 on pin " + String(p);
      return false;
    }
    if (isEsp32BootStrapPin(p)) {
      if (report) *report = "Boot-strapping pin conflict on GPIO " + String(p);
      return false;
    }
    for (size_t j = i + 1; j < n; j++) {
      if (pins[j] == p) {
        if (report) *report = "Duplicate GPIO assignment on pin " + String(p);
        return false;
      }
    }
  }
  for (byte r = 0; r < KEYPAD_ROWS; r++) {
    if (isEsp32InputOnlyPin(ROW_PINS[r])) {
      if (report) *report = "Keypad row pin lacks INPUT_PULLUP: GPIO " + String(ROW_PINS[r]);
      return false;
    }
  }
  for (byte c = 0; c < KEYPAD_COLS; c++) {
    if (isEsp32InputOnlyPin(COL_PINS[c])) {
      if (report) *report = "Keypad col pin is input-only: GPIO " + String(COL_PINS[c]);
      return false;
    }
  }
  if (!isEsp32Adc1Pin(PIN_FSR1) || !isEsp32Adc1Pin(PIN_FSR2)) {
    if (report) *report = "FSR pins must use ADC1 during Wi-Fi";
    return false;
  }
  if (report) *report = "16/16 GPIOs validated (no conflicts, ADC1 Wi-Fi safe, no strap pins)";
  return true;
}

// ============================================================================
// I2C Sensor & OLED Addresses
// ============================================================================
static const uint8_t MPU_ADDR_PRIMARY      = 0x68;
static const uint8_t MPU_ADDR_ALT          = 0x69;
static const uint8_t MPU_WHO_AM_I_REG      = 0x75;
static const uint8_t MPU_WHO_AM_I_EXPECTED = 0x70;  // MPU6500 device ID

// MPU6500 measurement ranges: Accel +/-2g, Gyro +/-500 dps
static const uint8_t MPU_ACCEL_FS_CFG      = 0x00;
static const float   MPU_ACCEL_LSB_PER_G   = 16384.0f;
static const uint8_t MPU_GYRO_FS_CFG       = 0x08;
static const float   MPU_GYRO_LSB_PER_DPS  = 65.5f;

static const uint8_t OLED_ADDR_PRIMARY     = 0x3C;
static const uint8_t OLED_ADDR_ALT         = 0x3D;
static const uint16_t OLED_WIDTH           = 128;
static const uint16_t OLED_HEIGHT          = 64;
static const uint8_t OLED_PAGE_COUNT       = 5;

// ============================================================================
// Wi-Fi Access Point Configuration
// ============================================================================
static constexpr const char *WIFI_SSID     = "SmartGlove";
static constexpr const char *WIFI_PASSWORD = "glove1234";

// ============================================================================
// Non-Blocking Loop Timing & Debounce Configuration
// ============================================================================
static const uint32_t SENSOR_INTERVAL_MS   = 10;     // 100 Hz sensor sampling
static const uint32_t LOG_INTERVAL_MS      = 20;     // 50 Hz MicroSD CSV logging
static const uint32_t DISPLAY_INTERVAL_MS  = 220;    // ~4.5 Hz OLED refresh
static const uint32_t STARTUP_SCREEN_MS    = 12000;  // 12 s startup status screen (10-15 s)
static const uint32_t WIFI_IP_SCREEN_MS    = 30000;  // 30 s Wi-Fi IP screen before dashboard
static const uint32_t KEY_COOLDOWN_MS      = 220;    // Anti-repeat guard for active keys
static const uint32_t CALIB_COOLDOWN_MS    = 1200;   // Anti-repeat guard for calibration key

// ============================================================================
// Default Calibration & Activity Detection Thresholds (Persisted in Preferences)
// ============================================================================
static const uint16_t DEFAULT_FSR_ZERO        = 40;
static const uint16_t DEFAULT_FSR_REF_GRIP    = 2600;

static const float    DEFAULT_PRESSURE_ON_PCT  = 12.0f;
static const float    DEFAULT_PRESSURE_OFF_PCT = 6.0f;
static const float    DEFAULT_GYRO_ON_DPS      = 10.0f;
static const float    DEFAULT_GYRO_OFF_DPS     = 5.0f;
static const float    DEFAULT_ACC_ON_G         = 0.08f;
static const float    DEFAULT_ACC_OFF_G        = 0.04f;
static const uint32_t DEFAULT_ACTIVITY_HOLD_MS = 350;
