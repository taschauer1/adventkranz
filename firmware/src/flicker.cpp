#include "flicker.h"

#include <cmath>

namespace flicker {

static uint32_t hash(uint32_t seed, int32_t i) {
    uint32_t h = seed * 0x9E3779B1u ^ static_cast<uint32_t>(i) * 0x85EBCA77u;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}

static float lattice(uint32_t seed, int32_t i) {
    return static_cast<float>(hash(seed, i) & 0xFFFFFF) / static_cast<float>(0xFFFFFF);
}

static float clamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

float noise1d(uint32_t seed, float x) {
    const float floorX = std::floor(x);
    const int32_t i = static_cast<int32_t>(floorX);
    const float f = x - floorX;
    const float t = f * f * (3.0f - 2.0f * f);  // smoothstep
    const float a = lattice(seed, i);
    const float b = lattice(seed, i + 1);
    return a + (b - a) * t;
}

float brightness(uint32_t seed, uint32_t millis, float agitation) {
    agitation = clamp(agitation, 0.0f, 1.0f);
    const float seconds = static_cast<float>(millis) / 1000.0f;

    // Slow sway, fast shimmer and rare dips (a draught in the office).
    const float sway = noise1d(seed, seconds * (1.3f + 2.0f * agitation));
    const float shimmer = noise1d(seed ^ 0xA5A5A5A5u, seconds * (9.0f + 10.0f * agitation));
    const float gust = noise1d(seed ^ 0x5A5A5A5Au, seconds * 0.4f);

    float value = 0.72f + (0.18f + 0.12f * agitation) * (sway - 0.5f) * 2.0f
                + (0.06f + 0.08f * agitation) * (shimmer - 0.5f) * 2.0f;
    if (gust > 0.88f) value -= (gust - 0.88f) * 3.5f;
    return clamp(value, 0.05f, 1.0f);
}

Rgb flameColor(float b) {
    b = clamp(b, 0.0f, 1.0f);
    // Interpolate from deep orange (dim) to warm yellow (bright), then scale by brightness.
    const float r = 255.0f;
    const float g = 70.0f + (150.0f - 70.0f) * b;
    const float bl = 5.0f + (40.0f - 5.0f) * b;
    return {static_cast<uint8_t>(r * b), static_cast<uint8_t>(g * b), static_cast<uint8_t>(bl * b)};
}

Rgb tintedColor(Rgb color, float b) {
    b = clamp(b, 0.0f, 1.0f);
    // Below full brightness blend a little towards red, like a real flame getting smaller.
    const float warm = (1.0f - b) * 0.25f;
    const float r = color.r + (255.0f - color.r) * warm;
    const float g = color.g * (1.0f - warm);
    const float bl = color.b * (1.0f - warm);
    return {static_cast<uint8_t>(r * b), static_cast<uint8_t>(g * b), static_cast<uint8_t>(bl * b)};
}

Rgb discoColor(int candle, uint32_t millis) {
    // Hue in [0, 6): a full turn every 4 s, the candles a quarter turn apart.
    float hue = std::fmod(static_cast<float>(millis) / 4000.0f * 6.0f + static_cast<float>(candle) * 1.5f, 6.0f);
    const int sector = static_cast<int>(hue);
    const float f = hue - static_cast<float>(sector);
    float r = 0, g = 0, b = 0;
    switch (sector) {
        case 0: r = 1; g = f; break;
        case 1: r = 1 - f; g = 1; break;
        case 2: g = 1; b = f; break;
        case 3: g = 1 - f; b = 1; break;
        case 4: r = f; b = 1; break;
        default: r = 1; b = 1 - f; break;
    }
    // Beat: 120 bpm = 2 per second, short flash then decay; never fully dark.
    const float phase = std::fmod(static_cast<float>(millis) / 500.0f, 1.0f);
    const float beat = 0.35f + 0.65f * (1.0f - phase) * (1.0f - phase);
    return {static_cast<uint8_t>(r * 255.0f * beat), static_cast<uint8_t>(g * 255.0f * beat), static_cast<uint8_t>(b * 255.0f * beat)};
}

static Rgb scaled(float r, float g, float b, float v) {
    v = clamp(v, 0.0f, 1.0f);
    return {static_cast<uint8_t>(r * v), static_cast<uint8_t>(g * v), static_cast<uint8_t>(b * v)};
}

Rgb heartbeatColor(uint32_t millis) {
    // One beat per second: a strong "lub", 280 ms later a weaker "dub"; each with a 40 ms attack and a decay.
    const float t = static_cast<float>(millis % 1000);
    auto beat = [t](float start, float strength) {
        const float x = t - start;
        if (x < 0) return 0.0f;
        if (x < 40) return strength * x / 40.0f;
        return strength * std::exp(-(x - 40.0f) / 110.0f);
    };
    const float lub = beat(0, 1.0f);
    const float dub = beat(280, 0.7f);
    return scaled(255, 8, 24, 0.06f + 0.94f * (lub > dub ? lub : dub));
}

Rgb emergencyColor(int candle, uint32_t millis) {
    // 900 ms cycle: left pair flashes twice, then the right pair.
    const uint32_t t = millis % 900;
    const uint32_t start = candle < 2 ? 0 : 450;
    const bool on = (t >= start && t < start + 70) || (t >= start + 140 && t < start + 210);
    return on ? Rgb{20, 60, 255} : Rgb{0, 0, 0};
}

Rgb campfireColor(uint32_t seed, uint32_t millis) {
    const float b = brightness(seed ^ 0xF17Eu, millis, 0.9f);
    float r = 255.0f, g = 30.0f + 80.0f * b, bl = 0.0f;
    float v = b;
    // A spark: in about 4 % of the 90 ms slots the candle flashes yellow and fades within the slot.
    const uint32_t slot = millis / 90;
    if (hash(seed ^ 0xC0FFEEu, static_cast<int32_t>(slot)) % 100 < 4) {
        const float spark = 1.0f - static_cast<float>(millis % 90) / 90.0f;
        g += (220.0f - g) * spark;
        bl += 90.0f * spark;
        v += (1.0f - v) * spark;
    }
    return scaled(r, g, bl, v);
}

Rgb trafficLightColor(int candle, uint32_t millis) {
    // Red 5 s, red-yellow 1.5 s, green 5 s, green flashing 4 s, yellow 2 s.
    const uint32_t t = millis % 17500;
    const bool red = t < 6500;
    const bool yellow = (t >= 5000 && t < 6500) || t >= 15500;
    const bool green = (t >= 6500 && t < 11500) || (t >= 11500 && t < 15500 && (t - 11500) % 1000 < 500);
    constexpr float kLens = 0.05f;
    switch (candle) {
        case 0: return scaled(255, 0, 0, red ? 1.0f : kLens);
        case 1: return scaled(255, 140, 0, yellow ? 1.0f : kLens);
        case 2: return scaled(0, 255, 40, green ? 1.0f : kLens);
        default: return {0, 0, 0};
    }
}

Rgb fireflyColor(uint32_t seed, uint32_t millis) {
    // 2.5 s slots, shifted per candle; in a bit less than half of them the candle glows once:
    // 300 ms up, 1.2 s down.
    const uint32_t t = millis + seed % 2500;
    const uint32_t h = hash(seed ^ 0xF1F1F1F1u, static_cast<int32_t>(t / 2500));
    if (h % 100 >= 45) return {0, 0, 0};
    const int32_t x = static_cast<int32_t>(t % 2500) - static_cast<int32_t>((h >> 8) % 900);
    if (x < 0 || x >= 1500) return {0, 0, 0};
    float v = x < 300 ? static_cast<float>(x) / 300.0f : 1.0f - static_cast<float>(x - 300) / 1200.0f;
    return scaled(170, 255, 20, v * v);
}

static constexpr float kPi = 3.14159265f;

// Distance going round the four candles, in [0, 2].
static float ringDistance(float a, float b) {
    float d = std::fabs(a - b);
    d = std::fmod(d, 4.0f);
    return d > 2.0f ? 4.0f - d : d;
}

Rgb beaconColor(int candle, uint32_t millis) {
    // One turn every 1.2 s; the beam is about one and a half candles wide.
    const float beam = std::fmod(static_cast<float>(millis) / 1200.0f * 4.0f, 4.0f);
    const float d = ringDistance(beam, static_cast<float>(candle));
    float v = d < 1.2f ? 1.0f - d / 1.2f : 0.0f;
    return scaled(20, 60, 255, 0.03f + 0.97f * v * v);
}

static bool inFlash(uint32_t t, uint32_t start, int count, uint32_t every, uint32_t length) {
    for (int i = 0; i < count; i++) {
        const uint32_t s = start + static_cast<uint32_t>(i) * every;
        if (t >= s && t < s + length) return true;
    }
    return false;
}

Rgb strobeColor(int candle, uint32_t millis) {
    // 1 s cycle: left pair three blue flashes, white on all, right pair three blue flashes, white on all.
    const uint32_t t = millis % 1000;
    if (inFlash(t, 380, 1, 0, 40) || inFlash(t, 880, 1, 0, 40)) return {255, 255, 255};
    const uint32_t start = candle < 2 ? 0 : 500;
    return inFlash(t, start, 3, 100, 50) ? Rgb{20, 60, 255} : Rgb{0, 0, 0};
}

Rgb redBlueColor(int candle, uint32_t millis) {
    // 1 s cycle: candles 1 and 3 flash red three times, then candles 2 and 4 blue.
    const uint32_t t = millis % 1000;
    const bool red = candle % 2 == 0;
    if (!inFlash(t, red ? 0 : 500, 3, 100, 60)) return {0, 0, 0};
    return red ? Rgb{255, 0, 10} : Rgb{20, 60, 255};
}

Rgb chaserColor(int candle, uint32_t millis) {
    // One round every 1.6 s; the tail behind the dot fades out over about two candles.
    const float head = std::fmod(static_cast<float>(millis) / 1600.0f * 4.0f, 4.0f);
    float behind = head - static_cast<float>(candle);
    if (behind < 0) behind += 4.0f;
    const float v = behind < 0.35f ? 1.0f : std::exp(-(behind - 0.35f) * 1.8f);
    return scaled(255, 200, 120, v);
}

Rgb christmasColor(uint32_t seed, uint32_t millis) {
    static const Rgb kColors[3] = {{255, 10, 10}, {10, 200, 30}, {255, 150, 20}};
    // A new colour every 3 s (shifted per candle), cross-fading over the last 400 ms.
    const uint32_t t = millis + seed % 3000;
    const uint32_t slot = t / 3000;
    const Rgb now = kColors[hash(seed, static_cast<int32_t>(slot)) % 3];
    const Rgb next = kColors[hash(seed, static_cast<int32_t>(slot + 1)) % 3];
    const uint32_t inSlot = t % 3000;
    const float mix = inSlot > 2600 ? static_cast<float>(inSlot - 2600) / 400.0f : 0.0f;
    const float twinkle = 0.55f + 0.45f * noise1d(seed ^ 0x7777u, static_cast<float>(millis) / 250.0f);
    // A white sparkle in about 2 % of the 80 ms slots.
    if (hash(seed ^ 0xBEEFu, static_cast<int32_t>(millis / 80)) % 100 < 2) return {255, 240, 200};
    return scaled(now.r + (next.r - now.r) * mix, now.g + (next.g - now.g) * mix, now.b + (next.b - now.b) * mix, twinkle);
}

Rgb thunderstormColor(int candle, uint32_t millis) {
    // Stormy dark blue that moves a little.
    const float cloud = 0.6f + 0.4f * noise1d(0x5703u + static_cast<uint32_t>(candle), static_cast<float>(millis) / 900.0f);
    Rgb sky = scaled(8, 12, 45, cloud);
    // Lightning: in about 55 % of the 4 s slots, at a random moment, on a random set of candles (at least one).
    const uint32_t slot = millis / 4000;
    const uint32_t h = hash(0x7A1Bu, static_cast<int32_t>(slot));
    if (h % 100 >= 55) return sky;
    const uint32_t mask = ((h >> 12) & 0xF) | (1u << ((h >> 20) % 4));
    if (!(mask & (1u << candle))) return sky;
    const int32_t x = static_cast<int32_t>(millis % 4000) - static_cast<int32_t>((h >> 8) % 3000);
    float v = 0.0f;
    if (x >= 0 && x < 120) v = 1.0f - static_cast<float>(x) / 120.0f;                 // first flash
    else if ((h & 0x10) && x >= 200 && x < 380) v = 0.8f * (1.0f - static_cast<float>(x - 200) / 180.0f);  // second
    if (v <= 0.0f) return sky;
    return {static_cast<uint8_t>(sky.r + (200 - sky.r) * v), static_cast<uint8_t>(sky.g + (210 - sky.g) * v),
            static_cast<uint8_t>(sky.b + (255 - sky.b) * v)};
}

Rgb sunriseColor(uint32_t since) {
    static const float kKeys[5][3] = {{20, 0, 0}, {170, 20, 0}, {255, 80, 0}, {255, 150, 40}, {255, 210, 140}};
    const float x = since >= kSunriseMillis ? 1.0f : static_cast<float>(since) / static_cast<float>(kSunriseMillis);
    const float pos = x * 4.0f;
    const int i = pos >= 4.0f ? 3 : static_cast<int>(pos);
    const float f = pos - static_cast<float>(i);
    const float* a = kKeys[i];
    const float* b = kKeys[i + 1];
    return {static_cast<uint8_t>(a[0] + (b[0] - a[0]) * f), static_cast<uint8_t>(a[1] + (b[1] - a[1]) * f),
            static_cast<uint8_t>(a[2] + (b[2] - a[2]) * f)};
}

Rgb matrixColor(uint32_t seed, uint32_t millis) {
    // 700 ms slots, shifted per candle; in 40 % a drop: a pale flash, then bright green fading out.
    const uint32_t t = millis + seed % 700;
    if (hash(seed ^ 0x3A7Bu, static_cast<int32_t>(t / 700)) % 100 >= 40) return scaled(0, 255, 60, 0.03f);
    const uint32_t x = t % 700;
    if (x < 60) return {180, 255, 180};
    return scaled(0, 255, 60, 0.03f + 0.97f * std::exp(-static_cast<float>(x - 60) / 250.0f));
}

float breathe(uint32_t millis) {
    const float phase = static_cast<float>(millis % 4000) / 4000.0f;
    const float wave = (1.0f - std::cos(2.0f * kPi * phase)) / 2.0f;  // 0 -> 1 -> 0
    return 0.04f + 0.96f * wave * wave;  // squared: longer dark, short bright
}

Rgb fireworksColor(int candle, uint32_t millis) {
    static const Rgb kColors[5] = {{255, 20, 20}, {20, 255, 60}, {40, 80, 255}, {255, 180, 0}, {220, 40, 255}};
    // One rocket every 2.2 s on a random candle in a random colour.
    const uint32_t t = millis % 2200;
    const uint32_t h = hash(0xF1AEu, static_cast<int32_t>(millis / 2200));
    const int rocket = static_cast<int>(h % 4);
    const Rgb c = kColors[(h >> 4) % 5];
    const float d = ringDistance(static_cast<float>(rocket), static_cast<float>(candle));
    if (t < 150) return candle == rocket ? scaled(255, 220, 150, static_cast<float>(t) / 150.0f) : Rgb{0, 0, 0};  // rising
    if (t < 300) return candle == rocket ? Rgb{255, 255, 255} : Rgb{0, 0, 0};                                      // burst
    if (t >= 1600) return {0, 0, 0};
    // Sparks reach the neighbours a little later and the far candle last; they twinkle while they fade.
    const float x = static_cast<float>(t - 300) / 1300.0f;
    const float delay = d * 0.12f;
    if (x < delay) return {0, 0, 0};
    float v = 1.0f - (x - delay) / (1.0f - delay);
    v = v * v * (d > 1.5f ? 0.5f : 1.0f);
    if (hash(static_cast<uint32_t>(candle) ^ 0x5A4Bu, static_cast<int32_t>(millis / 60)) % 3 == 0) v *= 0.3f;
    return scaled(c.r, c.g, c.b, v);
}

float shootingStar(int candle, uint32_t millis) {
    // In half of the 8 s slots a streak at a random moment, left or right round, 600 ms over the wreath.
    const uint32_t h = hash(0x57A2u, static_cast<int32_t>(millis / 8000));
    if (h % 100 >= 50) return 0.0f;
    const int32_t x = static_cast<int32_t>(millis % 8000) - static_cast<int32_t>((h >> 8) % 6000);
    if (x < 0 || x >= 1000) return 0.0f;
    const float head = static_cast<float>(x) / 600.0f * 5.0f - 0.5f;
    const float place = (h >> 16) & 1 ? static_cast<float>(candle) : static_cast<float>(3 - candle);
    const float behind = head - place;
    if (behind < -0.3f) return 0.0f;
    return behind < 0.3f ? 1.0f : std::exp(-(behind - 0.3f) * 2.5f);
}

Rgb neonColor(uint32_t seed, uint32_t since, Rgb color) {
    const int32_t t = static_cast<int32_t>(since) - static_cast<int32_t>(seed % 500);  // every tube on its own
    if (t < 0) return {0, 0, 0};
    float v;
    if (t < 2500) {
        // Starter: more and more often on, in 70 ms steps.
        const uint32_t chance = 25 + static_cast<uint32_t>(t) * 65 / 2500;
        v = hash(seed ^ 0x4E0Eu, t / 70) % 100 < chance ? 0.7f + 0.3f * lattice(seed, t / 70) : 0.0f;
    } else {
        v = 0.92f + 0.08f * noise1d(seed ^ 0x4E0Eu, static_cast<float>(t) / 40.0f);  // hum
    }
    return scaled(color.r, color.g, color.b, v);
}

float looseContact(uint32_t seed, uint32_t millis) {
    // Longer outage: in a quarter of the 3 s slots, 700 ms of buzzing.
    const uint32_t h = hash(seed ^ 0xBAD0u, static_cast<int32_t>(millis / 3000));
    const int32_t x = static_cast<int32_t>(millis % 3000) - static_cast<int32_t>((h >> 8) % 2200);
    if (h % 100 < 25 && x >= 0 && x < 700)
        return hash(seed ^ 0xB022u, static_cast<int32_t>(millis / 40)) % 2 ? 0.4f : 0.0f;
    // Otherwise short drop-outs in about 12 % of the 90 ms slots.
    return hash(seed ^ 0xBAD1u, static_cast<int32_t>(millis / 90)) % 100 < 12 ? 0.0f : 1.0f;
}

Rgb pagerColor(uint32_t millis) {
    return inFlash(millis % 2400, 0, 3, 300, 150) ? Rgb{255, 170, 0} : Rgb{0, 0, 0};
}

Rgb redCrossColor(int candle, uint32_t millis) {
    const uint32_t t = millis % 4000;
    // Share of the "swapped" picture: 0 for 1.6 s, fade 0.4 s, 1 for 1.6 s, fade back.
    float swap;
    if (t < 1600) swap = 0.0f;
    else if (t < 2000) swap = static_cast<float>(t - 1600) / 400.0f;
    else if (t < 3600) swap = 1.0f;
    else swap = 1.0f - static_cast<float>(t - 3600) / 400.0f;
    const float red = candle % 2 == 0 ? 1.0f - swap : swap;
    return {static_cast<uint8_t>(255.0f * red + 230.0f * (1.0f - red)), static_cast<uint8_t>(230.0f * (1.0f - red)),
            static_cast<uint8_t>(230.0f * (1.0f - red))};
}

Rgb passByColor(int candle, uint32_t millis) {
    // 6 s cycle: 4 s passing from before candle 1 to beyond candle 4, then 2 s quiet.
    const uint32_t t = millis % 6000;
    if (t >= 4000) return {0, 0, 0};
    const float position = -1.5f + static_cast<float>(t) / 4000.0f * 6.0f;
    const float d = static_cast<float>(candle) - position;
    const float near = std::exp(-d * d / 2.0f);
    const float flash = inFlash(millis % 450, 0, 2, 140, 70) ? 1.0f : 0.08f;
    return scaled(20, 60, 255, near * flash);
}

Rgb pongColor(int candle, uint32_t millis) {
    // 2 s round trip; the ball is a little wider than a candle.
    const uint32_t t = millis % 2000;
    const float x = static_cast<float>(t) / 1000.0f;
    const float ball = x < 1.0f ? x * 3.0f : (2.0f - x) * 3.0f;
    const float d = std::fabs(static_cast<float>(candle) - ball);
    const float v = d < 0.6f ? 1.0f - d / 0.6f : 0.0f;
    const bool paddle = candle == 0 || candle == 3;
    const bool hit = (candle == 3 && t >= 1000 && t < 1100) || (candle == 0 && t < 100);
    if (hit) return {255, 255, 255};
    Rgb c = scaled(120, 220, 255, v);
    if (paddle && c.r < 20) c = {20, 20, 20};
    return c;
}

Pomodoro pomodoro(int candle, uint32_t since) {
    const uint32_t t = since % (kPomodoroFocusMillis + kPomodoroBreakMillis);
    if (t >= kPomodoroFocusMillis) return {true, false};
    // Candle 4 goes out after a quarter, candle 1 at the end of the focus time.
    const uint32_t quarter = kPomodoroFocusMillis / 4;
    return {false, t < static_cast<uint32_t>(4 - candle) * quarter};
}

Rgb smokeColor(uint32_t seed, uint32_t millis) {
    const float v = 0.04f + 0.06f * noise1d(seed ^ 0x13579BDFu, static_cast<float>(millis) / 1500.0f);
    const uint8_t grey = static_cast<uint8_t>(v * 255.0f);
    return {grey, grey, static_cast<uint8_t>(grey * 1.1f > 255 ? 255 : grey * 1.1f)};
}

float ignition(uint32_t since) {
    if (since < 150) return static_cast<float>(since) / 150.0f * 1.3f;   // match strikes
    if (since < 600) return 1.3f - 0.9f * (static_cast<float>(since - 150) / 450.0f);  // flare drops
    if (since < 1500) return 0.4f + 0.6f * (static_cast<float>(since - 600) / 900.0f);  // wick catches
    return 1.0f;
}

}  // namespace flicker
