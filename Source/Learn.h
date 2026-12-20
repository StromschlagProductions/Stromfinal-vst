#pragma once
#include "TonalLearning.h"
#include <vector>
namespace stromfinal {
enum class LearnStatus { ready, learning, calibrated, insufficient, clipped, cancelled, relearn, automatic };
class Learner {
    std::vector<Feature> frames;
    double elapsed = 0;
    unsigned clipped = 0, invalid = 0;
    bool active = false, early = true, bootstrap = false;

  public:
    Calibration calibration{};
    LearnStatus status = LearnStatus::ready;
    unsigned session = 0;
    void start(bool earlyCompletion = true, bool automatic = false) {
        early = earlyCompletion;
        bootstrap = automatic;
        frames.clear();
        frames.reserve(610);
        elapsed = 0;
        clipped = invalid = 0;
        active = true;
        ++session;
        status = bootstrap ? LearnStatus::automatic : LearnStatus::learning;
    }
    void cancel() {
        active = false;
        ++session;
        status = LearnStatus::cancelled;
    }
    void reset() {
        cancel();
        calibration = {};
        status = LearnStatus::ready;
    }
    bool isActive() const noexcept { return active; }
    double progress() const noexcept { return std::min(1., double(frames.size()) / 80.); }
    double validSeconds() const noexcept { return double(frames.size()) * 0.1; }
    bool accept(const Feature &f) {
        if (!active || f.session != session)
            return false;
        elapsed = bootstrap ? double(frames.size()) * .1 : f.seconds;
        clipped += f.clipped;
        invalid += f.invalid;
        double bands = 0;
        for (double v : f.bands)
            bands += v;
        if (f.energy > 1e-10 && f.detectorPower > 1e-12 && bands > f.energy * 0.001 && f.invalid == 0 &&
            frames.size() < 610)
            frames.push_back(f);
        bool converged = false;
        if (early && frames.size() >= 80 && frames.size() % 20 == 0) {
            const auto middle = frames.size() / 2;
            std::vector<double> first, second;
            std::array<double, spectrumBands> a{}, b{};
            for (std::size_t i = 0; i < frames.size(); ++i) {
                const auto &v = frames[i];
                (i < middle ? first : second).push_back(10 * std::log10(v.detectorPower));
                auto &bands = i < middle ? a : b;
                for (std::size_t j = 0; j < spectrumBands; ++j)
                    bands[j] += 10 * std::log10(std::max(v.bands[j], 1e-24) / v.energy);
            }
            double spectralChange = 0;
            for (std::size_t j = 0; j < spectrumBands; ++j)
                spectralChange += std::abs(a[j] / double(middle) - b[j] / double(frames.size() - middle));
            converged = std::abs(median(first) - median(second)) < 2 && spectralChange / spectrumBands < 3;
        }
        if ((early && (converged || frames.size() >= 300)) || elapsed >= 60)
            return finish();
        return false;
    }
    bool finish() {
        if (!active)
            return false;
        active = false;
        if (frames.size() < 30 || invalid) {
            status = LearnStatus::insufficient;
            return false;
        }
        if (clipped) {
            status = LearnStatus::clipped;
            return false;
        }
        Calibration c;
        c.learned = true;
        c.automatic = bootstrap;
        c.validSeconds = validSeconds();
        std::vector<double> inputs, detectors;
        inputs.reserve(frames.size());
        detectors.reserve(frames.size());
        std::array<double, 6> groups{};
        double crest = 0, correlation = 0, side = 0;
        for (const auto &f : frames) {
            inputs.push_back(10 * std::log10(f.energy));
            detectors.push_back(10 * std::log10(std::max(f.detectorPower, 1e-24)));
            double total = 0;
            std::array<double, 6> sums{};
            for (std::size_t b = 0; b < spectrumBands; ++b) {
                total += f.bands[b];
                sums[groupFor(bandHz[b])] += f.bands[b];
                c.bandReference[b] += 10 * std::log10(std::max(f.bands[b], 1e-24) / f.energy);
            }
            for (std::size_t g = 0; g < 6; ++g) {
                double value = 10 * std::log10(std::max(sums[g], 1e-24) / std::max(total, 1e-24));
                groups[g] += value;
            }
            crest += db(f.peak / std::sqrt(f.energy));
            correlation += f.cross / std::sqrt(std::max(f.left * f.right, 1e-24));
            side += f.side / std::max(f.energy, 1e-24);
        }
        const double n = double(frames.size());
        for (std::size_t b = 0; b < spectrumBands; ++b)
            c.bandReference[b] = std::clamp(c.bandReference[b] / n, -160., 12.);
        for (std::size_t g = 0; g < 6; ++g) {
            groups[g] /= n;
            c.groupReference[g] = std::clamp(groups[g], -120., 12.);
        }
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
        c.eq = tonalProposal(frames);
        // A fixed predicted power compensation at five macro positions, never an AGC.
        // Replay the actual detector distribution with the same 30/100..600-ms envelope.
        for (int step = 1; step <= 4; ++step) {
            double before = 0, after = 0, reduction = 0, program = 0;
            const double amount = glueAmount(double(step) / 4);
            for (const auto &f : frames) {
                double wanted = std::min(
                    36., BritishGlue::curve(10 * std::log10(std::max(f.detectorPower, 1e-24)), c.threshold));
                program = std::exp(-.1 / .6) * program + (1 - std::exp(-.1 / .6)) * wanted;
                double release = .1 + .5 * std::clamp(program / 4., 0., 1.);
                double coeff = std::exp(-.1 / (wanted > reduction ? .03 : release));
                reduction = coeff * reduction + (1 - coeff) * wanted;
                before += f.energy;
                after += f.energy * gain(-2 * reduction * amount);
            }
            c.makeupCurve[std::size_t(step)] =
                std::clamp(.85 * 10 * std::log10(std::max(before, 1e-24) / std::max(after, 1e-24)), 0., 8.);
        }
        c.makeup = c.makeupCurve[4];
        c.crest = std::clamp(crest / n, 0., 80.);
        c.correlation = std::clamp(correlation / n, -1., 1.);
        c.sideRatio = std::clamp(side / n, 0., 1.);
        c.dynamicRange = c.inputP90 - c.inputP10;
        if (!c.valid()) {
            status = LearnStatus::insufficient;
            return false;
        }
        calibration = c;
        status = LearnStatus::calibrated;
        return true;
    }
};
} // namespace stromfinal
