// Stromfinal 1.1 — AGPL-3.0-only
// Target tonal balance per style. Levels are dB per constant-Q analysis band, relative to the mid range.
// ORCHESTRAL follows measured orchestral recordings, opened slightly towards modern scoring; POP, ROCK and
// ACOUSTIC follow published long-term average spectra of commercial recordings (about 5 dB/octave per Hz,
// i.e. about 2..3 dB/octave in constant-Q bands, more bass and treble with more percussion); SPEECH follows
// measured narration. These are working targets with a tolerance range, not a definition of good sound.
#pragma once
#include "Dsp.h"
#include <vector>
namespace stromfinal {
enum class Style { automatic, orchestral, acoustic, pop, rock, speech };
constexpr int styleCount = 6;
inline const char *styleName(int s) noexcept {
    constexpr std::array<const char *, styleCount> names{"AUTO", "ORCHESTRAL", "ACOUSTIC",
                                                         "POP",  "ROCK",       "SPEECH"};
    return names[std::size_t(std::clamp(s, 0, styleCount - 1))];
}
namespace styledata {
constexpr std::size_t points = 11;
constexpr std::array<double, points> hz{35, 60, 100, 200, 400, 800, 1600, 3200, 6400, 12800, 18000};
constexpr std::array<std::array<double, points>, styleCount - 1> curve{{
    {-11, -6, -1.5, 0.5, 2.5, 1, -1.5, -5, -11, -18.5, -25},  // orchestral
    {-12, -4, 1, 3, 3, 1, -2, -6, -10.5, -16, -22},           // acoustic
    {1, 6, 7, 5, 3, 0, -3, -5.5, -8.5, -12, -17},             // pop
    {-1, 5, 6.5, 5, 3, 0.5, -2, -4.5, -8.5, -13, -19},        // rock
    {-14, -7, 1, 5, 6, 1, -4.5, -7.5, -7.5, -12, -18},        // speech
}};
// Half width of the range that is left alone.
constexpr std::array<double, points> tolerance{4, 3, 2.2, 1.6, 1.3, 1.3, 1.3, 1.5, 2, 3, 4};
inline double at(const std::array<double, points> &c, double f) noexcept {
    if (f <= hz.front())
        return c.front();
    for (std::size_t i = 1; i < points; ++i)
        if (f <= hz[i])
            return c[i - 1] + (c[i] - c[i - 1]) * std::log(f / hz[i - 1]) / std::log(hz[i] / hz[i - 1]);
    return c.back();
}
} // namespace styledata
using Bands = std::array<double, spectrumBands>;
// style must be a concrete style (orchestral..speech).
inline Bands targetFor(Style style) noexcept {
    Bands t{};
    const auto &c = styledata::curve[std::size_t(std::clamp(int(style), 1, styleCount - 1) - 1)];
    for (std::size_t b = 0; b < spectrumBands; ++b)
        t[b] = styledata::at(c, bandHz[b]);
    return t;
}
inline Bands toleranceBands() noexcept {
    Bands t{};
    for (std::size_t b = 0; b < spectrumBands; ++b)
        t[b] = styledata::at(styledata::tolerance, bandHz[b]);
    return t;
}
// Level offset that places a target on a measured spectrum: robust centre of the 100 Hz..6 kHz differences,
// so a wrong bass or treble region cannot drag the reference along.
inline double alignment(const Bands &measured, const Bands &target) noexcept {
    std::array<double, spectrumBands> d{};
    std::size_t n = 0;
    for (std::size_t b = 0; b < spectrumBands; ++b)
        if (bandHz[b] >= 100 && bandHz[b] <= 6000)
            d[n++] = measured[b] - target[b];
    std::sort(d.begin(), d.begin() + std::ptrdiff_t(n));
    double sum = 0;
    const std::size_t cut = n / 4;
    for (std::size_t i = cut; i < n - cut; ++i)
        sum += d[i];
    return sum / double(n - 2 * cut);
}
struct TonalPlan {
    std::array<double, eqBands> eq{};        // correction in dB at ENHANCE 100 %
    std::array<double, eqBands> deviation{}; // what was found around each EQ band, dB relative to the target
    std::array<double, 5> trim{};            // static loudness compensation at ENHANCE 0/25/50/75/100 %
};
// Loudness weighting (ITU-R BS.1770 shape, simplified) for the static EQ level compensation.
inline double loudnessWeight(double f) noexcept {
    const double u = f / 38.1, hp = 20 * std::log10(u * u / (1 + u * u)), s = std::pow(f / 1650, 2.4);
    return hp + 4 * s / (1 + s);
}
inline double composedDb(const std::array<double, eqBands> &eq, double scale, double f) noexcept {
    double m = 1;
    for (std::size_t g = 0; g < eqBands; ++g) {
        ToneFilter filter;
        filter.prepare(48000, eqHz[g]);
        filter.set(eq[g] * scale, eqQ[g], shapeFor(g));
        m *= filter.magnitude(48000, f);
    }
    return db(m);
}
inline TonalPlan planFor(const Bands &measured, Style style) {
    TonalPlan plan;
    const auto target = targetFor(style), tolerance = toleranceBands();
    const double offset = alignment(measured, target);
    // A solo or narrow-band source is not a mix: never fill it up to a full spectrum.
    const double top = *std::max_element(measured.begin(), measured.end());
    const auto occupied = std::count_if(measured.begin(), measured.end(), [&](double v) { return v > top - 24; });
    double power = 0;
    for (double v : measured)
        power += std::pow(10., (v - top) / 10);
    if (occupied < 17 || power < 3.4)
        return plan;
    Bands wanted{}, weight{};
    for (std::size_t b = 0; b < spectrumBands; ++b) {
        const double dev = measured[b] - target[b] - offset;
        const double excess = std::max(0., std::abs(dev) - tolerance[b]);
        double w = -std::copysign(excess, dev);
        // A register that is practically absent is an instrumentation fact: never invent it. Missing bass
        // is far more often a matter of instruments than missing treble.
        if (w > 0)
            w *= std::clamp((bandHz[b] < 160 ? 10 - std::abs(dev) : 20 - std::abs(dev)) / 5, 0., 1.);
        wanted[b] = w;
        weight[b] = bandHz[b] < 45 || bandHz[b] > 14500 ? .3 : 1;
    }
    for (std::size_t g = 0; g < eqBands; ++g) {
        double sum = 0, n = 0;
        for (std::size_t b = 0; b < spectrumBands; ++b) {
            const double x = std::log2(bandHz[b] / eqHz[g]);
            const bool in = g == 0 ? bandHz[b] >= 45 && x < .3
                                   : g == eqBands - 1 ? x > -.3 && bandHz[b] < 15000 : std::abs(x) <= .5;
            if (in) {
                sum += measured[b] - target[b] - offset;
                ++n;
            }
        }
        plan.deviation[g] = n > 0 ? sum / n : 0;
    }
    // Regularised least squares on the unit responses of the six real filters, refined on their true curves.
    std::array<std::array<double, spectrumBands>, eqBands> unit{};
    for (std::size_t g = 0; g < eqBands; ++g) {
        std::array<double, eqBands> one{};
        one[g] = 3;
        for (std::size_t b = 0; b < spectrumBands; ++b)
            unit[g][b] = composedDb(one, 1, bandHz[b]) / 3;
    }
    constexpr double boost = 6, cut = 7;
    for (int iteration = 0; iteration < 60; ++iteration)
        for (std::size_t g = 0; g < eqBands; ++g) {
            double num = 0, den = .15;
            for (std::size_t b = 0; b < spectrumBands; ++b) {
                double rest = wanted[b];
                for (std::size_t k = 0; k < eqBands; ++k)
                    if (k != g)
                        rest -= plan.eq[k] * unit[k][b];
                num += weight[b] * unit[g][b] * rest;
                den += weight[b] * unit[g][b] * unit[g][b];
            }
            plan.eq[g] = std::clamp(num / den, -cut, boost);
        }
    for (auto &v : plan.eq)
        if (std::abs(v) < .15)
            v = 0;
    // Bound the composed curve, not only the individual filters.
    double maximum = 0;
    for (int i = 0; i < 96; ++i)
        maximum = std::max(maximum, std::abs(composedDb(plan.eq, 1, 30 * std::pow(600., double(i) / 95))));
    if (maximum > 8)
        for (auto &v : plan.eq)
            v *= 8 / maximum;
    for (int step = 1; step <= 4; ++step) {
        double before = 0, after = 0;
        const double amount = enhanceAmount(double(step) / 4);
        for (std::size_t b = 0; b < spectrumBands; ++b) {
            const double p = std::pow(10., (measured[b] + loudnessWeight(bandHz[b])) / 10);
            before += p;
            after += p * std::pow(10., composedDb(plan.eq, amount, bandHz[b]) / 10);
        }
        plan.trim[std::size_t(step)] = std::clamp(10 * std::log10(before / after), -4., 4.);
    }
    return plan;
}
// What ENHANCE adds beyond the correction, and how far LOUDNESS may drive. Bright, bassy or already wide
// recordings get less of the same, dull or narrow ones more.
inline Polish polishFor(const Calibration &c, Style style) {
    if (c.legacy)
        return Polish::off();
    constexpr std::array<double, 6> amount{1, 1, .85, .9, .8, .5};
    const double a = amount[std::size_t(style)];
    const auto &found = c.deviation;
    Polish p;
    p.eq[0] = 2.2 * a * std::clamp(.85 - .1 * found[0], .2, 1.1);
    p.eq[1] = -1.8 * a;
    p.eq[2] = 3.6 * a * std::clamp(1.03 - .07 * .5 * (found[3] + found[4]), .3, 1.15) -
              .3 * std::max(0., .5 * (c.eq[3] + c.eq[4]));
    p.eq[3] = 5.5 * a * std::clamp(.8 - .09 * found[5], .25, 1.15) - .4 * std::max(0., c.eq[5]);
    p.eq[2] = std::max(0., p.eq[2]);
    p.eq[3] = std::max(0., p.eq[3]);
    p.warmth = .4 * a;
    p.shine = .75 * a * std::clamp(1 - .05 * std::max(0., found[4]), .4, 1.);
    p.side = style == Style::speech ? 0 : std::clamp(1.8 + 9 * (.33 - c.sideRatio), 0., 2.6);
    // Aim for a dense, still breathing level: much for quiet recordings, little for finished masters.
    p.loudness = c.learned ? std::clamp(-12.5 - c.inputP90, 3., 9.) : 4;
    const Bands level = c.learned ? c.bandReference : targetFor(style == Style::automatic ? Style::orchestral : style);
    std::array<ToneFilter, Polish::filters> filters;
    for (int step = 1; step <= 4; ++step) {
        const double e = double(step) / 4;
        for (std::size_t j = 0; j < Polish::filters; ++j) {
            filters[j].prepare(48000, Polish::hz[j]);
            filters[j].set(p.eq[j] * e, Polish::q[j],
                           j == 0 ? Shape::lowShelf : j == 1 ? Shape::bell : Shape::highShelf);
        }
        double before = 0, after = 0;
        for (std::size_t b = 0; b < spectrumBands; ++b) {
            const double power = std::pow(10., (level[b] + loudnessWeight(bandHz[b])) / 10);
            double m = 1;
            for (auto &f : filters)
                m *= f.magnitude(48000, bandHz[b]);
            before += power;
            after += power * m * m;
        }
        const double wide = 1 + c.sideRatio * (gain(2 * p.side * e) - 1); // power of the widened sides
        p.trim[std::size_t(step)] = std::clamp(-10 * std::log10(after / before * wide), -8., 0.);
    }
    return p;
}
// Percussion, bass and treble evidence decide between the styles; speech is recognised by its syllabic,
// broadband level movement. Deliberately simple and always overridable by choosing a style.
struct StyleEvidence {
    double percussion = 0, fluxHigh = 0, fluxLow = 0, bass = 0, treble = 0;
};
inline StyleEvidence evidenceFor(const std::vector<Feature> &frames, const Bands &measured) {
    StyleEvidence e;
    std::vector<double> crest;
    double high = 0, low = 0;
    int n = 0;
    for (std::size_t i = 0; i < frames.size(); ++i) {
        const auto &f = frames[i];
        crest.push_back(10 * std::log10(std::max(f.detectorPeak, 1e-24) / std::max(f.detectorPower, 1e-24)));
        if (i == 0)
            continue;
        for (std::size_t b = 0; b < spectrumBands; ++b) {
            const double rise =
                std::max(0., 10 * std::log10((f.bands[b] + 1e-14) / (frames[i - 1].bands[b] + 1e-14)));
            (bandHz[b] > 1500 ? high : low) += rise;
        }
        ++n;
    }
    std::size_t highs = 0;
    for (double f : bandHz)
        highs += f > 1500;
    if (n > 0) {
        e.fluxHigh = high / (n * double(highs));
        e.fluxLow = low / (n * double(spectrumBands - highs));
    }
    if (!crest.empty()) {
        std::nth_element(crest.begin(), crest.begin() + std::ptrdiff_t(crest.size() / 2), crest.end());
        e.percussion = crest[crest.size() / 2];
    }
    double mid = 0, bass = 0, treble = 0, nm = 0, nb = 0, nt = 0;
    for (std::size_t b = 0; b < spectrumBands; ++b) {
        if (bandHz[b] > 200 && bandHz[b] < 2500)
            mid += measured[b], ++nm;
        if (bandHz[b] > 45 && bandHz[b] < 95)
            bass += measured[b], ++nb;
        if (bandHz[b] > 8000 && bandHz[b] < 13000)
            treble += measured[b], ++nt;
    }
    e.bass = bass / nb - mid / nm;
    e.treble = treble / nt - mid / nm;
    return e;
}
inline Style detectStyle(const StyleEvidence &e) noexcept {
    if (e.fluxLow > 3 && e.fluxLow > .8 * e.fluxHigh && e.percussion > 3.6)
        return Style::speech;
    const double score = .5 * (e.percussion - 3.2) / 1.5 + .5 * (e.fluxHigh - 1.6) / 2 +
                         .5 * std::clamp((e.bass + 2) / 12, 0., 1.5) +
                         .5 * std::clamp((e.treble + 17) / 14, 0., 1.);
    return score < .3 ? Style::orchestral : score < .75 ? Style::acoustic : Style::pop;
}
} // namespace stromfinal
