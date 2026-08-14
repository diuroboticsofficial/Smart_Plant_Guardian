# Plant Guardian — ESP32 firmware

Auto-watering plant monitor: soil moisture, temperature/humidity (DHT), OLED
status screen, relay-driven water pump, and a live web dashboard served
directly from the ESP32 (no app, no cloud, no internet required — just the
same WiFi network).

## Files

- `PlantGuardian.ino` — main sketch (sensors, pump logic, web server)
- `config.h` — **edit this first**: WiFi credentials, pin numbers, calibration, thresholds
- `webpage.h` — the dashboard (HTML/CSS/JS), embedded in flash, no SD card needed

## Required libraries (Arduino IDE → Library Manager)

- `Adafruit GFX Library`
- `Adafruit SSD1306`
- `DHT sensor library` (by Adafruit)
- `Adafruit Unified Sensor` (auto-installed as a dependency of the above)

Board: **ESP32 Dev Module** (esp32 board package by Espressif, installed via
Boards Manager URL `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`).

## Quick start

1. Open `config.h`, set `WIFI_SSID` / `WIFI_PASSWORD`.
2. Wire the hardware per the workshop guide (pin map is also listed at the
   top of `config.h`).
3. Upload the sketch.
4. Open Serial Monitor at **115200 baud**. After connecting to WiFi it prints:
   ```
   Dashboard IP address: http://192.168.x.x
   Also reachable at: http://plantguardian.local
   ```
5. Open that address in a phone/laptop browser on the **same WiFi network**.

## Calibrating the soil sensor

Raw ADC values vary per sensor/board. To calibrate:

1. Upload the sketch, open Serial Monitor.
2. Temporarily add `Serial.println(g_soilRaw);` inside `readSensors()` (or
   just watch the `/data` endpoint) with the probe **in dry air** → note the
   value → set as `SOIL_RAW_DRY` in `config.h`.
3. Dip the probe in a cup of **water** → note the value → set as
   `SOIL_RAW_WET` in `config.h`.
4. Re-upload.

## How the control logic works

- **Auto mode** (default): pump turns ON when soil moisture ≤
  `SOIL_DRY_THRESHOLD` (default 30%), and OFF once it reaches
  `SOIL_WET_THRESHOLD` (default 80%).
- **Manual mode**: tapping ON/OFF on the dashboard switches out of auto and
  gives full manual control; "Switch to AUTO" hands control back.
- **Safety cutoff**: the pump is force-stopped after `PUMP_MAX_RUN_MS`
  (default 30s) regardless of mode, in case a sensor gets stuck.

## API (used by the dashboard, handy for testing with a browser/curl)

| Endpoint            | Method | Description                          |
|----------------------|--------|---------------------------------------|
| `/`                  | GET    | Dashboard page                        |
| `/data`              | GET    | Current sensor + pump JSON            |
| `/history`           | GET    | Last 30 logged readings (for chart)   |
| `/events`            | GET    | Watering event log (report)           |
| `/api/pump/on`       | GET    | Force pump ON, switches to manual     |
| `/api/pump/off`      | GET    | Force pump OFF, switches to manual    |
| `/api/mode/auto`     | GET    | Switch back to automatic control      |
