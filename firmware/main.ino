/*
 * Smart Waste Management & Bin Level Detection System
 * Step 7: Automation & Alerts — Hysteresis (80%/70%), 30-Min Cooldown & Status LEDs/Buzzer
 *
 * Board: ESP32 Dev Module (3.3V Logic)
 *
 * Required Arduino Libraries:
 *   - WiFi.h         (built-in with ESP32 board package)
 *   - HTTPClient.h   (built-in with ESP32 board package — ThingSpeak HTTP POST)
 *   - PubSubClient.h (by Nick O'Leary — HiveMQ MQTT)
 *   - DHT.h          (DHT sensor library by Adafruit + Adafruit Unified Sensor)
 *
 * Pin Mapping:
 *   - HC-SR04 Ultrasonic Sensor (Main):
 *       VCC  -> 5V (VIN), GND -> GND, TRIG -> GPIO 5
 *       ECHO -> GPIO 18  *** SAFETY: MUST USE 1kΩ + 2kΩ VOLTAGE DIVIDER (5V -> 3.3V) ***
 *   - MQ-135 Gas / Odor Sensor (Optional):  AO   -> GPIO 34 (ADC1, Wi-Fi safe)
 *   - DHT11 Temp & Humidity (Optional):     DATA -> GPIO 4
 *   - Local Indicators & Alerts:
 *       Buzzer / Red Alert LED (Full > 80%)  -> GPIO 26 (Blinks + Buzzer ON during Full alert)
 *       Yellow LED (Half-Full 50% - 80%)     -> GPIO 27
 *       Green LED  (Empty < 50%)             -> GPIO 25
 */

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include <DHT.h>

// -------------------- Feature Toggles --------------------
#define ENABLE_MQTT        true   // Real-time telemetry & alerts via HiveMQ MQTT
#define ENABLE_THINGSPEAK  true   // Historical storage & analytics via ThingSpeak HTTP POST

// Deep Sleep Mode (Step 8):
//   IMPORTANT: Deep Sleep will break live 5-second dashboard updates, so keep OFF (false) during demo!
//   Set to true for real outdoor Solar + 18650 Battery deployment (wakes every 15 minutes).
#define ENABLE_DEEP_SLEEP  false
const uint64_t DEEP_SLEEP_DURATION_US = 15ULL * 60ULL * 1000000ULL;  // 15 minutes in microseconds

// -------------------- Wi-Fi Credentials --------------------
const char* ssid     = "Your_SSID";
const char* password = "Your_Password";

// -------------------- Multi-Bin Identity & Location (Step 9) --------------------
// Change BIN_ID & GPS coordinates for each deployed bin (node1, node2, node3, ...)
// Automatically publishes to: smartbin/{BIN_ID}/data & smartbin/{BIN_ID}/alert
#define BIN_ID    "node1"
const float BIN_LAT = 12.9716;   // Bin GPS Latitude  (Campus / City Plaza example)
const float BIN_LON = 77.5946;   // Bin GPS Longitude

// -------------------- MQTT Broker Configuration (Live) --------------------
const char* mqtt_server   = "broker.hivemq.com";
const int   mqtt_port     = 1883;
const char* mqtt_clientId = "Bin_" BIN_ID;

const char* TOPIC_DATA    = "smartbin/" BIN_ID "/data";
const char* TOPIC_ALERT   = "smartbin/" BIN_ID "/alert";

// -------------------- ThingSpeak Configuration (History & Analytics) --------------------
const char* thingspeak_url     = "http://api.thingspeak.com/update";
const char* thingspeak_api_key = "YOUR_API_KEY";  // Replace with your ThingSpeak Write API Key

// -------------------- Exact ESP32 Pin Configuration --------------------
const int TRIG_PIN        = 5;   // HC-SR04 Trigger pin
const int ECHO_PIN        = 18;  // HC-SR04 Echo pin (via 1kΩ / 2kΩ voltage divider: 5V -> 3.3V)
const int MQ135_PIN       = 34;  // MQ-135 Analog Out (AO) -> GPIO 34
const int BATTERY_ADC_PIN = 35;  // 18650 Battery Voltage via 100kΩ/100kΩ divider -> GPIO 35
const int DHT_PIN         = 4;   // DHT11 Data pin -> GPIO 4
const int ALERT_RELAY_PIN = 26;  // Relay / Buzzer / Red Alert LED -> GPIO 26
const int LED_YELLOW_PIN  = 27;  // Yellow Status LED (Half-Full: 50% - 80%) -> GPIO 27
const int LED_GREEN_PIN   = 25;  // Green Status LED  (Empty: < 50%)       -> GPIO 25

