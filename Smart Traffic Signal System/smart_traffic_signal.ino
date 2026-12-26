#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "secrets.h"   // WIFI_SSID, WIFI_PASS, FIREBASE_URL

enum Phase { SAMPLING, GREEN_L, YELLOW_L, GREEN_R, YELLOW_R };
#define LCD_ADDRESS 0x27

#define L_TRIG 5
#define L_ECHO 18
#define R_TRIG 19
#define R_ECHO 23
#define L_RED 25
#define L_YEL 26
#define L_GRN 27

#define R_RED 32
#define R_YEL 33
#define R_GRN 4

const float DETECT_CM = 15.0;

const unsigned long WINDOW_MS = 3000;

const unsigned long GREEN_HIGH_MS = 15000;

const unsigned long GREEN_MEDIUM_MS = 10000;

const unsigned long GREEN_LOW_MS = 5000;

const unsigned long YELLOW_MS = 2000;

LiquidCrystal_I2C lcd(LCD_ADDRESS, 16, 2);

struct Road {
  const char* name;
  uint8_t trig, echo, red, yellow, green;
  bool present;
  uint8_t nearCnt, farCnt;
  unsigned long total;
  int windowCount;
  int lastWindow;
  unsigned long hits[8];
  uint8_t hitIdx;
};

Road roads[2] = {
  {"LEFT", L_TRIG, L_ECHO, L_RED, L_YEL, L_GRN, false, 0, 0, 0, 0, 0},
  {"RIGHT", R_TRIG, R_ECHO, R_RED, R_YEL, R_GRN, false, 0, 0, 0, 0, 0}
};

Phase phase = SAMPLING;
unsigned long phaseStart = 0;
unsigned long phaseDur = WINDOW_MS;
unsigned long windowStart = 0;
const char* lastVehicle = "NONE";
unsigned long lastVehicleMs = 0;
bool pushNow = false;

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

char jsonBuf[600];
volatile unsigned long jsonVersion = 0;

const char* densityLabel(int count) {
  if (count >= 3) return "HIGH";
  if (count == 2) return "MEDIUM";
  return "LOW";
}

unsigned long greenFor(int count) {
  if (count >= 3) return GREEN_HIGH_MS;
  if (count == 2) return GREEN_MEDIUM_MS;
  return GREEN_LOW_MS;
}

int rollingCount(int i, unsigned long now) {
  int count = 0;
  for (int k = 0; k < 8; k++) {
    if (roads[i].hits[k] != 0 && now - roads[i].hits[k] <= WINDOW_MS) {
      count++;
    }
  }
  return count;
}

const char* leftSignal() {
  if (phase == GREEN_L) return "GREEN";
  if (phase == YELLOW_L) return "YELLOW";
  return "RED";
}

const char* rightSignal() {
  if (phase == GREEN_R) return "GREEN";
  if (phase == YELLOW_R) return "YELLOW";
  return "RED";
}

const char* phaseName() {
  switch (phase) {
    case SAMPLING: return "MEASURING";
    case GREEN_L: return "LEFT GREEN";
    case YELLOW_L: return "LEFT YELLOW";
    case GREEN_R: return "RIGHT GREEN";
    case YELLOW_R: return "RIGHT YELLOW";
  }
  return "";
}

float readDistanceCm(uint8_t trig, uint8_t echo) {
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);
  unsigned long duration = pulseIn(echo, HIGH, 12000);
  if (duration == 0) return 999.0;
  return duration * 0.0343 / 2.0;
}

void applyLights() {
  for (int i = 0; i < 2; i++) {
    digitalWrite(roads[i].red, LOW);
    digitalWrite(roads[i].yellow, LOW);
    digitalWrite(roads[i].green, LOW);
  }
  switch (phase) {
    case SAMPLING:
    digitalWrite(L_RED, HIGH);
    digitalWrite(R_RED, HIGH);
    break;
    case GREEN_L:
    digitalWrite(L_GRN, HIGH);
    digitalWrite(R_RED, HIGH);
    break;
    case YELLOW_L:
    digitalWrite(L_YEL, HIGH);
    digitalWrite(R_RED, HIGH);
    break;
    case GREEN_R:
    digitalWrite(L_RED, HIGH);
    digitalWrite(R_GRN, HIGH);
    break;
    case YELLOW_R:
    digitalWrite(L_RED, HIGH);
    digitalWrite(R_YEL, HIGH);
    break;
  }
}

void startPhase(Phase p, unsigned long duration, unsigned long now) {
  phase = p;
  phaseStart = now;
  phaseDur = duration;
  applyLights();
  pushNow = true;
  Serial.printf("[SIGNAL] %s for %lu sec\n", phaseName(), duration / 1000);
}

