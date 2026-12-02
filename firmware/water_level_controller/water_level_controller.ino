// ============================================================================
// Automatic Water Level Monitoring & Pump Control (Arduino Uno + HC-SR04)
// Tank Geometry (Physically Verified - Do Not Alter):
//   Full / Overfill mark : 24.0 cm from sensor
//   Low-water mark       : 106.0 cm from sensor
//   Usable water height  : 82.0 cm
// ============================================================================

#define TRIG_PIN   9
#define ECHO_PIN   11
#define RED_LED    3   // Low Water (0% - 30%)
#define YELLOW_LED 4   // Medium Water (31% - 79%)
#define GREEN_LED  5   // High Water (80% - 90% Solid | 91% - 100% 1s Blink | >100% 200ms Blink)
#define RELAY_PIN  6   // Drives pilot relay -> 3-phase contactor coil

// Set true for standard Active-LOW relay boards, false for Active-HIGH
const bool RELAY_ACTIVE_LOW = true;
const int RELAY_ON_STATE    = RELAY_ACTIVE_LOW ? LOW : HIGH;
const int RELAY_OFF_STATE   = RELAY_ACTIVE_LOW ? HIGH : LOW;

// Confirmed tank dimensions (cm)
const float EMPTY_DISTANCE = 106.0;
const float FULL_DISTANCE  = 24.0;
const float USABLE_HEIGHT  = EMPTY_DISTANCE - FULL_DISTANCE; // 82.0 cm

// Physical HC-SR04 sanity limits (cm)
const float SENSOR_MIN_CM = 4.0;
const float SENSOR_MAX_CM = 300.0;

// ----------------------------------------------------------------------------
// CALIBRATION COEFFICIENTS
// ----------------------------------------------------------------------------
const float DISTANCE_SCALE  = 1.0481;
const float DISTANCE_OFFSET = 1.0200;

// Faster filtering (~0.45 s total loop time instead of ~1.3 s)
const int NUM_SAMPLES       = 7;
const int MIN_VALID_SAMPLES = 5;
const int TRIM_COUNT        = 1; // Drop 1 lowest and 1 highest reading
const unsigned long ECHO_TIMEOUT_US = 30000UL;

// LED hysteresis deadband (%)
const float LED_HYSTERESIS = 2.0;

// Pump control thresholds (%)
// Cycle: Low or <= 90% -> Motor ON until Full -> Motor OFF -> drains to <= 90% -> Motor ON
const float PUMP_START_PERCENT    = 90.0; // Turn pump ON at or below 90% (~32.2 cm)
const float PUMP_STOP_PERCENT     = 99.0; // Turn pump OFF at Full (~24.8 cm)
const float OVERFILL_THRESHOLD_CM = FULL_DISTANCE - 1.0; // 23.0 cm hard stop

// Cooldown after pump stops:
// Use 3000UL (3 sec) for fast bench testing;
// Change to 60000UL - 180000UL (1 - 3 min) for real 3-phase motor protection.
const unsigned long MIN_PUMP_OFF_MS = 3000UL;
bool pumpWaitingCooldown = false;

// Blink intervals (ms)
const unsigned long BLINK_NEAR_FULL_MS = 1000UL; // 91-100%
const unsigned long BLINK_OVERFILL_MS  = 200UL;  // Above 100%
const unsigned long BLINK_ERROR_MS     = 500UL;  // Sensor Failure
unsigned long lastBlinkTime = 0;

enum WaterState {
  STATE_UNKNOWN,
  STATE_LOW,          // 0-30% -> Red Solid
  STATE_MEDIUM,       // 31-79% -> Yellow Solid
  STATE_HIGH,         // 80-90% -> Green Solid
  STATE_NEAR_FULL,    // 91-100% -> Green Blink (1000 ms)
  STATE_OVERFILL,     // Above 100% -> Green Fast Blink (200 ms)
  STATE_SENSOR_ERROR  // Error -> Red Blink (500 ms)
};

WaterState currentState = STATE_UNKNOWN;
bool blinkState = false;
bool pumpRunning = false;
bool pumpHasStoppedBefore = false;
unsigned long lastPumpStopTime = 0;
int consecutiveErrors = 0;
const int MAX_ALLOWED_ERRORS = 4;

void waitAndBlink(unsigned long ms);

