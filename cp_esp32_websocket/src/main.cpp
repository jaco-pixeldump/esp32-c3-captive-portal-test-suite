#include <Arduino.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <esp_wifi.h>
#include <esp_timer.h>
#include "welcome_page.h"

#define BLUE_LED_PIN 8
#define BUTTON_PIN 1

// On ESP32-C3 SuperMini, the onboard Blue LED on GPIO 8 is Active-LOW
#define LED_ACTIVE_LOW true

DNSServer dnsServer;
WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);

bool ledState = false;
unsigned long lastTelemetryBroadcast = 0;

// 2ms High-Resolution ESP-IDF Hardware Timer for 100% reliable, zero-interrupt-storm button debouncing
volatile bool buttonPressed = false;
volatile uint8_t buttonHistory = 0;
volatile bool debouncedPressed = false;
QueueHandle_t buttonQueue = NULL;
esp_timer_handle_t buttonTimerHandle = NULL;

void setLedState(bool on) {
  ledState = on;
  digitalWrite(BLUE_LED_PIN, LED_ACTIVE_LOW ? (ledState ? LOW : HIGH) : (ledState ? HIGH : LOW));
}

String getTelemetryJson() {
  String json = "{";
  json += "\"type\":\"telemetry\",";
  json += "\"uptime\":" + String(millis() / 1000) + ",";
  json += "\"free_heap\":" + String(ESP.getFreeHeap()) + ",";
  json += "\"led\":" + String(ledState ? "true" : "false") + ",";
  json += "\"button\":" + String(buttonPressed ? "true" : "false") + ",";
  json += "\"clients\":" + String(webSocket.connectedClients());
  json += "}";
  return json;
}

String lastBroadcastPayload = "";

void broadcastTelemetry(bool force = false) {
  if (webSocket.connectedClients() == 0) return;

  String payload = getTelemetryJson();
  if (force || payload != lastBroadcastPayload) {
    lastBroadcastPayload = payload;
    webSocket.broadcastTXT(payload);
  }
}

// Fast Dedicated Button Event Message (25 bytes) over WebSocket
void broadcastButtonEvent(bool state) {
  if (webSocket.connectedClients() == 0) return;
  String json = "{\"type\":\"btn\",\"state\":" + String(state ? "true" : "false") + "}";
  webSocket.broadcastTXT(json);
}

// High-Resolution Hardware Timer Callback (Fires every 2.0ms in esp_timer task context)
void buttonTimerCallback(void* arg) {
  bool raw = (digitalRead(BUTTON_PIN) == LOW); // active LOW: true when pressed

  buttonHistory = ((buttonHistory << 1) | (raw ? 1 : 0)) & 0x07;

  if (buttonHistory == 0x07 && !debouncedPressed) {
    debouncedPressed = true;
    buttonPressed = true;
    bool msg = true;
    xQueueSend(buttonQueue, &msg, 0);
  } else if (buttonHistory == 0x00 && debouncedPressed) {
    debouncedPressed = false;
    buttonPressed = false;
    bool msg = false;
    xQueueSend(buttonQueue, &msg, 0);
  }
}

void setupButtonTimer() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  bool initialRaw = (digitalRead(BUTTON_PIN) == LOW);
  buttonHistory = initialRaw ? 0x07 : 0x00;
  debouncedPressed = initialRaw;
  buttonPressed = initialRaw;

  Serial.printf("[Button Setup] Polling GPIO %d with INPUT_PULLUP (Initial state: %s)\n", BUTTON_PIN, initialRaw ? "PRESSED" : "RELEASED");

  const esp_timer_create_args_t timerArgs = {
    .callback = &buttonTimerCallback,
    .arg = NULL,
    .dispatch_method = ESP_TIMER_TASK,
    .name = "btn_timer"
  };
  esp_timer_create(&timerArgs, &buttonTimerHandle);
  esp_timer_start_periodic(buttonTimerHandle, 2000); // 2000 µs = 2.0 ms
}


void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  switch (type) {
    case WStype_DISCONNECTED:
      Serial.printf("[%u] Disconnected!\n", num);
      break;

    case WStype_CONNECTED: {
      IPAddress ip = webSocket.remoteIP(num);
      Serial.printf("[%u] Connected from %d.%d.%d.%d\n", num, ip[0], ip[1], ip[2], ip[3]);
      String json = getTelemetryJson();
      webSocket.sendTXT(num, json);
      break;
    }

    case WStype_TEXT: {
      String msg = String((char*)payload).substring(0, length);
      if (msg.indexOf("toggle_led") != -1) {
        if (msg.indexOf("\"state\":true") != -1 || msg.indexOf("\"state\": true") != -1) {
          setLedState(true);
        } else if (msg.indexOf("\"state\":false") != -1 || msg.indexOf("\"state\": false") != -1) {
          setLedState(false);
        } else {
          setLedState(!ledState);
        }
        broadcastTelemetry(true);
      } else if (msg.indexOf("ping") != -1) {
        webSocket.sendTXT(num, "{\"type\":\"pong\"}");
      } else if (msg.indexOf("reboot") != -1) {
        webSocket.sendTXT(num, "{\"type\":\"rebooting\"}");
        delay(200);
        ESP.restart();
      }
      break;
    }

    default:
      break;
  }
}

