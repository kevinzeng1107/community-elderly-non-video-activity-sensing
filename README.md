# T12 社區獨居長輩非影像活動感測

社區獨居長輩居家活動感測系統：以非影像方式守護獨居長輩的安全，不使用鏡頭、不錄音，只用 PIR 動作感測偵測居家活動，長時間無活動時觸發關懷警示。

## 系統架構

- **感測端**：ESP32 + HC-SR501 PIR 動作感測器 + 蜂鳴器
- **傳輸**：MQTT（EMQX 公開 Broker）
- **儀表板**：`index.html`，用瀏覽器開啟即可使用

## 檔案說明

- `index.html` — 即時監測儀表板（未偵測移動時間、狀態、最後更新時間、18650 電池電量與電壓）
- `firmware/main.cpp` — ESP32 韌體（Arduino 架構）：PIR 感測、MQTT 上傳、蜂鳴器警示、18650 電池電量偵測

## 韌體

- 位置：`firmware/main.cpp`，需安裝 PubSubClient 函式庫
- 接線：PIR 訊號接 GPIO 27，蜂鳴器接 GPIO 26；18650 電池經 100k:100k 分壓接 GPIO 34（ADC1）
- 電池偵測：每 2 秒取 16 次 ADC 平均換算電壓與電量（3.30–4.20V 對應 0–100%）；`CALIB_FACTOR` 預設 2.00，可用三用電表微調
- Wi-Fi 僅支援 2.4GHz，帳號密碼在檔案開頭的 `ssid` / `password` 修改
- 上傳間隔每 2 秒；暖機 30 秒，30 秒無移動即警示（測試用數值）

## MQTT

- Topic：`t12/elderly_care/room01`（需與 ESP32 的 `mqtt_topic` 一致）
- Broker：`wss://broker.emqx.io:8084/mqtt`
- 訊息格式：`{"idle": 秒數, "status": "WARMUP" | "NORMAL" | "ALERT", "battery": 電量百分比, "voltage": 電壓}`
- 韌體每 2 秒上傳 `battery`（%）與 `voltage`（V）；儀表板電量 ≤ 20% 時以紅字提醒

## 狀態說明

- `WARMUP`：感測器暖機中
- `NORMAL`：活動正常
- `ALERT`：超過 30 秒無活動，觸發關懷警示

## 使用方式

直接用瀏覽器開啟 `index.html`，或部署到 GitHub Pages 即可使用。

## 隱私

本系統無鏡頭、無錄音，僅記錄活動狀態，不涉及影像或聲音資料。
