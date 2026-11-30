#pragma once
//
// The venue calendar: when a venue had NO session at all (ENC-1664).
//
// Design: specs/2026-10-14-krn-data-layer/SPEC.md D11; docs/data-layer.md §8.8.
//
// WHY THIS EXISTS. A delivered vendor DBN job (ENC-1640) has one file per UTC
// day the vendor holds data for, and each file is one `krn.ingest_windows`
// window. A UTC day the venue was closed gets no file and so no window, and a
// query spanning a weekend reads incomplete under D11. The fix records such a
// day complete-and-empty — but ONLY on positive evidence that the venue was
// closed, never because a file is missing. A missing file is also what "the
// vendor dropped a day" and "it was never pulled" look like, and recording
// either as complete is the flat-market answer D11 exists to refuse.
//
// THE EVIDENCE IS THIS CALENDAR, NOT THE VENDOR'S FILE LIST. `condition.json`
// lists only the days the vendor holds data for (measured on the NVDA job:
// no weekend appears in it), so its silence about a day is absence, not a
// statement. The calendar is the venue's published schedule:
//
//   XNAS (Nasdaq TotalView-ITCH): trading days are Monday-Friday that are not
//   a full-day market holiday, and the feed's session runs 04:00-20:00
//   America/New_York. Measured on the NVDA trades job: first prints at 08:00Z
//   in EDT and 09:00Z in EST, last prints just before 00:00Z (EDT) and 01:00Z
//   (EST) the next UTC day — which is why that job HAS a file for Saturday
//   2026-11-07 (553 Friday after-hours trades, 00:00-00:59Z) and none for
//   Saturday 2026-10-24.
//
// A UTC DAY IS CLOSED when no session of any trading day intersects it. That
// is evaluated in UTC against the DST-correct session, never as "Saturday is
// closed": Saturday 2026-11-07 UTC is NOT closed.
//
// EVERY UNKNOWN IS "OPEN". A dataset this file does not know, or a year
// outside `kHolidayYears`, is never closed: the day then reads incomplete,
// which fails the query — the safe direction. A holiday missing from the table
// is the same safe direction. A holiday WRONGLY in the table would claim a
// trading day empty; the ingest job refuses a closed day the vendor delivered
// a file for or lists in condition.json, and refuses to write a closure over
// rows already in the table, so that error is caught rather than recorded.
//

#include <cstdint>
#include <optional>
#include <string>

namespace krn::data::venue {

// The years whose full-day holidays are tabulated. Outside them nothing is
// closed (see above).
inline constexpr int kFirstHolidayYear = 2025;
inline constexpr int kLastHolidayYear  = 2026;

// Why a UTC day is closed, or nullopt when the venue had a session touching
// it (or the calendar cannot say). `dataset` is the vendor dataset id, e.g.
// "XNAS.ITCH". The reason is a short phrase for `source_ref`, e.g.
// "weekend", "holiday 2026-11-26".
std::optional<std::string> closedUtcDay(const std::string& dataset,
                                        std::uint32_t yyyymmdd);

// The XNAS session of one LOCAL (America/New_York) date, as UTC ns, half-open;
// nullopt when that date is not a trading day or the calendar cannot say.
// Exposed for the tests.
struct Session {
  std::int64_t fromNs = 0;
  std::int64_t toNs   = 0;
};
std::optional<Session> xnasSession(std::uint32_t localYyyymmdd);

// Whether US daylight time is in force on a local date (second Sunday of
// March to first Sunday of November, the rule since 2007). The 02:00 switch
// falls on a Sunday, when there is no session, so a date-level answer is exact
// for every session. Exposed for the tests.
bool usDaylightTime(std::uint32_t localYyyymmdd);

}  // namespace krn::data::venue
