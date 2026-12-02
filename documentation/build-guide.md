# Build guide: one stage at a time

Each stage adds one new idea and ends with a test. Don't move on until the test passes: if Stage 1 isn't working, nothing after it will.

| Stage | What you learn | Sketch | Needs internet? |
|---|---|---|---|
| 1 | Wiring LEDs, digital output | `arduino/01_led_test` | no |
| 2 | One number controls the windows | `arduino/02_visitor_simulation` | no |
| 3 | Joining Wi-Fi | `arduino/03_wifi_test` | yes |
| 4–5 | Backend + website tracking | `website-integration/` | yes |
| 6 | Real visitors → LEDs (the MVP) | `arduino/04_live_visitor_mvp` | yes |
| 7 | Optional: melody on a button | `arduino/05_melody_button` | no |

---

## Before you start: Arduino IDE setup (once)

1. **Board package.** Arduino IDE → **Tools → Board → Boards Manager** → search `esp32` → **esp32 by Espressif Systems**. Version 3.x is needed (this project was compiled with 3.3.12).
2. **Pick the board.** **Tools → Board → esp32 → XIAO_ESP32C6**.
3. **Plug in** the XIAO with a USB-C cable that carries data (some cables are charge-only; if no port shows up, try another cable).
4. **Pick the port.** **Tools → Port** → the COM port that appears when you plug the board in.
5. **USB CDC On Boot: Enabled** (Tools menu). This is what lets `Serial.print` reach the Serial Monitor over USB. It's the default for this board, but check it if the monitor stays blank.
6. Open a sketch by double-clicking its `.ino` file. Arduino requires each sketch to live in a folder with the same name, which is why every sketch here has its own folder.

**Upload won't start / "No serial data received"?** Hold the tiny **B** (BOOT) button on the XIAO, plug in the USB cable, let go, then upload again.

---

## Stage 1: three LEDs

### What you need
- XIAO ESP32C6, breadboard, 3 LEDs, 3 resistors (220 Ω), jumper wires

### Why a resistor?
An LED has almost no resistance once it turns on, so without something limiting the current it would pull as much as the pin can give and burn out (and possibly damage the pin). A resistor in series sets a safe current.

The XIAO's pins output **3.3 V**. A yellow or red LED uses about **2.0 V** of that, so the resistor gets the other 1.3 V:

> current = 1.3 V ÷ 220 Ω ≈ **6 mA**: bright enough, and well within what the pin can supply.

| Resistor | Current (yellow LED) | Notes |
|---|---|---|
| 220 Ω (red-red-brown) | ~6 mA | **use this** |
| 330 Ω (orange-orange-brown) | ~4 mA | a bit dimmer, totally fine |
| 1 kΩ (brown-black-red) | ~1.3 mA | dim, but works for testing |
| under 100 Ω | too much | don't |

White or blue LEDs need about 3.0 V, leaving only 0.3 V for the resistor, so they'll be dim with 220 Ω. Use 100 Ω for those.

### LED polarity
LEDs only work one way around.
- **Long leg = + (anode)** → goes toward the pin (through the resistor)
- **Short leg = – (cathode)** → goes to **GND**. The rim of the LED also has a small flat edge on this side.

If an LED doesn't light, flip it first. Backwards does no harm.

### What is GND?
GND (ground) is the "return" side of the circuit, 0 V. Current flows out of the pin, through the resistor and LED, and back into GND. Every LED needs its own path back to GND, so run one wire from the XIAO's GND pin to the breadboard's **– rail** (blue line) and plug each LED's short leg into that rail.

### Wiring

![wiring diagram](../schematics/wiring.svg)

| From | Through | To |
|---|---|---|
| XIAO **D0** | 220 Ω resistor | LED 1 long leg; LED 1 short leg → GND rail |
| XIAO **D1** | 220 Ω resistor | LED 2 long leg; LED 2 short leg → GND rail |
| XIAO **D2** | 220 Ω resistor | LED 3 long leg; LED 3 short leg → GND rail |
| XIAO **GND** | jumper | breadboard – rail |

Breadboard reminder: the 5 holes in each short row are connected to each other; the gap down the middle separates the two sides; the long rails on the edges are connected along their length.

Why D0, D1, D2? They sit next to each other, and they aren't used for anything special on this board (they aren't used for booting or for the built-in USB).

### Upload + test
Open `arduino/01_led_test/01_led_test.ino`, click **Upload** (→ arrow), then open **Tools → Serial Monitor** at **115200** baud.

**Pass:** LED 1, then 2, then 3 light up half a second apart, all stay on for a second, all turn off, repeat. The monitor prints `window 1 on`, etc.

