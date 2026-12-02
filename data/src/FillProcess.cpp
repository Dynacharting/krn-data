// FillProcess (ENC-1774). See krn/data/FillProcess.hpp.
#include "krn/data/FillProcess.hpp"

#include <atomic>
#include <mutex>
#include <string>

#include "krn/engine/EventComputerRegistry.hpp"
#include "krn/engine/IngressRegistry.hpp"

namespace krn::data {

namespace {
std::mutex        gMx;
std::atomic<bool> gEntered{false};
}  // namespace

arrow::Status enterFillProcess() {
  std::lock_guard<std::mutex> lk(gMx);
  if (gEntered.load()) return arrow::Status::OK();
  // What a plugin's registerWith leaves behind that the engine can list: its
  // event computers and its ingress kinds. (Providers and config namespaces
  // have no listing; every plugin that feeds a live host registers an ingress
  // kind or a computer, as the market plugin registers both.)
  std::string names;
  for (const auto& c : engine::EventComputerRegistry::fillDeclarations()) {
    if (!names.empty()) names += ", ";
    names += "event computer " + c.eventType;
    if (!c.name.empty()) names += " (" + c.name + ")";
  }
  for (const auto& k : engine::IngressRegistry::kinds()) {
    if (!names.empty()) names += ", ";
    names += "ingress kind " + k;
  }
  if (!names.empty()) {
    return arrow::Status::Invalid(
        "krn_fill: this process already has a plugin registered (", names,
        "), so it is a live host, not the fill process. The region evaluator resets the "
        "process-wide plugin registries and must run only in its own krn_fill process "
        "(chart fill SPEC D-e, §2.4 item 3).");
  }
  gEntered.store(true);
  return arrow::Status::OK();
}

bool inFillProcess() noexcept { return gEntered.load(); }

}  // namespace krn::data
