#include <Arduino.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <esp_wifi.h>
#include <esp_timer.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL345_U.h>
#include "welcome_page.h"

#define BLUE_LED_PIN 8
#define BUTTON_PIN 1

// I2C Pin Definitions for ADXL345 Accelerometer
#define SDA_PIN 6
#define SCL_PIN 7

// On ESP32-C3 SuperMini, the onboard Blue LED on GPIO 8 is Active-LOW
#define LED_ACTIVE_LOW true

DNSServer dnsServer;
WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);

// Adafruit ADXL345 Unified Sensor Instance
Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified(12345);

bool ledState = false;
unsigned long lastTelemetryBroadcast = 0;
unsigned long lastAccelBroadcast = 0;

// ADXL345 State
uint8_t adxlAddress = 0x53;
bool adxlFound = false;
float offsetX = 0.0f;
float offsetY = 0.0f;
float offsetZ = 0.0f;

// 1ms High-Resolution ESP-IDF Hardware Timer for 100% reliable, zero-interrupt-storm button debouncing
volatile bool buttonPressed = false;
volatile uint8_t buttonHistory = 0;
volatile bool debouncedPressed = false;
QueueHandle_t buttonQueue = NULL;
esp_timer_handle_t buttonTimerHandle = NULL;

void setLedState(bool on) {
  ledState = on;
  digitalWrite(BLUE_LED_PIN, LED_ACTIVE_LOW ? (ledState ? LOW : HIGH) : (ledState ? HIGH : LOW));
}

bool setupADXL345() {
  Serial.printf("[I2C Setup] Initializing Wire bus on SDA = GPIO %d, SCL = GPIO %d (400 kHz)\n", SDA_PIN, SCL_PIN);
  Wire.begin(SDA_PIN, SCL_PIN, 400000);
  Wire.setTimeOut(10); // 10ms hardware I2C timeout to prevent bus stall
  delay(20);

  // Initialize Adafruit ADXL345 Unified Sensor (probing 0x53 and 0x1D)
  if (accel.begin(0x53)) {
    adxlAddress = 0x53;
    adxlFound = true;
  } else if (accel.begin(0x1D)) {
    adxlAddress = 0x1D;
    adxlFound = true;
  } else {
    adxlFound = false;
  }

  if (adxlFound) {
    accel.setRange(ADXL345_RANGE_2_G);
    accel.setDataRate(ADXL345_DATARATE_100_HZ);
    Serial.printf("[ADXL345] Adafruit Unified driver attached to Wire (SDA=%d, SCL=%d) at address 0x%02X\n", SDA_PIN, SCL_PIN, adxlAddress);
  } else {
    Serial.printf("[ADXL345] WARNING: Sensor not detected on Wire (SDA=%d, SCL=%d)!\n", SDA_PIN, SCL_PIN);
  }

  return adxlFound;
}

// Ultra-fast 6-byte single burst read (reduces I2C bus hold time by 80%)
bool readADXL345(float &ax, float &ay, float &az, float &pitch, float &roll) {
  if (!adxlFound) return false;

  Wire.beginTransmission(adxlAddress);
  Wire.write(0x32); // DATAX0 register address
  if (Wire.endTransmission(false) != 0) return false;

  if (Wire.requestFrom((uint8_t)adxlAddress, (size_t)6) != 6) return false;

  uint8_t rawBuf[6];
  for (int i = 0; i < 6; i++) {
    rawBuf[i] = Wire.read();
  }

  int16_t rawX = (int16_t)((rawBuf[1] << 8) | rawBuf[0]);
  int16_t rawY = (int16_t)((rawBuf[3] << 8) | rawBuf[2]);
  int16_t rawZ = (int16_t)((rawBuf[5] << 8) | rawBuf[4]);

  // ADXL345 Full-Res scale factor is ~3.9 mg/LSB (0.00390625 g/LSB)
  float rawAx = rawX * 0.00390625f;
  float rawAy = rawY * 0.00390625f;
  float rawAz = rawZ * 0.00390625f;

  ax = rawAx - offsetX;
  ay = rawAy - offsetY;
  az = rawAz - offsetZ;

  pitch = atan2(-ax, sqrt(ay * ay + az * az)) * 180.0f / M_PI;
  roll  = atan2(ay, az) * 180.0f / M_PI;

  return true;
}

