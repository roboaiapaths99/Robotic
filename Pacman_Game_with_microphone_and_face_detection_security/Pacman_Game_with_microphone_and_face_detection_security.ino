#include <WiFi.h>
#include <HTTPClient.h>
#include "driver/i2s.h"

// =========================
// 🔐 WiFi Credentials
// =========================
const char* ssid = "Airtel_rash_1093";
const char* password = "Air@59595";

// =========================
// 🌐 Server URL (PC IP)
// =========================
const char* serverUrl = "http://192.168.1.6:5001/trigger";

// =========================
// 🎤 I2S Pins (INMP441)
// =========================
#define I2S_WS   25
#define I2S_SD   33
#define I2S_SCK  26

#define BUFFER_LEN 64
int32_t sBuffer[BUFFER_LEN];

// =========================
// 🔊 Sound Settings
// =========================
#define SOUND_THRESHOLD 500   // 🔥 adjust after testing
#define COOLDOWN 5000         // 5 seconds

unsigned long lastTrigger = 0;

// =========================
// 🔧 I2S Setup
// =========================
void setupI2S() {

  i2s_config_t config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = 1000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,   // 🔥 IMPORTANT FIX
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = BUFFER_LEN,
    .use_apll = false,
    .tx_desc_auto_clear = false,
    .fixed_mclk = 0
  };

  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_SCK,
    .ws_io_num = I2S_WS,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = I2S_SD
  };

  i2s_driver_install(I2S_NUM_0, &config, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pin_config);
  i2s_zero_dma_buffer(I2S_NUM_0);

  Serial.println("🎤 I2S Initialized");
}

// =========================
// 🔧 Setup
// =========================
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("🔄 Connecting to WiFi...");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n✅ WiFi Connected!");
  Serial.print("📡 IP Address: ");
  Serial.println(WiFi.localIP());

  setupI2S();
}

// =========================
// 🔁 Loop
// =========================
void loop() {

  size_t bytesIn = 0;

  // 🎤 Read audio data
  i2s_read(I2S_NUM_0, &sBuffer, sizeof(sBuffer), &bytesIn, portMAX_DELAY);

  int samples = bytesIn / 4;
  long sum = 0;

  for (int i = 0; i < samples; i++) {
    int32_t sample = sBuffer[i] >> 14;   // normalize
    sum += abs(sample);
  }

  int level = sum / samples;

  Serial.print("🔊 Level: ");
  Serial.println(level);

  // =========================
  // 🔥 SOUND DETECTION
  // =========================
  if (level > SOUND_THRESHOLD) {

    unsigned long now = millis();

    if (now - lastTrigger > COOLDOWN) {

      Serial.println("🚨 SOUND DETECTED → TRIGGER");

      if (WiFi.status() == WL_CONNECTED) {

        HTTPClient http;

        http.begin(serverUrl);
        http.addHeader("Content-Type", "application/json");

        int response = http.POST("{}");

        Serial.print("📡 HTTP Response: ");
        Serial.println(response);

        http.end();
      }

      lastTrigger = now;
    }
  }
}