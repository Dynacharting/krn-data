#pragma once
//
// FillProcess — the region evaluator runs only in the krn_fill process
// (ENC-1774). In `krn_data_replay`.
//
// Design: chart-fill SPEC specs/2026-12-01-chart-fill/SPEC.md D-e (krn_fill is
// its own process, apart from live krn), §2.4 item 3 (one evaluation at a time
// per process: the market plugin's registries are process-wide).
//
// WHY A GUARD. Every evaluation builds a ReplaySource, and a ReplaySource
// RESETS the process-wide registries a plugin writes into (event computers,
// config namespaces, atomic providers, ingress kinds, protocols) before it
// registers its own plugin instance. Inside a live server that would silently
// unregister the live plugin's computers and providers under running
// subscriptions. So the evaluator refuses to run unless the process declared
// itself the fill process first, and that declaration is refused in a process
// where a plugin has already registered — which is what a live host does at
// start-up (load, `registerWith`, `start`) before it serves anything.
//
// HOW. `krn_fill` calls `enterFillProcess()` first thing in `main`, before it
// constructs anything. The call:
//   * succeeds when no event computer is registered in the process (no plugin
//     has run `registerWith`), and from then on the process IS the fill
//     process: later calls succeed and do nothing;
//   * is refused (Invalid) when a plugin has registered already, naming what
//     it registered: an event computer or an ingress kind (the two plugin
//     registrations the engine can list; the market plugin makes both). The
//     process stays NOT the fill process, so every later evaluation is
//     refused too.
// Entering is sticky: the evaluator's own engines register plugins after it.
// `evaluateRegion` refuses (Invalid) in a process that has not entered.
//
// Structurally, the live server (krn-common's `krn_server`) never links
// `krn_data_replay`; this is the run-time half, for a future mislink.
//

#include <arrow/status.h>

namespace krn::data {

// Declares this process the krn_fill process. See above.
arrow::Status enterFillProcess();

// Whether `enterFillProcess` has succeeded in this process.
bool inFillProcess() noexcept;

}  // namespace krn::data
