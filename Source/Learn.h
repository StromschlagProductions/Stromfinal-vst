#pragma once
#include "Dsp.h"
#include <vector>
namespace stromfinal {
enum class LearnStatus { ready, learning, calibrated, insufficient, clipped, cancelled, relearn };
class Learner {
    std::vector<Feature> frames;
    double elapsed = 0;
    unsigned clipped = 0, invalid = 0;
    bool active = false;

  public:
    Calibration calibration{};
    LearnStatus status = LearnStatus::ready;
    unsigned session = 0;
    void start() {
        frames.clear();
        frames.reserve(610);
        elapsed = 0;
        clipped = invalid = 0;
        active = true;
        ++session;
        status = LearnStatus::learning;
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
    double progress() const noexcept { return std::min(1., double(frames.size()) / 450.); }
    double validSeconds() const noexcept { return double(frames.size()) * 0.1; }
    bool accept(const Feature &f) {
        if (!active || f.session != session)
            return false;
        elapsed = f.seconds;
        clipped += f.clipped;
        invalid += f.invalid;
        double bands = 0;
        for (double v : f.bands)
            bands += v;
        if (f.energy > 1e-10 && f.detectorPower > 1e-12 && bands > f.energy * 0.001 && f.invalid == 0 &&
            frames.size() < 610)
            frames.push_back(f);
        if (frames.size() >= 450 || elapsed >= 60)
            return finish();
        return false;
    }
    bool finish() {
        if (!active)
            return false;
        active = false;
        if (frames.size() < 100 || invalid) {
            status = LearnStatus::insufficient;
            return false;
        }
        if (clipped) {
            status = LearnStatus::clipped;
            return false;
        }
        Calibration c;
        c.learned = true;
        c.validSeconds = validSeconds();
        std::vector<double> inputs, detectors, bodies;
        inputs.reserve(frames.size());
        detectors.reserve(frames.size());
        bodies.reserve(frames.size());
        std::array<double, 6> groups{};
        double crest = 0, correlation = 0, side = 0;
        for (const auto &f : frames) {
            bodies.push_back(10 * std::log10(std::max(f.warmthEnergy, 1e-12)));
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
        std::sort(bodies.begin(), bodies.end());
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
        c.bodyP10 = quantile(bodies, .1);
        c.bodyP50 = quantile(bodies, .5);
        c.bodyP70 = quantile(bodies, .7);
        c.bodyP90 = quantile(bodies, .9);
        c.threshold = std::clamp(c.detectorP90 - 1., -95., 0.);
        c.workGainDb = std::clamp(-16. - std::max(c.bodyP90, c.inputP90 - 18.), -24., 72.);
        // Spectrum describes instrumentation; it does not prove a tonal defect.
        c.eq.fill(0);
        double before = 0, after = 0;
        for (const auto &f : frames) {
            double reduction =
                std::min(3.0 / .65,
                         BritishGlue::curve(10 * std::log10(std::max(f.detectorPower, 1e-24)), c.threshold)) *
                glueAmount(1);
            before += f.energy;
            after += f.energy * gain(-2 * reduction);
        }
        c.makeup =
            std::clamp(.75 * 10 * std::log10(std::max(before, 1e-24) / std::max(after, 1e-24)), 0., .8);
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
