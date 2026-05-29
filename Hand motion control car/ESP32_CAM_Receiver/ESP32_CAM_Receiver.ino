#include <WiFi.h>
#include <esp_now.h>

// ===== Motor Driver Pins =====
// Using ESP32-CAM safe GPIO pins
#define IN1 14
#define IN2 15
#define IN3 13
#define IN4 12

typedef struct {
  char command[10];
} Message;

Message msg;

// ===== Motor Functions =====
void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  Serial.println("🛑 STOP");
}

void moveForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  Serial.println("⬆️ FORWARD");
}

void moveBackward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  Serial.println("⬇️ BACKWARD");
}

void turnLeft() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  Serial.println("⬅️ LEFT");
}

void turnRight() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  Serial.println("➡️ RIGHT");
}

// ===== ESP-NOW Receive Callback =====
void OnDataRecv(const esp_now_recv_info *recv_info, const uint8_t *data, int len) {
  memcpy(&msg, data, sizeof(msg));

  Serial.print("📥 Received: ");
  Serial.println(msg.command);

  if      (strcmp(msg.command, "FORWARD")  == 0) moveForward();
  else if (strcmp(msg.command, "BACKWARD") == 0) moveBackward();
  else if (strcmp(msg.command, "LEFT")     == 0) turnLeft();
  else if (strcmp(msg.command, "RIGHT")    == 0) turnRight();
  else                                            stopMotors();
}

// ===== Setup =====
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("=== RECEIVER BOOT ===");

  // Motor pins
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  stopMotors();

  // WiFi init
  WiFi.mode(WIFI_STA);
  delay(100);

  Serial.print("Receiver MAC: ");
  Serial.println(WiFi.macAddress());

  // ESP-NOW init
  if (esp_now_init() != ESP_OK) {
    Serial.println("❌ ESP-NOW Init Failed");
    return;
  }
  Serial.println("✅ ESP-NOW Initialized");

  esp_now_register_recv_cb(OnDataRecv);

  Serial.println("📡 Listening for commands...");
}

// ===== Loop =====
void loop() {
  // Everything handled in callback
}