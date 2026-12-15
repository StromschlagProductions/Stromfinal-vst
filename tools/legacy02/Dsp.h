// Stromfinal v0.2 DEV — AGPL-3.0-only
#pragma once
#include "DspBasics.h"
namespace legacy02 {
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
    return e * (1.1 + 0.4 * e);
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
    static constexpr int architecture = 2;
    std::array<double, eqBands> eq{1.8, -1.7, 0.4, 1.3, -0.5, 2.0};
    std::array<double, 6> groupReference{-10, -6, -6, -10, -17, -24};
    std::array<double, spectrumBands> bandReference{};
    double threshold = -24, makeup = 0.8, workGainDb = 12, inputP10 = -38, inputP50 = -26, inputP70 = -24,
           inputP90 = -19;
    double detectorP10 = -40, detectorP50 = -28, detectorP70 = -24, detectorP90 = -20;
    double crest = 12, dynamicRange = 0, correlation = 1, sideRatio = 0, validSeconds = 0;
    bool learned = false, needsRelearn = false;
    bool valid() const noexcept {
        for (double x : eq)
            if (!std::isfinite(x) || std::abs(x) > 4)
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
        return std::isfinite(threshold) && threshold >= -95 && threshold <= 0 && std::isfinite(workGainDb) &&
               workGainDb >= -24 && workGainDb <= 72 && std::isfinite(makeup) && makeup >= 0 && makeup <= 2 &&
               std::isfinite(crest) && crest >= 0 && crest <= 80 && std::isfinite(dynamicRange) &&
               dynamicRange >= 0 && dynamicRange <= 120 && std::isfinite(correlation) &&
               std::abs(correlation) <= 1 && std::isfinite(sideRatio) && sideRatio >= 0 && sideRatio <= 1 &&
               std::isfinite(validSeconds) && validSeconds >= 0 && validSeconds <= 60.1;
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
    float inputRms = -120, detectorDb = -120, threshold = -24, workGainDb = 12, gr = 0;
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
        attack = pole(25, sr);
        fast = pole(100, sr);
        slow = pole(850, sr);
        reduction = program = applied = 0;
    }
    static double curve(double level, double threshold, double ratio = 2, double knee = 6) noexcept {
        double x = level - threshold, s = 1 - 1 / ratio;
        if (x <= -knee / 2)
            return 0;
        if (x >= knee / 2)
            return s * x;
        return s * (x + knee / 2) * (x + knee / 2) / (2 * knee);
    }
    double tickPower(double power, double threshold, double amount) noexcept {
        double wanted = curve(10 * std::log10(std::max(power, 1e-24)), threshold);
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
// ADAA of u/sqrt(1+k²u²), analytically rationalised. The linear average is subtracted
// INSIDE the residual; no delayed dry signal or transport buffer is introduced.
inline double saturationResidual(double current, double previous, double drive) noexcept {
    double sum = current + previous;
    return sum / (std::sqrt(1 + drive * drive * current * current) +
                  std::sqrt(1 + drive * drive * previous * previous)) -
           0.5 * sum;
}
struct WarmColour {
    std::array<SVF, 4> lp{};
    double previous = 0;
    void prepare(double sr) noexcept {
        lp[0].prepare(sr, 2200, 0.5411961);
        lp[1].prepare(sr, 2200, 1.30656296);
        lp[2].prepare(sr, 6500, 0.5411961);
        lp[3].prepare(sr, 6500, 1.30656296);
        previous = 0;
    }
    double tick(double x, double w, double workGain) noexcept {
        double body = lp[1].tick(lp[0].tick(x)[0])[0], drive = 0.5 + 5.5 * w;
        double residual = saturationResidual(body * workGain, previous * workGain, drive) / workGain;
        previous = body;
        residual = lp[3].tick(lp[2].tick(residual)[0])[0];
        return x + 0.72 * w * residual;
    }
};
struct HarmonicPolish {
    SVF hp;
    std::array<SVF, 4> lp{};
    double previous = 0;
    void prepare(double sr) noexcept {
        hp.prepare(sr, 800);
        lp[0].prepare(sr, 2800, 0.5411961);
        lp[1].prepare(sr, 2800, 1.30656296);
        lp[2].prepare(sr, 7200, 0.5411961);
        lp[3].prepare(sr, 7200, 1.30656296);
        previous = 0;
    }
    double tick(double x, double amount, double workGain) noexcept {
        double band = lp[1].tick(lp[0].tick(hp.tick(x)[2])[0])[0];
        double residual = saturationResidual(band * workGain, previous * workGain, 3.0) / workGain;
        previous = band;
        residual = lp[3].tick(lp[2].tick(residual)[0])[0];
        return x + 0.10 * amount * residual;
    }
};
class Engine {
    double sr = 48000, clarityC = 0, gatingC = 0;
    unsigned frameSamples = 4800, frameCount = 0, controlCount = 0, revision = ~0u, session = 0;
    bool learning = false;
    double elapsed = 0;
    std::array<std::array<SVF, spectrumBands>, 2> analysis{};
    std::array<std::array<ToneFilter, eqBands>, 2> tone{};
    std::array<WarmColour, 2> colour{};
    std::array<HarmonicPolish, 2> polish{};
    std::array<double, 6> availability{};
    std::array<Smooth, eqBands> eqGain{};
    std::array<double, 6> recentGroups{-10, -6, -6, -10, -17, -24};
    Smooth enhance, warmth, output, bypass, threshold, makeup, work;
    Calibration current{};
    Feature feature{};
    double clarityLow = 0, clarityHigh = 0, bassGate = 0, airGate = 0, presenceGate = 0;
    BritishGlue glue;
    GlueDetector detector;
    std::array<double, 2> peak{}, inputPeak{};

  public:
    struct Stages { bool eq=true, clarity=true, polish=true, warmth=true, glue=true, gates=true; } stages;
    Queue<Feature, 1024> features;
    Queue<Meter, 64> meters;
    Queue<Target, 16> targets;
    std::atomic<unsigned> droppedFeatures{0};
    void prepare(double rate, double e = 0.5, double w = 0.2, double o = 0, bool by = false) noexcept {
        sr = std::clamp(rate, 8000., 384000.);
        frameSamples = unsigned(sr * 0.1);
        frameCount = controlCount = 0;
        feature = {};
        peak = {};
        inputPeak = {};
        elapsed = 0;
        clarityC = pole(350, sr);
        gatingC = pole(800, sr);
        recentGroups = current.groupReference;
        clarityLow = clarityHigh = bassGate = airGate = presenceGate = 0;
        for (auto &c : analysis)
            for (std::size_t b = 0; b < spectrumBands; ++b)
                c[b].prepare(sr, bandHz[b], 3.0);
        for (auto &c : tone)
            for (std::size_t b = 0; b < eqBands; ++b) {
                c[b].prepare(sr, eqHz[b]);
                c[b].set(0, eqQ[b], shapeFor(b));
            }
        for (auto &c : colour)
            c.prepare(sr);
        for (auto &c : polish)
            c.prepare(sr);
        availability = {};
        detector.prepare(sr);
        glue.prepare(sr);
        enhance.prepare(sr, 60, e);
        warmth.prepare(sr, 60, w);
        output.prepare(sr, 40, o);
        bypass.prepare(sr, 10, by ? 1 : 0);
        threshold.prepare(sr, 1000, current.threshold);
        makeup.prepare(sr, 1000, current.makeup);
        work.prepare(sr, 1000, current.workGainDb);
        for (std::size_t b = 0; b < eqBands; ++b)
            eqGain[b].prepare(sr, 1000, current.eq[b]);
    }
    void setParameters(double e, double w, double o, bool by) noexcept {
        enhance.set(std::clamp(e, 0., 1.));
        warmth.set(std::clamp(w, 0., 1.));
        output.set(std::clamp(o, -24., 24.));
        bypass.set(by ? 1 : 0);
    }
    double reduction() const noexcept { return glue.gr(); }
    unsigned appliedRevision() const noexcept { return revision; }
    double workingThreshold() const noexcept { return threshold.value; }
    double workingGainDb() const noexcept { return work.value; }
    template <class T> void process(T *const *channels, int count, int samples) noexcept {
        Target t;
        while (targets.pop(t)) {
            if (t.calibration.valid() && t.revision != revision) {
                current = t.calibration;
                revision = t.revision;
                for (std::size_t b = 0; b < eqBands; ++b)
                    eqGain[b].set(current.eq[b]);
                threshold.set(current.threshold);
                makeup.set(current.makeup);
                work.set(current.workGainDb);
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
            double e = enhance.next(), w = warmth.next(), o = output.next(), by = bypass.next(),
                   th = threshold.next(), mk = makeup.next(), wg = gain(work.next()),
                   amount = enhanceAmount(e);
            double bt = std::clamp((recentGroups[0] + 32) / 12, 0., 1.) *
                        std::clamp((-5 - recentGroups[0]) / 5, 0., 1.);
            double at = std::clamp((recentGroups[5] + 38) / 13, 0., 1.) *
                        std::clamp((-9 - recentGroups[5]) / 7, 0., 1.),
                   pt = std::clamp((recentGroups[3] + 30) / 12, 0., 1.);
            bassGate = gatingC * bassGate + (1 - gatingC) * bt;
            airGate = gatingC * airGate + (1 - gatingC) * at;
            presenceGate = gatingC * presenceGate + (1 - gatingC) * pt;
            for (std::size_t group = 0; group < 6; ++group)
                availability[group] = gatingC * availability[group] +
                                      (1 - gatingC) * std::clamp((recentGroups[group] + 36) / 14, 0., 1.);
            double lowTarget = std::clamp((recentGroups[1] - current.groupReference[1] - 2) * 0.55, 0., 1.8),
                   hiTarget = std::clamp((recentGroups[3] - current.groupReference[3] - 2.5) * 0.45, 0., 1.6);
            clarityLow = clarityC * clarityLow + (1 - clarityC) * lowTarget;
            clarityHigh = clarityC * clarityHigh + (1 - clarityC) * hiTarget;
            std::array<double, eqBands> correction{};
            for (std::size_t b = 0; b < eqBands; ++b) {
                double v = eqGain[b].next();
                if (!stages.eq) v=0;
                if (v > 0 && stages.gates) {
                    if (b == 0)
                        v *= bassGate;
                    else if (b == eqBands - 1)
                        v *= airGate;
                    else if (b == 3)
                        v *= presenceGate * std::clamp((-3 - recentGroups[3]) / 5, 0., 1.);
                    else
                        v *= availability[b];
                }
                correction[b] = v * amount;
            }
            if (stages.clarity) correction[1] -= clarityLow * amount;
            if (stages.clarity) correction[3] -= clarityHigh * amount;
            if (controlCount++ % 32 == 0)
                for (auto &c : tone)
                    for (std::size_t b = 0; b < eqBands; ++b)
                        c[b].set(std::clamp(correction[b], -4., 4.), eqQ[b], shapeFor(b));
            double yl = l, yr = r;
            for (std::size_t b = 0; b < eqBands; ++b) {
                yl = tone[0][b].tick(yl);
                yr = tone[1][b].tick(yr);
            }
            yl = polish[0].tick(yl, sr >= 44100 && stages.polish ? amount : 0, wg);
            yr = polish[1].tick(yr, sr >= 44100 && stages.polish ? amount : 0, wg);
            yl = colour[0].tick(yl, stages.warmth ? w : 0, wg);
            yr = colour[1].tick(yr, stages.warmth ? w : 0, wg);
            double comp = glue.tickPower(power, th, stages.glue ? glueAmount(e) : 0) * gain(stages.glue ? mk * amount : 0);
            yl *= comp;
            yr *= comp;
            // Broad EQ plus independently band-limited harmonic polish. No lookahead/oversampling.
            double og = gain(o);
            yl = yl * og * (1 - by) + l * by;
            yr = yr * og * (1 - by) + r * by;
            if ((e == 0 && w == 0 && o == 0) || by == 1) {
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
                    m.eq[b] = by == 1 ? 0.f : float(tone[0][b].state.dbGain);
                m.peak = {float(peak[0]), float(peak[1])};
                m.inputPeak = {float(inputPeak[0]), float(inputPeak[1])};
                m.inputRms = float(10 * std::log10(std::max(feature.energy, 1e-24)));
                m.gr = float(glue.gr() * (1 - by));
                m.clipped = std::max(peak[0], peak[1]) >= 1;
                m.threshold = float(th);
                m.workGainDb = float(work.value);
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
                feature = {};
                peak = {};
                inputPeak = {};
                frameCount = 0;
            }
        }
    }
};
} // namespace legacy02
