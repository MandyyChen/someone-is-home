// Someone Is Home — presence + interactive mode (digital twin), 16 windows
// Board: Seeed Studio XIAO ESP32C6  (Arduino IDE board: XIAO_ESP32C6)
// Pair with: 09_twin_receiver_nrf52840 on the XIAO nRF52840.
//
// Every 2 seconds this board reads the building's state from the website:
//   {"active":3,"mode":"presence","windows":"1110000000000000"}
// "windows" is 16 characters, window 1 first: 1 = lit, 0 = dark.
//   presence mode    → the website lights one window per visitor (first N windows)
//   interactive mode → visitors on mandyychen.com/someone-is-home click windows on/off
// Either way this board just shows "windows": 1–8 here, 9–16 on the nRF52840.
//
// UART protocol to the nRF52840 (9600 baud, D6 → D7), a 3-byte frame:
//   0xA0 | low nibble    0xB0 | high nibble    0xC0 | (low XOR high)
//   bits = windows 9–16, bit 0 = window 9 … bit 7 = window 16.
// Every byte says what it is in its top 4 bits, so the receiver can never get
// out of step, and it only uses a frame whose check nibble matches. A garbled
// byte can't light the wrong window. Sent twice a second, even if unchanged.
//
// This board only READS (GET), so it is never counted as a visitor.
//
// Before uploading: copy secrets.example.h → secrets.h in this folder and fill in your Wi-Fi.
//
// Serial Monitor (115200 baud, line ending "Newline") — backup demo without internet:
//   d       → demo mode: stop asking the website
//   0..16   → (in demo mode) light that many windows
//   l       → back to live mode

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "secrets.h"           // WIFI_NAME, WIFI_PASSWORD

// ---------- settings ----------

const char* PRESENCE_URL = "https://mandyychen.com/api/presence";
const unsigned long CHECK_EVERY_MS = 2000;  // how often to ask the website
const unsigned long SEND_EVERY_MS = 500;    // how often to repeat the frame to the nRF52840

// Windows 1–8 on this board. (Tested wiring: do not change.) D6 = UART TX.
const int WINDOW_PINS[] = {D1, D2, D3, D4, D5, D0, D7, D10};
const int WINDOWS_HERE = 8;
const int TOTAL_WINDOWS = 16;
const int UART_TX_PIN = D6;     // → nRF52840 D7 (RX)

// Orange LED on the XIAO: on = can't reach the website. (LOW = on on this board.)
const int STATUS_LED = LED_BUILTIN;

// ---------- state ----------

bool demoMode = false;
uint16_t windows = 0;            // bit i = window i+1 is lit. What the building shows.
int lastActive = 0;              // visitors, for the Serial Monitor
String lastMode = "presence";
int failedChecksInARow = 0;
bool wasConnected = false;
unsigned long lastCheckTime = 0;
unsigned long lastSendTime = 0;
unsigned long lastWifiAttempt = 0;

// ---------- windows ----------

// The LEDs aren't wired in reading order. This lists them by where they sit on the
// building (top row left to right, then down), so demo mode fills it like the website does.
const int FILL_ORDER[] = {12, 11, 10, 8, 9, 13, 14, 15, 0, 1, 2, 3, 5, 6, 7, 4};

uint16_t firstN(int count) {     // presence-style: light `count` windows in reading order
  count = constrain(count, 0, TOTAL_WINDOWS);
  uint16_t mask = 0;
  for (int i = 0; i < count; i++) mask |= (1u << FILL_ORDER[i]);
  return mask;
}

void showWindows() {
  for (int i = 0; i < WINDOWS_HERE; i++) {
    digitalWrite(WINDOW_PINS[i], (windows >> i) & 1 ? HIGH : LOW);
  }
}

// [##......|#.......]  board 1 | board 2
void printWindows() {
  Serial.print("[");
  for (int i = 0; i < TOTAL_WINDOWS; i++) {
    if (i == WINDOWS_HERE) Serial.print("|");
    Serial.print((windows >> i) & 1 ? "#" : ".");
  }
  Serial.println("]");
}

