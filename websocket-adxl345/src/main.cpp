/*
 * websocket-adxl345 — Captive portal with WebSocket + ADXL345 flood read
 *
 * Builds on the "websocket" demo by adding real-time accelerometer data.
 * The ADXL345 is read as fast as the I²C bus allows ("flood read") and the
 * raw X / Y / Z values are streamed to every connected WebSocket client as
 * newline-delimited JSON objects.
 *
 * Wiring (ESP32-C3 SuperMini default I²C pins)
 * ─────────────────────────────────────────────
 *   ADXL345 SDA  →  GPIO 8
 *   ADXL345 SCL  →  GPIO 9
 *   ADXL345 VCC  →  3.3 V
 *   ADXL345 GND  →  GND
 *   (ADXL345 SDO pulled LOW → I²C address 0x53)
 *
 * How it works
 * ─────────────
 * 1. Wi-Fi AP + DNS server (same as "simple" / "websocket").
 * 2. HTTP server on port 80 serves the portal page.
 * 3. WebSocket server on port 81 streams ADXL345 samples as fast as possible.
 * 4. The portal page renders a live scrolling chart of all three axes.
 */

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiAP.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <WebSocketsServer.h>
#include <Adafruit_ADXL345_U.h>

// ── Configuration ────────────────────────────────────────────────────────────
static const char *AP_SSID     = "ESP32-C3-ADXL-Portal";
static const char *AP_PASSWORD = "";
static const byte  DNS_PORT    = 53;

// I²C pins for ESP32-C3 SuperMini
static const int   SDA_PIN = 8;
static const int   SCL_PIN = 9;

// Maximum WebSocket broadcast rate (ms between frames)
// Set to 0 for maximum speed (flood mode).
static const uint32_t BROADCAST_INTERVAL_MS = 0;
// ─────────────────────────────────────────────────────────────────────────────

DNSServer        dnsServer;
WebServer        httpServer(80);
WebSocketsServer wsServer(81);

Adafruit_ADXL345_Unified accel(12345);   // unique sensor ID

static bool     accelOk    = false;
static uint32_t lastSendMs = 0;

// ── Portal page ───────────────────────────────────────────────────────────────
static const char PORTAL_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ADXL345 Portal</title>
  <style>
    * { box-sizing: border-box; }
    body { font-family: sans-serif; margin: 0; background: #111; color: #eee;
           display: flex; flex-direction: column; align-items: center;
           padding: 1rem; }
    h1 { margin: .5rem 0; font-size: 1.2rem; }
    #status { font-size: .9rem; margin-bottom: .5rem; }
    #info { font-size: 1rem; margin-bottom: .8rem; font-family: monospace; }
    canvas { background: #1e1e1e; border-radius: 8px; width: 100%;
             max-width: 640px; }
    .legend { display: flex; gap: 1.5rem; margin-top: .5rem; font-size: .85rem; }
    .dot { display: inline-block; width: 12px; height: 12px;
           border-radius: 50%; margin-right: 4px; }
  </style>
</head>
<body>
  <h1>&#128246; ESP32-C3 — ADXL345 Flood Read</h1>
  <div id="status">Connecting …</div>
  <div id="info">X: — &nbsp; Y: — &nbsp; Z: —</div>
  <canvas id="chart" height="260"></canvas>
  <div class="legend">
    <span><span class="dot" style="background:#e74c3c"></span>X</span>
    <span><span class="dot" style="background:#2ecc71"></span>Y</span>
    <span><span class="dot" style="background:#3498db"></span>Z</span>
  </div>

  <script>
    const SAMPLES = 300;
    const bufX = new Float32Array(SAMPLES);
    const bufY = new Float32Array(SAMPLES);
    const bufZ = new Float32Array(SAMPLES);
    let   head = 0, count = 0;

    const canvas  = document.getElementById('chart');
    const ctx     = canvas.getContext('2d');
    const infoEl  = document.getElementById('info');
    const statusEl = document.getElementById('status');

    // Resize canvas to match CSS width
    function resize() {
      canvas.width  = canvas.offsetWidth;
      canvas.height = canvas.offsetHeight;
    }
    resize();
    window.addEventListener('resize', resize);

    function push(x, y, z) {
      bufX[head] = x; bufY[head] = y; bufZ[head] = z;
      head = (head + 1) % SAMPLES;
      if (count < SAMPLES) count++;
    }

    function draw() {
      const W = canvas.width, H = canvas.height;
      ctx.clearRect(0, 0, W, H);

      const lines = [
        { buf: bufX, color: '#e74c3c' },
        { buf: bufY, color: '#2ecc71' },
        { buf: bufZ, color: '#3498db' },
      ];

      const scale = H / 40;   // ±20 m/s² covers ±2 g range
      const mid   = H / 2;

      lines.forEach(({ buf, color }) => {
        ctx.beginPath();
        ctx.strokeStyle = color;
        ctx.lineWidth   = 1.5;
        for (let i = 0; i < count; i++) {
          const idx = (head - count + i + SAMPLES) % SAMPLES;
          const px  = (i / (SAMPLES - 1)) * W;
          const py  = mid - buf[idx] * scale;
          i === 0 ? ctx.moveTo(px, py) : ctx.lineTo(px, py);
        }
        ctx.stroke();
      });

      // Zero line
      ctx.beginPath();
      ctx.strokeStyle = '#444';
      ctx.lineWidth   = 1;
      ctx.moveTo(0, mid);
      ctx.lineTo(W, mid);
      ctx.stroke();

      requestAnimationFrame(draw);
    }

    requestAnimationFrame(draw);

    // ── WebSocket ─────────────────────────────────────────────────────────
    const ws = new WebSocket('ws://' + location.hostname + ':81');
    ws.onopen  = () => { statusEl.textContent = '🟢 Connected — streaming …'; };
    ws.onclose = () => { statusEl.textContent = '🔴 Disconnected'; };
    ws.onerror = (e) => { statusEl.textContent = '⚠️ Error'; };

    ws.onmessage = (ev) => {
      let obj;
      try { obj = JSON.parse(ev.data); } catch (_) { return; }
      if (obj.x === undefined) return;
      push(obj.x, obj.y, obj.z);
      infoEl.innerHTML =
        'X: <b>' + obj.x.toFixed(2) + '</b>&nbsp; ' +
        'Y: <b>' + obj.y.toFixed(2) + '</b>&nbsp; ' +
        'Z: <b>' + obj.z.toFixed(2) + '</b>&nbsp; m/s²';
    };
  </script>
