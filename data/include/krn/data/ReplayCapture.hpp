#pragma once
//
// ReplayCapture — an exact byte record of what a replayed tree emits
// (ENC-1773). In `krn_data_replay`.
//
// A Responder's send callback (`Responder::SendFn`, the SPEC §2.4 capture
// point, upstream of the lossy outbox) appends every value it sees as bytes:
// the request key, the symbol, the bucket stamp, the event time, the watermark
// (ENC-1776) and the value itself, recursively, with each double as its IEEE-754 bit pattern. Two
// replays are byte-identical iff `bytes()` compare equal; nothing is rounded,
// formatted or hashed on the way, so the comparison cannot hide a difference.
// The region evaluator's own capture is ENC-1774's; this is the replay gate's.
//

#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

#include "krn/StreamValue.hpp"
#include "krn/nodes/Responder.hpp"
#include "krn/server/RequestKey.hpp"

namespace krn::data {

class ReplayCapture {
public:
  // The callback for a `nodes::Responder`. The capture must outlive it.
  nodes::Responder::SendFn sendFn() {
    return [this](const server::RequestKey& key, const StreamValue& sv) { append(key, sv); };
  }

  void append(const server::RequestKey& key, const StreamValue& sv) {
    std::lock_guard<std::mutex> lk(mx_);
    if (const int* k = std::get_if<int>(&key)) {
      tag('i');
      pod(static_cast<std::int64_t>(*k));
    } else {
      tag('s');
      str(std::get<std::string>(key));
    }
    str(sv.symbol);
    pod(sv.bucketStartMs);
    pod(sv.eventTimeNs);
    pod(sv.watermarkNs);   // ENC-1776: stamped at the Responder (M1), on the wire
    arg(sv.value);
    ++values_;
  }

  std::string   bytes()  const { std::lock_guard<std::mutex> lk(mx_); return out_; }
  std::uint64_t values() const { std::lock_guard<std::mutex> lk(mx_); return values_; }

private:
  void tag(char c) { out_.push_back(c); }
  template <typename T>
  void pod(const T& v) {
    char b[sizeof(T)];
    std::memcpy(b, &v, sizeof(T));
    out_.append(b, sizeof(T));
  }
  void str(const std::string& s) {
    pod(static_cast<std::uint64_t>(s.size()));
    out_.append(s);
  }
  void arg(const ArgType& a) {
    pod(static_cast<std::uint8_t>(a.index()));
    std::visit(
        [this](const auto& v) {
          using T = std::decay_t<decltype(v)>;
          if constexpr (std::is_same_v<T, bool>) {
            pod(static_cast<std::uint8_t>(v ? 1 : 0));
          } else if constexpr (std::is_same_v<T, int> || std::is_same_v<T, double>) {
            pod(v);
          } else if constexpr (std::is_same_v<T, std::string>) {
            str(v);
          } else if constexpr (std::is_same_v<T, std::vector<int>> ||
                               std::is_same_v<T, std::vector<double>>) {
            pod(static_cast<std::uint64_t>(v.size()));
            for (const auto& x : v) pod(x);
          } else if constexpr (std::is_same_v<T, std::vector<ArgValue>>) {
            pod(static_cast<std::uint64_t>(v.size()));
            for (const auto& x : v) arg(x.value);
          } else {  // Record
            pod(static_cast<std::uint64_t>(v.fields.size()));
            for (const auto& f : v.fields) {
              str(f.name);
              arg(f.value.value);
            }
          }
        },
        a);
  }

  mutable std::mutex mx_;
  std::string        out_;
  std::uint64_t      values_ = 0;
};

}  // namespace krn::data
