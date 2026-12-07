#pragma once
// Monotonic, bounded adaptive polling policy. Never guesses a battery percentage or sleep state.
#include "devices.h"
#include <algorithm>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace adaptive_poll {
constexpr std::uint64_t kMaxIdleMs = 5 * 60 * 1000;
inline std::uint64_t Delay(std::uint64_t base, unsigned failures) {
    base = std::max<std::uint64_t>(1000, base);
    const auto ceiling = std::max(base, kMaxIdleMs);
    for (unsigned i = 0; i < std::min(failures, 8u) && base < ceiling; ++i)
        base = base > ceiling / 2 ? ceiling : base * 2;
    return base;
}
inline bool Active(const DeviceStatus& s) {
    return !s.unsupported && !s.pollDeferred && !s.cachedReading && s.connected && !s.asleep &&
           (s.percent >= 0 || !s.levelText.empty());
}
inline bool AnyActive(const std::vector<DeviceStatus>& v) {
    return std::any_of(v.begin(), v.end(), Active);
}
class IdlePolicy {
    unsigned inactive_ = 0;
public:
    void Reset() { inactive_ = 0; }
    std::uint64_t Observe(const std::vector<DeviceStatus>& v, std::uint64_t base) {
        if (AnyActive(v)) Reset();
        else inactive_ = std::min(8u, inactive_ + 1);
        return Delay(base, inactive_);
    }
};
// Receiver retries are independent of the application's discovery interval.
class ReceiverPolicy {
    unsigned failures_ = 0;
    std::uint64_t attempted_ = 0;
public:
    void Reset() { failures_ = 0; attempted_ = 0; }
    void Observe(bool active, std::uint64_t now) {
        if (active) Reset();
        else { failures_ = std::min(8u, failures_ + 1); attempted_ = now; }
    }
    bool Due(std::uint64_t now, std::uint64_t base, bool force) const {
        return force || failures_ < 2 || now < attempted_ || now - attempted_ >= Delay(base, failures_);
    }
};
inline bool NeedsRetry(const std::set<std::wstring>& before, const std::vector<DeviceStatus>& v) {
    for (const auto& key : before) {
        auto it = std::find_if(v.begin(), v.end(), [&](const DeviceStatus& s) { return s.key == key; });
        if (it == v.end()) return true;
        if (!it->pollDeferred && it->connected && !it->asleep && it->percent < 0 && it->levelText.empty()) return true;
    }
    return false;
}
inline std::set<std::wstring> ActiveKeys(const std::vector<DeviceStatus>& v) {
    std::set<std::wstring> out;
    for (const auto& s : v) if (Active(s)) out.insert(s.key);
    return out;
}
} // namespace adaptive_poll
