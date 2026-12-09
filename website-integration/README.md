# Website integration

These files are copies of what runs on [mandyychen.com](https://mandyychen.com) and [bymandychen.com](https://bymandychen.com). The live versions live in my portfolio repo, not here; these are for reading and reusing.

```text
website-integration/
├── app/
│   ├── api/presence/route.ts          heartbeats in; the building's state out
│   ├── api/presence/store.ts          shared helpers: Redis, origin check, building state
│   ├── api/presence/windows/route.ts  play mode: clicks from the digital twin
│   └── _components/Presence.tsx       the browser side: sends a heartbeat every 10 s
├── other-site/
│   └── Presence.astro                 the same heartbeat for a second, static site
└── twin/
    ├── SomeoneIsHome.astro            the digital twin: SVG building + two modes
    └── someone-is-home.astro          the page it lives on (bymandychen.com/someone-is-home)
```

### What the building reads

`GET /api/presence` answers with the whole building:

```json
{"active": 3, "mode": "presence", "windows": "1110000000000000"}
```

- `active` is the number of visible tabs.
- `windows` is 16 characters, window 1 first.
- In **presence** mode the API lights the first `active` windows, up to 16.
- In **play** mode it returns whatever visitors switched on in the twin: `POST /api/presence/windows` with `{"window": 0-15, "on": true}`, or `{"mode": "presence" | "interactive"}`.
- Play mode lives in a Redis hash that expires after 90 s without a click, so the building always drifts back to presence.
- The ESP32 and the twin read the same answer, so they always agree.
- The twin is on a different domain, so the API sends a CORS header for bymandychen.com only.

### A second site

Visitors to my diary, [bymandychen.com](https://bymandychen.com), light windows too. It's a static Astro site, so it can't run the backend itself; instead `other-site/Presence.astro` (included in its page layout) sends its heartbeats to `https://mandyychen.com/api/presence`, and the route accepts that origin through its `OTHER_SITES` list. The script sends a plain-text body with `mode: "no-cors"`, so the browser doesn't need a CORS preflight, and it never reads the reply.

They assume a **Next.js (App Router) site deployed on Vercel**. If your site is plain HTML on GitHub Pages, it can't run `route.ts`, because static hosts don't run server code. You'd need a separate small backend instead.

## How it works, in plain words

1. **Someone opens the site.** `Presence.tsx` makes a random id like `8fa5e8a5-2fcd-...` and keeps it in `sessionStorage`. That storage belongs to this one tab and is deleted when the tab closes.
2. **Every 10 seconds** the tab sends `POST /api/presence` with `{"id": "..."}`. It only does this while the tab is **visible**; a background tab or a locked phone stops sending.
3. **The server** (`route.ts`) writes "this id was seen at this time" into a shared database (Upstash Redis).
4. **The ESP32** calls `GET /api/presence` every couple of seconds and gets back `{"active": 2}`: the number of ids seen in the last **30 seconds**.
5. **Someone leaves.** Their heartbeats stop, and 30 seconds later they're no longer counted. There's no "goodbye" message, because a phone that just dies can't send one, so expiring is the reliable way.

### Why a database? Why not a variable in the server?

On Vercel, each request can run in a different, short-lived copy of the server ("serverless"). A variable set in one copy doesn't exist in the next one, so the list of who's here has to live somewhere shared. Upstash Redis is a small database that Vercel can attach in a few clicks.

Redis stores the sessions as a **sorted set**: each member is a session id and its score is the time of its last heartbeat. "How many are active?" becomes "how many scores are newer than 30 seconds ago?", which is one fast command (`ZCOUNT`).

### Sessions, tabs, and people

| Situation | Windows lit |
|---|---|
| One person, one tab | 1 |
| Clicks to another page on the site | still 1 (same tab, same id) |
| Refreshes the page | still 1 (`sessionStorage` survives a refresh) |
| Opens the site in a second tab | 2 while both are visible; the hidden tab drops out after 30 s |
| Same person on laptop + phone | 2 |
| Closes the tab | 1 → 0 about 30 s later |

So this counts **active browser sessions, not unique people**. I'm fine with that: the piece is about presence, and an open, visible page is a kind of presence.

## Privacy + safety

- No names, cookies, locations, or analytics scripts. The random id identifies nobody and dies with the tab.
- **Rate limit:** at most 120 heartbeats per minute from one network. To do that the server keeps a *hash* of the visitor's IP for 60 seconds, then Redis deletes it. The raw IP is never stored. (120, not something like 10, because a whole classroom on one Wi-Fi shares one address.)
- **Validation:** ids must be 16–64 letters/numbers/dashes, the body must be tiny, and heartbeats must come from a page on the same site (`Origin` must match `Host`).
- **Ceiling:** at most 500 sessions at once, so junk ids can't fill the database.
- **No secrets in the browser:** the Redis token is a server-side environment variable. The page only ever talks to `/api/presence`.
- `GET` is public on purpose: it reveals one number.

## Setup (what I did)

1. **Add the database.** Vercel dashboard → your project → **Storage** → **Create Database** → **Upstash for Redis** (Marketplace) → Free plan → connect it to the project for **Production, Preview, and Development**. Vercel adds `KV_REST_API_URL` and `KV_REST_API_TOKEN` as environment variables automatically.
2. **Add the two files** at the same paths in your Next.js app.
3. **Mount the component** in `app/layout.tsx`, inside `<body>`:
   ```tsx
   import Presence from "./_components/Presence";
   // ...
   <Presence />
   ```
   The layout wraps every page and stays mounted when you click between pages, so navigation doesn't create a new session.
4. Deploy.

**Cost:** $0. Upstash's free plan includes 500K commands a month ([pricing](https://upstash.com/pricing/redis)). Each ESP32 check is 1 command, and each heartbeat is 6. Checking every 2 s all month would be about 1.3M, so the sculpture checks every 2 s for demos and every 10 s (about 260K/month) for everyday use.

## Testing

Replace the URL with your own (a Vercel preview URL works too). In PowerShell:

```powershell
# how many right now?
Invoke-RestMethod https://mandyychen.com/api/presence
```

Pretend to be a tab (the Origin header has to match the site):

```powershell
$u = "https://mandyychen.com/api/presence"
Invoke-WebRequest $u -Method Post -Headers @{ Origin = "https://mandyychen.com" } -ContentType "application/json" -Body '{"id":"test-tab-1234567890abcdef"}' | Select-Object StatusCode   # 204
Invoke-RestMethod $u   # active went up by 1
# wait ~35 seconds without sending anything...
Invoke-RestMethod $u   # back down: the test session expired
```

Tested locally on 2026-12-02 against a stand-in for Redis: no Origin → 403, wrong Origin → 403, bad id → 400, two tabs → `{"active":2}`, one tab goes quiet for 30 s → `{"active":1}`, both quiet → `{"active":0}`, a real browser tab → `{"active":1}`.
