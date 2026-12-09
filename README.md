# Someone Is Home

*Mandy Chen, 2026. Foam board, 3D-printed frames and residents, sixteen lights, two microcontrollers, and a website.*

A small apartment building sits on my shelf. Most nights it's dark. Then one of its sixteen windows turns on, and I know that somewhere, someone is looking at my website.

I make a lot of things for the internet, and the internet is strangely quiet. People come to [mandyychen.com](https://mandyychen.com) and [bymandychen.com](https://bymandychen.com), look around, and leave, and I never feel any of it. Analytics can tell me how many, but a number never feels like a person was there. I wanted to feel it the way you feel a neighbor coming home: a light switching on across the street, nothing more.

Each window in the building is one visitor, here right now. When someone arrives, a window lights up. When another person comes, another one does. When they leave, their window goes dark again. Over a day the building fills and empties, a small record of an otherwise invisible community passing through a space I made.

My website is my digital home. This building is its physical counterpart, a digital home living inside my real one.

It doesn't count, rank, or notify. It doesn't know who anyone is, where they are, or how long they stayed last time. A visitor here is only a lit window, and only for as long as they're around. I'm not interested in how popular the site is. I want the people who stop by to have a small, temporary presence in my room.

The building has residents of its own: small cats and potted plants sitting in some of the apartments and by the front, so it looks lived in even when it's dark.

It also has a twin online, at [bymandychen.com/someone-is-home](https://bymandychen.com/someone-is-home). There you can watch the windows light up with everyone else who's here, or reach in and switch a light on in my room yourself.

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

While a page on one of my sites is open, the browser quietly says "still here" every few seconds using a random, throwaway id. The site keeps track of who has checked in recently. Behind the building, two small microcontrollers share the work: one asks the website who's home and lights the first eight windows, and passes the rest to the second, which lights the other eight.

The [technical notes](documentation/technical-notes.md) cover the circuit, the protocol between the two boards, and what's finished. The code is in [`arduino/`](arduino/) and [`website-integration/`](website-integration/).

*Made for Hardware for People at Yale, Fall 2026.*
