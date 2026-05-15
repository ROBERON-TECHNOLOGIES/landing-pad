#include <HX711.h>
#include <SoftwareSerial.h>

/*
  CONNECTION DIAGRAM
  ------------------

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

  HX711 load-cell module:
    HX711 DT / DOUT      -> A0
    HX711 SCK / CLK      -> A1

  LASER RECEIVER MODULE:
    DO                   -> D4
    VCC                  -> 5V
    GND                  -> GND

  HC-08 Bluetooth module:
    HC-08 TX             -> D13
    HC-08 RX             -> D12

  IMPORTANT:
    Laser present      = HIGH
    Laser interrupted  = LOW
*/

// -------- PINS --------
#define EN_PIN    8

#define X_STEP    2
#define X_DIR     5
#define X_LIMIT   9

#define Y_STEP    3
#define Y_DIR     6
#define Y_LIMIT   10

#define HX_DT     A0
#define HX_SCK    A1

// LASER SENSOR ON D4
#define LASER_PIN 4
//Lazer Pin on 
#define LaserPin 11

// Bluetooth
#define BT_TX 13
#define BT_RX 12

SoftwareSerial btSerial(BT_RX, BT_TX);

// -------- SETTINGS --------
int stepDelay = 600;

float WEIGHT_THRESHOLD = 700.0;

const int LASER_CONFIRM_COUNT = 3;

const unsigned long WEIGHT_CHECK_INTERVAL = 100;

// -------- VARIABLES --------
HX711 scale;

bool xRunning = true;
bool yRunning = true;
 

// -------- STEP BOTH MOTORS --------
void stepMotors() {
 

  if (xRunning)
    digitalWrite(X_STEP, HIGH);

  if (yRunning)
    digitalWrite(Y_STEP, HIGH);

  delayMicroseconds(stepDelay);

  if (xRunning)
    digitalWrite(X_STEP, LOW);

  if (yRunning)
    digitalWrite(Y_STEP, LOW);

  delayMicroseconds(stepDelay);
}

// -------- PRINT TO SERIAL + BLUETOOTH --------
void printBoth(const char* msg) {
  Serial.println(msg);
  btSerial.println(msg);
}

void printBoth(float val) {
  Serial.println(val);
  btSerial.println(val);
}

// -------- READ WEIGHT --------
float readWeight() {
  return scale.get_units(3);
}

float readWeightFast() {
  return scale.get_units(1);
}

// -------- HOME BOTH MOTORS --------
void homeBoth() {

  printBoth("Homing...");

  xRunning = true;
  yRunning = true;

  // Move toward home
  digitalWrite(X_DIR, LOW);
  digitalWrite(Y_DIR, LOW);

  while (xRunning || yRunning) {

    // X home
    if (xRunning && digitalRead(X_LIMIT) == HIGH) {
      xRunning = false;
      printBoth("X Homed!");
    }

    // Y home
    if (yRunning && digitalRead(Y_LIMIT) == HIGH) {
      yRunning = false;
      printBoth("Y Homed!");
    }

    stepMotors();
  }

  printBoth("Homing Complete!");

  // Disable motors after homing
  delay(3000);

  digitalWrite(EN_PIN, HIGH);

  printBoth("Motors Disabled");
}

// -------- LASER OBJECT DETECTION --------
bool laserStopDetected() {

  static int laserLowCount = 0;

  // LASER INTERRUPTED = LOW
 
  if (digitalRead(LASER_PIN) == LOW) {

    laserLowCount++;
  }
  else {

    laserLowCount = 0;
  }

  return laserLowCount >= LASER_CONFIRM_COUNT;
}

// -------- SETUP --------
void setup() {

  Serial.begin(9600);

  btSerial.begin(9600);
  //Lazer PIN
  pinMode(LaserPin,OUTPUT);

  // Motor pins
  pinMode(EN_PIN, OUTPUT);

  pinMode(X_STEP, OUTPUT);
  pinMode(X_DIR, OUTPUT);

  pinMode(Y_STEP, OUTPUT);
  pinMode(Y_DIR, OUTPUT);

  // Limit switches
  pinMode(X_LIMIT, INPUT_PULLUP);
  pinMode(Y_LIMIT, INPUT_PULLUP);

  // Laser receiver
  pinMode(LASER_PIN, INPUT);

  // Enable motors
  digitalWrite(EN_PIN, LOW);

  // HX711 setup
  scale.begin(HX_DT, HX_SCK);

  scale.set_scale(100.5);

  // Startup safety
  printBoth("Checking Weight On Startup...");

  while (readWeight() > WEIGHT_THRESHOLD) {

    printBoth("Weight Detected On Startup! Remove It...");
    delay(500);
    
    
  }

  // Home motors
  homeBoth();
}

// -------- MAIN LOOP --------
void loop() {
  digitalWrite(LaserPin,HIGH);

  float weight = readWeight();

  printBoth(weight);

  // No weight
  if (weight < WEIGHT_THRESHOLD) {

    printBoth("Idle - Waiting For Weight...");

    delay(500);

    return;
  }

  // Weight detected
  printBoth("Weight Detected! Moving RIGHT...");

  // Enable motors
  digitalWrite(EN_PIN, LOW);

  // Move forward
  digitalWrite(X_DIR, HIGH);
  digitalWrite(Y_DIR, HIGH);

  xRunning = true;
  yRunning = true;

  bool laserStopped = false;

  unsigned long lastWeightCheck = 0;

  // Movement loop
  while (true) {

    // -------- CHECK WEIGHT --------
    if (millis() - lastWeightCheck >= WEIGHT_CHECK_INTERVAL) {

      weight = readWeightFast();

      Serial.print("Weight Check: ");
      Serial.println(weight);

      btSerial.print("Weight Check: ");
      btSerial.println(weight);

      lastWeightCheck = millis();
      if (weight < WEIGHT_THRESHOLD)
      {
        digitalWrite(LaserPin,LOW);
        delay(10);
      } 
        else
        {
        digitalWrite(LaserPin,HIGH);
        delay(10);
      }

      // Weight removed
      if (weight < WEIGHT_THRESHOLD) {

        printBoth("Weight Removed! Going Home...");
       

        

        homeBoth();

        return;

      }
      
    }

    // -------- CHECK LASER --------
    if (!laserStopped && laserStopDetected()) {

      laserStopped = true;

      printBoth("Laser Beam Interrupted!");

      printBoth("Object Detected!");

      printBoth("Holding Position...");
    }

    // -------- MOVE MOTORS --------
    if (!laserStopped) {

      stepMotors();
    }
    else {

      delay(20);
    }
  }
}
