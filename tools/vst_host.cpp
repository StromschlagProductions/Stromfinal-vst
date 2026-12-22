// Offline integration host: loads the REAL VST3 bundle, clicks its real LEARN button,
// exercises automation and saves actual processor state. Not part of the plugin.
#if defined(_WIN32) && !defined(NOMINMAX)
#define NOMINMAX
#endif
#include "SignalFixture.h"
#include <fstream>
#include <iostream>
#include <juce_audio_processors/juce_audio_processors.h>
#if JUCE_WINDOWS
#include <windows.h>
#else
#include <dlfcn.h>
#endif
namespace {
void require(bool result, const char *text) {
    if (!result)
        throw std::runtime_error(text);
}
void pump(int ms) {
    juce::MessageManager::getInstance()->runDispatchLoopUntil(ms);
}
void focus(juce::AudioProcessorEditor &editor) {
    editor.toFront(true);
    editor.grabKeyboardFocus();
    pump(250);
#if JUCE_WINDOWS
    auto window = static_cast<HWND>(editor.getPeer()->getNativeHandle());
    BringWindowToTop(window);
    SetForegroundWindow(window);
    SetFocus(window);
#else
    auto *lib = dlopen("libX11.so.6", RTLD_NOW);
    require(lib, "X11 runtime missing");
    auto open = reinterpret_cast<void *(*)(const char *)>(dlsym(lib, "XOpenDisplay"));
    auto raise = reinterpret_cast<int (*)(void *, unsigned long)>(dlsym(lib, "XRaiseWindow"));
    auto setFocus =
        reinterpret_cast<int (*)(void *, unsigned long, int, unsigned long)>(dlsym(lib, "XSetInputFocus"));
    auto sync = reinterpret_cast<int (*)(void *, int)>(dlsym(lib, "XSync"));
    auto close = reinterpret_cast<int (*)(void *)>(dlsym(lib, "XCloseDisplay"));
    require(open && raise && setFocus && sync && close, "X11 focus symbols missing");
    void *display = open(nullptr);
    require(display, "X11 display missing");
    auto window = reinterpret_cast<std::uintptr_t>(editor.getPeer()->getNativeHandle());
    raise(display, window);
    setFocus(display, window, 2, 0);
    sync(display, 0);
    close(display);
    dlclose(lib);
#endif
    pump(250);
}
void click(juce::Point<float> screen) {
    juce::Desktop::getInstance().getMainMouseSource().setScreenPosition(screen);
    pump(50);
#if JUCE_WINDOWS
    INPUT event{};
    event.type = INPUT_MOUSE;
    event.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    require(SendInput(1, &event, sizeof(INPUT)) == 1, "SendInput down failed");
    pump(80);
    event.mi.dwFlags = MOUSEEVENTF_LEFTUP;
    require(SendInput(1, &event, sizeof(INPUT)) == 1, "SendInput up failed");
#else
    auto *x11 = dlopen("libX11.so.6", RTLD_NOW);
    auto *xtst = dlopen("libXtst.so.6", RTLD_NOW);
    require(x11 && xtst, "XTest runtime missing");
    auto open = reinterpret_cast<void *(*)(const char *)>(dlsym(x11, "XOpenDisplay"));
    auto button =
        reinterpret_cast<int (*)(void *, unsigned, int, unsigned long)>(dlsym(xtst, "XTestFakeButtonEvent"));
    auto flush = reinterpret_cast<int (*)(void *)>(dlsym(x11, "XFlush"));
    auto close = reinterpret_cast<int (*)(void *)>(dlsym(x11, "XCloseDisplay"));
    require(open && button && flush && close, "XTest symbols missing");
    void *display = open(nullptr);
    require(display, "X11 unavailable");
    button(display, 1, 1, 0);
    flush(display);
    pump(80);
    button(display, 1, 0, 0);
    flush(display);
    close(display);
    dlclose(xtst);
    dlclose(x11);
#endif
    pump(150);
}
juce::AudioProcessorParameter *parameter(juce::AudioPluginInstance &p, const char *name) {
    for (auto *x : p.getParameters())
        if (x->getName(64).equalsIgnoreCase(name))
            return x;
    throw std::runtime_error("Macro parameter missing");
}
void macros(juce::AudioPluginInstance &p, double e, double w) {
    parameter(p, "Enhance")->setValueNotifyingHost(float(e));
    auto name = (p.getPluginDescription().version.startsWith("0.4") || p.getPluginDescription().version.startsWith("1.")) ? "Dynamics" : "Warmth";
    parameter(p, name)->setValueNotifyingHost(float(w));
    if (p.getPluginDescription().version.startsWith("1.1"))
        parameter(p, "Loudness")->setValueNotifyingHost(0);
    parameter(p, "Output")->setValueNotifyingHost(0.5f);
    parameter(p, "Bypass")->setValueNotifyingHost(0);
    pump(20);
}
std::unique_ptr<juce::XmlElement> processorState(juce::AudioPluginInstance &p) {
    juce::MemoryBlock state;
    p.getStateInformation(state);
    auto root = juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
    require(root && root->hasTagName("VST3PluginState"), "VST3 host state missing");
    auto *component = root->getChildByName("IComponent");
    require(component, "VST3 component state missing");
    juce::MemoryBlock raw;
    require(raw.fromBase64Encoding(component->getAllSubText()), "VST3 component decode failed");
    auto xml = juce::AudioProcessor::getXmlFromBinary(raw.getData(), int(raw.getSize()));
    require(xml && xml->hasTagName("STROMFINAL_STATE"), "Actual Stromfinal processor state missing");
    return xml;
}
fixture::Stereo process(juce::AudioPluginInstance &p, const fixture::Stereo &input, bool discard = false) {
    fixture::Stereo output = input;
    juce::AudioBuffer<float> block(2, 512);
    juce::MidiBuffer midi;
    for (std::size_t offset = 0; offset < input.left.size(); offset += 512) {
        int n = int(std::min(std::size_t(512), input.left.size() - offset));
        block.setSize(2, n, false, false, true);
        for (int i = 0; i < n; ++i) {
            block.setSample(0, i, float(input.left[offset + std::size_t(i)]));
            block.setSample(1, i, float(input.right[offset + std::size_t(i)]));
        }
        p.processBlock(block, midi);
        if (!discard)
            for (int i = 0; i < n; ++i) {
                output.left[offset + std::size_t(i)] = block.getSample(0, i);
                output.right[offset + std::size_t(i)] = block.getSample(1, i);
            }
        if (offset % (512 * 128) == 0)
            pump(1);
    }
    return output;
}
} // namespace
int auditMain(int argc, char **argv) {
    try {
        require(argc == 3 || argc == 4,
                "Usage: Vst3Integration bundle output-directory [orchestra-reference.f32]");
        juce::ScopedJuceInitialiser_GUI gui;
        juce::File folder(juce::String::fromUTF8(argv[2]));
        folder.createDirectory();
        juce::VST3PluginFormat format;
        juce::OwnedArray<juce::PluginDescription> descriptions;
        format.findAllTypesForFile(descriptions, juce::String::fromUTF8(argv[1]));
        require(descriptions.size() == 1, "Expected one real VST3 effect");
        auto &desc = *descriptions[0];
        require(desc.name == "Stromfinal", "Wrong plugin loaded");
        const bool legacy = desc.version.startsWith("0.1");
        std::ofstream csv(folder.getChildFile("vst3-integration.csv").getFullPathName().toStdString());
        csv << "version,input_rms_dbfs,threshold,work_gain_db,enhance_percent,second_macro_percent,matched_"
               "difference_db\n";
        double firstEnhance = -999, firstWarmth = -999;
        for (double level : {-35., -25., -18., -12.}) {
            juce::String error;
            auto p = format.createInstanceFromDescription(desc, 48000, 512, error);
            require(p != nullptr, error.toRawUTF8());
            p->setNonRealtime(true);
            macros(*p, 0, 0);
            p->prepareToPlay(48000, 512);
            require(p->getLatencySamples() == 0, "VST3 host latency nonzero");
            fixture::Stereo impulse;
            impulse.left.assign(64, 0);
            impulse.right.assign(64, 0);
            impulse.left[0] = impulse.right[0] = 0.125;
            auto neutralImpulse = process(*p, impulse);
            require(neutralImpulse.left == impulse.left, "Actual VST3 neutral impulse changed/delayed");
            macros(*p, .5, .2);
            p->prepareToPlay(48000, 512);
            auto activeImpulse = process(*p, impulse);
            require(std::abs(activeImpulse.left[0]) > 1e-8, "Actual VST3 active signal transport delayed");
            macros(*p, 0, 0);
            p->prepareToPlay(48000, 512);
            auto input = argc == 4 ? fixture::readRaw(argv[3]) : fixture::music(32, 48000, level);
            if (argc == 4) {
                double scale = stromfinal::gain(level) / fixture::rms(input), peak = 0;
                for (auto *channel : {&input.left, &input.right})
                    for (auto &v : *channel) {
                        v *= scale;
                        peak = std::max(peak, std::abs(v));
                    }
                if (peak >= 1) {
                    std::cout << "SKIP real material at " << level << " dBFS RMS: would clip\n";
                    continue;
                }
            }
            auto dense = fixture::dense(input);
            std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
            require(editor != nullptr, "Real VST3 editor missing");
            editor->addToDesktop(0);
            editor->setTopLeftPosition(25, 25);
            editor->setVisible(true);
            focus(*editor);
            auto bounds = editor->getScreenBounds();
            std::cout << "VST3 " << desc.version << " level " << level << " editor " << bounds.toString()
                      << std::endl;
            double baseHeight = legacy ? 860 : 804, buttonY = legacy ? 818 : 763;
            if (juce::SystemStats::getEnvironmentVariable("STROMFINAL_HOST_DEBUG_HOLD", {}) == "1")
                pump(10000);
            click({float(bounds.getX() + bounds.getWidth() * 117.0 / 660),
                   float(bounds.getY() + bounds.getHeight() * buttonY / baseHeight)});
            if (!legacy) {
                auto started = processorState(*p);
                for (int wait = 0; wait < 50 && started->getIntAttribute("diagnosticLearnStatus", -1) != 1;
                     ++wait) {
                    pump(20);
                    started = processorState(*p);
                }
                if (started->getIntAttribute("diagnosticLearnStatus", -1) == 0 ||
                    started->getIntAttribute("diagnosticLearnStatus", -1) == 7) {
                    std::cout << "Retrying OS LEARN input after desktop startup" << std::endl;
                    focus(*editor);
                    click({float(bounds.getX() + bounds.getWidth() * 117.0 / 660),
                           float(bounds.getY() + bounds.getHeight() * buttonY / baseHeight)});
                    for (int wait = 0; wait < 50; ++wait) {
                        started = processorState(*p);
                        if (started->getIntAttribute("diagnosticLearnStatus", -1) == 1)
                            break;
                        pump(20);
                    }
                }
                started->writeTo(folder.getChildFile("learn-start-" + juce::String(int(level)) + ".xml"));
                require(started->getIntAttribute("diagnosticLearnStatus", -1) == 1,
                        "Real OS click did not start LEARN");
            }
            process(*p, input, true);
            pump(250);
            auto actual = processorState(*p);
            require(actual->getChildByName("CALIBRATION"), "Calibration state missing");
            actual->writeTo(folder.getChildFile("learn-analyzed-" + juce::String(int(level)) + ".xml"));
            if (!legacy && !actual->getChildByName("CALIBRATION")->getBoolAttribute("learned")) {
                require(actual->getIntAttribute("diagnosticLearnStatus", -1) == 1,
                        "LEARN stopped before FINISH; see analyzed state");
                focus(*editor);
                click({float(bounds.getX() + bounds.getWidth() * 117.0 / 660),
                       float(bounds.getY() + bounds.getHeight() * buttonY / baseHeight)});
                actual = processorState(*p);
                for (int wait = 0; wait < 50 && actual->getIntAttribute("diagnosticLearnStatus", -1) == 1;
                     ++wait) {
                    pump(20);
                    actual = processorState(*p);
                }
                if (actual->getIntAttribute("diagnosticLearnStatus", -1) == 1) {
                    std::cout << "Retrying OS FINISH input; analyzer still learning" << std::endl;
                    focus(*editor);
                    click({float(bounds.getX() + bounds.getWidth() * 117.0 / 660),
                           float(bounds.getY() + bounds.getHeight() * buttonY / baseHeight)});
                    for (int wait = 0; wait < 50; ++wait) {
                        actual = processorState(*p);
                        if (actual->getIntAttribute("diagnosticLearnStatus", -1) != 1)
                            break;
                        pump(20);
                    }
                }
            }
            actual->writeTo(
                folder.getChildFile("actual-processor-state-" + juce::String(int(level)) + ".xml"));
            auto *cal = actual->getChildByName("CALIBRATION");
            require(cal && cal->getBoolAttribute("learned"), "Real LEARN click/analysis did not calibrate");
            require(legacy || actual->getIntAttribute("diagnosticLearnStatus", -1) == 2,
                    "Real LEARN did not reach calibrated state");
            actual->writeTo(
                folder.getChildFile("actual-processor-state-" + juce::String(int(level)) + ".xml"));
            double threshold = cal->getDoubleAttribute("threshold"),
                   work = cal->getDoubleAttribute("workGainDb", 0);
            for (int mode = 0; mode < 2; ++mode)
                for (double percent : {0., 25., 50., 75., 100.}) {
                    double e = mode == 0 ? percent / 100 : 0, w = mode == 1 ? percent / 100 : 0;
                    macros(*p, e, w);
                    p->prepareToPlay(48000, 512);
                    auto warmup = dense;
                    warmup.left.resize(96256);
                    warmup.right.resize(96256);
                    process(*p, warmup, true);
                    auto output = process(*p, dense);
                    double difference = fixture::matchedDifference(dense, output);
                    csv << desc.version << "," << level << "," << threshold << "," << work << "," << e * 100
                        << "," << w * 100 << "," << difference << "\n";
                    double outputPeak = 0;
                    for (double v : output.left)
                        outputPeak = std::max(outputPeak, std::abs(v));
                    // The peak protection is level dependent by design; compare invariance below its knee.
                    const bool guarded =
                        desc.version.startsWith("1.1") &&
                        outputPeak > .99 * stromfinal::gain(stromfinal::PeakProtect::kneeDb);
                    if (!legacy && percent == 100 && !guarded) {
                        require(std::isfinite(difference), "Actual VST3 macro output is invalid");
                        double &first = mode == 0 ? firstEnhance : firstWarmth;
                        if (first == -999)
                            first = difference;
                        else
                            require((difference < -100 && first < -100) ||
                                        std::abs(difference - first) < 0.15,
                                    "Actual VST3 calibration is not level-invariant");
                    }
                }
            editor->setVisible(false);
            editor.reset();
            p->releaseResources();
            p.reset();
            pump(50);
        }
        std::cout << "SUCCESS actual VST3 " << desc.version
                  << "; real editor LEARN input, actual state, all macro positions and all non-clipping work "
                     "levels; "
                     "host latency 0\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "FAILED actual VST3: " << e.what() << "\n";
        return 1;
    }
}
class IntegrationApplication final : public juce::JUCEApplication {
  public:
    const juce::String getApplicationName() override { return "Stromfinal VST3 integration"; }
    const juce::String getApplicationVersion() override { return "0.2"; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void initialise(const juce::String &) override {
        std::vector<std::string> arguments{"Vst3Integration"};
        for (const auto &arg : getCommandLineParameterArray())
            arguments.push_back(arg.toStdString());
        std::vector<char *> pointers;
        for (auto &arg : arguments)
            pointers.push_back(arg.data());
        setApplicationReturnValue(auditMain(int(pointers.size()), pointers.data()));
        quit();
    }
    void shutdown() override {}
};
int main(int argc, char **argv) {
    juce::JUCEApplicationBase::createInstance = []() -> juce::JUCEApplicationBase * {
        return new IntegrationApplication();
    };
    std::vector<const char *> arguments(argv, argv + argc);
    return juce::JUCEApplicationBase::main(argc, arguments.data());
}
