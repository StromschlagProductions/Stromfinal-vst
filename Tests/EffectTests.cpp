#include "SignalFixture.h"
#include "Test.h"
#include <iomanip>
using namespace stromfinal;
Calibration spectrum(double bump, double slope = -1, bool alternate = false) {
    Learner learner;
    learner.start(false);
    for (int i = 0; i < 120; ++i) {
        Feature f;
        f.energy = .005 * (1 + .3 * std::sin(i * .33));
        f.detectorPower = f.energy;
        f.peak = std::sqrt(f.energy) * 2;
        f.left = f.right = f.cross = f.energy;
        f.session = learner.session;
        f.seconds = .1 * (i + 1);
        for (std::size_t b = 0; b < spectrumBands; ++b) {
            double x = std::log2(bandHz[b] / 330.);
            f.bands[b] =
                f.energy *
                std::pow(10., (-16 + slope * x +
                               (alternate && i % 2 ? -bump : bump) * std::exp(-x * x / (2 * .45 * .45))) /
                                  10);
        }
        learner.accept(f);
    }
    CHECK(learner.finish());
    return learner.calibration;
}
int main() {
    std::cout << std::setprecision(9);
    // A spectral tilt by itself is not a defect; bumps and valleys can be corrected in both directions.
    for (double slope : {-3., -1., 0., 1.})
        for (double x : spectrum(0, slope).eq)
            NEAR(x, 0, 1e-10);
    auto bump = spectrum(10), valley = spectrum(-10), changing = spectrum(10, -1, true);
    CHECK(bump.eq[1] < -1);
    CHECK(valley.eq[1] > 1);
    CHECK(std::abs(changing.eq[1]) < .2);
    // The actual minimum-phase audio transfer must agree with the displayed response.
    for (double rate : {44100., 48000., 96000.})
        for (std::size_t b = 0; b < eqBands; ++b)
            for (double d : {-2., 2.})
                for (double frequency : {80., 330., 1000., 3000., 10000.}) {
                    ToneFilter f;
                    f.prepare(rate, eqHz[b]);
                    f.set(d, eqQ[b], shapeFor(b));
                    double xx = 0, yy = 0;
                    for (int i = 0; i < int(rate * .15); ++i) {
                        double x = .1 * std::sin(2 * pi * frequency * i / rate), y = f.tick(x);
                        if (i > rate * .075) {
                            xx += x * x;
                            yy += y * y;
                        }
                    }
                    NEAR(10 * std::log10(yy / xx), db(f.magnitude(rate, frequency)), .08);
                }
    double reference = -1;
    for (double level : {-35., -25., -18., -12.}) {
        auto input = fixture::music(32, 48000, level);
        auto c = fixture::learn(input);
        CHECK(c.valid() && c.learned);
        auto alternate = fixture::learn(input, 1, 1);
        NEAR(c.threshold, alternate.threshold, 1e-10);
        for (std::size_t i = 0; i < eqBands; ++i)
            NEAR(c.eq[i], alternate.eq[i], 1e-10);
        auto test = fixture::dense(input);
        double last = -1;
        for (double p : {0., .25, .5, .75, 1.}) {
            auto eq = fixture::render(test, bump, p, 0), dyn = fixture::render(test, c, 0, p),
                 both = fixture::render(test, c, p, p);
            CHECK(eq.maxGr == 0);
            CHECK(dyn.maxGr >= last - 1e-8);
            last = dyn.maxGr;
            for (double v : dyn.meanEq)
                CHECK(v == 0);
            NEAR(dyn.meanGr, both.meanGr, 1e-10);
            std::cout << level << "," << p << "," << dyn.meanGr << "," << dyn.maxGr << ","
                      << fixture::matchedDifference(test, eq.output) << "\n";
            if (p == 0)
                CHECK(eq.output.left == test.left && dyn.output.left == test.left);
            if (p == 1) {
                CHECK(dyn.maxGr > 2 && dyn.maxGr < 12);
                if (reference < 0)
                    reference = dyn.meanGr;
                else
                    NEAR(reference, dyn.meanGr, .005);
            }
        }
    }
    // Sparse sources are not filled into a full orchestral spectrum.
    auto narrow = fixture::music(4);
    for (std::size_t i = 0; i < narrow.left.size(); ++i)
        narrow.left[i] = narrow.right[i] = .1 * std::sin(2 * pi * 1000 * i / 48000.);
    for (double v : fixture::learn(narrow).eq)
        CHECK(v == 0);
    auto orchestra = fixture::readRaw(std::string(TEST_FIXTURE_DIR) + "/orchestra-reference.f32");
    ToneFilter perturbL, perturbR;
    perturbL.prepare(48000, 330);
    perturbR.prepare(48000, 330);
    perturbL.set(8, .7, Shape::bell);
    perturbR.set(8, .7, Shape::bell);
    for (std::size_t i = 0; i < orchestra.left.size(); ++i) {
        orchestra.left[i] = perturbL.tick(orchestra.left[i]) * .5;
        orchestra.right[i] = perturbR.tick(orchestra.right[i]) * .5;
    }
    auto known = fixture::learn(orchestra);
    CHECK(known.learned);
    CHECK(known.eq[1] < -1);
    // Turning EQ off is exact even after an active curve has built filter history.
    auto e = std::make_unique<Engine>();
    e->prepare(48000, 1, 0);
    Target t;
    t.calibration = bump;
    t.revision = 9;
    e->targets.push(t);
    double l[512], r[512];
    double *channels[]{l, r};
    for (int j = 0; j < 800; ++j) {
        if (j == 100)
            e->setParameters(0, 0, 0, false);
        for (int i = 0; i < 512; ++i)
            l[i] = r[i] = .1 * std::sin((j * 512 + i) * .04);
        e->process(channels, 2, 512);
        if (j > 700)
            for (int i = 0; i < 512; ++i)
                CHECK(l[i] == .1 * std::sin((j * 512 + i) * .04));
    }
    std::cout << "SUCCESS effect " << checks
              << " checks; independent real EQ/dynamics, no spectral tilt target, level invariance and "
                 "audible-candidate range (no preference claim)\n";
}
