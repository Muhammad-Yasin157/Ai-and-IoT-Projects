/*
  Smart Air Quality Monitoring and Ventilation System (ME-446 AI and IoT, OEL)
  Board: ESP32

  Libraries (Arduino Library Manager):
    Blynk, DHT sensor library (Adafruit), Adafruit Unified Sensor, LiquidCrystal I2C
*/

#include "secrets.h"        // must come before the Blynk header
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// ---------- Pins ----------
const int DHT_PIN      = 25;
const int MQ135_PIN    = 34;
const int DUST_PIN     = 35;
const int DUST_LED_PIN = 27;
const int GREEN_LED    = 14;
const int YELLOW_LED   = 13;
const int RED_LED      = 33;
const int BUZZER_PIN   = 32;
const int FAN_PIN      = 26;
const int POT_PIN      = 36;   // marked "VP" on many boards. Must be an ADC1 pin.
const int SDA_PIN      = 21;
const int SCL_PIN      = 22;

// ---------- Settings ----------
const int DUST_LED_ON  = LOW;  // change to HIGH if your driver circuit is inverted
const int DUST_LED_OFF = !DUST_LED_ON;
const int HYSTERESIS   = 150;              // ADC counts
const int WARNING_BAND = 300;              // yellow zone below threshold
const unsigned long MIN_SWITCH_MS = 5000;  // minimum time between fan changes

DHT dht(DHT_PIN, DHT11);
LiquidCrystal_I2C lcd(0x27, 16, 2);
BlynkTimer timer;

float temperature = NAN, humidity = NAN;
int gasRaw = 0, dustRaw = 0, threshold = 1500;
int airStatus = 0;             // 0 = good, 1 = warning, 2 = poor
bool fanOn = false;
unsigned long lastSwitch = 0;
bool showGasPage = true;

int readAverage(int pin) {
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(pin);
    delay(2);
  }
  return sum / 10;
}

// Sharp GP2Y1010 pulse timing: LED on, sample at 280 us, 10 ms cycle
int readDust() {
  digitalWrite(DUST_LED_PIN, DUST_LED_ON);
  delayMicroseconds(280);
  int value = analogRead(DUST_PIN);
  delayMicroseconds(40);
  digitalWrite(DUST_LED_PIN, DUST_LED_OFF);
  delayMicroseconds(9680);
  return value;
}

void updateOutputs() {
  // Fan with hysteresis
  bool wanted = fanOn;
  if (gasRaw >= threshold) wanted = true;
  else if (gasRaw < threshold - HYSTERESIS) wanted = false;

  if (wanted != fanOn && millis() - lastSwitch >= MIN_SWITCH_MS) {
    fanOn = wanted;
    lastSwitch = millis();
    digitalWrite(FAN_PIN, fanOn);
  }

  if (gasRaw >= threshold) airStatus = 2;
  else if (gasRaw >= threshold - WARNING_BAND) airStatus = 1;
  else airStatus = 0;

  digitalWrite(GREEN_LED,  airStatus == 0);
  digitalWrite(YELLOW_LED, airStatus == 1);
  digitalWrite(RED_LED,    airStatus == 2);
  digitalWrite(BUZZER_PIN, airStatus == 2);   // active buzzer
}

void controlTask() {
  threshold = map(readAverage(POT_PIN), 0, 4095, 500, 3500);
  gasRaw = readAverage(MQ135_PIN);
  dustRaw = readDust();
  updateOutputs();
}

void printLine(int row, const String &text) {
  char buffer[17];
  snprintf(buffer, sizeof(buffer), "%-16s", text.c_str());
  lcd.setCursor(0, row);
  lcd.print(buffer);
}

void displayTask() {
  temperature = dht.readTemperature();
  humidity = dht.readHumidity();

  const char *names[] = {"GOOD", "WARN", "POOR"};

  if (showGasPage) {
    printLine(0, "Gas:" + String(gasRaw) + " " + names[airStatus]);
    printLine(1, "Set:" + String(threshold) + " Fan:" + (fanOn ? "ON" : "OFF"));
  } else {
    if (isnan(temperature) || isnan(humidity)) printLine(0, "DHT11 error");
    else printLine(0, "T:" + String(temperature, 0) + "C  H:" + String(humidity, 0) + "%");
    printLine(1, "Dust ADC:" + String(dustRaw));
  }
  showGasPage = !showGasPage;

  Serial.printf("Gas=%d Set=%d Dust=%d T=%.1f H=%.1f Fan=%d\n",
                gasRaw, threshold, dustRaw, temperature, humidity, fanOn);
}

void sendTask() {
  if (!Blynk.connected()) return;
  Blynk.virtualWrite(V0, gasRaw);
  if (!isnan(temperature)) Blynk.virtualWrite(V1, temperature);
  if (!isnan(humidity))    Blynk.virtualWrite(V2, humidity);
  Blynk.virtualWrite(V3, dustRaw);
  Blynk.virtualWrite(V4, fanOn ? 1 : 0);
  Blynk.virtualWrite(V5, airStatus);
  Blynk.virtualWrite(V6, threshold);
}

// Reconnects without stopping local control for long
void connectTask() {
  if (WiFi.status() == WL_CONNECTED && !Blynk.connected()) {
    Blynk.connect(3000);
  }
}

void setup() {
  Serial.begin(115200);

  const int outputs[] = {DUST_LED_PIN, GREEN_LED, YELLOW_LED, RED_LED,
                         BUZZER_PIN, FAN_PIN};
  for (int pin : outputs) pinMode(pin, OUTPUT);
  digitalWrite(DUST_LED_PIN, DUST_LED_OFF);
  digitalWrite(FAN_PIN, LOW);

  analogReadResolution(12);
  dht.begin();

  Wire.begin(SDA_PIN, SCL_PIN);
  lcd.init();
  lcd.backlight();
  printLine(0, "Air Quality");
  printLine(1, "Starting...");

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Blynk.config(BLYNK_AUTH_TOKEN);

  timer.setInterval(500L, controlTask);
  timer.setInterval(3000L, displayTask);
  timer.setInterval(2000L, sendTask);
  timer.setInterval(10000L, connectTask);
}

void loop() {
  if (Blynk.connected()) Blynk.run();
  timer.run();
}
