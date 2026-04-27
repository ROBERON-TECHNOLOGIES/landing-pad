#define SIGNAL_PIN A2

void setup() {
  Serial.begin(9600);
  pinMode(SIGNAL_PIN, INPUT);
}

void loop() {
  Serial.println(digitalRead(SIGNAL_PIN));
  delay(200);
}
