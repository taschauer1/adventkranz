#include <unity.h>

#include "advent.h"

using advent::Date;

void setUp() {}
void tearDown() {}

static void assertDate(Date expected, Date actual) {
    TEST_ASSERT_EQUAL_INT(expected.year, actual.year);
    TEST_ASSERT_EQUAL_INT(expected.month, actual.month);
    TEST_ASSERT_EQUAL_INT(expected.day, actual.day);
}

void test_day_of_week() {
    TEST_ASSERT_EQUAL_INT(4, advent::dayOfWeek({1970, 1, 1}));    // Thursday
    TEST_ASSERT_EQUAL_INT(4, advent::dayOfWeek({2026, 12, 3}));   // Thursday
    TEST_ASSERT_EQUAL_INT(0, advent::dayOfWeek({2026, 11, 29}));  // Sunday
    TEST_ASSERT_EQUAL_INT(1, advent::dayOfWeek({1969, 12, 29}));  // Monday, before the epoch
}

void test_fourth_advent() {
    assertDate({2026, 12, 20}, advent::fourthAdvent(2026));  // Dec 24th is a Thursday
    assertDate({2022, 12, 18}, advent::fourthAdvent(2022));  // Dec 25th is a Sunday
    assertDate({2023, 12, 24}, advent::fourthAdvent(2023));  // Dec 24th itself is a Sunday
    assertDate({2027, 12, 19}, advent::fourthAdvent(2027));  // Dec 25th is a Saturday
}

void test_lit_candles_2026() {
    TEST_ASSERT_EQUAL_INT(0, advent::litCandles({2026, 11, 28}));
    TEST_ASSERT_EQUAL_INT(1, advent::litCandles({2026, 11, 29}));  // 1st Advent
    TEST_ASSERT_EQUAL_INT(1, advent::litCandles({2026, 12, 3}));
    TEST_ASSERT_EQUAL_INT(1, advent::litCandles({2026, 12, 5}));
    TEST_ASSERT_EQUAL_INT(2, advent::litCandles({2026, 12, 6}));   // 2nd Advent
    TEST_ASSERT_EQUAL_INT(3, advent::litCandles({2026, 12, 13}));
    TEST_ASSERT_EQUAL_INT(4, advent::litCandles({2026, 12, 20}));
    TEST_ASSERT_EQUAL_INT(4, advent::litCandles({2026, 12, 24}));
    TEST_ASSERT_EQUAL_INT(4, advent::litCandles({2026, 12, 31}));
}

void test_lit_candles_edges() {
    TEST_ASSERT_EQUAL_INT(4, advent::litCandles({2027, 1, 1}));
    TEST_ASSERT_EQUAL_INT(4, advent::litCandles({2027, 1, 6}));
    TEST_ASSERT_EQUAL_INT(0, advent::litCandles({2027, 1, 7}));
    TEST_ASSERT_EQUAL_INT(0, advent::litCandles({2026, 7, 15}));
    TEST_ASSERT_EQUAL_INT(4, advent::litCandles({2022, 12, 18}));  // 4th Advent a week before Christmas
    TEST_ASSERT_EQUAL_INT(1, advent::litCandles({2023, 12, 3}));   // 1st Advent when Dec 24th is a Sunday
    TEST_ASSERT_EQUAL_INT(0, advent::litCandles({2023, 12, 2}));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_day_of_week);
    RUN_TEST(test_fourth_advent);
    RUN_TEST(test_lit_candles_2026);
    RUN_TEST(test_lit_candles_edges);
    return UNITY_END();
}
