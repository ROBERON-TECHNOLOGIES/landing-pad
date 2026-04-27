#include <HX711.h>

// -------- PINS --------
#define EN_PIN   8
#define X_STEP   2
#define X_DIR    5
#define X_LIMIT  9
#define Y_STEP   3
#define Y_DIR    6
#define Y_LIMIT  10
#define HX_DT    A0
#define HX_SCK   A1
#define LIDAR_PIN A2

// -------- SETTINGS --------
int stepDelay = 600;
float WEIGHT_THRESHOLD = 700.0;
const int LIDAR_CONFIRM_COUNT = 3;
const unsigned long WEIGHT_CHECK_INTERVAL = 100;

HX711 scale;
bool xRunning = true;
bool yRunning = true;

// -------- STEP BOTH MOTORS --------
void stepMotors() {
  if (xRunning) digitalWrite(X_STEP, HIGH);
  if (yRunning) digitalWrite(Y_STEP, HIGH);
  delayMicroseconds(stepDelay);
  if (xRunning) digitalWrite(X_STEP, LOW);
  if (yRunning) digitalWrite(Y_STEP, LOW);
  delayMicroseconds(stepDelay);
}

// -------- HOME BOTH MOTORS --------
void homeBoth() {
  Serial.println("Homing...");
  xRunning = true;
  yRunning = true;
  digitalWrite(X_DIR, LOW);
  digitalWrite(Y_DIR, LOW);

  while (xRunning || yRunning) {
    if (xRunning && digitalRead(X_LIMIT) == HIGH) {
      xRunning = false;
      Serial.println("X homed!");
    }
    if (yRunning && digitalRead(Y_LIMIT) == HIGH) {
      yRunning = false;
      Serial.println("Y homed!");
    }
    stepMotors();
  }
  Serial.println("Homing complete!");
}

// -------- READ WEIGHT --------
float readWeight() {
  return scale.get_units(3);
}

float readWeightFast() {
  return scale.get_units(1);
}

// -------- READ LIDAR STOP SIGNAL --------
bool lidarStopDetected() {
  static int lidarHighCount = 0;

  if (digitalRead(LIDAR_PIN) == HIGH) {
    lidarHighCount++;
  } else {
    lidarHighCount = 0;
  }

  return lidarHighCount >= LIDAR_CONFIRM_COUNT;
}

// -------- SETUP --------
void setup() {
  Serial.begin(9600);

  pinMode(EN_PIN, OUTPUT);
  pinMode(X_STEP, OUTPUT);
  pinMode(X_DIR, OUTPUT);
  pinMode(X_LIMIT, INPUT_PULLUP);
  pinMode(Y_STEP, OUTPUT);
  pinMode(Y_DIR, OUTPUT);
  pinMode(Y_LIMIT, INPUT_PULLUP);
  pinMode(LIDAR_PIN, INPUT);

  digitalWrite(EN_PIN, LOW);

  scale.begin(HX_DT, HX_SCK);
  scale.set_scale(100.5);

  Serial.println("Checking weight on startup...");
  while (readWeight() > WEIGHT_THRESHOLD) {
    Serial.println("Weight detected on startup! Remove it...");
    delay(500);
  }

  homeBoth();
}

// -------- MAIN LOOP --------
void loop() {
  float weight = readWeight();
  Serial.println(weight);

  if (weight < WEIGHT_THRESHOLD) {
    Serial.println("Idle - waiting for weight...");
    return;
  }

  // WEIGHT DETECTED - move RIGHT
  Serial.println("Weight detected! Moving RIGHT...");
  digitalWrite(X_DIR, HIGH);
  digitalWrite(Y_DIR, HIGH);
  xRunning = true;
  yRunning = true;

  bool lidarStopped = false;
  unsigned long lastWeightCheck = 0;

  while (true) {
    // Check weight frequently so removal sends the rod home quickly.
    if (millis() - lastWeightCheck >= WEIGHT_CHECK_INTERVAL) {
      weight = readWeightFast();
      Serial.print("Weight check: ");
      Serial.println(weight);
      lastWeightCheck = millis();

      if (weight < WEIGHT_THRESHOLD) {
        Serial.println("Weight removed! Going home...");
        homeBoth();
        return;
      }
    }

    if (!lidarStopped && lidarStopDetected()) {
      lidarStopped = true;
      Serial.println("Lidar stop detected! Holding position...");
    }

    if (!lidarStopped) {
      stepMotors();
    } else {
      delay(20);
    }
  }
}