// -------------------- Calibration, Hysteresis & Cooldown Constants --------------------
#define ULTRASONIC_SAMPLES 5              // Median filter window size (rejects reflection/moisture spikes)
const float BIN_DEPTH_CM        = 30.0;   // Full empty depth of the bin (cm)
const float ALERT_ON_THRESHOLD  = 80.0;   // Turn Full alert ON when level > 80%
const float ALERT_OFF_THRESHOLD = 70.0;   // Hysteresis: Turn Full alert OFF only when level < 70%
const float HALF_THRESHOLD      = 50.0;   // 50% - 80% -> HALF (Yellow LED); < 50% -> EMPTY (Green LED)

// Cooldown: Send MQTT "Bin Full!" only once per Full event, or repeat at most every 30 minutes
const unsigned long ALERT_COOLDOWN_MS   = 30UL * 60UL * 1000UL;  // 30 minutes (1,800,000 ms)
const unsigned long PUBLISH_INTERVAL_MS = 5000;                  // Telemetry interval (5 seconds)

const float SOUND_SPEED_CM_US           = 0.034;
const unsigned long PULSE_TIMEOUT_US    = 30000;

// -------------------- Alert State Variables --------------------
bool isFullAlertActive        = false;  // Hysteresis latch (ON > 80%, OFF < 70%)
bool alertSentForCurrentEvent = false;  // Ensures alert is not spammed every 5 seconds
unsigned long lastAlertTimeMs = 0;      // Timestamp of last published MQTT alert

// -------------------- Objects --------------------
#define DHT_TYPE DHT11
DHT dht(DHT_PIN, DHT_TYPE);

WiFiClient espClient;
PubSubClient client(espClient);

/**
 * Connects ESP32 to the configured Wi-Fi network.
 */
void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(ssid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWi-Fi connected! IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("\n[WARN] Wi-Fi timeout — will retry.");
  }
}

/**
 * Reconnects to the HiveMQ MQTT broker using client ID "BinNode1".
 */
void reconnectMQTT() {
  while (!client.connected()) {
    if (WiFi.status() != WL_CONNECTED) connectWiFi();

    Serial.print("Connecting to MQTT broker as ");
    Serial.print(mqtt_clientId);
    Serial.print("...");

    if (client.connect(mqtt_clientId)) {
      Serial.println(" connected!");
    } else {
      Serial.printf(" failed (rc=%d), retrying in 5s\n", client.state());
      delay(5000);
    }
  }
}

/**
 * Sends historical telemetry to ThingSpeak via HTTP POST.
 */
void sendToThingSpeak(float level, float temp, float hum, int gas) {
  #if ENABLE_THINGSPEAK
    if (WiFi.status() != WL_CONNECTED) return;

    HTTPClient http;
    String postBody = String("api_key=") + thingspeak_api_key +
                      "&field1=" + String(level, 1) +
                      "&field2=" + String(temp, 1) +
                      "&field3=" + String(hum, 1) +
                      "&field4=" + String(gas);

    http.begin(thingspeak_url);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    int httpCode = http.POST(postBody);
    if (httpCode > 0) {
      Serial.printf("[ThingSpeak] HTTP %d | Entry ID: %s\n", httpCode, http.getString().c_str());
    } else {
      Serial.printf("[ThingSpeak] HTTP POST failed: %s\n", http.errorToString(httpCode).c_str());
    }
    http.end();
  #endif
}

/**
 * Reads a single HC-SR04 distance measurement in centimeters.
 * NOTE: ECHO_PIN (GPIO 18) must use a 1kΩ / 2kΩ voltage divider (5V -> 3.3V).
 */
float readSingleDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, PULSE_TIMEOUT_US);
  return (duration == 0) ? -1.0 : (duration * SOUND_SPEED_CM_US) / 2.0;
}

/**
 * Median Filter (Step 10):
 * Takes ULTRASONIC_SAMPLES (5) readings, sorts them ascending, and returns the middle value.
 * Eliminates false triggers caused by bin-wall reflections, moisture, or uneven waste surfaces.
 */
