
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <time.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#include "config.h"
#include "webpage.h"

// ---------- OLED ----------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ---------- DHT ----------
DHT dht(PIN_DHT, DHTTYPE);

// ---------- Web server ----------
WebServer server(80);

// ---------- Live state ----------
float g_temp = 0, g_hum = 0;
int   g_soilRaw = 0;
int   g_soilPct = 0;
int   g_health  = 0;
bool  g_pumpOn  = false;
bool  g_autoMode = true;
unsigned long g_pumpStartMillis = 0;

// ---------- History (for the report chart) ----------
struct Reading { int soil; float temp; float hum; int health; };
Reading g_history[HISTORY_LENGTH];
int g_historyCount = 0;
int g_historyHead = 0; // next write index

// ---------- Events (watering log) ----------
struct Event { time_t ts; unsigned long uptimeSec; String action; int soil; };
#define EVENT_LOG_LEN 12
Event g_events[EVENT_LOG_LEN];
int g_eventCount = 0;
int g_eventHead = 0;

unsigned long g_lastSensorRead = 0;
unsigned long g_lastHistoryLog = 0;
unsigned long g_lastBlink = 0;

// ============================================================
//  Helpers
// ============================================================

int soilPercentFromRaw(int raw) {
  float pct = (float)(SOIL_RAW_DRY - raw) * 100.0 / (float)(SOIL_RAW_DRY - SOIL_RAW_WET);
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  return (int)round(pct);
}

// 100 inside [min,max], fades to 0 once it drifts (max-min) past the edge
int scoreInRange(float value, float lo, float hi) {
  if (value >= lo && value <= hi) return 100;
  float span = (hi - lo);
  if (span <= 0) span = 1;
  float dist = (value < lo) ? (lo - value) : (value - hi);
  float score = 100.0 - (dist / span) * 100.0;
  if (score < 0) score = 0;
  return (int)round(score);
}

int computeHealth(int soilPct, float temp, float hum) {
  int sSoil = scoreInRange(soilPct, IDEAL_SOIL_MIN, IDEAL_SOIL_MAX);
  int sTemp = scoreInRange(temp, IDEAL_TEMP_MIN, IDEAL_TEMP_MAX);
  int sHum  = scoreInRange(hum,  IDEAL_HUM_MIN,  IDEAL_HUM_MAX);
  return (int)round((sSoil * 0.5) + (sTemp * 0.25) + (sHum * 0.25));
}

void setRelay(bool on) {
  bool level = RELAY_ACTIVE_LOW ? !on : on;
  digitalWrite(PIN_RELAY, level ? HIGH : LOW);
}

String formatEventTime(time_t ts, unsigned long uptimeSec) {
  if (ts > 1700000000UL) { // NTP synced (roughly year 2023+)
    struct tm t;
    localtime_r(&ts, &t);
    char buf[9];
    snprintf(buf, sizeof(buf), "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
    return String(buf);
  }
  unsigned long m = uptimeSec / 60, s = uptimeSec % 60;
  return "up " + String(m) + "m" + String(s) + "s";
}

void logEvent(const String &action) {
  Event &e = g_events[g_eventHead];
  e.ts = time(nullptr);
  e.uptimeSec = millis() / 1000;
  e.action = action;
  e.soil = g_soilPct;
  g_eventHead = (g_eventHead + 1) % EVENT_LOG_LEN;
  if (g_eventCount < EVENT_LOG_LEN) g_eventCount++;
  Serial.println("[EVENT] " + action + " (soil=" + String(g_soilPct) + "%)");
}

void setPump(bool on, bool isAuto) {
  if (on == g_pumpOn) return;
  g_pumpOn = on;
  setRelay(on);
  if (on) g_pumpStartMillis = millis();
  logEvent(String(isAuto ? "Auto " : "Manual ") + (on ? "ON" : "OFF"));
}

void evaluateAutoPump() {
  if (!g_autoMode) return;
  if (!g_pumpOn && g_soilPct <= SOIL_DRY_THRESHOLD) {
    setPump(true, true);
  } else if (g_pumpOn && g_soilPct >= SOIL_WET_THRESHOLD) {
    setPump(false, true);
  }
}

void logHistory() {
  Reading &r = g_history[g_historyHead];
  r.soil = g_soilPct; r.temp = g_temp; r.hum = g_hum; r.health = g_health;
  g_historyHead = (g_historyHead + 1) % HISTORY_LENGTH;
  if (g_historyCount < HISTORY_LENGTH) g_historyCount++;
}

void readSensors() {
  g_soilRaw = analogRead(PIN_SOIL_AOUT);
  g_soilPct = soilPercentFromRaw(g_soilRaw);

  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (!isnan(t)) g_temp = t;
  if (!isnan(h)) g_hum = h;

  g_health = computeHealth(g_soilPct, g_temp, g_hum);
}

void updateOLED() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.println("Plant Guardian");
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display.setCursor(0, 16);
  display.printf("Soil : %3d %%  %s\n", g_soilPct, g_pumpOn ? "[PUMP ON]" : "");
  display.setCursor(0, 28);
  display.printf("Temp : %.1f C\n", g_temp);
  display.setCursor(0, 40);
  display.printf("Hum  : %.1f %%\n", g_hum);
  display.setCursor(0, 52);
  display.printf("Health:%3d%%  %s\n", g_health, g_autoMode ? "AUTO" : "MANUAL");

  display.display();
}

