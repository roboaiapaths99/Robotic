#include "esp_camera.h"
#include <WiFi.h>
#include <HTTPClient.h>

// ============================
// WiFi Credentials
// ============================
const char* ssid = "Airtel_rash_1093";
const char* password = "Air@59595";

// Replace with your computer IP
const char* serverURL = "http://192.168.1.6:5000/upload";

// ============================
// AI Thinker ESP32-CAM Pins
// ============================
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22
#define FLASH_LED_PIN      4

// ============================
// Camera Initialization
// ============================
void startCamera() {
  camera_config_t config;

  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;

  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;

  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;

  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;

  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;

  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  // High resolution for OCR
  config.frame_size = FRAMESIZE_XGA;   // 1024x768
  config.jpeg_quality = 10;
  config.fb_count = 2;
  config.grab_mode = CAMERA_GRAB_LATEST;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed: 0x%x\n", err);
    while (true) delay(1000);
  }

  // Camera tuning for text
  sensor_t *s = esp_camera_sensor_get();
  if (s) {
    s->set_brightness(s, 1);
    s->set_contrast(s, 2);
    s->set_saturation(s, -1);
    s->set_sharpness(s, 2);
    s->set_whitebal(s, 1);
    s->set_awb_gain(s, 1);
    s->set_exposure_ctrl(s, 1);
    s->set_gain_ctrl(s, 1);
  }

  Serial.println("Camera initialized.");
}

// ============================
// WiFi Connection
// ============================
void connectWiFi() {
  Serial.print("Connecting to WiFi");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi Connected!");
  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());
}

// ============================
// Flush Old Frames
// ============================
void flushFrames() {
  for (int i = 0; i < 6; i++) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (fb) esp_camera_fb_return(fb);
    delay(80);
  }
}

// ============================
// Capture and Send
// ============================
void captureAndSend() {
  digitalWrite(FLASH_LED_PIN, HIGH);
  delay(700);

  flushFrames();

  Serial.println("Capturing fresh image...");
  camera_fb_t *fb = esp_camera_fb_get();

  digitalWrite(FLASH_LED_PIN, LOW);

  if (!fb) {
    Serial.println("Capture failed.");
    return;
  }

  Serial.print("Image size: ");
  Serial.println(fb->len);

  HTTPClient http;
  http.begin(serverURL);
  http.setTimeout(60000);
  http.addHeader("Content-Type", "image/jpeg");

  Serial.println("Sending image to OCR server...");
  int code = http.POST(fb->buf, fb->len);

  if (code > 0) {
    Serial.print("HTTP Response Code: ");
    Serial.println(code);

    String response = http.getString();
    Serial.println("--------------------------------");
    Serial.println(response);
    Serial.println("--------------------------------");
  } else {
    Serial.print("Error sending image: ");
    Serial.println(code);
    Serial.println(http.errorToString(code));
  }

  http.end();
  esp_camera_fb_return(fb);

  Serial.println("Done.");
}

// ============================
// Setup
// ============================
void setup() {
  Serial.begin(115200);
  delay(2000);

  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);

  startCamera();
  connectWiFi();

  Serial.println("Ready.");
  Serial.println("Press ENTER in Serial Monitor to capture.");
}

// ============================
// Loop
// ============================
void loop() {
  if (Serial.available() > 0) {
    while (Serial.available() > 0) Serial.read();

    Serial.println("\nKeyboard trigger received.");
    captureAndSend();

    Serial.println("\nPress ENTER to capture again.");
    delay(1000);
  }
}