### Code, line by line
- `const int WINDOW_PINS[] = {D0, D1, D2};` is a list of the three pins, so we can loop over them instead of writing everything three times.
- `pinMode(pin, OUTPUT)` tells the chip "I'll be sending voltage out of this pin."
- `digitalWrite(pin, HIGH)` puts 3.3 V on the pin (LED on); `LOW` puts 0 V on it (off).
- `delay(500)` pauses for 500 ms. Fine for a test; later we'll stop using it.
- `setup()` runs once at power-on; `loop()` runs forever after.

### Troubleshooting
| Symptom | Check |
|---|---|
| One LED never lights | flip it; is its resistor in the same row as the LED leg? |
| None light | is GND connected to the rail? Did the upload say "Done"? |
| Monitor is blank | baud = 115200? USB CDC On Boot = Enabled? Press the R (reset) button |
| Upload fails | other COM port; hold B while plugging in; try another cable |

---

## Stage 2: simulated visitors

### The idea
Everything after this is about one number: **`visitorCount`**. Window *n* is lit when `visitorCount` is at least *n*. Right now you type the number. In Stage 6, the website supplies it, and the rest of the code doesn't change.

```cpp
void showVisitors(int count) {
  for (int i = 0; i < NUMBER_OF_WINDOWS; i++) {
    if (count > i) digitalWrite(WINDOW_PINS[i], HIGH);  // someone's here
    else           digitalWrite(WINDOW_PINS[i], LOW);   // empty
  }
}
```

With `count = 2`: window 0 (`2 > 0`) on, window 1 (`2 > 1`) on, window 2 (`2 > 2`) off.

### Test
Upload `02_visitor_simulation`, open the Serial Monitor, set the line ending dropdown to **Newline**, then type each of these and press Enter:

| Type | Expect |
|---|---|
| `0` | all dark |
| `1` | window 1 |
| `2` | windows 1–2 |
| `3` | all three |
| `7` | all three (more visitors than windows) |

This is your **offline demo**: it works with no Wi-Fi at all.

---

## Stage 3: Wi-Fi

### Keep the password out of GitHub
1. In `arduino/03_wifi_test/`, copy `secrets.example.h` and name the copy **`secrets.h`**.
2. Put your network name and password in `secrets.h`.
3. `secrets.h` is listed in `.gitignore`, so git never sees it. Only the example file (with fake values) is on GitHub.

Arduino IDE shows `secrets.h` as a second tab when you open the sketch.

### Which network?
- The ESP32-C6 only uses **2.4 GHz** Wi-Fi.
- Networks that ask for a **username + password** (YaleSecure, eduroam) won't work.
- **Use your phone's hotspot for class.** iPhone: Settings → Personal Hotspot → turn on **Maximize Compatibility** (this forces 2.4 GHz), and keep that screen open while the board connects. Android: set the hotspot band to 2.4 GHz.

### Test
Upload `03_wifi_test`, open the Serial Monitor.

**Pass:**
```
connecting to my-hotspot
.....
connected!
IP address: 172.20.10.3
signal strength (RSSI): -48 dBm
```

