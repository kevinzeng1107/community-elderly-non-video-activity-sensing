#include <WiFi.h>
#include <PubSubClient.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

// 1. 修改成你的 Wi-Fi 帳號密碼（ESP32 僅支援 2.4GHz）
const char* ssid = "你的WiFi名稱";
const char* password = "你的WiFi密碼";

// 2. MQTT 設定（可自訂專屬 topic 避免與同學撞名）
const char* mqtt_server = "broker.emqx.io";
const char* mqtt_topic = "t12/elderly_care/room01";

const int PIR_PIN = 27;
const int BUZZER_PIN = 26;

// 3. 1.8 吋 TFT（ST7735，128x160，SPI）接線
//    MOSI = GPIO 23，SCK = GPIO 18（ESP32 硬體 SPI 預設）
//    若與你的接線不同，請改下面三個腳位
#define TFT_CS   5
#define TFT_DC   2
#define TFT_RST  4

const unsigned long WARMUP_TIME = 30000;     // 30秒暖機緩衝
const unsigned long NO_MOTION_LIMIT = 30000; // 測試用：30秒無移動即警報

WiFiClient espClient;
PubSubClient client(espClient);
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

unsigned long bootTime = 0;
unsigned long lastMotionTime = 0;
unsigned long lastPublishTime = 0;
bool alerted = false;

// 在 TFT 上顯示狀態（預設字型沒有中文字，所以用英文顯示）
void showStatus(const char* status, unsigned long idleSec) {
  uint16_t color = ST77XX_GREEN;  // NORMAL
  if (strcmp(status, "WARMUP") == 0) color = ST77XX_YELLOW;
  if (strcmp(status, "ALERT") == 0) color = ST77XX_RED;

  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(color);
  tft.setCursor(10, 20);
  tft.println(status);

  tft.setTextSize(1);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(10, 60);
  tft.print("Idle: ");
  tft.print(idleSec);
  tft.println(" s");

  tft.setCursor(10, 80);
  tft.print("PIR: ");
  tft.println(digitalRead(PIR_PIN) == HIGH ? "Motion" : "Still");
}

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

  // 初始化 1.8 吋 TFT（黑底排線版本），橫向顯示
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  showStatus("WARMUP", 0);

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
      showStatus("WARMUP", 0);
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

  // 每 2 秒上傳一次最新狀態到網頁，同時更新 TFT 顯示
  if (now - lastPublishTime >= 2000) {
    unsigned long idleSec = (now - lastMotionTime) / 1000;
    String status = alerted ? "ALERT" : "NORMAL";
    String payload = "{\"status\":\"" + status + "\",\"idle\":" + String(idleSec) + "}";
    client.publish(mqtt_topic, payload.c_str());
    Serial.println("上傳: " + payload);
    showStatus(status.c_str(), idleSec);
    lastPublishTime = now;
  }
}