float readMedianDistanceCm() {
  float samples[ULTRASONIC_SAMPLES];
  int validCount = 0;

  for (int i = 0; i < ULTRASONIC_SAMPLES; i++) {
    float d = readSingleDistanceCm();
    if (d > 0.0) {
      samples[validCount++] = d;
    }
    delay(60);  // Wait >= 60 ms between bursts to prevent overlapping echoes
  }

  if (validCount == 0) {
    return -1.0;
  }

  // Insertion sort (ascending) on valid samples
  for (int i = 1; i < validCount; i++) {
    float key = samples[i];
    int j = i - 1;
    while (j >= 0 && samples[j] > key) {
      samples[j + 1] = samples[j];
      j--;
    }
    samples[j + 1] = key;
  }

  // Return middle value (median)
  return samples[validCount / 2];
}

/**
 * Blinks the Red Alert LED / Buzzer on GPIO 26 for local "Bin Full" indication
 * while maintaining MQTT keep-alive during the 5-second interval.
 */
void waitWithAlertBlink(unsigned long totalWaitMs, bool blinkAlert) {
  unsigned long startMs = millis();
  bool ledState = true;

  while (millis() - startMs < totalWaitMs) {
    #if ENABLE_MQTT
      if (client.connected()) client.loop();
    #endif

    if (blinkAlert) {
      digitalWrite(ALERT_RELAY_PIN, ledState ? HIGH : LOW);
      ledState = !ledState;
      delay(400);  // Blink pattern (400 ms ON / 400 ms OFF)
    } else {
      digitalWrite(ALERT_RELAY_PIN, LOW);
      delay(200);
    }
  }
}

/**
 * Reads 18650 Li-ion battery percentage via GPIO 35 (100kΩ / 100kΩ voltage divider).
 * Maps 3.0V (0%) to 4.2V (100%). Falls back to 100% if running on USB without divider.
 */
float readBatteryPercent() {
  int raw = analogRead(BATTERY_ADC_PIN);
  float vPin = (raw / 4095.0f) * 3.3f;
  float vBat = vPin * 2.0f;  // 100kΩ / 100kΩ voltage divider factor
  if (vBat < 2.0f) {
    return 100.0f;  // Floating / USB-powered demo without battery divider connected
  }
  return constrain(((vBat - 3.0f) / (4.2f - 3.0f)) * 100.0f, 0.0f, 100.0f);
}

/**
 * Evaluates Hysteresis + Cooldown alert rules and updates local LEDs/Buzzer.
 * Returns the status string: "FULL", "HALF", or "EMPTY".
 */
