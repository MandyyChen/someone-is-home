// Someone Is Home — Stage 6: live visitors (the MVP)
// Board: Seeed Studio XIAO ESP32C6
//
// Every 2 seconds the board asks the website "how many people are here right now?"
// and lights that many windows (up to 3).
//
//   website visitor → heartbeat to /api/presence → shared store → this board asks → LEDs
//
// Before uploading:
//   1. Copy secrets.example.h → secrets.h in this folder and fill in your Wi-Fi.
//   2. Check PRESENCE_URL below points at your site.
//
// Serial Monitor (115200 baud) commands, for a backup demo if the internet fails:
//   d      → demo mode: stop asking the website
//   0..3   → (in demo mode) light that many windows
//   l      → back to live mode

#include <WiFi.h>              // join Wi-Fi                     (built into the ESP32 package)
#include <WiFiClientSecure.h>  // talk HTTPS (encrypted)          (built in)
#include <HTTPClient.h>        // make GET requests              (built in)
#include "secrets.h"           // WIFI_NAME, WIFI_PASSWORD

// ---------- settings you might change ----------

const char* PRESENCE_URL = "https://mandyychen.com/api/presence";

// How often to ask the website. 2 s feels instant for a demo.
// For everyday use in your room, 10000 (10 s) is plenty and uses far fewer
// database requests (see backend/README.md → "free tier").
const unsigned long CHECK_EVERY_MS = 2000;

const int WINDOW_PINS[] = {D0, D1, D2};
const int NUMBER_OF_WINDOWS = 3;

// The tiny orange LED on the XIAO itself. We use it as an "offline" light.
// On this board it's wired backwards: LOW = on, HIGH = off.
const int STATUS_LED = LED_BUILTIN;

// ---------- state the program remembers ----------

bool demoMode = false;               // true = ignore the website, use typed numbers
int visitorCount = 0;                // the last count we TRUST (live or typed)
int failedChecksInARow = 0;          // how many website checks failed in a row
unsigned long lastCheckTime = 0;     // when we last asked the website (millis)
unsigned long lastWifiAttempt = 0;   // when we last tried to (re)join Wi-Fi

// ---------- windows ----------

void showVisitors(int count) {
  for (int i = 0; i < NUMBER_OF_WINDOWS; i++) {
    digitalWrite(WINDOW_PINS[i], count > i ? HIGH : LOW);
  }
}

void printWindows(int count) {
  for (int i = 0; i < NUMBER_OF_WINDOWS; i++) {
    Serial.print(count > i ? "[on] " : "[  ] ");
  }
  Serial.println();
}

// ---------- Wi-Fi ----------

void startWifi() {
  Serial.print("joining wifi: ");
  Serial.println(WIFI_NAME);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  lastWifiAttempt = millis();
}

// If Wi-Fi dropped, try again every 15 seconds without freezing the program.
void keepWifiAlive() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (millis() - lastWifiAttempt < 15000) return;
  Serial.println("wifi lost, trying again...");
  WiFi.disconnect();
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  lastWifiAttempt = millis();
}

// ---------- asking the website ----------

// Returns the number of active visitors, or -1 if anything went wrong.
// -1 is important: "I couldn't find out" is NOT the same as "nobody is here".
int fetchVisitorCount() {
  if (WiFi.status() != WL_CONNECTED) return -1;

  WiFiClientSecure secureClient;
  // setInsecure() = encrypt the connection but skip checking the site's certificate.
  // That's acceptable here because we only READ a public number; nothing secret
  // is sent. (Checking certificates on a microcontroller means updating them
  // whenever they rotate, which isn't worth it for this project.)
  secureClient.setInsecure();

  HTTPClient http;
  http.setTimeout(4000);  // give up after 4 s instead of hanging
  if (!http.begin(secureClient, PRESENCE_URL)) return -1;

  int statusCode = http.GET();   // 200 means OK
  if (statusCode != 200) {
    Serial.print("website answered with code ");
    Serial.println(statusCode);  // negative numbers = never reached the site
    http.end();
    return -1;
  }

  String body = http.getString();  // looks like: {"active":2}
  http.end();

  // Find the number after "active": without needing a JSON library.
  int keyPosition = body.indexOf("\"active\":");
  if (keyPosition < 0) return -1;
  int numberStart = keyPosition + 9;  // 9 = length of "active": including quotes
  char firstChar = body.charAt(numberStart);
  if (firstChar < '0' || firstChar > '9') return -1;
  return body.substring(numberStart).toInt();  // "2}" → 2
}

void checkWebsite() {
  int result = fetchVisitorCount();

  if (result < 0) {
    failedChecksInARow++;
    digitalWrite(STATUS_LED, LOW);  // orange light on = "I can't reach the website"
    Serial.print("check failed (");
    Serial.print(failedChecksInARow);
    Serial.print(" in a row), keeping last count: ");
    Serial.print(visitorCount);
    Serial.print("   ");
    printWindows(visitorCount);
    return;  // leave the windows exactly as they were
  }

  failedChecksInARow = 0;
  digitalWrite(STATUS_LED, HIGH);  // orange light off = all good
  visitorCount = result;
  showVisitors(visitorCount);

  Serial.print("live: ");
  Serial.print(visitorCount);
  Serial.print(visitorCount == 1 ? " visitor    " : " visitors   ");
  printWindows(visitorCount);
}

// ---------- typed commands (backup demo) ----------

void readSerialCommands() {
  if (Serial.available() == 0) return;
  String typed = Serial.readStringUntil('\n');
  typed.trim();
  if (typed.length() == 0) return;

  if (typed == "d") {
    demoMode = true;
    Serial.println("DEMO MODE: type 0-3 to set windows, l to go live");
  } else if (typed == "l") {
    demoMode = false;
    Serial.println("LIVE MODE: asking the website again");
    lastCheckTime = 0;  // check right away
  } else if (demoMode) {
    visitorCount = max(0, (int)typed.toInt());
    showVisitors(visitorCount);
    Serial.print("demo: ");
    Serial.print(visitorCount);
    Serial.print(" visitors   ");
    printWindows(visitorCount);
  } else {
    Serial.println("type d for demo mode first");
  }
}

// ---------- main ----------

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < NUMBER_OF_WINDOWS; i++) {
    pinMode(WINDOW_PINS[i], OUTPUT);
  }
  pinMode(STATUS_LED, OUTPUT);
  digitalWrite(STATUS_LED, LOW);  // offline until the first good check
  showVisitors(0);
  delay(1000);

  Serial.println("someone is home: live mode (type d for demo mode)");
  startWifi();
}

void loop() {
  readSerialCommands();
  if (demoMode) return;  // in demo mode the website is ignored

  keepWifiAlive();

  // millis() counts milliseconds since the board turned on.
  // This "has enough time passed?" pattern lets the loop keep running
  // (reading the keyboard, etc.) instead of sitting inside delay().
  if (millis() - lastCheckTime >= CHECK_EVERY_MS || lastCheckTime == 0) {
    lastCheckTime = millis();
    checkWebsite();
  }
}
