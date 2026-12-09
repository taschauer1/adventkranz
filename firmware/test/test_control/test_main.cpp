#include <unity.h>

#include <cstring>
#include <string>

#include "control.h"

void setUp() {}
void tearDown() {}

static int burningCount(const control::State& s, int advent) {
    int n = 0;
    for (int i = 0; i < control::kCandles; i++) n += control::shouldBurn(s, i, advent) ? 1 : 0;
    return n;
}

void test_defaults_follow_calendar() {
    control::State s;
    TEST_ASSERT_TRUE(s.power);
    TEST_ASSERT_TRUE(s.automatic);
    TEST_ASSERT_TRUE(control::shouldBurn(s, 0, 2));
    TEST_ASSERT_TRUE(control::shouldBurn(s, 1, 2));
    TEST_ASSERT_FALSE(control::shouldBurn(s, 2, 2));
    TEST_ASSERT_EQUAL(0, burningCount(s, 0));
    TEST_ASSERT_EQUAL(4, burningCount(s, 4));
}

void test_power_off_darkens_everything() {
    control::State s;
    TEST_ASSERT_TRUE(control::setPower(s, false));
    TEST_ASSERT_EQUAL(0, burningCount(s, 3));
    TEST_ASSERT_FALSE(control::setPower(s, false));
    s.automatic = false;
    s.manual[2] = true;
    TEST_ASSERT_EQUAL(0, burningCount(s, 3));
}

void test_switching_a_candle_takes_over_the_calendar() {
    control::State s;
    // 2nd Advent: candles 1 and 2 burn; switching on candle 4 keeps them and adds it.
    TEST_ASSERT_TRUE(control::setCandle(s, 3, true, 2));
    TEST_ASSERT_FALSE(s.automatic);
    TEST_ASSERT_TRUE(control::shouldBurn(s, 0, 2));
    TEST_ASSERT_TRUE(control::shouldBurn(s, 1, 2));
    TEST_ASSERT_FALSE(control::shouldBurn(s, 2, 2));
    TEST_ASSERT_TRUE(control::shouldBurn(s, 3, 2));
    // The calendar no longer matters.
    TEST_ASSERT_EQUAL(3, burningCount(s, 4));
}

void test_switching_off_a_burning_candle_in_automatic() {
    control::State s;
    TEST_ASSERT_TRUE(control::setCandle(s, 0, false, 3));
    TEST_ASSERT_FALSE(s.automatic);
    TEST_ASSERT_FALSE(control::shouldBurn(s, 0, 3));
    TEST_ASSERT_TRUE(control::shouldBurn(s, 1, 3));
    TEST_ASSERT_TRUE(control::shouldBurn(s, 2, 3));
}

void test_same_candle_state_in_manual_is_no_change() {
    control::State s;
    s.automatic = false;
    TEST_ASSERT_FALSE(control::setCandle(s, 1, false, 0));
    TEST_ASSERT_TRUE(control::setCandle(s, 1, true, 0));
    TEST_ASSERT_FALSE(control::setCandle(s, 1, true, 0));
    TEST_ASSERT_FALSE(control::setCandle(s, 7, true, 0));
}

void test_candle_on_while_off_turns_wreath_on_with_only_that_candle() {
    control::State s;
    s.automatic = false;
    s.manual[0] = s.manual[1] = true;
    control::setPower(s, false);
    TEST_ASSERT_TRUE(control::setCandle(s, 2, true, 4));
    TEST_ASSERT_TRUE(s.power);
    TEST_ASSERT_EQUAL(1, burningCount(s, 4));
    TEST_ASSERT_TRUE(control::shouldBurn(s, 2, 4));
}

void test_candle_on_while_off_in_automatic() {
    control::State s;
    control::setPower(s, false);
    TEST_ASSERT_TRUE(control::setCandle(s, 0, true, 3));
    TEST_ASSERT_TRUE(s.power);
    TEST_ASSERT_FALSE(s.automatic);
    TEST_ASSERT_EQUAL(1, burningCount(s, 3));
}

