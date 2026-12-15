
#include <Wire.h>
#include <BH1750.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Pin definitions
const int BUTTON_PIN = 2;
const int TRIG_PIN = 3;
const int ECHO_PIN = 4;

const int CAR_RED = 5;
const int CAR_YELLOW = 6;
const int CAR_GREEN = 7;

const int PED_RED = 8;
const int PED_GREEN = 9;

const int BUZZER_PIN = 10;
const int STREET_LIGHT = 11;

// Sensors and display
BH1750 lightMeter;
Adafruit_SSD1306 display(128, 64, &Wire, -1);

bool lightReady = false;
bool displayReady = false;

const float OBSTACLE_DISTANCE = 30.0;
const float DARK_LEVEL = 50.0;

const unsigned long YELLOW_TIME = 2000;
const unsigned long CROSSING_TIME = 8000;
const unsigned long ALL_RED_TIME = 1000;

enum State {
  CARS_GO,
  CARS_WARNING,
  WAIT_FOR_CLEAR,
  PEDESTRIANS_GO,
  ALL_STOP
};

State state = CARS_GO;
unsigned long stateStart = 0;
unsigned long lastDisplayUpdate = 0;

// Read distance in cm.
// A zero reading is treated as unknown, not as a clear path.
float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration =
    pulseIn(ECHO_PIN, HIGH, 30000UL);

  if (duration == 0) return 0;

  return duration * 0.0343 / 2.0;
}

bool pathIsClear() {
  float distance = readDistance();

  return distance > OBSTACLE_DISTANCE;
}

void setCars(bool red, bool yellow, bool green) {
  digitalWrite(CAR_RED, red);
  digitalWrite(CAR_YELLOW, yellow);
  digitalWrite(CAR_GREEN, green);
}

void setPedestrians(bool red, bool green) {
  digitalWrite(PED_RED, red);
  digitalWrite(PED_GREEN, green);
}

void enterState(State newState) {
  state = newState;
  stateStart = millis();
}

void updateDisplay(float lux, float distance) {
  if (!displayReady) return;

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);

  display.println("SafeStep System");

  display.print("State: ");
  switch (state) {
    case CARS_GO:
      display.println("Cars GO");
      break;
    case CARS_WARNING:
      display.println("Cars WARNING");
      break;
    case WAIT_FOR_CLEAR:
      display.println("Waiting clear");
      break;
    case PEDESTRIANS_GO:
      display.println("Pedestrians GO");
      break;
    case ALL_STOP:
      display.println("All STOP");
      break;
  }

  display.print("Light: ");
  display.print(lux);
  display.println(" lux");

  display.print("Distance: ");
  if (distance <= 0) {
    display.println("Unknown");
  } else {
    display.print(distance);
    display.println(" cm");
  }

  display.display();
}

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(CAR_RED, OUTPUT);
  pinMode(CAR_YELLOW, OUTPUT);
  pinMode(CAR_GREEN, OUTPUT);

  pinMode(PED_RED, OUTPUT);
  pinMode(PED_GREEN, OUTPUT);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(STREET_LIGHT, OUTPUT);

  Serial.begin(9600);
  Wire.begin();

  lightReady =
    lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);

  displayReady =
    display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  setCars(false, false, true);
  setPedestrians(true, false);
  digitalWrite(BUZZER_PIN, LOW);

  enterState(CARS_GO);
}

void loop() {
  unsigned long now = millis();

  // Read ambient light
  float lux = -1;
  if (lightReady) {
    lux = lightMeter.readLightLevel();
  }

  // Turn street light on when it is dark
  digitalWrite(
    STREET_LIGHT,
    (lightReady && lux >= 0 && lux < DARK_LEVEL)
      ? HIGH : LOW
  );

  // Request pedestrian crossing
  if (state == CARS_GO &&
      digitalRead(BUTTON_PIN) == LOW) {
    setCars(false, true, false);
    setPedestrians(true, false);
    enterState(CARS_WARNING);
  }

  // Traffic state machine
  switch (state) {

    case CARS_GO:
      setCars(false, false, true);
      setPedestrians(true, false);
      digitalWrite(BUZZER_PIN, LOW);
      break;

    case CARS_WARNING:
      setCars(false, true, false);
      setPedestrians(true, false);

      if (now - stateStart >= YELLOW_TIME) {
        setCars(true, false, false);
        enterState(WAIT_FOR_CLEAR);
      }
      break;

    case WAIT_FOR_CLEAR:
      setCars(true, false, false);
      setPedestrians(true, false);
      digitalWrite(BUZZER_PIN, LOW);

      if (pathIsClear()) {
        setPedestrians(false, true);
        digitalWrite(BUZZER_PIN, HIGH);
        enterState(PEDESTRIANS_GO);
      }
      break;

    case PEDESTRIANS_GO:
      setCars(true, false, false);
      setPedestrians(false, true);
      digitalWrite(BUZZER_PIN, HIGH);

      // Keep the crossing active if an obstacle appears.
      if (now - stateStart >= CROSSING_TIME &&
          pathIsClear()) {
        digitalWrite(BUZZER_PIN, LOW);
        setPedestrians(true, false);
        enterState(ALL_STOP);
      }
      break;

    case ALL_STOP:
      setCars(true, false, false);
      setPedestrians(true, false);
      digitalWrite(BUZZER_PIN, LOW);

      if (now - stateStart >= ALL_RED_TIME) {
        setCars(false, false, true);
        enterState(CARS_GO);
      }
      break;
  }

  // Update OLED periodically
  if (now - lastDisplayUpdate >= 300) {
    float distance = readDistance();
    updateDisplay(lux, distance);
    lastDisplayUpdate = now;
  }
}
