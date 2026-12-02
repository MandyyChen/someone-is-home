import { createHash } from "node:crypto";

/* Someone Is Home: counts browser tabs that have the site open right now.

   POST { id }  a tab says "still here" every 10s. id is a random string made
                in the browser; nothing else about the visitor is stored.
   GET          { active: n }, read by the ESP32 in the sculpture.

   Serverless functions forget everything between requests, so the sessions
   live in Upstash Redis as one sorted set: member = session id, score = time
   of its last heartbeat. A session with no heartbeat for 30s no longer counts.
   Env: KV_REST_API_URL + KV_REST_API_TOKEN (added by the Vercel integration). */

const KEY = "someone-is-home:sessions";
const EXPIRE_MS = 30_000;
const MAX_SESSIONS = 500; // a ceiling so junk ids can't grow the set forever
const RATE_LIMIT_PER_MIN = 120; // per network; a classroom shares one address
const ID_PATTERN = /^[A-Za-z0-9-]{16,64}$/;
// My other site sends heartbeats here too, so both count as being home.
const OTHER_SITES = new Set(["https://bymandychen.com", "https://www.bymandychen.com"]);

type Command = (string | number)[];

async function redis(commands: Command[]): Promise<unknown[]> {
  const url = process.env.KV_REST_API_URL ?? process.env.UPSTASH_REDIS_REST_URL;
  const token = process.env.KV_REST_API_TOKEN ?? process.env.UPSTASH_REDIS_REST_TOKEN;
  if (!url || !token) throw new Error("presence store not configured");

  const res = await fetch(`${url}/pipeline`, {
    method: "POST",
    headers: { Authorization: `Bearer ${token}` },
    body: JSON.stringify(commands),
    cache: "no-store",
  });
  if (!res.ok) throw new Error(`redis ${res.status}`);
  const out = (await res.json()) as { result?: unknown; error?: string }[];
  return out.map((r) => {
    if (r.error) throw new Error(r.error);
    return r.result;
  });
}

const noStore = { "Cache-Control": "no-store" };

export async function GET() {
  try {
    // ZCOUNT reads without writing: one command per ESP32 poll.
    const [active] = await redis([["ZCOUNT", KEY, Date.now() - EXPIRE_MS, "+inf"]]);
    return Response.json({ active: Number(active) }, { headers: noStore });
  } catch {
    return Response.json({ error: "unavailable" }, { status: 503, headers: noStore });
  }
}

export async function POST(request: Request) {
  // Only pages on this site (or my diary site) may send heartbeats.
  const origin = request.headers.get("origin");
  const host = request.headers.get("host");
  const sameSite = !!origin && !!host && URL.canParse(origin) && new URL(origin).host === host;
  if (!origin || !(sameSite || OTHER_SITES.has(origin))) {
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

  // The address is hashed and the counter deletes itself after a minute.
  const ip = (request.headers.get("x-forwarded-for") ?? "local").split(",")[0].trim();
  const rateKey = `someone-is-home:rate:${createHash("sha256").update(ip).digest("hex").slice(0, 16)}`;
  const now = Date.now();

  try {
    const [hits, , , existing, count] = await redis([
      ["INCR", rateKey],
      ["EXPIRE", rateKey, 60, "NX"],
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
