// Technical verification; no auditory preference is inferred.
#include "SignalFixture.h"
#include <filesystem>
#include <fstream>
int main(int argc, char **argv) {
    if (argc != 2)
        return 1;
    std::filesystem::path out(argv[1]);
    std::filesystem::create_directories(out);
    std::ofstream curve(out / "compressor-curve.csv");
    curve << "level_dbfs,base_gr_db,d25,d50,d75,d100\n";
    for (double level = -80; level <= 0; level += .25) {
        double r = stromfinal::BritishGlue::curve(level, -30);
        curve << level << "," << r;
        for (double a : {.25, .5, .75, 1.})
            curve << "," << r * stromfinal::glueAmount(a);
        curve << "\n";
    }
    std::ofstream timing(out / "attack-release.csv");
    timing << "seconds,short_gr,long_gr\n";
    stromfinal::BritishGlue a, b;
    a.prepare(48000);
    b.prepare(48000);
    for (int i = 0; i < 240000; ++i) {
        double t = double(i) / 48000, p = .02;
        a.tickPower(t > 1 && t < 1.1 ? p : 0, -30, 1);
        b.tickPower(t > 1 && t < 2.5 ? p : 0, -30, 1);
        if (i % 240 == 0)
            timing << t << "," << a.gr() << "," << b.gr() << "\n";
    }
    std::ofstream levels(out / "level-matrix.csv");
    levels << "input_rms,enhance,dynamics,threshold,makeup,mean_gr,max_gr,difference_db,output_rms_dbfs\n";
    for (double level : {-35., -25., -18., -12.}) {
        auto s = fixture::music(32, 48000, level);
        auto c = fixture::learn(s);
        auto dense = fixture::dense(s);
        for (int mode = 0; mode < 3; ++mode)
            for (double p : {0., .25, .5, .75, 1.}) {
                double e = mode == 1 ? 0 : p, d = mode == 0 ? 0 : p;
                auto r = fixture::render(dense, c, e, d);
                levels << level << "," << e << "," << d << "," << c.threshold << ","
                       << stromfinal::makeupAt(c, d) << "," << r.meanGr << "," << r.maxGr << ","
                       << fixture::matchedDifference(dense, r.output) << ","
                       << stromfinal::db(fixture::rms(r.output)) << "\n";
            }
    }
    std::ofstream impulse(out / "latency.csv");
    impulse << "rate,enhance,dynamics,sample,input,output\n";
    for (double rate : {44100., 48000., 96000.})
        for (double e : {0., 1.})
            for (double d : {0., 1.}) {
                auto engine = std::make_unique<stromfinal::Engine>();
                engine->prepare(rate, e, d);
                stromfinal::Target t;
                t.revision = 1;
                t.calibration.eq = {1, -2, .5, 1, -1, .5};
                engine->targets.push(t);
                engine->process<double>(nullptr, 0, 0);
                engine->prepare(rate, e, d);
                double l[64]{}, r[64]{};
                l[0] = r[0] = .5;
                double *p[]{l, r};
                engine->process(p, 2, 64);
                for (int i = 0; i < 64; ++i)
                    impulse << rate << "," << e << "," << d << "," << i << "," << (i == 0 ? .5 : 0) << ","
                            << l[i] << "\n";
            }
}
