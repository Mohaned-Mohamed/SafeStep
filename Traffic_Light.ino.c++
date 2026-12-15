// ===== Pins =====
const int CAR_RED = 8;
const int CAR_YELLOW = 9;
const int CAR_GREEN = 10;
const int PED_RED = 11;
const int PED_GREEN = 12;

// ===== Timing (ms) =====
const unsigned long YELLOW_TIME = 2000;
const unsigned long PED_WALK_TIME = 8000;
const unsigned long MIN_GREEN_TIME = 5000;

// ===== States =====
enum State { CARS_GREEN, CARS_YELLOW, CARS_RED, PEOPLE_GREEN };
State state = CARS_GREEN;

unsigned long stateStart = 0;
bool crossingRequested = false;

// دالة يستدعيها الزرار (من كود زميلك)
void requestCrossing() {
  crossingRequested = true;
}

void setState(State newState) {
  state = newState;
  stateStart = millis();

  // نطفي الكل الأول
  digitalWrite(CAR_RED, LOW);
  digitalWrite(CAR_YELLOW, LOW);
  digitalWrite(CAR_GREEN, LOW);
  digitalWrite(PED_RED, LOW);
  digitalWrite(PED_GREEN, LOW);

  switch (state) {
    case CARS_GREEN:
      digitalWrite(CAR_GREEN, HIGH);
      digitalWrite(PED_RED, HIGH);
      break;
    case CARS_YELLOW:
      digitalWrite(CAR_YELLOW, HIGH);
      digitalWrite(PED_RED, HIGH);
      break;
    case CARS_RED:
      digitalWrite(CAR_RED, HIGH);
      digitalWrite(PED_RED, HIGH);
      break;
    case PEOPLE_GREEN:
      digitalWrite(CAR_RED, HIGH);
      digitalWrite(PED_GREEN, HIGH);
      break;
  }
}

void setup() {
  pinMode(CAR_RED, OUTPUT);
  pinMode(CAR_YELLOW, OUTPUT);
  pinMode(CAR_GREEN, OUTPUT);
  pinMode(PED_RED, OUTPUT);
  pinMode(PED_GREEN, OUTPUT);
  setState(CARS_GREEN);
}

void loop() {
  unsigned long elapsed = millis() - stateStart;

  switch (state) {
    case CARS_GREEN:
      if (crossingRequested && elapsed >= MIN_GREEN_TIME) {
        setState(CARS_YELLOW);
      }
      break;

    case CARS_YELLOW:
      if (elapsed >= YELLOW_TIME) {
        setState(CARS_RED);
      }
      break;

    case CARS_RED:
      // هنا زميلك يضيف شرط "الطريق خالي" من الـ Ultrasonic
      setState(PEOPLE_GREEN);
      break;

    case PEOPLE_GREEN:
      if (elapsed >= PED_WALK_TIME) {
        crossingRequested = false;
        setState(CARS_GREEN);
      }
      break;
  }
}