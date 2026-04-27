#include <HX711.h>

/*
  CONNECTION DIAGRAM
  ------------------
  Arduino / CNC shield pins:

  Stepper driver enable:
    EN / ENABLE          -> D8

  X-axis stepper driver:
    X STEP               -> D2
    X DIR                -> D5

  Y-axis stepper driver:
    Y STEP               -> D3
    Y DIR                -> D6

  Limit switches:
    X limit signal       -> D9
    Y limit signal       -> D10
    Limit switch VCC     -> 5V
    Limit switch GND     -> GND

  HX711 load-cell module:
    HX711 DT / DOUT      -> A0
    HX711 SCK / CLK      -> A1
    HX711 VCC            -> 5V
    HX711 GND            -> GND
    Load cell wires      -> HX711 E+, E-, A+, A- as per load-cell color code

  LiDAR / object sensor:
    Sensor signal OUT    -> A2
    Sensor VCC           -> 5V, or sensor-rated supply if different
    Sensor GND           -> Arduino GND

  Important:
    All modules, drivers, and external power supplies must share common GND.
*/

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

  // Wait 3 seconds then disable stepper drivers to prevent motor heating
  delay(3000);
  digitalWrite(EN_PIN, HIGH);
  Serial.println("Motors disabled - idle mode");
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
  digitalWrite(EN_PIN, LOW);  // Enable motors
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
