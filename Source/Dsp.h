// Stromfinal 0.1 DEV — AGPL-3.0-only
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace stromfinal {
constexpr double pi = 3.14159265358979323846;
inline double db(double x) noexcept {
    return 20 * std::log10(std::max(1.0e-12, std::abs(x)));
}
inline double gain(double d) noexcept {
    return std::pow(10.0, d / 20);
}
inline double pole(double ms, double sr) noexcept {
    return std::exp(-1 / (ms * 0.001 * sr));
}
template <class T, std::size_t N> class Queue {
    std::array<T, N> data{};
    alignas(64) std::atomic<unsigned> write{0};
    alignas(64) std::atomic<unsigned> read{0};

  public:
    static_assert(std::atomic<unsigned>::is_always_lock_free);
    bool push(const T &t) noexcept {
        auto w = write.load(std::memory_order_relaxed);
        auto n = unsigned((w + 1) % N);
        if (n == read.load(std::memory_order_acquire))
            return false;
        data[w] = t;
        write.store(n, std::memory_order_release);
        return true;
    }
    bool pop(T &t) noexcept {
        auto r = read.load(std::memory_order_relaxed);
        if (r == write.load(std::memory_order_acquire))
            return false;
        t = data[r];
        read.store((r + 1) % N, std::memory_order_release);
        return true;
    }
};
struct Smooth {
    double value = 0, target = 0, step = 0;
    int left = 0, length = 1;
    void prepare(double sr, double ms, double v) noexcept {
        length = std::max(1, int(sr * ms / 1000));
        value = target = v;
        left = 0;
    }
    void set(double v) noexcept {
        if (v != target) {
            target = v;
            left = length;
            step = (v - value) / length;
        }
    }
    double next() noexcept {
        if (left > 0) {
            value += step;
            if (--left == 0)
                value = target;
        }
        return value;
    }
};
// Topology-preserving state-variable filter: stable for all allowed coefficients.
struct SVF {
    double g = 0, k = 1, a1 = 1, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0, m = 0, dbGain = 0;
    void prepare(double sr, double hz, double q = 0.70710678) noexcept {
        g = std::tan(pi * std::min(hz, sr * 0.42) / sr);
        ic1 = ic2 = 0;
        bell(0, q);
    }
    void bell(double d, double q) noexcept {
        dbGain = d;
        double a = std::pow(10., d / 40);
        k = 1 / (q * a);
        a1 = 1 / (1 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
        m = k * (a * a - 1);
    }
    std::array<double, 3> tick(double x) noexcept {
        double v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1;
        ic2 = 2 * v2 - ic2;
        return {v2, v1, x - k * v1 - v2};
    }
    double process(double x) noexcept {
        auto v = tick(x);
        return x + m * v[1];
    }
    double magnitude(double sr, double hz) const noexcept {
        // Equivalent analogue prototype under the bilinear transform.
        double u = std::tan(pi * hz / sr) / g, real = 1 - u * u, imag = k * u;
        return std::sqrt((real * real + std::pow((k + m) * u, 2)) / (real * real + imag * imag));
    }
};
constexpr std::array<double, 6> bandHz{80, 250, 750, 2200, 6000, 14000};
constexpr std::array<double, 4> eqHz{110, 380, 3200, 9500};
struct Calibration {
    std::array<double, 4> eq{};
    std::array<double, 6> bandReference{-12, -10, -10, -12, -15, -20};
    double threshold = -18, makeup = 0.45, match = 0, crest = 12, dynamicRange = 0, correlation = 1,
           sideRatio = 0;
    double validSeconds = 0;
    bool learned = false;
    bool valid() const noexcept {
        for (auto v : eq)
            if (!std::isfinite(v) || std::abs(v) > 1.5)
                return false;
        for (auto v : bandReference)
            if (!std::isfinite(v) || v < -120 || v > 12)
                return false;
        return std::isfinite(threshold) && threshold >= -30 && threshold <= -10 && std::isfinite(makeup) &&
               makeup >= 0 && makeup <= 1.2 && std::isfinite(match) && std::abs(match) <= 3 &&
               std::isfinite(crest) && crest >= 0 && crest <= 80 && std::isfinite(dynamicRange) &&
               dynamicRange >= 0 && dynamicRange <= 120 && std::isfinite(correlation) &&
               std::abs(correlation) <= 1 && std::isfinite(sideRatio) && sideRatio >= 0 && sideRatio <= 1 &&
               std::isfinite(validSeconds) && validSeconds >= 0 && validSeconds <= 60.1;
    }
};
struct Feature {
    std::array<double, 6> bands{};
    double energy = 0, peak = 0, cross = 0, left = 0, right = 0, side = 0, inputEnergy = 0, outputEnergy = 0;
    unsigned clipped = 0, invalid = 0, session = 0;
    double seconds = 0;
};
struct Meter {
    std::array<float, 6> spectrum{};
    std::array<float, 4> eq{};
    std::array<float, 2> peak{};
    float gr = 0;
    bool clipped = false;
};
struct Target {
    Calibration calibration{};
    unsigned revision = 0, session = 0;
    bool learning = false;
};

// Independent VCA-style design. No vendor circuit or proprietary algorithm is copied.
class BritishGlue {
    std::array<SVF, 2> hp{};
    double sr = 48000, attack = 0, fast = 0, slow = 0, rmsPole = 0;
    double envelope = 0, slowReduction = 0, reduction = 0, appliedReduction = 0;

  public:
    void prepare(double rate) noexcept {
        sr = rate;
        attack = pole(25, sr);
        fast = pole(100, sr);
        slow = pole(850, sr);
        rmsPole = pole(3, sr);
        envelope = slowReduction = reduction = appliedReduction = 0;
        for (auto &f : hp)
            f.prepare(sr, 80);
    }
    static double curve(double level, double threshold, double ratio = 2, double knee = 6) noexcept {
        const double x = level - threshold, s = 1 - 1 / ratio;
        if (x <= -knee / 2)
            return 0;
        if (x >= knee / 2)
            return s * x;
        return s * (x + knee / 2) * (x + knee / 2) / (2 * knee);
    }
    double tick(double l, double r, double threshold, double amount) noexcept {
        double a = hp[0].tick(l)[2], b = hp[1].tick(r)[2];
        // Max of channel powers prevents anti-phase cancellation and image motion.
        double power = std::max(a * a, b * b);
        envelope = rmsPole * envelope + (1 - rmsPole) * power;
        double wanted = curve(10 * std::log10(std::max(envelope, 1e-24)), threshold);
        slowReduction = slow * slowReduction + (1 - slow) * wanted;
        double weight = std::clamp(slowReduction / 3., 0., 1.);
        double release = fast + (slow - fast) * weight;
        double c = wanted > reduction ? attack : release;
        reduction = c * reduction + (1 - c) * wanted;
        appliedReduction = reduction * amount;
        return gain(-appliedReduction);
    }
    double gr() const noexcept { return appliedReduction; }
};

class Engine {
    double sr = 48000, clarityPole = 0;
    unsigned frameSamples = 4800, frameCount = 0, controlCount = 0, revision = ~0u, session = 0;
    bool learning = false;
    double elapsed = 0;
    std::array<std::array<SVF, 6>, 2> analysis{};
    std::array<std::array<SVF, 4>, 2> eq{};
    std::array<std::array<SVF, 4>, 2> colour{};
    std::array<Smooth, 4> eqGain{};
    std::array<double, 6> recentBands{};
    Smooth enhance, warmth, output, bypass, threshold, makeup;
    Calibration current{};
    Feature feature{};
    double clarityLow = 0, clarityHigh = 0;
    BritishGlue glue;
    std::array<double, 2> peak{};

  public:
    Queue<Feature, 1024> features;
    Queue<Meter, 64> meters;
    Queue<Target, 16> targets;
    std::atomic<unsigned> droppedFeatures{0};
    void prepare(double rate, double e = 0.5, double w = 0.2, double o = 0, bool by = false) noexcept {
        sr = std::clamp(rate, 8000., 384000.);
        clarityPole = pole(450, sr);
        frameSamples = unsigned(sr * 0.1);
        frameCount = controlCount = 0;
        feature = {};
        peak = {};
        elapsed = 0;
        recentBands = current.bandReference;
        clarityLow = clarityHigh = 0;
        for (auto &channel : analysis)
            for (std::size_t i = 0; i < 6; ++i)
                channel[i].prepare(sr, bandHz[i], 0.8);
        for (auto &channel : eq)
            for (std::size_t i = 0; i < 4; ++i)
                channel[i].prepare(sr, eqHz[i], i == 0 || i == 3 ? 0.55 : 0.7);
        for (auto &c : colour) {
            c[0].prepare(sr, 650);
            c[1].prepare(sr, 650);
            c[2].prepare(sr, 2500);
            c[3].prepare(sr, 2500);
        }
        enhance.prepare(sr, 40, e);
        warmth.prepare(sr, 40, w);
        output.prepare(sr, 40, o);
        bypass.prepare(sr, 10, by ? 1 : 0);
        threshold.prepare(sr, 800, current.threshold);
        makeup.prepare(sr, 800, current.makeup);
        for (std::size_t i = 0; i < 4; ++i)
            eqGain[i].prepare(sr, 800, current.eq[i]);
        glue.prepare(sr);
    }
    void setParameters(double e, double w, double o, bool by) noexcept {
        enhance.set(std::clamp(e, 0., 1.));
        warmth.set(std::clamp(w, 0., 1.));
        output.set(std::clamp(o, -24., 24.));
        bypass.set(by ? 1 : 0);
    }
    double reduction() const noexcept { return glue.gr(); }
    template <class T> void process(T *const *channels, int count, int samples) noexcept {
        Target t;
        while (targets.pop(t)) {
            if (t.calibration.valid() && t.revision != revision) {
                current = t.calibration;
                revision = t.revision;
                for (std::size_t j = 0; j < 4; ++j)
                    eqGain[j].set(current.eq[j]);
                threshold.set(current.threshold);
                makeup.set(current.makeup);
            }
            if (t.session != session || t.learning != learning) {
                session = t.session;
                learning = t.learning;
                elapsed = 0;
                feature = {};
                frameCount = 0;
            }
        }
        if (count < 1 || count > 2)
            return;
        for (int i = 0; i < samples; ++i) {
            double l = double(channels[0][i]), r = count == 2 ? double(channels[1][i]) : l;
            const bool bad = !std::isfinite(l) || !std::isfinite(r);
            if (bad) {
                l = r = 0;
            }
            // Protect recursive state from pathological host values; ordinary over-0-dBFS audio is allowed.
            l = std::clamp(l, -1e6, 1e6);
            r = std::clamp(r, -1e6, 1e6);
            double energy = 0.5 * (l * l + r * r);
            feature.energy += energy;
            feature.peak = std::max(feature.peak, std::max(std::abs(l), std::abs(r)));
            feature.left += l * l;
            feature.right += r * r;
            feature.cross += l * r;
            feature.side += (l - r) * (l - r) * 0.25;
            feature.clipped += unsigned(std::max(std::abs(l), std::abs(r)) >= 1);
            feature.invalid += unsigned(bad);
            for (std::size_t b = 0; b < 6; ++b) {
                auto al = analysis[0][b].tick(l)[1], ar = analysis[1][b].tick(r)[1];
                feature.bands[b] += 0.5 * (al * al + ar * ar);
            }
            const double e = enhance.next(), w = warmth.next(), o = output.next(), by = bypass.next(),
                         th = threshold.next(), mk = makeup.next();
            const double amount = e * (0.6 + 0.4 * e);
            std::array<double, 4> correction{};
            for (std::size_t j = 0; j < 4; ++j) {
                correction[j] = eqGain[j].next() * amount;
            }
            // Slow, bounded, cut-only clarity; no narrow resonances or moving centre frequencies.
            const double lowTarget =
                std::clamp((recentBands[1] - current.bandReference[1] - 5) * 0.16, 0., 0.9);
            const double hiTarget =
                std::clamp((recentBands[3] - current.bandReference[3] - 6) * 0.13, 0., 0.8);
            clarityLow = clarityPole * clarityLow + (1 - clarityPole) * lowTarget;
            clarityHigh = clarityPole * clarityHigh + (1 - clarityPole) * hiTarget;
            correction[1] -= clarityLow * amount;
            correction[2] -= clarityHigh * amount;
            if (controlCount++ % 32 == 0)
                for (auto &channel : eq)
                    for (std::size_t j = 0; j < 4; ++j)
                        channel[j].bell(correction[j], j == 0 || j == 3 ? 0.55 : 0.7);
            double yl = l, yr = r;
            for (std::size_t j = 0; j < 4; ++j) {
                yl = eq[0][j].process(yl);
                yr = eq[1][j].process(yr);
            }
            double comp = glue.tick(yl, yr, th, amount) * gain(mk * amount);
            yl *= comp;
            yr *= comp;
            // Band-limited residual saturation. Linear dry path always remains direct.
            auto warm = [&](double x, int c) {
                double low = colour[std::size_t(c)][0].tick(x)[0];
                low = colour[std::size_t(c)][1].tick(low)[0];
                double residual = std::tanh(0.6 * low) / 0.6 - low;
                residual = colour[std::size_t(c)][2].tick(residual)[0];
                residual = colour[std::size_t(c)][3].tick(residual)[0];
                return x + 0.18 * w * residual;
            };
            yl = warm(yl, 0);
            yr = warm(yr, 1);
            // HF exciter deliberately disabled in 0.1: no justified alias-safe enhancement yet.
            double out = gain(o);
            yl *= out;
            yr *= out;
            yl = yl * (1 - by) + l * by;
            yr = yr * (1 - by) + r * by;
            if ((e == 0 && w == 0 && o == 0) || by == 1) {
                yl = l;
                yr = r;
            }
            channels[0][i] = T(yl);
            if (count == 2)
                channels[1][i] = T(yr);
            peak[0] = std::max(peak[0], std::abs(yl));
            peak[1] = std::max(peak[1], std::abs(yr));
            feature.inputEnergy += energy;
            feature.outputEnergy += 0.5 * (yl * yl + yr * yr);
            if (++frameCount == frameSamples) {
                double norm = 1 / double(frameSamples);
                feature.energy *= norm;
                feature.left *= norm;
                feature.right *= norm;
                feature.cross *= norm;
                feature.side *= norm;
                feature.inputEnergy *= norm;
                feature.outputEnergy *= norm;
                Meter m;
                for (std::size_t b = 0; b < 6; ++b) {
                    feature.bands[b] *= norm;
                    double relative =
                        10 * std::log10(std::max(feature.bands[b], 1e-24) / std::max(feature.energy, 1e-24));
                    recentBands[b] = feature.energy > 1e-10 ? relative : current.bandReference[b];
                    m.spectrum[b] = float(10 * std::log10(std::max(feature.bands[b], 1e-24)));
                }
                for (std::size_t j = 0; j < 4; ++j)
                    m.eq[j] = by == 1 ? 0.f : float(eq[0][j].dbGain);
                m.peak = {float(peak[0]), float(peak[1])};
                m.gr = float(glue.gr() * (1 - by));
                m.clipped = std::max(peak[0], peak[1]) >= 1;
                meters.push(m);
                if (learning) {
                    elapsed += 0.1;
                    feature.seconds = elapsed;
                    feature.session = session;
                    if (!features.push(feature))
                        droppedFeatures.fetch_add(1, std::memory_order_relaxed);
                }
                feature = {};
                peak = {};
                frameCount = 0;
            }
        }
    }
};
} // namespace stromfinal
