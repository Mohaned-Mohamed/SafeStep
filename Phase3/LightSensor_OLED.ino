/*
  SafeStep - Phase 3
  BH1750 ambient light sensor + SSD1306 OLED display
  Optional: automatic street-lamp LEDs on D8 and D9.

  Required Arduino libraries:
    - BH1750 by Christopher Laws
    - Adafruit GFX Library
    - Adafruit SSD1306

  Arduino Uno I2C wiring:
    BH1750 SDA -> A4
    OLED   SDA -> A4
    BH1750 SCL -> A5
    OLED   SCL -> A5
    Both modules share 5V (only if the specific module supports 5V) and GND.

  Optional street lamps:
    D8 -> 220 ohm resistor -> LED anode; LED cathode -> GND
    D9 -> 220 ohm resistor -> LED anode; LED cathode -> GND

  Important:
    Check your exact sensor/display module voltage requirements.
    This sketch assumes OLED I2C address 0x3C.
*/

#include <Wire.h>
#include <BH1750.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
BH1750 lightSensor;

// Optional street-light outputs
const byte STREET_LAMP_1_PIN = 8;
const byte STREET_LAMP_2_PIN = 9;

// Lux threshold with hysteresis to avoid rapid ON/OFF switching
const float LAMP_ON_BELOW_LUX = 100.0;
const float LAMP_OFF_ABOVE_LUX = 120.0;

const unsigned long SENSOR_INTERVAL_MS = 500;
const unsigned long DISPLAY_INTERVAL_MS = 500;

float lux = 0.0;
bool sensorReady = false;
bool displayReady = false;
bool streetLampsOn = false;

unsigned long lastSensorRead = 0;
unsigned long lastDisplayUpdate = 0;

void setStreetLamps(bool turnOn) {
  streetLampsOn = turnOn;
  digitalWrite(STREET_LAMP_1_PIN, turnOn ? HIGH : LOW);
  digitalWrite(STREET_LAMP_2_PIN, turnOn ? HIGH : LOW);
}

void updateStreetLighting() {
  if (!sensorReady || isnan(lux) || lux < 0) {
    setStreetLamps(false);
    return;
  }

  if (!streetLampsOn && lux < LAMP_ON_BELOW_LUX) {
    setStreetLamps(true);
  } else if (streetLampsOn && lux > LAMP_OFF_ABOVE_LUX) {
    setStreetLamps(false);
  }
}

const char* getLightDescription(float value) {
  if (value < 10)  return "Very dark";
  if (value < 100) return "Dim";
  if (value < 500) return "Normal";
  return "Bright";
}

void updateOLED() {
  if (!displayReady) return;

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("SAFESTEP - PHASE 3"));
  display.drawLine(0, 11, 127, 11, SSD1306_WHITE);

  display.setCursor(0, 17);
  display.print(F("Light: "));
  if (sensorReady) {
    display.print(lux, 1);
    display.println(F(" lux"));
  } else {
    display.println(F("Sensor ERROR"));
  }

  display.setCursor(0, 31);
  display.print(F("Level: "));
  display.println(sensorReady ? getLightDescription(lux) : "Unavailable");

  display.setCursor(0, 45);
  display.print(F("Street lamps: "));
  display.println(streetLampsOn ? F("ON") : F("OFF"));

  display.setCursor(0, 56);
  display.println(F("BH1750 + OLED"));
  display.display();
}

void setup() {
  Serial.begin(9600);
  Wire.begin();

  pinMode(STREET_LAMP_1_PIN, OUTPUT);
  pinMode(STREET_LAMP_2_PIN, OUTPUT);
  setStreetLamps(false);

  displayReady = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);

  if (displayReady) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println(F("SAFESTEP"));
    display.println(F("Starting Phase 3..."));
    display.display();
  } else {
    Serial.println(F("ERROR: OLED not found. Check address and I2C wiring."));
  }

  sensorReady = lightSensor.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);

  if (sensorReady) {
    Serial.println(F("BH1750 initialized successfully."));
  } else {
    Serial.println(F("ERROR: BH1750 not found. Check I2C wiring."));
  }

  if (!sensorReady && displayReady) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println(F("BH1750 ERROR"));
    display.println(F("Check SDA/SCL"));
    display.display();
  }
}

void loop() {
  const unsigned long now = millis();

  if (sensorReady && now - lastSensorRead >= SENSOR_INTERVAL_MS) {
    lastSensorRead = now;
    float newLux = lightSensor.readLightLevel();

    if (!isnan(newLux) && newLux >= 0) {
      lux = newLux;
      updateStreetLighting();

      Serial.print(F("Light intensity: "));
      Serial.print(lux, 1);
      Serial.print(F(" lux | Level: "));
      Serial.print(getLightDescription(lux));
      Serial.print(F(" | Street lamps: "));
      Serial.println(streetLampsOn ? F("ON") : F("OFF"));
    } else {
      Serial.println(F("WARNING: Invalid BH1750 reading."));
    }
  }

  if (now - lastDisplayUpdate >= DISPLAY_INTERVAL_MS) {
    lastDisplayUpdate = now;
    updateOLED();
  }
}
