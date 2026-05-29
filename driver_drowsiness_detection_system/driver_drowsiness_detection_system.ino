/*
 * ESP32-CAM Drowsiness Detection - Camera Streaming Firmware
 * Board: AI Thinker ESP32-CAM
 * Only library needed: ESP32 board package by Espressif (v2.x)
 *
 * FIXES:
 *  1. grab_mode changed to CAMERA_GRAB_WHEN_EMPTY (required when fb_count=1)
 *  2. Serial.printf port numbers were swapped — now correct
 *  3. Stream  → port 81  (/stream)
 *     Command → port 80  (/cmd)
 */

#include "esp_camera.h"
#include <WiFi.h>
#include "esp_http_server.h"

// ─── WiFi Credentials ─────────────────────────────────────────────────────────
const char* WIFI_SSID     = "Airtel_rash_1093";
const char* WIFI_PASSWORD = "Air@59595";

// ─── Buzzer pin (set -1 to disable) ───────────────────────────────────────────
#define BUZZER_PIN -1   // Connect buzzer to GPIO12 and change to 12

// ─── AI Thinker ESP32-CAM Pin Map ─────────────────────────────────────────────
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

httpd_handle_t stream_httpd = NULL;
httpd_handle_t cmd_httpd    = NULL;

#define PART_BOUNDARY "123456789000000000000987654321"
static const char* STREAM_CONTENT_TYPE =
    "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char* STREAM_PART =
    "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

esp_err_t stream_handler(httpd_req_t* req) {
  camera_fb_t* fb  = NULL;
  esp_err_t    res = ESP_OK;
  char         part_buf[64];

  res = httpd_resp_set_type(req, STREAM_CONTENT_TYPE);
  if (res != ESP_OK) return res;

  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

  while (true) {
    fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Camera capture failed");
      res = ESP_FAIL;
      break;
    }

    res = httpd_resp_send_chunk(req, STREAM_BOUNDARY, strlen(STREAM_BOUNDARY));
    if (res == ESP_OK) {
      size_t hlen = snprintf(part_buf, sizeof(part_buf), STREAM_PART, fb->len);
      res = httpd_resp_send_chunk(req, part_buf, hlen);
    }
    if (res == ESP_OK) {
      res = httpd_resp_send_chunk(req, (const char*)fb->buf, fb->len);
    }

    esp_camera_fb_return(fb);
    if (res != ESP_OK) break;

    // ~10 FPS
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  return res;
}

esp_err_t cmd_handler(httpd_req_t* req) {
  char buf[64];
  int  ret = httpd_req_recv(req, buf, sizeof(buf) - 1);
  if (ret <= 0) return ESP_FAIL;
  buf[ret] = '\0';

  if (strstr(buf, "ALERT=1") && BUZZER_PIN >= 0) {
    digitalWrite(BUZZER_PIN, HIGH);
    Serial.println("[ALERT] Drowsiness! Buzzer ON");
  } else if (strstr(buf, "ALERT=0") && BUZZER_PIN >= 0) {
    digitalWrite(BUZZER_PIN, LOW);
    Serial.println("[ALERT] Buzzer OFF");
  }

  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_sendstr(req, "OK");
  return ESP_OK;
}

void startCameraServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();

  // ── Stream server on port 81 ──────────────────────────────────────────────
  config.server_port      = 81;
  config.ctrl_port        = 32768;
  config.max_open_sockets = 2;
  config.stack_size       = 8192;

  httpd_uri_t stream_uri = {
    .uri      = "/stream",
    .method   = HTTP_GET,
    .handler  = stream_handler,
    .user_ctx = NULL
  };

  if (httpd_start(&stream_httpd, &config) == ESP_OK) {
    httpd_register_uri_handler(stream_httpd, &stream_uri);
    Serial.println("Stream server started on port 81");
  } else {
    Serial.println("ERROR: Stream server failed to start!");
  }

  // ── Command server on port 80 ─────────────────────────────────────────────
  config.server_port = 80;
  config.ctrl_port   = 32769;

  httpd_uri_t cmd_uri = {
    .uri      = "/cmd",
    .method   = HTTP_POST,
    .handler  = cmd_handler,
    .user_ctx = NULL
  };

  if (httpd_start(&cmd_httpd, &config) == ESP_OK) {
    httpd_register_uri_handler(cmd_httpd, &cmd_uri);
    Serial.println("Command server started on port 80");
  } else {
    Serial.println("ERROR: Command server failed to start!");
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(false);

  if (BUZZER_PIN >= 0) {
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
  }

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  // QVGA + single buffer
  config.frame_size   = FRAMESIZE_QVGA;   // 320×240
  config.jpeg_quality = 15;
  config.fb_count     = 1;
  // FIX: CAMERA_GRAB_LATEST requires fb_count>=2; use WHEN_EMPTY with fb_count=1
  config.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed: 0x%x\n", err);
    return;
  }

  sensor_t* s = esp_camera_sensor_get();
  s->set_brightness(s, 1);
  s->set_contrast(s, 1);
  s->set_saturation(s, 0);
  s->set_whitebal(s, 1);
  s->set_awb_gain(s, 1);
  s->set_exposure_ctrl(s, 1);
  s->set_gain_ctrl(s, 1);
  s->set_hmirror(s, 0);
  s->set_vflip(s, 0);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");

  // FIX: corrected — stream is on 81, command is on 80
  Serial.printf(">>> Stream URL : http://%s:81/stream\n", WiFi.localIP().toString().c_str());
  Serial.printf(">>> Command URL: http://%s:80/cmd\n",    WiFi.localIP().toString().c_str());

  startCameraServer();
  Serial.println("Ready!");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi lost, reconnecting...");
    WiFi.reconnect();
    delay(5000);
  }
  delay(1000);
}
