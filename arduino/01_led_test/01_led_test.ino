// Someone Is Home — Stage 1: LED test
// Board: Seeed Studio XIAO ESP32C6
//
// Goal: prove all three LEDs are wired correctly.
// Each LED turns on one after another, then they all turn off, forever.
//
// Wiring (one per LED):
//   pin D0 → 220 Ω resistor → LED long leg (+)   LED short leg (–) → GND
//   pin D1 → 220 Ω resistor → LED long leg (+)   LED short leg (–) → GND
//   pin D2 → 220 Ω resistor → LED long leg (+)   LED short leg (–) → GND

// Which pin each window LED is plugged into.
// D0, D1, D2 are names the XIAO board package already knows,
// so we don't have to remember the chip's internal GPIO numbers.
const int WINDOW_PINS[] = {D0, D1, D2};
const int NUMBER_OF_WINDOWS = 3;

// setup() runs once, when the board powers on or after you upload.
void setup() {
  Serial.begin(115200);  // open the Serial Monitor at 115200 baud to see messages

  // Tell the board these pins are OUTPUTS (we send voltage out of them).
  for (int i = 0; i < NUMBER_OF_WINDOWS; i++) {
    pinMode(WINDOW_PINS[i], OUTPUT);
    digitalWrite(WINDOW_PINS[i], LOW);  // start with every window dark
  }

  Serial.println("LED test starting");
}

// loop() runs over and over, forever, after setup() finishes.
void loop() {
  // Turn the windows on one at a time.
  for (int i = 0; i < NUMBER_OF_WINDOWS; i++) {
    digitalWrite(WINDOW_PINS[i], HIGH);  // HIGH = 3.3 V out of the pin = LED on
    Serial.print("window ");
    Serial.print(i + 1);
    Serial.println(" on");
    delay(500);  // wait half a second (500 milliseconds)
  }

  delay(1000);  // all three on for a second

  // Turn them all off.
  for (int i = 0; i < NUMBER_OF_WINDOWS; i++) {
    digitalWrite(WINDOW_PINS[i], LOW);  // LOW = 0 V = LED off
  }
  Serial.println("all windows off");

  delay(1000);
}
