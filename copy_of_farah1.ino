#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// -------- FRONT ultrasonic + servo --------
#define TRIG_PIN 12
#define ECHO_PIN 13
#define SERVO_PIN 4

// -------- BACK ultrasonic + servo --------
#define BACK_TRIG A0
#define BACK_ECHO A1
#define BACK_SERVO 9

#define LED_PIN 2
#define BUZZER_PIN 8

// Motor Driver Pins
#define ENA 5
#define IN1 7
#define IN2 3

#define ENB 6
#define IN3 10
#define IN4 11

LiquidCrystal_I2C lcd(0x20, 16, 2);

Servo frontServo;
Servo backServo;

int distance = 999;
int rightDistance = 0;
int leftDistance = 0;

int backRightDistance = 0;
int backLeftDistance = 0;

const int obstacleDistance = 30;

unsigned long previousMillis = 0;
const long interval = 500;

bool handlingObstacle = false;
int servoStage = 0;

bool handlingBack = false;
int backServoStage = 0;

bool alertDone = false;
unsigned long alertTimer = 0;
int alertCount = 0;

bool turning = false;
bool reversing = false;

unsigned long movementStart = 0;
int turnDirection = 0;

bool distancesShown = false;
unsigned long distancesTime = 0;

void setup() {

  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(BACK_TRIG, OUTPUT);
  pinMode(BACK_ECHO, INPUT);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);

  frontServo.attach(SERVO_PIN);
  backServo.attach(BACK_SERVO);

  frontServo.write(90);
  backServo.write(90);

  Wire.begin();

  lcd.init();
  lcd.backlight();
  lcd.print("Moving");
}

// ------------------------------------------------------

void loop() {

  if (!handlingObstacle && !handlingBack && !turning && !reversing) {
    distance = getFrontDistance();
  }

  // -------- FRONT detect --------
  if (!handlingObstacle && !handlingBack && distance <= obstacleDistance) {

    handlingObstacle = true;
    stopMotors();

    lcd.clear();
    lcd.print("Front block");

    alertDone = false;
    alertCount = 0;
    alertTimer = millis();

    servoStage = 1;
    previousMillis = millis();
    distancesShown = false;
  }

  // -------- alert --------
  if ((handlingObstacle || handlingBack) && !alertDone) {

    if (millis() - alertTimer >= 150) {

      alertTimer = millis();

      if (digitalRead(LED_PIN) == LOW) {
        digitalWrite(LED_PIN, HIGH);
        digitalWrite(BUZZER_PIN, HIGH);
      } else {
        digitalWrite(LED_PIN, LOW);
        digitalWrite(BUZZER_PIN, LOW);
        alertCount++;

        if (alertCount >= 3) {
          alertDone = true;
        }
      }
    }
  }

  // ================= FRONT SERVO SCAN =================
  if (handlingObstacle && servoStage > 0 && servoStage < 6) {

    if (millis() - previousMillis >= interval) {

      previousMillis = millis();

      if (servoStage == 1) {
        frontServo.write(30);
        servoStage = 2;
      }
      else if (servoStage == 2) {
        rightDistance = getFrontDistance();
        servoStage = 3;
      }
      else if (servoStage == 3) {
        frontServo.write(150);
        servoStage = 4;
      }
      else if (servoStage == 4) {
        leftDistance = getFrontDistance();
        servoStage = 5;
      }
      else if (servoStage == 5) {
        frontServo.write(90);
        servoStage = 6;
      }
    }
  }

  // -------- FRONT show --------
  if (handlingObstacle && servoStage == 6 && !distancesShown) {

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("R:");
    lcd.print(rightDistance);
    lcd.print(" L:");
    lcd.print(leftDistance);

    distancesShown = true;
    distancesTime = millis();
  }

  // -------- FRONT decide --------
  if (handlingObstacle && servoStage == 6 && alertDone &&
      millis() - distancesTime > 1500 && !turning) {

    if (rightDistance <= obstacleDistance &&
        leftDistance <= obstacleDistance) {

      // switch to BACK system
      handlingObstacle = false;
      handlingBack = true;

      backServoStage = 1;
      previousMillis = millis();
      distancesShown = false;

      lcd.clear();
      lcd.print("Back control");
      return;
    }

    if (rightDistance > leftDistance) turnDirection = 1;
    else turnDirection = 2;

    turning = true;
    movementStart = millis();
  }

  // -------- FRONT turn --------
  if (turning) {

    if (millis() - movementStart < 900) {

      if (turnDirection == 1) turnRight();
      else turnLeft();

    } else {

      stopMotors();

      turning = false;
      handlingObstacle = false;
      servoStage = 0;

      lcd.clear();
      lcd.print("Moving");
    }
  }

  // ================= BACK SERVO SCAN =================
  if (handlingBack && backServoStage > 0 && backServoStage < 6) {

    if (millis() - previousMillis >= interval) {

      previousMillis = millis();

      if (backServoStage == 1) {
        backServo.write(30);
        backServoStage = 2;
      }
      else if (backServoStage == 2) {
        backRightDistance = getBackDistance();
        backServoStage = 3;
      }
      else if (backServoStage == 3) {
        backServo.write(150);
        backServoStage = 4;
      }
      else if (backServoStage == 4) {
        backLeftDistance = getBackDistance();
        backServoStage = 5;
      }
      else if (backServoStage == 5) {
        backServo.write(90);
        backServoStage = 6;
      }
    }
  }

  // -------- BACK show --------
  if (handlingBack && backServoStage == 6 && !distancesShown) {

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("BR:");
    lcd.print(backRightDistance);
    lcd.print(" BL:");
    lcd.print(backLeftDistance);

    distancesShown = true;
    distancesTime = millis();
  }

  // -------- BACK decide --------
  if (handlingBack && backServoStage == 6 && alertDone &&
      millis() - distancesTime > 1500 && !reversing) {

    if (backRightDistance > backLeftDistance)
      turnDirection = 1;
    else
      turnDirection = 2;

    reversing = true;
    movementStart = millis();
  }

  // -------- BACK movement --------
  if (reversing) {

    if (millis() - movementStart < 900) {

      if (turnDirection == 1) backRight();
      else backLeft();

    } else {

      stopMotors();

      reversing = false;
      handlingBack = false;
      backServoStage = 0;

      lcd.clear();
      lcd.print("Moving");
    }
  }

  // -------- normal forward --------
  if (!handlingObstacle && !handlingBack && !turning && !reversing) {
    moveForward();
  }
}

// ================= FUNCTIONS =================

int getFrontDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long d = pulseIn(ECHO_PIN, HIGH, 30000);
  if (d == 0) return 999;
  return d * 0.034 / 2;
}

int getBackDistance() {

  digitalWrite(BACK_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(BACK_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(BACK_TRIG, LOW);

  long d = pulseIn(BACK_ECHO, HIGH, 30000);
  if (d == 0) return 999;
  return d * 0.034 / 2;
}

void moveForward() {

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnRight() {

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnLeft() {

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void backRight() {

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void backLeft() {

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void stopMotors() {

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}