// Runs every driver in order. Vendor drivers go first and claim the devices they handle; the
// generic fallbacks then only look at what is left.
#include "devices.h"

#include <algorithm>
#include <cstdio>
#include <cwchar>

#include "battery_history.h"
#include "adaptive_poll.h"
#include "drivers/drivers.h"
#include "report.h"
#include "hid.h"

namespace {

// HKCU\Software\WirelessBattery\IgnoreDevices (REG_SZ): "VID:PID" pairs in hex, separated by spaces,
// commas or semicolons (e.g. "28BD:0947, 046D:C547"). No driver ever opens those devices (issue #232).
std::vector<std::pair<USHORT, USHORT>> IgnoredDevices() {
    std::vector<std::pair<USHORT, USHORT>> out;
    wchar_t buf[1024];
    DWORD size = sizeof(buf);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\WirelessBattery", L"IgnoreDevices", RRF_RT_REG_SZ, nullptr, buf, &size) !=
        ERROR_SUCCESS)
        return out;
    for (const wchar_t* p = buf; *p;) {
        unsigned vid = 0, pid = 0;
        int used = 0;
        if (swscanf(p, L" %x:%x%n", &vid, &pid, &used) == 2 && used > 0) {
            out.push_back({ (USHORT)vid, (USHORT)pid });
            p += used;
        } else {
            p++;
        }
        while (*p == L',' || *p == L';' || *p == L' ') p++;
    }
    return out;
}

// Conservative receiver isolation. Only the exact known single-receiver layouts below are
// eligible for individual backoff. Other drivers retain their upstream behavior.
struct ReceiverCache {
    adaptive_poll::ReceiverPolicy policy;
    std::vector<std::wstring> topology;
    DeviceStatus last;
    bool known = false;

    void Reset() { policy.Reset(); topology.clear(); last = {}; known = false; }

    void Poll(PollContext& ctx, void (*driver)(PollContext&), USHORT vid,
              bool (*isReceiver)(const HidColl&), bool adaptive, bool force, std::uint64_t interval) {
        std::vector<std::wstring> topologyNow;
        const HidColl* raw = nullptr;
        bool ambiguous = false;
        for (const auto& c : ctx.colls) {
            if (c.vid != vid) continue;
            topologyNow.push_back(c.path);
            if (isReceiver(c)) {
                if (raw) ambiguous = true;
                raw = &c;
            }
        }
        // Never skip on a cable, multiple receivers, changed topology or an already claimed device.
        if (raw) for (const auto& c : ctx.colls)
            if (c.vid == vid && (c.pid != raw->pid ||
                (vid == 0x342D && c.iface == 1 && c.page() == 0xFF60 && c.usage() == 0x0061)))
                ambiguous = true;
        if (!adaptive || !raw || ambiguous || ctx.IsClaimed(vid, raw->pid)) {
            Reset();
            driver(ctx);
            return;
        }
        std::sort(topologyNow.begin(), topologyNow.end());
        if (topologyNow != topology) { Reset(); topology = std::move(topologyNow); }
        const USHORT pid = raw->pid;
        const auto now = GetTickCount64();
        auto unavailable = [&](bool deferred) {
            DeviceStatus s = last;
            s.percent = -1;
            s.levelText.clear();
            s.detail.clear();
            s.batteries.clear();
            s.charging = s.full = false;
            s.cachedReading = true;
            s.pollDeferred = deferred;
            // Do not infer sleep from silence.
            if (!deferred) s.asleep = false;
            ctx.Add(s, vid, pid);
        };
        if (known && !policy.Due(now, interval, force)) {
            unavailable(true);
            return;
        }
        const size_t start = ctx.out.size();
        driver(ctx);
        if (ctx.out.size() == start + 1 && ctx.IsClaimed(vid, pid)) {
            last = ctx.out.back();
            known = true;
            policy.Observe(adaptive_poll::Active(last), now);
        } else if (ctx.out.size() == start && known && !ctx.IsClaimed(vid, pid)) {
            policy.Observe(false, now);
            last.asleep = false;
            unavailable(false);
        } else {
            Reset();  // shared/multi-device results must not be cached
        }
    }
};
ReceiverCache g_monsgeekReceiver, g_wlmouseReceiver;

