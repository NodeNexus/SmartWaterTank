/*
 * ESP32 smart water tank
 * Ultrasonic level sensor and a pump you start from your phone.
 * The pump always stops by itself: tank full, sensor lost, or running too long.
 */
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <algorithm>
#include "page.h"

const char *AP_SSID = "WaterTank-ESP32";
const char *AP_PASSWORD = "change-me-123";  // 8 characters or more

constexpr uint8_t TRIG_PIN = 5;
constexpr uint8_t ECHO_PIN = 18;  // through a 1k/2k divider, the HC-SR04 answers at 5 V
constexpr uint8_t PUMP_PIN = 19;

constexpr float EMPTY_CM = 50;  // sensor to water when the tank is empty
constexpr float FULL_CM = 5;    // sensor to water when the tank is full
constexpr float STOP_PCT = 95;
constexpr uint8_t MAX_MISSES = 3;                 // failed readings before the level counts as unknown
constexpr uint32_t MAX_RUN_MS = 10UL * 60000;     // guards against a dry well or a burst pipe

AsyncWebServer server(80);
float level = NAN;
bool pumpOn = false;
const char *reason = "Ready.";
uint32_t pumpStartedAt = 0;
volatile int8_t pumpRequest = -1;  // set by the web page, handled in loop()

float readDistanceCm() {
  float samples[5];
  int count = 0;
  for (int i = 0; i < 5; i++) {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
    const unsigned long echo = pulseIn(ECHO_PIN, HIGH, 30000);
    if (echo > 0) samples[count++] = echo * 0.0343f / 2;
    delay(60);  // let the last echo die away
  }
  if (count < 3) return NAN;
  std::sort(samples, samples + count);
  return samples[count / 2];
}

void updateLevel() {
  static uint8_t misses = 0;
  const float distance = readDistanceCm();
  if (isnan(distance)) {
    if (misses < MAX_MISSES) misses++;
    if (misses == MAX_MISSES) level = NAN;
    return;
  }
  misses = 0;
  level = constrain((EMPTY_CM - distance) / (EMPTY_CM - FULL_CM) * 100.0f, 0.0f, 100.0f);
}

void setPump(bool on, const char *why) {
  if (on && !pumpOn) pumpStartedAt = millis();
  if (on != pumpOn) Serial.printf("Pump %s: %s\n", on ? "on" : "off", why);
  pumpOn = on;
  reason = why;
  digitalWrite(PUMP_PIN, on ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(PUMP_PIN, LOW);
  pinMode(PUMP_PIN, OUTPUT);

  WiFi.softAP(AP_SSID, AP_PASSWORD);
  Serial.printf("Join Wi-Fi \"%s\" and open http://%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", PAGE);
  });
  server.on("/api/state", HTTP_GET, [](AsyncWebServerRequest *request) {
    JsonDocument doc;
    doc["level"] = level;
    doc["pump"] = pumpOn;
    doc["reason"] = reason;
    String body;
    serializeJson(doc, body);
    request->send(200, "application/json", body);
  });
  server.on("/api/pump", HTTP_POST, [](AsyncWebServerRequest *request) {
    const String state = request->hasParam("state", true) ? request->getParam("state", true)->value() : "";
    if (state == "off") {
      pumpRequest = 0;
      request->send(200, "text/plain", "Stopping the pump.");
    } else if (state != "on") {
      request->send(400, "text/plain", "Send state=on or state=off.");
    } else if (isnan(level)) {
      request->send(409, "text/plain", "The level sensor is not answering, so the pump stays off.");
    } else if (level >= STOP_PCT) {
      request->send(409, "text/plain", "The tank is already full.");
    } else {
      pumpRequest = 1;
      request->send(200, "text/plain", "Starting the pump.");
    }
  });
  server.begin();
}

void loop() {
  updateLevel();
  if (pumpRequest >= 0) {
    const bool on = pumpRequest == 1;
    pumpRequest = -1;
    setPump(on, on ? "Started from the page." : "Stopped from the page.");
  }
  if (pumpOn) {
    if (isnan(level)) setPump(false, "Stopped: the level sensor is not answering.");
    else if (level >= STOP_PCT) setPump(false, "Stopped: the tank is full.");
    else if (millis() - pumpStartedAt >= MAX_RUN_MS) setPump(false, "Stopped: it ran for 10 minutes without filling the tank.");
  }
}
