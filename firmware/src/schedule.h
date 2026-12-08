#pragma once

// Office hours: outside them the wreath fades out.
namespace schedule {

struct Config {
    int startMinute;  // minutes after midnight, e.g. 7 * 60
    int endMinute;    // exclusive, e.g. 18 * 60
    bool weekends;    // also on Saturday and Sunday
};

// weekday: 0 = Sunday ... 6 = Saturday; minuteOfDay: 0..1439.
bool isActive(const Config& config, int weekday, int minuteOfDay);

}  // namespace schedule
