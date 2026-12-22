// Stromfinal v0.4 DEV — AGPL-3.0-only
#pragma once
#include "DspBasics10.h"
namespace stromfinal10 {
constexpr std::size_t spectrumBands = 32, eqBands = 6;
constexpr std::array<double, eqBands> eqHz{110, 330, 1050, 2900, 6200, 10000};
constexpr std::array<double, eqBands> eqQ{0.70710678, 0.7, 0.6, 0.75, 0.7, 0.70710678};
inline std::array<double, spectrumBands> frequencies() {
    std::array<double, spectrumBands> f{};
    for (std::size_t i = 0; i < f.size(); ++i)
        f[i] = 35 * std::pow(18000.0 / 35, double(i) / (f.size() - 1));
    return f;
}
inline const auto bandHz = frequencies();
inline std::size_t groupFor(double hz) noexcept {
    return hz < 160 ? 0 : hz < 500 ? 1 : hz < 1600 ? 2 : hz < 4500 ? 3 : hz < 9000 ? 4 : 5;
}
inline double enhanceAmount(double e) noexcept {
    return e * (0.8 + 0.2 * e);
}
inline double glueAmount(double e) noexcept {
    return e * (0.8 + 0.2 * e);
}
enum class Shape { bell, lowShelf, highShelf };
struct ToneFilter {
    SVF state;
    double baseG = 0, m0 = 1, m1 = 0, m2 = 0;
    void prepare(double sr, double hz) noexcept {
        state.prepare(sr, hz);
        baseG = state.g;
    }
    void set(double d, double q, Shape shape) noexcept {
        double a = std::pow(10., d / 40);
        state.dbGain = d;
        state.g = baseG;
        if (shape == Shape::bell) {
            state.k = 1 / (q * a);
            m0 = 1;
            m1 = state.k * (a * a - 1);
            m2 = 0;
        } else if (shape == Shape::lowShelf) {
            state.g = baseG / std::sqrt(a);
            state.k = 1 / q;
            m0 = 1;
            m1 = state.k * (a - 1);
            m2 = a * a - 1;
        } else {
            state.g = baseG * std::sqrt(a);
            state.k = 1 / q;
            m0 = a * a;
            m1 = state.k * (1 - a) * a;
            m2 = 1 - a * a;
        }
        state.a1 = 1 / (1 + state.g * (state.g + state.k));
        state.a2 = state.g * state.a1;
        state.a3 = state.g * state.a2;
    }
    double tick(double x) noexcept {
        auto v = state.tick(x);
        return m0 * x + m1 * v[1] + m2 * v[0];
    }
    double magnitude(double sr, double hz) const noexcept {
        double u = std::tan(pi * std::min(hz, sr * 0.49) / sr) / state.g, r = 1 - u * u, i = state.k * u;
        double nr = m0 * r + m2, ni = (m0 * state.k + m1) * u;
        return std::sqrt((nr * nr + ni * ni) / (r * r + i * i));
    }
};
inline Shape shapeFor(std::size_t i) noexcept {
    return i == 0 ? Shape::lowShelf : i == eqBands - 1 ? Shape::highShelf : Shape::bell;
}
struct Calibration {
    static constexpr int architecture = 4;
    std::array<double, eqBands> eq{};
    std::array<double, 6> groupReference{-10, -6, -6, -10, -17, -24};
    std::array<double, spectrumBands> bandReference{};
    std::array<double, 5> makeupCurve{};
    double threshold = -26, makeup = 0, inputP10 = -38, inputP50 = -26, inputP70 = -24, inputP90 = -19;
    double detectorP10 = -40, detectorP50 = -28, detectorP70 = -24, detectorP90 = -20;
    double crest = 12, dynamicRange = 0, correlation = 1, sideRatio = 0, validSeconds = 0;
    bool learned = false, needsRelearn = false, automatic = false;
    bool valid() const noexcept {
        for (double x : eq)
            if (!std::isfinite(x) || std::abs(x) > 3.000001)
                return false;
        for (double x : makeupCurve)
            if (!std::isfinite(x) || x < 0 || x > 8)
                return false;
        if (makeupCurve[0] != 0 || (learned && needsRelearn))
            return false;
        for (std::size_t j = 1; j < makeupCurve.size(); ++j)
            if (makeupCurve[j] < makeupCurve[j - 1])
                return false;
        for (double x : groupReference)
            if (!std::isfinite(x) || x < -120 || x > 12)
                return false;
        for (double x : bandReference)
            if (!std::isfinite(x) || x < -160 || x > 12)
                return false;
        for (double x :
             {inputP10, inputP50, inputP70, inputP90, detectorP10, detectorP50, detectorP70, detectorP90})
            if (!std::isfinite(x) || x < -120 || x > 12)
                return false;
        return std::isfinite(threshold) && threshold >= -95 && threshold <= 0 && std::isfinite(makeup) &&
               makeup >= 0 && makeup <= 8 && std::isfinite(crest) && crest >= 0 && crest <= 80 &&
               std::isfinite(dynamicRange) && dynamicRange >= 0 && dynamicRange <= 120 &&
               std::isfinite(correlation) && std::abs(correlation) <= 1 && std::isfinite(sideRatio) &&
               sideRatio >= 0 && sideRatio <= 1 && std::isfinite(validSeconds) && validSeconds >= 0 &&
               validSeconds <= 60.1;
    }
};
struct Feature {
    std::array<double, spectrumBands> bands{};
    double energy = 0, peak = 0, cross = 0, left = 0, right = 0, side = 0, inputEnergy = 0, outputEnergy = 0,
           detectorPower = 0, detectorPeak = 0;
    unsigned clipped = 0, invalid = 0, session = 0;
    double seconds = 0;
};
struct Meter {
    std::array<float, spectrumBands> spectrum{};
    std::array<float, eqBands> eq{};
    std::array<float, 2> peak{}, inputPeak{};
    float inputRms = -120, detectorDb = -120, threshold = -18, makeupDb = 0, gr = 0;
    unsigned appliedRevision = 0;
    bool clipped = false;
};
struct Target {
    Calibration calibration{};
    unsigned revision = 0, session = 0;
    bool learning = false;
};
// The SAME physical detector feeds learning statistics and actual gain control.
class GlueDetector {
    std::array<SVF, 2> hp{};
    double c = 0, power = 0;

