// Stromfinal 0.2 DEV — AGPL-3.0-only
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace stromfinal {
constexpr double pi = 3.14159265358979323846;
inline double db(double x) noexcept {
    return 20 * std::log10(std::max(1.0e-12, std::abs(x)));
}
inline double gain(double d) noexcept {
    return std::pow(10.0, d / 20);
}
inline double pole(double ms, double sr) noexcept {
    return std::exp(-1 / (ms * 0.001 * sr));
}
template <class T, std::size_t N> class Queue {
    std::array<T, N> data{};
    alignas(64) std::atomic<unsigned> write{0};
    alignas(64) std::atomic<unsigned> read{0};

  public:
    static_assert(std::atomic<unsigned>::is_always_lock_free);
    bool push(const T &t) noexcept {
        auto w = write.load(std::memory_order_relaxed);
        auto n = unsigned((w + 1) % N);
        if (n == read.load(std::memory_order_acquire))
            return false;
        data[w] = t;
        write.store(n, std::memory_order_release);
        return true;
    }
    bool pop(T &t) noexcept {
        auto r = read.load(std::memory_order_relaxed);
        if (r == write.load(std::memory_order_acquire))
            return false;
        t = data[r];
        read.store((r + 1) % N, std::memory_order_release);
        return true;
    }
};
struct Smooth {
    double value = 0, target = 0, step = 0;
    int left = 0, length = 1;
    void prepare(double sr, double ms, double v) noexcept {
        length = std::max(1, int(sr * ms / 1000));
        value = target = v;
        left = 0;
    }
    void set(double v) noexcept {
        if (v != target) {
            target = v;
            left = length;
            step = (v - value) / length;
        }
    }
    void settle() noexcept {
        value = target;
        left = 0;
    }
    double next() noexcept {
        if (left > 0) {
            value += step;
            if (--left == 0)
                value = target;
        }
        return value;
    }
};
// Topology-preserving state-variable filter: stable for all allowed coefficients.
struct SVF {
    double g = 0, k = 1, a1 = 1, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0, m = 0, dbGain = 0;
    void prepare(double sr, double hz, double q = 0.70710678) noexcept {
        g = std::tan(pi * std::min(hz, sr * 0.42) / sr);
        ic1 = ic2 = 0;
        bell(0, q);
    }
    void bell(double d, double q) noexcept {
        dbGain = d;
        double a = std::pow(10., d / 40);
        k = 1 / (q * a);
        a1 = 1 / (1 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
        m = k * (a * a - 1);
    }
    std::array<double, 3> tick(double x) noexcept {
        double v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1;
        ic2 = 2 * v2 - ic2;
        return {v2, v1, x - k * v1 - v2};
    }
    double process(double x) noexcept {
        auto v = tick(x);
        return x + m * v[1];
    }
    double magnitude(double sr, double hz) const noexcept {
        // Equivalent analogue prototype under the bilinear transform.
        double u = std::tan(pi * hz / sr) / g, real = 1 - u * u, imag = k * u;
        return std::sqrt((real * real + std::pow((k + m) * u, 2)) / (real * real + imag * imag));
    }
};

} // namespace stromfinal
