// Someone Is Home — live visitors, 16 windows across two boards
// Board: Seeed Studio XIAO ESP32C6  (Arduino IDE board: XIAO_ESP32C6)
//
// Every 2 seconds this board asks the website "how many people are here right now?",
// lights windows 1–8 itself, and sends the same count to the second board
// (XIAO nRF52840), which lights windows 9–16.
//
//   website visitors → /api/presence → this board (Wi-Fi) → windows 1–8
//                                                        → UART byte → nRF52840 → windows 9–16
//
// The count goes over UART as ONE raw byte (0–16), once a second even if it
// hasn't changed, so the second board catches up if it restarts.
// The nRF52840 keeps its existing receiver sketch (07_receiver_nrf52840). Nothing to re-upload there.
//
// This board only READS the count (GET). It never sends a heartbeat, so it is
// never counted as a visitor itself.
//
// Before uploading:
//   Copy secrets.example.h → secrets.h in this folder and fill in your Wi-Fi.
//   secrets.h is git-ignored, so the password never reaches GitHub.
//
// Serial Monitor (115200 baud, line ending "Newline") — backup demo if the internet fails:
//   d       → demo mode: stop asking the website
//   0..16   → (in demo mode) light that many windows on both boards
//   l       → back to live mode

#include <WiFi.h>              // join Wi-Fi                     (built into the ESP32 package)
#include <WiFiClientSecure.h>  // talk HTTPS (encrypted)          (built in)
#include <HTTPClient.h>        // make GET requests              (built in)
#include "secrets.h"           // WIFI_NAME, WIFI_PASSWORD

// ---------- settings you might change ----------

const char* PRESENCE_URL = "https://mandyychen.com/api/presence";

// How often to ask the website. 2 s feels instant for a demo.
// For everyday use, 10000 (10 s) is plenty and stays inside the free database tier.
const unsigned long CHECK_EVERY_MS = 2000;

// How often to repeat the count to the second board, even when it hasn't changed.
const unsigned long SEND_EVERY_MS = 1000;

// Windows 1–8 on this board, in order. (Tested wiring: do not change.)
// D6 is not here: it's the UART TX wire to the second board.
const int WINDOW_PINS[] = {D1, D2, D3, D4, D5, D0, D7, D10};
const int WINDOWS_HERE = 8;
const int TOTAL_WINDOWS = 16;   // 8 here + 8 on the nRF52840

const int UART_TX_PIN = D6;     // → nRF52840 D7 (RX)

// The tiny orange LED on the XIAO itself. We use it as an "offline" light.
// On this board it's wired backwards: LOW = on, HIGH = off.
const int STATUS_LED = LED_BUILTIN;

// ---------- state the program remembers ----------

bool demoMode = false;               // true = ignore the website, use typed numbers
int visitorCount = 0;                // the last count we TRUST (live or typed), uncapped
int failedChecksInARow = 0;          // how many website checks failed in a row
bool wasConnected = false;           // for printing "wifi connected" once
unsigned long lastCheckTime = 0;     // when we last asked the website (millis)
unsigned long lastSendTime = 0;      // when we last sent the count to the second board
unsigned long lastWifiAttempt = 0;   // when we last tried to (re)join Wi-Fi
int lastSentWindows = -1;            // what we last told the second board

// ---------- windows ----------

// More than 16 visitors still means "every window is lit".
int windowsFor(int count) {
  return constrain(count, 0, TOTAL_WINDOWS);
}

void showWindows(int windows) {
  for (int i = 0; i < WINDOWS_HERE; i++) {
    digitalWrite(WINDOW_PINS[i], windows > i ? HIGH : LOW);
  }
}

// Prints the whole building: [####....|........]  (board 1 | board 2)
void printWindows(int windows) {
  Serial.print("[");
  for (int i = 0; i < TOTAL_WINDOWS; i++) {
    if (i == WINDOWS_HERE) Serial.print("|");
    Serial.print(windows > i ? "#" : ".");
  }
  Serial.println("]");
}

// ---------- the second board ----------

