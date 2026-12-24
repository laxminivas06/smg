# Smart Writing Glove — Final V1 Prototype Firmware

Modular Arduino IDE firmware for an **ESP32 DevKit V1** wearable writing data-acquisition glove. It measures synchronized 6-axis hand motion (MPU6500), thumb and index finger pressure (two FSRs with 10 kOhm voltage dividers), drives a 5-page 1.3-inch SH1106 I2C OLED display, logs timestamped CSV sessions to an SPI MicroSD module, supports a simplified 7-key 4x4 matrix keypad, and hosts a zero-internet local Wi-Fi dashboard.

> **Important:** Open `Smart_Writing_Glove/Smart_Writing_Glove.ino` from the extracted sketch folder in Arduino IDE (do not open the ZIP directly). All `.ino`, `.cpp`, and `.h` files inside `Smart_Writing_Glove/` compile together as one integrated sketch, with all web HTML/CSS/JS assets embedded in flash (`WebAssets.h`).

---

## 1. Modular Project Structure

```text
Smart_Writing_Glove/
├── Smart_Writing_Glove.ino   # Non-blocking main loop & startup coordinator
├── Config.h                  # Verified GPIO map, compile/runtime GPIO checks, timings
├── Calibration.h/.cpp        # Preferences persistence, non-blocking gyro/FSR cal, activity detector
├── Sensors.h/.cpp            # MPU6500 WHO_AM_I probe/recovery, ADC1 FSR reads, Roll/Pitch/RelYaw
├── DisplayUI.h/.cpp          # SH1106 0x3C/0x3D probe, 12s init + 30s Wi-Fi IP + 5-page dashboard
├── Controls.h/.cpp           # 7-active-key 4x4 keypad scan/debounce & unified command dispatcher
├── Storage.h/.cpp            # 4 KB buffered SPI MicroSD logger, card diagnostics & 10s test recording
├── WebUI.h/.cpp              # Local ESP32 SoftAP HTTP server, telemetry & /api/sd/* endpoints
├── WebAssets.h               # Embedded local HTML/CSS/Canvas-JS dashboard (no external CDNs)
├── KEYPAD_MAP.txt            # Active/disabled 4x4 keypad reference
└── README.md                 # Build, wiring, calibration, testing, and limitations guide
```

---

## 2. Required Libraries & ESP32 Board Configuration

### Board Package
- **ESP32 by Espressif Systems** (tested with `esp32:esp32` **3.3.11**)
- Board selection in Arduino IDE: **DOIT ESP32 DEVKIT V1** (`esp32:esp32:esp32doit-devkit-v1`) or **ESP32 Dev Module** (`esp32:esp32:esp32`)
- CPU Frequency: `240 MHz`
- Flash Size: `4MB (32Mb)`
- Partition Scheme: `Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS)`
- Upload Speed: `921600` (or `115200` if upload drops)

### External Arduino Libraries (Install via Library Manager)
- **Adafruit SH110X** (tested with **2.1.15**)
- **Adafruit GFX Library** (tested with **2.0.1**)
- **Adafruit BusIO** (tested with **1.17.4**, auto-installed with Adafruit GFX/SH110X)
- **Keypad** by Mark Stanley, Alexander Brevig (tested with **3.1.1**)

### Built-in ESP32 Core Libraries (Included Automatically)
- `Wire`, `SPI`, `SD`, `WiFi`, `WebServer`, `Preferences`

---

## 3. Complete GPIO Wiring Table & ESP32 Pin Validation

All existing verified pin assignments in `Config.h` are preserved with **zero changes required**. Compile-time `static_assert` checks and runtime `validateGpioConfig()` verify there are no conflicts, boot-strapping risks, input-only violations, or ADC2/Wi-Fi clashes.

| Module & Signal | ESP32 GPIO | Direction / Bus | Hardware Validation Notes |
|---|---:|---|---|
| OLED + MPU6500 `SDA` | **21** | I2C Data (Bidirectional) | Shared I2C bus; OLED (`0x3C`/`0x3D`) & MPU6500 (`0x68`/`0x69`) |
| OLED + MPU6500 `SCL` | **22** | I2C Clock (Output) | Standard ESP32 hardware I2C SCL |
| FSR 1 (Thumb) ADC junction | **34** | Analog Input (`ADC1_CH6`) | Input-only GPIO; ADC1 works concurrently with Wi-Fi AP |
| FSR 2 (Index) ADC junction | **35** | Analog Input (`ADC1_CH7`) | Input-only GPIO; ADC1 works concurrently with Wi-Fi AP |
| MicroSD `CS` | **33** | Digital Output (SPI CS) | Dedicated CS; avoids boot-strapping `GPIO 5` |
| MicroSD `SCK` | **18** | VSPI Clock | Standard VSPI SCK |
| MicroSD `MISO` | **19** | VSPI MISO (Input) | Standard VSPI MISO |
| MicroSD `MOSI` | **23** | VSPI MOSI (Output) | Standard VSPI MOSI |
| Keypad Rows `R1–R4` | **13, 14, 16, 17** | Digital `INPUT_PULLUP` | All support internal pull-ups (not input-only 34–39) |
| Keypad Columns `C1–C4` | **25, 26, 27, 32** | Digital `OUTPUT` / High-Z | All support digital output |

