// Stromfinal 1.1 — AGPL-3.0-only
// The audible finishing stages: polish (ENHANCE), density (DYNAMICS) and loudness (LOUDNESS).
// Everything is causal and sample by sample: no lookahead, no added latency, exactly neutral at 0.
#pragma once
#include "DspBasics.h"
namespace stromfinal {
// Amounts at 100 %, fixed by the analysis. The defaults are used until something is learned.
struct Polish {
    static constexpr std::size_t filters = 4;
    static constexpr std::array<double, filters> hz{90, 330, 2600, 8000}, q{.70710678, .8, .70710678, .70710678};
    std::array<double, filters> eq{1.9, -1.8, 3.6, 4.4}; // weight, mud, presence, air in dB
    double warmth = .40, shine = .75;                    // generated harmonics
    double side = 1.8;                                   // dB above 450 Hz
    double density = 1;                                  // share of the band dynamics in DYNAMICS
    double loudness = 4;                                 // dB of drive at LOUDNESS 100 %
    std::array<double, 5> trim{0, -.45, -.95, -1.5, -2.1};
    static Polish off() noexcept {
        Polish p;
        p.eq = {};
        p.warmth = p.shine = p.side = p.density = 0;
        p.trim = {};
        return p;
    }
    bool valid() const noexcept {
        for (double v : eq)
            if (!std::isfinite(v) || std::abs(v) > 12)
                return false;
        for (double v : trim)
            if (!std::isfinite(v) || std::abs(v) > 8)
                return false;
        for (double v : {warmth, shine, density})
            if (!(v >= 0 && v <= 1.5))
                return false;
        return side >= 0 && side <= 4 && loudness >= 0 && loudness <= 12;
    }
};
// New overtones from one band. The curve follows the band's own level, so quiet passages get the same
// colour as loud ones. Second and third order of a band-limited signal: no audible aliasing.
class Harmonics {
    std::array<std::array<SVF, 6>, 2> filter{};
    std::array<double, 2> envelope{};
    double attack = 0, release = 0;

  public:
    void prepare(double sr, double low, double high, double out) noexcept {
        for (auto &c : filter)
            for (std::size_t i = 0; i < 6; ++i)
                c[i].prepare(sr, i < 2 ? low : i < 4 ? std::min(high, sr * .147) : out);
        envelope = {};
        attack = pole(2, sr);
        release = pole(60, sr);
    }
    double tick(std::size_t ch, double x, double even, double odd) noexcept {
        auto &f = filter[ch];
        const double band = f[3].tick(f[2].tick(f[1].tick(f[0].tick(x)[2])[2])[0])[0], a = std::abs(band);
        auto &e = envelope[ch];
        const double c = a > e ? attack : release;
        e = c * e + (1 - c) * a;
        const double ref = 1.6 * e + 1e-9, u = std::clamp(band / ref, -1.5, 1.5);
        return f[5].tick(f[4].tick((even * u * u + odd * u * u * u) * ref)[2])[2];
    }
};
// Three bands pulled gently towards their own recent level: details come up, peaks step back, and the
// course of the piece stays. Applied with shelves, therefore phase-neutral when idle.
class Density {
    std::array<std::array<SVF, 2>, 2> low{}, high{}, mid{};
    std::array<double, 3> power{}, recent{}, up{}, down{};
    double follow = 0, recover = 0, glide = 0, total = 0, mean = 0;
    std::array<bool, 3> started{};

  public:
    std::array<double, 3> gainDb{};
    void prepare(double sr) noexcept {
        for (std::size_t c = 0; c < 2; ++c)
            for (std::size_t i = 0; i < 2; ++i) {
                low[c][i].prepare(sr, 180);
                high[c][i].prepare(sr, 2500);
                mid[c][i].prepare(sr, i == 0 ? 180 : 2500);
            }
        constexpr std::array<double, 3> a{30, 15, 6}, r{350, 220, 140};
        for (std::size_t b = 0; b < 3; ++b) {
            up[b] = pole(a[b], sr);
            down[b] = pole(r[b], sr);
        }
        follow = pole(2500, sr);
        recover = pole(12000, sr);
        glide = pole(4, sr);
        power = recent = gainDb = {};
        started = {};
    }
    // Overall effect at 100 % in dB and the power it applies to; bass counts less, as in hearing.
    double full() const noexcept { return mean; }
    double weight() const noexcept { return total; }
    void tick(double l, double r, double amount) noexcept {
        const std::array<double, 2> x{l, r};
        std::array<double, 3> e{};
        for (std::size_t c = 0; c < 2; ++c) {
            const double a = low[c][1].tick(low[c][0].tick(x[c])[0])[0], h = high[c][1].tick(high[c][0].tick(x[c])[2])[2],
                         m = mid[c][1].tick(mid[c][0].tick(x[c])[2])[0];
            e[0] += .5 * a * a;
            e[1] += .5 * m * m;
            e[2] += .5 * h * h;
        }
        total = mean = 0;
        for (std::size_t b = 0; b < 3; ++b) {
            const double c = e[b] > power[b] ? up[b] : down[b];
            power[b] = c * power[b] + (1 - c) * e[b];
            const double level = 10 * std::log10(power[b] + 1e-14);
            double wanted = 0;
            if (level > -80) {
                if (!started[b]) {
                    // Settle on the first real level instead of pumping up the start.
                    recent[b] = level;
                    started[b] = true;
                }
                if (level > recent[b] + 12)
                    recent[b] = level - 12; // an entry after silence is music, not a peak
                const double k = level > recent[b] - 25 ? follow : recover;
                recent[b] = k * recent[b] + (1 - k) * level;
                const double d = level - recent[b];
                wanted = std::clamp(d > 0 ? -.6 * d : -.5 * d, -8., 5.);
                if (d < -22)
                    wanted *= std::max(0., 1 - (-22 - d) / 15); // never lift tails and room noise
            }
            const double w = power[b] * (b == 0 ? .35 : 1);
            total += w;
            mean += w * wanted;
            gainDb[b] = glide * gainDb[b] + (1 - glide) * amount * wanted;
        }
        mean = total > 1e-20 ? mean / total : 0;
    }
};
// Drive into a two-stage peak stage: a short leveller and an instantaneous soft ceiling.
class Loudness {
    double levelAttack = 0, levelRelease = 0, release = 0, level = 1, fast = 1;

  public:
    static constexpr double ceilingDb = -1;
    void prepare(double sr) noexcept {
        levelAttack = pole(4, sr);
        levelRelease = pole(350, sr);
        release = pole(20, sr);
        level = fast = 1;
    }
    double tick(double magnitude) noexcept {
        static const double ceiling = gain(ceilingDb), aim = .8 * ceiling, knee = .72 * ceiling;
        double peak = magnitude * level;
        const double want = peak > aim ? level * aim / peak : 1;
        const double c = want < level ? levelAttack : levelRelease;
        level = c * level + (1 - c) * want;
        peak = magnitude * level;
        const double limit =
            peak <= knee ? 1 : (knee + (ceiling - knee) * std::tanh((peak - knee) / (ceiling - knee))) / peak;
        fast = std::min(limit, release * fast + (1 - release));
        return level * fast;
    }
};
} // namespace stromfinal
