// Behaviour introduced with Stromfinal 1.1.
#include "SignalFixture.h"
#include "Test.h"
#include "fixtures/v10/Dsp10.h"
#include <random>
using namespace stromfinal;
namespace {
Feature frame(unsigned session, double seconds, const Bands &shape, double levelDb, double detectorDb = 0) {
    Feature f;
    f.session = session;
    f.seconds = seconds;
    f.energy = std::pow(10., levelDb / 10);
    f.left = f.right = f.cross = f.energy;
    f.detectorPower = f.energy * std::pow(10., detectorDb / 10);
    f.detectorPeak = f.detectorPower * 1.8;
    f.peak = std::sqrt(f.energy) * 3;
    for (std::size_t b = 0; b < spectrumBands; ++b)
        f.bands[b] = f.energy * std::pow(10., (shape[b] - 12) / 10);
    return f;
}
Calibration learn(const Bands &shape, Style style, double level = -20) {
    Learner l;
    l.style = style;
    l.start(false);
    for (int i = 0; i < 120; ++i)
        l.accept(frame(l.session, .1 * (i + 1), shape, level + std::sin(i * .4)));
    CHECK(l.finish());
    return l.calibration;
}
double shelf(double f, double hz, double d) {
    return d / (1 + std::pow(hz / f, 4));
}
} // namespace
int main() {
    // 1. Material inside a style's range is left alone; typical faults are found and corrected in the right
    //    direction with an audible amount, whatever the level.
    for (int s = 1; s < styleCount; ++s) {
        const auto target = targetFor(Style(s));
        for (double level : {-40., -20., -10.}) {
            for (double x : learn(target, Style(s), level).eq)
                CHECK(x == 0);
            for (std::size_t g = 1; g + 1 < eqBands; ++g)
                for (double fault : {-6., 6.}) {
                    auto shape = target;
                    for (std::size_t b = 0; b < spectrumBands; ++b) {
                        const double x = std::log2(bandHz[b] / eqHz[g]);
                        shape[b] += fault * std::exp(-x * x / .7);
                    }
                    const auto c = learn(shape, Style(s), level);
                    CHECK(c.valid());
                    CHECK(-composedDb(c.eq, 1, eqHz[g]) * (fault > 0 ? 1 : -1) > 2.5);
                }
            for (double fault : {-7., 7.}) {
                auto dull = target, bass = target;
                for (std::size_t b = 0; b < spectrumBands; ++b) {
                    dull[b] += shelf(bandHz[b], 5000, fault);
                    bass[b] += fault > 0 ? fault - shelf(bandHz[b], 130, fault) : 0;
                }
                const double sign = fault > 0 ? 1 : -1;
                CHECK(-composedDb(learn(dull, Style(s), level).eq, 1, 9000) * sign > 2);
                if (fault > 0)
                    CHECK(-composedDb(learn(bass, Style(s), level).eq, 1, 60) > 2);
            }
        }
    }
    // 2. A missing register is not invented and the correction stays bounded for arbitrary spectra.
    {
        auto noBass = targetFor(Style::orchestral);
        for (std::size_t b = 0; b < spectrumBands; ++b)
            if (bandHz[b] < 150)
                noBass[b] -= 25;
        CHECK(composedDb(learn(noBass, Style::orchestral).eq, 1, 60) < 1.5);
        std::mt19937 rng(3);
        std::uniform_real_distribution<double> wild(-40, 10);
        for (int i = 0; i < 300; ++i) {
            Bands shape{};
            for (auto &v : shape)
                v = wild(rng);
            const auto plan = planFor(shape, Style(1 + i % 5));
            for (double hz = 25; hz < 19000; hz *= 1.2)
                CHECK(std::abs(composedDb(plan.eq, 1, hz)) < 8.5);
            for (double t : plan.trim)
                CHECK(std::abs(t) <= 4);
        }
    }
    // 3. Room noise before the music must not become the reference.
    {
        const auto target = targetFor(Style::orchestral);
        for (double noise : {-90., -70., -55., -47.}) {
            Learner l, clean;
            l.start(true, true);
            clean.start(true, true);
            for (int i = 0; i < 150; ++i)
                l.accept(frame(l.session, 0, target, noise));
            for (int i = 0; i < 700; ++i) {
                l.accept(frame(l.session, 0, target, -18 + 3 * std::sin(i * .2)));
                clean.accept(frame(clean.session, 0, target, -18 + 3 * std::sin(i * .2)));
            }
            CHECK(l.status == LearnStatus::calibrated && !l.isActive());
            NEAR(l.calibration.threshold, clean.calibration.threshold, 1.5);
        }
        // A quiet introduction is corrected while the automatic analysis hears more of the piece.
        Learner intro;
        intro.start(true, true);
        for (int i = 0; i < 80; ++i)
            intro.accept(frame(intro.session, 0, target, -38));
        CHECK(intro.calibration.learned && intro.isActive());
        const double early = intro.calibration.threshold;
        for (int i = 0; i < 520; ++i)
            intro.accept(frame(intro.session, 0, target, -18));
        CHECK(!intro.isActive() && intro.calibration.threshold > early + 15);
    }
    // 4. Changing STYLE uses the learned spectrum, returns exactly, and never touches the compressor.
    {
        Learner l;
        l.start(false);
        for (int i = 0; i < 120; ++i)
            l.accept(frame(l.session, .1 * (i + 1), targetFor(Style::pop), -20));
        CHECK(l.finish());
        const auto first = l.calibration;
        CHECK(l.restyle(Style::speech));
        CHECK(l.calibration.eq != first.eq && l.calibration.threshold == first.threshold &&
              l.calibration.makeupCurve == first.makeupCurve);
        CHECK(l.restyle(Style::automatic) && l.calibration.eq == first.eq);
        CHECK(!l.restyle(Style::automatic));
    }
    // 5. A v1.0 profile sounds exactly as in v1.0 below the peak protection.
    for (double rate : {44100., 48000., 96000.}) {
        auto now = std::make_unique<Engine>();
        auto old = std::make_unique<stromfinal10::Engine>();
        now->prepare(rate, .6, .8, -6);
        old->prepare(rate, .6, .8, -6);
        Target a;
        stromfinal10::Target b;
        a.revision = b.revision = 5;
        a.calibration.eq = b.calibration.eq = {1, -2.4, .5, 1.6, -1, .5};
        a.calibration.makeupCurve = b.calibration.makeupCurve = {0, .5, 1, 1.6, 2.2};
        a.calibration.threshold = b.calibration.threshold = -24;
        a.calibration.learned = b.calibration.learned = a.calibration.legacy = true;
        a.calibration.depth = 0;
        a.calibration.polish = Polish::off();
        now->targets.push(a);
        old->targets.push(b);
        now->process<double>(nullptr, 0, 0);
        old->process<double>(nullptr, 0, 0);
        now->prepare(rate, .6, .8, -6);
        old->prepare(rate, .6, .8, -6);
        double difference = 0;
        for (int block = 0; block < 400; ++block) {
            double l[256], r[256], x[256], y[256];
            for (int i = 0; i < 256; ++i) {
                const auto s = fixture::sample(double(block * 256 + i) / rate + 20);
                l[i] = x[i] = .5 * s[0];
                r[i] = y[i] = .5 * s[1];
            }
            double *p[]{l, r}, *q[]{x, y};
            now->process(p, 2, 256);
            old->process(q, 2, 256);
            for (int i = 0; i < 256; ++i)
                difference = std::max({difference, std::abs(l[i] - x[i]), std::abs(r[i] - y[i])});
        }
        CHECK(difference == 0);
    }
    // 6. Sample peaks stay below the ceiling, without delay, and neutral settings stay bit exact.
    {
        const double ceiling = gain(PeakProtect::ceilingDb);
        std::mt19937 rng(9);
        std::uniform_real_distribution<double> noise(-1.5, 1.5);
        auto e = std::make_unique<Engine>();
        e->prepare(48000, 1, 1, 24);
        for (int block = 0; block < 300; ++block) {
            double l[256], r[256];
            for (int i = 0; i < 256; ++i) {
                l[i] = noise(rng) * (block % 7 < 3);
                r[i] = noise(rng) * (block % 5 < 3);
            }
            double *p[]{l, r};
            e->process(p, 2, 256);
            for (int i = 0; i < 256; ++i)
                CHECK(std::abs(l[i]) <= ceiling && std::abs(r[i]) <= ceiling);
        }
        auto n = std::make_unique<Engine>();
        n->prepare(48000, 0, 0, 0);
        for (int i = 0; i < 20000; ++i) {
            double l = noise(rng), r = noise(rng), a = l, b = r, *p[]{&l, &r};
            n->process(p, 2, 1);
            CHECK(l == a && r == b);
        }
        auto impulse = std::make_unique<Engine>();
        impulse->prepare(48000, 1, 1, 12);
        double l[64]{}, r[64]{}, *p[]{l, r};
        l[20] = r[20] = .9;
        impulse->process(p, 2, 64);
        for (int i = 0; i < 20; ++i)
            CHECK(l[i] == 0);
        CHECK(std::abs(l[20]) > .4);
    }
    // 7. The three sound controls do what their names say, on real music, at any level and without delay.
    {
        const auto source = fixture::readRaw(std::string(TEST_FIXTURE_DIR) + "/orchestra-reference.f32");
        struct Result {
            double loud = 0, high = 0, mid = 0, peak = 0, makeup = 0, gr = 0;
        };
        auto play = [&](double level, double e, double d, double lo, const Calibration &c) {
            auto engine = std::make_unique<Engine>();
            Target t;
            t.calibration = c;
            t.revision = 3;
            t.immediate = true;
            engine->targets.push(t);
            engine->prepare(48000, e, d, 0, false, lo);
            std::array<SVF, 2> high, mid;
            for (auto &f : high)
                f.prepare(48000, 5000);
            for (auto &f : mid)
                f.prepare(48000, 700, 1);
            Result r;
            const std::size_t n = std::min<std::size_t>(source.left.size(), 48000 * 30);
            for (std::size_t i = 0; i < n; ++i) {
                double x = level * source.left[i], y = level * source.right[i], *p[]{&x, &y};
                engine->process(p, 2, 1);
                r.peak = std::max({r.peak, std::abs(x), std::abs(y)});
                if (i < 48000 * 6)
                    continue;
                const double h = high[0].tick(x)[2], g = high[1].tick(y)[2], m = mid[0].tick(x)[1],
                             k = mid[1].tick(y)[1];
                r.high += h * h + g * g;
                r.mid += m * m + k * k;
                r.loud += x * x + y * y;
                Meter meter;
                while (engine->meters.pop(meter)) {
                    r.makeup = std::max(r.makeup, double(meter.makeupDb));
                    r.gr = std::max(r.gr, double(meter.gr));
                }
            }
            return r;
        };
        auto ratio = [](double a, double b) { return 10 * std::log10(a / b); };
        for (double level : {.25, 1.}) {
            auto scaled = source;
            for (auto *channel : {&scaled.left, &scaled.right})
                for (auto &v : *channel)
                    v *= level;
            const auto c = fixture::learn(scaled);
            CHECK(c.learned && c.polish.valid());
            const auto dry = play(level, 0, 0, 0, c), tone = play(level, 1, 0, 0, c), half = play(level, .5, 0, 0, c),
                       dense = play(level, 0, 1, 0, c), loud = play(level, 0, 0, 1, c), all = play(level, 1, 1, 1, c);
            std::cout << "ENHANCE high " << ratio(tone.high, dry.high) << " / half " << ratio(half.high, dry.high)
                      << " dB, level " << ratio(tone.loud, dry.loud) << " | DYNAMICS GR " << dense.gr << " make-up "
                      << dense.makeup << " level " << ratio(dense.loud, dry.loud) << " | LOUDNESS "
                      << ratio(loud.loud, dry.loud) << " | all " << ratio(all.loud, dry.loud) << " peak "
                      << db(all.peak) << "\n";
            CHECK(ratio(tone.high, dry.high) > 5 && ratio(half.high, dry.high) > 2);
            CHECK(std::abs(ratio(tone.loud, dry.loud)) < 3);
            CHECK(dense.gr > 2 && dense.makeup > 1);
            CHECK(std::abs(ratio(dense.loud, dry.loud)) < 2);
            CHECK(ratio(loud.loud, dry.loud) > 2.5);
            CHECK(all.peak <= gain(PeakProtect::ceilingDb));
        }
        // Noise in pauses gets the static gains of the chain, never an additional lift.
        auto quiet = std::make_unique<Engine>();
        quiet->prepare(48000, 1, 1, 0, false, 1);
        double worst = 0;
        std::mt19937 rng(4);
        std::uniform_real_distribution<double> hiss(-1e-4, 1e-4);
        for (int i = 0; i < 48000 * 20; ++i) {
            const double music = i < 48000 * 5 ? .3 * std::sin(i * .05) : 0;
            double x = music + hiss(rng), y = music + hiss(rng), *p[]{&x, &y};
            quiet->process(p, 2, 1);
            if (i > 48000 * 7)
                worst = std::max({worst, std::abs(x), std::abs(y)});
        }
        std::cout << "pause noise raised by " << db(worst / 1e-4) << " dB peak" << std::endl;
        CHECK(db(worst / 1e-4) < 28); // all controls at 100 %
        // Switching every control off again is exact even with filter history.
        auto off = std::make_unique<Engine>();
        off->prepare(48000, 1, 1, 0, false, 1);
        for (int i = 0; i < 48000; ++i) {
            const double s = .4 * std::sin(i * .07) + .2 * std::sin(i * .9);
            double x = s, y = .5 * s, *p[]{&x, &y};
            if (i == 24000)
                off->setParameters(0, 0, 0, false, 0);
            off->process(p, 2, 1);
            if (i > 36000)
                CHECK(x == s && y == .5 * s);
        }
        // Every sample rate stays finite and bounded.
        for (double rate : {8000., 22050., 44100., 192000.}) {
            auto any = std::make_unique<Engine>();
            any->prepare(rate, 1, 1, 6, false, 1);
            std::uniform_real_distribution<double> wild(-1.2, 1.2);
            for (int i = 0; i < 60000; ++i) {
                double x = i % 9000 < 4000 ? wild(rng) : 0, y = -x, *p[]{&x, &y};
                any->process(p, 2, 1);
                CHECK(std::isfinite(x) && std::isfinite(y) && std::abs(x) < 1 && std::abs(y) < 1);
            }
        }
    }
    // 8. The real orchestral reference is recognised and stays recognised with sensible corrections.
    {
        const auto c =
            fixture::learn(fixture::readRaw(std::string(TEST_FIXTURE_DIR) + "/orchestra-reference.f32"));
        CHECK(c.learned && c.detectedStyle == int(Style::orchestral));
    }
    std::cout << "SUCCESS release 1.1 " << checks << " checks\n";
}
