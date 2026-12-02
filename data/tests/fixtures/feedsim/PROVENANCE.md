# feed-simulator recording (ENC-1776)

`nexo-valt-60s.jsonl` is the input of the engine replay parity gate,
`krn_replay_parity` (ctest `krn_replay_parity` and the WILL_FAIL
`krn_replay_parity_wallclock`; chart-fill SPEC §2.5, D-o; `docs/data-layer.md` §14.2).

- **Source.** feed-simulator `go-feed`, built from `Dynacharting/feed-simulator` `master`
  at `b7ce5df` (it puts the session date on the wire, ENC-1826), run locally with
  `FEED_SEED=1776` against a private Postgres. feed-simulator data is synthetic and
  redistributable, which is why the gate records from it and not from Databento (§14.2).
- **Recorded** on 2026-12-02 with `record.mjs` (this directory):
  `node record.mjs ws://127.0.0.1:<port>/feed 60 nexo-valt-60s.jsonl NEXO VALT`.
  Every JSON message is stored as received, one per line, in arrival order: 2516
  messages, one `system_event` carrying `date: 2026-12-02, tz: UTC`, two
  `stock_directory`, and the order flow of NEXO and VALT for 60 seconds.
- **What the gate reads.** The session date, the `stock_directory` locates, and every
  message with a price (`add_order`, `add_order_mpid`, `order_replace`, `trade`): 1219
  ticks. Everything else is ignored, so no book is rebuilt (that is the market plugin's,
  D-e).

A re-recording is a new fixture: the gate's expected output is not stored, it is the
replay of the same file, so any recording that passes anti-vacuity will do. Keep it small;
the file is committed.