</body>
</html>
)rawliteral";

// ── WebSocket event handler ───────────────────────────────────────────────────
void onWsEvent(uint8_t clientNum, WStype_t type,
               uint8_t *payload, size_t /*length*/) {
    switch (type) {
        case WStype_DISCONNECTED:
            Serial.printf("[WS] Client #%u disconnected\n", clientNum);
            break;
        case WStype_CONNECTED: {
            IPAddress ip = wsServer.remoteIP(clientNum);
            Serial.printf("[WS] Client #%u connected from %s\n",
                          clientNum, ip.toString().c_str());
            break;
        }
        case WStype_TEXT:
            // ignore inbound messages in this demo
            break;
        default:
            break;
    }
}

// ── HTTP handlers ─────────────────────────────────────────────────────────────
void handleRoot() {
    httpServer.send_P(200, "text/html", PORTAL_HTML);
}

// ── Setup ─────────────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n[websocket-adxl345] Captive portal starting …");

    // I²C + ADXL345
    Wire.begin(SDA_PIN, SCL_PIN);
    if (!accel.begin()) {
        Serial.println("[websocket-adxl345] ADXL345 not found — check wiring!");
    } else {
        accel.setRange(ADXL345_RANGE_2_G);
        accelOk = true;
        Serial.println("[websocket-adxl345] ADXL345 initialised (±2 g)");
    }

    // Wi-Fi AP
    WiFi.mode(WIFI_AP);
    if (strlen(AP_PASSWORD) >= 8) {
        WiFi.softAP(AP_SSID, AP_PASSWORD);
    } else {
        WiFi.softAP(AP_SSID);
    }
    IPAddress apIP = WiFi.softAPIP();
    Serial.print("[websocket-adxl345] AP IP: ");
    Serial.println(apIP);

    dnsServer.start(DNS_PORT, "*", apIP);
    Serial.println("[websocket-adxl345] DNS server started");

    httpServer.onNotFound(handleRoot);
    httpServer.on("/", handleRoot);
    httpServer.begin();
    Serial.println("[websocket-adxl345] HTTP server started");

    wsServer.begin();
    wsServer.onEvent(onWsEvent);
    Serial.println("[websocket-adxl345] WebSocket server started on port 81");
    Serial.println("[websocket-adxl345] Ready — SSID: " + String(AP_SSID));
}

// ── Loop ──────────────────────────────────────────────────────────────────────
void loop() {
    dnsServer.processNextRequest();
    httpServer.handleClient();
    wsServer.loop();

    if (!accelOk) {
        return;
    }

    uint32_t now = millis();
    if (now - lastSendMs >= BROADCAST_INTERVAL_MS) {
        lastSendMs = now;

        sensors_event_t event;
        accel.getEvent(&event);

        // Build compact JSON: {"x":0.00,"y":0.00,"z":9.81}
        char buf[64];
        snprintf(buf, sizeof(buf), "{\"x\":%.2f,\"y\":%.2f,\"z\":%.2f}",
                 event.acceleration.x,
                 event.acceleration.y,
                 event.acceleration.z);

        wsServer.broadcastTXT(buf);
    }
}
