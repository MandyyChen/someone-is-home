// Someone Is Home — Stage 2: simulated visitors
// Board: Seeed Studio XIAO ESP32C6
//
// Goal: one number, visitorCount, decides how many windows are lit.
// No Wi-Fi yet. You change the number yourself from the Serial Monitor.
//
// How to use:
//   1. Upload, then open Tools → Serial Monitor at 115200 baud.
//   2. Type a number (0, 1, 2, 3 ...) in the box at the top and press Enter.
//   3. That many windows light up. Anything above 3 lights all three.
//
// Later (Stage 6), visitorCount will come from the website instead of from you.
// Everything else in this sketch stays the same. That's the point of this stage.

const int WINDOW_PINS[] = {D0, D1, D2};
const int NUMBER_OF_WINDOWS = 3;

int visitorCount = 0;  // how many people are on the website right now (pretend, for now)

// Light up the right number of windows for a given visitor count.
// Window 1 is on if there is at least 1 visitor, window 2 if at least 2, and so on.
void showVisitors(int count) {
  for (int i = 0; i < NUMBER_OF_WINDOWS; i++) {
    if (count > i) {
      digitalWrite(WINDOW_PINS[i], HIGH);  // someone is in this window
    } else {
      digitalWrite(WINDOW_PINS[i], LOW);   // this window is empty
    }
  }
}

// Print something like:  visitors: 2   windows: [on] [on] [  ]
void printState(int count) {
  Serial.print("visitors: ");
  Serial.print(count);
  Serial.print("   windows: ");
  for (int i = 0; i < NUMBER_OF_WINDOWS; i++) {
    Serial.print(count > i ? "[on] " : "[  ] ");
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < NUMBER_OF_WINDOWS; i++) {
    pinMode(WINDOW_PINS[i], OUTPUT);
  }
  showVisitors(visitorCount);
  delay(1000);  // give the Serial Monitor a moment to connect
  Serial.println("type a visitor count (0-3) and press Enter");
  printState(visitorCount);
}

void loop() {
  // Serial.available() tells us how many characters you've typed that we haven't read yet.
  if (Serial.available() > 0) {
    String typed = Serial.readStringUntil('\n');  // read everything up to Enter
    typed.trim();                                 // remove spaces / line endings

    if (typed.length() > 0) {
      int newCount = typed.toInt();  // "2" → 2. Text that isn't a number becomes 0.
      if (newCount < 0) {
        newCount = 0;  // you can't have negative visitors
      }
      visitorCount = newCount;
      showVisitors(visitorCount);
      printState(visitorCount);
    }
  }
}
