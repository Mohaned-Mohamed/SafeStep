/*
  SafeStep - Phase 4: Smart Lighting System
  Board: Arduino Uno R3
  Sensor: BH1750 ambient light sensor (I2C)
  Output: White LED representing the pedestrian-crossing lamp

  Behaviour (demonstration thresholds; adjust during testing):
    - Turn the lamp ON at or below 35 lux.
    - Turn the lamp OFF at or above 50 lux.
    - Between 35 and 50 lux, keep the previous state (hysteresis).

  Wiring:
    BH1750 VCC  -> suitable module supply (3.3 V is the conservative choice)
    BH1750 GND  -> Arduino GND
    BH1750 SDA  -> Arduino A4 (SDA)
    BH1750 SCL  -> Arduino A5 (SCL)  <-- NOT D11
    Arduino D11 -> 220 ohm resistor -> White LED anode (+)
    White LED cathode (-) -> GND

  Compatibility note:
    lightMeter.begin(...) is called as a stand-alone statement. Its return
    value is intentionally NOT assigned, so this sketch also compiles with
    BH1750 library variants where begin() returns void.

    The sensor is judged from its readings, not from a startup check. A
    negative or out-of-range value from readLightLevel() means no usable
    reading, and the lamp is switched ON as the fail-safe. The first read
    happens at the first 500 ms tick, so a missing sensor is detected half a
    second after reset, not during setup(). Until then the lamp is off.
*/

#include <Wire.h>
#include <BH1750.h>

// ---------- Configuration ----------
const byte LAMP_LED_PIN = 11;
const float LAMP_ON_LUX  = 35.0;  // Darker than this: turn lamp ON
const float LAMP_OFF_LUX = 50.0;  // Brighter than this: turn lamp OFF
const unsigned long SENSOR_READ_INTERVAL_MS = 500;
const unsigned long SERIAL_REPORT_INTERVAL_MS = 1000;

// ---------- Objects and state ----------
BH1750 lightMeter;
bool lampIsOn = false;
bool sensorFault = false;
float currentLux = 0.0;
unsigned long lastSensorReadMs = 0;
unsigned long lastSerialReportMs = 0;

void setLamp(bool turnOn) {
  lampIsOn = turnOn;
  digitalWrite(LAMP_LED_PIN, lampIsOn ? HIGH : LOW);
}

void setup() {
  pinMode(LAMP_LED_PIN, OUTPUT);
  setLamp(false);

  Serial.begin(9600);
  Wire.begin();

  // Call begin() without assigning its return value for wider library compatibility.
  lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);

  Serial.println(F("SafeStep Smart Lighting started."));
  Serial.println(F("BH1750 is checked from its readings; invalid data forces lamp ON."));
  Serial.println(F("Thresholds: ON <= 35 lux, OFF >= 50 lux."));
}

void loop() {
  const unsigned long now = millis();

  // Read the light sensor periodically without blocking the processor.
  if (now - lastSensorReadMs >= SENSOR_READ_INTERVAL_MS) {
    lastSensorReadMs = now;
    const float measuredLux = lightMeter.readLightLevel();

    // BH1750 library reports negative values when no valid reading is available.
    // In an uncertain condition, keep the crossing lamp ON (fail-safe).
    if (measuredLux < 0.0 || measuredLux > 100000.0) {
      sensorFault = true;
      setLamp(true);
    } else {
      sensorFault = false;
      currentLux = measuredLux;

      // Hysteresis prevents rapid ON/OFF flicker near one threshold.
      if (!lampIsOn && currentLux <= LAMP_ON_LUX) {
        setLamp(true);
      } else if (lampIsOn && currentLux >= LAMP_OFF_LUX) {
        setLamp(false);
      }
    }
  }

  // Send a readable status update to the Serial Monitor once per second.
  if (now - lastSerialReportMs >= SERIAL_REPORT_INTERVAL_MS) {
    lastSerialReportMs = now;

    if (sensorFault) {
      Serial.print(F("ERROR: No valid BH1750 reading | Crossing lamp: "));
      Serial.println(lampIsOn ? F("ON (FAIL-SAFE)") : F("OFF"));
    } else {
      Serial.print(F("Ambient light: "));
      Serial.print(currentLux, 1);
      Serial.print(F(" lx | Crossing lamp: "));
      Serial.println(lampIsOn ? F("ON") : F("OFF"));
    }
  }
}
