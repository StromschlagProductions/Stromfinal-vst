#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <charconv>
namespace {
double stateNumber(const juce::var &value) {
    const auto text = value.toString().toStdString();
    double result = 0;
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), result);
    if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size())
        return std::numeric_limits<double>::quiet_NaN();
    return result;
}
juce::AudioProcessorValueTreeState::ParameterLayout layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    auto percent = juce::AudioParameterFloatAttributes().withLabel("%").withStringFromValueFunction(
        [](float v, int) { return juce::String(v, 1); });
    p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"sf_enhance", 1}, "Enhance",
                                                      juce::NormalisableRange<float>(0, 100, 0.01f), 50,
                                                      percent));
    p.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"sf_warmth", 1}, "Warmth (retired, no effect)",
        juce::NormalisableRange<float>(0, 100, 0.01f), 20, percent.withAutomatable(false).withMeta(true)));
    p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"sf_output", 1}, "Output",
                                                      juce::NormalisableRange<float>(-24, 24, 0.01f), 0,
                                                      juce::AudioParameterFloatAttributes().withLabel("dB")));
    p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"sf_bypass", 1}, "Bypass", false));
    // Append; never reuse sf_warmth or change the old parameter order.
    p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"sf_dynamics", 1}, "Dynamics",
                                                      juce::NormalisableRange<float>(0, 100, 0.01f), 50,
                                                      percent));
    return p;
}
} // namespace
StromfinalProcessor::StromfinalProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      Thread("Stromfinal analysis"), parameters(*this, nullptr, "STROMFINAL_STATE", layout()) {
    enhance = parameters.getRawParameterValue("sf_enhance");
    dynamics = parameters.getRawParameterValue("sf_dynamics");
    output = parameters.getRawParameterValue("sf_output");
    bypass = parameters.getRawParameterValue("sf_bypass");
    setLatencySamples(0);
    startThread();
}
StromfinalProcessor::~StromfinalProcessor() {
    stopThread(2000);
}
void StromfinalProcessor::prepareToPlay(double sr, int) {
    engine.prepare(sr, enhance->load() * 0.01, dynamics->load() * 0.01, output->load(),
                   bypass->load() > 0.5f);
    setLatencySamples(0);
}
bool StromfinalProcessor::isBusesLayoutSupported(const BusesLayout &l) const {
    auto o = l.getMainOutputChannelSet();
    return (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()) &&
           o == l.getMainInputChannelSet();
}
void StromfinalProcessor::processBlock(juce::AudioBuffer<float> &b, juce::MidiBuffer &) {
    process(b);
}
void StromfinalProcessor::processBlock(juce::AudioBuffer<double> &b, juce::MidiBuffer &) {
    process(b);
}
void StromfinalProcessor::processBlockBypassed(juce::AudioBuffer<float> &b, juce::MidiBuffer &) {
    process(b, true);
}
void StromfinalProcessor::processBlockBypassed(juce::AudioBuffer<double> &b, juce::MidiBuffer &) {
    process(b, true);
}
juce::AudioProcessorParameter *StromfinalProcessor::getBypassParameter() const {
    return parameters.getParameter("sf_bypass");
}
juce::AudioProcessorEditor *StromfinalProcessor::createEditor() {
    return new StromfinalEditor(*this);
}
void StromfinalProcessor::run() {
    while (!threadShouldExit()) {
        serviceAnalysis();
        wait(20);
    }
}
void StromfinalProcessor::serviceAnalysis() {
    bool changed = false;
    {
        const juce::ScopedLock lock(analysisLock);
        const auto previousRevision = revision;
        int c = requested.exchange(0);
        if (allowBootstrap && !c) {
            allowBootstrap = false;
            if (!learner.calibration.learned && !learner.calibration.needsRelearn) {
                learner.start(true, true);
                pending = true;
            }
        }
        if (c)
            allowBootstrap = false;
        if (c == start) {
            learner.start();
            pending = true;
        } else if (c == cancel) {
            allowBootstrap = false;
            learner.cancel();
            pending = true;
        } else if (c == finish) {
            if (learner.finish())
                ++revision;
            pending = true;
        } else if (c == reset) {
            learner.reset();
            allowBootstrap = true;
            ++revision;
            pending = true;
        }
        stromfinal::Feature f;
        while (engine.features.pop(f)) {
            bool before = learner.isActive();
            if (learner.accept(f)) {
                ++revision;
                pending = true;
            }
            if (before != learner.isActive())
                pending = true;
        }
        if (pending) {
            stromfinal::Target t;
            t.calibration = learner.calibration;
            t.revision = revision;
            t.session = learner.session;
            t.learning = learner.isActive();
            if (engine.targets.push(t))
                pending = false;
        }
        status.store(int(learner.status));
        progress.store(float(learner.progress()));
        changed = previousRevision != revision;
    }
    if (changed)
        updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
}
stromfinal::Calibration StromfinalProcessor::calibration() const {
    const juce::ScopedLock lock(analysisLock);
    return learner.calibration;
}
void StromfinalProcessor::getStateInformation(juce::MemoryBlock &b) {
    auto state = parameters.copyState();
    state.setProperty("schema", 4, nullptr);
    // Read-only diagnostics for native VST3 integration reports; ignored on restore.
    state.setProperty("diagnosticLearnStatus", int(learnStatus()), nullptr);
    state.setProperty("diagnosticLearnProgress", learnProgress(), nullptr);
    state.setProperty("uiW", editorWidth(), nullptr);
    auto c = calibration();
    juce::ValueTree data("CALIBRATION");
    data.setProperty("architecture", stromfinal::Calibration::architecture, nullptr);
    data.setProperty("needsRelearn", c.needsRelearn, nullptr);
    data.setProperty("learned", c.learned, nullptr);
    data.setProperty("automatic", c.automatic, nullptr);
    for (int j = 0; j < 5; ++j)
        data.setProperty("makeup" + juce::String(j), c.makeupCurve[std::size_t(j)], nullptr);
    for (int j = 0; j < int(stromfinal::eqBands); ++j)
        data.setProperty("eq" + juce::String(j), c.eq[std::size_t(j)], nullptr);
    for (int j = 0; j < int(stromfinal::spectrumBands); ++j)
        data.setProperty("band" + juce::String(j), c.bandReference[std::size_t(j)], nullptr);
    for (int j = 0; j < 6; ++j)
        data.setProperty("group" + juce::String(j), c.groupReference[std::size_t(j)], nullptr);
    data.setProperty("threshold", c.threshold, nullptr);
    data.setProperty("makeup", c.makeup, nullptr);
    data.setProperty("inputP10", c.inputP10, nullptr);
    data.setProperty("inputP50", c.inputP50, nullptr);
    data.setProperty("inputP70", c.inputP70, nullptr);
    data.setProperty("inputP90", c.inputP90, nullptr);
    data.setProperty("detectorP10", c.detectorP10, nullptr);
    data.setProperty("detectorP50", c.detectorP50, nullptr);
    data.setProperty("detectorP70", c.detectorP70, nullptr);
    data.setProperty("detectorP90", c.detectorP90, nullptr);
    data.setProperty("crest", c.crest, nullptr);
    data.setProperty("dynamicRange", c.dynamicRange, nullptr);
    data.setProperty("correlation", c.correlation, nullptr);
    data.setProperty("sideRatio", c.sideRatio, nullptr);
    data.setProperty("seconds", c.validSeconds, nullptr);
    auto old = state.getChildWithName("CALIBRATION");
    if (old.isValid())
        state.removeChild(old, nullptr);
    state.addChild(data, -1, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, b);
}
void StromfinalProcessor::setStateInformation(const void *bytes, int count) {
    if (bytes == nullptr || count <= 0 || count > 1048576)
        return;
    auto xml = getXmlFromBinary(bytes, count);
    if (!xml || !xml->hasTagName("STROMFINAL_STATE"))
        return;
    const int schema = xml->getIntAttribute("schema", 0);
    if (schema != 1 && schema != 2 && schema != 3 && schema != 4)
        return;
    auto state = juce::ValueTree::fromXml(*xml);
    std::array<bool, 5> found{};
    constexpr std::array<const char *, 5> ids{"sf_enhance", "sf_warmth", "sf_output", "sf_bypass",
                                              "sf_dynamics"};
    for (auto child : state) {
        if (child.hasType("CALIBRATION"))
            continue;
        auto id = child["id"].toString();
        bool known = false;
        for (std::size_t j = 0; j < 5; ++j)
            if (id == ids[j]) {
                known = true;
                double v = stateNumber(child["value"]);
                if (found[j] || !std::isfinite(v))
                    return;
                if (((j < 2 || j == 4) && (v < 0 || v > 100)) || (j == 2 && (v < -24 || v > 24)) ||
                    (j == 3 && (v != 0 && v != 1)))
                    return;
                found[j] = true;
            }
        if (!known)
            return;
    }
    for (std::size_t j = 0; j < found.size(); ++j)
        if (!found[j] && !(schema < 4 && j == 4))
            return;
    if (schema < 4) {
        if (found[4])
            return; // A legacy state must not smuggle in a reinterpreted compressor macro.
        juce::ValueTree dynamicsState("PARAM");
        dynamicsState.setProperty("id", "sf_dynamics", nullptr);
        dynamicsState.setProperty("value", 0., nullptr);
        state.addChild(dynamicsState, -1, nullptr);
        state.setProperty("migration", "Legacy WARMTH ignored; DYNAMICS starts at zero; learn again",
                          nullptr);
    }
    auto data = state.getChildWithName("CALIBRATION");
    if (!data.isValid())
        return;
    stromfinal::Calibration c;
    if (schema < 4) {
        // Keep IDs and macros, explicitly invalidate obsolete calibration rather than reinterpret it.
        c.needsRelearn = true;
    } else {
        if (int(data.getProperty("architecture", 0)) != stromfinal::Calibration::architecture)
            return;
        const double needsRelearn = stateNumber(data["needsRelearn"]);
        if (needsRelearn != 0 && needsRelearn != 1)
            return;
        c.needsRelearn = needsRelearn == 1;
        const double learned = stateNumber(data["learned"]);
        if (learned != 0 && learned != 1)
            return;
        c.learned = learned == 1;
        const double automatic = stateNumber(data["automatic"]);
        if (automatic != 0 && automatic != 1)
            return;
        c.automatic = automatic == 1;
        for (int j = 0; j < 5; ++j)
            c.makeupCurve[std::size_t(j)] = stateNumber(data["makeup" + juce::String(j)]);
        auto number = [&](const juce::Identifier &key) {
            return data.hasProperty(key) ? stateNumber(data[key]) : std::numeric_limits<double>::quiet_NaN();
        };
        for (int j = 0; j < int(stromfinal::eqBands); ++j)
            c.eq[std::size_t(j)] = number("eq" + juce::String(j));
        for (int j = 0; j < int(stromfinal::spectrumBands); ++j)
            c.bandReference[std::size_t(j)] = number("band" + juce::String(j));
        for (int j = 0; j < 6; ++j)
            c.groupReference[std::size_t(j)] = number("group" + juce::String(j));
        c.threshold = number("threshold");
        c.makeup = number("makeup");
        c.inputP10 = number("inputP10");
        c.inputP50 = number("inputP50");
        c.inputP70 = number("inputP70");
        c.inputP90 = number("inputP90");
        c.detectorP10 = number("detectorP10");
        c.detectorP50 = number("detectorP50");
        c.detectorP70 = number("detectorP70");
        c.detectorP90 = number("detectorP90");
        c.crest = number("crest");
        c.dynamicRange = number("dynamicRange");
        c.correlation = number("correlation");
        c.sideRatio = number("sideRatio");
        c.validSeconds = number("seconds");
    }
    if (!c.valid())
        return;
    {
        const juce::ScopedLock lock(analysisLock);
        allowBootstrap = false;
        learner.cancel();
        learner.calibration = c;
        learner.status = c.needsRelearn ? stromfinal::LearnStatus::relearn
                                        : (c.learned ? stromfinal::LearnStatus::calibrated
                                                     : stromfinal::LearnStatus::ready);
        ++revision;
        pending = true;
    }
    parameters.replaceState(state);
    uiWidth.store(std::clamp(int(state.getProperty("uiW", 660)), 240, 1320));
}
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
    return new StromfinalProcessor();
}
