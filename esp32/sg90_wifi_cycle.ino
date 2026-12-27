/*
  SUN-work — SG90 Servo Cloud Controller
  ESP32 Dev Module | SG90 signal: GPIO 18 (D18)

  Install library: ESP32Servo by Kevin Harrington / John K. Bennett
  Supabase table: public.smart_room_commands
  Device ID must match the website: smart-room-esp32

  Wiring:
    Servo signal (orange/yellow) -> GPIO 18
    Servo V+ (red)               -> regulated 5V supply
    Servo GND (brown/black)      -> supply GND
    ESP32 GND                    -> same supply GND

  IMPORTANT: Do not power the servo from the ESP32 3V3 pin.
  Enter your Wi-Fi details below. The Supabase publishable/anon key
  is the legacy anon JWT; RLS must allow anon SELECT on commands.
*/

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ESP32Servo.h>

const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

const char* SUPABASE_URL = "https://uevkcrmfublmuqukscve.supabase.co";
const char* SUPABASE_KEY = "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiJzdXBhYmFzZSIsInJlZiI6InVldmtjcm1mdWJsbXVxdWtzY3ZlIiwicm9sZSI6ImFub24iLCJpYXQiOjE3OTUyODc2MzIsImV4cCI6MjExMDg2MzYzMn0.IsDoDbNQ_g8acnvZghIlcXD_EeXmYU55Dl8lfPBBsFg";
const char* DEVICE_ID = "smart-room-esp32";

constexpr int SERVO_PIN = 18;
constexpr int SERVO_MIN_US = 500;
constexpr int SERVO_MAX_US = 2400;
constexpr unsigned long POLL_INTERVAL_MS = 1500;

Servo servo;
WiFiClientSecure secureClient;
int currentAngle = 90;
int targetAngle = 90;
int targetSpeed = 50;
unsigned long lastPoll = 0;
unsigned long lastStep = 0;

String jsonValue(const String& body, const char* key) {
  String needle = String("\"") + key + "\":";
  int start = body.indexOf(needle);
  if (start < 0) return "";
  start += needle.length();
  while (start < body.length() && body[start] == ' ') start++;
  int end = start;
  while (end < body.length() && body[end] != ',' && body[end] != '}' && body[end] != ' ') end++;
  return body.substring(start, end);
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  unsigned long started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < 20000) {
    delay(400);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi connected. IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi connection timed out; will retry.");
  }
}

void pollSupabase() {
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  String url = String(SUPABASE_URL) +
    "/rest/v1/smart_room_commands?device_id=eq." + DEVICE_ID +
    "&select=servo_angle,servo_speed";

  if (!http.begin(secureClient, url)) {
    Serial.println("Could not start Supabase HTTPS request.");
    return;
  }

  http.addHeader("apikey", SUPABASE_KEY);
  http.addHeader("Authorization", String("Bearer ") + SUPABASE_KEY);
  http.setTimeout(7000);

  int status = http.GET();
  if (status == 200) {
    String body = http.getString();
    if (body.length() > 2 && body[0] == '[') {
      String angleText = jsonValue(body, "servo_angle");
      String speedText = jsonValue(body, "servo_speed");
      if (angleText.length() && speedText.length()) {
        int newAngle = constrain(angleText.toInt(), 0, 180);
        int newSpeed = constrain(speedText.toInt(), 1, 100);
        if (newAngle != targetAngle || newSpeed != targetSpeed) {
          targetAngle = newAngle;
          targetSpeed = newSpeed;
          Serial.printf("New cloud target: %d degrees at %d%% speed\n", targetAngle, targetSpeed);
        }
      } else {
        Serial.println("Command row found but servo fields are missing.");
      }
    } else {
      Serial.println("No command row yet. Send a servo command from the website.");
    }
  } else {
    Serial.printf("Supabase HTTP error: %d\n", status);
    Serial.println(http.getString());
  }
  http.end();
}

void moveServoSmoothly() {
  if (currentAngle == targetAngle) return;

  // Higher speed percentage means a shorter pause between degree steps.
  unsigned long stepDelay = map(targetSpeed, 1, 100, 80, 5);
  if (millis() - lastStep < stepDelay) return;
  lastStep = millis();

  currentAngle += (targetAngle > currentAngle) ? 1 : -1;
  servo.write(currentAngle);
}

void setup() {
  Serial.begin(115200);
  delay(300);

  servo.setPeriodHertz(50);
  servo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
  servo.write(currentAngle);
  Serial.println("SG90 attached on GPIO 18. Starting Wi-Fi...");

  secureClient.setInsecure(); // TLS encryption is used; certificate validation is skipped.
  connectWiFi();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    static unsigned long lastReconnect = 0;
    if (millis() - lastReconnect > 5000) {
      lastReconnect = millis();
      connectWiFi();
    }
  }

  if (millis() - lastPoll >= POLL_INTERVAL_MS) {
    lastPoll = millis();
    pollSupabase();
  }

  moveServoSmoothly();
  delay(1);
}
