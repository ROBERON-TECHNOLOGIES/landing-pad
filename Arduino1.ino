// Arduino 1 - Receives signal from Arduino 2
// Reads the signal pin from Arduino 2 and processes it

#define SIGNAL_PIN 8  // Connect to Arduino 2's SIGNAL_PIN (pin 8)

void setup() {
  Serial.begin(9600);
  pinMode(SIGNAL_PIN, INPUT);
}

void loop() {
  // Read the signal from Arduino 2
  int signalValue = digitalRead(SIGNAL_PIN);
  
  if (signalValue == HIGH) {
    Serial.println("Signal received from Arduino 2: 1 (Object detected < 40cm)");
  } else {
    Serial.println("Signal received from Arduino 2: 0 (No object detected)");
  }
  
  delay(100);  // Small delay to avoid flooding serial output
}