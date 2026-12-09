// Someone Is Home — two-board hardware test (FALLBACK DEMO, no internet needed)
// Board: Seeed Studio XIAO ESP32C6  (Arduino IDE board: XIAO_ESP32C6)
//
// Counts 0 → 16 every half second: lights windows 1–8 here and sends each count
// to the nRF52840 over UART (one raw byte on D6), which lights windows 9–16.
// Then pauses 2 s and starts again. This is the exact sketch that was tested
// with all 16 LEDs. Pair it with 07_receiver_nrf52840 on the second board.

const int ledPins[] = {
  D1, D2, D3, D4,
  D5, D0, D7, D10
};

void setup() {
  Serial1.begin(9600, SERIAL_8N1, -1, D6);

  for (int i = 0; i < 8; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }
}

void loop() {
  for (int count = 0; count <= 16; count++) {
    for (int i = 0; i < 8; i++) {
      digitalWrite(ledPins[i],
        count > i ? HIGH : LOW);
    }

    Serial1.write((uint8_t)count);
    delay(500);
  }

  delay(2000);
}
