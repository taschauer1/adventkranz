#include <unity.h>

#include <initializer_list>

#include "flicker.h"

void setUp() {}
void tearDown() {}

void test_noise_range_and_smoothness() {
    float previous = flicker::noise1d(42, 0.0f);
    for (int i = 1; i < 10000; i++) {
        const float v = flicker::noise1d(42, i * 0.01f);
        TEST_ASSERT_TRUE(v >= 0.0f && v <= 1.0f);
        TEST_ASSERT_TRUE(v - previous < 0.05f && previous - v < 0.05f);  // no jumps between frames
        previous = v;
    }
}

void test_brightness_range() {
    for (uint32_t t = 0; t < 600000; t += 16) {
        for (float agitation : {0.0f, 1.0f}) {
            const float b = flicker::brightness(0x1A2B3C4Du, t, agitation);
            TEST_ASSERT_TRUE(b >= 0.05f && b <= 1.0f);
        }
    }
}

void test_candles_differ() {
    int differentFrames = 0;
    for (uint32_t t = 0; t < 60000; t += 100) {
        const float a = flicker::brightness(0x1A2B3C4Du, t, 0.0f);
        const float b = flicker::brightness(0x5E6F7081u, t, 0.0f);
        if (a - b > 0.05f || b - a > 0.05f) differentFrames++;
    }
    TEST_ASSERT_GREATER_THAN(300, differentFrames);  // of 600 frames
}

void test_agitation_is_more_restless() {
    float calm = 0.0f;
    float restless = 0.0f;
    float lastCalm = flicker::brightness(7, 0, 0.0f);
    float lastRestless = flicker::brightness(7, 0, 1.0f);
    for (uint32_t t = 16; t < 120000; t += 16) {
        const float c = flicker::brightness(7, t, 0.0f);
        const float r = flicker::brightness(7, t, 1.0f);
        calm += c > lastCalm ? c - lastCalm : lastCalm - c;
        restless += r > lastRestless ? r - lastRestless : lastRestless - r;
        lastCalm = c;
        lastRestless = r;
    }
    TEST_ASSERT_TRUE(restless > calm * 1.5f);
}

void test_flame_color_is_warm() {
    for (float b = 0.0f; b <= 1.0f; b += 0.05f) {
        const flicker::Rgb c = flicker::flameColor(b);
        TEST_ASSERT_TRUE(c.r >= c.g && c.g >= c.b);
    }
    const flicker::Rgb full = flicker::flameColor(1.0f);
    TEST_ASSERT_EQUAL_UINT8(255, full.r);
}

void test_ignition_settles() {
    TEST_ASSERT_EQUAL_FLOAT(0.0f, flicker::ignition(0));
    TEST_ASSERT_TRUE(flicker::ignition(150) > 1.0f);  // flare
    TEST_ASSERT_EQUAL_FLOAT(1.0f, flicker::ignition(1500));
    TEST_ASSERT_EQUAL_FLOAT(1.0f, flicker::ignition(60000));
}

void test_tinted_color() {
    const flicker::Rgb blue{0, 80, 255};
    const flicker::Rgb full = flicker::tintedColor(blue, 1.0f);
    TEST_ASSERT_EQUAL_UINT8(0, full.r);
    TEST_ASSERT_EQUAL_UINT8(80, full.g);
    TEST_ASSERT_EQUAL_UINT8(255, full.b);
    const flicker::Rgb dim = flicker::tintedColor(blue, 0.5f);
    TEST_ASSERT_TRUE(dim.b < 255 && dim.b > 0);
    TEST_ASSERT_TRUE(dim.r > 0);  // a bit warmer when dim
    const flicker::Rgb off = flicker::tintedColor(blue, 0.0f);
    TEST_ASSERT_EQUAL_UINT8(0, off.r + off.g + off.b);
}

void test_disco_color() {
    // Bright and colourful on the beat, never fully dark, neighbours differ.
    const flicker::Rgb a = flicker::discoColor(0, 0);
    const flicker::Rgb b = flicker::discoColor(1, 0);
    TEST_ASSERT_EQUAL_UINT8(255, a.r);
    TEST_ASSERT_TRUE(a.r != b.r || a.g != b.g || a.b != b.b);
    for (uint32_t t = 0; t < 8000; t += 37) {
        const flicker::Rgb c = flicker::discoColor(2, t);
        TEST_ASSERT_TRUE(c.r + c.g + c.b > 60);
    }
}

