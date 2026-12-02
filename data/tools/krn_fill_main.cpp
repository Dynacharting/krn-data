// krn_fill — the chart fill's region server (ENC-1775; chart fill SPEC D-e).
//
//   krn_fill [--port N] [--bind ADDR] [--native HOST:PORT] [--chunk-records N]
//
// Serves region requests over WebSocket JSON (the wire: FillServer.hpp), one
// evaluation at a time, reading L1 from ClickHouse over the native protocol.
//
// PORT CONTRACT. Listens on --port, else KRN_FILL_PORT, else
// 4001 + STACK_PORT_OFFSET, on --bind (default 127.0.0.1: trust is a private
// address, SPEC D-l). ClickHouse is --native, else CH_NATIVE_PORT, else
// 9000 + STACK_PORT_OFFSET on 127.0.0.1 (resolveNativeConfig). When it is
// ready it prints exactly one line to stdout,
//   krn_fill: listening on <addr>:<port>
// and serves until SIGINT or SIGTERM. Exit 0 stopped by a signal; 2 could not
// run (bad arguments, the port cannot be bound, not the fill process).
//
// The process enters the fill process first, before anything registers a
// plugin (FillProcess.hpp): it is a separate process from live krn by design.

#include "krn/data/FillProcess.hpp"
#include "krn/data/FillServer.hpp"
#include "krn/data/IHistoryBackend.hpp"

#include <charconv>
#include <csignal>
#include <cstring>
#include <iostream>
#include <optional>
#include <string>

#include <pthread.h>

namespace {

constexpr int kClean = 0;
constexpr int kCouldNotRun = 2;

void usage() {
  std::cerr << "usage: krn_fill [--port N] [--bind ADDR] [--native HOST:PORT] "
               "[--chunk-records N]\n";
}

}  // namespace

int main(int argc, char** argv) {
  using namespace krn::data;
  if (auto st = enterFillProcess(); !st.ok()) {
    std::cerr << "krn_fill: " << st.ToString() << "\n";
    return kCouldNotRun;
  }
  std::optional<std::string> port, native;
  FillServerOptions opts;
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    const char* v = (i + 1 < argc) ? argv[i + 1] : nullptr;
    if (a == "--port" && v) { port = v; ++i; }
    else if (a == "--bind" && v) { opts.bind = v; ++i; }
    else if (a == "--native" && v) { native = v; ++i; }
    else if (a == "--chunk-records" && v) {
      const auto* end = v + std::strlen(v);
      std::size_t n = 0;
      auto [p, ec] = std::from_chars(v, end, n);
      if (ec != std::errc{} || p != end || n == 0) { usage(); return kCouldNotRun; }
      opts.chunkRecords = n;
      ++i;
    } else { usage(); return kCouldNotRun; }
  }

  std::string how;
  auto p = resolveFillPort(port, how);
  if (!p.ok()) {
    std::cerr << "krn_fill: " << p.status().ToString() << "\n";
    return kCouldNotRun;
  }
  opts.port = *p;
  auto cfg = resolveNativeConfig(native);
  if (!cfg.ok()) {
    std::cerr << "krn_fill: " << cfg.status().ToString() << "\n";
    return kCouldNotRun;
  }
  std::cerr << "krn_fill: port " << *p << " (" << how << "); ClickHouse " << cfg->host << ":"
            << cfg->port << " (" << cfg->how << ")\n";
  ClickHouseL1Store l1(*cfg);

  // Block the stop signals in every thread the server starts; main waits.
  sigset_t stopSigs;
  sigemptyset(&stopSigs);
  sigaddset(&stopSigs, SIGINT);
  sigaddset(&stopSigs, SIGTERM);
  pthread_sigmask(SIG_BLOCK, &stopSigs, nullptr);

  FillServer server(l1, opts);
  if (auto st = server.start(); !st.ok()) {
    std::cerr << "krn_fill: " << st.ToString() << "\n";
    return kCouldNotRun;
  }
  const bool v6 = opts.bind.find(':') != std::string::npos;
  std::cout << "krn_fill: listening on " << (v6 ? "[" : "") << opts.bind << (v6 ? "]" : "")
            << ":" << server.port() << std::endl;

  int sig = 0;
  sigwait(&stopSigs, &sig);
  std::cerr << "krn_fill: signal " << sig << ", stopping after the evaluation in flight\n";
  server.stop();
  return kClean;
}
