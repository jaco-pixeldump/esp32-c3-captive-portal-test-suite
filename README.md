# esp32-c3-captive-portal-test-suite

A collection of three progressive PlatformIO / pioarduino projects to explore
the captive-portal feature on the **ESP32-C3 SuperMini**.

Each project adds one layer of complexity on top of the previous one so you
can follow the concept step by step.

---

## Projects

### 1. `simple/` — Basic captive portal

The simplest possible captive portal:

* Wi-Fi Access Point is started with a configurable SSID.
* A DNS server intercepts every domain-name query and answers with the AP's
  own IP address, forcing clients into the portal.
* An HTTP server serves a single static HTML page to every request path.

**Good for:** understanding how DNS hijacking and the basic AP/HTTP server
combination work.

---

### 2. `websocket/` — Captive portal + WebSocket echo

Extends the `simple` demo with a **WebSocket server on port 81**:

* The portal page opens a WebSocket connection (`ws://192.168.4.1:81`).
* Any text message sent by the client is **echoed back** by the ESP32-C3.
* The server broadcasts a periodic `ping` JSON object; the browser replies
  with a `pong` and displays the round-trip time.

**Good for:** learning how to run a WebSocket server alongside the captive
portal HTTP server and how to exchange real-time messages.

---

### 3. `websocket-adxl345/` — Captive portal + WebSocket + ADXL345 flood read

Extends the `websocket` demo with **live accelerometer data**:

* An **ADXL345** accelerometer is read over I²C as fast as the bus allows
  ("flood read") and each sample is broadcast as a compact JSON object
  (`{"x":…,"y":…,"z":…}` in m/s²).
* The portal page renders a live **scrolling three-axis chart** (Canvas 2D).

**Wiring (ESP32-C3 SuperMini default I²C pins):**

| ADXL345 pin | ESP32-C3 pin |
|-------------|-------------|
| SDA         | GPIO 8      |
| SCL         | GPIO 9      |
| VCC         | 3.3 V       |
| GND         | GND         |
| SDO         | GND (→ address 0x53) |

**Good for:** understanding how to stream high-rate sensor data through a
WebSocket connection embedded in a captive portal.

---

## Getting started

1. Install [PlatformIO](https://platformio.org/).
2. Open the project folder of your choice in VS Code (or use the CLI).
3. Adjust `AP_SSID` / `AP_PASSWORD` at the top of `src/main.cpp`.
4. Build and upload:
   ```bash
   pio run -t upload
   ```
5. Connect a phone or laptop to the Wi-Fi network whose name matches
   `AP_SSID`. The captive-portal page should open automatically.