void startGreen(int idx, unsigned long now) {
  int count = rollingCount(idx, now);
  unsigned long duration = greenFor(count);
  Serial.printf("[DECISION] %s: %d vehicles | %s | %lu sec\n",
  roads[idx].name,
  count,
  densityLabel(count),
  duration / 1000);
  startPhase(idx == 0 ? GREEN_L : GREEN_R, duration, now);
}

void updateSensor(int i) {
  Road &r = roads[i];
  float distance = readDistanceCm(r.trig, r.echo);
  bool isNear = distance > 1.0 && distance < DETECT_CM;
  if (isNear) {
    if (r.nearCnt < 250) r.nearCnt++;
    r.farCnt = 0;
  } else {
    if (r.farCnt < 250) r.farCnt++;
    r.nearCnt = 0;
  }
  if (!r.present && r.nearCnt >= 2) {
    r.present = true;
    r.total++;
    r.windowCount++;
    r.hits[r.hitIdx] = millis();
    r.hitIdx = (r.hitIdx + 1) % 8;
    lastVehicle = r.name;
    lastVehicleMs = millis();
    pushNow = true;
    Serial.printf("[VEHICLE] %s | Left: %lu | Right: %lu | Total: %lu\n",
    r.name,
    roads[0].total,
    roads[1].total,
    roads[0].total + roads[1].total);
  }
  else if (r.present && r.farCnt >= 2) {
    r.present = false;
  }
}

void updateWindows(unsigned long now) {
  for (int i = 0; i < 2; i++) {
    roads[i].lastWindow = rollingCount(i, now);
  }
  if (now - windowStart >= WINDOW_MS) {
    windowStart = now;
    Serial.printf("[WINDOW] Left: %d | Right: %d\n",
    roads[0].lastWindow,
    roads[1].lastWindow);
  }
}

void updateSignal(unsigned long now) {
  if (phase == GREEN_L || phase == GREEN_R) {
    int idx = phase == GREEN_L ? 0 : 1;
    int count = rollingCount(idx, now);
    unsigned long wanted = greenFor(count);
    if (wanted > phaseDur) {
      phaseDur = wanted;
      pushNow = true;
      Serial.printf("[EXTEND] %s green: %lu sec\n",
      roads[idx].name,
      wanted / 1000);
    }
  }
  if (now - phaseStart < phaseDur) return;
  switch (phase) {
    case SAMPLING:
    startGreen(0, now);
    break;
    case GREEN_L:
    startPhase(YELLOW_L, YELLOW_MS, now);
    break;
    case YELLOW_L:
    startGreen(1, now);
    break;
    case GREEN_R:
    startPhase(YELLOW_R, YELLOW_MS, now);
    break;
    case YELLOW_R:
    startGreen(0, now);
    break;
  }
}

void lcdLine(int row, const char* text) {
  char buffer[17];
  snprintf(buffer, sizeof(buffer), "%-16s", text);
  lcd.setCursor(0, row);
  lcd.print(buffer);
}

void updateLCD(unsigned long now) {
  static unsigned long lastDraw = 0;
  if (now - lastDraw < 250) return;
  lastDraw = now;
  char line1[24];
  char line2[24];
  if (now - lastVehicleMs < 1500 && lastVehicleMs != 0) {
    snprintf(line1, sizeof(line1), "Vehicle: %s", lastVehicle);
    snprintf(line2, sizeof(line2), "L:%04lu R:%04lu",
    roads[0].total, roads[1].total);
    lcdLine(0, line1);
    lcdLine(1, line2);
    return;
  }
  int page = (now / 2500) % 3;
  if (page == 0) {
    snprintf(line1, sizeof(line1), "L:%-6s R:%-5s",
    leftSignal(), rightSignal());
    snprintf(line2, sizeof(line2), "L:%04lu R:%04lu",
    roads[0].total, roads[1].total);
  }
  else if (page == 1) {
    snprintf(line1, sizeof(line1), "L:%d/3s %-6s",
    roads[0].lastWindow,
    densityLabel(roads[0].lastWindow));
    snprintf(line2, sizeof(line2), "R:%d/3s %-6s",
    roads[1].lastWindow,
    densityLabel(roads[1].lastWindow));
  }
  else {
    unsigned long remaining = 0;
    if (now - phaseStart < phaseDur) {
      remaining = (phaseDur - (now - phaseStart) + 999) / 1000;
    }
    if (phase == SAMPLING) {
      snprintf(line1, sizeof(line1), "Measuring...");
      snprintf(line2, sizeof(line2), "Please wait");
    }
    else {
      snprintf(line1, sizeof(line1), "%s", phaseName());
      snprintf(line2, sizeof(line2), "Time left: %lus", remaining);
    }
  }
  lcdLine(0, line1);
  lcdLine(1, line2);
}

