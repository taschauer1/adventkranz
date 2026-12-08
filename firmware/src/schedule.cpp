#include "schedule.h"

namespace schedule {

bool isActive(const Config& config, int weekday, int minuteOfDay) {
    if (!config.weekends && (weekday == 0 || weekday == 6)) return false;
    return minuteOfDay >= config.startMinute && minuteOfDay < config.endMinute;
}

}  // namespace schedule
