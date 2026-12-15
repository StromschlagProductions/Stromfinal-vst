// Offline stage isolation. This executable is never linked into Stromfinal.vst3.
#include "SignalFixture.h"
#include "legacy02/Learn.h"
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
namespace fs = std::filesystem;
legacy02::Calibration learn02(const fixture::Stereo &s) {
    auto e = std::make_unique<legacy02::Engine>();
    legacy02::Learner l;
    e->prepare(s.rate, 0, 0);
    l.start();
    legacy02::Target t;
    t.learning = true;
    t.session = l.session;
    t.revision = 1;
    e->targets.push(t);
    double a[512]{}, b[512]{};
    double *p[]{a, b};
    for (std::size_t at = 0; at < s.left.size(); at += 512) {
        int n = int(std::min(std::size_t(512), s.left.size() - at));
        std::copy_n(s.left.data() + at, n, a);
        std::copy_n(s.right.data() + at, n, b);
        e->process(p, 2, n);
        legacy02::Feature f;
        while (e->features.pop(f))
            l.accept(f);
    }
    if (l.isActive())
        l.finish();
    if (!l.calibration.learned)
        throw std::runtime_error("Legacy learning rejected source");
    return l.calibration;
}
fixture::Render render02(const fixture::Stereo &s, const legacy02::Calibration &c,
                         legacy02::Engine::Stages stages, double enhance, double warmth, double output = 0,
                         bool bypass = false) {
    auto e = std::make_unique<legacy02::Engine>();
    e->stages = stages;
    e->prepare(s.rate, enhance, warmth, output, bypass);
    legacy02::Target t;
    t.calibration = c;
    t.revision = 99;
    e->targets.push(t);
    fixture::Render result;
    result.output = s;
    const std::size_t pre = ((std::size_t(s.rate * 4) + 511) / 512) * 512;
    double a[512]{}, b[512]{};
    double *p[]{a, b};
    for (std::size_t at = 0; at < pre + s.left.size(); at += 512) {
        int n = int(std::min(std::size_t(512), pre + s.left.size() - at));
        for (int i = 0; i < n; ++i) {
            auto pos = at + std::size_t(i), source = pos < pre ? pos % s.left.size() : pos - pre;
            a[i] = s.left[source];
            b[i] = s.right[source];
        }
        e->process(p, 2, n);
        if (at >= pre) {
            auto offset = at - pre;
            std::copy_n(a, n, result.output.left.data() + offset);
            std::copy_n(b, n, result.output.right.data() + offset);
            result.meanGr += e->reduction() * n;
            result.maxGr = std::max(result.maxGr, e->reduction());
        }
    }
    result.meanGr /= s.left.size();
    return result;
}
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
    try {
        if (argc < 4 || argc > 7)
            throw std::runtime_error("StageAudit input.f32 output-directory material-name "
                                     "[learn-input.f32|-] [state02.txt|-] [sample-rate]");
        double rate = argc == 7 ? std::stod(argv[6]) : 48000;
        auto s = fixture::readRaw(argv[1], rate);
        fs::path out(argv[2]);
        fs::create_directories(out);
        std::string name = argv[3];
        auto learningInput = argc == 5 ? fixture::readRaw(argv[4]) : s;
        auto old = learn02(learningInput);
        std::map<std::string, double> saved;
        if (argc >= 6 && std::string(argv[5]) != "-") {
            std::ifstream state(argv[5]);
            std::string key;
            double value;
            while (state >> key >> value) {
                if (!std::isfinite(value) || saved.count(key))
                    throw std::runtime_error("Invalid legacy calibration table");
                saved[key] = value;
            }
            if (!state.eof() || saved.at("architecture") != 2 || saved.at("learned") != 1)
                throw std::runtime_error("Expected a complete learned v0.2 state");
            for (std::size_t j = 0; j < legacy02::eqBands; ++j)
                old.eq[j] = saved.at("eq" + std::to_string(j));
            for (std::size_t j = 0; j < legacy02::spectrumBands; ++j)
                old.bandReference[j] = saved.at("band" + std::to_string(j));
            for (std::size_t j = 0; j < 6; ++j)
                old.groupReference[j] = saved.at("group" + std::to_string(j));
            old.threshold = saved.at("threshold");
            old.makeup = saved.at("makeup");
            old.workGainDb = saved.at("workGainDb");
            old.inputP10 = saved.at("inputP10");
            old.inputP50 = saved.at("inputP50");
            old.inputP70 = saved.at("inputP70");
            old.inputP90 = saved.at("inputP90");
            old.detectorP10 = saved.at("detectorP10");
            old.detectorP50 = saved.at("detectorP50");
            old.detectorP70 = saved.at("detectorP70");
            old.detectorP90 = saved.at("detectorP90");
            old.crest = saved.at("crest");
            old.dynamicRange = saved.at("dynamicRange");
            old.correlation = saved.at("correlation");
            old.sideRatio = saved.at("sideRatio");
            old.validSeconds = saved.at("seconds");
            if (!old.valid())
                throw std::runtime_error("Invalid old calibration ranges");
        }
        auto current = fixture::learn(learningInput);
        if (!current.learned || !current.valid())
            throw std::runtime_error("Current learning rejected source");
        std::ofstream cal(out / "calibrations.csv");
        cal << std::setprecision(12)
            << "version,input_p70,detector_p90,threshold,work_gain,makeup,eq0,eq1,eq2,eq3,eq4,eq5\n";
        auto row = [&](const char *version, const auto &c) {
            cal << version << "," << c.inputP70 << "," << c.detectorP90 << "," << c.threshold << ","
                << c.workGainDb << "," << c.makeup;
            for (double v : c.eq)
                cal << "," << v;
            cal << "\n";
        };
        row("0.2", old);
        row("current", current);
        raw(out / "dry.f32", s);
        std::ofstream csv(out / "stages.csv");
        csv << std::setprecision(12)
            << "material,file,version,stage,enhance,warmth,input_rms,output_rms,input_peak,output_peak,mean_"
               "gr,max_gr,rms_matched_difference\n";
        auto write = [&](std::string file, std::string version, std::string stage, double e, double w,
                         const fixture::Render &r) {
            raw(out / (file + ".f32"), r.output);
            csv << name << "," << file << "," << version << "," << stage << "," << e * 100 << "," << w * 100
                << "," << stromfinal::db(fixture::rms(s)) << "," << stromfinal::db(fixture::rms(r.output))
                << "," << stromfinal::db(peak(s)) << "," << stromfinal::db(peak(r.output)) << "," << r.meanGr
                << "," << r.maxGr << "," << fixture::matchedDifference(s, r.output) << "\n";
        };
        for (const std::string stage : {"static", "eq", "clarity", "polish", "glue", "warmth", "full"}) {
            legacy02::Engine::Stages mask;
            mask.eq = mask.clarity = mask.polish = mask.warmth = mask.glue = false;
            double e = .5, w = 0;
            if (stage == "static") {
                mask.eq = true;
                mask.gates = false;
            }
            if (stage == "eq")
                mask.eq = true;
            if (stage == "clarity")
                mask.clarity = true;
            if (stage == "polish")
                mask.polish = true;
            if (stage == "glue")
                mask.glue = true;
            if (stage == "warmth") {
                mask.warmth = true;
                e = 0;
                w = .5;
            }
            if (stage == "full") {
                mask = {};
                w = .2;
            }
            write("02-" + stage + "-50", "0.2", stage, e, w, render02(s, old, mask, e, w));
        }
        legacy02::Engine::Stages all;
        write("02-full-100", "0.2", "full", 1, 1, render02(s, old, all, 1, 1));
        legacy02::Engine::Stages only;
        only.eq = only.clarity = only.polish = only.glue = false;
        write("02-warmth-100", "0.2", "warmth", 0, 1, render02(s, old, only, 0, 1));
        for (int mode = 0; mode < 2; ++mode)
            for (double p : {0., .25, .5, .75, 1.}) {
                double e = mode == 0 ? p : 0, w = mode == 1 ? p : 0;
                std::string file =
                    "03-e" + std::to_string(int(e * 100)) + "-w" + std::to_string(int(w * 100));
                write(file, "0.3", mode ? "warmth" : "enhance", e, w, fixture::render(s, current, e, w));
            }
        write("03-e50-w20", "0.3", "full", .5, .2, fixture::render(s, current, .5, .2));
        write("03-e100-w100", "0.3", "full", 1, 1, fixture::render(s, current, 1, 1));
        if (!saved.empty()) {
            double e = saved.at("sf_enhance") * .01, w = saved.at("sf_warmth") * .01,
                   o = saved.at("sf_output");
            bool bypass = saved.at("sf_bypass") != 0;
            write("02-saved-state-full", "0.2", "saved_state_full", e, w,
                  render02(s, old, all, e, w, o, bypass));
            legacy02::Engine::Stages off;
            off.eq = off.clarity = off.polish = off.warmth = off.glue = false;
            write("02-saved-output-only", "0.2", "saved_output_only", e, w,
                  render02(s, old, off, e, w, o, bypass));
        }
        write("03-e50-w50", "0.3", "full", .5, .5, fixture::render(s, current, .5, .5));
        std::cout << "SUCCESS stage audit " << name
                  << "; real input, isolated legacy modules and current macros\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "FAILED " << e.what() << "\n";
        return 1;
    }
}
