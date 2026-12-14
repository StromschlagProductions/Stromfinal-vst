#pragma once
#include <algorithm>
namespace live {
struct EditorGeometry {
    static constexpr int width = 660, height = 804, minimum = 495, maximum = 1320;
    static int limit(int w) noexcept { return std::clamp(w, minimum, maximum); }
    static int heightFor(int w) noexcept { return int(double(w) * height / width + 0.5); }
    static int fitToScreen(int w, int sw, int sh) noexcept {
        const int room = std::min(sw - 48, int(double(sh - 64) * width / height));
        // On very small displays, fit below 75% to preserve access to every control.
        return std::max(240, std::min(limit(w), room));
    }
};
} // namespace live
