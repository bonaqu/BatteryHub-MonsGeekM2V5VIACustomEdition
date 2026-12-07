#pragma once
// Shared history geometry: actual timestamps, no invented observations, no lines across long gaps.
#include <algorithm>
#include <cstdint>
#include <cstdlib>

namespace chart_policy {
// The history normally records stable levels every 30 min; a missing interval
// longer than 90 min is drawn as a gap, not an interpolated discharge.
constexpr std::int64_t kMaxGapSeconds = 90 * 60;
inline bool ValidLevel(int p) { return p >= 0 && p <= 100; }
inline double Fraction(std::int64_t t, std::int64_t from, std::int64_t to) {
    if (to <= from) return 0.0;
    if (t <= from) return 0.0;
    if (t >= to) return 1.0;
    return (double)(t - from) / (double)(to - from);
}
inline bool Join(std::int64_t a, int pa, std::int64_t b, int pb) {
    return ValidLevel(pa) && ValidLevel(pb) && b > a &&
           b - a <= kMaxGapSeconds && std::abs(pb - pa) <= 25;
}
} // namespace chart_policy
