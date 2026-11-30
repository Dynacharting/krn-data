#include "krn/data/VenueCalendar.hpp"

#include <algorithm>
#include <cstdio>
#include <iterator>

namespace krn::data::venue {

namespace {

constexpr std::int64_t kHourNs = 3600000000000LL;
constexpr std::int64_t kDayNs  = 24 * kHourNs;

// Howard Hinnant's days_from_civil: days since 1970-01-01.
std::int64_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2 ? 1 : 0;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return static_cast<std::int64_t>(era) * 146097 + static_cast<std::int64_t>(doe) - 719468;
}

std::uint32_t civilFromDays(std::int64_t z) {
  z += 719468;
  const std::int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned doe = static_cast<unsigned>(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  const unsigned d = doy - (153 * mp + 2) / 5 + 1;
  const unsigned m = mp < 10 ? mp + 3 : mp - 9;
  const std::int64_t y = static_cast<std::int64_t>(yoe) + era * 400 + (m <= 2 ? 1 : 0);
  return static_cast<std::uint32_t>(y * 10000 + m * 100 + d);
}

std::int64_t daysOf(std::uint32_t ymd) {
  return daysFromCivil(static_cast<int>(ymd / 10000), (ymd / 100) % 100, ymd % 100);
}

// 0 = Sunday … 6 = Saturday. 1970-01-01 was a Thursday.
int weekday(std::int64_t days) {
  const std::int64_t w = (days + 4) % 7;
  return static_cast<int>(w < 0 ? w + 7 : w);
}

// The nth (1-based) Sunday of a month, as days since the epoch.
std::int64_t nthSunday(int year, unsigned month, int n) {
  const std::int64_t first = daysFromCivil(year, month, 1);
  const int toSunday = (7 - weekday(first)) % 7;
  return first + toSunday + 7 * (n - 1);
}

// FULL-DAY closures of the US equity markets (NYSE and Nasdaq close together),
// from the exchanges' published calendars. Early closes are NOT here: an early
// close is still a session, and treating it as the full 04:00-20:00 one only
// makes fewer days closed — the safe direction.
constexpr std::uint32_t kHolidays[] = {
    // 2025
    20250101, 20250109,  // New Year's Day; national day of mourning (Carter)
    20250120, 20250217, 20250418, 20250526, 20250619, 20250704, 20250901,
    20251127, 20251225,
    // 2026
    20260101, 20260119, 20260216, 20260403, 20260525, 20260619,
    20260703,  // Independence Day observed (July 4 is a Saturday)
    20260907, 20261126, 20261225,
    // 2027 (Juneteenth, Independence Day and Christmas fall on weekends and
    // are observed on the adjacent weekday)
    20270101, 20270118, 20270215, 20270326, 20270531, 20270618, 20270705,
    20270906, 20271125, 20271224,
};

bool knownYear(std::uint32_t ymd) {
  const int y = static_cast<int>(ymd / 10000);
  return y >= kFirstHolidayYear && y <= kLastHolidayYear;
}

bool isHoliday(std::uint32_t ymd) {
  return std::find(std::begin(kHolidays), std::end(kHolidays), ymd) != std::end(kHolidays);
}

std::string isoDate(std::uint32_t ymd) {
  char buf[16];
  std::snprintf(buf, sizeof buf, "%04u-%02u-%02u", ymd / 10000, (ymd / 100) % 100,
                ymd % 100);
  return buf;
}

}  // namespace

bool usDaylightTime(std::uint32_t ymd) {
  const int y = static_cast<int>(ymd / 10000);
  const std::int64_t d = daysOf(ymd);
  return d >= nthSunday(y, 3, 2) && d < nthSunday(y, 11, 1);
}

std::optional<Session> xnasSession(std::uint32_t ymd) {
  if (!knownYear(ymd)) return std::nullopt;
  const std::int64_t d = daysOf(ymd);
  const int wd = weekday(d);
  if (wd == 0 || wd == 6 || isHoliday(ymd)) return std::nullopt;
  // Local 04:00 and 20:00, at UTC-4 (EDT) or UTC-5 (EST).
  const std::int64_t offset = (usDaylightTime(ymd) ? 4 : 5) * kHourNs;
  const std::int64_t midnightUtc = d * kDayNs;
  return Session{midnightUtc + 4 * kHourNs + offset, midnightUtc + 20 * kHourNs + offset};
}

std::optional<std::string> closedUtcDay(const std::string& dataset, std::uint32_t ymd) {
  if (dataset != "XNAS.ITCH") return std::nullopt;
  const std::int64_t d = daysOf(ymd);
  // A local date's session lies within [local 04:00, local 20:00), i.e. at
  // most [08:00Z, 01:00Z next day), so only the local dates d-1 and d can
  // touch UTC day d. Both must be within the calendar's years: an unknown
  // neighbour is "open", never "closed".
  const std::uint32_t prev = civilFromDays(d - 1);
  if (!knownYear(prev) || !knownYear(ymd)) return std::nullopt;
  const std::int64_t from = d * kDayNs;
  const std::int64_t to   = from + kDayNs;
  for (const std::uint32_t local : {prev, ymd}) {
    const auto s = xnasSession(local);
    if (s && s->fromNs < to && s->toNs > from) return std::nullopt;
  }
  const int wd = weekday(d);
  if (wd == 0 || wd == 6) return std::string("weekend");
  if (isHoliday(ymd)) return "holiday " + isoDate(ymd);
  // Not reachable for XNAS (a weekday that is not a holiday has a session),
  // but a closed day must always carry its reason.
  return "no session";
}

}  // namespace krn::data::venue
