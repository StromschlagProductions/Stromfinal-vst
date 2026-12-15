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
    for (int block = 0; block < 500; ++block) {
        for (int i = 0; i < 512; ++i) {
            double t = double(block * 512 + i) / 48000;
            float v =
                float(0.39 *
                      (std::sin(2 * stromfinal::pi * 110 * t) + 0.4 * std::sin(2 * stromfinal::pi * 331 * t) +
                       0.25 * std::sin(2 * stromfinal::pi * 1900 * t)) *
                      (0.6 + 0.4 * std::sin(2 * stromfinal::pi * 0.6 * t)));
            b.setSample(0, i, v);
            b.setSample(1, i, v * 0.93f);
        }
        p.processBlock(b, midi);
        if (block % 3 == 0)
            e->refreshVisualisation();
    }
    juce::Array<juce::var> names;
    for (int pc : {75, 100, 125, 150, 200}) {
        int w = 660 * pc / 100;
        editor->setSize(w, live::EditorGeometry::heightFor(w));
        auto issues = e->layoutProblems();
        if (!issues.isEmpty()) {
            std::cerr << issues.joinIntoString("\n") << '\n';
            return 2;
        }
        auto name = "Stromfinal-0.3-DEV-" + juce::String(pc) + ".png";
        auto f = folder.getChildFile(name);
        f.deleteFile();
        juce::FileOutputStream stream(f);
        if (!stream.openedOk() ||
            !juce::PNGImageFormat().writeImageToStream(
                editor->createComponentSnapshot(editor->getLocalBounds(), true, 1), stream))
            return 3;
        names.add(name);
        std::cout << name << " " << w << "x" << editor->getHeight()
                  << " actual JUCE editor / synthetic test signal\n";
    }
    editor->setSize(660, live::EditorGeometry::heightFor(660));
    auto f = folder.getChildFile("Stromfinal-0.3-DEV-100-HiDPI.png");
    f.deleteFile();
    juce::FileOutputStream stream(f);
    if (!juce::PNGImageFormat().writeImageToStream(
            editor->createComponentSnapshot(editor->getLocalBounds(), true, 2), stream))
        return 4;
    auto *manifest = new juce::DynamicObject();
    manifest->setProperty("images", names);
    manifest->setProperty("source",
                          "Actual JUCE editor, synthetic 110/331/1900 Hz input. No music listening test.");
    folder.getChildFile("screenshots.json").replaceWithText(juce::JSON::toString(juce::var(manifest)));
    return 0;
}
