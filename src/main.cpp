#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "DHT.h"

// --- Configuration du capteur DHT11 ---
#define DHTPIN 23          // Broche du capteur DHT
#define DHTTYPE DHT11      // Type de capteur
DHT dht(DHTPIN, DHTTYPE);  // Initialisation du capteur

// --- Configuration des relais pour ventilateurs ---
#define RELAY1 25          // Relais ventilateur 1
#define RELAY2 26          // Relais ventilateur 2
#define RELAY3 32          // Relais ventilateur 3

// --- Configuration Wi-Fi ---
const char* ssid = "UNIFI_IDO2";        // Nom du réseau Wi-Fi
const char* password = "99Bidules!";    // Mot de passe Wi-Fi

// --- Configuration de l'API ---
String serverURL = "http://192.168.20.238:8000/api/filters/1/data/"; // URL du serveur Django

bool autoMode = true;  // Mode par défaut : automatique

// --- Fonction pour contrôler les ventilateurs ---
void controlFans(float temp, bool manual, bool f1, bool f2, bool f3) {
  if (manual) {  // Mode manuel
    digitalWrite(RELAY1, f1 ? LOW : HIGH);  // Contrôle ventilateur 1
    digitalWrite(RELAY2, f2 ? LOW : HIGH);  // Contrôle ventilateur 2
    digitalWrite(RELAY3, f3 ? LOW : HIGH);  // Contrôle ventilateur 3
  } else {  // Mode automatique
    if (temp < 25) {  // Température < 25°C : tous ventilateurs éteints
      digitalWrite(RELAY1, HIGH);
      digitalWrite(RELAY2, HIGH);
      digitalWrite(RELAY3, HIGH);
    } else if (temp < 30) {  // Température < 30°C : ventilateur 1 allumé
      digitalWrite(RELAY1, LOW);
      digitalWrite(RELAY2, HIGH);
      digitalWrite(RELAY3, HIGH);
    } else if (temp < 35) {  // Température < 35°C : ventilateurs 1 et 2 allumés
      digitalWrite(RELAY1, LOW);
      digitalWrite(RELAY2, LOW);
      digitalWrite(RELAY3, HIGH);
    } else {  // Température >= 35°C : tous ventilateurs allumés
      digitalWrite(RELAY1, LOW);
      digitalWrite(RELAY2, LOW);
      digitalWrite(RELAY3, LOW);
    }
  }
}

// --- Configuration initiale ---
void setup() {
  Serial.begin(115200);  // Initialisation du moniteur série
  dht.begin();           // Démarrage du capteur DHT

  // Configuration des broches des relais
  pinMode(RELAY1, OUTPUT);
  pinMode(RELAY2, OUTPUT);
  pinMode(RELAY3, OUTPUT);

  // Éteindre tous les ventilateurs au démarrage
  digitalWrite(RELAY1, HIGH);
  digitalWrite(RELAY2, HIGH);
  digitalWrite(RELAY3, HIGH);

  // Connexion au Wi-Fi
  WiFi.begin(ssid, password);
  Serial.print("Connexion Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");  // Indicateur de progression
  }
  Serial.println("\n✅ Connecté !");
}

// --- Boucle principale ---
void loop() {
  // Lecture des données du capteur
  float h = dht.readHumidity();      // Humidité
  float t = dht.readTemperature();   // Température

  // Vérification des erreurs de lecture
  if (isnan(h) || isnan(t)) {
    Serial.println("Erreur capteur !");
    delay(2000);
    return;
  }

  // Vérification de la connexion Wi-Fi
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;  // Initialisation du client HTTP
    http.begin(serverURL);  // Connexion à l'URL du serveur
    http.addHeader("Content-Type", "application/json");  // En-tête JSON

    // Création des données JSON à envoyer
    String jsonData = "{\"temperature\": " + String(t) +
                      ", \"humidity\": " + String(h) +
                      ", \"air_quality\": 50, \"fan_speed\": 0}";

    // Envoi de la requête POST
    int httpResponseCode = http.POST(jsonData);

    // Traitement de la réponse du serveur
    if (httpResponseCode > 0) {
      String response = http.getString();  // Récupération de la réponse
      Serial.println("Réponse serveur : " + response);

      // Analyse de la réponse JSON
      StaticJsonDocument<300> doc;
      DeserializationError error = deserializeJson(doc, response);

      if (!error) {  // Si JSON valide
        bool manual = doc["control"]["manual_mode"];  // Mode manuel/auto
        bool f1 = doc["control"]["fan1"];            // État ventilateur 1
        bool f2 = doc["control"]["fan2"];            // État ventilateur 2
        bool f3 = doc["control"]["fan3"];            // État ventilateur 3

        autoMode = !manual;  // Mise à jour du mode
        controlFans(t, manual, f1, f2, f3);  // Contrôle des ventilateurs

        // Affichage de l'état
        Serial.printf("Mode %s : Fan1=%d Fan2=%d Fan3=%d\n",
                      manual ? "Manuel" : "Auto", f1, f2, f3);
      } else {
        Serial.println("Erreur parsing JSON !");
      }
    } else {
      Serial.println("Erreur HTTP : " + String(httpResponseCode));
    }

    http.end();  // Fermeture de la connexion HTTP
  }

  // Affichage des données dans le moniteur série
  Serial.printf("Temp: %.2f°C, Hum: %.2f%%, Mode: %s\n",
                t, h, autoMode ? "Auto" : "Manuel");

  delay(5000);  // Pause de 5 secondes
  Serial.println("_________________________________________________________");
}