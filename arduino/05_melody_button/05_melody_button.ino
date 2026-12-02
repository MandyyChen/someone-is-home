// Someone Is Home — Stage 7 (optional): music-box melody on a button
// Board: Seeed Studio XIAO ESP32C6
//
// Press the button: a short original melody plays.
// Press it again while it's playing: it stops.
// This is separate from the visitors on purpose. No sound when people arrive.
//
// Wiring:
//   PASSIVE buzzer:  D3 → buzzer (+)      buzzer (–) → GND
//                    (if your multimeter reads ~16-42 Ω across it, put a 150-220 Ω
//                     resistor in series, see the README before wiring)
//   Button:          D4 → one leg         opposite leg → GND
//                    (no resistor needed: INPUT_PULLUP uses one inside the chip)
//
// Nothing in loop() uses delay(), so later the LEDs can keep updating while music plays.

const int BUZZER_PIN = D3;
const int BUTTON_PIN = D4;

// ---------- the melody ----------
// Notes are frequencies in Hz. High notes (around 1000-2100 Hz) sound more like
// a music box and less like an alarm on a small piezo. 0 means a rest (silence).
// (They start with NOTE_ because names like D6 are already taken: D6 is a pin!)
const int NOTE_C6 = 1047, NOTE_D6 = 1175, NOTE_E6 = 1319;
const int NOTE_G6 = 1568, NOTE_A6 = 1760, NOTE_C7 = 2093;
const int REST = 0;

// An original little waltz. Each note has a length in "beats".
const int MELODY[] = {
  NOTE_E6, NOTE_G6, NOTE_A6, NOTE_G6,   NOTE_E6, NOTE_D6, NOTE_C6,
  NOTE_D6, NOTE_E6, NOTE_G6, NOTE_E6,   NOTE_D6,
  NOTE_C6, NOTE_E6, NOTE_G6, NOTE_C7,   NOTE_A6, NOTE_G6, NOTE_E6,
  NOTE_G6, NOTE_E6, NOTE_D6, NOTE_C6,   NOTE_C6, REST
};
const int BEATS[] = {
  2, 1, 1, 2,       2, 2, 2,
  2, 1, 1, 2,       6,
  2, 1, 1, 2,       2, 2, 2,
  2, 1, 1, 2,       6, 2
};
const int NOTE_COUNT = sizeof(MELODY) / sizeof(MELODY[0]);
const int BEAT_MS = 170;  // speed: smaller = faster

// ---------- melody state ----------
bool melodyPlaying = false;
int currentNote = 0;
unsigned long noteStartTime = 0;
bool noteSounding = false;

// ---------- button debouncing ----------
// A button's metal contacts "bounce" for a few milliseconds when pressed, so one
// press can look like 5 presses. We only believe a new reading once it has stayed
// the same for DEBOUNCE_MS.
const unsigned long DEBOUNCE_MS = 30;
int lastRawReading = HIGH;       // HIGH = not pressed (because of INPUT_PULLUP)
int stableButtonState = HIGH;
unsigned long lastBounceTime = 0;

// Returns true exactly once per real press.
bool buttonWasPressed() {
  int reading = digitalRead(BUTTON_PIN);
  if (reading != lastRawReading) {
    lastBounceTime = millis();     // it changed: start the stability timer over
    lastRawReading = reading;
  }
  if (millis() - lastBounceTime > DEBOUNCE_MS && reading != stableButtonState) {
    stableButtonState = reading;
    if (stableButtonState == LOW) {  // LOW = pressed (button connects pin to GND)
      return true;
    }
  }
  return false;
}

void startMelody() {
  melodyPlaying = true;
  currentNote = 0;
  noteSounding = false;
  Serial.println("melody: play");
}

void stopMelody() {
  melodyPlaying = false;
  noTone(BUZZER_PIN);
  Serial.println("melody: stop");
}

// Called every loop. Starts the next note when it's time; never waits.
void updateMelody() {
  if (!melodyPlaying) return;

  unsigned long noteLength = (unsigned long)BEATS[currentNote] * BEAT_MS;

  if (!noteSounding) {
    // start this note
    if (MELODY[currentNote] != REST) {
      tone(BUZZER_PIN, MELODY[currentNote]);
    }
    noteStartTime = millis();
    noteSounding = true;
  }

  unsigned long elapsed = millis() - noteStartTime;

  // A music box note is plucked, not held: cut the sound a bit early.
  if (elapsed >= noteLength * 0.7) {
    noTone(BUZZER_PIN);
  }

  // move to the next note
  if (elapsed >= noteLength) {
    currentNote++;
    noteSounding = false;
    if (currentNote >= NOTE_COUNT) {
      stopMelody();  // played once through, then quiet again
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  delay(1000);
  Serial.println("press the button to play / stop");
}

void loop() {
  if (buttonWasPressed()) {
    if (melodyPlaying) {
      stopMelody();
    } else {
      startMelody();
    }
  }
  updateMelody();
}
