#include <SoftwareSerial.h>

SoftwareSerial lidar(4, 7);
byte frame[9];

#define SIGNAL_PIN 8

void setup() {
  Serial.begin(9600);
  lidar.begin(115200);
  pinMode(SIGNAL_PIN, OUTPUT);
  digitalWrite(SIGNAL_PIN, LOW);
}

void loop() {
  if (lidar.available() >= 9) {
    if (lidar.read() == 0x59) {
      if (lidar.read() == 0x59) {

        for (int i = 0; i < 7; i++) {
          frame[i] = lidar.read();
        }

        int distance = frame[0] + frame[1] * 256;

        if (distance > 0) {
          if (distance < 40) {
            digitalWrite(SIGNAL_PIN, HIGH);
            Serial.println("Arduino 1 will see: 1");
          } else {
            digitalWrite(SIGNAL_PIN, LOW);
            Serial.println("Arduino 1 will see: 0");
          }
        }

      }
    }
  }
}