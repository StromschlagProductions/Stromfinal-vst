#include "PluginEditor.h"
#include <BinaryData.h>
namespace {
const auto latencyBadge = live::ZeroLatencyBadge::alignedRight(636, 67.5f);
const juce::Rectangle<float> tonalBox(24, 144, 612, 218), plot(68, 200, 510, 118), glueBox(24, 376, 612, 188);
float fx(double hz) {
    return plot.getX() + plot.getWidth() * float(std::log(hz / 20) / std::log(1000));
}
} // namespace
StromfinalEditor::StromfinalEditor(StromfinalProcessor &p) : AudioProcessorEditor(p), processor(p) {
    setLookAndFeel(&look);
    addAndMakeVisible(content);
    logo =
        juce::ImageCache::getFromMemory(BinaryData::stromschlaglogo_png, BinaryData::stromschlaglogo_pngSize);
    auto setup = [this](juce::Slider &s, const char *name, const char *tooltip, double def,
                        const char *suffix) {
        content.addAndMakeVisible(s);
        s.setName(name);
        s.setTooltip(juce::String::fromUTF8(tooltip));
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f,
                              true);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 134, 30);
        s.setTextValueSuffix(suffix);
        s.setDoubleClickReturnValue(true, def);
    };
    setup(enhance, "Enhance",
          "Tonkorrektur, Clarity und VCA-Kompression. Keine Lautheitsnormalisierung. Doppelklick: 50 %.", 50,
          " %");
    setup(warmth, "Warmth", "Dezente, bandbegrenzte harmonische Wärme. Doppelklick: 20 %.", 20, " %");
    setup(output, "Output", "Ausgangsverstärkung −24 bis +24 dB. Keine Spitzenbegrenzung. Doppelklick: 0 dB.",
          0, " dB");
    attachments[0] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        p.parameters, "sf_enhance", enhance);
    attachments[1] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        p.parameters, "sf_warmth", warmth);
    attachments[2] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        p.parameters, "sf_output", output);
    for (auto *b : {&learn, &cancel, &reset, &compare}) {
        content.addAndMakeVisible(*b);
        b->setColour(juce::TextButton::buttonOnColourId, live::selected);
    }
    learn.onClick = [this] {
        processor.command(processor.learnStatus() == stromfinal::LearnStatus::learning
                              ? StromfinalProcessor::finish
                              : StromfinalProcessor::start);
    };
    cancel.onClick = [this] { processor.command(StromfinalProcessor::cancel); };
    reset.onClick = [this] { processor.command(StromfinalProcessor::reset); };
    compare.setClickingTogglesState(true);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        p.parameters, "sf_bypass", compare);
    learn.setTooltip(
        juce::String::fromUTF8("30 Sekunden repräsentative Musik analysieren. Stille verlängert die Analyse "
                               "bis 60 Sekunden. FINISH beendet nach mindestens 10 Sekunden Nutzsignal."));
    cancel.setTooltip(
        juce::String::fromUTF8("Analyse abbrechen; letzte gültige Kalibrierung bleibt erhalten."));
    reset.setTooltip(juce::String::fromUTF8(
        "Kalibrierung auf Werkseinstellungen zurücksetzen. Die drei Regler bleiben unverändert."));
    compare.setTooltip(
        juce::String::fromUTF8("Vollständiger neutraler Bypass einschließlich OUTPUT. Keine automatische "
                               "Pegelnachführung; beim Vergleich den Lautheitseindruck beachten."));
    setResizable(true, true);
    const int minWidth = std::min(495, fit(495));
    setResizeLimits(minWidth, live::EditorGeometry::heightFor(minWidth), 1320, 1720);
    getConstrainer()->setFixedAspectRatio(660.0 / 860);
    int width = fit(p.editorWidth());
    setSize(width, live::EditorGeometry::heightFor(width));
    sizeReady = true;
    processor.rememberEditorWidth(width);
    startTimerHz(30);
}
StromfinalEditor::~StromfinalEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}
int StromfinalEditor::fit(int w) const {
    if (auto *display = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds()))
        return live::EditorGeometry::fitToScreen(w, display->userArea.getWidth(),
                                                 display->userArea.getHeight());
    return live::EditorGeometry::limit(w);
}
void StromfinalEditor::resized() {
    scale = std::min(float(getWidth()) / 660, float(getHeight()) / 860);
    content.setBounds(0, 0, 660, 860);
    content.setTransform(juce::AffineTransform::scale(scale).translated(
        (float(getWidth()) - 660 * scale) * 0.5f, (float(getHeight()) - 860 * scale) * 0.5f));
    enhance.setBounds(34, 606, 184, 132);
    warmth.setBounds(238, 606, 184, 132);
    output.setBounds(442, 606, 184, 132);
    learn.setBounds(24, 801, 186, 34);
    cancel.setBounds(222, 801, 116, 34);
    reset.setBounds(350, 801, 112, 34);
    compare.setBounds(474, 801, 162, 34);
    if (sizeReady)
        processor.rememberEditorWidth(getWidth());
}
void StromfinalEditor::timerCallback() {
    if (getPeer() != nullptr) {
        if (auto *display = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) {
            if (lastUserArea != display->userArea) {
                lastUserArea = display->userArea;
                int w = fit(getWidth());
                if (w < getWidth())
                    setSize(w, live::EditorGeometry::heightFor(w));
            }
        }
    }
    if (processor.editorWidth() != getWidth()) {
        int w = fit(processor.editorWidth());
        setSize(w, live::EditorGeometry::heightFor(w));
        processor.rememberEditorWidth(w);
    }
    stromfinal::Meter m;
    bool received = false;
    bool clip = false;
    while (processor.engine.meters.pop(m)) {
        meter = m;
        clip = clip || m.clipped;
        received = true;
    }
    if (received) {
        idleTicks = 0;
        hasSpectrum = true;
    } else if (++idleTicks > 6) {
        for (auto &v : meter.peak)
            v *= 0.85f;
        meter.gr *= 0.9f;
        for (auto &v : meter.spectrum)
            v = std::max(-120.f, v - 1.5f);
    }
    if (clip)
        clipHold = 90;
    else if (clipHold > 0)
        --clipHold;
    needle += 0.18f * (meter.gr - needle);
    bool active = processor.learnStatus() == stromfinal::LearnStatus::learning;
    learn.setButtonText(active ? "FINISH" : "LEARN MIX");
    cancel.setEnabled(active);
    compare.setButtonText(compare.getToggleState() ? "BYPASSED" : "BYPASS");
    content.repaint();
}
void StromfinalEditor::drawTonal(juce::Graphics &g) {
    live::panel(g, tonalBox);
    g.setColour(live::line.withAlpha(0.55f));
    for (double h : {20., 100., 1000., 10000., 20000.})
        g.drawVerticalLine(int(fx(h)), plot.getY(), plot.getBottom());
    for (int d : {0, -24, -48, -72}) {
        float y = plot.getY() + float(-d) / 72 * plot.getHeight();
        g.drawHorizontalLine(int(y), plot.getX(), plot.getRight());
        live::label(g, juce::String(d), {29, int(y) - 9, 31, 18}, 12.5f, live::input,
                    juce::Justification::centredRight);
    }
    for (int d : {6, 0, -6}) {
        float y = plot.getCentreY() - float(d) / 6 * plot.getHeight() / 2;
        live::label(g, juce::String(d > 0 ? "+" : "") + juce::String(d), {586, int(y) - 9, 35, 18}, 12.5f,
                    live::gold);
    }
    g.saveState();
    g.reduceClipRegion(plot.toNearestInt());
    if (hasSpectrum) {
        juce::Path p;
        for (std::size_t j = 0; j < 6; ++j) {
            float x = fx(stromfinal::bandHz[j]),
                  y = plot.getBottom() -
                      std::clamp(meter.spectrum[j] + 72, 0.f, 72.f) / 72 * plot.getHeight();
            if (j == 0)
                p.startNewSubPath(x, y);
            else
                p.lineTo(x, y);
        }
        g.setColour(live::input);
        g.strokePath(p, juce::PathStrokeType(1.7f));
        p.lineTo(fx(14000), plot.getBottom());
        p.lineTo(fx(80), plot.getBottom());
        p.closeSubPath();
        g.setColour(live::input.withAlpha(0.12f));
        g.fillPath(p);
    }
    std::array<stromfinal::SVF, 4> filters;
    double rate = processor.getSampleRate();
    if (rate < 8000)
        rate = 48000;
    for (std::size_t j = 0; j < 4; ++j) {
        filters[j].prepare(rate, stromfinal::eqHz[j], j == 0 || j == 3 ? 0.55 : 0.7);
        filters[j].bell(meter.eq[j], j == 0 || j == 3 ? 0.55 : 0.7);
    }
    juce::Path correction;
    for (int x = 0; x <= 510; ++x) {
        double hz = 20 * std::pow(1000., double(x) / 510), mag = 1;
        for (auto &f : filters)
            mag *= f.magnitude(rate, std::min(hz, rate * 0.49));
        float y = plot.getCentreY() - float(stromfinal::db(mag)) / 6 * plot.getHeight() / 2;
        if (x == 0)
            correction.startNewSubPath(plot.getX(), y);
        else
            correction.lineTo(plot.getX() + float(x), y);
    }
    g.setColour(live::gold);
    g.strokePath(correction, juce::PathStrokeType(1.8f));
    g.restoreState();
    float progress = processor.learnProgress();
    if (processor.learnStatus() == stromfinal::LearnStatus::learning) {
        g.setColour(live::control);
        g.fillRoundedRectangle(42, 350, 576, 3, 1.5f);
        g.setColour(live::gold);
        g.fillRoundedRectangle(42, 350, 576 * std::max(progress, 0.001f), 3, 1.5f);
    }
}
void StromfinalEditor::drawGlue(juce::Graphics &g) {
    live::panel(g, glueBox, live::ivory);
    g.saveState();
    g.reduceClipRegion(glueBox.reduced(3).toNearestInt());
    const juce::Colour ink(0xff35332d);
    const float cx = 312, cy = 566, radius = 137;
    auto point = [&](double angle, float rad) {
        return juce::Point<float>(cx + float(std::sin(angle)) * rad, cy - float(std::cos(angle)) * rad);
    };
    juce::Path arc;
    arc.addCentredArc(cx, cy, radius, radius, 0, float(-stromfinal::pi / 3), float(stromfinal::pi / 3), true);
    g.setColour(ink.withAlpha(0.7f));
    g.strokePath(arc, juce::PathStrokeType(1.2f));
    for (int value = 0; value <= 12; ++value) {
        double angle = (60 - value * 10) * stromfinal::pi / 180;
        auto a = point(angle, radius), b = point(angle, radius - (value % 3 == 0 ? 13.f : 7.f));
        g.drawLine({a, b}, value % 3 == 0 ? 1.5f : 1.f);
        if (value % 3 == 0) {
            auto c = point(angle, radius + 16);
            live::label(g, juce::String(value), {int(c.x) - 14, int(c.y) - 9, 28, 20}, 14, ink,
                        juce::Justification::centred, true);
        }
    }
    double angle = (60 - std::clamp(double(needle), 0., 12.) * 10) * stromfinal::pi / 180;
    auto tip = point(angle, 128);
    g.setColour(juce::Colours::black.withAlpha(0.15f));
    g.drawLine(cx + 2, cy + 2, tip.x + 2, tip.y + 2, 3);
    g.setColour(juce::Colour(0xff733e30));
    g.drawLine(cx, cy, tip.x, tip.y, 2.2f);
    g.setColour(ink);
    g.fillEllipse(cx - 7, cy - 7, 14, 14);
    live::label(g, "BRITISH GLUE", {42, 386, 280, 29}, 21, ink, juce::Justification::centredLeft, true);
    live::label(g, "AUTOMATIC VCA BUS COMPRESSION", {42, 535, 350, 22}, 12.5f, ink);
    live::label(g, juce::String(meter.gr, 1), {490, 466, 122, 50}, 36, ink, juce::Justification::centredRight,
                true);
    live::label(g, "dB REDUCTION", {490, 517, 122, 24}, 13, ink, juce::Justification::centredRight);
    g.restoreState();
}
void StromfinalEditor::drawMeters(juce::Graphics &g) {
    for (int c = 0; c < 2; ++c) {
        int y = 750 + c * 20;
        live::label(g, c == 0 ? "L" : "R", {26, y - 2, 20, 19}, 13, live::secondary);
        double d = stromfinal::db(meter.peak[std::size_t(c)]);
        for (int j = 0; j < 60; ++j) {
            g.setColour(d >= -60 + j ? (j >= 57 ? live::activity : live::signal) : live::control);
            g.fillRoundedRectangle(52 + float(j) * 8.0f, float(y), 6, 11, 1);
        }
        live::label(g, d <= -100 ? juce::String::fromUTF8("−∞") : juce::String(d, 1), {542, y - 3, 56, 20},
                    13, live::secondary, juce::Justification::centredRight);
    }
    g.setColour(clipHold > 0 ? juce::Colour(0xffe87d72) : live::control);
    g.fillRoundedRectangle(608, 748, 28, 35, 3);
    live::label(g, "!", {608, 751, 28, 28}, 20, clipHold > 0 ? live::text : live::secondary,
                juce::Justification::centred, true);
}
std::vector<live::Caption> StromfinalEditor::captions() const {
    using namespace live;
    constexpr int centre = juce::Justification::centred, right = juce::Justification::centredRight;
    const char *statusText = "READY";
    switch (processor.learnStatus()) {
    case stromfinal::LearnStatus::ready:
        break;
    case stromfinal::LearnStatus::learning:
        statusText = "LEARNING";
        break;
    case stromfinal::LearnStatus::calibrated:
        statusText = "CALIBRATED";
        break;
    case stromfinal::LearnStatus::insufficient:
        statusText = "INSUFFICIENT SIGNAL";
        break;
    case stromfinal::LearnStatus::clipped:
        statusText = "CLIPPED INPUT";
        break;
    case stromfinal::LearnStatus::cancelled:
        statusText = "CANCELLED";
        break;
    }
    return {{"STROMFINAL",
             {163, 35, 285, 65},
             38,
             text,
             juce::Justification::centredLeft,
             true,
             FontRole::productTitle},
            {"ZERO LATENCY MIX FINALIZER", {126, 101, 510, 24}, 14, gold},
            ZeroLatencyBadge::captions(latencyBadge)[0],
            ZeroLatencyBadge::captions(latencyBadge)[1],
            {"TONAL BALANCE", {42, 154, 200, 25}, 14, secondary, juce::Justification::centredLeft, true},
            {statusText, {268, 154, 350, 25}, 13, status, right, true},
            {"INPUT · BAND ENERGY dBFS", {42, 180, 285, 18}, 12.5f, input},
            {"APPLIED EQ dB", {407, 180, 211, 18}, 12.5f, gold, right},
            {"20", {55, 320, 36, 19}, 12.5f, secondary, centre},
            {"100", {int(fx(100)) - 20, 320, 40, 19}, 12.5f, secondary, centre},
            {"1k", {int(fx(1000)) - 20, 320, 40, 19}, 12.5f, secondary, centre},
            {"10k", {int(fx(10000)) - 20, 320, 40, 19}, 12.5f, secondary, centre},
            {"20k Hz", {563, 320, 57, 19}, 12.5f, secondary, right},
            {"ENHANCE", {34, 578, 184, 25}, 15, text, centre, true},
            {"WARMTH", {238, 578, 184, 25}, 15, text, centre, true},
            {"OUTPUT", {442, 578, 184, 25}, 15, text, centre, true},
            {"LIVE SERIES", {24, 840, 170, 20}, 12.5f, gold, juce::Justification::centredLeft, true},
            {"v0.1 DEV", {250, 840, 160, 20}, 12.5f, secondary, centre},
            {"VST3", {520, 840, 105, 20}, 12.5f, secondary, right}};
}
void StromfinalEditor::paintContent(juce::Graphics &g) {
    g.fillAll(live::chassis);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff222830), 0, 0, live::chassis, 0, 132, false));
    g.fillRect(0, 0, 660, 132);
    g.setColour(live::line);
    g.drawHorizontalLine(131, 24, 636);
    g.drawImageWithin(logo, 24, 25, 85, 85, juce::RectanglePlacement::centred);
    // Lucide sliders-horizontal: gold product icon, separate from the original brand logo.
    juce::Path icon;
    icon.startNewSubPath(10, 5);
    icon.lineTo(3, 5);
    icon.startNewSubPath(12, 19);
    icon.lineTo(3, 19);
    icon.startNewSubPath(14, 3);
    icon.lineTo(14, 7);
    icon.startNewSubPath(16, 17);
    icon.lineTo(16, 21);
    icon.startNewSubPath(21, 12);
    icon.lineTo(12, 12);
    icon.startNewSubPath(21, 19);
    icon.lineTo(16, 19);
    icon.startNewSubPath(21, 5);
    icon.lineTo(14, 5);
    icon.startNewSubPath(8, 10);
    icon.lineTo(8, 14);
    icon.startNewSubPath(8, 12);
    icon.lineTo(3, 12);
    icon.applyTransform(juce::AffineTransform::scale(1.25f).translated(126, 52.5f));
    g.setColour(live::gold);
    g.strokePath(icon,
                 juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    live::ZeroLatencyBadge::paintFrame(g, latencyBadge);
    drawTonal(g);
    drawGlue(g);
    drawMeters(g);
    for (const auto &c : captions())
        live::label(g, c);
}
juce::StringArray StromfinalEditor::layoutProblems() const {
    juce::StringArray issues;
    auto labels = captions();
    for (std::size_t i = 0; i < labels.size(); ++i) {
        auto &c = labels[i];
        if (!content.getLocalBounds().contains(c.bounds))
            issues.add("Outside canvas: " + c.text);
        if (juce::GlyphArrangement::getStringWidth(live::captionFont(c), c.text) >
            float(c.bounds.getWidth()) + 1)
            issues.add("Text truncated: " + c.text);
        if (c.size > float(c.bounds.getHeight()))
            issues.add("Text height: " + c.text);
        for (std::size_t j = i + 1; j < labels.size(); ++j)
            if (c.bounds.intersects(labels[j].bounds))
                issues.add("Overlapping labels: " + c.text + " / " + labels[j].text);
    }
    std::array<const juce::Component *, 7> controls{&enhance, &warmth, &output, &learn,
                                                    &cancel,  &reset,  &compare};
    for (std::size_t i = 0; i < controls.size(); ++i) {
        auto b = controls[i]->getBounds();
        if (!content.getLocalBounds().contains(b))
            issues.add("Control outside canvas");
        for (std::size_t j = i + 1; j < controls.size(); ++j)
            if (b.intersects(controls[j]->getBounds()))
                issues.add("Overlapping controls");
        for (auto &c : labels)
            if (b.intersects(c.bounds))
                issues.add("Control overlaps caption: " + c.text);
    }
    return issues;
}