// ============================================================
//  Web handlers
// ============================================================

void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleData() {
  String json = "{";
  json += "\"temp\":" + String(g_temp, 1) + ",";
  json += "\"hum\":" + String(g_hum, 1) + ",";
  json += "\"soil\":" + String(g_soilPct) + ",";
  json += "\"soilRaw\":" + String(g_soilRaw) + ",";
  json += "\"health\":" + String(g_health) + ",";
  json += "\"pump\":" + String(g_pumpOn ? "true" : "false") + ",";
  json += "\"mode\":\"" + String(g_autoMode ? "auto" : "manual") + "\",";
  json += "\"dryTh\":" + String(SOIL_DRY_THRESHOLD) + ",";
  json += "\"wetTh\":" + String(SOIL_WET_THRESHOLD);
  json += "}";
  server.send(200, "application/json", json);
}

void handleHistory() {
  String json = "[";
  int n = g_historyCount;
  int start = (g_historyHead - n + HISTORY_LENGTH) % HISTORY_LENGTH;
  for (int i = 0; i < n; i++) {
    int idx = (start + i) % HISTORY_LENGTH;
    Reading &r = g_history[idx];
    if (i) json += ",";
    json += "{\"soil\":" + String(r.soil) + ",\"temp\":" + String(r.temp, 1) +
            ",\"hum\":" + String(r.hum, 1) + ",\"health\":" + String(r.health) + "}";
  }
  json += "]";
  server.send(200, "application/json", json);
}

void handleEvents() {
  String json = "[";
  int n = g_eventCount;
  int start = (g_eventHead - n + EVENT_LOG_LEN) % EVENT_LOG_LEN;
  for (int i = n - 1; i >= 0; i--) { // newest first
    int idx = (start + i) % EVENT_LOG_LEN;
    Event &e = g_events[idx];
    if (i != n - 1) json += ",";
    json += "{\"when\":\"" + formatEventTime(e.ts, e.uptimeSec) + "\",";
    json += "\"action\":\"" + e.action + "\",";
    json += "\"soil\":" + String(e.soil) + "}";
  }
  json += "]";
  server.send(200, "application/json", json);
}

void handlePumpOn() {
  g_autoMode = false;
  setPump(true, false);
  server.send(200, "text/plain", "OK");
}

void handlePumpOff() {
  g_autoMode = false;
  setPump(false, false);
  server.send(200, "text/plain", "OK");
}

void handleSetAuto() {
  g_autoMode = true;
  evaluateAutoPump();
  server.send(200, "text/plain", "OK");
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

// ============================================================
//  Setup / Loop
// ============================================================

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== Plant Guardian booting ===");

  pinMode(PIN_RELAY, OUTPUT);
  setRelay(false); // pump OFF at boot, always start safe
  pinMode(PIN_STATUS_LED, OUTPUT);

  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found at 0x3C - check wiring/address");
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Plant Guardian");
  display.println("Connecting WiFi...");
  display.display();

  dht.begin();

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(400);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected!");
    Serial.print("Dashboard IP address: http://");
    Serial.println(WiFi.localIP());

    if (MDNS.begin("plantguardian")) {
      Serial.println("Also reachable at: http://plantguardian.local");
    }

    configTime(GMT_OFFSET_SEC, 0, NTP_SERVER);

    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("WiFi connected!");
    display.println(WiFi.localIP().toString());
    display.display();
    delay(1500);
  } else {
    Serial.println("\nWiFi FAILED - check config.h credentials. Retrying in background.");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("WiFi FAILED");
    display.println("Check config.h");
    display.display();
  }

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/history", handleHistory);
  server.on("/events", handleEvents);
  server.on("/api/pump/on", handlePumpOn);
  server.on("/api/pump/off", handlePumpOff);
  server.on("/api/mode/auto", handleSetAuto);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("Web server started.");

  readSensors();
  logHistory();
  logEvent("Boot");
}

void loop() {
  server.handleClient();

  // Reconnect WiFi silently if it drops
  if (WiFi.status() != WL_CONNECTED) {
    static unsigned long lastAttempt = 0;
    if (millis() - lastAttempt > 10000) {
      lastAttempt = millis();
      WiFi.reconnect();
    }
  }

  unsigned long now = millis();

  if (now - g_lastSensorRead >= SENSOR_READ_INTERVAL_MS) {
    g_lastSensorRead = now;
    readSensors();
    evaluateAutoPump();
    updateOLED();
  }

  if (now - g_lastHistoryLog >= HISTORY_LOG_INTERVAL_MS) {
    g_lastHistoryLog = now;
    logHistory();
  }

  // Safety cutoff: never let the pump run longer than PUMP_MAX_RUN_MS
  if (g_pumpOn && (now - g_pumpStartMillis) > PUMP_MAX_RUN_MS) {
    setRelay(false);
    g_pumpOn = false;
    logEvent("Safety OFF (max runtime)");
  }

  if (now - g_lastBlink >= 1000) {
    g_lastBlink = now;
    digitalWrite(PIN_STATUS_LED, !digitalRead(PIN_STATUS_LED));
  }
}