  public:
    void prepare(double sr) noexcept {
        for (auto &f : hp)
            f.prepare(sr, 80);
        c = pole(3, sr);
        power = 0;
    }
    double tick(double l, double r) noexcept {
        double a = hp[0].tick(l)[2], b = hp[1].tick(r)[2];
        power = c * power + (1 - c) * std::max(a * a, b * b);
        return power;
    }
};
class BritishGlue {
    GlueDetector direct;
    double attack = 0, fast = 0, slow = 0, reduction = 0, program = 0, applied = 0;

  public:
    void prepare(double sr) noexcept {
        direct.prepare(sr);
        attack = pole(30, sr);
        fast = pole(100, sr);
        slow = pole(600, sr);
        reduction = program = applied = 0;
    }
    static double curve(double level, double threshold, double ratio = 2, double knee = 3) noexcept {
        double x = level - threshold, s = 1 - 1 / ratio;
        if (x <= -knee / 2)
            return 0;
        if (x >= knee / 2)
            return s * x;
        return s * (x + knee / 2) * (x + knee / 2) / (2 * knee);
    }
    double tickPower(double power, double threshold, double amount) noexcept {
        double wanted = std::min(36.0, curve(10 * std::log10(std::max(power, 1e-24)), threshold));
        program = slow * program + (1 - slow) * wanted;
        double release = fast + (slow - fast) * std::clamp(program / 4., 0., 1.);
        double c = wanted > reduction ? attack : release;
        reduction = c * reduction + (1 - c) * wanted;
        applied = reduction * amount;
        return gain(-applied);
    }
    double tick(double l, double r, double threshold, double amount) noexcept {
        return tickPower(direct.tick(l, r), threshold, amount);
    }
    double gr() const noexcept { return applied; }
};
inline double makeupAt(const std::array<double, 5> &values, double amount) noexcept {
    double pos = std::clamp(amount, 0., 1.) * 4;
    auto i = std::min(std::size_t(pos), std::size_t(3));
    return values[i] + (values[i + 1] - values[i]) * (pos - double(i));
}
inline double makeupAt(const Calibration &c, double amount) noexcept {
    return makeupAt(c.makeupCurve, amount);
}
class Engine {
    double sr = 48000;
    unsigned frameSamples = 4800, frameCount = 0, controlCount = 0, revision = ~0u, session = 0;
    bool learning = false;
    double elapsed = 0, frameGr = 0, blockGr = 0;
    std::array<std::array<SVF, spectrumBands>, 2> analysis{};
    std::array<std::array<ToneFilter, eqBands>, 2> eqFilters{};
    std::array<Smooth, eqBands> eqSmooth{};
    std::array<Smooth, 5> makeupSmooth{};
    std::array<double, eqBands> appliedEq{};
    std::array<double, 6> recentGroups{-10, -6, -6, -10, -17, -24};
    Smooth enhance, dynamics, output, bypass, threshold;
    Calibration current{};
    Feature feature{};
    BritishGlue glue;
    GlueDetector detector;
    std::array<double, 2> peak{}, inputPeak{};

