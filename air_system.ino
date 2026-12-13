#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// Wiring: MQ-5 AO=A0, DHT22 DATA=D2, relay IN1/IN2=D7/D8,
// status/alarm LEDs=D5/D6, LCD I2C address 0x27.
#define DHTPIN 2
#define DHTTYPE DHT22
#define MQ_PIN A0
#define RELAY1_PIN 7
#define RELAY2_PIN 8
#define GREEN_LED 5
#define ALARM_LED 6

LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHTPIN, DHTTYPE);

const int AIR_ON_THRESHOLD = 450;   // Calibrate against the actual MQ-5 and environment.
const int AIR_OFF_THRESHOLD = 420;  // Hysteresis avoids relay chatter.
const float TEMP_ON_C = 31.0;
const float TEMP_OFF_C = 29.0;
const float HUM_ON_PERCENT = 70.0;
const float HUM_OFF_PERCENT = 65.0;

bool ventilationOn = false;
unsigned long lastSampleMs = 0;
const unsigned long SAMPLE_INTERVAL_MS = 2500;

void setVentilation(bool on) {
  ventilationOn = on;
  // Relay board configured Active-Low: LOW energizes relay.
  digitalWrite(RELAY1_PIN, on ? LOW : HIGH);
  digitalWrite(RELAY2_PIN, on ? LOW : HIGH);
  // LEDs are wired anode-to-output through 220 ohm, cathode-to-GND.
  digitalWrite(GREEN_LED, on ? LOW : HIGH);
  digitalWrite(ALARM_LED, on ? HIGH : LOW);
}

void setup() {
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(ALARM_LED, OUTPUT);
  // Keep both relays de-energized at boot.
  digitalWrite(RELAY1_PIN, HIGH);
  digitalWrite(RELAY2_PIN, HIGH);
  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(ALARM_LED, LOW);

  dht.begin();
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Air monitor ready");
  lcd.setCursor(0, 1);
  lcd.print("Sampling sensors");
}

void loop() {
  const unsigned long now = millis();
  if (now - lastSampleMs < SAMPLE_INTERVAL_MS) return;
  lastSampleMs = now;

  const int airRaw = analogRead(MQ_PIN);
  const float humidity = dht.readHumidity();
  const float temperature = dht.readTemperature();
  const bool dhtOk = !isnan(humidity) && !isnan(temperature);

  // A failed temperature/humidity reading is treated conservatively as an alarm.
  if (!dhtOk) {
    setVentilation(true);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("DHT ERROR / FAN");
    lcd.setCursor(0, 1);
    lcd.print("Air:"); lcd.print(airRaw);
    return;
  }

  if (!ventilationOn) {
    if (airRaw >= AIR_ON_THRESHOLD || temperature >= TEMP_ON_C || humidity >= HUM_ON_PERCENT) {
      setVentilation(true);
    }
  } else {
    if (airRaw <= AIR_OFF_THRESHOLD && temperature <= TEMP_OFF_C && humidity <= HUM_OFF_PERCENT) {
      setVentilation(false);
    }
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Air:"); lcd.print(airRaw);
  lcd.print(" T:"); lcd.print(temperature, 1);
  lcd.setCursor(0, 1);
  lcd.print("RH:"); lcd.print(humidity, 0); lcd.print("% ");
  lcd.print(ventilationOn ? "FANS ON" : "OK");
}
