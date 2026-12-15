// SafeStep - Phase 1 + Phase 2 | Arduino Uno
// Educational prototype, not for public-road deployment.
// Phase 1: original LED pins, state machine and timing preserved.
const int CAR_RED = 8;
const int CAR_YELLOW = 9;
const int CAR_GREEN = 10;
const int PED_RED = 11;
const int PED_GREEN = 12;
const unsigned long YELLOW_TIME = 2000;
const unsigned long PED_WALK_TIME = 8000;
const unsigned long MIN_GREEN_TIME = 5000;

enum State { CARS_GREEN, CARS_YELLOW, CARS_RED, PEOPLE_GREEN };
State state = CARS_GREEN;
unsigned long stateStart = 0;
bool crossingRequested = false;

// Phase 2: button and ultrasonic sensor.
const int BUTTON_PIN = 2;
const int TRIG_PIN = 3;
const int ECHO_PIN = 4;
const unsigned long DEBOUNCE_MS = 30;
const unsigned long PING_INTERVAL_MS = 60;
const unsigned long ECHO_TIMEOUT_US = 25000;
const unsigned long US_PER_CM = 58;
const unsigned long OBSTACLE_CM = 20;
const unsigned long MAX_RANGE_CM = 400;
int lastReading = HIGH;
int stableButton = HIGH;
unsigned long lastButtonChange = 0;
unsigned long lastPing = 0;
bool hasPing = false;
bool roadClear = false;
int lastRoadStatus = -1;

void requestCrossing() {
  crossingRequested = true;
  Serial.println("CROSSING REQUESTED");
}

void updateButton() {
  int reading = digitalRead(BUTTON_PIN);
  unsigned long now = millis();
  if (reading != lastReading) {
    lastReading = reading;
    lastButtonChange = now;
  }
  if (reading != stableButton && now - lastButtonChange >= DEBOUNCE_MS) {
    stableButton = reading;
    // Accept only a fresh press, not a held button.
    if (stableButton == LOW && state != PEOPLE_GREEN && !crossingRequested) {
      requestCrossing();
    }
  }
}

// Returns true only when a fresh valid echo is beyond the threshold.
// Pings occur no faster than 60 ms; pulseIn has a 25 ms timeout.
bool checkRoad() {
  unsigned long now = millis();
  if (hasPing && now - lastPing < PING_INTERVAL_MS) return false;
  hasPing = true;
  lastPing = now;
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long echoUs = pulseIn(ECHO_PIN, HIGH, ECHO_TIMEOUT_US);
  roadClear = echoUs > OBSTACLE_CM * US_PER_CM &&
              echoUs <= MAX_RANGE_CM * US_PER_CM;
  int status = echoUs == 0 || echoUs > MAX_RANGE_CM * US_PER_CM ? 0 : (roadClear ? 2 : 1);
  if (status != lastRoadStatus) {
    lastRoadStatus = status;
    if (status == 0) Serial.println("CROSSING BLOCKED - INVALID ECHO");
    else {
      Serial.print("Distance (cm): ");
      Serial.println(echoUs / 58.0, 1);
      if (roadClear) Serial.println("ROAD CLEAR");
      else Serial.println("CROSSING BLOCKED");
    }
  }
  return roadClear;
}

void setState(State newState) {
  state = newState;
  stateStart = millis();
  digitalWrite(CAR_RED, LOW);
  digitalWrite(CAR_YELLOW, LOW);
  digitalWrite(CAR_GREEN, LOW);
  digitalWrite(PED_RED, LOW);
  digitalWrite(PED_GREEN, LOW);
  switch (state) {
    case CARS_GREEN:
      digitalWrite(CAR_GREEN, HIGH);
      digitalWrite(PED_RED, HIGH);
      Serial.println("CARS GREEN / PEOPLE RED");
      break;
    case CARS_YELLOW:
      digitalWrite(CAR_YELLOW, HIGH);
      digitalWrite(PED_RED, HIGH);
      Serial.println("CARS YELLOW / PEOPLE RED");
      break;
    case CARS_RED:
      digitalWrite(CAR_RED, HIGH);
      digitalWrite(PED_RED, HIGH);
      roadClear = false;
      hasPing = false;
      lastRoadStatus = -1;
      Serial.println("CARS RED / CHECKING ROAD");
      break;
    case PEOPLE_GREEN:
      digitalWrite(CAR_RED, HIGH);
      digitalWrite(PED_GREEN, HIGH);
      Serial.println("PEOPLE GREEN / WALK");
      break;
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(CAR_RED, OUTPUT);
  pinMode(CAR_YELLOW, OUTPUT);
  pinMode(CAR_GREEN, OUTPUT);
  pinMode(PED_RED, OUTPUT);
  pinMode(PED_GREEN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);
  setState(CARS_GREEN);
}

void loop() {
  updateButton();
  unsigned long elapsed = millis() - stateStart;
  switch (state) {
    case CARS_GREEN:
      if (crossingRequested && elapsed >= MIN_GREEN_TIME) setState(CARS_YELLOW);
      break;
    case CARS_YELLOW:
      if (elapsed >= YELLOW_TIME) setState(CARS_RED);
      break;
    case CARS_RED:
      if (crossingRequested && checkRoad()) setState(PEOPLE_GREEN);
      break;
    case PEOPLE_GREEN:
      // Do not interrupt a crossing already started with a new obstacle reading.
      if (elapsed >= PED_WALK_TIME) {
        crossingRequested = false;
        roadClear = false;
        setState(CARS_GREEN);
      }
      break;
  }
}
