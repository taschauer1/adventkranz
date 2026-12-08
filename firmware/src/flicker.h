#pragma once

#include <cstdint>

// Candle flame simulation. Pure functions of (seed, time) so every candle flickers differently
// and the behaviour is reproducible in tests.
namespace flicker {

struct Rgb {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

// Smooth 1D value noise in [0, 1].
float noise1d(uint32_t seed, float x);

// Flame brightness in [0.05, 1]. agitation 0 = calm, 1 = restless.
float brightness(uint32_t seed, uint32_t millis, float agitation);

// Warm flame colour for a brightness in [0, 1]: deep orange when dim, warm yellow when bright.
Rgb flameColor(float brightness);

// Flame in a chosen colour: the colour scaled by the flame brightness, a touch warmer when dim.
Rgb tintedColor(Rgb color, float brightness);

// Disco: every candle runs through the colour wheel, offset from its neighbours, pulsing at 120 bpm.
Rgb discoColor(int candle, uint32_t millis);

// Herzschlag: red "lub-dub" at 60 bpm, the same on every candle.
Rgb heartbeatColor(uint32_t millis);

// Einsatz: blue double flashes, candles 1-2 and 3-4 alternating like the lights on an ambulance.
Rgb emergencyColor(int candle, uint32_t millis);

// Lagerfeuer: deep red-orange, restless flame with sparks now and then.
Rgb campfireColor(uint32_t seed, uint32_t millis);

// Ampel: candles 1-3 are red, yellow and green of an Austrian traffic light (with flashing green), candle 4 stays
// dark. Unlit lamps glow faintly like the lenses of a real traffic light.
Rgb trafficLightColor(int candle, uint32_t millis);

// Glühwürmchen: mostly dark, now and then a yellow-green glow at a random moment.
Rgb fireflyColor(uint32_t seed, uint32_t millis);

// Drehspiegel: a blue beam turns round the four candles like an old rotating beacon.
Rgb beaconColor(int candle, uint32_t millis);

// Blitzer: blue triple flashes, candles 1-2 and 3-4 alternating, a white flash on all four in between.
Rgb strobeColor(int candle, uint32_t millis);

// Rot-Blau: red on candles 1 and 3, blue on 2 and 4, alternating with triple flashes.
Rgb redBlueColor(int candle, uint32_t millis);

// Lauflicht: a warm white dot runs round the candles with a fading tail.
Rgb chaserColor(int candle, uint32_t millis);

// Christbaum: every candle twinkles in red, green or gold and changes colour now and then, with a rare sparkle.
Rgb christmasColor(uint32_t seed, uint32_t millis);

// Gewitter: dark stormy blue, now and then lightning on some candles, sometimes twice.
Rgb thunderstormColor(int candle, uint32_t millis);

// Sonnenaufgang: from dark red over orange to warm white within kSunriseMillis after the effect started, then stays.
constexpr uint32_t kSunriseMillis = 10UL * 60 * 1000;
Rgb sunriseColor(uint32_t sinceStartMillis);

// Matrix: faint green, drops of bright green fall at random moments and fade.
Rgb matrixColor(uint32_t seed, uint32_t millis);

// Atmen: brightness in [0.04, 1] rising and falling slowly, like the sleep light of a laptop (4 s).
float breathe(uint32_t millis);

// Feuerwerk: a rocket rises on a random candle, bursts white and falls apart in coloured sparks on its neighbours.
Rgb fireworksColor(int candle, uint32_t millis);

// Sternschnuppe: strength in [0, 1] of a rare bright streak rushing over the four candles (overlay on the flames).
float shootingStar(int candle, uint32_t millis);

// Neonröhre: flickers on like an old tube in the first 2.5 s after the effect started, then glows steadily with a
// faint hum; color is the tube colour.
Rgb neonColor(uint32_t seed, uint32_t sinceStartMillis, Rgb color);

// Wackelkontakt: brightness factor in [0, 1] for the faulty candle: short drop-outs, now and then a longer buzzing one.
float looseContact(uint32_t seed, uint32_t millis);

// Alarmierung: yellow, three short beeps and a pause like a pager.
Rgb pagerColor(uint32_t millis);

// Rotes Kreuz: candles 1 and 3 red, 2 and 4 white, swapping every 2 s with a cross-fade.
Rgb redCrossColor(int candle, uint32_t millis);

// Vorbeifahrt: an emergency vehicle comes in from candle 1, flashes past and leaves at candle 4, then a pause.
Rgb passByColor(int candle, uint32_t millis);

// Pong: a ball bounces between candle 1 and 4; the end candles are the paddles and flash when they hit.
Rgb pongColor(int candle, uint32_t millis);

// Pomodoro: 25 min focus, the candles go out one after another from 4 to 1, then 5 min break; repeats.
constexpr uint32_t kPomodoroFocusMillis = 25UL * 60 * 1000;
constexpr uint32_t kPomodoroBreakMillis = 5UL * 60 * 1000;
struct Pomodoro {
    bool inBreak;
    bool lit;  // during focus: whether this candle still burns
};
Pomodoro pomodoro(int candle, uint32_t sinceStartMillis);

// Faint grey glow of a candle that just went out.
Rgb smokeColor(uint32_t seed, uint32_t millis);

// Ignition envelope in [0, ~1.3]: a short match-like flare, then settles at 1.
float ignition(uint32_t sinceIgnitedMillis);

}  // namespace flicker