static int sum(flicker::Rgb c) { return c.r + c.g + c.b; }

void test_heartbeat() {
    // Red, bright on the beat, a second weaker beat, dim in between but never dark.
    const flicker::Rgb lub = flicker::heartbeatColor(40);
    TEST_ASSERT_EQUAL_UINT8(255, lub.r);
    TEST_ASSERT_TRUE(lub.g < 20 && lub.b < 40);
    const flicker::Rgb dub = flicker::heartbeatColor(320);
    TEST_ASSERT_TRUE(dub.r > 150 && dub.r < lub.r);
    const flicker::Rgb rest = flicker::heartbeatColor(900);
    TEST_ASSERT_TRUE(rest.r > 0 && rest.r < 40);
    TEST_ASSERT_EQUAL_UINT8(lub.r, flicker::heartbeatColor(1040).r);  // 60 bpm
}

void test_emergency() {
    // Left pair flashes twice, then the right pair; blue only.
    TEST_ASSERT_TRUE(sum(flicker::emergencyColor(0, 10)) > 0);
    TEST_ASSERT_TRUE(sum(flicker::emergencyColor(1, 150)) > 0);
    TEST_ASSERT_EQUAL(0, sum(flicker::emergencyColor(2, 10)));
    TEST_ASSERT_EQUAL(0, sum(flicker::emergencyColor(0, 100)));
    TEST_ASSERT_TRUE(sum(flicker::emergencyColor(3, 460)) > 0);
    TEST_ASSERT_EQUAL(0, sum(flicker::emergencyColor(0, 460)));
    const flicker::Rgb on = flicker::emergencyColor(0, 0);
    TEST_ASSERT_TRUE(on.b > on.r && on.b > on.g);
}

void test_campfire() {
    // Always warm (red over green, hardly blue unless a spark), and sparks happen.
    int sparks = 0;
    for (uint32_t t = 0; t < 60000; t += 30) {
        const flicker::Rgb c = flicker::campfireColor(0x1234u, t);
        TEST_ASSERT_TRUE(c.r >= c.g);
        if (c.b > 30) sparks++;
    }
    TEST_ASSERT_TRUE(sparks > 0);
}

void test_traffic_light() {
    // Red phase: red on, green lens dim.
    TEST_ASSERT_EQUAL_UINT8(255, flicker::trafficLightColor(0, 1000).r);
    TEST_ASSERT_TRUE(flicker::trafficLightColor(2, 1000).g < 20);
    TEST_ASSERT_EQUAL(0, sum(flicker::trafficLightColor(3, 1000)));  // candle 4 stays dark
    // Red-yellow.
    TEST_ASSERT_EQUAL_UINT8(255, flicker::trafficLightColor(0, 5500).r);
    TEST_ASSERT_EQUAL_UINT8(255, flicker::trafficLightColor(1, 5500).r);
    // Green.
    TEST_ASSERT_EQUAL_UINT8(255, flicker::trafficLightColor(2, 8000).g);
    TEST_ASSERT_TRUE(flicker::trafficLightColor(0, 8000).r < 20);
    TEST_ASSERT_EQUAL(0, sum(flicker::trafficLightColor(3, 8000)));
    // Flashing green.
    TEST_ASSERT_EQUAL_UINT8(255, flicker::trafficLightColor(2, 11700).g);
    TEST_ASSERT_TRUE(flicker::trafficLightColor(2, 12200).g < 20);
    // Yellow, then red again.
    TEST_ASSERT_EQUAL_UINT8(255, flicker::trafficLightColor(1, 16000).r);
    TEST_ASSERT_TRUE(flicker::trafficLightColor(2, 16000).g < 20);
    TEST_ASSERT_EQUAL_UINT8(255, flicker::trafficLightColor(0, 17500 + 1000).r);
}

void test_fireflies() {
    // Mostly dark, but every candle glows now and then, yellow-green.
    for (uint32_t seed : {0x1A2B3C4Du, 0x5E6F7081u, 0x92A3B4C5u, 0xD6E7F809u}) {
        int dark = 0, glow = 0;
        for (uint32_t t = 0; t < 60000; t += 50) {
            const flicker::Rgb c = flicker::fireflyColor(seed, t);
            if (sum(c) == 0) dark++;
            else {
                glow++;
                TEST_ASSERT_TRUE(c.g >= c.r && c.g > c.b);
            }
        }
        TEST_ASSERT_TRUE(glow > 0);
        TEST_ASSERT_TRUE(dark > glow);
    }
}

