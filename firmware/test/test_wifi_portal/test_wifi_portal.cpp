#include <unity.h>

#include "wifi_portal.h"

void setUp() {}
void tearDown() {}

void test_closed_while_connected() {
    TEST_ASSERT_FALSE(portal::shouldOpen(0, 999999));
}

void test_opens_after_two_minutes() {
    TEST_ASSERT_FALSE(portal::shouldOpen(1000, 1000 + portal::kOpenAfterMillis - 1));
    TEST_ASSERT_TRUE(portal::shouldOpen(1000, 1000 + portal::kOpenAfterMillis));
}

void test_survives_millis_wraparound() {
    TEST_ASSERT_FALSE(portal::shouldOpen(0xFFFFFF00u, 0x00000100u));
    TEST_ASSERT_TRUE(portal::shouldOpen(0xFFFFFF00u, portal::kOpenAfterMillis));
}

void test_escapes_html() {
    TEST_ASSERT_EQUAL_STRING("a&lt;b&gt;&amp;&quot;x&#39;", portal::escapeHtml("a<b>&\"x'").c_str());
    TEST_ASSERT_EQUAL_STRING("iToilet_Pro_Max", portal::escapeHtml("iToilet_Pro_Max").c_str());
}

void test_ssid_rules() {
    TEST_ASSERT_FALSE(portal::validSsid(""));
    TEST_ASSERT_TRUE(portal::validSsid("x"));
    TEST_ASSERT_TRUE(portal::validSsid(std::string(32, 'a')));
    TEST_ASSERT_FALSE(portal::validSsid(std::string(33, 'a')));
}

void test_password_rules() {
    TEST_ASSERT_TRUE(portal::validPassword(""));
    TEST_ASSERT_FALSE(portal::validPassword("1234567"));
    TEST_ASSERT_TRUE(portal::validPassword("12345678"));
    TEST_ASSERT_TRUE(portal::validPassword(std::string(63, 'a')));
    TEST_ASSERT_FALSE(portal::validPassword(std::string(64, 'a')));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_closed_while_connected);
    RUN_TEST(test_opens_after_two_minutes);
    RUN_TEST(test_survives_millis_wraparound);
    RUN_TEST(test_escapes_html);
    RUN_TEST(test_ssid_rules);
    RUN_TEST(test_password_rules);
    return UNITY_END();
}
