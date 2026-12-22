// Stromfinal 1.1 — AGPL-3.0-only
#pragma once
#include "DspBasics.h"
#include "Finish.h"
namespace stromfinal {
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
// Zero-latency sample-peak protection of the finished signal. No lookahead; inter-sample peaks may lie
// slightly above the ceiling. Below the knee the gain is exactly 1.
class PeakProtect {
    double release = 0, knee = 1, span = 0, envelope = 0, last = 1;

  public:
    static constexpr double kneeDb = -2, ceilingDb = -0.5;
    void prepare(double sr) noexcept {
        release = pole(60, sr);
        knee = gain(kneeDb);
        span = gain(ceilingDb) - knee;
        envelope = 0;
        last = 1;
    }
    double tick(double magnitude) noexcept {
        envelope = std::max(magnitude, envelope * release);
        if (envelope <= knee)
            return last = 1;
        const double over = envelope - knee;
        return last = (knee + span * over / (over + span)) / envelope;
    }
    double reductionDb() const noexcept { return last >= 1 ? 0 : -db(last); }
};
struct Calibration {
    static constexpr int architecture = 5; // 4 = profile learned by v1.0, kept exactly as it was
    std::array<double, eqBands> eq{};
    std::array<double, 6> groupReference{-10, -6, -6, -10, -17, -24};
    std::array<double, spectrumBands> bandReference{};
    std::array<double, 5> makeupCurve{0, .6, 1.3, 2.2, 3.2}; // factory estimate until something is learned
    std::array<double, 5> trimCurve{};                       // static EQ loudness compensation
    std::array<double, eqBands> deviation{};                 // finding shown to the user
    double depth = 2; // extra threshold depth in the upper DYNAMICS range; 0 for v1.0 profiles
    int detectedStyle = 0;
    Polish polish{}; // derived from this profile, not stored
    bool legacy = false; // learned by v1.0: EQ and compression stay unchanged until the next LEARN
    double threshold = -23, makeup = 0, inputP10 = -38, inputP50 = -26, inputP70 = -24, inputP90 = -19;
    double detectorP10 = -40, detectorP50 = -28, detectorP70 = -24, detectorP90 = -20;
    double crest = 12, dynamicRange = 0, correlation = 1, sideRatio = 0, validSeconds = 0;
    bool learned = false, needsRelearn = false, automatic = false;
    bool valid() const noexcept {
        for (double x : eq)
            if (!std::isfinite(x) || std::abs(x) > 8)
                return false;
        for (double x : trimCurve)
            if (!std::isfinite(x) || std::abs(x) > 4.000001)
                return false;
        for (double x : deviation)
            if (!std::isfinite(x) || std::abs(x) > 200)
                return false;
        if (!polish.valid())
            return false;
        if (!(depth >= 0 && depth <= 10) || detectedStyle < 0 || detectedStyle > 5)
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
    std::array<float, Polish::filters> polish{};
    std::array<float, 2> peak{}, inputPeak{};
    float inputRms = -120, detectorDb = -120, threshold = -18, makeupDb = 0, gr = 0, limit = 0;
    unsigned appliedRevision = 0;
    bool clipped = false;
};
struct Target {
    Calibration calibration{};
    unsigned revision = 0, session = 0;
    bool learning = false;
    bool immediate = false; // restored state: start on it instead of fading in from the factory values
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
    double full() const noexcept { return reduction; } // at 100 %, independent of the control
};
// Gives back what the compression takes, averaged over a few seconds and weighted by power. It follows the
// reduction, never the level: quiet passages stay quiet and nothing rises in pauses. The averages are kept
// for the 100 % setting, so turning DYNAMICS has its full make-up at once.
class MakeUp {
    double c = 0, weight = 0, lost = 0;

