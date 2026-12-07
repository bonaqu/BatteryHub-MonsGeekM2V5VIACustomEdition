// MonsGeek custom firmware protocol regression; fake HID, no hardware access.
#include "../src/drivers/monsgeek_m2.cpp"
#include <cassert>
#include <deque>
#include <cstdio>

namespace {
std::deque<std::vector<BYTE>> replies;
std::vector<BYTE> response;
int opens = 0, writes = 0;
bool openOk = true, silent = false, writeOk = true;
std::vector<BYTE> Reply(BYTE level, bool full = false) {
    std::vector<BYTE> r(32, 0);
    r[0] = 8; r[2] = 7; r[3] = level; r[4] = 'M'; r[5] = '2'; r[6] = 1;
    if (full) r.insert(r.begin(), 0);
    return r;
}
HidColl Receiver() {
    HidColl c;
    c.path = L"fake-monsgeek-receiver"; c.vid = 0x342D; c.pid = 0xE4D3; c.iface = 2;
    c.caps.UsagePage = 0xFF60; c.caps.Usage = 0x0061;
    c.caps.InputReportByteLength = c.caps.OutputReportByteLength = 33;
    return c;
}
PollContext Poll(std::vector<HidColl> colls, bool claimed = false) {
    opens = writes = 0; replies.clear();
    PollContext ctx; ctx.colls = std::move(colls);
    if (claimed) ctx.Claim(0x342D, 0xE4D3);
    PollMonsGeekM2(ctx);
    return ctx;
}
}
bool HidDev::Open(const HidColl& c) { c_ = c; ++opens; return openOk; }
void HidDev::Close() {}
void HidDev::Flush() { replies.clear(); }
bool HidDev::Write(const std::vector<BYTE>& req, int timeout) {
    assert(timeout == 500 && req.size() == 33 && req[0] == 0 && req[1] == 8 && req[2] == 0 && req[3] == 7);
    for (size_t i = 4; i < req.size(); ++i) assert(req[i] == 0);
    ++writes;
    if (writeOk && !silent) { replies.push_back({1, 2, 3}); replies.push_back(response); }
    return writeOk;
}
int HidDev::Read(std::vector<BYTE>& r, int timeout) {
    assert(timeout > 0 && timeout <= 1200);
    if (replies.empty()) return -1;
    r = replies.front(); replies.pop_front(); return (int)r.size();
}
int main() {
    for (int i = 0; i < 256; ++i) {
        for (bool full : {false, true}) {
            int level = -1;
            const auto result = Parse(Reply((BYTE)i, full), level);
            if (i <= 100) assert(result == Result::Level && level == i);
            else if (i == 255) assert(result == Result::Unavailable && level == -1);
            else assert(result == Result::Invalid && level == -1);
        }
    }
    int level = -1;
    auto wrong = Reply(100); wrong[4] = 'X';
    assert(Parse(wrong, level) == Result::Unsupported);
    wrong = Reply(100); wrong[6] = 2;
    assert(Parse(wrong, level) == Result::Unsupported);
    assert(Parse({}, level) == Result::Unrelated);
    auto c = Receiver();
    for (int i : {0, 100, 255}) {
        response = Reply((BYTE)i);
        auto ctx = Poll({c});
        assert(opens == 1 && writes == 1 && ctx.out.size() == 1);
        assert(ctx.IsClaimed(c.vid, c.pid) && ctx.out[0].kind == DeviceKind::Keyboard);
        assert(ctx.out[0].key == L"monsgeek:342D:E4D3" && ctx.out[0].percent == (i == 255 ? -1 : i));
    }
    response = Reply(100, true);
    assert(Poll({c}).out[0].percent == 100);
    auto cable = c; cable.iface = 1;
    assert(Poll({cable}).out.empty() && opens == 0);
    for (int i = 0; i < 7; ++i) {
        auto wrongC = c;
        if (i == 0) ++wrongC.vid;
        if (i == 1) ++wrongC.pid;
        if (i == 2) ++wrongC.caps.UsagePage;
        if (i == 3) ++wrongC.caps.Usage;
        if (i == 4) ++wrongC.caps.InputReportByteLength;
        if (i == 5) ++wrongC.caps.OutputReportByteLength;
        if (i == 6) ++wrongC.caps.FeatureReportByteLength;
        assert(Poll({wrongC}).out.empty() && opens == 0);
    }
    assert(Poll({c, c}).out.empty() && opens == 0);
    assert(Poll({c}, true).out.empty() && opens == 0);
    openOk = false; assert(Poll({c}).out.empty() && writes == 0); openOk = true;
    writeOk = false; assert(Poll({c}).out.empty() && writes == 2); writeOk = true;
    silent = true; assert(Poll({c}).out.empty() && writes == 2); silent = false;
    response = Reply(101); assert(Poll({c}).out.empty() && writes == 1);
    response = Reply(100); response[0] = 0xFF;
    assert(Poll({c}).out.empty() && writes == 1);
    assert(Poll({c}).out.empty() && opens == 0); // stock firmware backoff
    Poll({}); // unplug resets backoff
    response = Reply(100);
    assert(Poll({c}).out.size() == 1);
    std::puts("MonsGeek M2: 512 parser cases, signature, receiver filter, zero/unavailable, retry and stock backoff OK");
}
