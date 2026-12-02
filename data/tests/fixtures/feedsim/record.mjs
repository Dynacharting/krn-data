// record.mjs — records a feed-simulator WebSocket session as JSON lines, the
// fixture krn_replay_parity reads (ENC-1776; docs/data-layer.md §14.2).
//
//   node record.mjs <ws-url> <seconds> <out.jsonl> SYM [SYM...]
//
// Every frame is written exactly as received, one JSON message per line, in
// arrival order. Nothing is filtered, reordered or rewritten: the parity gate
// decodes the recording itself, so the recording stays the feed's own bytes.
// The session date the feed's timestamps count from is the feed's own
// `system_event.date` (feed-simulator ENC-1826), which it sends on subscribe;
// the recorder refuses to write a recording without one (exit 2), because the
// gate cannot date a timestamp without it.
//
// The duration is how long this process listens. It is not data: the gate
// reads no clock and dates every message from the recording alone.
//
// Exit 0 written, 2 could not record. Needs Node >= 22 (global WebSocket).

import { writeFileSync } from "node:fs";

const [url, secs, out, ...symbols] = process.argv.slice(2);
if (!url || !secs || !out || symbols.length === 0) {
  console.error("usage: node record.mjs <ws-url> <seconds> <out.jsonl> SYM [SYM...]");
  process.exit(2);
}

const lines = [];
let dated = false;
const ws = new WebSocket(url);
ws.onerror = (e) => {
  console.error(`record: socket error: ${e.message ?? e}`);
  process.exit(2);
};
ws.onopen = () => ws.send(JSON.stringify({ action: "subscribe", symbols }));
ws.onmessage = (e) => {
  for (const line of String(e.data).split("\n")) {
    if (!line) continue;
    const m = JSON.parse(line);  // a frame that is not JSON is a finding: throw
    if (m.type === "system_event" && m.date) dated = true;
    lines.push(line);
  }
};
setTimeout(() => {
  ws.close();
  if (!dated) {
    console.error("record: the feed sent no system_event with a session date; nothing written");
    process.exit(2);
  }
  writeFileSync(out, lines.join("\n") + "\n");
  console.log(`record: ${lines.length} messages -> ${out}`);
  process.exit(0);
}, Number(secs) * 1000);
