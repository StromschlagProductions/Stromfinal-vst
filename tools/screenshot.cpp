#include "../Tests/SignalFixture.h"
#include "PluginEditor.h"
#include <iostream>
int main(int argc, char **argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc != 2)
        return 1;
    juce::File folder(juce::String::fromUTF8(argv[1]));
    folder.createDirectory();
    StromfinalProcessor p;
    p.prepareToPlay(48000, 512);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> b(2, 512);
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
    auto *e = static_cast<StromfinalEditor *>(editor.get());
    auto input = fixture::readRaw(std::string(TEST_FIXTURE_DIR) + "/orchestra-reference.f32");
    p.command(StromfinalProcessor::start);
    p.serviceAnalysis();
    for (std::size_t offset = 0; offset < input.left.size(); offset += 512) {
        int n = int(std::min(std::size_t(512), input.left.size() - offset));
        b.setSize(2, n);
        for (int i = 0; i < n; ++i) {
            b.setSample(0, i, float(input.left[offset + std::size_t(i)]));
            b.setSample(1, i, float(input.right[offset + std::size_t(i)]));
        }
        p.processBlock(b, midi);
        p.serviceAnalysis();
        e->refreshVisualisation();
    }
    p.command(StromfinalProcessor::finish);
    p.serviceAnalysis();
    e->refreshVisualisation();
    juce::Array<juce::var> names;
    for (int pc : {75, 100, 125, 150, 200}) {
        int w = 660 * pc / 100;
        editor->setSize(w, live::EditorGeometry::heightFor(w));
        auto issues = e->layoutProblems();
        if (!issues.isEmpty()) {
            std::cerr << issues.joinIntoString("\n") << '\n';
            return 2;
        }
        auto name = "Stromfinal-v1.1-TEST-" + juce::String(pc) + ".png";
        auto f = folder.getChildFile(name);
        f.deleteFile();
        juce::FileOutputStream stream(f);
        if (!stream.openedOk() ||
            !juce::PNGImageFormat().writeImageToStream(
                editor->createComponentSnapshot(editor->getLocalBounds(), true, 1), stream))
            return 3;
        names.add(name);
        std::cout << name << " " << w << "x" << editor->getHeight()
                  << " actual JUCE editor / licensed Beethoven reference (not a listening verdict)\n";
    }
    editor->setSize(660, live::EditorGeometry::heightFor(660));
    auto f = folder.getChildFile("Stromfinal-v1.1-TEST-100-HiDPI.png");
    f.deleteFile();
    juce::FileOutputStream stream(f);
    if (!juce::PNGImageFormat().writeImageToStream(
            editor->createComponentSnapshot(editor->getLocalBounds(), true, 2), stream))
        return 4;
    auto *manifest = new juce::DynamicObject();
    manifest->setProperty("images", names);
    manifest->setProperty("source", "Actual JUCE editor, licensed Beethoven reference, real processor LEARN "
                                    "and audio. No musical listening judgment.");
    folder.getChildFile("screenshots.json").replaceWithText(juce::JSON::toString(juce::var(manifest)));
    return 0;
}
