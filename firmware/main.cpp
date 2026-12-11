#include <WiFi.h>
#include <PubSubClient.h>

// 1. 修改成你的 Wi-Fi 帳號密碼（ESP32 僅支援 2.4GHz）
const char* ssid = "你的WiFi名稱";
const char* password = "你的WiFi密碼";

// 2. MQTT 設定（可自訂專屬 topic 避免與同學撞名）
const char* mqtt_server = "broker.emqx.io";
const char* mqtt_topic = "t12/elderly_care/room01";

const int PIR_PIN = 27;
const int BUZZER_PIN = 26;
const unsigned long WARMUP_TIME = 30000;     // 30秒暖機緩衝
const unsigned long NO_MOTION_LIMIT = 30000; // 測試用：30秒無移動即警報

WiFiClient espClient;
PubSubClient client(espClient);

unsigned long bootTime = 0;
unsigned long lastMotionTime = 0;
unsigned long lastPublishTime = 0;
bool alerted = false;

void reconnect() {
  while (!client.connected()) {
    String clientId = "ESP32-T12-" + String(random(0xffff), HEX);
    if (!client.connect(clientId.c_str())) delay(1000);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("WiFi 已連線");

  client.setServer(mqtt_server, 1883);
  bootTime = millis();
  lastMotionTime = bootTime;
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  unsigned long now = millis();

  // 暖機期間不計算警報
  if (now - bootTime < WARMUP_TIME) {
    lastMotionTime = now;
    if (now - lastPublishTime > 2000) {
      client.publish(mqtt_topic, "{\"status\":\"WARMUP\",\"idle\":0}");
      lastPublishTime = now;
    }
    return;
  }

  // 正常感測邏輯
  if (digitalRead(PIR_PIN) == HIGH) {
    lastMotionTime = now;
    alerted = false;
    digitalWrite(BUZZER_PIN, LOW);
  } else if (now - lastMotionTime >= NO_MOTION_LIMIT) {
    alerted = true;
    digitalWrite(BUZZER_PIN, (now % 1000) < 300 ? HIGH : LOW); // 斷續警報
  }

  // 每 2 秒上傳一次最新狀態到網頁
  if (now - lastPublishTime >= 2000) {
    unsigned long idleSec = (now - lastMotionTime) / 1000;
    String status = alerted ? "ALERT" : "NORMAL";
    String payload = "{\"status\":\"" + status + "\",\"idle\":" + String(idleSec) + "}";
    client.publish(mqtt_topic, payload.c_str());
    Serial.println("上傳: " + payload);
    lastPublishTime = now;
  }
}
