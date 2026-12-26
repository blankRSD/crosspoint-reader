#include <gtest/gtest.h>

#include <ctime>

#include "ClockFormat.h"

namespace {

struct tm makeTime(int year, int mon, int mday, int wday, int yday, int hour, int min) {
  struct tm t{};
  t.tm_year = year - 1900;
  t.tm_mon = mon - 1;
  t.tm_mday = mday;
  t.tm_wday = wday;
  t.tm_yday = yday;
  t.tm_hour = hour;
  t.tm_min = min;
  return t;
}

}  // namespace

TEST(ClockFormatTest, Formats24HourAnd12HourTimes) {
  char buf[8] = {};
  const char* meridiem = "X";

  EXPECT_TRUE(clockformat::formatTimeDigits(makeTime(2026, 12, 26, 6, 359, 0, 5), false, buf, sizeof(buf), &meridiem));
  EXPECT_STREQ(buf, "00:05");
  EXPECT_EQ(meridiem, nullptr);

  EXPECT_TRUE(clockformat::formatTimeDigits(makeTime(2026, 12, 26, 6, 359, 0, 5), true, buf, sizeof(buf), &meridiem));
  EXPECT_STREQ(buf, "12:05");
  EXPECT_STREQ(meridiem, "AM");

  EXPECT_TRUE(clockformat::formatTimeDigits(makeTime(2026, 12, 26, 6, 359, 12, 0), true, buf, sizeof(buf), &meridiem));
  EXPECT_STREQ(buf, "12:00");
  EXPECT_STREQ(meridiem, "PM");

  EXPECT_TRUE(clockformat::formatTimeDigits(makeTime(2026, 12, 26, 6, 359, 17, 48), true, buf, sizeof(buf), &meridiem));
  EXPECT_STREQ(buf, "5:48");
  EXPECT_STREQ(meridiem, "PM");
}

TEST(ClockFormatTest, FormatsWeekdayAndDate) {
  char weekday[16] = {};
  char date[32] = {};
  const auto t = makeTime(2026, 12, 26, 6, 359, 17, 48);

  EXPECT_TRUE(clockformat::formatWeekday(t, weekday, sizeof(weekday)));
  EXPECT_STREQ(weekday, "Saturday");

  EXPECT_TRUE(clockformat::formatDate(t, date, sizeof(date)));
  EXPECT_STREQ(date, "December 26, 2026");
}

TEST(ClockFormatTest, MinuteKeyChangesAcrossBoundaries) {
  EXPECT_NE(clockformat::minuteKey(makeTime(2026, 12, 26, 6, 359, 17, 48)),
            clockformat::minuteKey(makeTime(2026, 12, 26, 6, 359, 17, 49)));
  EXPECT_NE(clockformat::minuteKey(makeTime(2026, 12, 31, 4, 364, 23, 59)),
            clockformat::minuteKey(makeTime(2027, 1, 1, 5, 0, 0, 0)));
}

TEST(ClockFormatTest, RejectsInvalidInputsAndSmallBuffers) {
  char tiny[4] = {};
  const auto valid = makeTime(2026, 12, 26, 6, 359, 12, 0);
  EXPECT_FALSE(clockformat::formatTimeDigits(valid, false, tiny, sizeof(tiny)));
  EXPECT_FALSE(clockformat::formatWeekday(valid, tiny, sizeof(tiny)));
  EXPECT_FALSE(clockformat::formatDate(valid, tiny, sizeof(tiny)));

  char buf[32] = {};
  auto bad = valid;
  bad.tm_hour = 24;
  EXPECT_FALSE(clockformat::formatTimeDigits(bad, false, buf, sizeof(buf)));
}