void test_beacon() {
    // The beam is on candle 1 at the start and on candle 2 a quarter turn later; the far side is (almost) dark.
    TEST_ASSERT_TRUE(flicker::beaconColor(0, 0).b > 240);
    TEST_ASSERT_TRUE(flicker::beaconColor(2, 0).b < 20);
    TEST_ASSERT_TRUE(flicker::beaconColor(1, 300).b > 240);
    TEST_ASSERT_TRUE(flicker::beaconColor(0, 300).b < flicker::beaconColor(1, 300).b);
    TEST_ASSERT_TRUE(flicker::beaconColor(0, 1200).b > 240);  // one turn
}

void test_strobe_and_red_blue() {
    TEST_ASSERT_TRUE(flicker::strobeColor(0, 10).b > 200);  // left blue
    TEST_ASSERT_EQUAL(0, sum(flicker::strobeColor(2, 10)));
    TEST_ASSERT_EQUAL(0, sum(flicker::strobeColor(0, 60)));  // between the flashes
    TEST_ASSERT_TRUE(flicker::strobeColor(3, 610).b > 200);  // right blue
    for (int i = 0; i < 4; i++) TEST_ASSERT_EQUAL(765, sum(flicker::strobeColor(i, 390)));  // white on all
    const flicker::Rgb red = flicker::redBlueColor(0, 10);
    TEST_ASSERT_TRUE(red.r > 200 && red.b < 20);
    TEST_ASSERT_EQUAL(0, sum(flicker::redBlueColor(1, 10)));
    TEST_ASSERT_TRUE(flicker::redBlueColor(3, 510).b > 200);
    TEST_ASSERT_EQUAL(0, sum(flicker::redBlueColor(2, 510)));
}

void test_chaser() {
    // The dot is on candle 1 at the start, candle 4 behind it fades, candle 2 ahead is darkest.
    TEST_ASSERT_EQUAL_UINT8(255, flicker::chaserColor(0, 0).r);
    TEST_ASSERT_TRUE(flicker::chaserColor(3, 0).r > flicker::chaserColor(2, 0).r);
    TEST_ASSERT_TRUE(flicker::chaserColor(2, 0).r > flicker::chaserColor(1, 0).r);
    TEST_ASSERT_EQUAL_UINT8(255, flicker::chaserColor(1, 400).r);
}

void test_christmas() {
    // Red, green or gold (or a white sparkle), every candle shows more than one colour over time.
    int red = 0, green = 0, gold = 0;
    for (uint32_t t = 0; t < 120000; t += 100) {
        const flicker::Rgb c = flicker::christmasColor(0x1A2B3C4Du, t);
        TEST_ASSERT_TRUE(sum(c) > 0);
        if (c.r > 100 && c.g < 30) red++;
        if (c.g > 80 && c.r < 30) green++;
        if (c.r > 100 && c.g > 40 && c.g < 120) gold++;
    }
    TEST_ASSERT_TRUE(red > 0 && green > 0 && gold > 0);
}

void test_thunderstorm() {
    // Mostly dark blue, lightning now and then.
    int flashes = 0;
    for (uint32_t t = 0; t < 120000; t += 20) {
        const flicker::Rgb c = flicker::thunderstormColor(1, t);
        TEST_ASSERT_TRUE(c.b >= c.r);
        if (c.r > 100) flashes++;
    }
    TEST_ASSERT_TRUE(flashes > 0);
    TEST_ASSERT_TRUE(flashes < 6000 / 10);  // well under a tenth of the time
}