  public:
    static constexpr double limit = 12;
    void prepare(double sr, double expected) noexcept {
        c = pole(4000, sr);
        weight = 1e-7; // the learned estimate counts until music has been heard
        lost = expected * weight;
    }
    void tick(double power, double reduction) noexcept {
        weight = c * weight + (1 - c) * power;
        lost = c * lost + (1 - c) * power * reduction;
    }
    double value() const noexcept { return weight > 1e-20 ? std::clamp(lost / weight, -4., limit) : 0; }
};
inline double makeupAt(const std::array<double, 5> &values, double amount) noexcept {
    double pos = std::clamp(amount, 0., 1.) * 4;
    auto i = std::min(std::size_t(pos), std::size_t(3));
    return values[i] + (values[i + 1] - values[i]) * (pos - double(i));
}
inline double makeupAt(const Calibration &c, double amount) noexcept {
    return makeupAt(c.makeupCurve, amount);
}
inline double depthAt(double depth, double amount) noexcept {
    return depth * std::clamp((amount - .2) / .8, 0., 1.);
}
class Engine {
    double sr = 48000;
    unsigned frameSamples = 4800, frameCount = 0, controlCount = 0, revision = ~0u, session = 0;
    bool learning = false;
    double elapsed = 0, frameGr = 0, blockGr = 0;
    std::array<std::array<SVF, spectrumBands>, 2> analysis{};
    std::array<std::array<ToneFilter, eqBands>, 2> eqFilters{};
    std::array<Smooth, eqBands> eqSmooth{};
    std::array<Smooth, 5> makeupSmooth{}, trimSmooth{};
    Smooth depth;
    PeakProtect protect;
    Harmonics warmth, shine;
    Density density;
    MakeUp glueMakeup, densityMakeup;
    double shownMakeup = 0;
    Loudness loud;
    std::array<std::array<ToneFilter, Polish::filters>, 2> polishFilters{};
    std::array<std::array<ToneFilter, 2>, 2> densityFilters{};
    ToneFilter width;
    Polish polish{}; // glides to current.polish
    std::array<double, Polish::filters> appliedPolish{};
    double polishGlide = 0;
    Smooth loudness;
    double frameLimit = 0;
    std::array<double, eqBands> appliedEq{};
    std::array<double, 6> recentGroups{-10, -6, -6, -10, -17, -24};
    Smooth enhance, dynamics, output, bypass, threshold;
    Calibration current{};
    Feature feature{};
    BritishGlue glue;
    GlueDetector detector;
    std::array<double, 2> peak{}, inputPeak{};

  public:
  private:
    static Shape polishShape(std::size_t i) noexcept {
        return i == 0 ? Shape::lowShelf : i == 1 ? Shape::bell : Shape::highShelf;
    }
    void setPolish(double e) noexcept {
        for (std::size_t j = 0; j < Polish::filters; ++j) {
            appliedPolish[j] = polish.eq[j] * e;
            for (auto &channel : polishFilters)
                channel[j].set(appliedPolish[j], Polish::q[j], polishShape(j));
        }
        width.set(polish.side * e, .70710678, Shape::highShelf);
    }
    void glidePolish(double c) noexcept {
        const auto &t = current.polish;
        auto move = [c](double &v, double to) { v = to + c * (v - to); };
        for (std::size_t j = 0; j < Polish::filters; ++j)
            move(polish.eq[j], t.eq[j]);
        for (std::size_t j = 0; j < 5; ++j)
            move(polish.trim[j], t.trim[j]);
        move(polish.warmth, t.warmth);
        move(polish.shine, t.shine);
        move(polish.side, t.side);
        move(polish.density, t.density);
        move(polish.loudness, t.loudness);
    }

