#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <time.h>

const char* WIFI_SSID = "FASTWEB-UH2S35";
const char* WIFI_PASS = "QuestaCasaNon3UnAlbergo!";
const char* MQTT_HOST = "TUO_BROKER_HOST";
const int   MQTT_PORT = 1883; // Usa 8883 con WiFiClientSecure per TLS

const int RELAY_PIN = 26;
const bool RELAY_ACTIVE_LOW = true;

WiFiClient espClient;
PubSubClient mqtt(espClient);

unsigned long autoOffAtMillis = 0;
bool timerActive = false;

void setLamp(bool on) {
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(RELAY_PIN, on ? LOW : HIGH);
  } else {
    digitalWrite(RELAY_PIN, on ? HIGH : LOW);
  }
  mqtt.publish("casa/lampada/state", on ? "{\"state\":\"ON\"}" : "{\"state\":\"OFF\"}", true);
}

void callback(char* topic, byte* payload, unsigned int length) {
  JsonDocument doc;
  if (deserializeJson(doc, payload, length)) return;

  if (doc["state"].is<const char*>()) {
    bool wantOn = (strcmp(doc["state"], "ON") == 0);
    setLamp(wantOn);
    timerActive = false;

    if (wantOn && doc["autoOffSec"].is<unsigned long>()) {
      unsigned long sec = doc["autoOffSec"];
      if (sec > 0) {
        autoOffAtMillis = millis() + (sec * 1000UL);
        timerActive = true;
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  setLamp(false);

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) delay(500);

  configTime(3600, 3600, "pool.ntp.org"); // Fuso orario CET/CEST da raffinare con TZ
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(callback);
}

void loop() {
  if (!mqtt.connected()) {
    if (mqtt.connect("esp32-lampada-01")) {
      mqtt.subscribe("casa/lampada/cmd");
      setLamp(false);
    } else {
      delay(2000);
    }
  }
  mqtt.loop();

  if (timerActive && (long)(millis() - autoOffAtMillis) >= 0) {
    timerActive = false;
    setLamp(false);
  }
}
