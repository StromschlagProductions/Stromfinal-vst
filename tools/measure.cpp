// Technical measurements only; no musical preference is inferred from these values.
#include "SignalFixture.h"
#include "legacy02/Dsp.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
using namespace stromfinal;
namespace fs = std::filesystem;
int main(int argc, char **argv) {
    if (argc != 2)
        return 1;
    fs::path out(argv[1]);
    fs::create_directories(out);
    std::ofstream impulse(out / "latency.csv");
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
    std::ofstream curve(out / "compressor-curve.csv");
    curve << "detector_dbfs,base_curve_db,maximum_applied_gr_db\n";
    for (int db = -80; db <= 0; ++db)
        curve << db << "," << BritishGlue::curve(db, -30) << ","
              << std::min(3. / .65, BritishGlue::curve(db, -30)) * .65 << "\n";
    std::ofstream dynamics(out / "attack-release.csv");
    dynamics << "seconds,short_gr,long_gr\n";
    BritishGlue shortG, longG;
    shortG.prepare(48000);
    longG.prepare(48000);
    for (int i = 0; i < 240000; ++i) {
        double t = double(i) / 48000, v = .2 * std::sin(2 * pi * 1000 * t);
        shortG.tick(t >= 1 && t < 1.1 ? v : 0, t >= 1 && t < 1.1 ? v : 0, -30, .65);
        longG.tick(t >= 1 && t < 2.5 ? v : 0, t >= 1 && t < 2.5 ? v : 0, -30, .65);
        if (i % 240 == 0)
            dynamics << t << "," << shortG.gr() << "," << longG.gr() << "\n";
    }
    std::ofstream levels(out / "level-matrix.csv");
    levels << "input_rms,enhance,warmth,threshold,body_p90,work_gain,makeup,mean_gr,max_gr,difference_db\n";
    for (double level : {-35., -25., -18., -12.}) {
        auto s = fixture::music(32, 48000, level);
        auto c = fixture::learn(s);
        auto dense = fixture::dense(s);
        for (int mode = 0; mode < 2; ++mode)
            for (double p : {0., .25, .5, .75, 1.}) {
                double e = mode ? 0 : p, w = mode ? p : 0;
                auto result = fixture::render(dense, c, e, w);
                levels << level << "," << e * 100 << "," << w * 100 << "," << c.threshold << "," << c.bodyP90
                       << "," << c.workGainDb << "," << c.makeup << "," << result.meanGr << ","
                       << result.maxGr << "," << fixture::matchedDifference(dense, result.output) << "\n";
            }
    }
    std::ofstream meta(out / "renders.csv");
    meta << "file,module,sample_rate,bin1,bin2,input_rms,work_gain_db,amount\n";
    for (int sr : {44100, 48000})
        for (int module : {2, 3})
            for (double work : {9., 15., 21.})
                for (double macro : {0., .25, .5, .75, 1.})
                    for (int freq : {100, 500, 1000, 1500, 2000, 2500, 3000, 3500, 4000, 5000, 6000, 10000,
                                     15000, 19000, -1, -2}) {
                        if (macro != 1 && !(work == 9 && (freq == 1000 || freq == -1)))
                            continue;
                        constexpr int count = 65536;
                        int k1 = int(std::round(double(freq == -1   ? 900
                                                       : freq == -2 ? 7000
                                                                    : freq) *
                                                count / sr)),
                            k2 =
                                freq < 0 ? int(std::round(double(freq == -1 ? 1100 : 9000) * count / sr)) : 0;
                        std::string file = "warm" + std::to_string(module) + "-" + std::to_string(sr) + "-" +
                                           std::to_string(freq) + "-g" + std::to_string(int(work)) + "-p" +
                                           std::to_string(int(macro * 100)) + ".f64";
                        std::ofstream f(out / file, std::ios::binary);
                        WarmthBody body;
                        WarmColour warm;
                        legacy02::WarmColour old;
                        body.prepare(sr);
                        warm.prepare(sr);
                        old.prepare(sr);
                        double amp = gain(-25) * std::sqrt(k2 ? 1. : 2.);
                        for (int i = 0; i < count * 2; ++i) {
                            double phase = 2 * pi * double(i) / count,
                                   v = amp * (std::sin(k1 * phase) + (k2 ? std::sin(k2 * phase) : 0));
                            double z = module == 2 ? old.tick(v, macro, gain(work))
                                                   : warm.tick(v, body.tick(v), macro, gain(work));
                            if (i >= count)
                                f.write(reinterpret_cast<char *>(&z), sizeof(z));
                        }
                        meta << file << ",warmth" << module << "," << sr << "," << k1 << "," << k2 << ",-25,"
                             << work << "," << macro << "\n";
                    }
    std::cout
        << "SUCCESS technical measurements: latency, GR budget, level matrix, 224 coherent colour spectra\n";
}
