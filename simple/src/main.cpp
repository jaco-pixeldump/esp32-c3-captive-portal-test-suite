/*
 * simple — Basic captive portal for ESP32-C3 SuperMini
 *
 * The device starts as a Wi-Fi Access Point.  Every DNS query is answered
 * with the AP's own IP address so that connecting clients are redirected to
 * a small "captive portal" HTTP page, regardless of the URL they request.
 *
 * How it works
 * ─────────────
 * 1. WiFi AP is started (SSID / password configurable below).
 * 2. A lightweight DNS server listens on UDP port 53 and responds to every
 *    A-record query with the AP gateway IP (192.168.4.1 by default).
 * 3. An HTTP server listens on TCP port 80.  Any request path is served the
 *    captive-portal HTML page.
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiAP.h>
#include <WebServer.h>
#include <DNSServer.h>

// ── Configuration ────────────────────────────────────────────────────────────
static const char *AP_SSID     = "ESP32-C3-Portal";
static const char *AP_PASSWORD = "";          // leave empty for open AP
static const byte  DNS_PORT    = 53;
// ─────────────────────────────────────────────────────────────────────────────

DNSServer  dnsServer;
WebServer  httpServer(80);

// ── Portal page ──────────────────────────────────────────────────────────────
static const char PORTAL_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Captive Portal</title>
  <style>
    body { font-family: sans-serif; display: flex; justify-content: center;
           align-items: center; min-height: 100vh; margin: 0;
           background: #f0f0f0; }
    .card { background: #fff; border-radius: 12px; padding: 2rem 2.5rem;
            box-shadow: 0 4px 16px rgba(0,0,0,.12); text-align: center;
            max-width: 360px; }
    h1 { margin-top: 0; color: #333; }
    p  { color: #555; line-height: 1.5; }
  </style>
</head>
<body>
  <div class="card">
    <h1>&#128246; ESP32-C3 Portal</h1>
    <p>You are connected to the ESP32-C3 SuperMini captive portal.</p>
    <p>This is the <strong>simple</strong> demo — just a plain HTTP page
       served from the microcontroller.</p>
  </div>
</body>
</html>
)rawliteral";

// Serve the portal page for every request path
void handleRoot() {
    httpServer.send_P(200, "text/html", PORTAL_HTML);
}

// ── Setup ─────────────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n[simple] Captive portal starting …");

    // Start Access Point
    WiFi.mode(WIFI_AP);
    if (strlen(AP_PASSWORD) >= 8) {
        WiFi.softAP(AP_SSID, AP_PASSWORD);
    } else {
        WiFi.softAP(AP_SSID);
    }
    IPAddress apIP = WiFi.softAPIP();
    Serial.print("[simple] AP IP: ");
    Serial.println(apIP);

    // DNS: redirect all domains to the AP IP
    dnsServer.start(DNS_PORT, "*", apIP);
    Serial.println("[simple] DNS server started");

    // HTTP: serve portal page for all paths
    httpServer.onNotFound(handleRoot);
    httpServer.on("/", handleRoot);
    httpServer.begin();
    Serial.println("[simple] HTTP server started");
    Serial.println("[simple] Ready — connect to SSID: " + String(AP_SSID));
}

// ── Loop ──────────────────────────────────────────────────────────────────────
void loop() {
    dnsServer.processNextRequest();
    httpServer.handleClient();
}
