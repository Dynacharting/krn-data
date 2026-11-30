//
// The venue calendar a closed day is recorded complete-and-empty on (ENC-1664).
//
// Every expectation is a date checked against the Nasdaq schedule or the NVDA
// trades job's measured first/last prints (VenueCalendar.hpp), not derived from
// the code under test.
//

#include "krn/data/VenueCalendar.hpp"

#include <gtest/gtest.h>

#include <cstdint>

namespace {

using namespace krn::data;

constexpr std::int64_t kHourNs = 3600000000000LL;
// 2026-10-23T00:00Z and 2026-11-06T00:00Z.
constexpr std::int64_t k1023 = 1792713600000000000LL;
constexpr std::int64_t k1106 = 1793923200000000000LL;

TEST(VenueCalendar, UsDaylightTimeFollowsTheSince2007Rule) {
  // 2026: second Sunday of March is 03-08, first Sunday of November is 11-01.
  EXPECT_FALSE(venue::usDaylightTime(20260307));
  EXPECT_TRUE(venue::usDaylightTime(20260308));
  EXPECT_TRUE(venue::usDaylightTime(20261031));
  EXPECT_FALSE(venue::usDaylightTime(20261101));
  // 2025: 03-09 and 11-02.
  EXPECT_FALSE(venue::usDaylightTime(20250308));
  EXPECT_TRUE(venue::usDaylightTime(20250309));
  EXPECT_TRUE(venue::usDaylightTime(20251101));
  EXPECT_FALSE(venue::usDaylightTime(20251102));
}

TEST(VenueCalendar, TheXnasSessionIs0400To2000NewYorkInUtc) {
  // EDT: measured first print 08:00Z, last just before 00:00Z the next day.
  const auto edt = venue::xnasSession(20261023);
  ASSERT_TRUE(edt.has_value());
  EXPECT_EQ(edt->fromNs, k1023 + 8 * kHourNs);
  EXPECT_EQ(edt->toNs, k1023 + 24 * kHourNs);
  // EST: 09:00Z to 01:00Z the next day (the 553 Saturday-UTC prints).
  const auto est = venue::xnasSession(20261106);
  ASSERT_TRUE(est.has_value());
  EXPECT_EQ(est->fromNs, k1106 + 9 * kHourNs);
  EXPECT_EQ(est->toNs, k1106 + 25 * kHourNs);
  EXPECT_FALSE(venue::xnasSession(20261024).has_value());  // Saturday
  EXPECT_FALSE(venue::xnasSession(20261126).has_value());  // Thanksgiving
  EXPECT_TRUE(venue::xnasSession(20261111).has_value());   // Veterans Day trades
}

TEST(VenueCalendar, AWeekendIsClosedOnlyWhereNoSessionReachesTheUtcDay) {
  const std::string x = "XNAS.ITCH";
  // EDT weekend: Friday's session ends at 00:00Z Saturday, so both are closed.
  EXPECT_EQ(venue::closedUtcDay(x, 20261024), "weekend");
  EXPECT_EQ(venue::closedUtcDay(x, 20261025), "weekend");
  EXPECT_EQ(venue::closedUtcDay(x, 20261031), "weekend");
  EXPECT_EQ(venue::closedUtcDay(x, 20261101), "weekend");  // the DST switch Sunday
  // EST weekend: Friday's session runs to 01:00Z SATURDAY. Saturday is open —
  // the NVDA job delivered a file for it — and only Sunday is closed.
  EXPECT_FALSE(venue::closedUtcDay(x, 20261107).has_value());
  EXPECT_EQ(venue::closedUtcDay(x, 20261108), "weekend");
  EXPECT_FALSE(venue::closedUtcDay(x, 20261114).has_value());
  EXPECT_EQ(venue::closedUtcDay(x, 20261115), "weekend");
}

TEST(VenueCalendar, AWeekdayIsNeverClosedUnlessItIsAHoliday) {
  const std::string x = "XNAS.ITCH";
  for (const std::uint32_t d : {20261019u, 20261020u, 20261021u, 20261022u, 20261023u,
                                20261026u, 20261027u, 20261102u, 20261109u, 20261116u}) {
    EXPECT_FALSE(venue::closedUtcDay(x, d).has_value()) << d;
  }
  // A Monday holiday: Sunday before and itself have no session.
  EXPECT_EQ(venue::closedUtcDay(x, 20260119), "holiday 2026-01-19");
  EXPECT_EQ(venue::closedUtcDay(x, 20260907), "holiday 2026-09-07");
  // Thanksgiving Thursday is NOT a closed UTC day: Wednesday's session runs to
  // 01:00Z Thursday. The calendar answers per UTC day, not per local date.
  EXPECT_FALSE(venue::closedUtcDay(x, 20261126).has_value());
  // Good Friday 2026-04-03 (EDT): Thursday ends 00:00Z Friday, so Friday UTC
  // is closed, as are Saturday and Sunday.
  EXPECT_EQ(venue::closedUtcDay(x, 20260403), "holiday 2026-04-03");
  EXPECT_EQ(venue::closedUtcDay(x, 20260404), "weekend");
  // 2027, where the year boundary 2026-12-31 -> 2027-01-01 is inside the table:
  // New Year's Day (a Friday, EST) is not a closed UTC day, Thursday's session
  // runs to 01:00Z; the next Saturday is (Friday was the holiday).
  EXPECT_FALSE(venue::closedUtcDay(x, 20270101).has_value());
  EXPECT_EQ(venue::closedUtcDay(x, 20270102), "weekend");
  EXPECT_EQ(venue::closedUtcDay(x, 20270118), "holiday 2027-01-18");
}

TEST(VenueCalendar, EveryUnknownIsOpen) {
  // Another venue, a year with no holiday table, and a day whose previous
  // local date falls outside the table: never closed.
  EXPECT_FALSE(venue::closedUtcDay("GLBX.MDP3", 20261024).has_value());
  EXPECT_FALSE(venue::closedUtcDay("XNAS.ITCH", 20241026).has_value());
  EXPECT_FALSE(venue::closedUtcDay("XNAS.ITCH", 20280101).has_value());
  EXPECT_FALSE(venue::closedUtcDay("XNAS.ITCH", 20250101).has_value());
  EXPECT_FALSE(venue::xnasSession(20240102).has_value());
}

}  // namespace