### Pin Safety Checks Confirmed
- **No boot-strapping pins used:** `GPIO 0, 2, 5, 12, 15` are completely unused.
- **No internal flash / UART0 pins used:** `GPIO 1, 3, 6–11` are untouched.
- **Wi-Fi + ADC compatibility:** Both FSR channels use **ADC1** (`GPIO 34, 35`). ESP32 ADC2 pins cannot read reliably while Wi-Fi is active; ADC1 has no Wi-Fi conflict.
- **Input-only safety:** `GPIO 34, 35` are assigned exclusively to FSR analog voltage-divider inputs (`3V3 -> FSR -> ADC pin -> 10 kOhm resistor -> GND`), never to keypad pull-ups or SPI/I2C outputs.
- **Power notes:** Power OLED and MPU6500 from `3V3` and common `GND`. Check your MicroSD breakout board regulator before choosing `VIN/5V` vs `3V3` (boards with an onboard 3.3V AMS1117 regulator typically take `5V` on VCC; bare 3.3V modules take `3V3`).

---

## 4. 4x4 Matrix Keypad Mapping

Physical layout:
```text
1  2  3  A
4  5  6  B
7  8  9  C
*  0  #  D
```

Only the following **7 keys** are active; all other 9 keys (`4, 5, 6, 7, 8, 9, *, #, D`) are completely disabled in firmware:

| Key | Action | Notes |
|---|---|---|
| **1** | Save current recording session | Flushes RAM buffer, safely closes CSV, finalizes session |
| **2** | Next OLED page | Advances through Pages 1–5 |
| **3** | Previous OLED page | Moves backward through Pages 5–1 |
| **A** | Start recording | Opens/resumes active session or creates next `/Sxxxx.CSV` |
| **B** | Stop recording | Flushes RAM buffer and safely closes CSV file |
| **C** | Calibrate sensors | Starts non-blocking stationary MPU6500 gyroscope bias calibration |
| **0** | Return to home screen | Jumps to OLED Page 1 (System Overview) |

Keypad uses 45 ms hardware scan debounce plus anti-repeat cooldown (`220 ms` normal keys, `1200 ms` calibration key) and shares the unified command dispatcher (`Controls.cpp`) with the web dashboard.

---

## 5. OLED Startup Sequence & 5-Page Dashboard

1. **Startup Screen (first 12 seconds, non-blocking):** Shows `SMART WRITING GLOVE`, `System initializing`, live initialization status of `MPU6500`, `FSR 1/2`, `MicroSD`, and `WiFi AP`, plus progress bar.
2. **Wi-Fi IP Screen (next 30 seconds, non-blocking):** Displays `WiFi: SmartGlove`, `Pass: glove1234`, dynamically retrieved `WiFi.softAPIP()`, full `http://<ip>` URL, and countdown before auto-switching to the live dashboard. (Pressing keypad `0`, `2`, or `3` skips ahead immediately if desired.)
3. **Live OLED Dashboard (5 pages, ~4.5 Hz refresh):**
   - **Page 1 — System overview:** Recording status, MPU6500 status & address, MicroSD status, Wi-Fi AP & client count, activity state, last message.
   - **Page 2 — Motion:** Accelerometer X, Y, Z (`g`) and Gyroscope X, Y, Z (`dps`).
   - **Page 3 — Pressure:** FSR1 & FSR2 raw ADC (`0–4095`) and calibrated relative `%`, live bar graphs, touch/grip state, activity status.
   - **Page 4 — Orientation:** Fused Roll (`deg`), Fused Pitch (`deg`), Relative Yaw (`deg`, marked `*drifts`), MPU6500 die temperature (`°C`).
   - **Page 5 — Network & storage:** Wi-Fi SSID, `http://<ip>` URL, current session filename, saved CSV count, SD/Recording status.

---

## 6. Wi-Fi Access Point & Local Web Dashboard

