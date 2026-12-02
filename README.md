# Someone Is Home

A miniature apartment building whose windows light up when people are visiting my website, [mandyychen.com](https://mandyychen.com).

Each lit window is someone on the site right now. As people arrive and leave, the building fills with light and empties again. It sits in my room as a quiet piece of decor: no numbers, no notifications, just the feeling that someone is home.

*Final project for Hardware for People, Yale, Fall 2026. By Mandy Chen.*

> **[to do: photo or GIF of the working prototype]**

---

## Why

A lot of what I make lives on the internet. People visit my website, look around, and leave, and I never feel any of it. Analytics can count them, but a count doesn't feel like a person was there.

My website is my digital home, and this building is its physical counterpart. Instead of turning visitors into a number on a dashboard, it gives each of them a small, temporary physical presence: a warm window in a building on my shelf.

**This is not an analytics tool.** It doesn't measure how popular my site is. It collects almost nothing about visitors (no names, no locations, no cookies), only whether a page is open right now.

Questions I'm working with:
- How can invisible digital activity become something we physically experience?
- Can physical computing create a sense of community on the internet?
- Can technology communicate presence without explicitly displaying information?
- What does it mean to occupy a digital space?

### Where it comes from

Earlier this semester I built *coming home*: a cardboard house whose window lit up after you stepped on the mat, rang the bell, and knocked. That piece was about my own arrival. Someone Is Home keeps the same language (a small building, a lit window, arriving) and turns it around: now the light means someone else has entered a space I made.

### Precedents

- **Dangling String / Live Wire**, Natalie Jeremijenko, 1995. A string on a motor at Xerox PARC that twitched with Ethernet traffic, making an invisible network physically perceptible. Mark Weiser and John Seely Brown's example of "calm technology." [Paper](https://calmtech.com/papers/designing-calm-technology) · [SIGGRAPH 1995 archive](https://history.siggraph.org/?p=26159)
- **Good Night Lamp**, Alexandra Deschamps-Sonsino (prototype 2005, product 2012–13). Connected house-shaped lamps: turn on yours and the little lamps of people you love turn on too. Presence through architecture and light, without words. [Make](https://makezine.com/2013/04/04/alexandra-deschamps-sonsino-making-the-good-night-lamp/) · [designboom](https://www.designboom.com/technology/physical-social-networking-with-good-night-lamps/)
- **We Feel Fine**, Jonathan Harris and Sep Kamvar, 2006. Collected "I feel…" sentences from blogs and turned them into an explorable crowd of particles, showing the people behind internet data. In MoMA's collection. [Project page](https://jonathanharris.org/we-feel-fine)

---

## How it works

```
someone opens mandyychen.com
        │  every 10 s while the tab is visible: POST /api/presence {"id": "<random>"}
        ▼
Next.js API route on Vercel ──► Upstash Redis
  (website-integration/)         "id X was last seen at time T"
        ▲
        │  every 2 s: GET /api/presence  →  {"active": 2}
        │
XIAO ESP32C6 over Wi-Fi ──► lights 2 of 3 windows
```

| Online | Building |
|---|---|
| A visitor arrives | one window lights |
| They stay | it stays lit |
| Another visitor arrives | another window lights |
| A visitor leaves | their window goes dark ~30 s later |
| Nobody's there | dark (later: a soft ambient glow) |
| Button pressed | a short music-box melody plays |
| Pressed again | melody stops |

The melody is separate from visitors on purpose. No sound when people arrive.

**What it counts:** browser tabs that have the site open and visible, not unique people. One person on a laptop and a phone lights two windows. Details in [`website-integration/README.md`](website-integration/README.md).

---

## Hardware

| Part | Qty | Notes |
|---|---|---|
| Seeed Studio XIAO ESP32C6 | 1 | Wi-Fi 2.4 GHz, 3.3 V logic |
| LEDs (warm yellow) | 3 | one per window, more later |
| 220 Ω resistors | 3 | one per LED |
| Breadboard + jumper wires | | |
| USB-C data cable | 1 | power + programming |
| Passive piezo buzzer | 1 | optional |
| Push button | 1 | optional |

![wiring diagram](schematics/wiring.svg)

| XIAO pin | Connects to |
|---|---|
| D0 | 220 Ω → window 1 LED (+), LED (–) → GND |
| D1 | 220 Ω → window 2 LED (+), LED (–) → GND |
| D2 | 220 Ω → window 3 LED (+), LED (–) → GND |
| D3 | buzzer (+), buzzer (–) → GND *(optional)* |
| D4 | button, other side → GND *(optional)* |
| GND | breadboard ground rail |

---

## Repository

```text
someone-is-home/
├── arduino/
│   ├── 01_led_test/             Stage 1: each LED on in turn
│   ├── 02_visitor_simulation/   Stage 2: type a visitor count in the Serial Monitor
│   ├── 03_wifi_test/            Stage 3: join Wi-Fi and print the result
│   ├── 04_live_visitor_mvp/     Stage 6: real website visitors → LEDs
│   └── 05_melody_button/        Stage 7 (optional): button plays/stops a melody
├── website-integration/         the API route + browser component used on mandyychen.com
├── schematics/wiring.svg
└── documentation/build-guide.md step-by-step instructions, tests, troubleshooting
```

The live website code runs in my portfolio repo; `website-integration/` holds copies to read and reuse.

## Reproduce it

1. **Electronics, offline.** Follow [`documentation/build-guide.md`](documentation/build-guide.md), Stages 1–2. Needs only Arduino IDE with the *esp32 by Espressif* board package (3.x), board **XIAO_ESP32C6**.
2. **Wi-Fi.** Stage 3. In each Wi-Fi sketch folder, copy `secrets.example.h` to `secrets.h` and add your network. `secrets.h` is git-ignored.
3. **Website + backend.** Needs a Next.js site on Vercel plus a free Upstash Redis database from the Vercel Marketplace; see [`website-integration/README.md`](website-integration/README.md). No other accounts and no cost at this scale.
4. **Live.** Stage 6: point `PRESENCE_URL` at your site and upload `04_live_visitor_mvp`.

---

## Process

**Milestone 1: research + proposal.** Done. Concept, precedents, data plan.
**Milestone 2: non-computational prototype.** Paper facade with three windows, lit by hand.
> **[to do: prototype photos + what testers said]**

**Milestone 3: electronic prototype.** In progress.
- [x] Sketches for stages 1–7 written; all compile for XIAO ESP32C6 (esp32 core 3.3.12)
- [x] Backend + website tracking written and tested locally
- [ ] LEDs wired and tested on the board
- [ ] Backend deployed with Upstash connected
- [ ] Phone visit → window lights, end to end
> **[to do: breadboard photo + demo video]**

**Milestone 4: final building.** Weekend: choose the structure (leaning toward a 3×3 apartment block), laser cut it, add internal dividers so light doesn't bleed between windows, diffuse with vellum, hide the electronics in a removable base, add the button + melody.
> **[to do]**

## Status

Electronic MVP written, not yet tested on hardware. Updated 2026-12-02.
