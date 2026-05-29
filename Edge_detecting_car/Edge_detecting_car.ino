#include "BluetoothSerial.h"

BluetoothSerial SerialBT;

// IR Sensors
#define IR_LEFT 34
#define IR_RIGHT 35

// Motor Pins
#define IN1 14
#define IN2 27
#define IN3 26
#define IN4 25

char command;
bool autoMode = false;

void setup() {

  Serial.begin(115200);

  SerialBT.begin("EdgeCar");

  pinMode(IR_LEFT, INPUT);
  pinMode(IR_RIGHT, INPUT);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  stopMotors();

  Serial.println("Bluetooth Started");
}

void loop() {

  // Bluetooth command received
  if (SerialBT.available()) {

    command = SerialBT.read();

    Serial.println(command);

    // MODE SWITCHING
    if(command == 'A')
    {
      autoMode = true;
      stopMotors();
    }

    if(command == 'M')
    {
      autoMode = false;
      stopMotors();
    }

    // MANUAL MODE
    if(!autoMode)
    {
      if(command == 'F')
      moveForward();

      else if(command == 'B')
      moveBackward();

      else if(command == 'L')
      turnLeft();

      else if(command == 'R')
      turnRight();

      else if(command == 'S')
      stopMotors();
    }
  }

  // AUTO MODE
  if(autoMode)
  {
    autoDrive();
  }
}

void autoDrive()
{
  int leftSensor = digitalRead(IR_LEFT);
  int rightSensor = digitalRead(IR_RIGHT);

  // Safe floor
  if(leftSensor == LOW && rightSensor == LOW)
  {
    moveForward();
  }

  // Edge detected
  else
  {
    stopMotors();
    delay(200);

    moveBackward();
    delay(500);

    turnRight();
    delay(400);

    stopMotors();
  }
}

// FORWARD
void moveForward()
{
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

// BACKWARD
void moveBackward()
{
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

// LEFT
void turnLeft()
{
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

// RIGHT
void turnRight()
{
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

// STOP
void stopMotors()
{
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}