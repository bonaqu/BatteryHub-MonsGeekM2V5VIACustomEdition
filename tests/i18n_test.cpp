// Test the production language loader and translations without touching registry/settings.
#include "../src/i18n.cpp"
#include <cassert>
#include <cstdio>

int main() {
    g_sources.clear();
    LoadBuiltIn();
    assert(g_sources.count(L"ru") == 1);
    // Use the same language matcher as AutoCode(), with deterministic Windows language lists.
    assert(MatchAutoCode({L"ru-RU", L"en-US"}) == L"ru");
    assert(MatchAutoCode({L"RU-ru"}) == L"ru");
    assert(MatchAutoCode({L"en-US", L"ru-RU"}).empty());
    assert(MatchAutoCode({L"qaa-Qaaa", L"ru-RU"}) == L"ru");
    assert(MatchAutoCode({L"qaa-Qaaa"}).empty());
    assert(MatchAutoCode({L"pt-PT"}) == L"pt-br");
    assert(MatchAutoCode({L"zh-Hant-HK"}) == L"zh-tw");
    assert(MatchAutoCode({L"zh-Hans-CN"}) == L"zh-cn");

    g_choice = L"ru";
    Apply();
    assert(i18n::ActiveCode() == L"ru");
    assert(!i18n::Rtl());
    assert(std::wstring(T(L"Display settings")) == L"Настройки отображения");
    assert(std::wstring(T(L"Battery tracking")) == L"Отслеживание батареи");
    assert(std::wstring(T(L"Last 24 hours and forecast")) == L"За 24 часа и прогноз");
    assert(std::wstring(T(L"Connection: {connection}")) == L"Подключение: {connection}");
    assert(TF(L"Last reading: {age}", {{L"age", TF(L"{count} min ago", {{L"count", L"1"}})}})
           == L"Последний замер: 1 мин назад");
    assert(TF(L"{time} (approx.)", {{L"time", L"~1 д 0 ч"}}) == L"~1 д 0 ч (примерно)");
    assert(TF(L"~{count}d", {{L"count", L"4"}}) == L"~4д");
    assert(std::wstring(T(L"<1h")) == L"<1ч");
    assert(std::wstring(T(L"BatteryHub Dashboard")) == L"BatteryHub — Панель устройств");
    assert(i18n::DeviceDetail(L"L 80%, R 75%, case 40%") == L"Л 80%, П 75%, футляр 40%");
    assert(i18n::DeviceDetail(L"Estimated from use since the last Bluetooth reading (80%)")
           == L"Оценка по времени использования с последнего замера по Bluetooth (80%)");
    assert(i18n::DeviceDetail(L"3900 mV, level 3/5") == L"3900 мВ, уровень 3/5");
    assert(i18n::DeviceDetail(L"approximate (raw 0x11, flags 0x22)")
           == L"Примерно (данные 0x11, флаги 0x22)");
    assert(i18n::DeviceDetail(L"unrecognized protocol value") == L"unrecognized protocol value");

    assert(std::wstring(T(L"Default battery alert")) == L"Предупреждение о заряде");
    const auto required = g_phrases;
    assert(required.size() >= 414 && g_sources.size() == 20);
    for (const auto& [code, source] : g_sources) {
        g_choice = code;
        Apply();
        assert(i18n::ActiveCode() == code);
        assert(i18n::Rtl() == (code == L"ar" || code == L"fa" || code == L"he"));
        for (const auto& [key, value] : required)
            assert(g_phrases.count(key) && !g_phrases.at(key).empty());
    }
    // English remains the original source language, even after Russian was active.
    g_choice = L"en";
    Apply();
    assert(i18n::ActiveCode() == L"en" && g_phrases.empty() && !i18n::Rtl());
    assert(std::wstring(T(L"Display settings")) == L"Display settings");
    assert(TF(L"~{count}d", {{L"count", L"4"}}) == L"~4d");
    assert(i18n::DeviceDetail(L"L 80%, R 75%, case 40%") == L"L 80%, R 75%, case 40%");
    assert(i18n::DeviceDetail(L"3900 mV, level 3/5") == L"3900 mV, level 3/5");
    assert(i18n::DeviceDetail(L"approximate (raw 0x11, flags 0x22)")
           == L"approximate (raw 0x11, flags 0x22)");

    // User language packs remain supported, but cannot override canonical source English.
    AddSource("@code = en\n@name = Wrong\nDisplay settings = NOT ENGLISH\n", L"en");
    assert(!g_sources.count(L"en"));
    AddSource("@code = ru\n@name = Russian\nDisplay settings = Custom label\n", L"ru");
    g_choice = L"ru";
    Apply();
    assert(std::wstring(T(L"Display settings")) == L"Custom label");
    // Real automatic selection remains tied to Windows; no writes to the actual preference.
    g_choice.clear();
    const auto selected = AutoCode();
    Apply();
    assert(i18n::ActiveCode() == (selected.empty() ? L"en" : selected));
    std::puts("i18n: embedded Russian, English source, Windows language priority, formatting, driver details and user override tests passed.");
}
