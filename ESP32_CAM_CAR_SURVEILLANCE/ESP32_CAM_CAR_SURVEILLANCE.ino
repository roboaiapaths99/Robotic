#include "esp_camera.h"
#include <WiFi.h>
#include "esp_http_server.h"
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

// ================= WIFI =================
const char* ssid = "Airtel_rash_1093";
const char* password = "Air@59595";

// ================= MOTOR PINS =================
#define IN1 12
#define IN2 13
#define IN3 14
#define IN4 15

// ================= CAMERA PINS =================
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

// ================= MOTOR FUNCTIONS =================
void moveForward() {
  Serial.println("FORWARD");
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void moveBackward() {
  Serial.println("BACKWARD");
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
}

void turnLeft() {
  Serial.println("LEFT");
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void turnRight() {
  Serial.println("RIGHT");
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
}

void stopCar() {
  Serial.println("STOP");
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}

// ================= HTML =================
// ✅ Stream URL uses port 81, built dynamically from window.location.hostname
static const char PROGMEM INDEX_HTML[] = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32-CAM Car</title>
  <style>
    * { margin:0; padding:0; box-sizing:border-box; }
    body {
      background: #f0f2f5;
      font-family: 'Segoe UI', sans-serif;
      display: flex;
      flex-direction: column;
      align-items: center;
      padding: 20px;
      min-height: 100vh;
    }
    .header {
      background: #1a1a2e;
      color: white;
      padding: 14px 30px;
      border-radius: 12px;
      margin-bottom: 16px;
      font-size: 18px;
      font-weight: 600;
      letter-spacing: 1px;
    }
    .camera-box {
      background: #1a1a2e;
      padding: 8px;
      border-radius: 12px;
      margin-bottom: 20px;
      box-shadow: 0 4px 15px rgba(0,0,0,0.2);
    }
    .camera-box img {
      width: 320px;
      height: 240px;
      border-radius: 8px;
      display: block;
      background: #000;
    }
    .controls {
      background: white;
      padding: 20px;
      border-radius: 16px;
      width: 320px;
      box-shadow: 0 4px 15px rgba(0,0,0,0.1);
    }
    .controls-title {
      text-align: center;
      font-size: 12px;
      color: #999;
      text-transform: uppercase;
      letter-spacing: 1px;
      margin-bottom: 14px;
    }
    .row {
      display: flex;
      justify-content: center;
      gap: 10px;
      margin-bottom: 10px;
    }
    button {
      width: 90px;
      height: 52px;
      font-size: 14px;
      font-weight: 600;
      border: none;
      border-radius: 10px;
      cursor: pointer;
      transition: transform 0.1s, background 0.1s;
      letter-spacing: 0.5px;
    }
    .btn-move {
      background: #1a1a2e;
      color: white;
    }
    .btn-move:active { background: #0f3460; transform: scale(0.95); }
    .btn-stop {
      background: #e74c3c;
      color: white;
    }
    .btn-stop:active { background: #c0392b; transform: scale(0.95); }
    .status-bar {
      margin-top: 14px;
      background: #f0f2f5;
      border-radius: 8px;
      padding: 10px;
      text-align: center;
      font-size: 13px;
      color: #555;
    }
    .status-bar span { font-weight: 700; color: #1a1a2e; }
  </style>
</head>
<body>

  <div class="header">ESP32-CAM Car Control</div>

  <div class="camera-box">
    <!-- ✅ src set by JS using port 81 -->
    <img id="stream" alt="Camera Feed">
  </div>

  <div class="controls">
    <div class="controls-title">Direction Control</div>
    <div class="row">
      <button class="btn-move" onclick="sendCmd('/forward')">Forward</button>
    </div>
    <div class="row">
      <button class="btn-move" onclick="sendCmd('/left')">Left</button>
      <button class="btn-stop" onclick="sendCmd('/stop')">Stop</button>
      <button class="btn-move" onclick="sendCmd('/right')">Right</button>
    </div>
    <div class="row">
      <button class="btn-move" onclick="sendCmd('/back')">Back</button>
    </div>
    <div class="status-bar">
      Status: <span id="status">Ready</span>
    </div>
  </div>

  <script>
    // ✅ Set stream src to port 81 dynamically
    var host = window.location.hostname;
    document.getElementById('stream').src = 'http://' + host + ':81/stream';

    function sendCmd(cmd) {
      document.getElementById('status').innerText = 'Sending...';
      fetch('http://' + host + ':80' + cmd)
        .then(function(r) {
          if (r.ok) {
            document.getElementById('status').innerText =
              cmd.replace('/', '').toUpperCase();
          } else {
            document.getElementById('status').innerText = 'Error ' + r.status;
          }
        })
        .catch(function(e) {
          document.getElementById('status').innerText = 'Failed';
        });
    }
  </script>

</body>
</html>
)rawliteral";

// ================= HANDLERS =================
esp_err_t index_handler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, INDEX_HTML, strlen(INDEX_HTML));
}

esp_err_t forward_handler(httpd_req_t *req) {
  moveForward();
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_send(req, "OK", 2);
  return ESP_OK;
}

esp_err_t back_handler(httpd_req_t *req) {
  moveBackward();
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_send(req, "OK", 2);
  return ESP_OK;
}

esp_err_t left_handler(httpd_req_t *req) {
  turnLeft();
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_send(req, "OK", 2);
  return ESP_OK;
}

esp_err_t right_handler(httpd_req_t *req) {
  turnRight();
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_send(req, "OK", 2);
  return ESP_OK;
}

esp_err_t stop_handler(httpd_req_t *req) {
  stopCar();
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_send(req, "OK", 2);
  return ESP_OK;
}

// ================= STREAM =================
esp_err_t stream_handler(httpd_req_t *req) {
  Serial.println("Stream started");
  camera_fb_t *fb = NULL;
  esp_err_t res = ESP_OK;

  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_set_type(req, "multipart/x-mixed-replace; boundary=frame");

  while (true) {
    fb = esp_camera_fb_get();
    if (!fb) { Serial.println("Frame capture failed"); continue; }

    char buf[64];
    int len = snprintf(buf, 64,
      "--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n",
      fb->len);

    res = httpd_resp_send_chunk(req, buf, len);
    if (res != ESP_OK) { esp_camera_fb_return(fb); break; }

    res = httpd_resp_send_chunk(req, (const char*)fb->buf, fb->len);
    if (res != ESP_OK) { esp_camera_fb_return(fb); break; }

    res = httpd_resp_send_chunk(req, "\r\n", 2);
    esp_camera_fb_return(fb);
    if (res != ESP_OK) break;
  }

  Serial.println("Stream stopped");
  return res;
}

// ================= SERVER =================
void startCameraServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.max_uri_handlers = 10;

  // ── Command server on port 80 ──
  httpd_handle_t cmd_server = NULL;
  config.server_port = 80;
  config.ctrl_port   = 32768;

  if (httpd_start(&cmd_server, &config) == ESP_OK) {
    Serial.println("Command server ready on port 80");

    httpd_uri_t index_uri =   { "/",        HTTP_GET, index_handler,   NULL };
    httpd_uri_t forward_uri = { "/forward", HTTP_GET, forward_handler, NULL };
    httpd_uri_t back_uri =    { "/back",    HTTP_GET, back_handler,    NULL };
    httpd_uri_t left_uri =    { "/left",    HTTP_GET, left_handler,    NULL };
    httpd_uri_t right_uri =   { "/right",   HTTP_GET, right_handler,   NULL };
    httpd_uri_t stop_uri =    { "/stop",    HTTP_GET, stop_handler,    NULL };

    httpd_register_uri_handler(cmd_server, &index_uri);
    httpd_register_uri_handler(cmd_server, &forward_uri);
    httpd_register_uri_handler(cmd_server, &back_uri);
    httpd_register_uri_handler(cmd_server, &left_uri);
    httpd_register_uri_handler(cmd_server, &right_uri);
    httpd_register_uri_handler(cmd_server, &stop_uri);
  } else {
    Serial.println("Command server failed to start");
  }

  // ── Stream server on port 81 ──
  httpd_handle_t stream_server = NULL;
  config.server_port = 81;
  config.ctrl_port   = 32769;

  if (httpd_start(&stream_server, &config) == ESP_OK) {
    Serial.println("Stream server ready on port 81");
    httpd_uri_t stream_uri = { "/stream", HTTP_GET, stream_handler, NULL };
    httpd_register_uri_handler(stream_server, &stream_uri);
  } else {
    Serial.println("Stream server failed to start");
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  stopCar();

  Serial.println("=== ESP32-CAM CAR BOOT ===");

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
  config.frame_size   = FRAMESIZE_QQVGA;
  config.jpeg_quality = 30;
  config.fb_count     = 1;

  if (esp_camera_init(&config) != ESP_OK) {
    Serial.println("Camera Init Failed");
    return;
  }
  Serial.println("Camera Ready");

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }

  Serial.println("\nWiFi Connected");
  Serial.print("Open browser: http://");
  Serial.println(WiFi.localIP());
  Serial.print("Stream direct: http://");
  Serial.print(WiFi.localIP());
  Serial.println(":81/stream");

  startCameraServer();
  Serial.println("=== READY ===");
}

void loop() {}