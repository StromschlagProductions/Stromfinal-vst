#pragma once
#include "Style.h"
#include <vector>
namespace stromfinal {
enum class LearnStatus { ready, learning, calibrated, insufficient, clipped, cancelled, relearn, automatic };
inline double median(std::vector<double> values) {
    if (values.empty())
        return 0;
    auto i = values.begin() + std::ptrdiff_t(values.size() / 2);
    std::nth_element(values.begin(), i, values.end());
    return *i;
}
class Learner {
    std::vector<Feature> frames;
    double elapsed = 0;
    unsigned invalid = 0;
    bool active = false, early = true, bootstrap = false;

  public:
    // Frames below this level are room noise or fades, not material to learn from.
    static constexpr double gate = 1e-5; // -50 dBFS RMS
    static constexpr std::size_t automaticFrames = 600;
    Calibration calibration{};
    LearnStatus status = LearnStatus::ready;
    unsigned session = 0;
    Style style = Style::automatic;
    void start(bool earlyCompletion = true, bool automatic = false) {
        early = earlyCompletion;
        bootstrap = automatic;
        frames.clear();
        frames.reserve(610);
        elapsed = 0;
        invalid = 0;
        active = true;
        ++session;
        status = bootstrap ? LearnStatus::automatic : LearnStatus::learning;
    }
    void cancel() {
        active = false;
        ++session;
        status = calibration.learned ? LearnStatus::calibrated : LearnStatus::cancelled;
    }
    void reset() {
        cancel();
        calibration = {};
        status = LearnStatus::ready;
    }
    bool isActive() const noexcept { return active; }
    double progress() const noexcept {
        return std::min(1., double(frames.size()) /
                                (bootstrap && calibration.learned ? double(automaticFrames) : 80.));
    }
    double validSeconds() const noexcept { return double(frames.size()) * 0.1; }
    // Concrete style in use: the chosen one, or the detected one with STYLE on AUTO.
    static Style resolved(Style chosen, const Calibration &c) noexcept {
        return chosen != Style::automatic ? chosen
                                          : Style(std::clamp(c.detectedStyle, 1, styleCount - 1));
    }
    // Choosing another style needs no new analysis: the learned spectrum is part of the profile.
    bool restyle(Style next) {
        if (next == style)
            return false;
        style = next;
        if (!calibration.learned || calibration.legacy)
            return false;
        applyPlan(calibration);
        return true;
    }
    bool accept(const Feature &f) {
        if (!active || f.session != session)
            return false;
        elapsed = bootstrap ? 0 : f.seconds; // the automatic start waits for material without a time limit
        invalid += unsigned(f.invalid > 0);
        double bands = 0;
        for (double v : f.bands)
            bands += v;
        const bool useful = f.energy > gate && f.detectorPower > 1e-12 && bands > f.energy * 0.001 &&
                            f.invalid == 0 && frames.size() < 610;
        if (useful)
            frames.push_back(f);
        const auto n = frames.size();
        if (bootstrap) {
            // A first profile soon, refined while more of the piece is heard, then frozen.
            if (!useful || (n != 80 && n != 200 && n != 400 && n != automaticFrames))
                return false;
            const bool ok = evaluate();
            if (n == automaticFrames) {
                active = false;
                status = calibration.learned ? LearnStatus::calibrated : LearnStatus::insufficient;
            }
            return ok;
        }
        bool converged = false;
        if (early && useful && n >= 80 && n % 20 == 0) {
            const auto middle = n / 2;
            std::vector<double> first, second;
            std::array<double, spectrumBands> a{}, b{};
            for (std::size_t i = 0; i < n; ++i) {
                const auto &v = frames[i];
                (i < middle ? first : second).push_back(10 * std::log10(v.detectorPower));
                auto &sums = i < middle ? a : b;
                for (std::size_t j = 0; j < spectrumBands; ++j)
                    sums[j] += 10 * std::log10(std::max(v.bands[j], 1e-24) / v.energy);
            }
            double spectralChange = 0;
            for (std::size_t j = 0; j < spectrumBands; ++j)
                spectralChange += std::abs(a[j] / double(middle) - b[j] / double(n - middle));
            converged = std::abs(median(first) - median(second)) < 2 && spectralChange / spectrumBands < 3;
        }
        if ((early && (converged || n >= 300)) || elapsed >= 60)
            return finish();
        return false;
    }
    bool finish() {
        if (!active)
            return false;
        active = false;
        if (!evaluate()) {
            status = LearnStatus::insufficient;
            return false;
        }
        status = LearnStatus::calibrated;
        return true;
    }

