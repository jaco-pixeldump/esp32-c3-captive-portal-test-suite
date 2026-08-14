# ESP32-C3 Captive Portal & Realtime WebSocket Motion Hub Suite

A comprehensive PioArduino suite for the **ESP32-C3 SuperMini** featuring AP Captive Portals, full-duplex WebSocket streaming, high-precision FreeRTOS hardware timer button debouncing, and a 60 FPS floating 3D plane visualization for the **ADXL345 3-Axis Accelerometer**.

---

## Projects Included

### 1. `cp_esp32_ws_adxl345` (ADXL345 3D Motion Hub)
- **ADXL345 Accelerometer**: Interfaced via Adafruit ADXL345 Unified Sensor library over I2C (**GPIO 6** SDA, **GPIO 7** SCL).
- **Floating 3D Plane Web SPA**: Renders real-time Pitch and Roll orientations using CSS 3D transforms (`perspective: 800px`) and Exponential Moving Average (EMA) 60 FPS client interpolation.
- **Features**: Accel $X, Y, Z$ g-force gauges, zero/tare baseline calibration, Blue LED toggle (**GPIO 8**), and instant button event tracking (**GPIO 1**).

### 2. `cp_esp32_websocket` (WebSocket Control Hub)
- **Full-Duplex Communication**: Low-latency control over WebSockets (`ws://192.168.4.1:81/`).
- **Hardware Integration**: Active-LOW Blue LED toggle (**GPIO 8**), FreeRTOS `esp_timer` button debouncing (**GPIO 1**), system uptime, and free heap RAM telemetry.

### 3. `cp_esp32_simple` (Basic Captive Portal)
- Lightweight HTTP captive portal template redirecting mobile devices to `http://192.168.4.1/`.

---

## Pinout Summary (ESP32-C3 SuperMini)

| Peripheral | ESP32-C3 Pin | Mode / Configuration |
| :--- | :--- | :--- |
| **ADXL345 SDA** | **GPIO 6** | Hardware I2C Data (400 kHz) |
| **ADXL345 SCL** | **GPIO 7** | Hardware I2C Clock (400 kHz) |
| **User Button** | **GPIO 1** | `INPUT_PULLUP` (Active-LOW, 2ms hardware timer debounced) |
| **Blue Status LED**| **GPIO 8** | `OUTPUT` (Active-LOW onboard LED) |

---

## Technical Highlights

- **Task-Context FreeRTOS Queueing**: Uses `esp_timer` (2000 µs period) with 3-sample shift-register debouncing and task-safe `xQueueSend()` event dispatching.
- **Captive Portal Auto-Redirection**: Responds to Android, iOS/macOS (`hotspot-detect.html`, `generate_204`), and Windows connectivity probes with HTTP 302 redirects.
- **Zero Wi-Fi Latency**: SoftAP mode with Wi-Fi power-save disabled (`WIFI_PS_NONE`) for instant full-duplex socket responsiveness.

---

## Quick Start & Build
(change settings at your needs)

1. Open PlatformIO in VS Code or CLI.
2. Select desired project folder (e.g. `cp_esp32_ws_adxl345`).
3. Build and upload firmware:
   ```bash
   pio run --target upload
   ```
4. Connect mobile device or PC to Wi-Fi AP:
   - **SSID**: `ESP32-cportal-websocket`
   - **Passphrase**: `12345678` (passphrase is hardcoded, may be different)
5. Open browser at `http://192.168.4.1/`.


## Notes on adxl345 project
1. to preserve pretty real-time performances, Serial speed was set to 921600 br, use printf or whatever sparingly to avoid slow down reactivity
2. real adxl345 refresh rate is 20 per second, smoothing rendering is done by interpolation at UI stage

## USE at your own risk
code is meant for learning and investigation purposes, don't create issue expecting improvements for personal interests.


