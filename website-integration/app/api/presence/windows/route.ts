import {
  INTERACTIVE_MS,
  WINDOWS_KEY,
  WINDOW_COUNT,
  allowedOrigin,
  headersFor,
  rateKey,
  readBuilding,
  redis,
} from "../store";

/* Interactive mode for the digital twin.

   POST { window: 0-15, on: true|false }  turn one window on or off
   POST { mode: "interactive" }           start playing: every window dark
   POST { mode: "presence" }              hand the building back to visitors

   Every change keeps interactive mode alive for another 90s. After that the
   hash expires on its own and the building goes back to counting visitors.
   Responds with the new building state so the page can update right away. */

const CLICKS_PER_MIN = 60; // per network

const allDark = (): (string | number)[] => {
  const cmd: (string | number)[] = ["HSET", WINDOWS_KEY];
  for (let i = 0; i < WINDOW_COUNT; i++) cmd.push(String(i), "0");
  return cmd;
};

export async function POST(request: Request) {
  const noStore = headersFor(request); // includes CORS for my diary site
  if (!allowedOrigin(request)) {
    return Response.json({ error: "forbidden" }, { status: 403, headers: noStore });
  }

  let body: { window?: unknown; on?: unknown; mode?: unknown };
  try {
    const text = await request.text();
    if (text.length > 200) throw new Error("too long");
    body = JSON.parse(text);
  } catch {
    return Response.json({ error: "bad request" }, { status: 400, headers: noStore });
  }

  const { window: w, on, mode } = body;
  const isWindow = typeof w === "number" && Number.isInteger(w) && w >= 0 && w < WINDOW_COUNT && typeof on === "boolean";
  const isMode = mode === "presence" || mode === "interactive";
  if (!isWindow && !isMode) {
    return Response.json({ error: "bad request" }, { status: 400, headers: noStore });
  }

  const rate = rateKey(request, "clicks");
  try {
    const [hits, , exists] = await redis([
      ["INCR", rate],
      ["EXPIRE", rate, 60, "NX"],
      ["EXISTS", WINDOWS_KEY],
    ]);
    if (Number(hits) > CLICKS_PER_MIN) {
      return Response.json({ error: "slow down" }, { status: 429, headers: noStore });
    }

    const ttl = ["PEXPIRE", WINDOWS_KEY, INTERACTIVE_MS];
    if (mode === "presence") {
      await redis([["DEL", WINDOWS_KEY]]);
    } else if (mode === "interactive") {
      await redis(Number(exists) ? [ttl] : [allDark(), ttl]);
    } else {
      // the first click from presence mode starts from a dark building
      await redis([...(Number(exists) ? [] : [allDark()]), ["HSET", WINDOWS_KEY, String(w), on ? "1" : "0"], ttl]);
    }

    return Response.json(await readBuilding(), { headers: noStore });
  } catch {
    return Response.json({ error: "unavailable" }, { status: 503, headers: noStore });
  }
}
