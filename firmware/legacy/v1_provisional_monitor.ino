// ============================================================================
// HISTORICAL REFERENCE ONLY — Superseded by firmware/water_level_controller/
// Issues resolved in later versions:
//   - ECHO moved from D10 to D11; relay control added on D6
//   - Simple mean replaced with sorted trimmed mean
//   - Provisional calibration (1.05094 / 0.6004) overshot at long distances
//   - Tight +/-5 cm range check caused false OUT OF RANGE cutoffs
// ============================================================================

#define TRIG_PIN   9
#define ECHO_PIN   10
#define RED_LED    3
#define YELLOW_LED 4
#define GREEN_LED  5

const float EMPTY_DISTANCE  = 106.0;
const float FULL_DISTANCE   = 24.0;
const float DISTANCE_SCALE  = 1.05094;
const float DISTANCE_OFFSET = 0.6004;
const int NUM_READINGS      = 10;

float readSingleDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000UL);
  if (duration == 0) return -1;
  return duration * 0.0343 / 2.0;
}

float readAverageDistance() {
  float total = 0;
  int validCount = 0;
  for (int i = 0; i < NUM_READINGS; i++) {
    float reading = readSingleDistance();
    if (reading > 0) {
      total += reading;
      validCount++;
    }
    delay(60);
  }
  if (validCount < 7) return -1;
  return total / validCount;
}

void allLedsOff() {
  digitalWrite(RED_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(GREEN_LED, LOW);
}

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  allLedsOff();
  Serial.println("AUTOMATIC WATER LEVEL SYSTEM");
  Serial.println("-----------------------------");
}

void loop() {
  float rawDistance = readAverageDistance();
  if (rawDistance < 0) {
    allLedsOff();
    Serial.println("SENSOR ERROR - NO VALID READING");
    delay(1000);
    return;
  }

  float distance = (rawDistance * DISTANCE_SCALE) + DISTANCE_OFFSET;
  if (distance < FULL_DISTANCE - 5 || distance > EMPTY_DISTANCE + 5) {
    allLedsOff();
    Serial.println("OUT OF RANGE - CHECK SENSOR");
    delay(1000);
    return;
  }

  float level = ((EMPTY_DISTANCE - distance) / (EMPTY_DISTANCE - FULL_DISTANCE)) * 100.0;
  level = constrain(level, 0.0, 100.0);

  allLedsOff();
  if (level <= 30.0) {
    digitalWrite(RED_LED, HIGH);
    Serial.println("LOW WATER");
  } else if (level <= 70.0) {
    digitalWrite(YELLOW_LED, HIGH);
    Serial.println("MEDIUM WATER");
  } else {
    digitalWrite(GREEN_LED, HIGH);
    Serial.println("HIGH WATER");
  }

  Serial.print("Raw Distance: ");
  Serial.print(rawDistance, 2);
  Serial.print(" cm | Corrected Distance: ");
  Serial.print(distance, 2);
  Serial.print(" cm | Water Level: ");
  Serial.print(level, 2);
  Serial.println("%");
  Serial.println("-----------------------------");

  delay(1000);
}
