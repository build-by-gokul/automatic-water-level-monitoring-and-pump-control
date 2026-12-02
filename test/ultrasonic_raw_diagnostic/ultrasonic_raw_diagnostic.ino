// Standalone Raw HC-SR04 Diagnostic Sketch (No Calibration / No Relay)
// Matches current wiring: TRIG = D9, ECHO = D11

#define TRIG_PIN 9
#define ECHO_PIN 11

float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000UL);
  if (duration == 0) {
    return -1.0;
  }
  return (duration * 0.0343f) / 2.0f;
}

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  Serial.println("HC-SR04 RAW DIAGNOSTIC MODE");
}

void loop() {
  float d = readDistance();
  if (d < 0) {
    Serial.println("TIMEOUT / NO ECHO");
  } else {
    Serial.print("Raw Distance (cm): ");
    Serial.println(d, 2);
  }
  delay(250);
}
