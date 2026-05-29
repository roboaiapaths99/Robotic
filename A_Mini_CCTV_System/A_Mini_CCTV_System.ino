#include "esp_camera.h"
#include <WiFi.h>

// ================= WIFI =================
const char* ssid = "Airtel_rash_1093";
const char* password = "Air@59595";

// ================= PIR ==================
#define PIR_PIN 13

// ================= CAMERA MODEL =========
#define CAMERA_MODEL_AI_THINKER

#include "camera_pins.h"

// ================= FUNCTION DECL =========
void startCameraServer();

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(false);

  pinMode(PIR_PIN, INPUT);

  // ========== CAMERA CONFIG ==========
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;

  config.pin_d0 = 5;
  config.pin_d1 = 18;
  config.pin_d2 = 19;
  config.pin_d3 = 21;
  config.pin_d4 = 36;
  config.pin_d5 = 39;
  config.pin_d6 = 34;
  config.pin_d7 = 35;

  config.pin_xclk = 0;
  config.pin_pclk = 22;
  config.pin_vsync = 25;
  config.pin_href = 23;

  config.pin_sscb_sda = 26;
  config.pin_sscb_scl = 27;

  config.pin_pwdn = 32;
  config.pin_reset = -1;

  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  // Balance performance vs quality
  if(psramFound()){
    config.frame_size = FRAMESIZE_VGA;
    config.jpeg_quality = 10;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  // ========== INIT CAMERA ==========
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.println("Camera init failed");
    return;
  }

  // ========== WIFI CONNECT ==========
  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected!");

  Serial.print("Open this in browser: http://");
  Serial.println(WiFi.localIP());

  // ========== START STREAM ==========
  startCameraServer();

  Serial.println("Camera Ready!");
}

  void loop() {
  if (digitalRead(PIR_PIN) == HIGH) {
    Serial.println("MOTION");
  } else {
    Serial.println("NO_MOTION");
  }
  delay(300);
}