void test_automatic_off_keeps_picture_and_on_returns_to_calendar() {
    control::State s;
    TEST_ASSERT_TRUE(control::setAutomatic(s, false, 3));
    TEST_ASSERT_EQUAL(3, burningCount(s, 3));
    TEST_ASSERT_EQUAL(3, burningCount(s, 1));  // stays at 3 even if the calendar changes
    TEST_ASSERT_FALSE(control::setAutomatic(s, false, 3));
    TEST_ASSERT_TRUE(control::setAutomatic(s, true, 1));
    TEST_ASSERT_EQUAL(1, burningCount(s, 1));
}

void test_automatic_off_while_power_off_keeps_manual() {
    control::State s;
    s.manual[3] = true;
    control::setPower(s, false);
    TEST_ASSERT_TRUE(control::setAutomatic(s, false, 2));
    TEST_ASSERT_TRUE(s.manual[3]);
    TEST_ASSERT_FALSE(s.manual[0]);
}

void test_brightness_and_office_hours() {
    control::State s;
    TEST_ASSERT_TRUE(control::setBrightness(s, 100));
    TEST_ASSERT_FALSE(control::setBrightness(s, 100));
    TEST_ASSERT_EQUAL_UINT8(100, s.brightness);
    TEST_ASSERT_TRUE(control::setOfficeHours(s, false));
    TEST_ASSERT_FALSE(control::setOfficeHours(s, false));
}

static control::Command parse(const char* text) { return control::parseCommand(text, std::strlen(text)); }

void test_parse_plain_payloads() {
    TEST_ASSERT_TRUE(parse("ON").valid);
    TEST_ASSERT_TRUE(parse("ON").on);
    TEST_ASSERT_TRUE(parse("off").valid);
    TEST_ASSERT_FALSE(parse("off").on);
    TEST_ASSERT_FALSE(parse("").valid);
    TEST_ASSERT_FALSE(parse("ONN").valid);
    TEST_ASSERT_FALSE(parse("toggle").valid);
}

void test_parse_json() {
    control::Command c = parse("{\"state\":\"ON\",\"brightness\":120}");
    TEST_ASSERT_TRUE(c.valid);
    TEST_ASSERT_TRUE(c.on);
    TEST_ASSERT_TRUE(c.hasBrightness);
    TEST_ASSERT_EQUAL_UINT8(120, c.brightness);

    c = parse("{\"state\":\"OFF\"}");
    TEST_ASSERT_TRUE(c.valid);
    TEST_ASSERT_FALSE(c.on);
    TEST_ASSERT_FALSE(c.hasBrightness);

    TEST_ASSERT_EQUAL_UINT8(255, parse("{\"state\":\"ON\",\"brightness\":999}").brightness);
    TEST_ASSERT_FALSE(parse("{\"brightness\":10}").valid);
    TEST_ASSERT_FALSE(parse("{\"state\":\"MAYBE\"}").valid);
    TEST_ASSERT_FALSE(parse("{broken").valid);
}

void test_color_and_candle_light() {
    control::State s;
    TEST_ASSERT_TRUE(s.candleLight);
    TEST_ASSERT_TRUE(control::setColor(s, 0, 80, 255));
    TEST_ASSERT_FALSE(s.candleLight);
    TEST_ASSERT_EQUAL_UINT8(80, s.color[1]);
    TEST_ASSERT_FALSE(control::setColor(s, 0, 80, 255));
    TEST_ASSERT_TRUE(control::setCandleLight(s));
    TEST_ASSERT_FALSE(control::setCandleLight(s));
    TEST_ASSERT_EQUAL_UINT8(255, s.color[2]);  // the colour is kept for later
    TEST_ASSERT_TRUE(control::setColor(s, 0, 80, 255));  // same colour, but leaves Kerzenlicht
}

