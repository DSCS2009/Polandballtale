#pragma once
#include <algorithm>
#include <cstdint>

inline constexpr int logicHz = 60;
inline constexpr int maxRenderHz = 120;

inline double renderRate(double displayHz) {
    return displayHz > 0 ? std::min(displayHz, double(maxRenderHz)) : maxRenderHz;
}

// Store nanoseconds scaled by the tick rate to avoid cumulative rounding.
class FixedClock {
  public:
    int advance(std::uint64_t elapsedNs) {
        // Bound catch-up after a debugger stop or dragging a window.
        units += std::min<std::uint64_t>(elapsedNs, 250000000) * logicHz;
        const int steps = static_cast<int>(units / second);
        units %= second;
        return steps;
    }
    double alpha() const { return double(units) / second; }

  private:
    static constexpr std::uint64_t second = 1000000000;
    std::uint64_t units = 0;
};
