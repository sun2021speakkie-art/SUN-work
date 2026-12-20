/*
  SUN-work — SG90 Servo Wi-Fi Test
  Board: ESP32 Dev Module
  Servo: SG90 / 9g micro servo
  Signal: GPIO 18 (D18)

  This sketch connects to Wi-Fi, then repeatedly moves the servo:
  0 degrees -> wait 1 second -> 180 degrees -> wait 1 second.

  IMPORTANT:
  - Keep your Wi-Fi password private. Fill it in locally; do not commit it.
  - Power the servo from a suitable regulated 5V supply.
  - Connect servo GND and ESP32 GND together.
  - Do not power the servo from the ESP32 3.3V pin.
*/

#include <WiFi.h>
#include <ESP32Servo.h>

const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

constexpr int SERVO_PIN = 18;
constexpr int SERVO_MIN_US = 500;
constexpr int SERVO_MAX_US = 2400;

Servo servo;

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Wi-Fi connected.");
  Serial.print("ESP32 IP address: ");
  Serial.println(WiFi.localIP());
}

void setup() {
  Serial.begin(115200);
  delay(300);

  connectWiFi();

  servo.setPeriodHertz(50);
  servo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);

  Serial.println("SG90 servo ready.");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi disconnected. Reconnecting...");
    WiFi.disconnect();
    connectWiFi();
  }

  Serial.println("Servo -> 0 degrees");
  servo.write(0);
  delay(1000);

  Serial.println("Servo -> 180 degrees");
  servo.write(180);
  delay(1000);
}
