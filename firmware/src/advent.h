#pragma once

// Pure calendar logic for the Advent wreath. No Arduino dependencies so it can be unit tested natively.
namespace advent {

struct Date {
    int year;
    int month;  // 1..12
    int day;    // 1..31
};

// Days since 1970-01-01 (proleptic Gregorian calendar).
long daysFromCivil(Date date);

// 0 = Sunday ... 6 = Saturday.
int dayOfWeek(Date date);

// The 4th Advent is the last Sunday on or before December 24th.
Date fourthAdvent(int year);

// Number of candles to light on the given day:
// 0 before the 1st Advent, 1..4 during Advent, 4 from Dec 24th to Jan 6th, otherwise 0.
int litCandles(Date today);

}  // namespace advent
