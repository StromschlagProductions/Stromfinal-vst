#pragma once
#include "Learn.h"
#include <juce_audio_processors/juce_audio_processors.h>
class StromfinalProcessor final : public juce::AudioProcessor, private juce::Thread {
  public:
    StromfinalProcessor();
    ~StromfinalProcessor() override;
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    void processBlock(juce::AudioBuffer<double> &, juce::MidiBuffer &) override;
    void processBlockBypassed(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    void processBlockBypassed(juce::AudioBuffer<double> &, juce::MidiBuffer &) override;
    bool supportsDoublePrecisionProcessing() const override { return true; }
    juce::AudioProcessorParameter *getBypassParameter() const override;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Stromfinal"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::AudioProcessorValueTreeState parameters;
    stromfinal::Engine engine;
    enum Command { start = 1, cancel = 2, finish = 3, reset = 4 };
    void command(Command c) noexcept { requested.store(int(c)); }
    stromfinal::Calibration calibration() const;
    stromfinal::LearnStatus learnStatus() const noexcept { return stromfinal::LearnStatus(status.load()); }
    float learnProgress() const noexcept { return progress.load(); }
    // Concrete style in use; with STYLE on AUTO the detected one, or 0 before anything was learned.
    int activeStyle() const noexcept { return shownStyle.load(); }
    int chosenStyle() const noexcept { return int(style->load() + 0.5f); }
    int editorWidth() const noexcept { return uiWidth.load(); }
    void rememberEditorWidth(int w) {
        const int next = std::clamp(w, 240, 1320);
        if (uiWidth.exchange(next) != next)
            updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
    }
    // Deterministic non-audio pump for offline tests/screenshots; worker shares the same lock.
    void serviceAnalysis();

  private:
    void run() override;
    template <class T> void process(juce::AudioBuffer<T> &b, bool hostBypass = false) {
        juce::ScopedNoDenormals denormals;
        engine.setParameters(enhance->load() * 0.01, dynamics->load() * 0.01, output->load(),
                             hostBypass || bypass->load() > 0.5f, loudness->load() * 0.01);
        engine.process(b.getArrayOfWritePointers(), b.getNumChannels(), b.getNumSamples());
    }
    std::atomic<float> *enhance = nullptr;
    std::atomic<float> *dynamics = nullptr;
    std::atomic<float> *output = nullptr;
    std::atomic<float> *bypass = nullptr;
    std::atomic<float> *style = nullptr;
    std::atomic<float> *loudness = nullptr;
    mutable juce::CriticalSection analysisLock;
    stromfinal::Learner learner;
    unsigned revision = 1;
    bool pending = true, allowBootstrap = true, immediate = false;
    std::atomic<int> requested{0}, status{0}, uiWidth{660}, shownStyle{0};
    std::atomic<float> progress{0};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StromfinalProcessor)
};