void test_parse_color_and_effect() {
    control::Command c = parse("{\"state\":\"ON\",\"color\":{\"r\":10,\"g\":300,\"b\":-5}}");
    TEST_ASSERT_TRUE(c.valid);
    TEST_ASSERT_TRUE(c.hasColor);
    TEST_ASSERT_EQUAL_UINT8(10, c.color[0]);
    TEST_ASSERT_EQUAL_UINT8(255, c.color[1]);
    TEST_ASSERT_EQUAL_UINT8(0, c.color[2]);
    TEST_ASSERT_FALSE(c.candleLight);
    TEST_ASSERT_FALSE(parse("{\"state\":\"ON\",\"color\":{\"r\":10}}").hasColor);
    TEST_ASSERT_TRUE(parse("{\"state\":\"ON\",\"effect\":\"Kerzenlicht\"}").candleLight);
    TEST_ASSERT_FALSE(parse("{\"state\":\"ON\",\"effect\":\"Party\"}").candleLight);
    TEST_ASSERT_FALSE(parse("{\"state\":\"ON\",\"effect\":\"Party\"}").hasEffect);
}

void test_effects() {
    control::State s;
    TEST_ASSERT_EQUAL_STRING("Kerzenlicht", control::reportedEffect(s));
    TEST_ASSERT_TRUE(control::setEffect(s, control::Effect::Disco));
    TEST_ASSERT_EQUAL_STRING("Disco", control::reportedEffect(s));
    TEST_ASSERT_TRUE(s.candleLight);  // the colour stays
    TEST_ASSERT_TRUE(control::setCandleLight(s));  // Kerzenlicht ends the effect
    TEST_ASSERT_EQUAL_STRING("Kerzenlicht", control::reportedEffect(s));
    control::setEffect(s, control::Effect::Choke);
    TEST_ASSERT_TRUE(control::setColor(s, 1, 2, 3));  // a colour ends it as well
    TEST_ASSERT_NULL(control::reportedEffect(s));
    TEST_ASSERT_TRUE(control::setEffect(s, control::Effect::Restless));
    TEST_ASSERT_EQUAL_STRING("Unruhig", control::reportedEffect(s));
    TEST_ASSERT_FALSE(s.candleLight);
    TEST_ASSERT_TRUE(control::setBlownOut(s, true));
    TEST_ASSERT_FALSE(control::setBlownOut(s, true));
}

void test_parse_effects() {
    control::Command c = parse("{\"state\":\"ON\",\"effect\":\"Ersticken\"}");
    TEST_ASSERT_TRUE(c.hasEffect);
    TEST_ASSERT_EQUAL(static_cast<int>(control::Effect::Choke), static_cast<int>(c.effect));
    TEST_ASSERT_FALSE(c.candleLight);
    TEST_ASSERT_TRUE(parse("{\"state\":\"ON\",\"effect\":\"Disco\"}").hasEffect);
    TEST_ASSERT_TRUE(parse("{\"state\":\"ON\",\"effect\":\"Unruhig\"}").hasEffect);
    TEST_ASSERT_FALSE(parse("{\"state\":\"ON\",\"effect\":\"Kerzenlicht\"}").hasEffect);
}

void test_all_effects_parse_and_report() {
    for (control::Effect e : control::kEffects) {
        const char* name = control::effectName(e);
        TEST_ASSERT_NOT_NULL(name);
        const std::string payload = std::string("{\"state\":\"ON\",\"effect\":\"") + name + "\"}";
        control::Command c = parse(payload.c_str());
        TEST_ASSERT_TRUE(c.hasEffect);
        TEST_ASSERT_EQUAL(static_cast<int>(e), static_cast<int>(c.effect));
        control::State s;
        control::setEffect(s, e);
        TEST_ASSERT_EQUAL_STRING(name, control::reportedEffect(s));
    }
    // Every effect number from 1 to kLastEffect is listed exactly once, and the names differ.
    constexpr int count = sizeof control::kEffects / sizeof control::kEffects[0];
    TEST_ASSERT_EQUAL(static_cast<int>(control::kLastEffect), count);
    for (int v = 1; v <= static_cast<int>(control::kLastEffect); v++) {
        int found = 0;
        for (control::Effect e : control::kEffects) found += static_cast<int>(e) == v ? 1 : 0;
        TEST_ASSERT_EQUAL(1, found);
    }
    for (int i = 0; i < count; i++)
        for (int j = i + 1; j < count; j++)
            TEST_ASSERT_TRUE(std::strcmp(control::effectName(control::kEffects[i]), control::effectName(control::kEffects[j])) != 0);
    TEST_ASSERT_EQUAL_STRING("Glühwürmchen", control::effectName(control::Effect::Fireflies));
    TEST_ASSERT_EQUAL_STRING("Rot-Blau", control::effectName(control::Effect::RedBlue));
    for (control::Effect e : {control::Effect::Emergency, control::Effect::TrafficLight, control::Effect::Beacon,
                              control::Effect::Strobe, control::Effect::RedBlue, control::Effect::Chaser})
        TEST_ASSERT_TRUE(control::usesAllCandles(e));
    TEST_ASSERT_FALSE(control::usesAllCandles(control::Effect::Christmas));
    TEST_ASSERT_FALSE(control::usesAllCandles(control::Effect::Heartbeat));
    TEST_ASSERT_FALSE(control::usesAllCandles(control::Effect::None));
}

