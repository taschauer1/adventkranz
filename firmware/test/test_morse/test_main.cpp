#include <unity.h>

#include <string>

#include "morse.h"

void setUp() {}
void tearDown() {}

// The signal sampled once per unit as a string of 1 (on) and 0 (off).
static std::string pattern(const char* text, int units) {
    std::string result;
    for (int i = 0; i < units; i++) result += morse::signal(text, static_cast<uint32_t>(i) * 100 + 50, 100) ? '1' : '0';
    return result;
}

void test_codes() {
    TEST_ASSERT_EQUAL_STRING(".-", morse::code('A'));
    TEST_ASSERT_EQUAL_STRING("...", morse::code('S'));
    TEST_ASSERT_EQUAL_STRING("---", morse::code('O'));
    TEST_ASSERT_EQUAL_STRING("--..", morse::code('Z'));
    TEST_ASSERT_EQUAL_STRING("-----", morse::code('0'));
    TEST_ASSERT_EQUAL_STRING("----.", morse::code('9'));
    TEST_ASSERT_EQUAL_STRING(".-.-.-", morse::code('.'));
    TEST_ASSERT_NULL(morse::code('a'));
    TEST_ASSERT_NULL(morse::code('!'));
}

void test_sos_timing() {
    // S = 1 0 1 0 1, letter gap 000, O = 111 0 111 0 111, letter gap, S, then 14 units pause and again.
    const std::string sos = "10101" "000" "11101110111" "000" "10101";
    const std::string pause(14, '0');
    TEST_ASSERT_EQUAL_STRING((sos + pause + sos).c_str(), pattern("SOS", static_cast<int>(sos.size() * 2 + 14)).c_str());
}

void test_word_gap_and_unknown_characters() {
    // "E E": dot, 7 units word gap, dot. Unknown characters and extra spaces change nothing.
    const std::string expected = std::string("1") + std::string(7, '0') + "1" + std::string(14, '0');
    TEST_ASSERT_EQUAL_STRING(expected.c_str(), pattern("E E", 23).c_str());
    TEST_ASSERT_EQUAL_STRING(expected.c_str(), pattern(" E  !E ", 23).c_str());
}

void test_empty_text_is_off() {
    for (uint32_t t = 0; t < 5000; t += 50) {
        TEST_ASSERT_FALSE(morse::signal("", t, 100));
        TEST_ASSERT_FALSE(morse::signal("!!", t, 100));
        TEST_ASSERT_FALSE(morse::signal(nullptr, t, 100));
    }
    TEST_ASSERT_FALSE(morse::signal("SOS", 0, 0));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_codes);
    RUN_TEST(test_sos_timing);
    RUN_TEST(test_word_gap_and_unknown_characters);
    RUN_TEST(test_empty_text_is_off);
    return UNITY_END();
}