1. Power the ESP32 DevKit V1 over USB.
2. On your phone or laptop, connect to Wi-Fi network:
   - **SSID:** `SmartGlove`
   - **Password:** `glove1234`
3. If your phone warns *"Wi-Fi has no internet access"*, choose **Keep Wi-Fi / Stay connected**.
4. Open a browser and navigate to **`http://192.168.4.1`** (or the IP shown on the OLED).
5. All HTML, CSS, and JavaScript charts are hosted directly from ESP32 flash; no internet connection is required.

### Dashboard Capabilities
- **System overview & primary controls:** Real-time status, Start/Stop/Save/New Session, Calibrate Sensors, Clear Dashboard Visualization, Previous/Next/Home OLED page.
- **Live finger pressure:** Thumb (FSR1) and Index (FSR2) calibrated relative `%`, raw ADC counts, touch/grip detection badges, real-time dual-trace canvas graph.
- **Live hand movement & orientation:** 6-axis Accel/Gyro numeric cards & real-time graphs, fused Roll/Pitch, Relative Yaw (with explicit drift warning), temperature, attitude indicator, and clearly labeled experimental relative motion trail.
- **Writing activity classification:** Distinguishes `Idle`, `Finger pressure detected`, `Hand movement detected`, and `Possible writing activity` using configurable hysteresis thresholds and hold timing saved in ESP32 `Preferences`. Pressure alone never triggers writing classification.
- **Saved-session manager:** Lists all `/Sxxxx.CSV` and `/TDxxxx.CSV` files with byte size, inline **View** CSV preview, and one-click **Download CSV**.
- **MicroSD Card Diagnostics & Verification:** Live card detection, init state, card type (`SDSC`/`SDHC`/`SDXC`), capacity/used/free/% usage, last write/read timestamps, error details, 9-step read/write diagnostic verification, and 10-second real sensor test recording.

---

## 6A. MicroSD Card Diagnostics & Testing Procedure

The MicroSD subsystem preserves the existing SPI wiring (`CS=33`, `SCK=18`, `MISO=19`, `MOSI=23`), never auto-formats cards, never deletes existing sessions, and locks out diagnostic/reinitialization actions while recording is active.

### 1. Storage Telemetry Panel
Open `http://192.168.4.1` and scroll to **MicroSD Card Diagnostics & Verification**. Real hardware values are shown for:
- **Card Detection & Initialization Status** (`Detected` / `Not Detected`, `Initialized` / `Failed`)
- **Card Type** (`SDSC`, `SDHC`, `SDXC`, `MMC`, or `Unknown`)
- **Total Capacity, Used Storage, Available Storage, and Usage %**
- **Saved Recording Sessions**, **Last Successful Write**, **Last Successful Read**, and **Error Details**

### 2. Primary MicroSD Controls
- **Test MicroSD Card:** Runs a non-blocking 9-step SPI verification without modifying any existing recordings:
  1. Verifies card initialization & live SPI presence
  2. Verifies root filesystem access & free capacity
  3. Creates a unique temporary file (`/SDTxxxx.TMP`)
  4. Writes a deterministic verification payload & measures write latency
  5. Flushes and closes the file
  6. Reopens the temporary file for reading
  7. Reads back stored bytes & measures read latency
  8. Compares read bytes byte-for-byte against the original payload
  9. Deletes **only** the temporary diagnostic file (`/SDTxxxx.TMP`)
  - Reports individual `PASS`/`FAIL` for every step and only declares **`MICROSD TEST PASSED`** when all 9 checks succeed.
  - Temporarily shows `MICROSD TEST` progress (`Checking card...`, `Writing...`, `Reading...`, `Verifying...`) on the OLED, displays `MICROSD TEST PASS` (`READ: OK`, `WRITE: OK`) or `MICROSD TEST FAIL` (`Check web dashboard`), then automatically returns to the previous OLED page after **5 seconds**.
- **Refresh Storage Information:** Probes card presence and updates capacity, usage, card type, and saved session count.
- **Retry SD Initialization:** Re-initializes the SPI MicroSD module (10 MHz with 4 MHz fallback) if a card was inserted after boot (disabled during active recording).
- **View Saved Files / Download Saved Recordings:** Jumps to the saved CSV list / downloads the selected or latest saved recording.

### 3. Real Sensor Test Recording (10 Seconds)
Click **Test Recording (10s Real Sensors)** to verify end-to-end sensor acquisition and CSV storage:
1. Opens a unique diagnostic session (`/TDxxxx.CSV`, never overwriting `Sxxxx.CSV` sessions).
2. Records actual live **MPU6500** and **FSR1/FSR2** samples at 50 Hz for **10 seconds** through the standard CSV logger.
3. Flushes and closes the file cleanly, reopens it, verifies the CSV header and 17-column sample rows, and displays verified file name, file size, valid sample count, duration, and a **Download Verified CSV** link.

