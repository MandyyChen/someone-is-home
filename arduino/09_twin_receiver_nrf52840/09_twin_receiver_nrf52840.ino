// Someone Is Home — receiver for windows 9–16, framed protocol
// Board: Seeed Studio XIAO nRF52840 (the "No Updates" board option that worked)
// Pair with: 08_twin_sender_esp32c6 on the XIAO ESP32C6.
//
// Listens on D7 (RX) at 9600 baud for 3-byte frames:
//   0xA0 | low nibble    0xB0 | high nibble    0xC0 | (low XOR high)
//   bits: bit 0 = window 9 … bit 7 = window 16
// Each byte names itself in its top 4 bits, so a frame can't be misread, and
// it's only used if the check nibble matches. Anything else is ignored.
//
// It ALSO still understands the old single-byte count (0–16) from sketches 04
// and 06, so the fallback demos keep working with this receiver uploaded.

const int ledPins[] = {
  D1, D2, D3, D4,
  D5, D0, D8, D10
};

int frameStep = 0;     // 0 = waiting, 1 = have low nibble, 2 = have high nibble
uint8_t low = 0;
uint8_t high = 0;

void showBits(uint8_t bits) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(ledPins[i], (bits >> i) & 1 ? HIGH : LOW);
  }
}

void showCount(int count) {   // old protocol: windows 9..count are lit
  for (int i = 0; i < 8; i++) {
    digitalWrite(ledPins[i], count > i + 8 ? HIGH : LOW);
  }
}

void setup() {
  Serial1.begin(9600);

  for (int i = 0; i < 8; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }
}

void loop() {
  while (Serial1.available()) {
    uint8_t b = Serial1.read();
    uint8_t kind = b & 0xF0;
    uint8_t nibble = b & 0x0F;

    if (kind == 0xA0) {
      low = nibble;
      frameStep = 1;
    } else if (kind == 0xB0 && frameStep == 1) {
      high = nibble;
      frameStep = 2;
    } else if (kind == 0xC0 && frameStep == 2) {
      if (nibble == (low ^ high)) showBits((uint8_t)(low | (high << 4)));  // good frame
      frameStep = 0;
    } else {
      frameStep = 0;
      if (b <= 16) showCount(b);  // old single-byte count
    }
  }
}
