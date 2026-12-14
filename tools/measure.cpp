// Reproducible offline measurements; not linked into the plugin.
#include "SignalFixture.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
using namespace stromfinal;
namespace fs = std::filesystem;
void raw(const fs::path &path, const fixture::Stereo &s) {
    std::ofstream f(path, std::ios::binary);
    for (std::size_t i = 0; i < s.left.size(); ++i) {
        float p[]{float(s.left[i]), float(s.right[i])};
        f.write(reinterpret_cast<char *>(p), sizeof(p));
    }
}
double peak(const fixture::Stereo &s) {
    double p = 0;
    for (auto *c : {&s.left, &s.right})
        for (double v : *c)
            p = std::max(p, std::abs(v));
    return p;
}
int main(int argc, char **argv) {
    if (argc != 3) {
        std::cerr << "Measurements output-directory orchestra-reference.f32\n";
        return 1;
    }
    fs::path folder(argv[1]);
    fs::create_directories(folder);
    std::ofstream curve(folder / "compressor-curve.csv");
    curve << "input_rms_dbfs,static_gr_db,measured_gr_db\n";
    for (int d = -70; d <= 0; ++d) {
        BritishGlue g;
        g.prepare(48000);
        for (int i = 0; i < 96000; ++i) {
            double x = gain(d) * std::sqrt(2.) * std::sin(2 * pi * 1000 * i / 48000);
            g.tick(x, x, -30, 1);
        }
        curve << d << "," << BritishGlue::curve(d, -30) << "," << g.gr() << "\n";
    }
    std::ofstream dynamics(folder / "attack-release.csv");
    dynamics << "seconds,short_burst_gr_db,long_burst_gr_db\n";
    BritishGlue shortG, longG;
    shortG.prepare(48000);
    longG.prepare(48000);
    for (int i = 0; i < 240000; ++i) {
        double t = double(i) / 48000, x = .2 * std::sin(2 * pi * 1000 * t);
        shortG.tick(t >= 1 && t < 1.1 ? x : 0, t >= 1 && t < 1.1 ? x : 0, -30, 1);
        longG.tick(t >= 1 && t < 2.5 ? x : 0, t >= 1 && t < 2.5 ? x : 0, -30, 1);
        if (i % 240 == 0)
            dynamics << t << "," << shortG.gr() << "," << longG.gr() << "\n";
    }
    std::ofstream sc(folder / "sidechain.csv");
    sc << "hz,gr_db\n";
    for (int f : {20, 40, 60, 80, 120, 200, 500, 1000, 5000, 10000}) {
        BritishGlue g;
        g.prepare(48000);
        for (int i = 0; i < 144000; ++i) {
            double x = .2 * std::sin(2 * pi * f * i / 48000);
            g.tick(x, x, -30, 1);
        }
        sc << f << "," << g.gr() << "\n";
    }
    std::ofstream impulse(folder / "latency.csv");
    impulse << "sample,input,neutral,active\n";
    auto n = std::make_unique<Engine>();
    auto a = std::make_unique<Engine>();
    n->prepare(48000, 0, 0);
    a->prepare(48000, .5, .5);
    double l[64]{}, r[64]{}, x[64]{}, y[64]{};
    l[0] = r[0] = x[0] = y[0] = .5;
    double *pn[]{l, r};
    double *pa[]{x, y};
    n->process(pn, 2, 64);
    a->process(pa, 2, 64);
    for (int i = 0; i < 64; ++i)
        impulse << i << "," << (i == 0 ? .5 : 0) << "," << l[i] << "," << x[i] << "\n";
    std::ofstream spectral(folder / "applied-eq-matrix.csv");
    spectral << "material,input_rms,enhance,warmth,hz,mean_applied_eq_db\n";
    std::ofstream diag(folder / "calibrations.csv"), matrix(folder / "macro-matrix.csv"),
        response(folder / "tonal-response.csv"), trace(folder / "real-trace.csv");
    diag << std::setprecision(10)
         << "material,requested_rms,actual_rms,peak,input_p10,input_p50,input_p70,input_p90,detector_p10,"
            "detector_p50,detector_p70,detector_p90,threshold,work_gain_db,eq0,eq1,eq2,eq3,eq4,eq5,valid_"
            "seconds\n";
    matrix
        << std::setprecision(10)
        << "material,input_rms,enhance,warmth,mean_gr,max_gr,matched_difference_db,output_rms,output_peak\n";
    response << "profile,hz,eq_db\n";
    trace << "seconds,input_rms,detector_db,threshold,work_gain_db,gr_db,eq0,eq1,eq2,eq3,eq4,eq5,applied_"
             "revision\n";
    auto real = fixture::readRaw(argv[2]);
    for (int kind = 0; kind < 2; ++kind)
        for (double level : {-35., -25., -18., -12.}) {
            auto input = kind ? real : fixture::music(32, 48000, level);
            if (kind) {
                double scale = gain(level) / fixture::rms(input);
                for (auto *c : {&input.left, &input.right})
                    for (auto &v : *c)
                        v *= scale;
            }
            if (peak(input) >= 1) {
                std::cout << "SKIP real orchestra at " << level << " RMS: would clip, peak "
                          << db(peak(input)) << " dBFS\n";
                continue;
            }
            auto c = fixture::learn(input);
            if (!c.learned || !c.valid())
                return 2;
            std::string name = kind ? "orchestra" : "synthetic";
            diag << name << "," << level << "," << db(fixture::rms(input)) << "," << db(peak(input)) << ","
                 << c.inputP10 << "," << c.inputP50 << "," << c.inputP70 << "," << c.inputP90 << ","
                 << c.detectorP10 << "," << c.detectorP50 << "," << c.detectorP70 << "," << c.detectorP90
                 << "," << c.threshold << "," << c.workGainDb;
            for (double v : c.eq)
                diag << "," << v;
            diag << "," << c.validSeconds << "\n";
            auto test = kind ? input : fixture::dense(input);
            for (int mode = 0; mode < 2; ++mode)
                for (double p : {0., .25, .5, .75, 1.}) {
                    double e = mode == 0 ? p : 0, w = mode == 1 ? p : 0;
                    auto result = fixture::render(test, c, e, w);
                    std::array<ToneFilter, eqBands> applied;
                    for (std::size_t j = 0; j < eqBands; ++j) {
                        applied[j].prepare(48000, eqHz[j]);
                        applied[j].set(result.meanEq[j], eqQ[j], shapeFor(j));
                    }
                    for (int j = 0; j <= 64; ++j) {
                        double f = 20 * std::pow(1000., double(j) / 64), magnitude = 1;
                        for (auto &filter : applied)
                            magnitude *= filter.magnitude(48000, f);
                        spectral << name << "," << level << "," << e * 100 << "," << w * 100 << "," << f
                                 << "," << db(magnitude) << "\n";
                    }
                    matrix << name << "," << level << "," << e * 100 << "," << w * 100 << "," << result.meanGr
                           << "," << result.maxGr << "," << fixture::matchedDifference(test, result.output)
                           << "," << db(fixture::rms(result.output)) << "," << db(peak(result.output))
                           << "\n";
                }
        }
    // Real reference for listening: single fixed input gain (-27 dBFS RMS), full 36 s learning.
    auto c = fixture::learn(real);
    raw(folder / "dry.f32", real);
    for (auto v : std::array<std::array<double, 2>, 5>{{{.5, 0}, {1, 0}, {0, .5}, {0, 1}, {.5, .5}}}) {
        auto result = fixture::render(real, c, v[0], v[1]);
        std::string name = "e" + std::to_string(int(v[0] * 100)) + "-w" + std::to_string(int(v[1] * 100));
        raw(folder / (name + ".f32"), result.output);
        std::cout << name << " real meanGR " << result.meanGr << " maxGR " << result.maxGr << " matched "
                  << fixture::matchedDifference(real, result.output) << " dB\n";
    }
    for (int profile = 0; profile < 2; ++profile) {
        auto cal = profile ? c : Calibration{};
        std::array<ToneFilter, eqBands> eq;
        for (std::size_t j = 0; j < eqBands; ++j) {
            eq[j].prepare(48000, eqHz[j]);
            eq[j].set(cal.eq[j], eqQ[j], j == 0 ? Shape::lowShelf : j == 5 ? Shape::highShelf : Shape::bell);
        }
        for (int i = 0; i <= 500; ++i) {
            double f = 20 * std::pow(1000, double(i) / 500), m = 1;
            for (auto &filter : eq)
                m *= filter.magnitude(48000, f);
            response << (profile ? "orchestra" : "factory") << "," << f << "," << db(m) << "\n";
        }
    }
    auto engine = std::make_unique<Engine>();
    engine->prepare(48000, .5, .5);
    Target target;
    target.calibration = c;
    target.revision = 123;
    engine->targets.push(target);
    double b[512]{}, d[512]{};
    double *bp[]{b, d};
    unsigned frames = 0;
    for (std::size_t at = 0; at < real.left.size(); at += 512) {
        int count = int(std::min(std::size_t(512), real.left.size() - at));
        std::copy_n(real.left.data() + at, count, b);
        std::copy_n(real.right.data() + at, count, d);
        engine->process(bp, 2, count);
        Meter m;
        while (engine->meters.pop(m)) {
            trace << ++frames * .1 << "," << m.inputRms << "," << m.detectorDb << "," << m.threshold << ","
                  << m.workGainDb << "," << m.gr;
            for (float v : m.eq)
                trace << "," << v;
            trace << "," << m.appliedRevision << "\n";
        }
    }
    // Coherent sustained tones. Each module tested independently at fixed calibrated work level.
    std::ofstream meta(folder / "renders.csv");
    meta << "file,module,sample_rate,bin1,bin2,input_rms,work_gain_db,amount\n";
    for (int sr : {44100, 48000})
        for (int module : {0, 1})
            for (double workDb : {13., 19., 25.})
                for (double macro : {0., .25, .5, .75, 1.})
                    for (int freq : {100, 500, 1000, 1500, 2000, 2500, 3000, 3500, 4000, 5000, 6000, 10000,
                                     15000, 19000, -1, -2}) {
                        if (macro != 1 && !(workDb == 13 && (freq == 1000 || freq == -1)))
                            continue;
                        constexpr int count = 65536;
                        int k1 = int(std::round(double(freq == -1   ? 900
                                                       : freq == -2 ? 7000
                                                                    : freq) *
                                                count / sr)),
                            k2 =
                                freq < 0 ? int(std::round(double(freq == -1 ? 1100 : 9000) * count / sr)) : 0;
                        std::string name = (module ? "harmonic" : "warmth") + std::string("-") +
                                           std::to_string(sr) + "-" + std::to_string(freq) + "-work" +
                                           std::to_string(int(workDb)) + "-macro" +
                                           std::to_string(int(macro * 100)) + ".f64";
                        std::ofstream f(folder / name, std::ios::binary);
                        WarmColour warm;
                        HarmonicPolish polish;
                        warm.prepare(sr);
                        polish.prepare(sr);
                        double rms = gain(-25), amplitude = rms * std::sqrt(k2 ? 1. : 2.),
                               work = gain(workDb);
                        for (int i = 0; i < count * 2; ++i) {
                            double phase = 2 * pi * double(i) / count,
                                   v = amplitude * (std::sin(k1 * phase) + (k2 ? std::sin(k2 * phase) : 0));
                            double z = module ? polish.tick(v, enhanceAmount(macro), work)
                                              : warm.tick(v, macro, work);
                            if (i >= count)
                                f.write(reinterpret_cast<char *>(&z), sizeof(z));
                        }
                        meta << name << "," << (module ? "harmonic" : "warmth") << "," << sr << "," << k1
                             << "," << k2 << ",-25," << workDb << "," << macro << "\n";
                    }
    std::cout << "SUCCESS measurements: macro matrix, detector diagnostics, coherent spectra and real "
                 "orchestra renders\n";
}