  private:
    void applyPlan(Calibration &c) const {
        const auto plan = planFor(c.bandReference, resolved(style, c));
        c.eq = plan.eq;
        c.trimCurve = plan.trim;
        c.deviation = plan.deviation;
        c.polish = polishFor(c, resolved(style, c));
    }
    bool evaluate() {
        // Single overs or a few broken blocks must not waste the analysis; mostly broken input does.
        if (frames.size() < 30 || invalid > frames.size() / 10)
            return false;
        double loud = 0;
        for (const auto &f : frames)
            loud += f.energy;
        loud /= double(frames.size());
        std::vector<Feature> used;
        used.reserve(frames.size());
        for (const auto &f : frames)
            if (f.energy > loud * .01) // 20 dB below the average: pauses between phrases
                used.push_back(f);
        if (used.size() < 20)
            return false;
        Calibration c;
        c.learned = true;
        c.automatic = bootstrap;
        c.validSeconds = validSeconds();
        std::vector<double> inputs, detectors;
        inputs.reserve(used.size());
        detectors.reserve(used.size());
        std::array<double, 6> groups{};
        double crest = 0, correlation = 0, side = 0, energy = 0, total = 0;
        for (const auto &f : used) {
            inputs.push_back(10 * std::log10(f.energy));
            detectors.push_back(10 * std::log10(std::max(f.detectorPower, 1e-24)));
            energy += f.energy;
            for (std::size_t b = 0; b < spectrumBands; ++b) {
                total += f.bands[b];
                groups[groupFor(bandHz[b])] += f.bands[b];
                c.bandReference[b] += f.bands[b];
            }
            crest += db(f.peak / std::sqrt(f.energy));
            correlation += f.cross / std::sqrt(std::max(f.left * f.right, 1e-24));
            side += f.side / std::max(f.energy, 1e-24);
        }
        const double n = double(used.size());
        for (auto &v : c.bandReference)
            v = std::clamp(10 * std::log10(std::max(v, 1e-24) / energy), -160., 12.);
        for (std::size_t g = 0; g < 6; ++g)
            c.groupReference[g] =
                std::clamp(10 * std::log10(std::max(groups[g], 1e-24) / std::max(total, 1e-24)), -120., 12.);
        std::sort(inputs.begin(), inputs.end());
        std::sort(detectors.begin(), detectors.end());
        auto quantile = [](const auto &data, double q) {
            return data[std::min(data.size() - 1, std::size_t(q * double(data.size() - 1)))];
        };
        c.inputP10 = quantile(inputs, 0.1);
        c.inputP50 = quantile(inputs, 0.5);
        c.inputP70 = quantile(inputs, 0.7);
        c.inputP90 = quantile(inputs, 0.9);
        c.detectorP10 = quantile(detectors, 0.1);
        c.detectorP50 = quantile(detectors, 0.5);
        c.detectorP70 = quantile(detectors, 0.7);
        c.detectorP90 = quantile(detectors, 0.9);
        c.threshold = std::clamp(c.detectorP90 - 5., -95., 0.);
        c.detectedStyle = int(detectStyle(evidenceFor(frames, c.bandReference)));
        // sideRatio is known only now; the polish depends on it.
        c.sideRatio = std::clamp(side / double(used.size()), 0., 1.);
        applyPlan(c);
        // A fixed predicted power compensation at five macro positions, never an AGC.
        // Replay the actual detector distribution with the same 30/100..600-ms envelope.
        for (int step = 1; step <= 4; ++step) {
            double before = 0, after = 0, reduction = 0, program = 0;
            const double d = double(step) / 4, amount = glueAmount(d);
            const double threshold = c.threshold - depthAt(c.depth, d);
            for (const auto &f : used) {
                double wanted = std::min(
                    36., BritishGlue::curve(10 * std::log10(std::max(f.detectorPower, 1e-24)), threshold));
                program = std::exp(-.1 / .6) * program + (1 - std::exp(-.1 / .6)) * wanted;
                double release = .1 + .5 * std::clamp(program / 4., 0., 1.);
                double coeff = std::exp(-.1 / (wanted > reduction ? .03 : release));
                reduction = coeff * reduction + (1 - coeff) * wanted;
                before += f.energy;
                after += f.energy * gain(-2 * reduction * amount);
            }
            c.makeupCurve[std::size_t(step)] =
                std::clamp(10 * std::log10(std::max(before, 1e-24) / std::max(after, 1e-24)), 0., 8.);
        }
        for (std::size_t j = 1; j < c.makeupCurve.size(); ++j)
            c.makeupCurve[j] = std::max(c.makeupCurve[j], c.makeupCurve[j - 1]);
        c.makeupCurve[0] = 0;
        c.makeup = c.makeupCurve[4];
        c.crest = std::clamp(crest / n, 0., 80.);
        c.correlation = std::clamp(correlation / n, -1., 1.);
        c.dynamicRange = c.inputP90 - c.inputP10;
        if (!c.valid())
            return false;
        calibration = c;
        return true;
    }
};
} // namespace stromfinal
