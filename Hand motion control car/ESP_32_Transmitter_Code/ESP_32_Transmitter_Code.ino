#include <Wire.h>
#include <WiFi.h>
#include <esp_now.h>
#include <MPU6050.h>

// ✅ ESP32-CAM MAC Address
uint8_t receiverMAC[] = {0xB4, 0xBF, 0xE9, 0x34, 0x98, 0x5C};

MPU6050 mpu;

typedef struct {
  char command[10];
} Message;

Message msg;

void OnDataSent(const wifi_tx_info_t *tx_info, esp_now_send_status_t status) {
  Serial.print(">> Send Status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "SUCCESS" : "FAIL");
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("=== TRANSMITTER BOOT ===");

  // MPU6050 init
  Wire.begin(21, 22);
  mpu.initialize();
  if (mpu.testConnection()) {
    Serial.println("✅ MPU6050 Connected");
  } else {
    Serial.println("❌ MPU6050 Failed");
  }

  // WiFi init
  WiFi.mode(WIFI_STA);
  delay(100);
  Serial.print("Transmitter MAC: ");
  Serial.println(WiFi.macAddress());

  // ESP-NOW init
  if (esp_now_init() != ESP_OK) {
    Serial.println("❌ ESP-NOW Init Failed");
    return;
  }
  Serial.println("✅ ESP-NOW Initialized");

  // Register send callback
  esp_now_register_send_cb(OnDataSent);

  // Add receiver peer
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, receiverMAC, 6);
  peer.channel = 0;
  peer.encrypt = false;

  if (esp_now_add_peer(&peer) != ESP_OK) {
    Serial.println("❌ Failed to add peer");
    return;
  }

  Serial.println("✅ Peer Added");
  Serial.println("🚀 Ready to send commands!");
}

void loop() {
  int16_t ax, ay, az;
  mpu.getAcceleration(&ax, &ay, &az);

  Serial.print("AX: "); Serial.print(ax);
  Serial.print(" | AY: "); Serial.print(ay);
  Serial.print(" | AZ: "); Serial.println(az);

  // Gesture detection
  if (ax > 8000) {
    strcpy(msg.command, "FORWARD");
  } else if (ax < -8000) {
    strcpy(msg.command, "BACKWARD");
  } else if (ay > 8000) {
    strcpy(msg.command, "LEFT");
  } else if (ay < -8000) {
    strcpy(msg.command, "RIGHT");
  } else {
    strcpy(msg.command, "STOP");
  }

  Serial.print("📤 Sending: ");
  Serial.println(msg.command);

  esp_now_send(receiverMAC, (uint8_t *)&msg, sizeof(msg));

  delay(200);
}