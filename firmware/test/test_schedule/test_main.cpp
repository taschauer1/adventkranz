#include <unity.h>

#include "schedule.h"

void setUp() {}
void tearDown() {}

void test_weekday_office_hours() {
    const schedule::Config config{7 * 60, 18 * 60, false};
    TEST_ASSERT_FALSE(schedule::isActive(config, 3, 6 * 60 + 59));
    TEST_ASSERT_TRUE(schedule::isActive(config, 3, 7 * 60));
    TEST_ASSERT_TRUE(schedule::isActive(config, 3, 17 * 60 + 59));
    TEST_ASSERT_FALSE(schedule::isActive(config, 3, 18 * 60));
}

void test_weekends() {
    const schedule::Config off{7 * 60, 18 * 60, false};
    const schedule::Config on{7 * 60, 18 * 60, true};
    TEST_ASSERT_FALSE(schedule::isActive(off, 0, 12 * 60));
    TEST_ASSERT_FALSE(schedule::isActive(off, 6, 12 * 60));
    TEST_ASSERT_TRUE(schedule::isActive(on, 0, 12 * 60));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_weekday_office_hours);
    RUN_TEST(test_weekends);
    return UNITY_END();
}
