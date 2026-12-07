// MonsGeek M2 V5 VIA receiver (342D:E4D3), experimental battery firmware only.
// Request [00] 08 00 07 ... ; reply 08 00 07 <level> 'M' '2' 01 ...
// 0..100: last radio battery sample; FF: unavailable. No charging/freshness flag.
#include "drivers.h"
#include <cstdio>
#include <cstdarg>

namespace {
constexpr USHORT kVid = 0x342D, kPid = 0xE4D3;
constexpr size_t kPayload = 32;

enum class Result { Unrelated, Unsupported, Invalid, Unavailable, Level, Silent };

// Opt-in diagnostics, no HID paths or unrelated device information.
void Trace(const char* fmt, ...) {
#ifdef _WIN32
    wchar_t enabled[8]{};
    if (GetEnvironmentVariableW(L"MONSGEEK_BATTERY_TRACE", enabled, 8) != 1 || enabled[0] != L'1') return;
    wchar_t temp[MAX_PATH + 1]{};
    DWORD n = GetTempPathW(MAX_PATH + 1, temp);
    if (!n || n > MAX_PATH) return;
    const std::wstring path = std::wstring(temp) + L"MonsGeek-BatteryHub-trace.txt";
    FILE* f = _wfopen(path.c_str(), L"a");
    if (!f) return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fputc('\n', f);
    fclose(f);
#else
    (void)fmt;
#endif
}

Result Parse(const std::vector<BYTE>& report, int& level) {
    // Normally HidDev strips report ID 0, but also accept a full Windows report.
    size_t off = report.size() == kPayload + 1 && report[0] == 0 ? 1 : 0;
    if (report.size() != kPayload + off) return Result::Unrelated;
    const BYTE* r = report.data() + off;
    if (r[1] != 0 || r[2] != 7) return Result::Unrelated;
    if (r[0] == 0xFF) return Result::Unsupported;
    if (r[0] != 0x08) return Result::Unrelated;
    if (r[4] != 'M' || r[5] != '2' || r[6] != 1) return Result::Unsupported;
    if (r[3] == 0xFF) return Result::Unavailable;
    if (r[3] > 100) return Result::Invalid;
    level = r[3];
    return Result::Level;
}

Result Query(HidDev& d, int& level) {
    std::vector<BYTE> req(kPayload + 1, 0);
    req[1] = 0x08;
    req[3] = 0x07;
    d.Flush();
    // Match the successful hidapi test: write first, then read the queued reply.
    if (!d.Write(req, 500)) {
        Trace("write failed");
        return Result::Silent;
    }
    Trace("write OK: 33-byte VIA getter");
    const auto end = GetTickCount64() + 1200ULL;
    for (;;) {
        const LONGLONG left = (LONGLONG)end - (LONGLONG)GetTickCount64();
        if (left <= 0) break;
        std::vector<BYTE> r;
        int n = d.Read(r, (int)left);
        if (n < 0) break;
        char hex[3 * 33 + 1]{};
        for (size_t i = 0; i < r.size() && i < 33; ++i)
            std::snprintf(hex + 3*i, 4, "%02X ", (unsigned)r[i]);
        Trace("read n=%d size=%u RX=%s", n, (unsigned)r.size(), hex);
        const Result got = Parse(r, level);
        if (got != Result::Unrelated) return got;
    }
    Trace("read timeout/no matching response");
    return Result::Silent;
}

std::wstring g_rejectedPath;
ULONGLONG g_retryAt = 0;
}  // namespace

void PollMonsGeekM2(PollContext& ctx) {
    Trace("--- PollMonsGeekM2 v2 ---");
    for (const auto& c : ctx.colls)
        if (c.vid == kVid && c.pid == kPid)
            Trace("collection IF=%d page=%04X usage=%04X in=%u out=%u feat=%u", c.iface,
                  (unsigned)c.page(), (unsigned)c.usage(), (unsigned)c.inLen(),
                  (unsigned)c.outLen(), (unsigned)c.featLen());
    // Interface 2 is the proven receiver Raw HID collection; cable uses interface 1.
    // Do not require the unrelated 64-byte collection to be visible.
    const auto raw = ctx.Find(kVid, kPid, [](const HidColl& c) {
        return c.iface == 2 && c.page() == 0xFF60 && c.usage() == 0x0061 &&
               c.inLen() == 33 && c.outLen() == 33 && c.featLen() == 0;
    });
    const bool claimed = ctx.IsClaimed(kVid, kPid);
    Trace("raw matches=%u claimed=%d", (unsigned)raw.size(), (int)claimed);
    if (raw.empty()) {
        g_rejectedPath.clear();
        g_retryAt = 0;
        return;
    }
    if (claimed || raw.size() != 1) return;
    const HidColl& c = *raw.front();
    if (c.path == g_rejectedPath && GetTickCount64() < g_retryAt) {
        Trace("stock/unsupported backoff");
        return;
    }
    HidDev d;
    if (!d.Open(c)) {
        Trace("open failed");
        return;
    }
    Trace("open OK");
    int level = -1;
    Result got = Query(d, level);
    if (got == Result::Silent) got = Query(d, level);
    Trace("result=%d level=%d", (int)got, level);
    if (got == Result::Unsupported) {
        g_rejectedPath = c.path;
        g_retryAt = GetTickCount64() + 300000ULL;
        return;
    }
    if (got != Result::Level && got != Result::Unavailable) return;
    g_rejectedPath.clear();
    g_retryAt = 0;
    DeviceStatus s;
    s.key = L"monsgeek:342D:E4D3";
    s.name = L"MonsGeek M2 V5 VIA";
    s.kind = DeviceKind::Keyboard;
    s.via = L"2.4 GHz receiver";
    s.graceSec = 1800;
    if (got == Result::Level) s.percent = level;
    ctx.Add(s, kVid, kPid);
    Trace("added device percent=%d", s.percent);
}
