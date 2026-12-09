import { createHash } from "node:crypto";

/* Shared pieces for Someone Is Home's two routes:
   /api/presence          heartbeats in, building state out (read by the ESP32 + the twin)
   /api/presence/windows  clicks from the digital twin (interactive mode)

   Redis keys:
   someone-is-home:sessions  sorted set, member = tab id, score = last heartbeat
   someone-is-home:windows   hash "0".."15" -> "1"/"0". Only exists while someone
                             is playing; it expires after INTERACTIVE_MS of quiet
                             and the building falls back to presence mode. */

export const KEY = "someone-is-home:sessions";
export const WINDOWS_KEY = "someone-is-home:windows";
export const EXPIRE_MS = 30_000;
export const INTERACTIVE_MS = 90_000;
export const WINDOW_COUNT = 16;

// The order windows light up in presence mode, as LED numbers (0 = LED 1).
// The LEDs aren't wired in reading order, so this lists them by where they sit
// on the building: top row left to right, then the next row down.
// Keep in step with LED_FOR_CELL in the twin (bymandychen SomeoneIsHome.astro).
export const FILL_ORDER = [12, 11, 10, 8, 9, 15, 14, 13, 0, 1, 2, 3, 5, 6, 7, 4];

// My other site sends heartbeats here too, so both count as being home.
const OTHER_SITES = new Set(["https://bymandychen.com", "https://www.bymandychen.com"]);

export const noStore = { "Cache-Control": "no-store" };

/** Lets the twin on my diary site read the answers. Other sites get no CORS header. */
export function headersFor(request: Request): Record<string, string> {
  const origin = request.headers.get("origin");
  return origin && OTHER_SITES.has(origin)
    ? { ...noStore, "Access-Control-Allow-Origin": origin, Vary: "Origin" }
    : { ...noStore, Vary: "Origin" };
}

type Command = (string | number)[];

export async function redis(commands: Command[]): Promise<unknown[]> {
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

/** Only pages on this site (or my diary site) may write. */
export function allowedOrigin(request: Request): boolean {
  const origin = request.headers.get("origin");
  const host = request.headers.get("host");
  if (!origin) return false;
  const sameSite = !!host && URL.canParse(origin) && new URL(origin).host === host;
  return sameSite || OTHER_SITES.has(origin);
}

/** A per-network counter key. The address is hashed; the counter deletes itself after a minute. */
export function rateKey(request: Request, kind: string): string {
  const ip = (request.headers.get("x-forwarded-for") ?? "local").split(",")[0].trim();
  return `someone-is-home:${kind}:${createHash("sha256").update(ip).digest("hex").slice(0, 16)}`;
}

export type Building = {
  active: number; // visible tabs right now
  mode: "presence" | "interactive";
  windows: string; // 16 chars of 0/1, window 1 first. What the building shows.
};

/** One read, used by the ESP32 and the twin, so both always show the same thing. */
export async function readBuilding(): Promise<Building> {
  const [active, fields] = await redis([
    ["ZCOUNT", KEY, Date.now() - EXPIRE_MS, "+inf"],
    ["HGETALL", WINDOWS_KEY],
  ]);
  const count = Number(active);
  const pairs = Array.isArray(fields) ? (fields as string[]) : [];

  if (pairs.length === 0) {
    // presence: one window per visitor, at most 16, filling the building in reading order
    const bits = Array<string>(WINDOW_COUNT).fill("0");
    for (const led of FILL_ORDER.slice(0, Math.min(count, WINDOW_COUNT))) bits[led] = "1";
    return { active: count, mode: "presence", windows: bits.join("") };
  }

  const bits = Array<string>(WINDOW_COUNT).fill("0");
  for (let i = 0; i < pairs.length; i += 2) {
    const w = Number(pairs[i]);
    if (Number.isInteger(w) && w >= 0 && w < WINDOW_COUNT && pairs[i + 1] === "1") bits[w] = "1";
  }
  return { active: count, mode: "interactive", windows: bits.join("") };
}
