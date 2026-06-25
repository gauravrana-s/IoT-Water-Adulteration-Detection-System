/*
  IoT Water Adulteration Detection System
  ESP32 + Blynk IoT + Google Sheets Webhook
  Recreated project template

  Replace:
  - WiFi credentials
  - Blynk Template ID / Auth Token
  - Google Apps Script Webhook URL
*/

#define BLYNK_TEMPLATE_ID "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Water Monitoring"
#define BLYNK_AUTH_TOKEN "YOUR_AUTH_TOKEN"

#include <WiFi.h>
#include <WiFiClient.h>
#include <HTTPClient.h>
#include <BlynkSimpleEsp32.h>

char ssid[] = "YOUR_WIFI";
char pass[] = "YOUR_PASSWORD";

const char* webhook =
"https://script.google.com/macros/s/YOUR_SCRIPT_ID/exec";

#define TDS_PIN 34
#define TURBIDITY_PIN 35

BlynkTimer timer;

float tds = 0;
float turbidity = 0;

const float TDS_LIMIT = 600.0;
const float TURBIDITY_LIMIT = 60.0;

bool alertSent = false;

void sendToBlynk();
void sendToGoogleSheets();
void checkWater();

void setup() {
  Serial.begin(115200);

  pinMode(TDS_PIN, INPUT);
  pinMode(TURBIDITY_PIN, INPUT);

  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  timer.setInterval(5000L, []() {

    int rawTDS = analogRead(TDS_PIN);
    int rawTurb = analogRead(TURBIDITY_PIN);

    float vTDS = rawTDS * 3.3 / 4095.0;
    tds = vTDS * 500.0;

    turbidity = map(rawTurb, 0, 4095, 100, 0);

    Serial.println("---------------------");
    Serial.print("TDS: ");
    Serial.print(tds);
    Serial.println(" ppm");

    Serial.print("Turbidity: ");
    Serial.print(turbidity);
    Serial.println(" %");

    sendToBlynk();
    sendToGoogleSheets();
    checkWater();

  });
}

void loop() {
  Blynk.run();
  timer.run();
}

void sendToBlynk() {
  Blynk.virtualWrite(V0, tds);
  Blynk.virtualWrite(V1, turbidity);

  if (tds <= TDS_LIMIT && turbidity <= TURBIDITY_LIMIT)
    Blynk.virtualWrite(V2, "Safe");
  else
    Blynk.virtualWrite(V2, "Unsafe");
}

void sendToGoogleSheets() {

  if (WiFi.status() != WL_CONNECTED)
    return;

  HTTPClient http;

  String url = String(webhook)
               + "?tds=" + String(tds,1)
               + "&turbidity=" + String(turbidity,1);

  http.begin(url);

  int code = http.GET();

  Serial.print("Webhook Response: ");
  Serial.println(code);

  http.end();
}

void checkWater() {

  bool unsafe =
    (tds > TDS_LIMIT) ||
    (turbidity > TURBIDITY_LIMIT);

  if (unsafe && !alertSent) {

    // Create an Event named "water_alert"
    // inside Blynk Console.
    Blynk.logEvent(
      "water_alert",
      "Unsafe Water Detected!\n"
      "TDS: " + String(tds,1) +
      " ppm\nTurbidity: " +
      String(turbidity,1) + "%");

    alertSent = true;
  }

  if (!unsafe)
    alertSent = false;
}