bool MonsGeekReceiver(const HidColl& c) {
    return c.pid == 0xE4D3 && c.iface == 2 && c.page() == 0xFF60 && c.usage() == 0x0061 &&
           c.inLen() == 33 && c.outLen() == 33 && c.featLen() == 0;
}
bool WLMouseReceiver(const HidColl& c) {
    switch (c.pid) {
        case 0xA856: case 0xA860: case 0xA868: case 0xA870: case 0xA878:
        case 0xA880: case 0xA883: case 0xA885: break;
        default: return false;
    }
    return c.page() == 0xFFFF && c.featLen() >= 65;
}

}  // namespace

std::vector<DeviceStatus> PollAllDevices() { return PollAllDevices(false, true, 60000); }

std::vector<DeviceStatus> PollAllDevices(bool adaptive, bool force, std::uint64_t intervalMs) {
    PollContext ctx;
    ctx.seenBefore = &battery_history::KeysAtStartup();
    ctx.colls = EnumHid();
    auto ignored = IgnoredDevices();
    if (!ignored.empty())
        ctx.colls.erase(std::remove_if(ctx.colls.begin(), ctx.colls.end(), [&](const HidColl& c) {
                            return std::find(ignored.begin(), ignored.end(), std::make_pair(c.vid, c.pid)) != ignored.end();
                        }),
                        ctx.colls.end());
    PollSinowealthReceiver(ctx);
    PollGlorious(ctx);
    PollAula(ctx);       // before Kysona (shares the 3554 vendor id) and SONiX (shares 05AC:024F)
    PollAulaMouse(ctx);
    PollAulaHeadset(ctx);
    PollEweadn(ctx);     // BeiYing mice: EWEADN S9 on 372E:1026/1033/103D/1055 receivers or 1027/1029/105E/108D cables, RK M3 on 1019 / 102A (AULA keeps 106C)
    PollDareu(ctx);
    PollPiao(ctx);       // IPI PIAO mouse on 372E:1014 receiver (and wired 1015/1028/1056)
    PollZenith(ctx);
    PollDarmoshark(ctx);
    PollDarmosharkNrf(ctx);
    PollAtkSerial(ctx);  // before Kysona, which shares the ATK vendor id
    PollAtkMercury(ctx); // before Kysona, which must not send mouse queries to the Mercury receiver
    PollAtkKeyboard(ctx);
    PollRedragonEvision(ctx);
    PollPulsar(ctx);     // before Kysona, which also scans the 3710 vendor id
    PollAtkBitmouse(ctx);  // before Kysona, which would probe the NK dongle with the wrong protocol
    PollChimera(ctx);      // Chimera V2 mouse (3554:F512), before Kysona which shares the 3554 vendor id
    PollKysona(ctx);
    PollKeychron(ctx);
    PollCherry(ctx);
    PollNuphy(ctx);
    PollWobkey(ctx);
    PollNuphyHalo96(ctx);
    PollCrociris(ctx);
    PollXiberia(ctx);
    PollArbiter(ctx);    // before Lamzu, which shares the 373E vendor id
    PollLamzu(ctx);
    PollEndgame(ctx);
    PollEndgameWe(ctx);
    PollVaxee(ctx);
    g_wlmouseReceiver.Poll(ctx, PollWlmouse, 0x36A7, WLMouseReceiver, adaptive, force, intervalMs);
    PollFinalmouse(ctx);
    PollScyrox(ctx);
    PollNinjutso(ctx);
    PollSprime(ctx);
    PollRawm(ctx);
    PollAkko(ctx);
    PollRongyuan(ctx);
    PollVgnClient(ctx);  // VGN: after the drivers that already claim VGN ids (320F ATK keyboards, 3554 Kysona/AULA, 3151 Rongyuan)
    PollSonix(ctx);
    g_monsgeekReceiver.Poll(ctx, PollMonsGeekM2, 0x342D, MonsGeekReceiver, adaptive, force, intervalMs);
    PollViaDongle(ctx);
    PollSemico(ctx);
    PollAjazzAk992(ctx);
    PollSonyInzone(ctx);
    PollPlayStationLink(ctx);
    PollFractal(ctx);
    PollJabra(ctx);
    PollJbl(ctx);
    PollRog(ctx);
    PollZowie(ctx);
    PollRoyalKludge(ctx);
    PollMchose(ctx);
    PollMchoseA5(ctx);
    PollRapoo(ctx);
    PollAreson(ctx);
    PollMchoseG3(ctx);
    PollMsi(ctx);
    PollMachenike(ctx);  // before Ajazz in PollMiscMice, which shares the L7's 248A vendor id
    PollNiceboy(ctx);    // exact 248A:FA02 match, also before the Ajazz / Delux pollers
    PollMchoseModern(ctx);
    PollMchoseHeadset(ctx);
    PollMchoseV9Pro(ctx);
    PollMchoseV9Turbo(ctx);  // V9 Turbo family: bare frame, not the MC one above
    PollVgn(ctx);
    PollMchoseKeyboard(ctx);  // 3837:3033 receiver, before the generic fallbacks
    PollMiscMice(ctx);
    PollFantech(ctx);
    PollRaigor(ctx);
    PollRazerHeadsets(ctx);  // before the generic Razer driver, which shares the vendor id
    PollBarracudaPro(ctx);   // before the generic Razer driver as well
    PollHyperX(ctx);
    PollLogitechG435(ctx);  // before the HID++ driver, which shares the vendor id
    PollLogitechG435Jieli(ctx);
    PollLogitechG735(ctx);  // likewise
    PollAstro(ctx);
    PollLogitech(ctx);
    PollRazer(ctx);
    PollSteelSeriesElite(ctx);
    PollSteelSeries(ctx);
    PollAudeze(ctx);
    PollEndorfy(ctx);
    PollTurtleBeach(ctx);
    PollRoccat(ctx);
    PollAkg(ctx);
    PollNzxt(ctx);
    PollPlantronics(ctx);
    PollCorsair(ctx);
    PollCoolerMaster(ctx);
    PollPlayStation(ctx);
    PollSwitchPro(ctx);
    PollSteamController(ctx);
    PollGameSir(ctx);
    PollFlydigi(ctx);
    PollGameSirCyclone(ctx);
    PollGameSirSapjoy(ctx);  // Tarantula Pro / NovaPro: SAPJoy device info on FF A0 (Nova and Cyclone 2 above keep their ids)
    PollGameSirBle(ctx);  // Cyclone Pro: battery over BLE; claims its dongle before the XInput fallback
    Poll8BitDo(ctx);
    PollBeitong(ctx);  // before the XInput fallback, which only sees the receiver as wired
    PollAirPods(ctx);  // before the Bluetooth fallback, which has no level for AirPods
    PollPhoneLink(ctx);
    PollGalaxyBuds(ctx);  // before the Bluetooth fallback, which skips devices already listed by name
    PollNothingEar(ctx);  // before the Bluetooth fallback, which skips devices already listed by name
    PollSonyHeadphones(ctx);  // before the Bluetooth fallback, which skips devices already listed by name
    PollMarshall(ctx);    // EMBERTON II: Windows has no level for it; before the Bluetooth fallback as well
    PollSoundcore(ctx);   // before the Bluetooth fallback: works even with Hands-Free AG disabled
    PollMoondrop(ctx);
    PollDarkrim(ctx);
    PollAlienware(ctx);
    PollMaono(ctx);  // MAONO PD200W receiver (352F:040E), experimental battery query
    PollPressPlayIcarus(ctx);
    PollHeadsetControl(ctx);
    PollJblSpeaker(ctx);  // before the Bluetooth fallback, which skips devices already listed by name
    PollBluetooth(ctx);   // before the generic HID check: Windows' own level wins for the same device
    PollGenericHid(ctx);
    PollArmorX(ctx);  // claims 045E:0B12 so the Xbox fallback skips the dongle's fake "Full" (PR #145)
    PollXInput(ctx);
    PollUnsupported(ctx);  // menu only: "No battery info"
    for (auto& s : ctx.out) if (s.key == L"monsgeek:342D:E4D3") s.sampleAgeUnknown = true;
    return ctx.out;
}

std::wstring DumpHidCollections() {
    std::wstring out = L"VID:PID    IF  UsagePg:Usage  In  Out Feat  Product\n";
    for (const auto& c : EnumHid()) {
        wchar_t line[160];
        swprintf(line, 160, L"%04X:%04X  %2d  %04X:%04X    %3u %3u %3u   ", c.vid, c.pid, c.iface, c.page(), c.usage(), c.inLen(), c.outLen(),
                 c.featLen());
        out += line + HidProduct(c) + L"\n";
    }
    out += report::DumpExtras();  // unopenable HID collections, non-HID USB devices, Bluetooth devices
    out += DumpXentaFrames();
    out += DumpAstroFrames();
    out += DumpAirPodsStatus();
    return out;
}

void ShutdownDevices() {
    ShutdownAirPods();
}
