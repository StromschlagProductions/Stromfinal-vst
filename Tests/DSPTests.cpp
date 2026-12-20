#include "Dsp.h"
#include "Learn.h"
#include "Test.h"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <new>
#include <random>
static bool watch = false;
static unsigned allocations = 0;
void *operator new(std::size_t n) {
    if (watch)
        ++allocations;
    if (void *p = std::malloc(n ? n : 1))
        return p;
    throw std::bad_alloc();
}
void *operator new[](std::size_t n) {
    return ::operator new(n);
}
void operator delete(void *p) noexcept {
    std::free(p);
}
void operator delete[](void *p) noexcept {
    std::free(p);
}
void operator delete(void *p, std::size_t) noexcept {
    std::free(p);
}
void operator delete[](void *p, std::size_t) noexcept {
    std::free(p);
}
using namespace stromfinal;
template <class T> void neutral() {
    for (double sr : {32000., 44100., 48000., 88200., 96000., 192000.})
        for (int block : {1, 7, 64, 512, 1024})
            for (int channels : {1, 2}) {
                Engine e;
                e.prepare(sr, 0, 0, 0);
                std::array<T, 1024> l{}, r{}, old{};
                std::mt19937 rng(37);
                for (int n = 0; n < 3; ++n) {
                    for (int i = 0; i < block; ++i)
                        old[std::size_t(i)] = l[std::size_t(i)] = r[std::size_t(i)] =
                            T(double(int(rng() % 10000) - 5000) / 6000);
                    T *p[]{l.data(), r.data()};
                    watch = true;
                    e.process(p, channels, block);
                    watch = false;
                    for (int i = 0; i < block; ++i) {
                        CHECK(l[std::size_t(i)] == old[std::size_t(i)]);
                        if (channels == 2)
                            CHECK(r[std::size_t(i)] == old[std::size_t(i)]);
                    }
                }
            }
}
Feature fixture(unsigned session, double seconds, double level = 0.1) {
    Feature f;
    f.session = session;
    f.seconds = seconds;
    f.energy = level * level;
    f.left = f.right = f.energy;
    f.cross = f.energy * 0.7;
    f.side = f.energy * 0.15;
    f.peak = level * 2;
    f.inputEnergy = f.outputEnergy = f.energy;
    f.detectorPower = f.energy * 0.7;
    for (std::size_t b = 0; b < spectrumBands; ++b)
        f.bands[b] = f.energy * gain(-12 - double(b) * 2);
    return f;
}
int main() {
    neutral<float>();
    neutral<double>();
    CHECK(allocations == 0);
    std::cout
        << "PASS exact neutral float/double; mono/stereo; six rates; five block sizes; no allocations\n";
    for (bool bypass : {false, true}) {
        Engine e;
        e.prepare(48000, 0.5, 0.2, 0, bypass);
        float l[64]{}, r[64]{};
        l[0] = r[0] = 0.5f;
        float *p[]{l, r};
        e.process(p, 2, 64);
        CHECK(std::abs(l[0]) > 0.49f);
        if (bypass) {
            CHECK(l[0] == 0.5f);
            for (int i = 1; i < 64; ++i)
                CHECK(l[i] == 0);
        }
    }
    std::cout << "PASS impulse begins on sample zero; bypass exact\n";
    for (double sr : {44100., 48000., 96000.})
        for (double d : {-1.5, -0.5, 0., 0.5, 1.5})
            for (double hz : {40., 110., 380., 1000., 3200., 9500., 18000.}) {
                SVF f;
                f.prepare(sr, 380, 0.7);
                f.bell(d, 0.7);
                double in = 0, out = 0;
                for (int i = 0; i < int(sr * 0.3); ++i) {
                    double x = 0.1 * std::sin(2 * pi * hz * i / sr), y = f.process(x);
                    if (i > int(sr * 0.15)) {
                        in += x * x;
                        out += y * y;
                    }
                    CHECK(std::isfinite(y));
                }
                NEAR(10 * std::log10(out / in), db(f.magnitude(sr, hz)), 0.035);
            }
    std::cout << "PASS SVF frequency response and stable bounded coefficients\n";
    double previous = 0;
    for (double input = -60; input <= 12; input += 0.01) {
        double gr = BritishGlue::curve(input, -18);
        CHECK(gr >= previous - 1e-8);
        previous = gr;
    }
    NEAR(BritishGlue::curve(-21, -18), 0, 1e-12);
    NEAR(BritishGlue::curve(-15, -18), 1.5, 1e-12);
    NEAR(BritishGlue::curve(-6, -18), 6, 1e-12);
    BritishGlue g;
    g.prepare(48000);
    double early = 0, late = 0;
    for (int i = 0; i < 96000; ++i) {
        double x = 0.65 * std::sin(2 * pi * 1000 * i / 48000);
        g.tick(x, x, -18, 1);
        if (i == 480)
            early = g.gr();
        if (i == 95999)
            late = g.gr();
    }
    CHECK(early < late);
    CHECK(late > 5 && late < 8);
    double before = g.gr();
    for (int i = 0; i < 24000; ++i)
        g.tick(0, 0, -18, 1);
    CHECK(g.gr() < before && g.gr() > 0);
    std::cout << "PASS 2:1 curve, soft knee, attack and programme release\n";
    {
        Engine e;
        e.prepare(48000, 0, 0.7);
        double l[512]{}, r[512]{};
        double *p[]{l, r};
        for (int b = 0; b < 100; ++b) {
            for (int i = 0; i < 512; ++i) {
                l[i] = 0.3 * std::sin((b * 512 + i) * 0.07);
                r[i] = -l[i];
            }
            e.process(p, 2, 512);
            for (int i = 0; i < 512; ++i)
                NEAR(l[i], -r[i], 1e-12);
        }
        CHECK(e.reduction() > 0);
    }
    std::cout << "PASS exact linked antiphase symmetry / mono integrity\n";
    {
        Engine e;
        e.prepare(48000, 0, 0, 0);
        double l[64], r[64];
        double *p[]{l, r};
        double last = 0.15, maxJump = 0;
        for (int b = 0; b < 200; ++b) {
            e.setParameters(b > 10 ? 1 : 0, b > 10 ? 1 : 0, b > 10 ? 24 : 0, b > 80);
            for (int i = 0; i < 64; ++i)
                l[i] = r[i] = 0.15;
            e.process(p, 2, 64);
            for (int i = 0; i < 64; ++i) {
                CHECK(std::isfinite(l[i]));
                maxJump = std::max(maxJump, std::abs(l[i] - last));
                last = l[i];
            }
        }
        CHECK(maxJump < 0.04);
    }
    {
        Engine e;
        e.prepare(44100);
        double l[64]{}, r[64]{};
        double *p[]{l, r};
        for (int b = 0; b < 100; ++b) {
            e.process(p, 2, 64);
            for (double v : l)
                CHECK(v == 0);
        }
        l[0] = std::numeric_limits<double>::quiet_NaN();
        r[0] = std::numeric_limits<double>::infinity();
        e.process(p, 2, 64);
        for (double v : l)
            CHECK(std::isfinite(v));
    }
    std::cout << "PASS smoothing, silence and nonfinite recovery\n";
    Learner learner;
    learner.start(false);
    for (int i = 0; i < 300; ++i)
        learner.accept(fixture(learner.session, (i + 1) * 0.1, i < 100 ? 0.015 : (i < 200 ? 0.08 : 0.3)));
    if (learner.isActive())
        CHECK(learner.finish());
    CHECK(learner.status == LearnStatus::calibrated);
    CHECK(learner.calibration.valid());
    CHECK(learner.calibration.dynamicRange > 20);
    CHECK(learner.calibration.threshold >= -95);
    auto saved = learner.calibration;
    learner.start(false);
    for (int i = 0; i < 10; ++i)
        learner.accept(fixture(learner.session, (i + 1) * 0.1));
    CHECK(!learner.finish());
    CHECK(learner.status == LearnStatus::insufficient);
    NEAR(learner.calibration.threshold, saved.threshold, 0);
    learner.start(false);
    for (int i = 0; i < 300; ++i) {
        auto f = fixture(learner.session, (i + 1) * 0.1);
        f.clipped = 1;
        learner.accept(f);
    }
    if (learner.isActive())
        CHECK(!learner.finish());
    CHECK(learner.status == LearnStatus::clipped);
    NEAR(learner.calibration.threshold, saved.threshold, 0);
    learner.start(false);
    for (int i = 0; i < 601; ++i) {
        auto f = fixture(learner.session, (i + 1) * 0.1, 0);
        learner.accept(f);
    }
    CHECK(learner.status == LearnStatus::insufficient);
    learner.start(false);
    learner.cancel();
    CHECK(learner.status == LearnStatus::cancelled);
    NEAR(learner.calibration.threshold, saved.threshold, 0);
    learner.reset();
    CHECK(!learner.calibration.learned);
    learner.start(false);
    for (int i = 0; i < 100; ++i)
        learner.accept(fixture(learner.session, (i + 1) * 0.1));
    CHECK(learner.finish());
    CHECK(learner.calibration.valid());
    for (auto q : learner.calibration.eq) {
        CHECK(q == 0);
    }
    Learner startup;
    startup.start(true, true);
    for (int i = 0; i < 700; ++i)
        startup.accept(fixture(startup.session, .1 * (i + 1), 0));
    CHECK(startup.isActive());
    for (int i = 700; i < 820; ++i)
        startup.accept(fixture(startup.session, .1 * (i + 1), .1));
    CHECK(startup.calibration.learned && startup.calibration.automatic);
    Calibration bad;
    bad.eq[0] = 5;
    CHECK(!bad.valid());
    bad = {};
    bad.threshold = std::numeric_limits<double>::quiet_NaN();
    CHECK(!bad.valid());
    std::cout << "PASS learn statistics, short/silent/clipped/cancel/reset, calibration bounds\n";
    {
        Engine e;
        Learner learner;
        e.prepare(48000, 0.5, 0.2);
        learner.start(false);
        Target t;
        t.learning = true;
        t.session = learner.session;
        t.revision = 1;
        CHECK(e.targets.push(t));
        double l[512]{}, r[512]{};
        double *p[]{l, r};
        for (int block = 0; block < 2814; ++block) {
            for (int i = 0; i < 512; ++i) {
                double time = double(block * 512 + i) / 48000,
                       amp = time < 10 ? 0.02 : (time < 20 ? 0.1 : 0.28);
                l[i] = amp * (std::sin(2 * pi * 110 * time) + 0.4 * std::sin(2 * pi * 831 * time) +
                              0.2 * std::sin(2 * pi * 3400 * time));
                r[i] = l[i] * 0.8;
            }
            watch = true;
            e.process(p, 2, 512);
            watch = false;
            Feature f;
            while (e.features.pop(f))
                learner.accept(f);
        }
        if (learner.isActive())
            CHECK(learner.finish());
        CHECK(learner.status == LearnStatus::calibrated);
        CHECK(learner.calibration.valid());
        CHECK(learner.calibration.dynamicRange > 20);
        CHECK(allocations == 0);
    }
    std::cout << "PASS end-to-end 30s learning from generated audio, including quiet/medium/loud sections\n";
    {
        Engine small, large;
        small.prepare(48000, 0.72, 0.4);
        large.prepare(48000, 0.72, 0.4);
        double l[512], r[512], x[512], y[512];
        double *p[]{l, r};
        double *q[]{x, y};
        for (int b = 0; b < 20; ++b) {
            for (int i = 0; i < 512; ++i)
                l[i] = r[i] = x[i] = y[i] = 0.3 * std::sin((b * 512 + i) * 0.03);
            large.process(p, 2, 512);
            for (int i = 0; i < 512; ++i) {
                double *one[]{x + i, y + i};
                small.process(one, 2, 1);
            }
            for (int i = 0; i < 512; ++i) {
                NEAR(l[i], x[i], 1e-14);
                NEAR(r[i], y[i], 1e-14);
            }
        }
    }
    std::cout << "PASS block partition invariance (1 vs 512 samples)\n";
    {
        Queue<int, 4> q;
        CHECK(q.push(1));
        CHECK(q.push(2));
        CHECK(q.push(3));
        CHECK(!q.push(4));
        int v;
        CHECK(q.pop(v) && v == 1);
        CHECK(q.pop(v) && v == 2);
        CHECK(q.pop(v) && v == 3);
        CHECK(!q.pop(v));
    }
    {
        Engine e;
        e.prepare(48000, 1, 1);
        std::array<double, 512> l{}, r{};
        double *p[]{l.data(), r.data()};
        std::mt19937 random(17);
        auto start = std::chrono::steady_clock::now();
        for (int b = 0; b < 940; ++b) {
            for (int i = 0; i < 512; ++i)
                l[std::size_t(i)] = r[std::size_t(i)] = double(int(random() % 1000) - 500) / 1000;
            e.process(p, 2, 512);
        }
        double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        std::cout << "BENCHMARK stereo 48k / 512: " << seconds / 10.0267 * 100
                  << " % of one core (includes signal generation)\n";
    }
    std::cout << "SUCCESS " << checks << " checks\n";
}