---

## 7. Sensor Calibration Procedure

Calibration settings and activity thresholds are stored persistently in ESP32 non-volatile `Preferences` (`"smartglove"` namespace) and reload automatically on boot.

1. **Gyroscope Zero-Rate Bias (Step 1):**
   - Place the glove hand flat and completely stationary on a table.
   - Press keypad **`C`** or click **1. Calibrate Gyro Bias** on the web dashboard.
   - Keep still for ~1 second while 100 samples are averaged. If significant motion is detected, calibration aborts safely without overwriting saved offsets.
2. **FSR No-Pressure Baseline (Step 2):**
   - Relax both thumb and index fingers so neither FSR is pressed.
   - On the web dashboard, click **2. Set FSR Zero**. Both `fsr1Zero` and `fsr2Zero` baselines update over 0.5 seconds and save to `Preferences`.
3. **FSR Reference Grip (Step 3):**
   - Hold a pen naturally with your comfortable writing grip.
   - Click **3. Set FSR Ref Grip**. Both FSR channels above baseline+span update their `100%` reference grip counts and save to `Preferences`.
4. **Reset (Optional):** Click **Reset Defaults** to restore factory calibration and threshold defaults.

---

## 8. Wearable Glove Testing Procedure

1. **Bench Power & Serial Check:** Flash firmware and open Serial Monitor at `115200 baud`. Confirm `GPIO validation: PASS`, `MPU6500 verified at 0x68` (or `0x69`, `WHO_AM_I=0x70`), `SH1106 OLED ready at 0x3C` (or `0x3D`), `MicroSD ready`, and `WiFi AP SSID: SmartGlove`.
2. **OLED Boot Sequence:** Verify 12 s startup screen displays hardware status, followed by 30 s Wi-Fi SSID/IP/URL screen, then automatically switches to Page 1 of the OLED dashboard.
3. **Keypad Verification:** Test active keys `2`, `3`, `0` to confirm OLED page cycling (`1/5`..`5/5`). Verify disabled keys (`4–9, *, #, D`) produce no OLED/Serial/recording change.
4. **Web Dashboard Verification:** Connect to `SmartGlove` (`glove1234`) and open `http://192.168.4.1`. Confirm ~6–7 Hz live updates.
5. **Calibration & Activity Check:**
   - Run Gyro Bias, FSR Zero, and FSR Reference Grip calibration.
   - Press thumb/index FSRs without moving hand -> verify activity shows **Finger pressure detected** (NOT writing).
   - Move hand without pressing FSRs -> verify **Hand movement detected**.
   - Grip pen and write on paper -> verify **Possible writing activity**.
6. **MicroSD Recording Check:**
   - Press **`A`** (or **Start Recording**), write for 15–30 seconds, press **`1`** (or **Save Session**).
   - Verify OLED Page 5 shows updated session name and count; in the web dashboard Saved Sessions table, click **View** and **Download CSV** to inspect all 17 columns (`timestamp_ms` through `activity`).
7. **MicroSD Fault Tolerance Check:** Boot without a MicroSD card installed and confirm clear `MicroSD: ERROR` reporting on OLED/Web while IMU, FSRs, calibration, and dashboard graphs continue running at full rate.

---

## 9. Known Hardware & Software Limitations

- **No optical tracking sensor or GPS:** The hardware has no optical mouse/camera sensor and no GPS receiver. It does **not** record true pen X/Y surface coordinates or GPS latitude/longitude.
- **No magnetometer (6-axis IMU only):** MPU6500 contains an accelerometer and gyroscope without a 3-axis compass. **Roll and pitch** are gravity-stabilized via complementary filtering, whereas **relative yaw** integrates Gyro Z and **will drift over time**.
- **Experimental trail is an estimate only:** The dashboard motion trail canvas reflects relative angular motion and is not an accurate reconstruction of written letters.
- **Relative pressure percentage:** Without weight-scale calibration against known forces (e.g., Newtons/grams), FSR readings represent relative percentages (`0%` = relaxed baseline, `100%` = calibrated comfortable writing grip).
- **Single-AP ESP32 throughput:** Keep 1–2 client devices connected to `SmartGlove` for smooth 6–7 Hz telemetry while logging at 50 Hz to MicroSD.
- **USB power recommended for V1:** Prototype firmware targets USB-powered testing on ESP32 DevKit V1; no battery fuel-gauge or charger management is included.
