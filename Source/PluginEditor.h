#pragma once
#include "EditorGeometry.h"
#include "LiveSeries.h"
#include "PluginProcessor.h"
class StromfinalEditor final : public juce::AudioProcessorEditor, private juce::Timer {
  public:
    explicit StromfinalEditor(StromfinalProcessor &);
    ~StromfinalEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(live::chassis); }
    void resized() override;
    void refreshVisualisation() { timerCallback(); }
    juce::StringArray layoutProblems() const;
    float contentScale() const noexcept { return scale; }

  private:
    struct Content final : juce::Component {
        StromfinalEditor &owner;
        explicit Content(StromfinalEditor &o) : owner(o) {}
        void paint(juce::Graphics &g) override { owner.paintContent(g); }
    };
    void timerCallback() override;
    void paintContent(juce::Graphics &);
    void drawTonal(juce::Graphics &);
    void drawGlue(juce::Graphics &);
    void drawMeters(juce::Graphics &);
    std::vector<live::Caption> captions() const;
    juce::String finding() const;
    int fit(int) const;
    StromfinalProcessor &processor;
    live::Look look;
    Content content{*this};
    juce::Slider enhance, dynamics, loudness, output;
    juce::ComboBox style;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> styleAttachment;
    juce::TextButton learn{"LEARN MIX"}, cancel{"CANCEL"}, reset{"RESET"}, compare{"BYPASS"};
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 4> attachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    juce::TooltipWindow tips{this, 600};
    juce::Image logo;
    stromfinal::Meter meter{};
    float needle = 0, scale = 1;
    bool sizeReady = false, hasSpectrum = false;
    int clipHold = 0, limitHold = 0, idleTicks = 0;
    double zoneOffset = 0;
    bool zoneReady = false;
    juce::Rectangle<int> lastUserArea;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StromfinalEditor)
};
