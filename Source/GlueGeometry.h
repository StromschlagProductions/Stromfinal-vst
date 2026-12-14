#pragma once
#include <algorithm>
#include <cmath>
namespace live {
struct GlueGeometry {
    static double angle(double gr) noexcept {
        return (-60 + std::clamp(gr, 0., 20.) * 6) * 3.14159265358979323846 / 180;
    }
    static double tipX(double gr) noexcept { return 222 + std::sin(angle(gr)) * 78; }
    static double tipY(double gr) noexcept { return 496 - std::cos(angle(gr)) * 78; }
};
} // namespace live
