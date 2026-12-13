#include "ProductTypography.h"
#include <BinaryData.h>
#include <stdexcept>
namespace live {
juce::Font productFont(float height) {
    static const auto face=[] {
        auto embedded=juce::Typeface::createSystemTypefaceFor(BinaryData::selawkb_ttf,BinaryData::selawkb_ttfSize);
        if(embedded==nullptr)throw std::runtime_error("Embedded LIVE SERIES Selawik Bold could not be loaded");
        return embedded;
    }();
    return juce::Font(juce::FontOptions(face).withHeight(height).withFallbackEnabled(false));
}
}
