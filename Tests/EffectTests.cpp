#include "SignalFixture.h"
#include "Test.h"
#include <iomanip>
int main() {
    using namespace stromfinal;
    std::cout << std::setprecision(8);
    double referenceGr = -1, referenceDifference = -999;
    std::cout << "input_rms_dbfs,input_p70,detector_p70,threshold,work_gain_db,enhance_percent,warmth_"
                 "percent,gr_db,matched_difference_db\n";
    for (double level : {-35., -25., -18., -12.}) {
        auto input = fixture::music(32, 48000, level);
        double peak = 0;
        for (double v : input.left)
            peak = std::max(peak, std::abs(v));
        CHECK(peak < 1);
        auto c = fixture::learn(input);
        CHECK(c.learned && c.valid());
        NEAR(c.threshold, std::max(c.detectorP70 - 7., c.detectorP90 - 9.), 1e-10);
        NEAR(c.workGainDb, -12 - std::max(c.inputP70, c.inputP90 - 4.), 1e-10);
        auto alternate = fixture::learn(input, 1, 1);
        NEAR(alternate.threshold, c.threshold, 1e-10);
        NEAR(alternate.workGainDb, c.workGainDb, 1e-10);
        auto test = fixture::dense(input);
        for (int mode = 0; mode < 2; ++mode) {
            double previous = -200;
            for (double percent : {0., 25., 50., 75., 100.}) {
                double e = mode == 0 ? percent / 100 : 0, w = mode == 1 ? percent / 100 : 0;
                auto result = fixture::render(test, c, e, w);
                double difference = fixture::matchedDifference(test, result.output);
                std::cout << level << "," << c.inputP70 << "," << c.detectorP70 << "," << c.threshold << ","
                          << c.workGainDb << "," << e * 100 << "," << w * 100 << "," << result.meanGr << ","
                          << difference << "\n";
                if (percent == 0) {
                    for (std::size_t i = 0; i < test.left.size(); ++i)
                        CHECK(test.left[i] == result.output.left[i]);
                } else {
                    CHECK(difference > previous);
                    CHECK(difference > -65);
                }
                if (percent == 50) {
                    if (mode == 0) {
                        CHECK(result.meanGr >= 1 && result.meanGr <= 3.5);
                        CHECK(difference > -28);
                        if (referenceGr < 0)
                            referenceGr = result.meanGr;
                        else
                            NEAR(result.meanGr, referenceGr, 0.02);
                    } else
                        CHECK(difference > -36);
                }
                if (percent == 100) {
                    CHECK(difference > -24);
                    if (mode == 0) {
                        CHECK(result.meanGr > 4);
                        if (referenceDifference == -999)
                            referenceDifference = difference;
                        else
                            NEAR(difference, referenceDifference, 0.03);
                    }
                }
                previous = difference;
            }
        }
        if (level == -35)
            CHECK(c.threshold < -35);
    }
    // A useful factory character must exist before learning at normal studio levels.
    for (double level : {-25., -18.}) {
        auto input = fixture::dense(fixture::music(32, 48000, level));
        auto enhance = fixture::render(input, Calibration{}, 1, 0);
        auto warmth = fixture::render(input, Calibration{}, 0, 1);
        CHECK(fixture::matchedDifference(input, enhance.output) > -28);
        CHECK(fixture::matchedDifference(input, warmth.output) > -32);
    }
    // Minimum-phase low/high shelves and bell measurements, including boosts.
    for (auto shape : {Shape::lowShelf, Shape::bell, Shape::highShelf})
        for (double d : {-4., -2., 0., 2., 4.})
            for (double frequency : {35., 110., 500., 1000., 5000., 15000.}) {
                ToneFilter filter;
                filter.prepare(48000, 1000);
                filter.set(d, 0.70710678, shape);
                double in = 0, out = 0;
                for (int i = 0; i < 24000; ++i) {
                    double x = 0.1 * std::sin(2 * pi * frequency * i / 48000), y = filter.tick(x);
                    if (i > 12000) {
                        in += x * x;
                        out += y * y;
                    }
                    CHECK(std::isfinite(y));
                }
                NEAR(10 * std::log10(out / in), db(filter.magnitude(48000, frequency)), 0.03);
            }
    std::cout << "SUCCESS effect " << checks
              << " checks; substantial matched differences, 4 levels, macro grids, shelf response\n";
}