| Message | Meaning |
|---|---|
| `network not found` | typo in the name (it's case-sensitive), hotspot asleep, or 5 GHz only |
| `connection failed` | wrong password |
| dots forever, then `disconnected` | too far away, or an enterprise network |
| `-80 dBm` or lower | weak signal; move closer |

---

## Stages 4–5: backend + website

See [`website-integration/README.md`](../website-integration/README.md) for how it works, the setup clicks, and how to test the backend with no hardware at all.

In short: the website sends "still here" every 10 s from each open tab; the server remembers the last heartbeat per tab in Upstash Redis; `GET https://mandyychen.com/api/presence` returns `{"active": N}`, counting tabs heard from in the last 30 s.

**Test it before touching the ESP32:** open `https://mandyychen.com/api/presence` in a browser, then open the homepage in another tab or on your phone, refresh the first tab, and watch the number go up.

---

## Stage 6: real visitors → LEDs (the MVP)

### What's new
- **`WiFiClientSecure` + `HTTPClient`** make an HTTPS request. Both come with the ESP32 board package; nothing to install.
- **`setInsecure()`** still encrypts the connection but skips verifying the site's certificate. We only *read* a public number, so that tradeoff is acceptable here. Never do it for anything that sends passwords.
- **Reading the reply.** The site answers `{"active":2}`. Instead of installing a JSON library, the code finds `"active":` and reads the number after it.
- **`millis()` instead of `delay()`.** `millis()` is how many milliseconds the board has been on. "If 2000 ms have passed since the last check, check again" lets `loop()` keep running in between (reading your typed commands, and later playing music).

### Failures are not zero
If the request fails (Wi-Fi drops, the site is down), `fetchVisitorCount()` returns **-1**, not 0. On -1 the windows **stay as they were** and the XIAO's tiny orange LED turns on. That way "I can't reach the internet" never looks like "everyone left". When a check succeeds again, the orange LED turns off.

If Wi-Fi drops, the sketch tries to rejoin every 15 seconds on its own.

### Setup + upload
1. Copy `secrets.example.h` → `secrets.h` in `arduino/04_live_visitor_mvp/` and fill it in.
2. Check `PRESENCE_URL` at the top of the sketch.
3. Upload and open the Serial Monitor.

### Test the whole pipeline
1. Close every tab that has mandyychen.com open. Wait ~30 s.
   → `live: 0 visitors   [  ] [  ] [  ]`
2. Open mandyychen.com on your phone.
   → within a few seconds: `live: 1 visitor    [on] [  ] [  ]`
3. Open it on a laptop too. → 2 windows.
4. Lock your phone (or switch apps). → about 30 s later, back to 1.
5. Turn off the hotspot. → `check failed ... keeping last count`, orange LED on, windows unchanged.
6. Turn it back on. → reconnects, orange LED off.

### Backup demo (if the room's internet fails)
In the Serial Monitor type `d` + Enter for **demo mode**, then `0`–`3` to set the windows by hand. Type `l` to go back to live.

### How often should it ask?
`CHECK_EVERY_MS = 2000` (2 s) for demos. For everyday use in your room set it to `10000`: windows react within ~10 s, and it stays well inside the database's free tier (2 s all month ≈ 1.3M requests; the free tier is 500K; 10 s ≈ 260K).

### Troubleshooting
| Serial Monitor says | Meaning |
|---|---|
| `website answered with code -1` | couldn't connect at all: Wi-Fi, DNS, or a typo in the URL |
| `code 404` | URL path wrong, or the website change isn't deployed yet |
| `code 503` | the site is up but the database isn't connected (check Vercel → Storage) |
| `code 308` / `301` | redirect: use `https://mandyychen.com` (no `www`, no trailing slash) |
| count never goes up | is the website tab **visible**? Background tabs don't count |

---

## Stage 7 (optional): buzzer + button

Only start this once Stage 6 works.

### Active or passive?
| | Active buzzer | Passive buzzer |
|---|---|---|
| Inside | has its own oscillator | just a speaker element |
| Give it steady power | **beeps** at one fixed pitch | silent (maybe one click) |
| Can play melodies? | no, one tone only | **yes**, the board sends the pitch with `tone()` |
| Usually looks like | sealed black bottom, often a sticker on top | green circuit board visible underneath |

**Quick test:** upload `05_melody_button`, wire the buzzer as below, and press the button. A clear little tune → passive. A harsh rattle or a single fixed beep → active (you'd only get beeps, not a melody).

If your buzzer is on a small **module board with 3 pins** (S / + / –), it already has a transistor: wire **–** to GND, **+** to 3V3, and **S** to D3.

### Before wiring it to a pin: check the current
A pin can safely supply about 20 mA. Measure across the buzzer's two legs with a multimeter (Ω setting):
- **Reads open / very high:** it's a **piezo**. It draws almost nothing, so connect it straight to D3 and GND.
- **Reads ~16–42 Ω:** it's a **magnetic** buzzer. On its own it would pull 80–200 mA from the pin. Put a **150–220 Ω resistor** in series (quieter but safe), or drive it through a transistor.
- If it has a **+** marking or a longer leg, that side goes to D3.

The lemon gacha midterm used a buzzer from the same kit, so if that one played different pitches, it's passive.

### Wiring
- Buzzer: **D3** → buzzer + ; buzzer – → **GND**
- Button: **D4** → one leg; the diagonally opposite leg → **GND**

There's no resistor on the button because `pinMode(BUTTON_PIN, INPUT_PULLUP)` turns on a resistor *inside* the chip that holds the pin at HIGH. Pressing the button connects it to GND, so **pressed reads LOW**.

### Debouncing
When metal contacts close they bounce for a few milliseconds, so one press can read as several. The sketch only accepts a new button state once it has stayed the same for 30 ms, and only reacts to the moment it becomes "pressed".

### Not blocking
`tone(pin, frequency)` starts a note and returns immediately; the chip keeps the sound going in hardware. The sketch then watches `millis()` to know when to stop the note and start the next. No `delay()` means the LEDs can keep updating while music plays.

To make it sound plucked like a music box, each note is cut off at 70% of its length. Notes are in the 1000–2100 Hz range, where small piezos sound sweetest. Too harsh? Cover the buzzer's hole with a piece of tape or foam.

### Merging with Stage 6 (weekend)
One catch: each website check takes ~0.3–1 s, and during that time the program waits. The note playing at that moment would hold a little long. The simple fix for the final sketch: **skip website checks while the melody is playing** (it's only ~12 s long).
