/*
  BASE CONTROL - Smart Room ESP32 firmware
  Board: ESP32 Dev Module
  DHT11 DATA: GPIO 4
  Built-in LED: GPIO 2
  External LED: GPIO 5 through a 220 ohm resistor to GND

  Libraries:
    - DHT sensor library by Adafruit
    - Adafruit Unified Sensor (dependency)

  ESP32 Arduino board package: use a current 3.x release.
  TLS uses the ESP32 built-in Mozilla CA certificate bundle.
*/

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "DHT.h"

const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

const char* SUPABASE_URL =
  "https://uevkcrmfublmuqukscve.supabase.co/functions/v1/smart-room-device";

// This is a device-only token. Paste the token supplied privately in ChatGPT.
// Do not publish your filled-in sketch or commit the real token to GitHub.
const char* DEVICE_TOKEN = "PASTE_DEVICE_TOKEN_HERE";

// Supabase publishable key. This is designed for client use; the device token
// is the actual device authentication credential.
const char* SUPABASE_PUBLISHABLE_KEY =
  "sb_publishable_LGvIFyvugwlXWUJy36NHMg_Dj7o9m6U";

#define DHT_PIN 4
#define DHT_TYPE DHT11
#define BUILTIN_LED_PIN 2
#define EXTERNAL_LED_PIN 5

const unsigned long SENSOR_INTERVAL_MS = 2500;
const unsigned long CLOUD_POLL_INTERVAL_MS = 2000;
const unsigned long READING_UPLOAD_INTERVAL_MS = 10000;
const unsigned long WIFI_RETRY_INTERVAL_MS = 10000;

DHT dht(DHT_PIN, DHT_TYPE);

float roomTemperature = NAN;
float roomHumidity = NAN;

bool builtinLedState = false;
bool externalLedState = false;

unsigned long lastSensorRead = 0;
unsigned long lastCloudPoll = 0;
unsigned long lastReadingUpload = 0;
unsigned long lastWiFiAttempt = 0;

bool parseJsonBool(const String& json, const char* key, bool fallback = false) {
  const String marker = String("\"") + key + "\"";
  int keyPosition = json.indexOf(marker);
  if (keyPosition < 0) return fallback;

  int colonPosition = json.indexOf(':', keyPosition + marker.length());
  if (colonPosition < 0) return fallback;

  int truePosition = json.indexOf("true", colonPosition + 1);
  int falsePosition = json.indexOf("false", colonPosition + 1);

  if (truePosition < 0 && falsePosition < 0) return fallback;
  if (truePosition >= 0 && (falsePosition < 0 || truePosition < falsePosition)) {
    return true;
  }
  return false;
}

void applyLights(bool builtinOn, bool externalOn) {
  builtinLedState = builtinOn;
  externalLedState = externalOn;

  // Both outputs are active-HIGH for the wiring described above.
  digitalWrite(BUILTIN_LED_PIN, builtinLedState ? HIGH : LOW);
  digitalWrite(EXTERNAL_LED_PIN, externalLedState ? HIGH : LOW);
}

void connectWiFi() {
  Serial.print("[WiFi] Connecting to ");
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWiFiAttempt = millis();
}

void readSensor() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) {
    Serial.println("[DHT11] Read failed; keeping last valid reading.");
    return;
  }

  roomTemperature = t;
  roomHumidity = h;

  Serial.print("[DHT11] ");
  Serial.print(roomTemperature, 1);
  Serial.print(" C | ");
  Serial.print(roomHumidity, 1);
  Serial.println(" %");
}

bool sendCloudRequest(bool includeReading) {
  if (WiFi.status() != WL_CONNECTED) return false;

  if (String(DEVICE_TOKEN) == "PASTE_DEVICE_TOKEN_HERE" ||
      strlen(DEVICE_TOKEN) < 32) {
    Serial.println("[CONFIG] Paste the device token into DEVICE_TOKEN.");
    return false;
  }

  WiFiClientSecure tlsClient;
  tlsClient.setHandshakeTimeout(15);
  tlsClient.useBuiltinCACertBundle();

  HTTPClient http;
  http.setTimeout(8000);

  if (!http.begin(tlsClient, SUPABASE_URL)) {
    Serial.println("[HTTPS] Could not start request.");
    return false;
  }

  http.addHeader("Content-Type", "application/json");
  http.addHeader("apikey", SUPABASE_PUBLISHABLE_KEY);
  http.addHeader("x-device-token", DEVICE_TOKEN);

  String payload = "{}";
  if (includeReading && !isnan(roomTemperature) && !isnan(roomHumidity)) {
    payload = "{\"temperature\":" + String(roomTemperature, 1) +
              ",\"humidity\":" + String(roomHumidity, 1) + "}";
  }

  int httpCode = http.POST(payload);
  String response = http.getString();
  http.end();

  if (httpCode != 200) {
    Serial.print("[CLOUD] HTTP ");
    Serial.println(httpCode);
    Serial.println(response);
    return false;
  }

  bool nextBuiltin = parseJsonBool(response, "led_builtin", builtinLedState);
  bool nextExternal = parseJsonBool(response, "led_external", externalLedState);
  applyLights(nextBuiltin, nextExternal);

  Serial.print("[CLOUD] OK | Built-in LED: ");
  Serial.print(builtinLedState ? "ON" : "OFF");
  Serial.print(" | External LED: ");
  Serial.println(externalLedState ? "ON" : "OFF");

  return true;
}

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(BUILTIN_LED_PIN, OUTPUT);
  pinMode(EXTERNAL_LED_PIN, OUTPUT);
  applyLights(false, false);

  dht.begin();

  Serial.println();
  Serial.println("====================================");
  Serial.println("       BASE CONTROL - ESP32");
  Serial.println("====================================");
  Serial.println("[GPIO] DHT11=4 | Built-in LED=2 | Room LED=5");

  connectWiFi();
}

void loop() {
  const unsigned long now = millis();

  if (WiFi.status() == WL_CONNECTED) {
    if (lastSensorRead == 0 || now - lastSensorRead >= SENSOR_INTERVAL_MS) {
      lastSensorRead = now;
      readSensor();
    }

    if (lastCloudPoll == 0 || now - lastCloudPoll >= CLOUD_POLL_INTERVAL_MS) {
      lastCloudPoll = now;

      bool uploadReading =
        !isnan(roomTemperature) &&
        !isnan(roomHumidity) &&
        (lastReadingUpload == 0 ||
         now - lastReadingUpload >= READING_UPLOAD_INTERVAL_MS);

      bool success = sendCloudRequest(uploadReading);
      if (success && uploadReading) {
        lastReadingUpload = now;
      }
    }
  } else {
    if (now - lastWiFiAttempt >= WIFI_RETRY_INTERVAL_MS) {
      Serial.println("[WiFi] Disconnected. Retrying...");
      connectWiFi();
    }
  }

  delay(10);
}
