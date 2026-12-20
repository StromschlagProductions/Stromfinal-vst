// Material-relative, conservative tonal proposal. Not a classifier of musical quality.
#pragma once
#include "Dsp.h"
#include <vector>
namespace stromfinal {
inline double median(std::vector<double> values) {
    if (values.empty())
        return 0;
    auto i = values.begin() + std::ptrdiff_t(values.size() / 2);
    std::nth_element(values.begin(), i, values.end());
    return *i;
}
inline std::array<double, eqBands> tonalProposal(const std::vector<Feature> &frames) {
    std::array<double, eqBands> result{};
    std::vector<double> energies;
    for (const auto &f : frames)
        energies.push_back(f.energy);
    const double split = median(energies);
    for (std::size_t g = 0; g < eqBands; ++g) {
        std::array<std::vector<double>, 2> contrast, support;
        for (const auto &f : frames) {
            std::array<double, spectrumBands> spectrum{};
            double largest = -160, filterPower = 0, largestPower = 0;
            for (std::size_t b = 0; b < spectrumBands; ++b) {
                spectrum[b] = 10 * std::log10(std::max(f.bands[b], 1e-24) / std::max(f.energy, 1e-24));
                largest = std::max(largest, spectrum[b]);
                filterPower += f.bands[b];
                largestPower = std::max(largestPower, f.bands[b]);
            }
            // Avoid "filling in" the missing spectrum of a solo/narrow-band source.
            int occupied = 0;
            for (auto v : spectrum)
                if (v > largest - 24)
                    ++occupied;
            if (occupied < 18 || largestPower > .28 * filterPower)
                continue;
            double sx = 0, sy = 0, sxx = 0, sxy = 0, n = 0, centre = 0, cn = 0;
            for (std::size_t b = 0; b < spectrumBands; ++b) {
                double x = std::log2(bandHz[b] / eqHz[g]);
                if (std::abs(x) >= .75 && std::abs(x) <= 1.8) {
                    sx += x;
                    sy += spectrum[b];
                    sxx += x * x;
                    sxy += x * spectrum[b];
                    ++n;
                }
                if (std::abs(x) <= .38) {
                    centre += spectrum[b];
                    ++cn;
                }
            }
            if (n < 5 || cn < 2 || n * sxx - sx * sx < .5)
                continue;
            const double slope = (n * sxy - sx * sy) / (n * sxx - sx * sx);
            const double intercept = (sy - slope * sx) / n;
            auto k = f.energy <= split ? 0u : 1u;
            contrast[k].push_back(centre / cn - intercept);
            support[k].push_back(centre / cn);
        }
        // Both intensity populations must support the same correction. No loudness weighting.
        if (contrast[0].size() < 10 || contrast[1].size() < 10)
            continue;
        double lo = median(contrast[0]), hi = median(contrast[1]);
        if (lo * hi <= 0)
            continue;
        double residual = std::copysign(std::min(std::abs(lo), std::abs(hi)), lo);
        std::vector<double> all = contrast[0];
        all.insert(all.end(), contrast[1].begin(), contrast[1].end());
        int agree = 0;
        for (double v : all)
            if (v * residual > 0)
                ++agree;
        if (double(agree) / double(all.size()) < .75)
            continue;
        const bool shelf = g == 0 || g == eqBands - 1;
        const double tolerance = shelf ? 6.0 : 2.0;
        double excess = std::max(0., std::abs(residual) - tolerance);
        double correction = -std::copysign(std::min(shelf ? 1.5 : 2.5, .55 * excess), residual);
        // Boosts need actual energy; never reconstruct an absent instrument or air band.
        if (correction > 0 && std::min(median(support[0]), median(support[1])) < -28)
            correction = 0;
        result[g] = correction;
    }
    // Bound the composed curve, not just individual filter gains.
    std::array<ToneFilter, eqBands> filters;
    for (std::size_t g = 0; g < eqBands; ++g) {
        filters[g].prepare(48000, eqHz[g]);
        filters[g].set(result[g], eqQ[g], shapeFor(g));
    }
    double maximum = 0;
    for (int i = 0; i < 128; ++i) {
        double f = 25 * std::pow(18000. / 25, double(i) / 127), m = 1;
        for (const auto &filter : filters)
            m *= filter.magnitude(48000, f);
        maximum = std::max(maximum, std::abs(db(m)));
    }
    if (maximum > 3.5)
        for (auto &v : result)
            v *= 3.5 / maximum;
    return result;
}
} // namespace stromfinal
