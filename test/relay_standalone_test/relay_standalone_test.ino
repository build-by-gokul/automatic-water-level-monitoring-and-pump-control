// Independent Active-LOW Relay Switching Verification Sketch
// Disconnect all AC / motor loads before running this bench test.

#define RELAY_PIN 6

const int RELAY_ON  = LOW;
const int RELAY_OFF = HIGH;

void setup() {
  Serial.begin(9600);
  digitalWrite(RELAY_PIN, RELAY_OFF);
  pinMode(RELAY_PIN, OUTPUT);
  Serial.println("STANDALONE RELAY TEST (3s INTERVAL)");
}

void loop() {
  digitalWrite(RELAY_PIN, RELAY_ON);
  Serial.println("RELAY: ON (LOW)");
  delay(3000);

  digitalWrite(RELAY_PIN, RELAY_OFF);
  Serial.println("RELAY: OFF (HIGH)");
  delay(3000);
}