void buildSnapshot(unsigned long now) {
  static unsigned long lastBuild = 0;
  if (!pushNow && now - lastBuild < 1000) return;
  lastBuild = now;
  pushNow = false;
  unsigned long remaining = 0;
  if (now - phaseStart < phaseDur) {
    remaining = (phaseDur - (now - phaseStart) + 999) / 1000;
  }
  char temp[600];
  snprintf(temp, sizeof(temp),
  "{\"leftCount\":%lu,\"rightCount\":%lu,\"totalCount\":%lu,"
    "\"leftSignal\":\"%s\",\"rightSignal\":\"%s\","
    "\"leftDensity\":\"%s\",\"rightDensity\":\"%s\","
    "\"leftWindow\":%d,\"rightWindow\":%d,"
    "\"timeLeft\":%lu,\"phase\":\"%s\",\"lastVehicle\":\"%s\",\"uptime\":%lu}",
  roads[0].total,
  roads[1].total,
  roads[0].total + roads[1].total,
  leftSignal(),
  rightSignal(),
  densityLabel(roads[0].lastWindow),
  densityLabel(roads[1].lastWindow),
  roads[0].lastWindow,
  roads[1].lastWindow,
  remaining,
  phaseName(),
  lastVehicle,
  now / 1000);
  portENTER_CRITICAL(&mux);
  strcpy(jsonBuf, temp);
  jsonVersion++;
  portEXIT_CRITICAL(&mux);
}

void uploadTask(void* param) {
  unsigned long sentVersion = 0;
  unsigned long lastReconnect = 0;
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) {
      if (millis() - lastReconnect > 10000) {
        lastReconnect = millis();
        Serial.println("[WIFI] Reconnecting...");
        WiFi.disconnect();
        WiFi.begin(WIFI_SSID, WIFI_PASS);
      }
      vTaskDelay(500 / portTICK_PERIOD_MS);
      continue;
    }
    if (jsonVersion != sentVersion) {
      char body[600];
      portENTER_CRITICAL(&mux);
      strcpy(body, jsonBuf);
      sentVersion = jsonVersion;
      portEXIT_CRITICAL(&mux);
      WiFiClientSecure client;
      client.setInsecure();
      HTTPClient http;
      if (http.begin(client, FIREBASE_URL)) {
        http.addHeader("Content-Type", "application/json");
        int code = http.PUT((uint8_t*)body, strlen(body));
        if (code != 200) {
          Serial.printf("[CLOUD] Upload failed: %d\n", code);
        }
        http.end();
      }
    }
    vTaskDelay(300 / portTICK_PERIOD_MS);
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("Smart Traffic Signal Starting");
  for (int i = 0; i < 2; i++) {
    pinMode(roads[i].trig, OUTPUT);
    pinMode(roads[i].echo, INPUT);
    pinMode(roads[i].red, OUTPUT);
    pinMode(roads[i].yellow, OUTPUT);
    pinMode(roads[i].green, OUTPUT);
  }
  lcd.init();
  lcd.backlight();
  lcdLine(0, "Smart Traffic");
  lcdLine(1, "Signal System");
  delay(1500);
  for (int i = 0; i < 2; i++) {
    digitalWrite(roads[i].red, HIGH);
    digitalWrite(roads[i].yellow, HIGH);
    digitalWrite(roads[i].green, HIGH);
  }
  delay(1000);
  lcdLine(0, "Connecting WiFi");
  lcdLine(1, WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED &&
  millis() - startTime < 15000) {
    delay(300);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi Connected: ");
    Serial.println(WiFi.localIP());
    lcdLine(0, "WiFi Connected");
    lcdLine(1, WiFi.localIP().toString().c_str());
  }
  else {
    Serial.println("WiFi Failed");
    lcdLine(0, "WiFi Failed");
    lcdLine(1, "Working Offline");
  }
  delay(1500);
  unsigned long now = millis();
  windowStart = now;
  startPhase(SAMPLING, WINDOW_MS, now);
  buildSnapshot(now);
  xTaskCreatePinnedToCore(
  uploadTask,
  "uploadTask",
  8192,
  NULL,
  1,
  NULL,
  );
}

void loop() {
  unsigned long now = millis();
  static unsigned long lastSensor = 0;
  static int turn = 0;
  if (now - lastSensor >= 30) {
    lastSensor = now;
    updateSensor(turn);
    turn ^= 1;
  }
  updateWindows(now);
  updateSignal(now);
  updateLCD(now);
  buildSnapshot(now);
}
