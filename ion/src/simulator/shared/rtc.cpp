#include <ion/rtc.h>
#include <time.h>
#include <limits.h>

static Ion::RTC::Mode s_mode = Ion::RTC::Mode::HSE;
static int s_clockOffset = 0;

void Ion::RTC::setMode(Ion::RTC::Mode mode) {
  s_mode = mode;
}

Ion::RTC::Mode Ion::RTC::mode() {
  return s_mode;
}

int Ion::RTC::clockOffset() {
  return s_clockOffset;
}

void Ion::RTC::setClockOffset(int seconds) {
  s_clockOffset = seconds;
}

void Ion::RTC::setDateTime(Ion::RTC::DateTime dateTime) {
  struct tm localTm = {};
  localTm.tm_sec = dateTime.tm_sec;
  localTm.tm_min = dateTime.tm_min;
  localTm.tm_hour = dateTime.tm_hour;
  localTm.tm_mday = dateTime.tm_mday;
  localTm.tm_mon = dateTime.tm_mon - 1;
  localTm.tm_year = dateTime.tm_year - 1900;
  localTm.tm_isdst = -1;
  time_t localTime = mktime(&localTm);
  double offset = difftime(localTime, time(nullptr));
  if (localTime != static_cast<time_t>(-1) && offset >= -INT_MAX && offset <= INT_MAX) {
    s_clockOffset = static_cast<int>(offset);
  }
}

Ion::RTC::DateTime Ion::RTC::dateTime() {
  time_t localTime = time(nullptr) + s_clockOffset;
  struct tm *localTm = localtime(&localTime);

  return DateTime {
    localTm->tm_sec,
    localTm->tm_min,
    localTm->tm_hour,
    localTm->tm_mday,
    localTm->tm_mon + 1,
    localTm->tm_year + 1900,
    localTm->tm_wday != 0 ? localTm->tm_wday - 1 : 6,
  };
}
