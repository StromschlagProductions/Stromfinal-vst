#include "SignalFixture.h"
#include "GlueGeometry.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Test.h"
void set(StromfinalProcessor &p, const char *id, float v) {
    auto *parameter = p.parameters.getParameter(id);
    parameter->setValueNotifyingHost(parameter->convertTo0to1(v));
}
int main() {
    juce::ScopedJuceInitialiser_GUI gui;
    CHECK(live::productFont().getTypefaceName() == "Selawik");
    StromfinalProcessor p;
    CHECK(p.getName() == "Stromfinal");
    CHECK(p.getParameters().size() == 7);
    CHECK(p.getBypassParameter() != nullptr);
    juce::MidiBuffer midi;
    for (double sr : {44100., 48000., 96000., 192000.})
        for (int size : {1, 7, 64, 512, 1024}) {
            set(p, "sf_enhance", 0);
            set(p, "sf_dynamics", 0);
            set(p, "sf_loudness", 0);
            set(p, "sf_output", 0);
            p.prepareToPlay(sr, size);
            CHECK(p.getLatencySamples() == 0);
            juce::AudioBuffer<float> b(2, size);
            for (int i = 0; i < size; ++i) {
                b.setSample(0, i, 0.25f);
                b.setSample(1, i, -0.25f);
            }
            p.processBlock(b, midi);
            for (int i = 0; i < size; ++i) {
                CHECK(b.getSample(0, i) == 0.25f);
                CHECK(b.getSample(1, i) == -0.25f);
            }
        }
    set(p, "sf_enhance", 100);
    set(p, "sf_dynamics", 100);
    set(p, "sf_loudness", 100);
    set(p, "sf_output", 24);
    set(p, "sf_bypass", 1);
    p.prepareToPlay(48000, 64);
    juce::AudioBuffer<double> d(2, 64);
    d.clear();
    d.setSample(0, 0, 0.5);
    p.processBlock(d, midi);
    CHECK(d.getSample(0, 0) == 0.5);
    for (int i = 1; i < 64; ++i)
        CHECK(d.getSample(0, i) == 0);
    juce::AudioProcessor::BusesLayout mono;
    mono.inputBuses.add(juce::AudioChannelSet::mono());
    mono.outputBuses.add(juce::AudioChannelSet::mono());
    CHECK(p.isBusesLayoutSupported(mono));
    mono.outputBuses.set(0, juce::AudioChannelSet::stereo());
    CHECK(!p.isBusesLayoutSupported(mono));
    set(p, "sf_bypass", 0);
    set(p, "sf_output", 0);
    set(p, "sf_enhance", 50);
    set(p, "sf_dynamics", 20);
    set(p, "sf_loudness", 35);
    p.prepareToPlay(48000, 512);
    p.command(StromfinalProcessor::start);
    p.serviceAnalysis();
    juce::AudioBuffer<float> music(2, 512);
    for (int block = 0; block < 2814; ++block) {
        for (int i = 0; i < 512; ++i) {
            double t = double(block * 512 + i) / 48000, amp = t < 10 ? 0.02 : (t < 20 ? 0.1 : 0.28);
            float v = float(amp * (std::sin(2 * stromfinal::pi * 110 * t) +
                                   0.4 * std::sin(2 * stromfinal::pi * 831 * t) +
                                   0.2 * std::sin(2 * stromfinal::pi * 3400 * t)));
            music.setSample(0, i, v);
            music.setSample(1, i, v * 0.8f);
        }
        p.processBlock(music, midi);
        if (block % 16 == 0)
            p.serviceAnalysis();
    }
    p.serviceAnalysis();
    p.command(StromfinalProcessor::finish);
    p.serviceAnalysis();
    CHECK(p.learnStatus() == stromfinal::LearnStatus::calibrated);
    CHECK(p.calibration().learned);
    set(p, "sf_output", -4);
    set(p, "sf_enhance", 42);
    p.rememberEditorWidth(825);
    juce::MemoryBlock state;
    p.getStateInformation(state);
    StromfinalProcessor q;
    q.setStateInformation(state.getData(), int(state.getSize()));
    NEAR(q.parameters.getRawParameterValue("sf_output")->load(), -4, 0.001f);
    NEAR(q.parameters.getRawParameterValue("sf_enhance")->load(), 42, 0.001f);
    NEAR(q.parameters.getRawParameterValue("sf_loudness")->load(), 35, 0.001f);
    // Saved as decimal text, like the values below: equal up to the last digit.
    for (std::size_t j = 0; j < stromfinal::Polish::filters; ++j)
        NEAR(q.calibration().polish.eq[j], p.calibration().polish.eq[j], 1e-10);
    for (std::size_t j = 0; j < 5; ++j)
        NEAR(q.calibration().polish.trim[j], p.calibration().polish.trim[j], 1e-10);
    NEAR(q.calibration().polish.side, p.calibration().polish.side, 1e-10);
    NEAR(q.calibration().polish.loudness, p.calibration().polish.loudness, 1e-10);
    CHECK(q.editorWidth() == 825);
    CHECK(q.calibration().valid());
    CHECK(q.calibration().learned);
    NEAR(q.calibration().threshold, p.calibration().threshold, 1e-10);
    for (std::size_t j = 0; j < stromfinal::eqBands; ++j)
        NEAR(q.calibration().eq[j], p.calibration().eq[j], 1e-10);
    q.prepareToPlay(48000, 512);
    q.serviceAnalysis();
    stromfinal::Meter applied;
    for (int i = 0; i < 220; ++i) {
        juce::AudioBuffer<float> silent(2, 512);
        silent.clear();
        q.processBlock(silent, midi);
        stromfinal::Meter next;
        while (q.engine.meters.pop(next))
            applied = next;
    }
    CHECK(applied.appliedRevision == q.engine.appliedRevision());
    NEAR(applied.threshold, q.calibration().threshold, 0.0001);

    // Unmodified XML exported by an independently loaded REAL v0.1 VST3.
    auto oldXml = juce::XmlDocument::parse(
        juce::File(juce::String(TEST_FIXTURE_DIR)).getChildFile("actual-vst3-0.1-state.xml"));
    CHECK(oldXml != nullptr);
    juce::MemoryBlock oldState;
    juce::AudioProcessor::copyXmlToBinary(*oldXml, oldState);
    StromfinalProcessor migrated;
    migrated.setStateInformation(oldState.getData(), int(oldState.getSize()));
    migrated.serviceAnalysis();
    CHECK(migrated.learnStatus() == stromfinal::LearnStatus::relearn);
    CHECK(migrated.calibration().needsRelearn && !migrated.calibration().learned);
    CHECK(migrated.editorWidth() == 660);
    for (auto id : {"sf_enhance", "sf_warmth", "sf_output", "sf_bypass", "sf_dynamics", "sf_loudness"})
        NEAR(migrated.parameters.getRawParameterValue(id)->load(), 0, 0.000001);
    auto old02 = juce::XmlDocument::parse(
        juce::File(juce::String(TEST_FIXTURE_DIR)).getChildFile("actual-vst3-0.2-state.xml"));
    CHECK(old02 != nullptr);
    juce::MemoryBlock state02;
    juce::AudioProcessor::copyXmlToBinary(*old02, state02);
    migrated.setStateInformation(state02.getData(), int(state02.getSize()));
    migrated.serviceAnalysis();
    CHECK(migrated.learnStatus() == stromfinal::LearnStatus::relearn);
    CHECK(migrated.calibration().needsRelearn && !migrated.calibration().learned);
    for (double eq : migrated.calibration().eq)
        CHECK(eq == 0);
    juce::MemoryBlock migratedState;
    migrated.getStateInformation(migratedState);
    auto migrationXml =
        juce::AudioProcessor::getXmlFromBinary(migratedState.getData(), int(migratedState.getSize()));
    CHECK(migrationXml->getIntAttribute("schema") == 6);
    CHECK(migrationXml->getChildByName("CALIBRATION")->getBoolAttribute("needsRelearn"));
    NEAR(migrated.parameters.getRawParameterValue("sf_dynamics")->load(), 0, .000001);
    auto old03 = juce::XmlDocument::parse(
        juce::File(juce::String(TEST_FIXTURE_DIR)).getChildFile("actual-vst3-0.3-state.xml"));
    CHECK(old03 != nullptr);
    for (auto *child : old03->getChildIterator())
        if (child->getStringAttribute("id") == "sf_warmth")
            child->setAttribute("value", 99.);
    juce::MemoryBlock state03;
    juce::AudioProcessor::copyXmlToBinary(*old03, state03);
    migrated.setStateInformation(state03.getData(), int(state03.getSize()));
    migrated.serviceAnalysis();
    CHECK(migrated.learnStatus() == stromfinal::LearnStatus::relearn);
    NEAR(migrated.parameters.getRawParameterValue("sf_warmth")->load(), 99, .00001);
    NEAR(migrated.parameters.getRawParameterValue("sf_dynamics")->load(), 0, .00001);
    // Old automation is accepted on its retained ID but has absolutely no audio effect.
    StromfinalProcessor compatibility;
    set(compatibility, "sf_enhance", 0);
    set(compatibility, "sf_dynamics", 0);
    set(compatibility, "sf_loudness", 0);
    set(compatibility, "sf_warmth", 100);
    compatibility.prepareToPlay(48000, 512);
    juce::AudioBuffer<float> dry(2, 512);
    dry.clear();
    dry.setSample(0, 0, .2f);
    dry.setSample(1, 0, .1f);
    compatibility.processBlock(dry, midi);
    CHECK(dry.getSample(0, 0) == .2f && dry.getSample(1, 0) == .1f);
    CHECK(!compatibility.parameters.getParameter("sf_warmth")->isAutomatable());
    StromfinalProcessor factory;
    factory.prepareToPlay(48000, 512);
    factory.serviceAnalysis();
    for (int block = 0; block < 1200; ++block) {
        juce::AudioBuffer<float> signal(2, 512);
        for (int i = 0; i < 512; ++i) {
            float x = float(.2 * std::sin((block * 512 + i) * .15) * (1 + .2 * std::sin(block * .01)));
            signal.setSample(0, i, x);
            signal.setSample(1, i, x * .9f);
        }
        factory.processBlock(signal, midi);
        if (block % 8 == 0)
            factory.serviceAnalysis();
    }
    factory.serviceAnalysis();
    CHECK(factory.calibration().learned && factory.calibration().automatic);
    CHECK(factory.engine.reduction() > 0); // Usable without an explicit LEARN command.
    auto broken = state;
    broken[0] = 0;
    q.setStateInformation(broken.getData(), int(broken.getSize()));
    NEAR(q.parameters.getRawParameterValue("sf_output")->load(), -4, 0.001f);
    for (const char *invalid : {"nan", "inf", "garbage", "1.5 trailing", "8.5"}) {
        auto xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
        CHECK(xml != nullptr);
        auto badTree = juce::ValueTree::fromXml(*xml);
        badTree.getChildWithName("CALIBRATION").setProperty("eq0", invalid, nullptr);
        badTree.getChild(0).setProperty("value", 90, nullptr);
        auto badXml = badTree.createXml();
        juce::MemoryBlock badState;
        juce::AudioProcessor::copyXmlToBinary(*badXml, badState);
        q.setStateInformation(badState.getData(), int(badState.getSize()));
        NEAR(q.parameters.getRawParameterValue("sf_enhance")->load(), 42, 0.001f);
        NEAR(q.calibration().eq[0], p.calibration().eq[0], 1e-10);
    }
    {
        auto play = [&](StromfinalProcessor &x, double seconds, double level) {
            juce::AudioBuffer<float> audio(2, 512);
            for (int block = 0; block < int(seconds * 48000 / 512); ++block) {
                for (int i = 0; i < 512; ++i) {
                    const auto s = fixture::sample(double(block * 512 + i) / 48000 + 20);
                    audio.setSample(0, i, float(level * s[0]));
                    audio.setSample(1, i, float(level * s[1]));
                }
                x.processBlock(audio, midi);
                x.serviceAnalysis();
            }
        };
        // Saved before the analysis was complete: v1.0 never learned in such a project again.
        StromfinalProcessor early;
        early.prepareToPlay(48000, 512);
        play(early, 2, .3);
        CHECK(!early.calibration().learned);
        juce::MemoryBlock premature;
        early.getStateInformation(premature);
        StromfinalProcessor reopened;
        reopened.setStateInformation(premature.getData(), int(premature.getSize()));
        reopened.prepareToPlay(48000, 512);
        play(reopened, 10, .3);
        CHECK(reopened.calibration().learned);
        // STYLE is stored, restored and applied without a new analysis.
        const auto automaticEq = p.calibration().eq;
        StromfinalProcessor styled;
        styled.setStateInformation(state.getData(), int(state.getSize()));
        CHECK(styled.calibration().eq == automaticEq);
        for (int s = 1; s < stromfinal::styleCount; ++s) {
            set(styled, "sf_style", float(s));
            styled.serviceAnalysis();
            CHECK(styled.activeStyle() == s);
            CHECK(styled.calibration().valid());
            juce::MemoryBlock saved;
            styled.getStateInformation(saved);
            StromfinalProcessor again;
            again.setStateInformation(saved.getData(), int(saved.getSize()));
            CHECK(again.chosenStyle() == s && again.activeStyle() == s);
            CHECK(again.calibration().eq == styled.calibration().eq);
            CHECK(again.calibration().trimCurve == styled.calibration().trimCurve);
        }
        // A genuine v1.0 profile keeps its EQ, threshold and makeup until LEARN is used.
        auto old10 = juce::XmlDocument::parse(
            juce::File(juce::String(TEST_FIXTURE_DIR)).getChildFile("actual-1.0-state.xml"));
        CHECK(old10 != nullptr);
        juce::MemoryBlock state10;
        juce::AudioProcessor::copyXmlToBinary(*old10, state10);
        StromfinalProcessor kept;
        kept.setStateInformation(state10.getData(), int(state10.getSize()));
        auto stays = [&](StromfinalProcessor &x) {
            const auto c = x.calibration();
            const auto *was = old10->getChildByName("CALIBRATION");
            CHECK(c.learned && c.legacy && c.depth == 0 && x.activeStyle() == 0);
            for (std::size_t j = 0; j < stromfinal::eqBands; ++j)
                NEAR(c.eq[j], was->getDoubleAttribute("eq" + juce::String(int(j))), 1e-12);
            NEAR(c.threshold, was->getDoubleAttribute("threshold"), 1e-12);
        };
        stays(kept);
        CHECK(kept.parameters.getRawParameterValue("sf_loudness")->load() == 0); // no surprise in old projects
        for (double v : kept.calibration().polish.eq)
            CHECK(v == 0);
        set(kept, "sf_style", 3);
        kept.serviceAnalysis();
        stays(kept);
        juce::MemoryBlock resaved;
        kept.getStateInformation(resaved);
        StromfinalProcessor twice;
        twice.setStateInformation(resaved.getData(), int(resaved.getSize()));
        stays(twice);
        twice.prepareToPlay(48000, 512);
        twice.command(StromfinalProcessor::start);
        play(twice, 12, .3);
        CHECK(twice.calibration().learned && !twice.calibration().legacy && twice.activeStyle() == 3);
        // A restored profile is in force with the first block.
        StromfinalProcessor loaded, settled;
        loaded.setStateInformation(state.getData(), int(state.getSize()));
        loaded.prepareToPlay(48000, 512);
        settled.setStateInformation(state.getData(), int(state.getSize()));
        settled.prepareToPlay(48000, 512);
        juce::AudioBuffer<float> one(2, 512);
        one.clear();
        for (int i = 0; i < 400; ++i)
            settled.processBlock(one, midi);
        settled.prepareToPlay(48000, 512);
        double startDifference = 0;
        for (int block = 0; block < 40; ++block) {
            juce::AudioBuffer<float> a(2, 512), z(2, 512);
            for (int i = 0; i < 512; ++i) {
                const auto s = fixture::sample(double(block * 512 + i) / 48000 + 20);
                for (int channel = 0; channel < 2; ++channel) {
                    a.setSample(channel, i, float(.3 * s[std::size_t(channel)]));
                    z.setSample(channel, i, float(.3 * s[std::size_t(channel)]));
                }
            }
            loaded.processBlock(a, midi);
            settled.processBlock(z, midi);
            for (int i = 0; i < 512; ++i)
                startDifference = std::max(startDifference, double(std::abs(a.getSample(0, i) - z.getSample(0, i))));
        }
        std::cout << "restored start differs by " << startDifference << std::endl;
        CHECK(startDifference < 2e-3); // filter update phase only, about 50 dB below the music
    }
    q.command(StromfinalProcessor::start);
    q.serviceAnalysis();
    CHECK(q.learnStatus() == stromfinal::LearnStatus::learning);
    q.command(StromfinalProcessor::cancel);
    q.serviceAnalysis();
    CHECK(q.learnStatus() == stromfinal::LearnStatus::calibrated);
    q.command(StromfinalProcessor::reset);
    q.serviceAnalysis();
    CHECK(q.learnStatus() == stromfinal::LearnStatus::ready ||
          q.learnStatus() == stromfinal::LearnStatus::automatic);
    std::unique_ptr<juce::AudioProcessorEditor> editor(q.createEditor());
    auto *actual = static_cast<StromfinalEditor *>(editor.get());
    for (int percent : {75, 100, 125, 150, 200}) {
        int w = 660 * percent / 100;
        editor->setSize(w, live::EditorGeometry::heightFor(w));
        auto issues = actual->layoutProblems();
        if (!issues.isEmpty())
            std::cerr << issues.joinIntoString("\n") << '\n';
        CHECK(issues.isEmpty());
        NEAR(actual->contentScale(), float(percent) / 100, 0.002f);
    }
    editor->setSize(825, live::EditorGeometry::heightFor(825));
    editor.reset();
    CHECK(q.editorWidth() == 825);
    editor.reset(q.createEditor());
    actual = static_cast<StromfinalEditor *>(editor.get());
    CHECK(editor->getWidth() <= 825);
    CHECK(editor->getWidth() >= 240);
    CHECK(live::EditorGeometry::fitToScreen(1320, 800, 600) < 495);
    CHECK(live::EditorGeometry::heightFor(live::EditorGeometry::fitToScreen(1320, 800, 600)) <= 600 - 64);
    for (double reduction : {0., 4., 8., 12., 16.})
        CHECK(live::GlueGeometry::tipX(reduction) < live::GlueGeometry::tipX(reduction + 4));
    CHECK(live::GlueGeometry::tipX(0) < 222 && live::GlueGeometry::tipX(20) > 222);
    auto picture = editor->createComponentSnapshot(editor->getLocalBounds(), true, 1);
    auto point = picture.getPixelAt(int(70 * actual->contentScale()), int(430 * actual->contentScale()));
    CHECK(point.getBlue() > point.getRed());
    std::cout << "SUCCESS processor " << checks
              << " checks; zero host latency, state, bypass, layout, recall\n";
    return 0;
}