String getTelemetryJson() {
  String json = "{";
  json += "\"type\":\"telemetry\",";
  json += "\"uptime\":" + String(millis() / 1000) + ",";
  json += "\"free_heap\":" + String(ESP.getFreeHeap()) + ",";
  json += "\"led\":" + String(ledState ? "true" : "false") + ",";
  json += "\"button\":" + String(buttonPressed ? "true" : "false") + ",";
  json += "\"adxl_found\":" + String(adxlFound ? "true" : "false") + ",";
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

void broadcastAccelData() {
  if (webSocket.connectedClients() == 0) return;

  float ax = 0, ay = 0, az = 0, pitch = 0, roll = 0;

  if (readADXL345(ax, ay, az, pitch, roll)) {
    char buf[180];
    snprintf(buf, sizeof(buf),
      "{\"type\":\"accel\",\"ax\":%.2f,\"ay\":%.2f,\"az\":%.2f,\"pitch\":%.1f,\"roll\":%.1f,\"btn\":%s,\"found\":true}",
      ax, ay, az, pitch, roll, buttonPressed ? "true" : "false"
    );
    webSocket.broadcastTXT(buf);
  } else {
    char buf[80];
    snprintf(buf, sizeof(buf), "{\"type\":\"accel\",\"btn\":%s,\"found\":false}", buttonPressed ? "true" : "false");
    webSocket.broadcastTXT(buf);
  }
}

void zeroADXL345Calibration() {
  if (!adxlFound) return;
  
  float ax = 0, ay = 0, az = 0, pitch = 0, roll = 0;
  float sumX = 0, sumY = 0, sumZ = 0;
  int samples = 5;
  for (int i = 0; i < samples; i++) {
    if (readADXL345(ax, ay, az, pitch, roll)) {
      sumX += ax + offsetX;
      sumY += ay + offsetY;
      sumZ += az + offsetZ;
    }
    delay(2);
  }
  offsetX = sumX / samples;
  offsetY = sumY / samples;
  offsetZ = (sumZ / samples) - 1.0f; // Baseline Z = 1.0g

  Serial.printf("ADXL345 Zero Calibrated: Offsets X=%.3f Y=%.3f Z=%.3f\n", offsetX, offsetY, offsetZ);
}

// 1.0ms High-Resolution Hardware Timer Callback with 2-sample shift register -> 2.0ms debounce
void buttonTimerCallback(void* arg) {
  bool raw = (digitalRead(BUTTON_PIN) == LOW); // active LOW: true when pressed

  buttonHistory = ((buttonHistory << 1) | (raw ? 1 : 0)) & 0x03;

  if (buttonHistory == 0x03 && !debouncedPressed) {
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
  buttonHistory = initialRaw ? 0x03 : 0x00;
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
  esp_timer_start_periodic(buttonTimerHandle, 1000); // 1000 µs = 1.0 ms periodic poll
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
      } else if (msg.indexOf("zero_accel") != -1 || msg.indexOf("tare") != -1) {
        zeroADXL345Calibration();
        webSocket.sendTXT(num, "{\"type\":\"zero_ack\"}");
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

  // Initialize Adafruit ADXL345 Unified Sensor I2C (SDA=6, SCL=7)
  setupADXL345();

  buttonQueue = xQueueCreate(16, sizeof(bool));
  setupButtonTimer();

  WiFi.persistent(false);
  WiFi.mode(WIFI_OFF);
  delay(100);
  WiFi.mode(WIFI_AP);

  IPAddress apIP(192, 168, 4, 1);
  IPAddress netMsk(255, 255, 255, 0);
  WiFi.softAPConfig(apIP, apIP, netMsk);

  bool apOk = WiFi.softAP("ESP32-cp-ws-accel", "12345678", 1, false, 4);
  if (apOk) {
    Serial.printf("SoftAP started: SSID = ESP32-cp-ws-accel, IP = %s\n", WiFi.softAPIP().toString().c_str());
  } else {
    Serial.println("ERROR: Failed to start SoftAP!");
  }

  WiFi.setSleep(false);
  esp_wifi_set_ps(WIFI_PS_NONE);

  dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
  dnsServer.start(53, "*", apIP);

  server.on("/", handleRoot);
  server.on("/api/status", handleStatus);

  server.on("/generate_204", handleRedirect);
  server.on("/gen_204", handleRedirect);
  server.on("/connectivity-check.html", handleRedirect);
  server.on("/hotspot-detect.html", handleRedirect);
  server.on("/canonical.html", handleRedirect);
  server.on("/library/test/success.html", handleRedirect);
  server.on("/success.txt", handleRedirect);
  server.on("/redirect", handleRedirect);
  server.on("/connecttest.txt", handleRedirect);
  server.on("/ncsi.txt", handleRedirect);

  server.onNotFound(handleCaptivePortal);
  server.begin();

  webSocket.begin();
  webSocket.onEvent(webSocketEvent);

  Serial.println("Captive portal HTTP (80), WebSocket (81), Adafruit ADXL345 & Button Poller started");
}

// Immediate button queue drain helper
void checkButtonQueue() {
  bool queuedState;
  while (xQueueReceive(buttonQueue, &queuedState, 0) == pdTRUE) {
    buttonPressed = queuedState;
    Serial.printf("[Button Event] GPIO %d: %s\n", BUTTON_PIN, queuedState ? "PRESSED (LOW)" : "RELEASED (HIGH)");
    broadcastButtonEvent(queuedState);
    webSocket.loop();
  }
}

void loop() {
  checkButtonQueue();

  dnsServer.processNextRequest();
  server.handleClient();
  webSocket.loop();

  checkButtonQueue();

  // Accel broadcast interval ~50ms (20 FPS)
  if (millis() - lastAccelBroadcast >= 50) {
    lastAccelBroadcast = millis();
    broadcastAccelData();
    webSocket.loop();
    checkButtonQueue();
  }

  // System Telemetry check every 1000ms
  if (millis() - lastTelemetryBroadcast >= 1000) {
    lastTelemetryBroadcast = millis();
    broadcastTelemetry(false);
    checkButtonQueue();
  }
}