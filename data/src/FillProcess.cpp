// FillProcess (ENC-1774). See krn/data/FillProcess.hpp.
#include "krn/data/FillProcess.hpp"

#include <atomic>
#include <mutex>
#include <string>

#include "krn/engine/EventComputerRegistry.hpp"

namespace krn::data {

namespace {
std::mutex        gMx;
std::atomic<bool> gEntered{false};
}  // namespace

arrow::Status enterFillProcess() {
  std::lock_guard<std::mutex> lk(gMx);
  if (gEntered.load()) return arrow::Status::OK();
  const auto computers = engine::EventComputerRegistry::fillDeclarations();
  if (!computers.empty()) {
    std::string names;
    for (const auto& c : computers) {
      if (!names.empty()) names += ", ";
      names += c.eventType;
      if (!c.name.empty()) names += " (" + c.name + ")";
    }
    return arrow::Status::Invalid(
        "krn_fill: this process already has a plugin registered (event computers: ", names,
        "), so it is a live host, not the fill process. The region evaluator resets the "
        "process-wide plugin registries and must run only in its own krn_fill process "
        "(chart fill SPEC D-e, §2.4 item 3).");
  }
  gEntered.store(true);
  return arrow::Status::OK();
}

bool inFillProcess() noexcept { return gEntered.load(); }

}  // namespace krn::data
