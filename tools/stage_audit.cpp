// Current v0.4 DEV: genuine isolated and combined renders. No extra VST3 controls.
#include "SignalFixture.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
namespace fs = std::filesystem;
int main(int argc, char **argv) {
    try {
        if (argc < 3 || argc > 6)
            throw std::runtime_error(
                "StageAudit input.f32 output-directory [sample-rate] [native-only] [learn.f32]");
        auto input = fixture::readRaw(argv[1], argc >= 4 ? std::stod(argv[3]) : 48000);
        fs::path out(argv[2]);
        fs::create_directories(out);
        std::ofstream rows(out / "stages.csv"), cal(out / "calibrations.csv"),
            response(out / "eq-response.csv");
        rows << std::setprecision(12)
             << "condition,input_rms,enhance,dynamics,mean_gr,max_gr,raw_rms_delta,peak_dbfs,matched_"
                "difference_db\n";
        cal << std::setprecision(12)
            << "condition,input_rms,detector_p10,detector_p50,detector_p70,detector_p90,threshold,makeup25,"
               "makeup50,makeup75,makeup100,eq0,eq1,eq2,eq3,eq4,eq5\n";
        response << "condition,enhance,frequency_hz,gain_db\n";
        std::vector<double> levels{stromfinal::db(fixture::rms(input))};
        if (argc < 5)
            levels.insert(levels.end(), {-35., -25., -18., -12.});
        bool first = true;
        for (double level : levels) {
            bool exportAudio = first;
            first = false;
            auto s = input;
            double scale = stromfinal::gain(level) / fixture::rms(s), peak = 0;
            for (auto *ch : {&s.left, &s.right})
                for (auto &x : *ch) {
                    x *= scale;
                    peak = std::max(peak, std::abs(x));
                }
            auto key = exportAudio ? std::string("native") : std::to_string(int(level));
            if (peak >= 1) {
                rows << key << "," << level << ",SKIP:input would clip\n";
                continue;
            }
            auto c = fixture::learn(argc == 6 ? fixture::readRaw(argv[5], input.rate) : s);
            if (!c.learned)
                throw std::runtime_error("LEARN rejected source");
            cal << key << "," << level << "," << c.detectorP10 << "," << c.detectorP50 << "," << c.detectorP70
                << "," << c.detectorP90 << "," << c.threshold;
            for (int i = 1; i <= 4; ++i)
                cal << "," << c.makeupCurve[std::size_t(i)];
            for (double eq : c.eq)
                cal << "," << eq;
            cal << "\n";
            for (double e : {0., .25, .5, .75, 1.}) {
                std::array<stromfinal::ToneFilter, stromfinal::eqBands> filters;
                for (std::size_t b = 0; b < filters.size(); ++b) {
                    filters[b].prepare(s.rate, stromfinal::eqHz[b]);
                    filters[b].set(c.eq[b] * stromfinal::enhanceAmount(e), stromfinal::eqQ[b],
                                   stromfinal::shapeFor(b));
                }
                for (int i = 0; i < 160; ++i) {
                    double f = 20 * std::pow(std::min(20000., s.rate * .45) / 20, double(i) / 159), m = 1;
                    for (auto &filter : filters)
                        m *= filter.magnitude(s.rate, f);
                    response << key << "," << e * 100 << "," << f << "," << stromfinal::db(m) << "\n";
                }
            }
            for (int mode = 0; mode < 3; ++mode)
                for (double v : {0., .25, .5, .75, 1.}) {
                    double e = mode == 1 ? 0 : v, d = mode == 0 ? 0 : v;
                    if (v == 0 && mode != 0)
                        continue;
                    auto rendered = fixture::render(s, c, e, d);
                    double peakOut = 0;
                    for (auto *ch : {&rendered.output.left, &rendered.output.right})
                        for (auto x : *ch)
                            peakOut = std::max(peakOut, std::abs(x));
                    rows << key << "," << level << "," << e * 100 << "," << d * 100 << "," << rendered.meanGr
                         << "," << rendered.maxGr << ","
                         << stromfinal::db(fixture::rms(rendered.output) / fixture::rms(s)) << ","
                         << stromfinal::db(peakOut) << "," << fixture::matchedDifference(s, rendered.output)
                         << "\n";
                    auto name = "e" + std::to_string(int(e * 100)) + "-d" + std::to_string(int(d * 100));
                    if (exportAudio) {
                        std::ofstream raw(out / (name + ".f32"), std::ios::binary);
                        for (std::size_t i = 0; i < s.left.size(); ++i) {
                            float frame[]{float(rendered.output.left[i]), float(rendered.output.right[i])};
                            raw.write(reinterpret_cast<char *>(frame), sizeof(frame));
                        }
                        std::ofstream trace(out / (name + "-trace.csv"));
                        trace << "seconds,gr_db,input_peak,output_peak,eq0,eq1,eq2,eq3,eq4,eq5\n";
                        for (std::size_t i = 0; i < rendered.trace.size(); ++i) {
                            const auto &m = rendered.trace[i];
                            trace << (i + 1) * .1 << "," << m.gr << ","
                                  << std::max(m.inputPeak[0], m.inputPeak[1]) << ","
                                  << std::max(m.peak[0], m.peak[1]);
                            for (auto x : m.eq)
                                trace << "," << x;
                            trace << "\n";
                        }
                    }
                }
        }
        std::cout << "SUCCESS current isolated EQ/dynamics audit: " << out << "\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
