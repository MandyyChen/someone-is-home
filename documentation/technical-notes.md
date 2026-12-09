# Technical notes

*Someone Is Home* turns a behavior that leaves no physical trace, people visiting my websites, into light inside a miniature apartment building.

| | |
|---|---|
| **Input** | Presence: a browser tab that has one of my sites open and visible right now |
| **Data collection** | Each open tab sends an anonymous "still here" heartbeat every 10 seconds to a small API on mandyychen.com |
| **Processing** | A XIAO ESP32C6 inside the building asks the API every 2 seconds what the building should show |
| **Communication** | The ESP32C6 passes the state for the upper windows to a second microcontroller, a XIAO nRF52840, over UART |
| **Output** | 16 apartment windows, each lit by its own independently controlled LED |
| **Intention** | Making invisible digital presence tangible: a shared building that fills and empties as people come and go |

## The building

- **Facade:** white foam board, about 20 cm wide.
  - A 4 × 4 grid of apartments over a plain ground-floor lobby, standing on a white base.
  - Each window is a 3D-printed white frame, 44 × 44 mm, around a 36 × 36 mm opening.
- **Compartments:** behind every window is its own compartment of black foam board, about 5 cm deep, so light from one apartment doesn't bleed into the next.
- **Residents:** small 3D-printed cats and potted plants live in some apartments and on the lobby, so the building reads as inhabited before any light comes on.
- **Electronics:** the circuit sits behind the building. Each LED reaches its own apartment through an extension lead.

## The dual-microcontroller circuit

Sixteen independent windows need sixteen output pins. One XIAO ESP32C6 has eleven usable pins, and one of those carries the link to the second board. So the circuit splits the building across two XIAO boards.

| | XIAO ESP32C6 (primary) | XIAO nRF52840 (secondary) |
|---|---|---|
| Role | Joins Wi-Fi, reads the website, drives windows 1–8 | Listens to the ESP32C6, drives windows 9–16 |
| Window pins | D1, D2, D3, D4, D5, D0, D7, D10 | D1, D2, D3, D4, D5, D0, D8, D10 |
| UART | D6 → TX | D7 ← RX |

- **The LEDs:** every window LED has its own 330 Ω current-limiting resistor in series. Each LED is switched on and off by its own pin.
- **Ground:** both boards share a common ground, which the UART link needs to work.
- **Power:** each board is powered separately over USB-C. Their supply pins are not tied together.

### UART between the boards

The link runs at 9600 baud, one way, from the ESP32C6 to the nRF52840.

**Count protocol (first version).** One raw byte, 0–16: the number of visitors. The nRF52840 lights windows 9 and up once the count passes 8.

**Window protocol (current).** A 3-byte frame carries the exact on/off state of windows 9–16:

```
0xA0 | low nibble    0xB0 | high nibble    0xC0 | (low XOR high)
```

- Every byte names its role in its top four bits, so the receiver can never fall out of step.
- The last byte is a check: a frame is ignored unless it adds up, so a garbled byte can't light the wrong window.
- The ESP32C6 repeats the frame twice a second, so the nRF52840 catches up within a moment if it restarts.
- The receiver still accepts the old single-byte count, so the earlier sketches keep working with it.

## The website side

- **Heartbeats:** while a page on mandyychen.com or bymandychen.com is open and visible, the tab sends a heartbeat with a random id.
  - The id lives in `sessionStorage`: this tab only, deleted when it closes.
- **Storage:** the API keeps those ids in Upstash Redis with the time each was last seen.
- **Leaving:** a visitor who stops sending for 30 seconds has left.
- **Counting:** the API counts tabs, not people. One person with the site open on a laptop and a phone is two windows.
- **What the board reads:** a single answer, for example:

  ```json
  {"active": 3, "mode": "presence", "windows": "1110000000000000"}
  ```

  `windows` is the whole building, window 1 first.
- **Presence mode:** the API lights one window per visitor, up to 16.
- **Play mode:** set by the digital twin (below).
- **The board itself:** the ESP32C6 only reads, so it is never counted as a visitor.
- **Privacy:** no names, cookies, locations or analytics.
  - To stop spam, the server keeps a hashed version of each visitor's network address for one minute.

## The digital twin

[bymandychen.com/someone-is-home](https://bymandychen.com/someone-is-home) shows an SVG drawing of the same building, with the same windows, residents and proportions. It reads the same API every 2 seconds, so the drawing and the building always agree.

The twin has two modes:
- **Presence:** each lit window is someone on my websites.
- **Play:** visitors click windows on the drawing to switch the real LEDs on and off.
  - Everyone with the twin open sees the change.
  - After 90 seconds with no clicks, the building returns to presence on its own.

The code for the API and the twin is in [`website-integration/`](../website-integration/).

## Sketches

| Folder | Board | What it does |
|---|---|---|
| `01`–`03` | ESP32C6 | First steps with three LEDs: LED test, simulated visitors, Wi-Fi |
| `04_live_visitor_mvp` | ESP32C6 | Live visitor count, 16 windows, count protocol |
| `05_melody_button` | ESP32C6 | A music-box melody on a button, from the proposal. Not part of this version: its pins now light windows. |
| `06_sender_test_esp32c6` | ESP32C6 | Counts 0 → 16 on a loop, no internet needed |
| `07_receiver_nrf52840` | nRF52840 | Receiver for the count protocol |
| `08_twin_sender_esp32c6` | ESP32C6 | Presence + play, window protocol |
| `09_twin_receiver_nrf52840` | nRF52840 | Receiver for the window protocol (also accepts the count protocol) |

Both live sketches (`04` and `08`) can also run with no internet. Typing `d` and then a number into the Serial Monitor lights that many windows.

Wi-Fi details live in a `secrets.h` file next to each sketch. A `secrets.example.h` template is included, and `secrets.h` is git-ignored.

## Status

**Done and tested:**
- All 16 LEDs.
- The UART link between the two boards: the `06` + `07` sweep lights every window in order.
- The website API and the digital twin, including play mode, on the live sites.

**Written and compiling, not yet run on the building:**
- The live 16-window sketches: `04`, and `08` + `09`.

**In progress:**
- Final assembly of the building: LEDs into their compartments, diffusion, and hiding the circuit.
