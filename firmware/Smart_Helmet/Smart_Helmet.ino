// Smart Helmet for blind users - Team FAMS (ISE3231 Sensor Engineering)
// Two HC-SR04 ultrasonic sensors + buzzer + LED on Arduino.
//  - FRONT sensor: obstacle warning (beeps get faster as the obstacle gets closer)
//  - DOWN sensor : drop-off / stairs warning (reading much longer than the calibrated floor)
// Wiring: front TRIG=2 ECHO=3 | down TRIG=4 ECHO=5 | buzzer=8 | LED=9

#include <Arduino.h>

// ---------- pins ----------
const uint8_t PIN_FRONT_TRIG = 2;
const uint8_t PIN_FRONT_ECHO = 3;
const uint8_t PIN_DOWN_TRIG  = 4;
const uint8_t PIN_DOWN_ECHO  = 5;
const uint8_t PIN_BUZZER     = 8;
const uint8_t PIN_LED        = 9;

// ---------- settings ----------
const float         FRONT_CONTINUOUS_CM   = 20.0f;   // closer than this: continuous tone
const float         FRONT_MAX_WARN_CM     = 150.0f;  // farther than this: silent
const float         DOWN_DROP_THRESHOLD_CM = 30.0f;  // floor reading this much longer than baseline = drop-off
const unsigned long ECHO_TIMEOUT_US       = 30000UL; // about 5 m max
const unsigned long SENSOR_MIN_INTERVAL_MS = 60UL;   // gap between readings of the same sensor
const uint8_t       CALIB_SAMPLES         = 10;

enum AlertMode : uint8_t { MODE_IDLE = 0, MODE_FRONT_BEEP, MODE_FRONT_CONTINUOUS, MODE_DOWN_ALARM };

float frontDistanceCm = -1.0f;   // -1 = nothing in range
float downDistanceCm  = 0.0f;    // 9999 = no ground echo (treated as drop-off)
float downBaselineCm  = 0.0f;

unsigned long lastFrontMeasureMs = 0, lastDownMeasureMs = 0, lastDebugMs = 0;
AlertMode currentMode = MODE_IDLE;

bool frontBeepOn = false;
unsigned long frontPhaseStartMs = 0;
bool downHighTone = false;
unsigned long downToneSwitchMs = 0;
bool buzzerActive = false;
int currentToneHz = 0;

// HC-SR04: distance(cm) = echo time(us) / 58. Returns -1 on timeout.
float measureDistanceCm(uint8_t trigPin, uint8_t echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  unsigned long duration = pulseIn(echoPin, HIGH, ECHO_TIMEOUT_US);
  if (duration == 0) return -1.0f;
  return (float)duration / 58.0f;
}

const __FlashStringHelper* modeToText(AlertMode m) {
  switch (m) {
    case MODE_IDLE:             return F("IDLE");
    case MODE_FRONT_BEEP:       return F("FRONT_BEEP");
    case MODE_FRONT_CONTINUOUS: return F("FRONT_CONTINUOUS");
    case MODE_DOWN_ALARM:       return F("DOWN_ALARM");
  }
  return F("UNKNOWN");
}

void setBuzzerTone(int hz) {
  if (buzzerActive && currentToneHz == hz) return;
  tone(PIN_BUZZER, hz);
  buzzerActive = true;
  currentToneHz = hz;
}

void stopBuzzer() {
  if (!buzzerActive) return;
  noTone(PIN_BUZZER);
  buzzerActive = false;
  currentToneHz = 0;
}

void updateMeasurements(unsigned long nowMs) {
  if (nowMs - lastFrontMeasureMs >= SENSOR_MIN_INTERVAL_MS) {
    frontDistanceCm = measureDistanceCm(PIN_FRONT_TRIG, PIN_FRONT_ECHO);  // -1 = nothing in range
    lastFrontMeasureMs = nowMs;
  }
  if (nowMs - lastDownMeasureMs >= SENSOR_MIN_INTERVAL_MS) {
    float d = measureDistanceCm(PIN_DOWN_TRIG, PIN_DOWN_ECHO);
    downDistanceCm = (d > 0.0f) ? d : 9999.0f;   // no ground echo = drop-off
    lastDownMeasureMs = nowMs;
  }
}

void updateMode() {
  bool downAlert = (downBaselineCm > 0.0f && (downDistanceCm - downBaselineCm) >= DOWN_DROP_THRESHOLD_CM);
  if (downAlert) { currentMode = MODE_DOWN_ALARM; return; }               // highest priority

  if (frontDistanceCm > 0.0f && frontDistanceCm < FRONT_CONTINUOUS_CM) { currentMode = MODE_FRONT_CONTINUOUS; return; }
  if (frontDistanceCm >= FRONT_CONTINUOUS_CM && frontDistanceCm <= FRONT_MAX_WARN_CM) { currentMode = MODE_FRONT_BEEP; return; }
  currentMode = MODE_IDLE;
}

