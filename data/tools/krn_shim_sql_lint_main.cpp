// krn_shim_sql_lint — no generated L1 statement may carry computation
// (ENC-1772; chart-fill SPEC §2.2 I1, D-d; data-layer D1, D2;
// docs/data-layer.md §5.4, §14.1). The check is SqlLint.hpp.
//
//   krn_shim_sql_lint --planner
//       Plans a grid of regions (every source set, a range of warm-up spans,
//       coverage with holes, edges and none, hostile symbols) through
//       `planFromCoverage` and lints every statement it generates.
//   krn_shim_sql_lint FILE...
//       Lints every non-empty line of each file as one statement.
//   krn_shim_sql_lint --expect-violation FILE...
//       The falsification: every line must be REJECTED. A line the lint
//       passes is the finding.
//
// Exit 0 clean (or, with --expect-violation, every line rejected), 1 a
// finding, 2 could not run. ANTI-VACUITY: zero statements is exit 2, never
// a pass — a lint that checked nothing reads exactly like a clean one.

#include "krn/data/L1Planner.hpp"
#include "krn/data/SqlLint.hpp"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {

using krn::data::Interval;
using krn::data::L1Sources;
using krn::data::PlanRequest;
using krn::data::SqlLint;

int usage() {
  std::cerr << "usage: krn_shim_sql_lint --planner\n"
               "       krn_shim_sql_lint [--expect-violation] FILE...\n";
  return 2;
}

int runPlanner() {
  constexpr std::int64_t kMin = 60'000'000'000;
  constexpr std::int64_t kDay = 86'400'000'000'000;
  const std::int64_t d0 = 1'763'337'600'000'000'000;   // 2025-11-17T00:00:00Z
  const std::vector<L1Sources> sources = {{true, false}, {false, true}, {true, true}};
  const std::vector<std::int64_t> spans = {0, 1, kMin, 200 * kMin, kDay, 3 * kDay,
                                           std::numeric_limits<std::int64_t>::max()};
  const std::vector<std::vector<Interval>> coverages = {
      {},
      {{d0, d0 + kDay}},
      {{d0, d0 + kDay}, {d0 + 2 * kDay, d0 + 3 * kDay}},
      {{d0, d0 + kDay}, {d0 + kDay, d0 + 2 * kDay}},
      {{d0 - 10 * kDay, d0 + 5 * kDay}},
      {{0, 1}, {d0 + 12 * 60 * kMin, d0 + 13 * 60 * kMin}},
  };
  const std::vector<std::pair<std::int64_t, std::int64_t>> regions = {
      {d0 + 9 * 60 * kMin, d0 + 16 * 60 * kMin},
      {d0, d0 + 3 * kDay},
      {d0 + kDay - 1, d0 + kDay + 1},
      {d0 - kDay, d0},
  };
  const std::vector<std::string> symbols = {"NVDA", "MSFT", "x' OR 1=1 --", "a\\b"};

  std::uint64_t plans = 0, statements = 0, findings = 0;
  for (const auto& sym : symbols) {
    for (const auto& src : sources) {
      for (auto span : spans) {
        for (const auto& cov : coverages) {
          for (const auto& [from, to] : regions) {
            PlanRequest req{sym, {from, to}, span, src};
            auto plan = krn::data::planFromCoverage(req, cov);
            if (!plan.ok()) {
              std::cerr << "krn_shim_sql_lint: the planner refused a valid request: "
                        << plan.status().ToString() << "\n";
              ++findings;
              continue;
            }
            ++plans;
            for (const auto& seg : plan->segments) {
              ++statements;
              const auto v = SqlLint::check(seg.sql);
              if (!v.empty()) {
                ++findings;
                std::cerr << "krn_shim_sql_lint: planner output contains "
                          << SqlLint::describe(v)
                          << "  -> computation must not leave krn (data-layer D2)\n";
              }
            }
          }
        }
      }
    }
  }
  std::cout << "krn_shim_sql_lint: " << plans << " plans, " << statements
            << " generated statements, " << findings << " finding(s)\n";
  if (statements == 0) {
    std::cerr << "krn_shim_sql_lint: the planner generated no statement; nothing was checked\n";
    return 2;
  }
  return findings == 0 ? 0 : 1;
}

int runFiles(const std::vector<std::string>& files, bool expectViolation) {
  std::uint64_t statements = 0, findings = 0;
  for (const auto& path : files) {
    std::ifstream in(path);
    if (!in) {
      std::cerr << "krn_shim_sql_lint: cannot read " << path << "\n";
      return 2;
    }
    std::string line;
    std::uint64_t lineNo = 0;
    while (std::getline(in, line)) {
      ++lineNo;
      if (line.find_first_not_of(" \t\r") == std::string::npos) continue;
      ++statements;
      const auto v = SqlLint::check(line);
      if (expectViolation) {
        if (v.empty()) {
          ++findings;
          std::cerr << path << ":" << lineNo << ": PASSED the lint but must be rejected: "
                    << line << "\n";
        } else {
          std::cout << path << ":" << lineNo << ": rejected: " << v.front().construct
                    << " in " << v.front().where << "\n";
        }
      } else if (!v.empty()) {
        ++findings;
        std::cerr << path << ":" << lineNo << ": " << SqlLint::describe(v);
      }
    }
  }
  std::cout << "krn_shim_sql_lint: " << statements << " statement(s), " << findings
            << " finding(s)\n";
  if (statements == 0) {
    std::cerr << "krn_shim_sql_lint: no statement read; nothing was checked\n";
    return 2;
  }
  return findings == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
  std::vector<std::string> args(argv + 1, argv + argc);
  if (args.empty()) return usage();
  if (args.size() == 1 && args[0] == "--planner") return runPlanner();
  bool expect = false;
  if (args[0] == "--expect-violation") {
    expect = true;
    args.erase(args.begin());
  }
  if (args.empty()) return usage();
  for (const auto& a : args) {
    if (a.rfind("--", 0) == 0) return usage();
  }
  return runFiles(args, expect);
}
