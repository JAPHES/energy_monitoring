#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>

// ====== WiFi ======
const char* WIFI_SSID = "Risk Takers";
const char* WIFI_PASS = "japhes123@#";

// ====== Django server ======
// IMPORTANT: Use your PC IP on the same network as NodeMCU.
//const char* API_URL = "http://192.168.137.1:8000/api/energy/";
const char* API_URL = "http://192.168.137.1:8000/api/energy/";

// ====== Sensor config ======
const int SENSOR_PIN = A0;

// ADC characteristics for ESP8266 NodeMCU
const float ADC_MAX = 1023.0;
const float ADC_REF_V = 3.3;   // NodeMCU A0 usually maps to 0-3.3V board-level

// Voltage divider ratio
// Example: R1=100k, R2=10k => dividerRatio = 11.0
float dividerRatio = 5.0;

// Send interval
const unsigned long SEND_INTERVAL_MS = 5000;
unsigned long lastSendMs = 0;

// Energy tracking (Wh)
float energyWh = 0.0;
unsigned long lastEnergyUpdateMs = 0;

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected");
  Serial.print("NodeMCU IP: ");
  Serial.println(WiFi.localIP());
}
float readVoltage() {
  int adcRaw = analogRead(SENSOR_PIN);
  float sensedVoltage = (adcRaw / ADC_MAX) * ADC_REF_V; // voltage at A0
  float realVoltage = sensedVoltage * dividerRatio;     // scaled to actual voltage
  return realVoltage;
}

void sendToDjango(float voltage, float current, float power, float energy) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected, reconnecting...");
    connectWiFi();
    return;
  }

  WiFiClient client;
  HTTPClient http;
  http.setTimeout(10000);
  if (!http.begin(client, API_URL)) {
    Serial.println("http.begin() failed");
    return;
  }

  http.addHeader("Content-Type", "application/json");

  String payload = "{";
  payload += "\"voltage\":" + String(voltage, 2) + ",";
  payload += "\"current\":" + String(current, 2) + ",";
  payload += "\"power\":" + String(power, 2) + ",";
  payload += "\"energy\":" + String(energy, 4);
  payload += "}";
  int code = http.POST(payload);

  Serial.print("HTTP code: ");
  Serial.println(code);
  Serial.print("HTTP error: ");
  Serial.println(HTTPClient::errorToString(code));
  Serial.println("Payload: " + payload);

  String response = http.getString();
  Serial.println("Response: " + response);

  http.end();
}

void setup() {
  Serial.begin(115200);
  delay(200);

  connectWiFi();
  lastEnergyUpdateMs = millis();
}
void loop() {
  unsigned long now = millis();

  // Only voltage sensor connected for now:
  // Keep current=0, power=0 until current sensor is added.
  float voltage = readVoltage();
  float current = 0.0;
  float power = voltage * current;  // currently 0

  // Energy accumulation: Wh = W * hours
  float dtHours = (now - lastEnergyUpdateMs) / 3600000.0;
  energyWh += power * dtHours;
  lastEnergyUpdateMs = now;

  if (now - lastSendMs >= SEND_INTERVAL_MS) {
    lastSendMs = now;
    sendToDjango(voltage, current, power, energyWh);
  }
delay(100);
}
