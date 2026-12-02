// The krn_fill-only guard (ENC-1774). Each case runs in a FRESH process (a
// "threadsafe" death test re-executes this binary for that case alone), so
// what one case registers or enters cannot leak into another, nor into the
// evaluator cases in this binary.
#include <gtest/gtest.h>
#include <rapidjson/document.h>

#include <cstdlib>
#include <string>

#include "krn/data/FillProcess.hpp"
#include "krn/data/RegionEvaluator.hpp"
#include "krn/data/ReplaySource.hpp"
#include "krn/engine/EngineRegistries.hpp"
#include "krn/engine/IngressRegistry.hpp"
#include "fill/FillTestSupport.hpp"

using namespace krn;
using namespace krn::data;

namespace {

// Exit 0 iff `evaluateRegion` refuses to run, naming krn_fill.
[[noreturn]] void exitWithEvaluatorRefusal() {
  SymbolTable syms, venues;
  filltest::WindowedL1Store l1(syms, venues);
  rapidjson::Document d;
  d.Parse(R"({"streamKey":"FILL","field":"lastPrice"})");
  RegionRequest req;
  req.tree = &d;
  auto r = evaluateRegion(l1, req, RegionEvaluatorOptions{});
  const bool refused = !r.ok() && r.status().IsInvalid() &&
                       r.status().ToString().find("krn_fill") != std::string::npos;
  std::exit(refused ? 0 : 1);
}

}  // namespace

TEST(FillProcess, TheEvaluatorRefusesToRunInAProcessThatDidNotEnter) {
  GTEST_FLAG_SET(death_test_style, "threadsafe");
  EXPECT_EXIT(
      {
        if (inFillProcess()) std::exit(2);
        exitWithEvaluatorRefusal();
      },
      ::testing::ExitedWithCode(0), "");
}

TEST(FillProcess, ALiveHostWithAPluginRegisteredCannotEnter) {
  GTEST_FLAG_SET(death_test_style, "threadsafe");
  EXPECT_EXIT(
      {
        // What a live host does at start-up: the market plugin's registerWith
        // (ReplaySource runs exactly that, and never start()).
        { ReplaySource live(ReplaySource::Options{}); }
        const auto st = enterFillProcess();
        if (st.ok() || !st.IsInvalid()) std::exit(3);
        if (st.ToString().find("live host") == std::string::npos) std::exit(4);
        if (inFillProcess()) std::exit(5);
        if (enterFillProcess().ok()) std::exit(6);   // still refused
        exitWithEvaluatorRefusal();
      },
      ::testing::ExitedWithCode(0), "");
}

TEST(FillProcess, AHostThatRegisteredOnlyAnIngressKindCannotEnter) {
  GTEST_FLAG_SET(death_test_style, "threadsafe");
  EXPECT_EXIT(
      {
        engine::IngressRegistry::registerIngress(
            "test.feed", [](engine::EngineRegistries&, const engine::IngressParams&)
                             -> std::unique_ptr<engine::IIngressSource> { return nullptr; });
        const auto st = enterFillProcess();
        if (st.ok() || st.ToString().find("test.feed") == std::string::npos) std::exit(3);
        exitWithEvaluatorRefusal();
      },
      ::testing::ExitedWithCode(0), "");
}

TEST(FillProcess, AFreshProcessEntersOnceAndStaysEntered) {
  GTEST_FLAG_SET(death_test_style, "threadsafe");
  EXPECT_EXIT(
      {
        if (!enterFillProcess().ok()) std::exit(3);
        if (!inFillProcess()) std::exit(4);
        // After entering, an engine registering its plugin does not undo it.
        { ReplaySource engine(ReplaySource::Options{}); }
        if (!enterFillProcess().ok() || !inFillProcess()) std::exit(5);
        std::exit(0);
      },
      ::testing::ExitedWithCode(0), "");
}
