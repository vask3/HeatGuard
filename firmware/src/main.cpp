/*
 * HeatGuard firmware
 *
 * Reads temperature and humidity from a BME280 over I2C, calculates the
 * heat index, and sounds a buzzer and lights an LED when the heat index
 * reaches a configurable threshold.
 *
 * Hardware (see hardware/ for the schematic):
 *   ESP32-WROOM-32E  I2C SDA = GPIO21, SCL = GPIO22
 *   BME280           I2C address 0x76 (SDO tied to GND)
 *   Active buzzer    GPIO25 (HIGH = on)
 *   Status LED       GPIO26 (HIGH = on)
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

// ---------- Pin configuration ----------
constexpr int PIN_SDA    = 21;
constexpr int PIN_SCL    = 22;
constexpr int PIN_BUZZER = 25;
constexpr int PIN_LED    = 26;

// ---------- Sensor configuration ----------
constexpr uint8_t BME_ADDRESS = 0x76;

// ---------- Alarm configuration ----------
// Heat index threshold in degrees Celsius. This is a placeholder that has
// not been validated. Set it after testing against a reference thermometer.
constexpr float HEAT_INDEX_ALARM_C = 41.0f;

// The alarm clears only when the heat index drops below
// (threshold - hysteresis). This prevents rapid on/off switching.
constexpr float HYSTERESIS_C = 1.0f;

// ---------- Timing ----------
constexpr uint32_t SAMPLE_INTERVAL_MS = 2000;
constexpr uint32_t BEEP_PERIOD_MS     = 500;

// ---------- State ----------
Adafruit_BME280 bme;
bool     sensorOk     = false;
bool     alarmActive  = false;
bool     beepState    = false;
uint32_t lastSampleMs = 0;
uint32_t lastBeepMs   = 0;

// ---------- Helpers ----------
static float celsiusToFahrenheit(float c) { return c * 9.0f / 5.0f + 32.0f; }
static float fahrenheitToCelsius(float f) { return (f - 32.0f) * 5.0f / 9.0f; }

/*
 * Heat index as defined by the US National Weather Service.
 * Uses the simple Steadman formula below 80 °F and the Rothfusz regression
 * above it, with the standard low-humidity and high-humidity corrections.
 * Input: temperature in °C and relative humidity in %.
 * Output: heat index in °C.
 */
float heatIndexC(float tC, float rh) {
  float tF = celsiusToFahrenheit(tC);

  // Simple formula (Steadman)
  float hiF = 0.5f * (tF + 61.0f + (tF - 68.0f) * 1.2f + rh * 0.094f);

  if (hiF >= 80.0f) {
    // Rothfusz regression
    hiF = -42.379f
          + 2.04901523f * tF
          + 10.14333127f * rh
          - 0.22475541f * tF * rh
          - 0.00683783f * tF * tF
          - 0.05481717f * rh * rh
          + 0.00122874f * tF * tF * rh
          + 0.00085282f * tF * rh * rh
          - 0.00000199f * tF * tF * rh * rh;

    // Low-humidity correction
    if (rh < 13.0f && tF >= 80.0f && tF <= 112.0f) {
      hiF -= ((13.0f - rh) / 4.0f) * sqrtf((17.0f - fabsf(tF - 95.0f)) / 17.0f);
    }
    // High-humidity correction
    else if (rh > 85.0f && tF >= 80.0f && tF <= 87.0f) {
      hiF += ((rh - 85.0f) / 10.0f) * ((87.0f - tF) / 5.0f);
    }
  }

  return fahrenheitToCelsius(hiF);
}

void setOutputs(bool on) {
  digitalWrite(PIN_LED, on ? HIGH : LOW);
  digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
}

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println(F("HeatGuard starting"));

  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  setOutputs(false);

  Wire.begin(PIN_SDA, PIN_SCL);

  sensorOk = bme.begin(BME_ADDRESS, &Wire);
  if (sensorOk) {
    // Forced-mode-friendly settings: low oversampling is enough for this use
    bme.setSampling(Adafruit_BME280::MODE_NORMAL,
                    Adafruit_BME280::SAMPLING_X1,   // temperature
                    Adafruit_BME280::SAMPLING_X1,   // pressure (not used)
                    Adafruit_BME280::SAMPLING_X1,   // humidity
                    Adafruit_BME280::FILTER_OFF,
                    Adafruit_BME280::STANDBY_MS_1000);
    Serial.println(F("BME280 found"));
  } else {
    Serial.println(F("BME280 not found. Check wiring and address."));
  }
}

// ---------- Main loop ----------
void loop() {
  uint32_t now = millis();

  // 1. Sample the sensor at a fixed interval
  if (now - lastSampleMs >= SAMPLE_INTERVAL_MS) {
    lastSampleMs = now;

    if (!sensorOk) {
      // Try to recover if the sensor was not found at boot
      sensorOk = bme.begin(BME_ADDRESS, &Wire);
    }

    if (sensorOk) {
      float tC = bme.readTemperature();
      float rh = bme.readHumidity();

      if (isnan(tC) || isnan(rh)) {
        Serial.println(F("Sensor read failed, keeping previous alarm state"));
      } else {
        float hi = heatIndexC(tC, rh);

        Serial.print(F("T="));  Serial.print(tC, 1);
        Serial.print(F(" C  RH=")); Serial.print(rh, 1);
        Serial.print(F(" %  HI=")); Serial.print(hi, 1);
        Serial.println(F(" C"));

        // 2. Alarm logic with hysteresis
        if (!alarmActive && hi >= HEAT_INDEX_ALARM_C) {
          alarmActive = true;
          Serial.println(F("ALARM ON"));
        } else if (alarmActive && hi < (HEAT_INDEX_ALARM_C - HYSTERESIS_C)) {
          alarmActive = false;
          beepState = false;
          setOutputs(false);
          Serial.println(F("ALARM OFF"));
        }
      }
    }
  }

  // 3. Drive outputs: beep and blink while the alarm is active
  if (alarmActive) {
    if (now - lastBeepMs >= BEEP_PERIOD_MS) {
      lastBeepMs = now;
      beepState = !beepState;
      setOutputs(beepState);
    }
  } else {
    digitalWrite(PIN_LED, LOW);
    digitalWrite(PIN_BUZZER, LOW);
  }
}