  public:
    Queue<Feature, 1024> features;
    Queue<Meter, 64> meters;
    Queue<Target, 16> targets;
    std::atomic<unsigned> droppedFeatures{0};
    void prepare(double rate, double e = 0.5, double d = 0.5, double o = 0, bool by = false,
                 double lo = 0) noexcept {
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
        for (std::size_t j = 0; j < 5; ++j)
            trimSmooth[j].prepare(sr, 500, current.trimCurve[j]);
        depth.prepare(sr, 1000, current.depth);
        protect.prepare(sr);
        warmth.prepare(sr, 70, 220, 110);
        shine.prepare(sr, 2200, 6500, 5500);
        density.prepare(sr);
        glueMakeup.prepare(sr, current.makeupCurve[4]);
        densityMakeup.prepare(sr, 0);
        shownMakeup = 0;
        loud.prepare(sr);
        for (auto &channel : polishFilters)
            for (std::size_t j = 0; j < Polish::filters; ++j)
                channel[j].prepare(sr, Polish::hz[j]);
        for (auto &channel : densityFilters) {
            channel[0].prepare(sr, 180);
            channel[1].prepare(sr, 2500);
            channel[0].set(0, .70710678, Shape::lowShelf);
            channel[1].set(0, .70710678, Shape::highShelf);
        }
        width.prepare(sr, 450);
        polishGlide = std::exp(-32 / (.4 * sr));
        polish = current.polish;
        setPolish(e);
        loudness.prepare(sr, 60, lo);
        frameLimit = 0;
        detector.prepare(sr);
        glue.prepare(sr);
        enhance.prepare(sr, 60, e);
        dynamics.prepare(sr, 60, d);
        output.prepare(sr, 40, o);
        bypass.prepare(sr, 10, by ? 1 : 0);
        threshold.prepare(sr, 1000, current.threshold);
    }
    void setParameters(double e, double d, double o, bool by, double lo = 0) noexcept {
        loudness.set(std::clamp(lo, 0., 1.));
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
                for (std::size_t j = 0; j < 5; ++j)
                    trimSmooth[j].set(current.trimCurve[j]);
                depth.set(current.depth);
                if (t.immediate) {
                    polish = current.polish;
                    glueMakeup.prepare(sr, current.makeupCurve[4]);
                    threshold.settle();
                    depth.settle();
                    for (auto &s : eqSmooth)
                        s.settle();
                    for (auto &s : makeupSmooth)
                        s.settle();
                    for (auto &s : trimSmooth)
                        s.settle();
                    controlCount = 31; // take the restored EQ over with the first sample
                }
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
                   th = threshold.next() - depthAt(depth.next(), d);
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
                glidePolish(polishGlide);
                setPolish(e);
            }
            double yl = l, yr = r;
            for (std::size_t b = 0; b < eqBands; ++b) {
                yl = eqFilters[0][b].tick(yl);
                yr = eqFilters[1][b].tick(yr);
            }
            const double warm = polish.warmth * e, bright = polish.shine * e;
            for (std::size_t j = 0; j < Polish::filters; ++j) {
                yl = polishFilters[0][j].tick(yl);
                yr = polishFilters[1][j].tick(yr);
            }
            yl += warmth.tick(0, l, warm, .7 * warm) + shine.tick(0, l, .6 * bright, bright);
            yr += warmth.tick(1, r, warm, .7 * warm) + shine.tick(1, r, .6 * bright, bright);
            const double middle = .5 * (yl + yr), difference = width.tick(.5 * (yl - yr));
            if (polish.side > 0) {
                yl = middle + difference;
                yr = middle - difference;
            }
            if (e == 0) {
                yl = l;
                yr = r;
            }
            std::array<double, 5> makeupValues{};
            for (std::size_t j = 0; j < 5; ++j)
                makeupValues[j] = makeupSmooth[j].next();
            std::array<double, 5> trimValues{};
            for (std::size_t j = 0; j < 5; ++j)
                trimValues[j] = trimSmooth[j].next();
            double comp = glue.tickPower(power, th, glueAmount(d)) *
                          gain((current.legacy ? makeupAt(makeupValues, d) : 0) + makeupAt(trimValues, e) +
                               makeupAt(polish.trim, e));
            blockGr += glue.gr() * (1 - by);
            yl *= comp;
            yr *= comp;
            glueMakeup.tick(power, glue.full());
            const double learnedMakeup = makeupAt(makeupValues, d);
            const double glueBack = current.legacy ? 0 : glueAmount(d) * glueMakeup.value();
            density.tick(yl, yr, d * polish.density);
            if ((controlCount & 15) == 0)
                for (auto &channel : densityFilters) {
                    channel[0].set(density.gainDb[0] - density.gainDb[1], .70710678, Shape::lowShelf);
                    channel[1].set(density.gainDb[2] - density.gainDb[1], .70710678, Shape::highShelf);
                }
            const double dl = densityFilters[0][1].tick(densityFilters[0][0].tick(yl)),
                         dr = densityFilters[1][1].tick(densityFilters[1][0].tick(yr));
            if (d > 0 && polish.density > 0) {
                const double body = gain(density.gainDb[1]);
                yl = dl * body;
                yr = dr * body;
            }
            // The needle shows everything DYNAMICS takes away at this moment.
            frameGr = std::max(frameGr, (glue.gr() + std::max(0., -d * polish.density * density.full())) * (1 - by));
            densityMakeup.tick(density.weight(), -density.full());
            const double densityBack = d * polish.density * densityMakeup.value();
            shownMakeup = current.legacy ? learnedMakeup : glueBack + densityBack;
            const double back = gain(glueBack + densityBack);
            yl *= back;
            yr *= back;
            const double lo = loudness.next();
            const double drive = gain(lo * polish.loudness);
            const double push = loud.tick(std::max(std::abs(yl), std::abs(yr)) * drive);
            const double pushed = 1 - std::min(1., 25 * lo) * (1 - push);
            yl *= drive * pushed;
            yr *= drive * pushed;
            double og = gain(o);
            yl *= og;
            yr *= og;
            // Fades in over the first percent of any control, so the neutral setting stays bit exact.
            const double use = std::min(1., 25 * std::max({e, d, lo, std::abs(o) / 24}));
            const double limiter = 1 - use * (1 - protect.tick(std::max(std::abs(yl), std::abs(yr))));
            frameLimit = std::max(frameLimit, use > 0 && by < 1 ? protect.reductionDb() - db(pushed) : 0.);
            yl = yl * limiter * (1 - by) + l * by;
            yr = yr * limiter * (1 - by) + r * by;
            if ((e == 0 && d == 0 && lo == 0 && o == 0) || by == 1) {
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
                for (std::size_t j = 0; j < Polish::filters; ++j)
                    m.polish[j] = float(appliedPolish[j] * (1 - by));
                m.peak = {float(peak[0]), float(peak[1])};
                m.inputPeak = {float(inputPeak[0]), float(inputPeak[1])};
                m.inputRms = float(10 * std::log10(std::max(feature.energy, 1e-24)));
                m.gr = float(frameGr);
                m.limit = float(frameLimit);
                frameLimit = 0;
                m.clipped = std::max(peak[0], peak[1]) >= 1;
                m.threshold = float(th);
                m.makeupDb = float(shownMakeup * (1 - by));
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
} // namespace stromfinal