void test_sunrise() {
    const flicker::Rgb start = flicker::sunriseColor(0);
    TEST_ASSERT_TRUE(start.r < 40 && start.g == 0);
    const flicker::Rgb middle = flicker::sunriseColor(flicker::kSunriseMillis / 2);
    TEST_ASSERT_EQUAL_UINT8(255, middle.r);
    TEST_ASSERT_TRUE(middle.g > 50 && middle.g < 120);
    const flicker::Rgb end = flicker::sunriseColor(flicker::kSunriseMillis);
    TEST_ASSERT_TRUE(end.g > 200 && end.b > 120);
    const flicker::Rgb later = flicker::sunriseColor(flicker::kSunriseMillis * 3);
    TEST_ASSERT_EQUAL(sum(end), sum(later));  // stays
    // Always getting brighter.
    int previous = -1;
    for (uint32_t t = 0; t <= flicker::kSunriseMillis; t += flicker::kSunriseMillis / 50) {
        TEST_ASSERT_TRUE(sum(flicker::sunriseColor(t)) >= previous);
        previous = sum(flicker::sunriseColor(t));
    }
}

void test_matrix_and_breathe() {
    int drops = 0;
    for (uint32_t t = 0; t < 60000; t += 50) {
        const flicker::Rgb c = flicker::matrixColor(0x5E6F7081u, t);
        TEST_ASSERT_TRUE(c.g >= c.r && c.g > 0);
        if (c.g > 200) drops++;
    }
    TEST_ASSERT_TRUE(drops > 0);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.04f, flicker::breathe(0));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f, flicker::breathe(2000));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.04f, flicker::breathe(4000));
    TEST_ASSERT_TRUE(flicker::breathe(1000) < 0.5f);  // longer dark than bright
}

void test_fireworks() {
    // Every 2.2 s one rocket: at the burst exactly one candle is white, later the sparks are colourful, then dark.
    for (uint32_t cycle = 0; cycle < 10; cycle++) {
        const uint32_t base = cycle * 2200;
        int white = 0;
        for (int i = 0; i < 4; i++) white += sum(flicker::fireworksColor(i, base + 200)) == 765 ? 1 : 0;
        TEST_ASSERT_EQUAL(1, white);
        for (int i = 0; i < 4; i++) TEST_ASSERT_EQUAL(0, sum(flicker::fireworksColor(i, base + 1800)));
    }
    int sparks = 0;
    for (uint32_t t = 0; t < 22000; t += 30)
        for (int i = 0; i < 4; i++) sparks += sum(flicker::fireworksColor(i, t)) > 0 && t % 2200 > 400 ? 1 : 0;
    TEST_ASSERT_TRUE(sparks > 0);
}

void test_shooting_star() {
    // Rare: some streaks within two minutes, but well under a tenth of the time; strength stays in [0, 1].
    int on = 0, total = 0;
    for (uint32_t t = 0; t < 120000; t += 20) {
        const float v = flicker::shootingStar(1, t);
        TEST_ASSERT_TRUE(v >= 0.0f && v <= 1.0f);
        on += v > 0.5f ? 1 : 0;
        total++;
    }
    TEST_ASSERT_TRUE(on > 0);
    TEST_ASSERT_TRUE(on < total / 10);
}

void test_neon() {
    const flicker::Rgb pink{255, 20, 140};
    // Starting: on and off; afterwards steady and close to the tube colour.
    int off = 0, on = 0;
    for (uint32_t t = 0; t < 2500; t += 35) (sum(flicker::neonColor(0x1234u, t, pink)) == 0 ? off : on)++;
    TEST_ASSERT_TRUE(off > 0 && on > 0);
    for (uint32_t t = 4000; t < 20000; t += 50) {
        const flicker::Rgb c = flicker::neonColor(0x1234u, t, pink);
        TEST_ASSERT_TRUE(c.r > 220 && c.b > 120 && c.g < 30);
    }
}

void test_loose_contact() {
    int out = 0, full = 0;
    for (uint32_t t = 0; t < 60000; t += 30) {
        const float v = flicker::looseContact(0x5E6F7081u, t);
        if (v < 0.5f) out++;
        if (v == 1.0f) full++;
    }
    TEST_ASSERT_TRUE(out > 0);
    TEST_ASSERT_TRUE(full > out);  // mostly works
}

void test_pager_and_red_cross() {
    TEST_ASSERT_EQUAL_UINT8(255, flicker::pagerColor(50).r);
    TEST_ASSERT_EQUAL(0, sum(flicker::pagerColor(200)));
    TEST_ASSERT_EQUAL_UINT8(255, flicker::pagerColor(650).r);
    TEST_ASSERT_EQUAL(0, sum(flicker::pagerColor(1500)));  // pause
    const flicker::Rgb red = flicker::redCrossColor(0, 500);
    const flicker::Rgb white = flicker::redCrossColor(1, 500);
    TEST_ASSERT_TRUE(red.r == 255 && red.g == 0);
    TEST_ASSERT_TRUE(white.r > 200 && white.g > 200 && white.b > 200);
    TEST_ASSERT_EQUAL_UINT8(0, flicker::redCrossColor(1, 2500).g);  // swapped
    TEST_ASSERT_TRUE(flicker::redCrossColor(0, 2500).g > 200);
}

