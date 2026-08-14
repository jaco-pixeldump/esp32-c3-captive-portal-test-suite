#include <Arduino.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <WiFi.h>
#include "portal_page.h"

#define LED_PIN 8

// ESP32-C3 SuperMini onboard LED is connected to GPIO8 (active LOW: LOW = ON, HIGH = OFF).
// If using an external active-HIGH LED on GPIO8, swap LOW and HIGH below.
#define LED_ON  LOW
#define LED_OFF HIGH

DNSServer dnsServer;
WebServer server(80);

bool ledState = false; // false = OFF, true = ON

void setLedState(bool state) {
  ledState = state;
  digitalWrite(LED_PIN, ledState ? LED_ON : LED_OFF);
}

void handleRoot() {
  String html = PAGE_HTML;
  html.replace("%LED_STATUS%", ledState ? "ON" : "OFF");
  html.replace("%LED_CLASS%", ledState ? "on" : "off");
  html.replace("%LED_CHECKED%", ledState ? "checked" : "");
  server.send(200, "text/html", html);
}

void handleLedSet() {
  if (server.hasArg("state")) {
    String stateArg = server.arg("state");
    if (stateArg == "1" || stateArg == "on" || stateArg == "true") {
      setLedState(true);
    } else if (stateArg == "0" || stateArg == "off" || stateArg == "false") {
      setLedState(false);
    } else if (stateArg == "toggle") {
      setLedState(!ledState);
    }
  }
  
  String json = "{\"success\":true,\"led\":" + String(ledState ? "true" : "false") + "}";
  server.send(200, "application/json", json);
}

void handleLedOn() {
  setLedState(true);
  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "");
}

void handleLedOff() {
  setLedState(false);
  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "");
}

void handleLedToggle() {
  setLedState(!ledState);
  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "");
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  setLedState(false);

  WiFi.softAP("ESP32-captive-simple");

  // 2. start DNS server on canonical port 53
  dnsServer.start(53, "*", WiFi.softAPIP());

  // HTTP routing
  server.on("/", handleRoot);
  server.on("/led/on", handleLedOn);
  server.on("/led/off", handleLedOff);
  server.on("/led/toggle", handleLedToggle);
  server.on("/api/led/set", handleLedSet);

  // 3. main page response on unrecognized path (Captive Portal)
  server.onNotFound([]() {
    server.sendHeader("Location", "http://192.168.4.1/", true);
    server.send(302, "text/plain", "");
  });

  server.begin();
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
}

