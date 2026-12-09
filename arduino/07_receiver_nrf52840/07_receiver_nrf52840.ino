// Someone Is Home — receiver for windows 9–16 (already uploaded and working)
// Board: Seeed Studio XIAO nRF52840 (the "No Updates" board option that worked)
//
// Reads one raw byte (0–16) from the ESP32C6 on D7 (RX) and lights windows 9–16.
// Works with BOTH the live sketch (04) and the test sketch (06). No changes needed.

const int ledPins[] = {
  D1, D2, D3, D4,
  D5, D0, D8, D10
};

void setup() {
  Serial1.begin(9600);

  for (int i = 0; i < 8; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }
}

void loop() {
  while (Serial1.available()) {
    int count = Serial1.read();

    if (count >= 0 && count <= 16) {
      for (int i = 0; i < 8; i++) {
        digitalWrite(ledPins[i],
          count > i + 8 ? HIGH : LOW);
      }
    }
  }
}
