/*
 * websocket — Captive portal with a live WebSocket echo / status channel
 *
 * Builds on the "simple" demo by adding a WebSocket server.  The portal page
 * opens a WebSocket connection back to the ESP32-C3 and displays round-trip
 * latency in real time.  Any text message sent by the client is echoed back
 * by the server.
 *
 * How it works
 * ─────────────
 * 1. Wi-Fi AP + DNS server (same as "simple").
 * 2. HTTP server on port 80 serves the portal page.
 * 3. WebSocket server on port 81 (ws://192.168.4.1:81).
 *    • Every text frame is echoed back to the sender.
 *    • The server sends a periodic "ping" JSON object so the page can display
 *      the round-trip time.
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiAP.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <WebSocketsServer.h>

// ── Configuration ────────────────────────────────────────────────────────────
static const char *AP_SSID     = "ESP32-C3-WS-Portal";
static const char *AP_PASSWORD = "";
static const byte  DNS_PORT    = 53;
// ─────────────────────────────────────────────────────────────────────────────

DNSServer       dnsServer;
WebServer       httpServer(80);
WebSocketsServer wsServer(81);

static uint32_t lastPingMs = 0;

// ── Portal page ───────────────────────────────────────────────────────────────
static const char PORTAL_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>WS Captive Portal</title>
  <style>
    body { font-family: sans-serif; display: flex; flex-direction: column;
           align-items: center; min-height: 100vh; margin: 0;
           background: #f0f0f0; padding-top: 2rem; }
    .card { background: #fff; border-radius: 12px; padding: 2rem 2.5rem;
            box-shadow: 0 4px 16px rgba(0,0,0,.12); text-align: center;
            max-width: 420px; width: 90%; }
    h1 { margin-top: 0; color: #333; }
    #status { font-weight: bold; margin-bottom: 1rem; }
    #rtt { font-size: 1.4rem; color: #1a73e8; }
    #log  { text-align: left; background: #f8f8f8; border: 1px solid #ddd;
            border-radius: 6px; padding: .5rem; font-size: .8rem;
            height: 140px; overflow-y: auto; margin-top: 1rem; }
    input { width: 100%; box-sizing: border-box; padding: .4rem .6rem;
            margin-top: .8rem; border: 1px solid #ccc; border-radius: 6px; }
    button { margin-top: .5rem; padding: .4rem 1.2rem; border: none;
             border-radius: 6px; background: #1a73e8; color: #fff;
             cursor: pointer; }
  </style>
</head>
<body>
  <div class="card">
    <h1>&#128246; ESP32-C3 WebSocket Portal</h1>
    <div id="status">Connecting …</div>
    <div>RTT: <span id="rtt">—</span> ms</div>
    <input id="msg" placeholder="Type a message and press Send" />
    <button onclick="sendMsg()">Send</button>
    <div id="log"></div>
  </div>

  <script>
    const host = location.hostname;
    const ws   = new WebSocket('ws://' + host + ':81');
    let   sentAt = 0;

    ws.onopen = () => {
      document.getElementById('status').textContent = '🟢 Connected';
      log('Connected to WebSocket server');
    };
    ws.onclose = () => {
      document.getElementById('status').textContent = '🔴 Disconnected';
    };
    ws.onerror = (e) => log('Error: ' + e.message);

    ws.onmessage = (ev) => {
      const now = Date.now();
      try {
        const obj = JSON.parse(ev.data);
        if (obj.type === 'ping') {
          // Server-initiated ping: record when we sent the pong so we can
          // measure round-trip when the server echoes it back.
          sentAt = now;
          ws.send(JSON.stringify({ type: 'pong', t: now }));
          return;
        }
      } catch (_) {}
      // plain text echo — measure RTT from when the user pressed Send
      const rtt = sentAt ? (now - sentAt) : '?';
      document.getElementById('rtt').textContent = rtt;
      log('Echo: ' + ev.data + '  (' + rtt + ' ms)');
      sentAt = 0;
    };

    function sendMsg() {
      const inp = document.getElementById('msg');
      if (!inp.value) return;
      sentAt = Date.now();
      ws.send(inp.value);
      log('Sent: ' + inp.value);
      inp.value = '';
    }

    function log(msg) {
      const el  = document.getElementById('log');
      const row = document.createElement('div');
      row.textContent = msg;
      el.appendChild(row);
      el.scrollTop = el.scrollHeight;
    }
  </script>
</body>
</html>
)rawliteral";

// ── WebSocket event handler ───────────────────────────────────────────────────
void onWsEvent(uint8_t clientNum, WStype_t type,
               uint8_t *payload, size_t length) {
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
            // Echo the message back
            Serial.printf("[WS] Client #%u sent: %s\n", clientNum,
                          reinterpret_cast<char *>(payload));
            wsServer.sendTXT(clientNum, payload, length);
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
    Serial.println("\n[websocket] Captive portal starting …");

    WiFi.mode(WIFI_AP);
    if (strlen(AP_PASSWORD) >= 8) {
        WiFi.softAP(AP_SSID, AP_PASSWORD);
    } else {
        WiFi.softAP(AP_SSID);
    }
    IPAddress apIP = WiFi.softAPIP();
    Serial.print("[websocket] AP IP: ");
    Serial.println(apIP);

    dnsServer.start(DNS_PORT, "*", apIP);
    Serial.println("[websocket] DNS server started");

    httpServer.onNotFound(handleRoot);
    httpServer.on("/", handleRoot);
    httpServer.begin();
    Serial.println("[websocket] HTTP server started");

    wsServer.begin();
    wsServer.onEvent(onWsEvent);
    Serial.println("[websocket] WebSocket server started on port 81");
    Serial.println("[websocket] Ready — SSID: " + String(AP_SSID));
}

// ── Loop ──────────────────────────────────────────────────────────────────────
void loop() {
    dnsServer.processNextRequest();
    httpServer.handleClient();
    wsServer.loop();

    // Send a periodic server-initiated ping to all connected clients
    uint32_t now = millis();
    if (now - lastPingMs >= 2000) {
        lastPingMs = now;
        String ping = "{\"type\":\"ping\",\"t\":" + String(now) + "}";
        wsServer.broadcastTXT(ping);
    }
}
