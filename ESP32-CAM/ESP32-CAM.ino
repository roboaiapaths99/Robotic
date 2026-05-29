#include "esp_camera.h"
#include <WiFi.h>
#include "esp_http_server.h"

// ================= WIFI =================
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

// ================= MOTOR PINS =================
#define IN1 12
#define IN2 13
#define IN3 14
#define IN4 15

// ================= CAMERA MODEL =================
#define CAMERA_MODEL_AI_THINKER

#include "camera_pins.h"

// ================= MOTOR CONTROL =================
void moveForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void moveBackward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void turnLeft() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnRight() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopCar() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

// ================= WEB SERVER =================
static const char PROGMEM INDEX_HTML[] = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>ESP32 CAM CAR</title>
  <style>
    body { text-align:center; font-family:Arial; }
    button { width:80px; height:50px; margin:5px; font-size:18px; }
  </style>
</head>
<body>
  <h2>ESP32 Surveillance Car</h2>
  <img src="/stream" width="320"><br><br>

  <button onclick="fetch('/forward')">Forward</button><br>
  <button onclick="fetch('/left')">Left</button>
  <button onclick="fetch('/stop')">Stop</button>
  <button onclick="fetch('/right')">Right</button><br>
  <button onclick="fetch('/back')">Back</button>
</body>
</html>
)rawliteral";

// ================= HANDLERS =================
esp_err_t index_handler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, INDEX_HTML, strlen(INDEX_HTML));
}

esp_err_t cmd_handler(httpd_req_t *req) {
  String cmd = String(req->uri);

  if (cmd == "/forward") moveForward();
  else if (cmd == "/back") moveBackward();
  else if (cmd == "/left") turnLeft();
  else if (cmd == "/right") turnRight();
  else if (cmd == "/stop") stopCar();

  httpd_resp_send(req, NULL, 0);
  return ESP_OK;
}

// ================= STREAM HANDLER =================
esp_err_t stream_handler(httpd_req_t *req) {
  camera_fb_t * fb = NULL;
  esp_err_t res = ESP_OK;

  httpd_resp_set_type(req, "multipart/x-mixed-replace; boundary=frame");

  while (true) {
    fb = esp_camera_fb_get();
    if (!fb) continue;

    char buf[64];
    size_t hlen = snprintf(buf, 64,
      "--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n",
      fb->len);

    httpd_resp_send_chunk(req, buf, hlen);
    httpd_resp_send_chunk(req, (const char*)fb->buf, fb->len);
    httpd_resp_send_chunk(req, "\r\n", 2);

    esp_camera_fb_return(fb);

    if (!res) break;
  }
  return res;
}

// ================= START SERVER =================
void startCameraServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();

  httpd_handle_t server = NULL;
  httpd_start(&server, &config);

  httpd_uri_t index_uri = { "/", HTTP_GET, index_handler, NULL };
  httpd_register_uri_handler(server, &index_uri);

  httpd_uri_t cmd_uri = { "/*", HTTP_GET, cmd_handler, NULL };
  httpd_register_uri_handler(server, &cmd_uri);

  httpd_uri_t stream_uri = { "/stream", HTTP_GET, stream_handler, NULL };
  httpd_register_uri_handler(server, &stream_uri);
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  stopCar();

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
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  config.frame_size = FRAMESIZE_QQVGA;   // FAST
  config.jpeg_quality = 25;
  config.fb_count = 2;

  esp_camera_init(&config);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);

  Serial.println(WiFi.localIP());

  startCameraServer();
}

// ================= LOOP =================
void loop() {
}