const char* evaluateAlertRules(float level) {
  unsigned long nowMs = millis();

  // 1. Hysteresis Latch: Turn ON > 80%, Turn OFF only when < 70%
  if (!isFullAlertActive && level > ALERT_ON_THRESHOLD) {
    isFullAlertActive = true;
    Serial.println("[RULE] Hysteresis triggered -> Bin entered FULL state (> 80%).");
  } else if (isFullAlertActive && level < ALERT_OFF_THRESHOLD) {
    isFullAlertActive = false;
    alertSentForCurrentEvent = false;  // Reset cooldown state once bin is emptied
    Serial.println("[RULE] Hysteresis cleared -> Bin dropped below 70%. Alert reset.");
  }

  // 2. Apply Status LEDs, Buzzer & Cooldown MQTT Alert
  if (isFullAlertActive) {
    digitalWrite(LED_GREEN_PIN, LOW);
    digitalWrite(LED_YELLOW_PIN, LOW);

    // Cooldown Check: Publish once per Full event, or at most once every 30 minutes
    bool cooldownElapsed = (nowMs - lastAlertTimeMs >= ALERT_COOLDOWN_MS);
    if (!alertSentForCurrentEvent || cooldownElapsed) {
      #if ENABLE_MQTT
        client.publish(TOPIC_ALERT, "Bin Full!");
      #endif
      alertSentForCurrentEvent = true;
      lastAlertTimeMs = nowMs;
      Serial.printf("[ALERT SENT] %s -> \"Bin Full!\" (Next repeat after 30 min cooldown)\n", TOPIC_ALERT);
    } else {
      unsigned long remainingMin = (ALERT_COOLDOWN_MS - (nowMs - lastAlertTimeMs)) / 60000UL;
      Serial.printf("[COOLDOWN] Bin still FULL — MQTT alert muted (~%lu min remaining)\n", remainingMin);
    }
    return "FULL";
  }

  if (level >= HALF_THRESHOLD) {
    // 50% - 80%: HALF-FULL -> Yellow LED ON, No Alert
    digitalWrite(LED_GREEN_PIN, LOW);
    digitalWrite(LED_YELLOW_PIN, HIGH);
    digitalWrite(ALERT_RELAY_PIN, LOW);
    return "HALF";
  }

  // < 50%: EMPTY -> Green LED ON, Buzzer OFF, No Alert
  digitalWrite(LED_GREEN_PIN, HIGH);
  digitalWrite(LED_YELLOW_PIN, LOW);
  digitalWrite(ALERT_RELAY_PIN, LOW);
  return "EMPTY";
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(MQ135_PIN, INPUT);
  pinMode(BATTERY_ADC_PIN, INPUT);
  pinMode(ALERT_RELAY_PIN, OUTPUT);
  pinMode(LED_YELLOW_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);

  digitalWrite(TRIG_PIN, LOW);
  digitalWrite(ALERT_RELAY_PIN, LOW);
  digitalWrite(LED_YELLOW_PIN, LOW);
  digitalWrite(LED_GREEN_PIN, HIGH);
  analogReadResolution(12);

  dht.begin();
  connectWiFi();

  #if ENABLE_MQTT
    client.setServer(mqtt_server, mqtt_port);
  #endif

  Serial.println("====================================================================");
  Serial.println("  Smart Waste Management — Step 8 Power & Automation (BinNode1)");
  Serial.printf("  Power Mode: %s\n", ENABLE_DEEP_SLEEP ? "DEPLOYMENT (Deep Sleep 15 min)" : "DEMO (Live 5 sec)");
  Serial.println("  Rules: Full > 80% | Hysteresis Reset < 70% | Cooldown = 30 min");
  Serial.println("====================================================================");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();

  #if ENABLE_MQTT
    if (!client.connected()) reconnectMQTT();
    client.loop();
  #endif

  // 1. Measure bin distance using 5-sample Median Filter (Step 10)
  float distance = readMedianDistanceCm();
  if (distance < 0.0) {
    Serial.println("[WARN] HC-SR04 timeout — check wiring and voltage divider.");
    waitWithAlertBlink(PUBLISH_INTERVAL_MS, false);
    return;
  }

  // 2. Calculate fill level % (30 cm depth, clamped 0 - 100%)
  float level = constrain(100.0 - ((distance / BIN_DEPTH_CM) * 100.0), 0.0f, 100.0f);

  // 3. Read DHT11, MQ-135 & Battery % (GPIO 35)
  float temp = dht.readTemperature();
  float hum  = dht.readHumidity();
  if (isnan(temp)) temp = 0.0;
  if (isnan(hum))  hum  = 0.0;
  int gas = analogRead(MQ135_PIN);
  float battery = readBatteryPercent();

  // 4. Evaluate Hysteresis, Cooldown, Status LEDs & MQTT Alert
  const char* status = evaluateAlertRules(level);

  // 5. Publish live JSON telemetry to HiveMQ MQTT (includes binId + GPS for city map)
  #if ENABLE_MQTT
    char payload[256];
    snprintf(payload, sizeof(payload),
             "{\"id\":\"%s\",\"level\":%.1f,\"temp\":%.1f,\"hum\":%.1f,\"gas\":%d,\"distance\":%.1f,\"battery\":%.0f,\"lat\":%.4f,\"lon\":%.4f,\"status\":\"%s\"}",
             BIN_ID, level, temp, hum, gas, distance, battery, BIN_LAT, BIN_LON, status);

    bool ok = client.publish(TOPIC_DATA, payload);
    Serial.printf("[MQTT %s] Bin=%s | Status=%-5s | Batt=%.0f%% | %s\n", ok ? "OK" : "FAIL", BIN_ID, status, battery, payload);
  #endif

  // 6. Send historical telemetry to ThingSpeak
  sendToThingSpeak(level, temp, hum, gas);

  // 7. Power Management: Deep Sleep (Deployment) vs. 5-Second Live Loop (Demo)
  #if ENABLE_DEEP_SLEEP
    // Deep Sleep breaks live dashboard updates — enable only for Solar/Battery deployment!
    Serial.println("[POWER] Telemetry sent. Entering ESP32 Deep Sleep for 15 minutes...");
    #if ENABLE_MQTT
      client.loop();
      delay(200);
      client.disconnect();
    #endif
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    esp_sleep_enable_timer_wakeup(DEEP_SLEEP_DURATION_US);
    esp_deep_sleep_start();
  #else
    // Normal 5-second loop for live dashboard demo (blinking GPIO 26 if Full)
    waitWithAlertBlink(PUBLISH_INTERVAL_MS, isFullAlertActive);
  #endif
}
