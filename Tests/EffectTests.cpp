#include "SignalFixture.h"
#include "Test.h"
#include <iomanip>
int main() {
    using namespace stromfinal;
    std::cout << std::setprecision(9);
    double referenceGr = -1, referenceWarm = -999;
    for (double level : {-35., -25., -18., -12.}) {
        auto input = fixture::music(32, 48000, level);
        auto c = fixture::learn(input);
        CHECK(c.learned && c.valid());
        for (double v : c.eq)
            CHECK(v == 0);
        NEAR(c.threshold, std::clamp(c.detectorP90 - 1., -95., 0.), 1e-10);
        NEAR(c.workGainDb, -16 - std::max(c.bodyP90, c.inputP90 - 18.), 1e-10);
        auto alternate = fixture::learn(input, 1, 1);
        NEAR(alternate.threshold, c.threshold, 1e-10);
        NEAR(alternate.workGainDb, c.workGainDb, 1e-10);
        auto test = fixture::dense(input);
        for (int mode = 0; mode < 2; ++mode)
            for (double p : {0., .25, .5, .75, 1.}) {
                double e = mode ? 0 : p, w = mode ? p : 0;
                auto result = fixture::render(test, c, e, w);
                double difference = fixture::matchedDifference(test, result.output);
                std::cout << level << "," << e << "," << w << "," << result.meanGr << "," << result.maxGr
                          << "," << difference << "\n";
                CHECK(std::isfinite(difference));
                CHECK(result.maxGr <= 3 * e + 1e-9);
                for (double eq : result.meanEq)
                    CHECK(eq == 0);
                if (p == 0)
                    for (std::size_t i = 0; i < test.left.size(); ++i) {
                        CHECK(test.left[i] == result.output.left[i]);
                        CHECK(test.right[i] == result.output.right[i]);
                    }
                if (p == 1 && mode == 0) {
                    if (referenceGr < 0)
                        referenceGr = result.meanGr;
                    else
                        NEAR(referenceGr, result.meanGr, .005);
                    CHECK(result.meanGr < 1.5);
                }
                if (p == 1 && mode == 1) {
                    CHECK(difference > -45);
                    if (referenceWarm == -999)
                        referenceWarm = difference;
                    else
                        NEAR(referenceWarm, difference, .001);
                }
            }
    }
    // A stable, narrow-band source is not classified as a spectral defect.
    auto steady = fixture::music(12);
    for (std::size_t i = 0; i < steady.left.size(); ++i)
        steady.left[i] = steady.right[i] = .1 * std::sin(2 * pi * 1000 * i / steady.rate);
    auto c = fixture::learn(steady);
    CHECK(c.learned);
    for (double v : c.eq)
        CHECK(v == 0);
    auto rendered = fixture::render(steady, c, 1, 0);
    CHECK(fixture::matchedDifference(steady, rendered.output) < -45);
    // Instrumentation changes do not create any automatic static or dynamic EQ.
    for (double frequency : {110., 330., 1000., 3000., 8000.}) {
        auto signal = steady;
        for (std::size_t i = 0; i < signal.left.size(); ++i)
            signal.left[i] = signal.right[i] = .1 * std::sin(2 * pi * frequency * i / signal.rate);
        auto learned = fixture::learn(signal);
        CHECK(learned.learned);
        for (double v : learned.eq)
            CHECK(v == 0);
    }
    // Zero colour is exact independently of the compressor and filter history.
    WarmthBody body;
    WarmColour colour;
    body.prepare(48000);
    colour.prepare(48000);
    for (int i = 0; i < 48000; ++i) {
        double x = .2 * std::sin(i * .1), b = body.tick(x);
        double y = colour.tick(x, b, i < 24000 ? 1 : 0, 4);
        if (i >= 24000)
            CHECK(y == x);
    }
    std::cout << "SUCCESS effect " << checks
              << " checks; neutral EQ, bounded GR, work-level invariance and optional colour (no minimum "
                 "ENHANCE effect required)\n";
}