void sendToSecondBoard() {
  int windows = windowsFor(visitorCount);
  Serial1.write((uint8_t)windows);   // one raw byte, 0–16, exactly what the receiver expects

  // Only print when the number changes, so the monitor stays readable.
  if (windows != lastSentWindows) {
    Serial.print("uart: sent ");
    Serial.print(windows);
    Serial.println(" to the nRF52840 (repeating every second)");
    lastSentWindows = windows;
  }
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
  if (WiFi.status() == WL_CONNECTED) {
    if (!wasConnected) {
      Serial.print("wifi connected, ip ");
      Serial.println(WiFi.localIP());
      wasConnected = true;
    }
    return;
  }
  if (wasConnected) {
    Serial.println("wifi lost");
    wasConnected = false;
  }
  if (millis() - lastWifiAttempt < 15000) return;
  Serial.println("wifi: trying again...");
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
  // Acceptable here because we only READ a public number; nothing secret is sent.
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
    Serial.print(" in a row), keeping last count ");
    Serial.print(visitorCount);
    Serial.print("  ");
    printWindows(windowsFor(visitorCount));
    return;  // leave the windows exactly as they were
  }

  failedChecksInARow = 0;
  digitalWrite(STATUS_LED, HIGH);  // orange light off = all good
  bool changed = (result != visitorCount);
  visitorCount = result;
  showWindows(windowsFor(visitorCount));
  if (changed) sendToSecondBoard();  // don't wait for the next 1 s repeat

  Serial.print("live: ");
  Serial.print(visitorCount);
  Serial.print(visitorCount == 1 ? " visitor   " : " visitors  ");
  printWindows(windowsFor(visitorCount));
}

// ---------- typed commands (backup demo) ----------

void readSerialCommands() {
  if (Serial.available() == 0) return;
  String typed = Serial.readStringUntil('\n');
  typed.trim();
  if (typed.length() == 0) return;

  if (typed == "d") {
    demoMode = true;
    Serial.println("DEMO MODE: type 0-16 to set windows, l to go live");
  } else if (typed == "l") {
    demoMode = false;
    Serial.println("LIVE MODE: asking the website again");
    lastCheckTime = 0;  // check right away
  } else if (demoMode) {
    visitorCount = max(0, (int)typed.toInt());
    showWindows(windowsFor(visitorCount));
    sendToSecondBoard();
    Serial.print("demo: ");
    Serial.print(visitorCount);
    Serial.print(" visitors  ");
    printWindows(windowsFor(visitorCount));
  } else {
    Serial.println("type d for demo mode first");
  }
}

// ---------- main ----------

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(100);  // typed commands arrive all at once; don't wait long

  // UART to the nRF52840: 9600 baud, transmit only, on D6. (Same as the tested sketch.)
  Serial1.begin(9600, SERIAL_8N1, -1, UART_TX_PIN);

  for (int i = 0; i < WINDOWS_HERE; i++) {
    pinMode(WINDOW_PINS[i], OUTPUT);
    digitalWrite(WINDOW_PINS[i], LOW);
  }
  pinMode(STATUS_LED, OUTPUT);
  digitalWrite(STATUS_LED, LOW);  // offline until the first good check
  showWindows(0);
  sendToSecondBoard();            // start the building dark on both boards
  delay(1000);

  Serial.println("someone is home: live mode, 16 windows (type d for demo mode)");
  startWifi();
}

void loop() {
  readSerialCommands();

  // Keep telling the second board the count, in live AND demo mode.
  if (millis() - lastSendTime >= SEND_EVERY_MS) {
    lastSendTime = millis();
    sendToSecondBoard();
  }

  if (demoMode) return;  // in demo mode the website is ignored

  keepWifiAlive();

  // millis() counts milliseconds since the board turned on.
  // This "has enough time passed?" pattern keeps the loop running
  // (reading the keyboard, repeating the count) instead of sitting inside delay().
  if (millis() - lastCheckTime >= CHECK_EVERY_MS || lastCheckTime == 0) {
    lastCheckTime = millis();
    checkWebsite();
  }
}
