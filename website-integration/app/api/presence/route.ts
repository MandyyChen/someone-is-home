import { EXPIRE_MS, KEY, allowedOrigin, headersFor, noStore, rateKey, readBuilding, redis } from "./store";

/* Someone Is Home: counts browser tabs that have the site open right now.

   POST { id }  a tab says "still here" every 10s. id is a random string made
                in the browser; nothing else about the visitor is stored.
   GET          { active, mode, windows }, read by the ESP32 in the sculpture
                and by the digital twin. `active` is unchanged from the first
                version, so older sketches that only read it still work.

   Serverless functions forget everything between requests, so the sessions
   live in Upstash Redis as one sorted set: member = session id, score = time
   of its last heartbeat. A session with no heartbeat for 30s no longer counts.
   Env: KV_REST_API_URL + KV_REST_API_TOKEN (added by the Vercel integration). */

const MAX_SESSIONS = 500; // a ceiling so junk ids can't grow the set forever
const RATE_LIMIT_PER_MIN = 120; // per network; a classroom shares one address
const ID_PATTERN = /^[A-Za-z0-9-]{16,64}$/;

export async function GET(request: Request) {
  const headers = headersFor(request);
  try {
    // Reads without writing: two commands per poll.
    return Response.json(await readBuilding(), { headers });
  } catch {
    return Response.json({ error: "unavailable" }, { status: 503, headers });
  }
}

export async function POST(request: Request) {
  if (!allowedOrigin(request)) {
    return Response.json({ error: "forbidden" }, { status: 403, headers: noStore });
  }

  let id: unknown;
  try {
    const text = await request.text();
    if (text.length > 200) throw new Error("too long");
    id = (JSON.parse(text) as { id?: unknown }).id;
  } catch {
    return Response.json({ error: "bad request" }, { status: 400, headers: noStore });
  }
  if (typeof id !== "string" || !ID_PATTERN.test(id)) {
    return Response.json({ error: "bad request" }, { status: 400, headers: noStore });
  }

  const rate = rateKey(request, "rate");
  const now = Date.now();

  try {
    const [hits, , , existing, count] = await redis([
      ["INCR", rate],
      ["EXPIRE", rate, 60, "NX"],
      ["ZREMRANGEBYSCORE", KEY, 0, now - EXPIRE_MS], // forget tabs that went quiet
      ["ZSCORE", KEY, id],
      ["ZCARD", KEY],
    ]);
    if (Number(hits) > RATE_LIMIT_PER_MIN) {
      return Response.json({ error: "slow down" }, { status: 429, headers: noStore });
    }
    if (existing === null && Number(count) >= MAX_SESSIONS) {
      return Response.json({ error: "full" }, { status: 503, headers: noStore });
    }
    await redis([["ZADD", KEY, now, id]]);
    return new Response(null, { status: 204, headers: noStore });
  } catch {
    return Response.json({ error: "unavailable" }, { status: 503, headers: noStore });
  }
}
