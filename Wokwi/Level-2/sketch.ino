// Challenge Materi 10 - LEVEL 2
// ESP32 Wokwi -> broker.emqx.io:1883 -> Node-RED Dashboard (dua arah)
// NIM: 2410010369. Jangan gunakan NIM teman pada topik Anda.
// DHT22 GPIO15, LED ON/OFF GPIO2, LED PWM GPIO18

#include <WiFi.h>
#include <PubSubClient.h>
#include <DHTesp.h>
#if 2 == 2
#include <esp_arduino_version.h>
#endif

const char* NIM = "2410010369";
const char* WIFI_SSID = "Wokwi-GUEST";
const char* MQTT_HOST = "broker.emqx.io"; // broker wajib sesuai PDF
const uint16_t MQTT_PORT = 1883;            // MQTT TCP tanpa TLS

const char* TOPIC_SUHU   = "iot/2410010369/sensor/suhu";
const char* TOPIC_LED    = "iot/2410010369/aktuator/led";
const char* TOPIC_STATUS = "iot/2410010369/status/led";
#if 2 == 2
const char* TOPIC_PWM    = "iot/2410010369/aktuator/pwm";
const char* TOPIC_PWM_FB = "iot/2410010369/status/pwm";
const char* TOPIC_ALARM  = "iot/2410010369/alarm/suhu";
#endif

const int DHT_PIN = 15;
const int LED_PIN = 2;
#if 2 == 2
const int PWM_PIN = 18; // LED PWM terpisah supaya kontrol ON/OFF tidak konflik
const int PWM_CHANNEL = 0;
#endif
const uint32_t SENSOR_INTERVAL = 5000; // sesuai PDF: setiap 5 detik

WiFiClient wifi;
PubSubClient mqtt(wifi);
DHTesp dht;
unsigned long lastSensor = 0;
unsigned long lastWifiRetry = 0;
unsigned long lastMqttRetry = 0;
bool ledOn = false;
#if 2 == 2
int pwmValue = 0;
#endif

void publishStatus() {
  if (!mqtt.connected()) return;
  mqtt.publish(TOPIC_STATUS, ledOn ? "ON" : "OFF", true);
  Serial.printf("[STATUS] LED=%s\n", ledOn ? "ON" : "OFF");
}

#if 2 == 2
void writePwm(int value) {
  value = constrain(value, 0, 255);
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PWM_PIN, value);
#else
  ledcWrite(PWM_CHANNEL, value);
#endif
}
void publishPwmStatus() {
  if (!mqtt.connected()) return;
  String feedback = String(pwmValue);
  mqtt.publish(TOPIC_PWM_FB, feedback.c_str(), true);
  Serial.printf("[STATUS] PWM=%d\n", pwmValue);
}
#endif

void onMqtt(char* topic, byte* data, unsigned int length) {
  char buffer[32];
  if (length == 0 || length >= sizeof(buffer)) return;
  memcpy(buffer, data, length);
  buffer[length] = '\0';
  String value(buffer);
  value.trim();
  Serial.printf("[RECV] %s -> %s\n", topic, value.c_str());

  if (strcmp(topic, TOPIC_LED) == 0) {
    if (value == "ON") ledOn = true;
    else if (value == "OFF") ledOn = false;
    else { Serial.println("[INVALID] Hanya ON/OFF"); return; }
    digitalWrite(LED_PIN, ledOn ? HIGH : LOW);
    publishStatus();
    return;
  }

#if 2 == 2
  if (strcmp(topic, TOPIC_PWM) == 0) {
    char* end = nullptr;
    long number = strtol(buffer, &end, 10);
    if (end == buffer || *end != '\0' || number < 0 || number > 255) {
      Serial.println("[INVALID] PWM harus 0..255");
      return;
    }
    pwmValue = (int)number;
    writePwm(pwmValue);
    publishPwmStatus();
  }
#endif
}

void ensureWifi() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (millis() - lastWifiRetry < 5000) return;
  lastWifiRetry = millis();
  Serial.println("[WIFI] Reconnect Wokwi-GUEST...");
  WiFi.begin(WIFI_SSID, "", 6);
}

void ensureMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;
  if (millis() - lastMqttRetry < 3000) return;
  lastMqttRetry = millis();
  // Client ID berbeda per level agar sesi Wokwi tidak bertabrakan
  String clientId = String("wokwi10-l2-") + NIM + "-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.printf("[MQTT] Menghubungkan ke %s:%u...\n", MQTT_HOST, MQTT_PORT);
  if (mqtt.connect(clientId.c_str())) {
    Serial.println("[MQTT] CONNECTED");
    mqtt.subscribe(TOPIC_LED);
#if 2 == 2
    mqtt.subscribe(TOPIC_PWM);
#endif
    publishStatus();
#if 2 == 2
    publishPwmStatus();
#endif
  } else {
    Serial.printf("[MQTT] Koneksi gagal, state=%d\n", mqtt.state());
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
#if 2 == 2
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PWM_PIN, 5000, 8);
#else
  ledcSetup(PWM_CHANNEL, 5000, 8);
  ledcAttachPin(PWM_PIN, PWM_CHANNEL);
#endif
  writePwm(0);
#endif
  dht.setup(DHT_PIN, DHTesp::DHT22);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMqtt);
  mqtt.setBufferSize(256);
  WiFi.begin(WIFI_SSID, "", 6);
  Serial.println("[START] Challenge Level 2");
  Serial.println("[INFO] MQTT broker: broker.emqx.io:1883");
}

void loop() {
  ensureWifi();
  ensureMqtt();
  if (mqtt.connected()) mqtt.loop();
  if (millis() - lastSensor >= SENSOR_INTERVAL) {
    lastSensor = millis();
    if (!mqtt.connected()) return;
    TempAndHumidity data = dht.getTempAndHumidity();
    if (isnan(data.temperature)) {
      Serial.println("[SENSOR] Gagal membaca DHT22");
      return;
    }
    String suhu = String(data.temperature, 1);
    mqtt.publish(TOPIC_SUHU, suhu.c_str());
    Serial.printf("[PUB] %s -> %.1f C\n", TOPIC_SUHU, data.temperature);
#if 2 == 2
    if (data.temperature > 35.0f) {
      String alarm = String("ALARM suhu tinggi: ") + suhu + " C";
      mqtt.publish(TOPIC_ALARM, alarm.c_str());
      Serial.printf("[ALARM] %s -> %s\n", TOPIC_ALARM, alarm.c_str());
    }
#endif
  }
}
