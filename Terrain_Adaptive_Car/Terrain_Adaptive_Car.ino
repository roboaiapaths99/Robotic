#include <BluetoothSerial.h>
#include <Wire.h>
#include <MPU6050.h>

BluetoothSerial SerialBT;
MPU6050 mpu;

// =====================================================
// MOTOR PINS
// =====================================================

#define IN1 13
#define IN2 12
#define IN3 14
#define IN4 27

#define ENA 25
#define ENB 26

// =====================================================
// PWM
// =====================================================

const int PWM_FREQ = 5000;
const int PWM_RES  = 8;

// =====================================================
// VARIABLES
// =====================================================

int baseSpeed = 180;

float pitch = 0;
float roll  = 0;

char cmd;

// =====================================================

void setup() {

  Serial.begin(115200);

  // Bluetooth
  SerialBT.begin("Terrain_Car");

  Serial.println("Bluetooth Started");

  // MPU6050
  Wire.begin(21,22);

  mpu.initialize();

  if(mpu.testConnection()){
    Serial.println("MPU6050 Connected");
  }
  else{
    Serial.println("MPU6050 Failed");
  }

  // Motor Pins
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  // PWM
  ledcAttach(ENA, PWM_FREQ, PWM_RES);
  ledcAttach(ENB, PWM_FREQ, PWM_RES);

  stopMotors();
}

// =====================================================

void loop() {

  readMPU();

  // =================================================
  // BLUETOOTH COMMANDS
  // =================================================

  if(SerialBT.available()){

    cmd = SerialBT.read();

    Serial.print("Command: ");
    Serial.println(cmd);

    if(cmd == 'F'){
      moveForward();
    }

    else if(cmd == 'B'){
      moveBackward();
    }

    else if(cmd == 'L'){
      turnLeft();
    }

    else if(cmd == 'R'){
      turnRight();
    }

    else if(cmd == 'S'){
      stopMotors();
    }
  }

  // =================================================
  // TERRAIN ASSIST
  // =================================================

  terrainAssist();

  delay(20);
}

// =====================================================
// READ MPU
// =====================================================

void readMPU(){

  int16_t ax, ay, az;

  mpu.getAcceleration(&ax, &ay, &az);

  pitch = atan2(ax,
           sqrt(ay * ay + az * az)) * 180 / PI;

  roll = atan2(ay,
          sqrt(ax * ax + az * az)) * 180 / PI;

  Serial.print("Pitch: ");
  Serial.print(pitch);

  Serial.print(" Roll: ");
  Serial.println(roll);
}

// =====================================================
// TERRAIN ASSIST
// =====================================================

void terrainAssist(){

  // Uphill Boost
  if(pitch > 10){
    baseSpeed = 230;
  }

  // Downhill Slow
  else if(pitch < -10){
    baseSpeed = 130;
  }

  else{
    baseSpeed = 180;
  }

  // Anti Flip
  if(abs(roll) > 35){

    stopMotors();

    Serial.println("ANTI FLIP ACTIVATED");
  }
}

// =====================================================
// MOTOR FUNCTIONS
// =====================================================

void moveForward(){

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  ledcWrite(ENA, baseSpeed);
  ledcWrite(ENB, baseSpeed);
}

void moveBackward(){

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  ledcWrite(ENA, baseSpeed);
  ledcWrite(ENB, baseSpeed);
}

void turnLeft(){

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  ledcWrite(ENA, 150);
  ledcWrite(ENB, 150);
}

void turnRight(){

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  ledcWrite(ENA, 150);
  ledcWrite(ENB, 150);
}

void stopMotors(){

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  ledcWrite(ENA, 0);
  ledcWrite(ENB, 0);
}