  public:
    Queue<Feature, 1024> features;
    Queue<Meter, 64> meters;
    Queue<Target, 16> targets;
    std::atomic<unsigned> droppedFeatures{0};
    void prepare(double rate, double e = 0.5, double d = 0.5, double o = 0, bool by = false) noexcept {
        sr = std::clamp(rate, 8000., 384000.);
        frameSamples = unsigned(sr * 0.1);
        frameCount = controlCount = 0;
        feature = {};
        peak = {};
        inputPeak = {};
        elapsed = frameGr = blockGr = 0;
        recentGroups = current.groupReference;
        for (auto &c : analysis)
            for (std::size_t b = 0; b < spectrumBands; ++b)
                c[b].prepare(sr, bandHz[b], 3.0);
        for (auto &channel : eqFilters)
            for (std::size_t b = 0; b < eqBands; ++b) {
                channel[b].prepare(sr, eqHz[b]);
                channel[b].set(current.eq[b] * enhanceAmount(e), eqQ[b], shapeFor(b));
            }
        for (std::size_t b = 0; b < eqBands; ++b) {
            eqSmooth[b].prepare(sr, 500, current.eq[b]);
            appliedEq[b] = current.eq[b] * enhanceAmount(e);
        }
        for (std::size_t j = 0; j < 5; ++j)
            makeupSmooth[j].prepare(sr, 1000, current.makeupCurve[j]);
        detector.prepare(sr);
        glue.prepare(sr);
        enhance.prepare(sr, 60, e);
        dynamics.prepare(sr, 60, d);
        output.prepare(sr, 40, o);
        bypass.prepare(sr, 10, by ? 1 : 0);
        threshold.prepare(sr, 1000, current.threshold);
    }
    void setParameters(double e, double d, double o, bool by) noexcept {
        enhance.set(std::clamp(e, 0., 1.));
        dynamics.set(std::clamp(d, 0., 1.));
        output.set(std::clamp(o, -24., 24.));
        bypass.set(by ? 1 : 0);
    }
    double reduction() const noexcept { return glue.gr(); }
    double meanReduction(int samples) const noexcept { return samples > 0 ? blockGr / samples : 0; }
    unsigned appliedRevision() const noexcept { return revision; }
    double workingThreshold() const noexcept { return threshold.value; }
    template <class T> void process(T *const *channels, int count, int samples) noexcept {
        blockGr = 0;
        Target t;
        while (targets.pop(t)) {
            if (t.calibration.valid() && t.revision != revision) {
                current = t.calibration;
                revision = t.revision;
                threshold.set(current.threshold);
                for (std::size_t b = 0; b < eqBands; ++b)
                    eqSmooth[b].set(current.eq[b]);
                for (std::size_t j = 0; j < 5; ++j)
                    makeupSmooth[j].set(current.makeupCurve[j]);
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
            bool bad = !std::isfinite(l) || !std::isfinite(r);
            if (bad)
                l = r = 0;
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
            for (std::size_t b = 0; b < spectrumBands; ++b) {
                double a = analysis[0][b].tick(l)[1] / 3, bv = analysis[1][b].tick(r)[1] / 3;
                feature.bands[b] += 0.5 * (a * a + bv * bv);
            }
            double power = detector.tick(l, r);
            feature.detectorPower += power;
            feature.detectorPeak = std::max(feature.detectorPeak, power);
            double e = enhance.next(), d = dynamics.next(), o = output.next(), by = bypass.next(),
                   th = threshold.next();
            // Fixed pre-EQ sidechain: learning and compression see the same raw input.
            // ENHANCE cannot change the measured GR or the learned detector distribution.
            std::array<double, eqBands> eqValues{};
            for (std::size_t b = 0; b < eqBands; ++b)
                eqValues[b] = eqSmooth[b].next() * enhanceAmount(e);
            if (++controlCount >= 32) {
                controlCount = 0;
                appliedEq = eqValues;
                for (auto &channel : eqFilters)
                    for (std::size_t b = 0; b < eqBands; ++b)
                        channel[b].set(appliedEq[b], eqQ[b], shapeFor(b));
            }
            double yl = l, yr = r;
            for (std::size_t b = 0; b < eqBands; ++b) {
                yl = eqFilters[0][b].tick(yl);
                yr = eqFilters[1][b].tick(yr);
            }
            if (e == 0) {
                yl = l;
                yr = r;
            }
            std::array<double, 5> makeupValues{};
            for (std::size_t j = 0; j < 5; ++j)
                makeupValues[j] = makeupSmooth[j].next();
            double comp = glue.tickPower(power, th, glueAmount(d)) * gain(makeupAt(makeupValues, d));
            blockGr += glue.gr() * (1 - by);
            frameGr = std::max(frameGr, glue.gr() * (1 - by));
            yl *= comp;
            yr *= comp;
            double og = gain(o);
            yl = yl * og * (1 - by) + l * by;
            yr = yr * og * (1 - by) + r * by;
            if ((e == 0 && d == 0 && o == 0) || by == 1) {
                yl = l;
                yr = r;
            }
            channels[0][i] = T(yl);
            if (count == 2)
                channels[1][i] = T(yr);
            peak[0] = std::max(peak[0], std::abs(yl));
            peak[1] = std::max(peak[1], std::abs(yr));
            inputPeak[0] = std::max(inputPeak[0], std::abs(l));
            inputPeak[1] = std::max(inputPeak[1], std::abs(r));
            feature.inputEnergy += energy;
            feature.outputEnergy += 0.5 * (yl * yl + yr * yr);
            if (++frameCount == frameSamples) {
                double norm = 1 / double(frameSamples);
                for (double *v :
                     {&feature.energy, &feature.left, &feature.right, &feature.cross, &feature.side,
                      &feature.inputEnergy, &feature.outputEnergy, &feature.detectorPower})
                    *v *= norm;
                Meter m;
                std::array<double, 6> groups{};
                double all = 0;
                for (std::size_t b = 0; b < spectrumBands; ++b) {
                    feature.bands[b] *= norm;
                    groups[groupFor(bandHz[b])] += feature.bands[b];
                    all += feature.bands[b];
                    m.spectrum[b] = float(10 * std::log10(std::max(feature.bands[b], 1e-24)));
                }
                if (feature.energy > 1e-11)
                    for (std::size_t g = 0; g < 6; ++g)
                        recentGroups[g] = 10 * std::log10(std::max(groups[g], 1e-24) / std::max(all, 1e-24));
                for (std::size_t b = 0; b < eqBands; ++b)
                    m.eq[b] = float(appliedEq[b] * (1 - by));
                m.peak = {float(peak[0]), float(peak[1])};
                m.inputPeak = {float(inputPeak[0]), float(inputPeak[1])};
                m.inputRms = float(10 * std::log10(std::max(feature.energy, 1e-24)));
                m.gr = float(frameGr);
                m.clipped = std::max(peak[0], peak[1]) >= 1;
                m.threshold = float(th);
                m.makeupDb = float(makeupAt(current, d));
                m.detectorDb = float(10 * std::log10(std::max(feature.detectorPower, 1e-24)));
                m.appliedRevision = revision;
                meters.push(m);
                if (learning) {
                    elapsed += 0.1;
                    feature.seconds = elapsed;
                    feature.session = session;
                    if (!features.push(feature))
                        droppedFeatures.fetch_add(1, std::memory_order_relaxed);
                }
                frameGr = 0;
                feature = {};
                peak = {};
                inputPeak = {};
                frameCount = 0;
            }
        }
    }
};
} // namespace stromfinal10