// Safely control the pilot relay
void setPump(bool turnOn) {
  if (turnOn && !pumpRunning) {
    digitalWrite(RELAY_PIN, RELAY_ON_STATE);
    pumpRunning = true;
  } else if (!turnOn && pumpRunning) {
    digitalWrite(RELAY_PIN, RELAY_OFF_STATE);
    pumpRunning = false;
    pumpHasStoppedBefore = true;
    lastPumpStopTime = millis();
  } else if (!turnOn) {
    // Ensure output stays firmly OFF
    digitalWrite(RELAY_PIN, RELAY_OFF_STATE);
  }
}

float readSingleDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, ECHO_TIMEOUT_US);
  if (duration == 0) {
    return -1.0;
  }

  float cm = (duration * 0.0343f) / 2.0f;
  if (cm < SENSOR_MIN_CM || cm > SENSOR_MAX_CM) {
    return -1.0;
  }
  return cm;
}

float readFilteredRawDistance() {
  float samples[NUM_SAMPLES];
  int validCount = 0;

  for (int i = 0; i < NUM_SAMPLES; i++) {
    float r = readSingleDistance();
    if (r > 0.0) {
      samples[validCount++] = r;
    }
    waitAndBlink(45); // Keeps LED blinking smooth while echoes clear
  }

  if (validCount < MIN_VALID_SAMPLES) {
    return -1.0;
  }

  for (int i = 1; i < validCount; i++) {
    float key = samples[i];
    int j = i - 1;
    while (j >= 0 && samples[j] > key) {
      samples[j + 1] = samples[j];
      j--;
    }
    samples[j + 1] = key;
  }

  float sum = 0.0;
  int count = 0;
  for (int i = TRIM_COUNT; i < validCount - TRIM_COUNT; i++) {
    sum += samples[i];
    count++;
  }
  return (count > 0) ? (sum / count) : -1.0;
}

void allLedsOff() {
  digitalWrite(RED_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(GREEN_LED, LOW);
}

WaterState determineWaterState(float correctedDistance, float levelPercent) {
  // Above 100% (Overfill)
  if (correctedDistance <= OVERFILL_THRESHOLD_CM) {
    return STATE_OVERFILL;
  }
  if (currentState == STATE_OVERFILL && correctedDistance < FULL_DISTANCE) {
    return STATE_OVERFILL;
  }

  // Direct assignment on startup / recovery
  if (currentState == STATE_UNKNOWN || currentState == STATE_SENSOR_ERROR || currentState == STATE_OVERFILL) {
    if (levelPercent <= 30.0) return STATE_LOW;
    if (levelPercent < 80.0)  return STATE_MEDIUM;
    if (levelPercent <= 90.0) return STATE_HIGH;
    return STATE_NEAR_FULL;
  }

  // Transitions with natural 1% anti-flicker gap at borders
  switch (currentState) {
    case STATE_LOW:
      if (levelPercent >= 91.0) return STATE_NEAR_FULL;
      if (levelPercent >= 80.0) return STATE_HIGH;
      if (levelPercent > 31.0)  return STATE_MEDIUM;
      return STATE_LOW;

    case STATE_MEDIUM:
      if (levelPercent <= 30.0) return STATE_LOW;
      if (levelPercent >= 91.0) return STATE_NEAR_FULL;
      if (levelPercent >= 80.0) return STATE_HIGH;
      return STATE_MEDIUM;

    case STATE_HIGH:
      if (levelPercent <= 30.0) return STATE_LOW;
      if (levelPercent <= 79.0) return STATE_MEDIUM;
      if (levelPercent >= 91.0) return STATE_NEAR_FULL;
      return STATE_HIGH;

    case STATE_NEAR_FULL:
      if (levelPercent <= 30.0) return STATE_LOW;
      if (levelPercent <= 79.0) return STATE_MEDIUM;
      if (levelPercent <= 90.0) return STATE_HIGH;
      return STATE_NEAR_FULL;

    default:
      return STATE_LOW;
  }
}

void serviceLeds() {
  static WaterState lastLedState = STATE_UNKNOWN;
  unsigned long now = millis();

  if (currentState != lastLedState) {
    lastLedState = currentState;
    allLedsOff();
    blinkState = true;
    lastBlinkTime = now;

    if (currentState == STATE_LOW || currentState == STATE_SENSOR_ERROR) {
      digitalWrite(RED_LED, HIGH);
    } else if (currentState == STATE_MEDIUM) {
      digitalWrite(YELLOW_LED, HIGH);
    } else if (currentState == STATE_HIGH || currentState == STATE_NEAR_FULL || currentState == STATE_OVERFILL) {
      digitalWrite(GREEN_LED, HIGH);
    }
    return;
  }

  if (currentState == STATE_NEAR_FULL && now - lastBlinkTime >= BLINK_NEAR_FULL_MS) {
    lastBlinkTime = now;
    blinkState = !blinkState;
    digitalWrite(GREEN_LED, blinkState ? HIGH : LOW);
  } else if (currentState == STATE_OVERFILL && now - lastBlinkTime >= BLINK_OVERFILL_MS) {
    lastBlinkTime = now;
    blinkState = !blinkState;
    digitalWrite(GREEN_LED, blinkState ? HIGH : LOW);
  } else if (currentState == STATE_SENSOR_ERROR && now - lastBlinkTime >= BLINK_ERROR_MS) {
    lastBlinkTime = now;
    blinkState = !blinkState;
    digitalWrite(RED_LED, blinkState ? HIGH : LOW);
  }
}

void waitAndBlink(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    serviceLeds();
  }
}

