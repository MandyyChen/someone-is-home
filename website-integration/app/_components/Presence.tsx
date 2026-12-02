"use client";

import { useEffect } from "react";

/* Someone Is Home: while this tab is open and visible, it tells
   /api/presence "still here" every 10s, so a window in the sculpture stays
   lit. Renders nothing. The id is random, lives in sessionStorage (this tab
   only, gone when the tab closes) and identifies nobody. */

const HEARTBEAT_MS = 10_000;

export default function Presence() {
  useEffect(() => {
    let id: string;
    try {
      id = sessionStorage.getItem("presence-id") ?? crypto.randomUUID();
      sessionStorage.setItem("presence-id", id);
    } catch {
      return; // storage blocked: skip quietly
    }

    const beat = () => {
      // A hidden tab (phone locked, another tab in front) stops counting.
      if (document.visibilityState !== "visible") return;
      fetch("/api/presence", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ id }),
        keepalive: true,
      }).catch(() => {});
    };

    beat();
    const timer = setInterval(beat, HEARTBEAT_MS);
    const onVisible = () => {
      if (document.visibilityState === "visible") beat();
    };
    document.addEventListener("visibilitychange", onVisible);
    return () => {
      clearInterval(timer);
      document.removeEventListener("visibilitychange", onVisible);
    };
  }, []);

  return null;
}
