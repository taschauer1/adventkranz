#include "advent.h"

namespace advent {

// Howard Hinnant's days_from_civil.
long daysFromCivil(Date date) {
    long y = date.year - (date.month <= 2 ? 1 : 0);
    const long era = (y >= 0 ? y : y - 399) / 400;
    const long yoe = y - era * 400;
    const long mp = (date.month + 9) % 12;
    const long doy = (153 * mp + 2) / 5 + date.day - 1;
    const long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

int dayOfWeek(Date date) {
    // 1970-01-01 was a Thursday (4).
    long weekday = (daysFromCivil(date) + 4) % 7;
    return static_cast<int>(weekday < 0 ? weekday + 7 : weekday);
}

static Date civilFromDays(long days) {
    days += 719468;
    const long era = (days >= 0 ? days : days - 146096) / 146097;
    const long doe = days - era * 146097;
    const long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const long mp = (5 * doy + 2) / 153;
    const int day = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    const int month = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    const int year = static_cast<int>(yoe + era * 400 + (month <= 2 ? 1 : 0));
    return {year, month, day};
}

Date fourthAdvent(int year) {
    const Date christmasEve{year, 12, 24};
    return civilFromDays(daysFromCivil(christmasEve) - dayOfWeek(christmasEve));
}

int litCandles(Date today) {
    if (today.month == 1 && today.day <= 6) return 4;
    if (today.month == 12 && today.day >= 24) return 4;

    const long day = daysFromCivil(today);
    const long first = daysFromCivil(fourthAdvent(today.year)) - 21;
    if (day < first) return 0;

    const long count = (day - first) / 7 + 1;
    return static_cast<int>(count > 4 ? 4 : count);
}

}  // namespace advent