void updatePumpControl(float correctedDistance, float levelPercent) {
  pumpWaitingCooldown = false;

  // Hard stop at overfill or >= 99%
  if (correctedDistance <= OVERFILL_THRESHOLD_CM || levelPercent >= PUMP_STOP_PERCENT) {
    setPump(false);
    return;
  }

  // Restart once level drops to <= PUMP_START_PERCENT (90%)
  if (!pumpRunning && levelPercent <= PUMP_START_PERCENT) {
    bool cooldownElapsed = !pumpHasStoppedBefore || (millis() - lastPumpStopTime >= MIN_PUMP_OFF_MS);
    if (cooldownElapsed) {
      setPump(true);
    } else {
      pumpWaitingCooldown = true;
    }
  }
}

void setup() {
  Serial.begin(9600);

  // Prevent relay click on boot: set OFF state before setting pin as OUTPUT
  digitalWrite(RELAY_PIN, RELAY_OFF_STATE);
  pinMode(RELAY_PIN, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);

  allLedsOff();

  Serial.println("==========================================");
  Serial.println("  AUTOMATIC WATER LEVEL & PUMP CONTROLLER ");
  Serial.println("==========================================");
}

void loop() {
  float rawDistance = readFilteredRawDistance();

  if (rawDistance < 0.0) {
    consecutiveErrors++;
    if (consecutiveErrors >= MAX_ALLOWED_ERRORS) {
      setPump(false);
      currentState = STATE_SENSOR_ERROR;
      serviceLeds();
      Serial.println("ERROR: Sensor failed -> PUMP FORCED OFF");
    }
    waitAndBlink(100);
    return;
  }

  consecutiveErrors = 0;

  float correctedDistance = (rawDistance * DISTANCE_SCALE) + DISTANCE_OFFSET;
  float rawPercent = ((EMPTY_DISTANCE - correctedDistance) / USABLE_HEIGHT) * 100.0;
  float displayPercent = constrain(rawPercent, 0.0, 100.0);

  currentState = determineWaterState(correctedDistance, displayPercent);
  serviceLeds();
  updatePumpControl(correctedDistance, displayPercent);

  Serial.print("Raw: ");
  Serial.print(rawDistance, 2);
  Serial.print(" cm | Corrected: ");
  Serial.print(correctedDistance, 2);
  Serial.print(" cm | Level: ");
  Serial.print(displayPercent, 1);
  Serial.print("% | Pump: ");
  if (pumpRunning) {
    Serial.print("ON  ");
  } else if (pumpWaitingCooldown) {
    Serial.print("WAIT");
  } else {
    Serial.print("OFF ");
  }
  Serial.print(" | Status: ");

  switch (currentState) {
    case STATE_LOW:
      Serial.println(correctedDistance > EMPTY_DISTANCE ? "LOW (BELOW 0%)" : "LOW WATER");
      break;
    case STATE_MEDIUM:
      Serial.println("MEDIUM WATER");
      break;
    case STATE_HIGH:
      Serial.println("HIGH WATER");
      break;
    case STATE_NEAR_FULL:
      Serial.println("NEAR FULL (91-100%)");
      break;
    case STATE_OVERFILL:
      Serial.println("OVERFILL WARNING!");
      break;
    default:
      Serial.println("UNKNOWN");
      break;
  }

  waitAndBlink(100);
}