void test_pass_by() {
    // The vehicle comes from candle 1: at first candle 1 is brightest, later candle 4; quiet at the end.
    auto blue = [](int candle, uint32_t t) { return flicker::passByColor(candle, t).b; };
    const uint32_t early = 4 * 450 / 4 + 10;   // ~0.5 s in, on a flash
    const uint32_t late = 7 * 450 + 10;        // ~3.2 s in, on a flash
    TEST_ASSERT_TRUE(blue(0, early) > blue(3, early));
    TEST_ASSERT_TRUE(blue(3, late) > blue(0, late));
    for (int i = 0; i < 4; i++) TEST_ASSERT_EQUAL(0, sum(flicker::passByColor(i, 5000)));
}

void test_pong() {
    // Paddle candle 1 flashes white at the start, the ball is in the middle after a quarter, candle 4 flashes at 1 s.
    TEST_ASSERT_EQUAL(765, sum(flicker::pongColor(0, 50)));
    TEST_ASSERT_TRUE(flicker::pongColor(1, 333).b > 200);
    TEST_ASSERT_EQUAL(765, sum(flicker::pongColor(3, 1050)));
    TEST_ASSERT_TRUE(sum(flicker::pongColor(3, 500)) > 0);  // a paddle is never fully dark
}

void test_pomodoro() {
    const uint32_t quarter = flicker::kPomodoroFocusMillis / 4;
    for (int i = 0; i < 4; i++) TEST_ASSERT_TRUE(flicker::pomodoro(i, 0).lit);
    TEST_ASSERT_FALSE(flicker::pomodoro(3, quarter).lit);  // candle 4 goes out first
    TEST_ASSERT_TRUE(flicker::pomodoro(2, quarter).lit);
    TEST_ASSERT_TRUE(flicker::pomodoro(0, flicker::kPomodoroFocusMillis - 1).lit);
    TEST_ASSERT_FALSE(flicker::pomodoro(1, flicker::kPomodoroFocusMillis - 1).lit);
    TEST_ASSERT_FALSE(flicker::pomodoro(0, flicker::kPomodoroFocusMillis - 1).inBreak);
    TEST_ASSERT_TRUE(flicker::pomodoro(0, flicker::kPomodoroFocusMillis).inBreak);
    const uint32_t round = flicker::kPomodoroFocusMillis + flicker::kPomodoroBreakMillis;
    TEST_ASSERT_TRUE(flicker::pomodoro(3, round).lit);  // starts again
    TEST_ASSERT_FALSE(flicker::pomodoro(3, round).inBreak);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_fireworks);
    RUN_TEST(test_shooting_star);
    RUN_TEST(test_neon);
    RUN_TEST(test_loose_contact);
    RUN_TEST(test_pager_and_red_cross);
    RUN_TEST(test_pass_by);
    RUN_TEST(test_pong);
    RUN_TEST(test_pomodoro);
    RUN_TEST(test_beacon);
    RUN_TEST(test_strobe_and_red_blue);
    RUN_TEST(test_chaser);
    RUN_TEST(test_christmas);
    RUN_TEST(test_thunderstorm);
    RUN_TEST(test_sunrise);
    RUN_TEST(test_matrix_and_breathe);
    RUN_TEST(test_heartbeat);
    RUN_TEST(test_emergency);
    RUN_TEST(test_campfire);
    RUN_TEST(test_traffic_light);
    RUN_TEST(test_fireflies);
    RUN_TEST(test_noise_range_and_smoothness);
    RUN_TEST(test_tinted_color);
    RUN_TEST(test_disco_color);
    RUN_TEST(test_brightness_range);
    RUN_TEST(test_candles_differ);
    RUN_TEST(test_agitation_is_more_restless);
    RUN_TEST(test_flame_color_is_warm);
    RUN_TEST(test_ignition_settles);
    return UNITY_END();
}
