#include "PluginEditor.h"
#include "GlueGeometry.h"
#include <BinaryData.h>
namespace {
const auto latencyBadge = live::ZeroLatencyBadge::alignedRight(636, 67.5f);
const juce::Rectangle<float> tonalBox(24, 144, 612, 196), plot(68, 196, 510, 108), glueBox(24, 354, 612, 136),
    instrument(42, 391, 360, 90);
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
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 116, 30);
        s.setTextValueSuffix(suffix);
        s.setDoubleClickReturnValue(true, def);
    };
    setup(enhance, "Enhance",
          "Macht den Klang offener, wärmer und breiter und zieht ihn in den Zielbereich des gewählten Stils. "
          "0 % = aus, 100 % = sehr deutlich. Die Lautstärke bleibt dabei etwa gleich. Doppelklick: 50 %.",
          50, " %");
    setup(dynamics, "Dynamics",
          "Verdichtet: laute Stellen werden gebremst, leise Details kommen nach vorn. Das MAKE-UP holt die "
          "Lautstärke von selbst wieder zurück. 0 % = aus. Doppelklick: 50 %.",
          50, " %");
    setup(loudness, "Loudness",
          "Macht das Ergebnis lauter und fängt die Spitzen ab. Leise Aufnahmen werden stärker angehoben als "
          "fertig laute. 0 % = aus. Doppelklick: 30 %.",
          30, " %");
    setup(output, "Output",
          "Ausgangspegel −24 bis +24 dB. Der Spitzenschutz hält Samplespitzen unter −0,5 dBFS. "
          "Doppelklick: 0 dB.",
          0, " dB");
    attachments[0] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        p.parameters, "sf_enhance", enhance);
    attachments[1] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        p.parameters, "sf_dynamics", dynamics);
    attachments[2] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        p.parameters, "sf_output", output);
    attachments[3] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        p.parameters, "sf_loudness", loudness);
    look.setColour(juce::ComboBox::backgroundColourId, live::control);
    look.setColour(juce::ComboBox::outlineColourId, live::line);
    look.setColour(juce::ComboBox::textColourId, live::text);
    look.setColour(juce::ComboBox::arrowColourId, live::gold);
    look.setColour(juce::PopupMenu::backgroundColourId, live::control);
    look.setColour(juce::PopupMenu::textColourId, live::text);
    look.setColour(juce::PopupMenu::highlightedBackgroundColourId, live::selected);
    look.setColour(juce::PopupMenu::highlightedTextColourId, live::text);
    content.addAndMakeVisible(style);
    style.setName("Style");
    for (int s = 0; s < stromfinal::styleCount; ++s)
        style.addItem(stromfinal::styleName(s), s + 1);
    style.setTooltip(juce::String::fromUTF8(
        "Zielklang. AUTO erkennt nach LEARN oder der automatischen Analyse selbst, was am besten passt. "
        "Umschalten geht jederzeit ohne neues LEARN. Der grüne Bereich zeigt das Ziel."));
    styleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        p.parameters, "sf_style", style);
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
    learn.setTooltip(juce::String::fromUTF8(
        "Am besten an einer lauten, typischen Stelle starten. Bei gleichmäßigem Material nach 8 Sekunden "
        "fertig, sonst nach bis zu 30 Sekunden. Pausen und Grundrauschen zählen nicht mit. "
        "FINISH beendet früher, ab 3 Sekunden Musik."));
    cancel.setTooltip(
        juce::String::fromUTF8("Analyse abbrechen; letzte gültige Kalibrierung bleibt erhalten."));
    reset.setTooltip(juce::String::fromUTF8(
        "Gelerntes verwerfen und neu automatisch analysieren. Regler und STYLE bleiben unverändert."));
    compare.setTooltip(
        juce::String::fromUTF8("Vollständiger neutraler Bypass einschließlich OUTPUT. Keine automatische "
                               "Pegelnachführung; beim Vergleich den Lautheitseindruck beachten."));
    setResizable(true, true);
    const int minWidth = std::min(495, fit(495));
    setResizeLimits(minWidth, live::EditorGeometry::heightFor(minWidth), 1320, 1608);
    getConstrainer()->setFixedAspectRatio(660.0 / 804);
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
    scale = std::min(float(getWidth()) / 660, float(getHeight()) / 804);
    content.setBounds(0, 0, 660, 804);
    content.setTransform(juce::AffineTransform::scale(scale).translated(
        (float(getWidth()) - 660 * scale) * 0.5f, (float(getHeight()) - 804 * scale) * 0.5f));
    enhance.setBounds(27, 530, 144, 132);
    dynamics.setBounds(181, 530, 144, 132);
    loudness.setBounds(335, 530, 144, 132);
    output.setBounds(489, 530, 144, 132);
    style.setBounds(178, 151, 160, 25);
    learn.setBounds(24, 746, 186, 34);
    cancel.setBounds(222, 746, 116, 34);
    reset.setBounds(350, 746, 112, 34);
    compare.setBounds(474, 746, 162, 34);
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
        limitHold = m.limit > 0.1f ? 15 : limitHold;
        received = true;
    }
    if (limitHold > 0)
        --limitHold;
    const int active_ = processor.activeStyle();
    if (received && active_ > 0 && meter.inputRms > -60) {
        stromfinal::Bands now{};
        for (std::size_t b = 0; b < now.size(); ++b)
            now[b] = meter.spectrum[b];
        const double next = stromfinal::alignment(now, stromfinal::targetFor(stromfinal::Style(active_)));
        zoneOffset = zoneReady ? zoneOffset + 0.15 * (next - zoneOffset) : next;
        zoneReady = true;
    }
    if (received) {
        idleTicks = 0;
        hasSpectrum = true;
    } else if (++idleTicks > 6) {
        for (auto &v : meter.peak)
            v *= 0.85f;
        meter.gr *= 0.9f;
        for (auto &v : meter.inputPeak)
            v *= 0.85f;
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
    cancel.setEnabled(active || processor.learnStatus() == stromfinal::LearnStatus::automatic);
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
    for (int d : {15, 0, -15}) {
        float y = plot.getCentreY() - float(d) / 15 * plot.getHeight() / 2;
        live::label(g, (d > 0 ? juce::String("+") : d < 0 ? juce::String::fromUTF8("−") : juce::String()) +
                           juce::String(std::abs(d)),
                    {586, int(y) - (d > 0 ? 5 : 9), 35, 18}, 12.5f,
                    live::gold);
    }
    g.saveState();
    g.reduceClipRegion(plot.toNearestInt());
    if (zoneReady && processor.activeStyle() > 0) {
        const auto target = stromfinal::targetFor(stromfinal::Style(processor.activeStyle()));
        const auto tolerance = stromfinal::toleranceBands();
        auto level = [&](double d) {
            return plot.getBottom() - float(std::clamp(d + 72, 0., 72.)) / 72 * plot.getHeight();
        };
        juce::Path zone;
        zone.startNewSubPath(fx(stromfinal::bandHz[0]), level(target[0] + tolerance[0] + zoneOffset));
        for (std::size_t b = 1; b < target.size(); ++b)
            zone.lineTo(fx(stromfinal::bandHz[b]), level(target[b] + tolerance[b] + zoneOffset));
        for (std::size_t b = target.size(); b-- > 0;)
            zone.lineTo(fx(stromfinal::bandHz[b]), level(target[b] - tolerance[b] + zoneOffset));
        zone.closeSubPath();
        g.setColour(live::signal.withAlpha(0.22f));
        g.fillPath(zone);
        g.setColour(live::signal.withAlpha(0.55f));
        g.strokePath(zone, juce::PathStrokeType(0.8f));
    }
    if (hasSpectrum) {
        juce::Path p;
        for (std::size_t j = 0; j < stromfinal::spectrumBands; ++j) {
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
        p.lineTo(fx(stromfinal::bandHz.back()), plot.getBottom());
        p.lineTo(fx(stromfinal::bandHz.front()), plot.getBottom());
        p.closeSubPath();
        g.setColour(live::input.withAlpha(0.12f));
        g.fillPath(p);
    }
    std::array<stromfinal::ToneFilter, stromfinal::eqBands> filters;
    double rate = processor.getSampleRate();
    if (rate < 8000)
        rate = 48000;
    for (std::size_t j = 0; j < filters.size(); ++j) {
        filters[j].prepare(rate, stromfinal::eqHz[j]);
        filters[j].set(meter.eq[j], stromfinal::eqQ[j], stromfinal::shapeFor(j));
    }
    std::array<stromfinal::ToneFilter, stromfinal::Polish::filters> polish;
    for (std::size_t j = 0; j < polish.size(); ++j) {
        polish[j].prepare(rate, stromfinal::Polish::hz[j]);
        polish[j].set(meter.polish[j], stromfinal::Polish::q[j],
                      j == 0   ? stromfinal::Shape::lowShelf
                      : j == 1 ? stromfinal::Shape::bell
                               : stromfinal::Shape::highShelf);
    }
    juce::Path correction;
    std::array<double, 511> applied{};
    for (int x = 0; x <= 510; ++x) {
        double hz = 20 * std::pow(1000., double(x) / 510), mag = 1;
        for (auto &f : filters)
            mag *= f.magnitude(rate, hz);
        for (auto &f : polish)
            mag *= f.magnitude(rate, hz);
        applied[std::size_t(x)] = stromfinal::db(mag);
        float y = plot.getCentreY() - float(stromfinal::db(mag)) / 15 * plot.getHeight() / 2;
        if (x == 0)
            correction.startNewSubPath(plot.getX(), y);
        else
            correction.lineTo(plot.getX() + float(x), y);
    }
    g.setColour(live::gold);
    g.strokePath(correction, juce::PathStrokeType(1.8f));
    g.restoreState();
    // The amount in plain numbers, right at the curve.
    for (double hz : {60., 330., 1500., 9000.}) {
        const float x = fx(hz);
        const double d = applied[std::size_t(x - plot.getX())];
        if (std::abs(d) < 0.45)
            continue;
        const float y = plot.getCentreY() - float(std::clamp(d, -13., 11.)) / 15 * plot.getHeight() / 2;
        const auto text = (d > 0 ? juce::String("+") : juce::String::fromUTF8("−")) + juce::String(std::abs(d), 1);
        const juce::Rectangle<int> box(int(x) - 21, int(d > 0 ? y - 19 : y + 4), 42, 16);
        g.setColour(live::chassis.withAlpha(0.72f));
        g.fillRoundedRectangle(box.toFloat(), 3);
        live::label(g, text, box, 12.5f, live::gold, juce::Justification::centred, true);
    }
    if (processor.learnStatus() == stromfinal::LearnStatus::learning ||
        processor.learnStatus() == stromfinal::LearnStatus::automatic) {
        g.setColour(live::control);
        g.fillRoundedRectangle(42, 332, 576, 3, 1.5f);
        g.setColour(live::gold);
        g.fillRoundedRectangle(42, 332, 576 * std::max(processor.learnProgress(), 0.001f), 3, 1.5f);
    }
}
void StromfinalEditor::drawGlue(juce::Graphics &g) {
    live::panel(g, glueBox);
    live::panel(g, instrument, juce::Colour(0xff172732));
    g.saveState();
    g.reduceClipRegion(instrument.reduced(2).toNearestInt());
    g.setGradientFill(
        juce::ColourGradient(juce::Colour(0xff254755), 222, 395, juce::Colour(0xff111c25), 222, 486, false));
    g.fillRect(instrument.reduced(1));
    const float cx = 222, cy = 496, radius = 80;
    auto point = [&](double angle, float rad) {
        return juce::Point<float>(cx + float(std::sin(angle)) * rad, cy - float(std::cos(angle)) * rad);
    };
    juce::Path arc;
    arc.addCentredArc(cx, cy, radius, radius, 0, float(live::GlueGeometry::angle(0)),
                      float(live::GlueGeometry::angle(20)), true);
    g.setColour(juce::Colour(0xffc7dae3));
    g.strokePath(arc, juce::PathStrokeType(1));
    for (int value = 0; value <= 20; ++value) {
        double angle = live::GlueGeometry::angle(value);
        auto a = point(angle, radius), b = point(angle, radius - (value % 4 == 0 ? 10.f : 5.f));
        g.drawLine({a, b}, value % 4 == 0 ? 1.3f : 0.8f);
        if (value % 4 == 0) {
            auto c = point(angle, 94);
            live::label(g, juce::String(value), {int(c.x) - 14, int(c.y) - 9, 28, 20}, 14, live::text,
                        juce::Justification::centred, true);
        }
    }
    auto tip =
        juce::Point<float>(float(live::GlueGeometry::tipX(needle)), float(live::GlueGeometry::tipY(needle)));
    g.setColour(juce::Colour(0xfff0f8ff));
    g.drawLine(cx, cy, tip.x, tip.y, 1.5f);
    g.restoreState();
    live::label(g, "BRITISH GLUE", {42, 362, 260, 25}, 18, live::text, juce::Justification::centredLeft,
                true);
    live::label(g, "AUTOMATIC VCA BUS COMPRESSION", {326, 364, 292, 22}, 12.5f, live::secondary,
                juce::Justification::centredRight);
    live::label(g, juce::String(meter.gr, 1), {434, 386, 178, 44}, 38, live::activity,
                juce::Justification::centredRight, true);
    live::label(g, "dB REDUCTION", {434, 429, 178, 22}, 14, live::secondary,
                juce::Justification::centredRight);
    const float makeup = std::abs(meter.makeupDb) < 0.05f ? 0.f : meter.makeupDb;
    live::label(g,
                juce::String("MAKE-UP ") + (makeup < 0 ? juce::String::fromUTF8("−") : juce::String("+")) +
                    juce::String(std::abs(makeup), 1) + " dB",
                {422, 457, 190, 24}, 16, live::gold, juce::Justification::centredRight, true);
}
void StromfinalEditor::drawMeters(juce::Graphics &g) {
    for (int section = 0; section < 2; ++section) {
        const int x = section == 0 ? 24 : 330;
        const int width = section == 0 ? 294 : 306;
        live::panel(g, {float(x), 670, float(width), 64});
        live::label(g, section == 0 ? "INPUT PEAK dBFS" : limitHold > 0 ? "OUTPUT PEAK · LIMIT" : "OUTPUT PEAK dBFS",
                    {x + 12, 676, 198, 20}, 13, section == 1 && limitHold > 0 ? live::gold : live::secondary, juce::Justification::centredLeft, true);
        auto values = section == 0 ? meter.inputPeak : meter.peak;
        double maximum = stromfinal::db(std::max(values[0], values[1]));
        live::label(g, maximum < -100 ? juce::String::fromUTF8("−∞") : juce::String(maximum, 1),
                    {x + 206, 676, width - 218, 20}, 14, section == 0 ? live::input : live::signal,
                    juce::Justification::centredRight);
        for (int channel = 0; channel < 2; ++channel) {
            int y = 704 + channel * 16;
            live::label(g, channel == 0 ? "L" : "R", {x + 12, y - 3, 15, 16}, 12.5f, live::secondary);
            double d = stromfinal::db(values[std::size_t(channel)]);
            for (int j = 0; j < 40; ++j) {
                bool lit = d >= -60 + double(j) * 1.5;
                g.setColour(lit ? (j >= 38 ? live::activity : (section == 0 ? live::input : live::signal))
                                : live::control);
                g.fillRoundedRectangle(float(x + 32) + float(j) * 6, float(y), 4, 7, 0.8f);
            }
        }
    }
    if (clipHold > 0) {
        g.setColour(juce::Colour(0xffe87d72));
        g.fillRoundedRectangle(610, 700, 17, 28, 2);
        live::label(g, "!", {610, 701, 17, 26}, 17, live::text, juce::Justification::centred, true);
    }
}
// What LEARN found, in plain terms: the largest deviations from the target that ENHANCE works on.
juce::String StromfinalEditor::finding() const {
    const auto c = processor.calibration();
    if (c.legacy)
        return juce::String::fromUTF8("v1.0 PROFILE · PRESS LEARN MIX FOR STYLE");
    const int active = processor.activeStyle();
    if (active == 0)
        return {};
    juce::String text = processor.chosenStyle() == 0
                            ? juce::String("AUTO: ") + stromfinal::styleName(active) + " "
                            : juce::String();
    constexpr std::array<const char *, stromfinal::eqBands> names{"LOWS",    "330 Hz",  "1 kHz",
                                                                  "2.9 kHz", "6.2 kHz", "HIGHS"};
    std::array<std::size_t, stromfinal::eqBands> order{0, 1, 2, 3, 4, 5};
    std::sort(order.begin(), order.end(),
              [&](auto a, auto b) { return std::abs(c.eq[a]) > std::abs(c.eq[b]); });
    int shown = 0;
    for (auto b : order) {
        const int amount = juce::roundToInt(c.deviation[b]);
        if (shown == 2 || std::abs(c.eq[b]) < 0.5 || amount == 0 || c.deviation[b] * c.eq[b] > 0)
            continue;
        text << (shown > 0 ? ", " : "") << (shown == 0 ? juce::String::fromUTF8("· FOUND ") : juce::String())
             << names[b] << " " << (amount > 0 ? "+" : juce::String::fromUTF8("−")) << std::abs(amount) << " dB";
        ++shown;
    }
    if (shown == 0)
        text << juce::String::fromUTF8("· BALANCED");
    return text.trimCharactersAtStart(juce::String::fromUTF8("· "));
}
std::vector<live::Caption> StromfinalEditor::captions() const {
    using namespace live;
    constexpr int centre = juce::Justification::centred, right = juce::Justification::centredRight;
    const char *statusText = "READY";
    switch (processor.learnStatus()) {
    case stromfinal::LearnStatus::automatic:
        statusText = processor.activeStyle() > 0        ? "AUTO · REFINING"
                     : processor.learnProgress() <= 0 ? "AUTO · WAITING FOR MUSIC"
                                                      : "AUTO ANALYSING";
        break;
    case stromfinal::LearnStatus::ready:
        break;
    case stromfinal::LearnStatus::learning:
        statusText = "LEARNING";
        break;
    case stromfinal::LearnStatus::calibrated:
        statusText = processor.calibration().automatic ? "AUTO CALIBRATED" : "CALIBRATED";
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
    case stromfinal::LearnStatus::relearn:
        statusText = "RELEARN MIX";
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
            {"TONAL BALANCE", {42, 152, 132, 24}, 14, secondary, juce::Justification::centredLeft, true},
            {statusText, {350, 152, 268, 24}, 13, status, right, true},
            {"INPUT · dBFS", {42, 178, 96, 17}, 12.5f, input},
            {finding(), {140, 178, 372, 17}, 12.5f, live::signal, centre},
            {"APPLIED EQ · dB", {514, 178, 104, 17}, 12.5f, gold, right},
            {"20", {55, 306, 36, 19}, 12.5f, secondary, centre},
            {"100", {int(fx(100)) - 20, 306, 40, 19}, 12.5f, secondary, centre},
            {"1k", {int(fx(1000)) - 20, 306, 40, 19}, 12.5f, secondary, centre},
            {"10k", {int(fx(10000)) - 20, 306, 40, 19}, 12.5f, secondary, centre},
            {"20k Hz", {563, 306, 57, 19}, 12.5f, secondary, right},
            {"ENHANCE", {27, 502, 144, 25}, 15, text, centre, true},
            {"DYNAMICS", {181, 502, 144, 25}, 15, text, centre, true},
            {"LOUDNESS", {335, 502, 144, 25}, 15, text, centre, true},
            {"OUTPUT", {489, 502, 144, 25}, 15, text, centre, true},
            {"LIVE SERIES", {24, 784, 170, 20}, 12.5f, gold, juce::Justification::centredLeft, true},
            {"v1.1", {250, 784, 160, 20}, 12.5f, secondary, centre},
            {"VST3", {520, 784, 105, 20}, 12.5f, secondary, right}};
}
void StromfinalEditor::paintContent(juce::Graphics &g) {
    g.fillAll(live::chassis);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff222830), 0, 0, live::chassis, 0, 132, false));
    g.fillRect(0, 0, 660, 132);
    g.setColour(live::line);
    g.drawHorizontalLine(131, 24, 636);
    g.drawImageWithin(logo, 24, 25, 85, 85, juce::RectanglePlacement::centred);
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
    std::array<const juce::Component *, 9> controls{&style,  &enhance, &dynamics, &loudness, &output, &learn,
                                                    &cancel,  &reset,    &compare};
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
