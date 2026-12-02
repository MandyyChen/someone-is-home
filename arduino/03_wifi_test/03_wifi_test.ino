// Someone Is Home — Stage 3: Wi-Fi test
// Board: Seeed Studio XIAO ESP32C6
//
// Goal: connect to Wi-Fi and print what happened. Nothing else.
//
// Before uploading:
//   1. In this sketch folder, copy secrets.example.h and rename the copy to secrets.h
//   2. Put your Wi-Fi name and password in secrets.h
//   secrets.h is listed in .gitignore, so your password never ends up on GitHub.
//
// The ESP32-C6 only speaks 2.4 GHz Wi-Fi. School "enterprise" networks that ask
// for a username (like YaleSecure) won't work. A phone hotspot is the easiest option.

#include <WiFi.h>      // comes with the ESP32 board package, nothing to install
#include "secrets.h"   // your WIFI_NAME and WIFI_PASSWORD live here

// Turn WiFi.status() codes into words so the Serial Monitor is readable.
const char* statusName(wl_status_t status) {
  switch (status) {
    case WL_CONNECTED:       return "connected";
    case WL_NO_SSID_AVAIL:   return "network not found (name typo? 5 GHz only? hotspot off?)";
    case WL_CONNECT_FAILED:  return "connection failed (wrong password?)";
    case WL_CONNECTION_LOST: return "connection lost";
    case WL_DISCONNECTED:    return "disconnected / still trying";
    case WL_IDLE_STATUS:     return "idle";
    default:                 return "unknown";
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.print("connecting to ");
  Serial.println(WIFI_NAME);

  WiFi.mode(WIFI_STA);                     // STA = "station": join an existing network
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);

  // Wait up to 20 seconds, printing a dot every half second.
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 20000) {
    Serial.print(".");
    delay(500);
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());   // the address your router/hotspot gave the board
    Serial.print("signal strength (RSSI): ");
    Serial.print(WiFi.RSSI());        // closer to 0 is better. -50 great, -80 weak.
    Serial.println(" dBm");
  } else {
    Serial.print("could not connect: ");
    Serial.println(statusName(WiFi.status()));
  }
}

void loop() {
  // Every 5 seconds, report whether we're still connected.
  Serial.print("wifi: ");
  Serial.println(statusName(WiFi.status()));
  delay(5000);
}