void sendToSecondBoard() {
  uint8_t bits = (uint8_t)(windows >> 8);   // windows 9–16
  uint8_t low = bits & 0x0F;
  uint8_t high = bits >> 4;
  Serial1.write((uint8_t)(0xA0 | low));
  Serial1.write((uint8_t)(0xB0 | high));
  Serial1.write((uint8_t)(0xC0 | (low ^ high)));
}

// Show a new state on both boards right away.
void apply(uint16_t next) {
  bool changed = (next != windows);
  windows = next;
  showWindows();
  if (changed) sendToSecondBoard();
}

// ---------- Wi-Fi ----------

void startWifi() {
  Serial.print("joining wifi: ");
  Serial.println(WIFI_NAME);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  lastWifiAttempt = millis();
}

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

// Reads the building state. Returns false if anything went wrong
// ("couldn't find out" is not the same as "nobody's home").
bool fetchBuilding(uint16_t &result) {
  if (WiFi.status() != WL_CONNECTED) return false;

  WiFiClientSecure secureClient;
  secureClient.setInsecure();  // encrypted, certificate not checked: we only read a public value

  HTTPClient http;
  http.setTimeout(4000);
  if (!http.begin(secureClient, PRESENCE_URL)) return false;

  int statusCode = http.GET();
  if (statusCode != 200) {
    Serial.print("website answered with code ");
    Serial.println(statusCode);
    http.end();
    return false;
  }
  String body = http.getString();
  http.end();

  // visitors (always there)
  int a = body.indexOf("\"active\":");
  if (a < 0) return false;
  lastActive = body.substring(a + 9).toInt();

  lastMode = body.indexOf("\"interactive\"") >= 0 ? "interactive" : "presence";

  // "windows":"1010…" — 16 characters of 0/1
  int w = body.indexOf("\"windows\":\"");
  if (w < 0) {
    result = firstN(lastActive);   // older website without "windows": count only
    return true;
  }
  String bits = body.substring(w + 11, w + 11 + TOTAL_WINDOWS);
  if (bits.length() != TOTAL_WINDOWS) return false;
  uint16_t mask = 0;
  for (int i = 0; i < TOTAL_WINDOWS; i++) {
    char c = bits.charAt(i);
    if (c == '1') mask |= (1u << i);
    else if (c != '0') return false;
  }
  result = mask;
  return true;
}

void checkWebsite() {
  uint16_t next;
  if (!fetchBuilding(next)) {
    failedChecksInARow++;
    digitalWrite(STATUS_LED, LOW);
    Serial.print("check failed (");
    Serial.print(failedChecksInARow);
    Serial.print(" in a row), keeping windows ");
    printWindows();
    return;  // leave the windows exactly as they were
  }
  failedChecksInARow = 0;
  digitalWrite(STATUS_LED, HIGH);
  apply(next);

  Serial.print(lastMode == "interactive" ? "play:     " : "presence: ");
  Serial.print(lastActive);
  Serial.print(lastActive == 1 ? " visitor   " : " visitors  ");
  printWindows();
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
    lastCheckTime = 0;
  } else if (demoMode) {
    apply(firstN(typed.toInt()));
    Serial.print("demo: ");
    printWindows();
  } else {
    Serial.println("type d for demo mode first");
  }
}

// ---------- main ----------

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(100);
  Serial1.begin(9600, SERIAL_8N1, -1, UART_TX_PIN);  // same as the tested sketch

  for (int i = 0; i < WINDOWS_HERE; i++) {
    pinMode(WINDOW_PINS[i], OUTPUT);
    digitalWrite(WINDOW_PINS[i], LOW);
  }
  pinMode(STATUS_LED, OUTPUT);
  digitalWrite(STATUS_LED, LOW);  // offline until the first good check
  showWindows();
  sendToSecondBoard();
  delay(1000);

  Serial.println("someone is home: presence + play, 16 windows (type d for demo mode)");
  startWifi();
}

void loop() {
  readSerialCommands();

  if (millis() - lastSendTime >= SEND_EVERY_MS) {
    lastSendTime = millis();
    sendToSecondBoard();
  }

  if (demoMode) return;

  keepWifiAlive();

  if (millis() - lastCheckTime >= CHECK_EVERY_MS || lastCheckTime == 0) {
    lastCheckTime = millis();
    checkWebsite();
  }
}
