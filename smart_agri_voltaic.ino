/*
  Smart Agri-Voltaic Monitoring and Optimization System (ME-446)
  Board: ESP32
  Libraries: Blynk, ESP32Servo, DHT sensor library (Adafruit), Adafruit Unified Sensor
*/
#include "secrets.h"   // must come before the Blynk header
#define BLYNK_PRINT Serial
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Servo.h>
#include <DHT.h>

// ---------- Pins ----------
const int DHT_PIN = 4, SERVO1_PIN = 18, SERVO2_PIN = 19;
const int LDR1_PIN = 34, LDR2_PIN = 35, SOIL_PIN = 32;
const int PUMP_PIN = 26, VOLTAGE_PIN = 33, CURRENT_PIN = 36;

// ---------- Settings ----------
const int PUMP_ON = HIGH, PUMP_OFF = LOW;   // swap if your relay is active-low
const int SOIL_DRY = 3000, SOIL_WET = 1300;
const float PUMP_START = 30.0, PUMP_STOP = 35.0;
const float ADC_REF = 3.3, ADC_MAX = 4095.0;
const float VOLTAGE_CALIBRATION = 7.5;
const float ACS_SENSITIVITY = 0.100;        // V/A, ACS712-20A
const float DIVIDER_RATIO = 2.0 / 3.0;
const int DEADBAND = 150, SERVO1_MIN = 30, SERVO1_MAX = 150;

Servo servo1, servo2;
DHT dht(DHT_PIN, DHT11);
BlynkTimer timer;

int angle1 = 90, angle2 = 30;
int ldrDifference = 0;
float zeroOffset = 0;
bool pumpState = false;
unsigned long lastServoMove = 0;

float averageADC(int pin, int samples) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
    delay(1);
  }
  return (float)sum / samples;
}

float readVoltage() {
  return averageADC(VOLTAGE_PIN, 30) * ADC_REF / ADC_MAX * VOLTAGE_CALIBRATION;
}

float readCurrent() {
  float volts = (averageADC(CURRENT_PIN, 100) - zeroOffset) * ADC_REF / ADC_MAX;
  float amps = volts / DIVIDER_RATIO / ACS_SENSITIVITY;
  return fabs(amps) < 0.08 ? 0.0 : amps;
}

void controlPump(float soil) {
  if (soil < PUMP_START) pumpState = true;
  else if (soil > PUMP_STOP) pumpState = false;
  digitalWrite(PUMP_PIN, pumpState ? PUMP_ON : PUMP_OFF);
}

void sendSensorData() {
  int ldr1 = analogRead(LDR1_PIN);
  int ldr2 = analogRead(LDR2_PIN);
  ldrDifference = ldr1 - ldr2;

  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
  float soil = constrain(map(analogRead(SOIL_PIN), SOIL_DRY, SOIL_WET, 0, 100), 0, 100);
  float voltage = readVoltage();
  float current = readCurrent();

  controlPump(soil);

  Serial.printf("T=%.1f H=%.1f Soil=%.0f%% LDR=%d/%d V=%.2f I=%.2f P=%.2f W Pump=%d\n",
                temperature, humidity, soil, ldr1, ldr2,
                voltage, current, voltage * current, pumpState);

  if (!Blynk.connected()) return;
  if (!isnan(humidity))    Blynk.virtualWrite(V0, humidity);
  if (!isnan(temperature)) Blynk.virtualWrite(V1, temperature);
  Blynk.virtualWrite(V2, soil);
  Blynk.virtualWrite(V3, ldr1);
  Blynk.virtualWrite(V4, angle1);
  Blynk.virtualWrite(V5, angle2);
  Blynk.virtualWrite(V6, ldr2);
  Blynk.virtualWrite(V7, voltage);
  Blynk.virtualWrite(V8, current);
  Blynk.virtualWrite(V9, pumpState ? 1 : 0);
}

void trackLight() {
  if (millis() - lastServoMove < 50) return;
  lastServoMove = millis();
  if (ldrDifference > DEADBAND && angle1 < SERVO1_MAX) servo1.write(++angle1);
  else if (ldrDifference < -DEADBAND && angle1 > SERVO1_MIN) servo1.write(--angle1);
}

void readSerialCommands() {
  if (!Serial.available()) return;
  char command = Serial.read();
  if (command == '4') angle2 = 60;
  else if (command == '5') angle2 = 30;
  else if (command == '6') angle2 = 0;
  else return;
  servo2.write(angle2);
}

void connectTask() {
  if (WiFi.status() == WL_CONNECTED && !Blynk.connected()) Blynk.connect(3000);
}

void setup() {
  Serial.begin(115200);
  digitalWrite(PUMP_PIN, PUMP_OFF);
  pinMode(PUMP_PIN, OUTPUT);

  analogReadResolution(12);
  analogSetPinAttenuation(VOLTAGE_PIN, ADC_11db);
  analogSetPinAttenuation(CURRENT_PIN, ADC_11db);

  servo1.setPeriodHertz(50);
  servo2.setPeriodHertz(50);
  servo1.attach(SERVO1_PIN, 500, 2400);
  servo2.attach(SERVO2_PIN, 500, 2400);
  servo1.write(angle1);
  servo2.write(angle2);
  dht.begin();

  // No current must flow through the ACS712 during this step
  zeroOffset = averageADC(CURRENT_PIN, 500);

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Blynk.config(BLYNK_AUTH_TOKEN);
  timer.setInterval(2000L, sendSensorData);
  timer.setInterval(10000L, connectTask);
}

void loop() {
  if (Blynk.connected()) Blynk.run();
  timer.run();
  trackLight();
  readSerialCommands();
}
