#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "DHT.h"

// === Capteur DHT11 ===
#define DHTPIN 23
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// === Broches pour les ventilateurs (PWM) ===
#define FAN1 25
#define FAN2 26
#define FAN3 32
#define FAN4 33

// === Config PWM ===
#define PWM_FREQ 25000
#define PWM_RES 8
#define CH_FAN1 0
#define CH_FAN2 1
#define CH_FAN3 2
#define CH_FAN4 3

// === WiFi ===
const char* ssid = "UNIFI_IDO2";
const char* password = "99Bidules!";

// === Serveur Django ===
String serverURL = "http://192.168.20.238:8000/api/filters/1/data/";

// --- Setup ---
void setup() {
  Serial.begin(115200);
  dht.begin();

  // Configuration des canaux PWM
  ledcSetup(CH_FAN1, PWM_FREQ, PWM_RES);
  ledcSetup(CH_FAN2, PWM_FREQ, PWM_RES);
  ledcSetup(CH_FAN3, PWM_FREQ, PWM_RES);
  ledcSetup(CH_FAN4, PWM_FREQ, PWM_RES);

  ledcAttachPin(FAN1, CH_FAN1);
  ledcAttachPin(FAN2, CH_FAN2);
  ledcAttachPin(FAN3, CH_FAN3);
  ledcAttachPin(FAN4, CH_FAN4);

  // Connexion Wi-Fi
  WiFi.begin(ssid, password);
  Serial.print("Connexion Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connecté !");
}

// --- Boucle principale ---
void loop() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("Erreur capteur !");
    delay(2000);
    return;
  }

  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverURL);
    http.addHeader("Content-Type", "application/json");

    // Données envoyées à Django
    String jsonData = "{\"temperature\": " + String(t) +
                      ", \"humidity\": " + String(h) +
                      ", \"air_quality\": 50}";

    int httpResponseCode = http.POST(jsonData);

    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.println("Réponse serveur : " + response);

      // Lecture du JSON
      StaticJsonDocument<300> doc;
      DeserializationError error = deserializeJson(doc, response);
      if (!error) {
        int fan1 = doc["fan1"] | 0;
        int fan2 = doc["fan2"] | 0;
        int fan3 = doc["fan3"] | 0;
        int fan4 = doc["fan4"] | 0;

        // Appliquer les vitesses PWM (0–100% → 0–255)
        ledcWrite(CH_FAN1, map(fan1, 0, 100, 0, 255));
        ledcWrite(CH_FAN2, map(fan2, 0, 100, 0, 255));
        ledcWrite(CH_FAN3, map(fan3, 0, 100, 0, 255));
        ledcWrite(CH_FAN4, map(fan4, 0, 100, 0, 255));

        Serial.printf("Fan PWM: %d %d %d %d\n", fan1, fan2, fan3, fan4);
      } else {
        Serial.println("Erreur parsing JSON !");
      }
    } else {
      Serial.println("Erreur HTTP : " + String(httpResponseCode));
    }

    http.end();
  }

  Serial.printf("Temp: %.2f°C, Hum: %.2f%%\n", t, h);
  delay(5000);
  Serial.println("_________________________________________________________");
}
