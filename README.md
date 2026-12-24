# Smart Writing Glove — ESP32 Arduino IDE project

This is a modular Arduino sketch for an **ESP32 DevKit V1** breadboard prototype. It brings together the local Wi-Fi dashboard, MPU6500, 1.3-inch SH1106 OLED, two FSR inputs, 4x4 keypad, and SPI MicroSD session logging.

## Important: open the extracted sketch, not the ZIP

1. Download and extract `Smart_Writing_Glove_Arduino_IDE.zip`.
2. In Arduino IDE choose **File → Open** and open `Smart_Writing_Glove/Smart_Writing_Glove.ino`.
3. Select **ESP32 Dev Module** (ESP32 by Espressif Systems) and the correct COM port.
4. Install the libraries listed below, then click Verify/Upload.

The ZIP is a project archive; Arduino IDE does not compile a ZIP directly. Keep all files in the same extracted `Smart_Writing_Glove` folder.

## Required Arduino libraries

Install from Library Manager:
- Adafruit GFX Library
- Adafruit SH110X
- Keypad

ESP32 board package: **esp32 by Espressif Systems**. `WiFi`, `WebServer`, `Wire`, `SPI`, and `SD` are supplied by the ESP32 Arduino core.

## Pin map — ESP32 DevKit V1

| Module signal | ESP32 GPIO |
|---|---:|
| OLED + MPU6500 SDA | 21 |
| OLED + MPU6500 SCL | 22 |
| OLED VCC / GND | 3V3 / GND* |
| MPU6500 VCC / GND | 3V3 / GND* |
| FSR 1 analog junction | 34 |
| FSR 2 analog junction | 35 |
| MicroSD CS | 33 |
| MicroSD SCK | 18 |
| MicroSD MISO | 19 |
| MicroSD MOSI | 23 |
| Keypad rows R1-R4 | 13, 14, 16, 17 |
| Keypad columns C1-C4 | 25, 26, 27, 32 |

*Confirm the breakout board's input-voltage requirements before powering it. Some MicroSD modules accept 5V, some are 3.3V-only. Do not assume. All modules need a common ground. The FSR voltage divider is 3V3 → FSR → ADC junction → 10kΩ resistor → GND; ADC reads the junction.

### Keypad ribbon order

The software assumes the four row wires are R1-R4 and the four column wires are C1-C4 in the pin order above. Keypad ribbon cable order varies by manufacturer. If the key labels do not match, run a keypad test or identify the row/column wires before soldering.

## 4x4 keypad actions

Physical layout assumed:

| 1 | 2 | 3 | A |
|---|---|---|---|
| 4 | 5 | 6 | B |
| 7 | 8 | 9 | C |
| * | 0 | # | D |

| Key | Action |
|---|---|
| 1 | Save a timestamped marker in the active CSV session |
| 2 | Next OLED page |
| 3 | Previous OLED page |
| 4 | Start/resume recording |
| 5 | Stop recording |
| 6 | Create a new CSV session |
| 7 | Session-list hint (open dashboard to browse/download) |
| 8 | Save an event marker |
| 9 | Cycle OLED page |
| * | Back/status action (reserved) |
| 0 | OLED home/motion page |
| # | Save a confirmation marker |
| A | Start recording (shortcut) |
| B | Stop recording (shortcut) |
| C | Gyroscope zero-rate calibration — keep the board still while it runs |
| D | Show system-status OLED page |

The previous/next keys change the OLED page; they do not navigate a browser page. The web dashboard has its own buttons.

## Web dashboard

- ESP32 creates its own Wi-Fi access point: **SmartGlove**
- Password: **glove1234**
- Open: **http://192.168.4.1**
- Live MPU6500 acceleration/gyro, temperature, and FSR readings
- Start/stop recording, create a new session, add a marker
- List and download CSV sessions from the MicroSD card

The dashboard is local to the ESP32 and does not require internet. On a phone, choose to stay connected if it warns that this Wi-Fi has no internet.

## CSV recording

Files are created as `/S0001.CSV`, `/S0002.CSV`, etc. A session contains elapsed milliseconds, acceleration, gyro, temperature, FSR1, FSR2, keypad key, and event marker. Start recording only after the MicroSD card is detected. Use a FAT32-formatted card supported by the module.

## OLED

The sketch currently initializes a 128x64 SH1106 display at address `0x3C`, with a fallback attempt at `0x3D`. If your 1.3-inch display uses SSD1306 rather than SH1106, this display driver must be changed to the matching library/class. OLED and MPU6500 share I2C GPIO 21/22.

## Scope / limitations

- MPU6500 is an IMU, not a GPS receiver. It cannot provide actual latitude/longitude. GPS requires a separate GPS module.
- The FSR readings are raw ADC values, not calibrated force units.
- This prototype records motion/pressure/key events; it does not yet convert handwriting gestures into text. Optical tracking and recognition are not included.
- This code is structured for the classic ESP32 DevKit V1 pin map, not ESP32-C3 Super Mini.
- No battery power circuit is included. Test from USB first. Do not connect an unverified LiPo/buck/charger combination.

## Suggested first test sequence

1. Upload with OLED + MPU6500 connected; confirm motion readings and `MPU: OK`.
2. Confirm FSR values change when pressed.
3. Insert the MicroSD card and confirm `SD: READY` on the OLED status page (D).
4. Test keypad 4 (start), 1 (marker), 5 (stop).
5. Connect phone/laptop to SmartGlove and open `http://192.168.4.1`.
6. Check session list and download a CSV.

If the MPU6500 or SD module is not detected, check its wiring and voltage separately before using the recording functions.
