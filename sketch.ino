/*
 * Smart Vest - prototype Wokwi ESP32
 * Potentiometer: simulated pulse (40..180 bpm)
 * DHT22: simulated ambient/body-surface temperature and humidity
 * Buzzer: local safety alert
 * MQTT: sends demo telemetry to a public test broker
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include "DHTesp.h"
#include <math.h>

constexpr int DHT_PIN = 15;
constexpr int POT_PIN = 34;    // ADC1 input on ESP32
constexpr int BUZZER_PIN = 25;

constexpr int HR_MIN_BPM = 40;
constexpr int HR_MAX_BPM = 180;
constexpr int HR_ALARM_BPM = 140;
constexpr float TEMP_MIN_C = 35.0;
constexpr float TEMP_MAX_C = 38.5;

constexpr unsigned long SAMPLE_INTERVAL_MS = 2000; // DHT22: approx. 0.5 Hz
constexpr unsigned long WIFI_RETRY_MS = 10000;
constexpr unsigned long MQTT_RETRY_MS = 5000;

const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
const char* MQTT_HOST = "broker.hivemq.com";
constexpr uint16_t MQTT_PORT = 1883;

DHTesp dhtSensor;
WiFiClient networkClient;
PubSubClient mqttClient(networkClient);

String deviceId;
String mqttClientId;
String mqttTopic;

unsigned long lastSampleMs = 0;
unsigned long lastWifiAttemptMs = 0;
unsigned long lastMqttAttemptMs = 0;

void beginWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6); // Wokwi-GUEST is on channel 6
  lastWifiAttemptMs = millis();
  Serial.println("Connexion au Wi-Fi Wokwi-GUEST...");
}

void ensureWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  const unsigned long now = millis();
  if (now - lastWifiAttemptMs >= WIFI_RETRY_MS) {
    lastWifiAttemptMs = now;
    Serial.println("Wi-Fi indisponible, nouvelle tentative...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);
  }
}

void ensureMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqttClient.connected()) {
    return;
  }

  const unsigned long now = millis();
  if (now - lastMqttAttemptMs < MQTT_RETRY_MS) {
    return;
  }
  lastMqttAttemptMs = now;

  Serial.print("Connexion MQTT a ");
  Serial.print(MQTT_HOST);
  Serial.print(":");
  Serial.println(MQTT_PORT);

  if (mqttClient.connect(mqttClientId.c_str())) {
    Serial.print("MQTT connecte. Topic: ");
    Serial.println(mqttTopic);
  } else {
    Serial.print("Echec MQTT, code=");
    Serial.println(mqttClient.state());
  }
}

String makeAlertReason(int heartRateBpm, float temperatureC) {
  String reason;

  if (heartRateBpm > HR_ALARM_BPM) {
    reason = "HEART_RATE_HIGH";
  }
  if (temperatureC < TEMP_MIN_C) {
    if (reason.length() > 0) reason += ";";
    reason += "TEMP_LOW";
  } else if (temperatureC > TEMP_MAX_C) {
    if (reason.length() > 0) reason += ";";
    reason += "TEMP_HIGH";
  }

  return reason.length() == 0 ? "OK" : reason;
}

void sampleAndPublish() {
  const int rawPot = analogRead(POT_PIN);
  const int heartRateBpm = constrain(
    map(rawPot, 0, 4095, HR_MIN_BPM, HR_MAX_BPM),
    HR_MIN_BPM,
    HR_MAX_BPM
  );

  const TempAndHumidity reading = dhtSensor.getTempAndHumidity();
  if (isnan(reading.temperature) || isnan(reading.humidity)) {
    Serial.println("Erreur de lecture DHT22; mesure ignoree.");
    return;
  }

  const float temperatureC = reading.temperature;
  const float humidityPct = reading.humidity;
  const String alertReason = makeAlertReason(heartRateBpm, temperatureC);
  const bool alarmActive = alertReason != "OK";

  if (alarmActive) {
    tone(BUZZER_PIN, 1200);
  } else {
    noTone(BUZZER_PIN);
  }

  Serial.printf(
    "Pouls=%d bpm | Temperature=%.2f C | Humidite=%.1f %% | Alerte=%s | MQTT=%s\n",
    heartRateBpm,
    temperatureC,
    humidityPct,
    alertReason.c_str(),
    mqttClient.connected() ? "connecte" : "deconnecte"
  );

  if (!mqttClient.connected()) {
    return;
  }

  char payload[220];
  snprintf(
    payload,
    sizeof(payload),
    "{\"device\":\"%s\",\"heart_rate_bpm\":%d,\"temperature_c\":%.2f,"
    "\"humidity_pct\":%.1f,\"alarm\":%s,\"reason\":\"%s\",\"uptime_s\":%lu}",
    deviceId.c_str(),
    heartRateBpm,
    temperatureC,
    humidityPct,
    alarmActive ? "true" : "false",
    alertReason.c_str(),
    static_cast<unsigned long>(millis() / 1000UL)
  );

  if (mqttClient.publish(mqttTopic.c_str(), payload)) {
    Serial.print("Publie MQTT: ");
    Serial.println(payload);
  } else {
    Serial.println("Publication MQTT echouee.");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(POT_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  analogReadResolution(12);

  dhtSensor.setup(DHT_PIN, DHTesp::DHT22);

  char suffix[7];
  snprintf(suffix, sizeof(suffix), "%06lX",
           static_cast<unsigned long>(esp_random() & 0xFFFFFF));
  deviceId = String("sv-") + suffix;
  mqttClientId = String("smartvest-") + deviceId;
  mqttTopic = String("wearable/smartvest/") + deviceId + "/telemetry";

  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setKeepAlive(30);
  mqttClient.setBufferSize(256);

  Serial.println();
  Serial.println("=== SMART VEST / DEMARRAGE ===");
  Serial.print("Identifiant de cette session: ");
  Serial.println(deviceId);
  beginWiFi();
}

void loop() {
  ensureWiFi();
  ensureMqtt();

  if (mqttClient.connected()) {
    mqttClient.loop();
  }

  const unsigned long now = millis();
  if (now - lastSampleMs >= SAMPLE_INTERVAL_MS) {
    lastSampleMs = now;
    sampleAndPublish();
  }

  delay(10);
}