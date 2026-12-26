#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <ctime>

namespace clockformat {

inline constexpr const char* WEEKDAYS[] = {
    "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday",
};

inline constexpr const char* MONTHS[] = {
    "January", "February", "March",     "April",   "May",      "June",
    "July",    "August",   "September", "October", "November", "December",
};

// Monotonic minute identifier for change detection across minute/day/year boundaries.
inline int64_t minuteKey(const struct tm& local) {
  const int64_t year = static_cast<int64_t>(local.tm_year) + 1900;
  return (year * 366 + local.tm_yday) * 1440 + local.tm_hour * 60 + local.tm_min;
}

// Formats clock digits without AM/PM suffix so digits can render in a large font.
// `digitsBuf` needs >= 6 bytes ("HH:MM\0"). `meridiemOut` receives "AM"/"PM" in
// 12-hour mode, or nullptr in 24-hour mode.
inline bool formatTimeDigits(const struct tm& local, const bool use12Hour, char* digitsBuf, const size_t digitsSize,
                             const char** meridiemOut = nullptr) {
  if (!digitsBuf || digitsSize < 6) return false;
  if (local.tm_hour < 0 || local.tm_hour > 23 || local.tm_min < 0 || local.tm_min > 59) return false;

  if (use12Hour) {
    const bool pm = local.tm_hour >= 12;
    int hour12 = local.tm_hour % 12;
    if (hour12 == 0) hour12 = 12;
    snprintf(digitsBuf, digitsSize, "%d:%02d", hour12, local.tm_min);
    if (meridiemOut) *meridiemOut = pm ? "PM" : "AM";
  } else {
    snprintf(digitsBuf, digitsSize, "%02d:%02d", local.tm_hour, local.tm_min);
    if (meridiemOut) *meridiemOut = nullptr;
  }
  return true;
}

inline bool formatWeekday(const struct tm& local, char* buf, const size_t bufSize) {
  if (!buf || bufSize < 10) return false;
  if (local.tm_wday < 0 || local.tm_wday > 6) return false;
  snprintf(buf, bufSize, "%s", WEEKDAYS[local.tm_wday]);
  return true;
}

// Formats e.g. "December 26, 2026". Needs >= 20 bytes.
inline bool formatDate(const struct tm& local, char* buf, const size_t bufSize) {
  if (!buf || bufSize < 20) return false;
  if (local.tm_mon < 0 || local.tm_mon > 11 || local.tm_mday < 1 || local.tm_mday > 31) return false;
  const int year = local.tm_year + 1900;
  snprintf(buf, bufSize, "%s %d, %d", MONTHS[local.tm_mon], local.tm_mday, year);
  return true;
}

}  // namespace clockformat
