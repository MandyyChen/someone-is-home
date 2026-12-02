# Someone Is Home

*Mandy Chen, 2026. Light, paper, wood, microcontroller, and a website.*

A small apartment building sits on my shelf. Most nights it's dark. Then a window turns on, warm and yellow behind a sheet of paper, and I know that somewhere, someone is looking at my website.

I make a lot of things for the internet, and the internet is strangely quiet. People come to [mandyychen.com](https://mandyychen.com), look around, and leave, and I never feel any of it. Analytics can tell me how many, but a number never feels like a person was there. I wanted to feel it the way you feel a neighbor coming home: a light switching on across the street, nothing more.

Each window in the building is one visitor, here right now. When someone arrives, a window lights up. When another person comes, another one does. When they leave, their window goes dark again. Over a day the building fills and empties, a small record of an otherwise invisible community passing through a space I made.

My website is my digital home. This building is its physical counterpart, a digital home living inside my real one.

It doesn't count, rank, or notify. It doesn't know who anyone is, where they are, or how long they stayed last time. A visitor here is only a lit window, and only for as long as they're around. I'm not interested in how popular the site is. I want the people who stop by to have a small, temporary presence in my room.

There's also a button. Pressing it plays a short music-box melody I wrote for the building. It has nothing to do with the visitors. It's just for whoever is in the room with it.

### Where it comes from

Earlier this year I built *coming home*, a cardboard house whose window lit up after you stepped on the mat, rang the bell, and knocked. That piece was about my own arrival. *Someone Is Home* keeps the same language, a small building and a lit window, and turns it around: now the light means someone else has come in.

It sits alongside work I love:
- Natalie Jeremijenko's *Dangling String* (*Live Wire*, 1995), a string that twitched with the traffic on Xerox PARC's network ([Weiser & Brown](https://calmtech.com/papers/designing-calm-technology), [SIGGRAPH](https://history.siggraph.org/?p=26159))
- Alexandra Deschamps-Sonsino's *Good Night Lamp*, little houses that light up when someone you love gets home ([Make](https://makezine.com/2013/04/04/alexandra-deschamps-sonsino-making-the-good-night-lamp/))
- Jonathan Harris and Sep Kamvar's *We Feel Fine* (2006), which showed the people behind internet data ([project](https://jonathanharris.org/we-feel-fine))

### Questions I'm sitting with

- How can invisible digital activity become something we physically feel?
- Can technology communicate presence without displaying information?
- What does it mean to occupy a digital space?

---

### How it's made

While a page on my site is open, the browser quietly says "still here" every few seconds using a random, throwaway id. The site keeps track of who has checked in recently. An ESP32 microcontroller inside the building asks how many people are home and lights that many windows.

To build your own, start with the [build guide](documentation/build-guide.md), the [wiring diagram](schematics/wiring.svg), and the [website code](website-integration/).

*Made for Hardware for People at Yale, Fall 2026.*
