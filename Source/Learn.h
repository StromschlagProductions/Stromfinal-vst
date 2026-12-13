#pragma once
#include "Dsp.h"
#include <string>
#include <vector>
namespace stromfinal {
enum class LearnStatus { ready, learning, calibrated, insufficient, clipped, cancelled };
// This object is used only by the non-audio analysis thread / state lock.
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
    double progress() const noexcept { return std::min(1., double(frames.size()) / 300.); }
    double validSeconds() const noexcept { return double(frames.size()) * 0.1; }
    bool accept(const Feature &f) {
        if (!active || f.session != session)
            return false;
        elapsed = f.seconds;
        clipped += f.clipped;
        invalid += f.invalid;
        double bandEnergy = 0;
        for (double b : f.bands)
            bandEnergy += b;
        // Reject DC/subsonic-only material and invalid windows; do not infer direct/reverb separation.
        if (f.energy > 1e-9 && bandEnergy > f.energy * 0.002 && f.invalid == 0 && frames.size() < 610)
            frames.push_back(f);
        if (frames.size() >= 300 || elapsed >= 60)
            return finish();
        return false;
    }
    bool finish() {
        if (!active)
            return false;
        active = false;
        if (frames.size() < 100 || invalid > 0) {
            status = LearnStatus::insufficient;
            return false;
        }
        // Any 100-ms frame containing clipping makes the take unsuitable.
        if (clipped > 0) {
            status = LearnStatus::clipped;
            return false;
        }
        auto ordered = frames;
        std::sort(ordered.begin(), ordered.end(), [](auto &a, auto &b) { return a.energy < b.energy; });
        Calibration c;
        c.learned = true;
        c.validSeconds = validSeconds();
        std::array<double, 6> mean{}, variance{};
        double crest = 0, corr = 0, side = 0;
        // Equal occupancy quantiles in log domain: a loud section cannot dominate by energy.
        for (const auto &f : ordered) {
            for (std::size_t j = 0; j < 6; ++j) {
                double v = 10 * std::log10(std::max(f.bands[j], 1e-24) / f.energy);
                mean[j] += v;
                variance[j] += v * v;
            }
            crest += db(f.peak / std::sqrt(f.energy));
            corr += f.cross / std::sqrt(std::max(f.left * f.right, 1e-24));
            side += f.side / std::max(f.energy, 1e-24);
        }
        for (std::size_t j = 0; j < 6; ++j) {
            mean[j] /= double(ordered.size());
            variance[j] = std::sqrt(std::max(0., variance[j] / double(ordered.size()) - mean[j] * mean[j]));
            c.bandReference[j] = std::clamp(mean[j], -120., 12.);
        }
        // Broad heuristic envelope, not an empirically learned orchestral target.
        // Cuts only, absent bands stay absent; large natural variation reduces correction.
        constexpr std::array<double, 4> upper{-5., -6., -9., -13.};
        constexpr std::array<int, 4> source{0, 1, 3, 4};
        for (std::size_t j = 0; j < 4; ++j) {
            auto b = std::size_t(source[j]);
            double confidence = 1 / (1 + variance[b] / 5);
            c.eq[j] = -std::clamp((mean[b] - upper[j]) * 0.22, 0., 1.5) * confidence;
        }
        double middle = 10 * std::log10(ordered[ordered.size() / 2].energy),
               loud = 10 * std::log10(ordered[ordered.size() * 4 / 5].energy);
        c.threshold = std::clamp(std::max(middle + 3, loud - 2), -30., -10.);
        c.makeup = 0.45;
        c.crest = std::clamp(crest / double(ordered.size()), 0., 80.);
        c.correlation = std::clamp(corr / double(ordered.size()), -1., 1.);
        c.sideRatio = std::clamp(side / double(ordered.size()), 0., 1.);
        c.dynamicRange =
            10 * std::log10(ordered[ordered.size() * 9 / 10].energy / ordered[ordered.size() / 10].energy);
        c.match = 0;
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