void test_morse_text() {
    control::State s;
    TEST_ASSERT_EQUAL_STRING("FROHE WEIHNACHTEN", s.morseText);
    TEST_ASSERT_FALSE(control::setMorseText(s, "frohe weihnachten"));  // same after upper case
    TEST_ASSERT_TRUE(control::setMorseText(s, "  Grüße   aus Öst-Graz! "));
    TEST_ASSERT_EQUAL_STRING("GRUESSE AUS OEST-GRAZ", s.morseText);
    TEST_ASSERT_TRUE(control::setMorseText(s, "CI ok?"));
    TEST_ASSERT_EQUAL_STRING("CI OK?", s.morseText);
    TEST_ASSERT_TRUE(control::setMorseText(s, "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"));  // 40
    TEST_ASSERT_EQUAL_size_t(control::kMorseTextMax, std::strlen(s.morseText));
    TEST_ASSERT_TRUE(control::setMorseText(s, "!!"));
    TEST_ASSERT_EQUAL_STRING("", s.morseText);
}

void test_shining() {
    control::State s;
    TEST_ASSERT_TRUE(control::isShining(s, 2, true));
    TEST_ASSERT_FALSE(control::isShining(s, 2, false));  // outside office hours, "Bürozeiten beachten" on
    TEST_ASSERT_FALSE(control::isShining(s, 0, true));   // before the first Advent nothing burns

    control::setOfficeHours(s, false);
    TEST_ASSERT_TRUE(control::isShining(s, 2, false));  // office hours ignored

    control::setPower(s, false);
    TEST_ASSERT_FALSE(control::isShining(s, 2, true));
    control::setPower(s, true);

    control::setBlownOut(s, true);
    TEST_ASSERT_FALSE(control::isShining(s, 1, true));  // the only candle is blown out and just smokes
    TEST_ASSERT_TRUE(control::isShining(s, 2, true));
    control::setBlownOut(s, false);

    control::setEffect(s, control::Effect::Emergency);
    TEST_ASSERT_TRUE(control::isShining(s, 0, true));  // uses all four candles whatever the calendar says
    control::setOfficeHours(s, true);
    TEST_ASSERT_FALSE(control::isShining(s, 0, false));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_all_effects_parse_and_report);
    RUN_TEST(test_morse_text);
    RUN_TEST(test_shining);
    RUN_TEST(test_defaults_follow_calendar);
    RUN_TEST(test_power_off_darkens_everything);
    RUN_TEST(test_switching_a_candle_takes_over_the_calendar);
    RUN_TEST(test_switching_off_a_burning_candle_in_automatic);
    RUN_TEST(test_same_candle_state_in_manual_is_no_change);
    RUN_TEST(test_candle_on_while_off_turns_wreath_on_with_only_that_candle);
    RUN_TEST(test_candle_on_while_off_in_automatic);
    RUN_TEST(test_automatic_off_keeps_picture_and_on_returns_to_calendar);
    RUN_TEST(test_automatic_off_while_power_off_keeps_manual);
    RUN_TEST(test_brightness_and_office_hours);
    RUN_TEST(test_parse_plain_payloads);
    RUN_TEST(test_parse_json);
    RUN_TEST(test_color_and_candle_light);
    RUN_TEST(test_parse_color_and_effect);
    RUN_TEST(test_effects);
    RUN_TEST(test_parse_effects);
    return UNITY_END();
}