void updateOutputs(unsigned long nowMs) {
  switch (currentMode) {
    case MODE_DOWN_ALARM: {
      if (nowMs - downToneSwitchMs >= 180) { downToneSwitchMs = nowMs; downHighTone = !downHighTone; }
      setBuzzerTone(downHighTone ? 1900 : 1200);          // two alternating tones
      digitalWrite(PIN_LED, (nowMs / 120) % 2);           // fast blink
      break;
    }
    case MODE_FRONT_CONTINUOUS: {
      setBuzzerTone(2200);
      digitalWrite(PIN_LED, HIGH);
      break;
    }
    case MODE_FRONT_BEEP: {
      // distance 20..150 cm -> beep interval 120..1000 ms (closer = faster)
      float d = frontDistanceCm;
      if (d < FRONT_CONTINUOUS_CM) d = FRONT_CONTINUOUS_CM;
      if (d > FRONT_MAX_WARN_CM)   d = FRONT_MAX_WARN_CM;
      unsigned long intervalMs = map((long)(d * 10), (long)(FRONT_CONTINUOUS_CM * 10), (long)(FRONT_MAX_WARN_CM * 10), 120, 1000);
      unsigned long onMs = intervalMs / 3;
      if (onMs < 50) onMs = 50;

      unsigned long phaseElapsed = nowMs - frontPhaseStartMs;
      if (!frontBeepOn) {
        if (phaseElapsed >= (intervalMs - onMs)) { frontBeepOn = true;  frontPhaseStartMs = nowMs; }
      } else {
        if (phaseElapsed >= onMs)               { frontBeepOn = false; frontPhaseStartMs = nowMs; }
      }
      if (frontBeepOn) { setBuzzerTone(2000); digitalWrite(PIN_LED, HIGH); }
      else             { stopBuzzer();        digitalWrite(PIN_LED, LOW);  }
      break;
    }
    case MODE_IDLE:
    default:
      stopBuzzer();
      digitalWrite(PIN_LED, LOW);
      break;
  }
}

void printDebug(unsigned long nowMs) {
  if (nowMs - lastDebugMs < 250) return;
  lastDebugMs = nowMs;
  Serial.print(F("Front(cm): "));
  if (frontDistanceCm > 0.0f) Serial.print(frontDistanceCm, 1); else Serial.print(F("n/a"));
  Serial.print(F(" | Down(cm): "));
  if (downDistanceCm < 9000.0f) Serial.print(downDistanceCm, 1); else Serial.print(F("no echo"));
  Serial.print(F(" | Baseline(cm): "));
  Serial.print(downBaselineCm, 1);
  Serial.print(F(" | Mode: "));
  Serial.println(modeToText(currentMode));
}

// Average CALIB_SAMPLES floor readings at startup. Keep the helmet still and level.
void calibrateDownBaseline() {
  Serial.println(F("Calibrating floor distance... keep the helmet steady."));
  uint8_t got = 0;
  float sum = 0.0f;
  while (got < CALIB_SAMPLES) {
    float d = measureDistanceCm(PIN_DOWN_TRIG, PIN_DOWN_ECHO);
    if (d > 0.0f) { sum += d; got++; }
    delay(80);
  }
  downBaselineCm = sum / CALIB_SAMPLES;
  Serial.print(F("Baseline: "));
  Serial.print(downBaselineCm, 1);
  Serial.println(F(" cm"));
}

void setup() {
  pinMode(PIN_FRONT_TRIG, OUTPUT);
  pinMode(PIN_FRONT_ECHO, INPUT);
  pinMode(PIN_DOWN_TRIG, OUTPUT);
  pinMode(PIN_DOWN_ECHO, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED, OUTPUT);

  digitalWrite(PIN_FRONT_TRIG, LOW);
  digitalWrite(PIN_DOWN_TRIG, LOW);
  digitalWrite(PIN_LED, LOW);

  Serial.begin(115200);
  Serial.println(F("\nSmart Helmet starting..."));

  calibrateDownBaseline();
  tone(PIN_BUZZER, 1500, 200);   // ready beep
  delay(300);

  unsigned long now = millis();
  lastFrontMeasureMs = now;
  lastDownMeasureMs  = now;
  frontPhaseStartMs  = now;
  downToneSwitchMs   = now;
}

void loop() {
  unsigned long now = millis();
  updateMeasurements(now);
  updateMode();
  updateOutputs(now);
  printDebug(now);
}
