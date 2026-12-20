#pragma once
#include "Learn.h"
#include <fstream>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>
namespace fixture {
struct Stereo {
    std::vector<double> left, right;
    double rate = 48000;
};
inline Stereo readRaw(const std::string &path, double rate = 48000) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f)
        throw std::runtime_error("Audio fixture missing");
    auto bytes = f.tellg();
    f.seekg(0);
    std::vector<float> raw(std::size_t(bytes) / sizeof(float));
    f.read(reinterpret_cast<char *>(raw.data()), bytes);
    Stereo s;
    s.rate = rate;
    s.left.resize(raw.size() / 2);
    s.right.resize(s.left.size());
    for (std::size_t i = 0; i < s.left.size(); ++i) {
        s.left[i] = raw[i * 2];
        s.right[i] = raw[i * 2 + 1];
    }
    return s;
}
inline std::array<double, 2> sample(double time) {
    const double phase = 2 * stromfinal::pi * time;
    double envelope = std::fmod(time, 30.) < 10 ? 0.22 : std::fmod(time, 30.) < 20 ? 0.55 : 0.9;
    envelope *= 0.9 + 0.1 * std::sin(phase * 0.41);
    const double common = 0.6 * std::sin(phase * 110) + 0.25 * std::sin(phase * 220 + 0.7) +
                          0.12 * std::sin(phase * 660 + 1.3) + 0.08 * std::sin(phase * 1300 + 0.4) +
                          0.035 * std::sin(phase * 3300) + 0.014 * std::sin(phase * 9000);
    return {envelope * (common + 0.06 * std::sin(phase * 331 + 0.7)),
            envelope * (common * 0.9 + 0.08 * std::sin(phase * 337 + 1.1))};
}
inline double rms(const Stereo &s) {
    double e = 0;
    for (std::size_t i = 0; i < s.left.size(); ++i)
        e += s.left[i] * s.left[i] + s.right[i] * s.right[i];
    return std::sqrt(e / (2 * s.left.size()));
}
inline Stereo music(double seconds = 32, double rate = 48000, double rmsDb = -18) {
    Stereo s;
    s.rate = rate;
    s.left.resize(std::size_t(seconds * rate));
    s.right.resize(s.left.size());
    for (std::size_t i = 0; i < s.left.size(); ++i) {
        auto x = sample(double(i) / rate);
        s.left[i] = x[0];
        s.right[i] = x[1];
    }
    double scale = stromfinal::gain(rmsDb) / rms(s);
    for (auto *channel : {&s.left, &s.right})
        for (auto &x : *channel)
            x *= scale;
    return s;
}
inline stromfinal::Calibration learn(const Stereo &s, double e = 0.5, double w = 0.2) {
    auto engine = std::make_unique<stromfinal::Engine>();
    stromfinal::Learner learner;
    engine->prepare(s.rate, e, w);
    learner.start(false);
    stromfinal::Target t;
    t.learning = true;
    t.session = learner.session;
    t.revision = 1;
    engine->targets.push(t);
    double l[512]{}, r[512]{};
    double *p[]{l, r};
    for (std::size_t offset = 0; offset < s.left.size(); offset += 512) {
        int n = int(std::min(std::size_t(512), s.left.size() - offset));
        std::copy_n(s.left.data() + offset, n, l);
        std::copy_n(s.right.data() + offset, n, r);
        engine->process(p, 2, n);
        stromfinal::Feature f;
        while (engine->features.pop(f))
            learner.accept(f);
    }
    if (learner.isActive())
        learner.finish();
    return learner.calibration;
}
struct Render {
    Stereo output;
    std::vector<stromfinal::Meter> trace;
    double meanGr = 0, maxGr = 0;
    std::array<double, stromfinal::eqBands> meanEq{};
};
inline Render render(const Stereo &input, const stromfinal::Calibration &calibration, double enhance,
                     double warmth, bool settled = true) {
    auto engine = std::make_unique<stromfinal::Engine>();
    engine->prepare(input.rate, enhance, warmth);
    stromfinal::Target t;
    t.calibration = calibration;
    t.revision = 99;
    engine->targets.push(t);
    Render result;
    result.output = input;
    double l[512]{}, r[512]{};
    double *p[]{l, r};
    unsigned meterCount = 0;
    const std::size_t warmup = settled ? ((std::size_t(input.rate * 4) + 511) / 512) * 512 : 0;
    for (std::size_t index = 0; index < warmup + input.left.size(); index += 512) {
        int n = int(std::min(std::size_t(512), warmup + input.left.size() - index));
        for (int i = 0; i < n; ++i) {
            std::size_t at = index + std::size_t(i),
                        source = at < warmup ? at % input.left.size() : at - warmup;
            l[i] = input.left[source];
            r[i] = input.right[source];
        }
        engine->process(p, 2, n);
        stromfinal::Meter meter;
        while (engine->meters.pop(meter)) {
            if (index >= warmup) {
                ++meterCount;
                result.maxGr = std::max(result.maxGr, double(meter.gr));
                result.trace.push_back(meter);
                for (std::size_t j = 0; j < result.meanEq.size(); ++j)
                    result.meanEq[j] += meter.eq[j];
            }
        }
        if (index >= warmup) {
            std::size_t offset = index - warmup;
            for (int i = 0; i < n; ++i) {
                result.output.left[offset + std::size_t(i)] = l[i];
                result.output.right[offset + std::size_t(i)] = r[i];
            }
            result.meanGr += engine->meanReduction(n) * n;
            result.maxGr = std::max(result.maxGr, engine->reduction());
        }
    }
    result.meanGr /= input.left.size();
    if (meterCount)
        for (auto &v : result.meanEq)
            v /= meterCount;
    return result;
}
inline double matchedDifference(const Stereo &input, const Stereo &output) {
    double xx = 0, yy = 0, xy = 0;
    for (std::size_t i = 0; i < input.left.size(); ++i) {
        xx += input.left[i] * input.left[i] + input.right[i] * input.right[i];
        yy += output.left[i] * output.left[i] + output.right[i] * output.right[i];
        xy += input.left[i] * output.left[i] + input.right[i] * output.right[i];
    }
    double scale = std::sqrt(xx / std::max(yy, 1e-30));
    double error = xx + scale * scale * yy - 2 * scale * xy;
    return 10 * std::log10(std::max(1e-24, error / std::max(xx, 1e-24)));
}
inline Stereo dense(const Stereo &all) {
    auto s = all;
    const std::size_t first = std::size_t(21 * s.rate),
                      last = std::min(all.left.size(), std::size_t(29 * s.rate));
    s.left.assign(all.left.begin() + std::ptrdiff_t(first), all.left.begin() + std::ptrdiff_t(last));
    s.right.assign(all.right.begin() + std::ptrdiff_t(first), all.right.begin() + std::ptrdiff_t(last));
    return s;
}
} // namespace fixture