void handleRoot() {
  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "-1");
  server.send(200, "text/html", WELCOME_HTML);
}

void handleStatus() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send(200, "application/json", getTelemetryJson());
}

void handleRedirect() {
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "-1");
  server.send(302, "text/html", "<!DOCTYPE html><html><head><meta http-equiv=\"refresh\" content=\"0; url=http://192.168.4.1/\"/></head><body><a href=\"http://192.168.4.1/\">Redirecting to Captive Portal...</a></body></html>");
}

void handleCaptivePortal() {
  String hostHeader = server.hostHeader();
  if (hostHeader != "192.168.4.1" && hostHeader != "192.168.4.1:80") {
    handleRedirect();
    return;
  }
  handleRoot();
}

void setup() {
  Serial.begin(115200);

  pinMode(BLUE_LED_PIN, OUTPUT);
  setLedState(false);

  // Create FreeRTOS Queue for up to 16 button events
  buttonQueue = xQueueCreate(16, sizeof(bool));

  // Initialize ESP-IDF High-Resolution 2ms Timer for button polling
  setupButtonTimer();

  // Clear persistent NVS storage and reset Wi-Fi mode
  WiFi.persistent(false);
  WiFi.mode(WIFI_OFF);
  delay(100);
  WiFi.mode(WIFI_AP);

  // Configure explicit AP IP & Subnet for reliable DHCP gateway/DNS assignment
  IPAddress apIP(192, 168, 4, 1);
  IPAddress netMsk(255, 255, 255, 0);
  WiFi.softAPConfig(apIP, apIP, netMsk);

  // WPA2 Passphrase MUST be at least 8 characters long (e.g. "12345678").
  bool apOk = WiFi.softAP("ESP32-cportal-websocket", "12345678", 1, false, 4);
  if (apOk) {
    Serial.printf("SoftAP started: SSID = ESP32-cportal-websocket, IP = %s\n", WiFi.softAPIP().toString().c_str());
  } else {
    Serial.println("ERROR: Failed to start SoftAP!");
  }

  // Disable Wi-Fi power save mode to eliminate DTIM sleep latency
  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);

  // DNS Server - resolve all queries to 192.168.4.1
  dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
  dnsServer.start(53, "*", apIP);

  // Web Server (Port 80)
  server.on("/", handleRoot);
  server.on("/api/status", handleStatus);

  // Probe URLs must respond with HTTP 302 Redirect to http://192.168.4.1/
  server.on("/generate_204", handleRedirect);           // Android probe
  server.on("/gen_204", handleRedirect);                // Android probe
  server.on("/connectivity-check.html", handleRedirect); // Android probe
  server.on("/hotspot-detect.html", handleRedirect);    // iOS / macOS probe
  server.on("/canonical.html", handleRedirect);         // iOS / macOS probe
  server.on("/library/test/success.html", handleRedirect); // Apple probe
  server.on("/success.txt", handleRedirect);            // Apple probe
  server.on("/redirect", handleRedirect);               // Windows probe
  server.on("/connecttest.txt", handleRedirect);        // Windows probe
  server.on("/ncsi.txt", handleRedirect);               // Windows probe

  server.onNotFound(handleCaptivePortal);
  server.begin();

  // WebSocket Server (Port 81)
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);

  Serial.println("Captive portal HTTP (80), WebSocket (81) & esp_timer Button Poller started");
}

void loop() {
  // Process all queued button events in sequence with fast 25-byte payload
  bool queuedState;
  while (xQueueReceive(buttonQueue, &queuedState, 0) == pdTRUE) {
    buttonPressed = queuedState;
    broadcastButtonEvent(queuedState); // Instant 25-byte fast frame
    webSocket.loop();
  }

  dnsServer.processNextRequest();
  server.handleClient();
  webSocket.loop();

  // Broadcast telemetry check every 1000ms (only sends if payload content changed)
  if (millis() - lastTelemetryBroadcast >= 1000) {
    lastTelemetryBroadcast = millis();
    broadcastTelemetry(false);
  }
}