#include "Dsp.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
using namespace stromfinal;
int main(int argc, char **argv) {
    if (argc != 2)
        return 1;
    std::filesystem::path folder(argv[1]);
    std::filesystem::create_directories(folder);
    std::ofstream curve(folder / "compressor-curve.csv");
    curve << "input_rms_dbfs,static_gr_db,measured_gr_db\n";
    for (int d = -48; d <= 0; ++d) {
        BritishGlue g;
        g.prepare(48000);
        double a = gain(d) * std::sqrt(2.);
        for (int i = 0; i < 96000; ++i) {
            double x = a * std::sin(2 * pi * 1000 * i / 48000);
            g.tick(x, x, -18, 1);
        }
        curve << d << "," << BritishGlue::curve(d, -18) << "," << g.gr() << "\n";
    }
    std::ofstream dynamics(folder / "attack-release.csv");
    dynamics << "seconds,short_burst_gr_db,long_burst_gr_db\n";
    BritishGlue shortG, longG;
    shortG.prepare(48000);
    longG.prepare(48000);
    for (int i = 0; i < 240000; ++i) {
        double t = double(i) / 48000, x = 0.65 * std::sin(2 * pi * 1000 * t);
        shortG.tick(t >= 1 && t < 1.1 ? x : 0, t >= 1 && t < 1.1 ? x : 0, -18, 1);
        longG.tick(t >= 1 && t < 2.5 ? x : 0, t >= 1 && t < 2.5 ? x : 0, -18, 1);
        if (i % 240 == 0)
            dynamics << t << "," << shortG.gr() << "," << longG.gr() << "\n";
    }
    std::ofstream sidechain(folder / "sidechain.csv");
    sidechain << "hz,gr_db\n";
    for (int f : {20, 40, 60, 80, 120, 200, 500, 1000, 5000, 10000}) {
        BritishGlue g;
        g.prepare(48000);
        for (int i = 0; i < 144000; ++i) {
            double x = 0.65 * std::sin(2 * pi * f * i / 48000);
            g.tick(x, x, -18, 1);
        }
        sidechain << f << "," << g.gr() << "\n";
    }
    std::ofstream response(folder / "tonal-response.csv");
    response << "hz,eq_db\n";
    std::array<SVF, 4> eq;
    for (std::size_t j = 0; j < 4; ++j) {
        eq[j].prepare(48000, eqHz[j], j == 0 || j == 3 ? 0.55 : 0.7);
        eq[j].bell(-1.5, j == 0 || j == 3 ? 0.55 : 0.7);
    }
    for (int i = 0; i <= 500; ++i) {
        double f = 20 * std::pow(1000, double(i) / 500), m = 1;
        for (auto &filter : eq)
            m *= filter.magnitude(48000, f);
        response << f << "," << db(m) << "\n";
    }
    std::ofstream impulse(folder / "latency.csv");
    impulse << "sample,input,neutral,active\n";
    Engine n, a;
    n.prepare(48000, 0, 0);
    a.prepare(48000, 0.5, 0.2);
    double l[64]{}, r[64]{}, x[64]{}, y[64]{};
    l[0] = r[0] = x[0] = y[0] = 0.5;
    double *pn[]{l, r};
    double *pa[]{x, y};
    n.process(pn, 2, 64);
    a.process(pa, 2, 64);
    for (int i = 0; i < 64; ++i)
        impulse << i << "," << (i == 0 ? 0.5 : 0) << "," << l[i] << "," << x[i] << "\n";
    std::ofstream meta(folder / "renders.csv");
    meta << "file,sample_rate,bin1,bin2,amplitude\n";
    for (int sr : {44100, 48000})
        for (int freq : {100, 1000, 5000, 10000, 15000, 19000, -1}) {
            const int count = 65536, k1 = int(std::round(double(freq < 0 ? 900 : freq) * count / sr)),
                      k2 = freq < 0 ? int(std::round(1100. * count / sr)) : 0;
            auto file = "warmth-" + std::to_string(sr) + "-" + std::to_string(freq) + ".f64";
            std::ofstream raw(folder / file, std::ios::binary);
            Engine engine;
            engine.prepare(sr, 0, 1);
            double b[256]{}, c[256]{};
            double *p[]{b, c};
            for (int block = 0; block < count * 2 / 256; ++block) {
                for (int i = 0; i < 256; ++i) {
                    double phase = 2 * pi * double(block * 256 + i) / count;
                    b[i] = c[i] =
                        0.9 * (std::sin(k1 * phase) + (k2 ? std::sin(k2 * phase) : 0)) / (k2 ? 2 : 1);
                }
                engine.process(p, 2, 256);
                if (block >= count / 256)
                    raw.write(reinterpret_cast<char *>(b), sizeof(b));
            }
            meta << file << "," << sr << "," << k1 << "," << k2 << ",0.9\n";
        }
    std::cout << "Wrote measured compressor, EQ, latency and nonlinear data\n";
}
