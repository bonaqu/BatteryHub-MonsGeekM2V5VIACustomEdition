#pragma once
#include <windows.h>
#include <functional>
#include <string>
#include <vector>

namespace settings_center {
// All state belongs to the application's existing settings model. The window only
// renders a snapshot and invokes the same commands as the context menu.
enum class Kind { Text, Check, Choice, Button, Report };
struct Row {
    Kind kind = Kind::Text;
    std::wstring label;
    bool enabled = true;
    bool checked = false;
    int selected = 0;
    std::vector<std::wstring> choices;
    std::function<void(int)> apply;
};
struct Section { std::wstring name; std::vector<Row> rows; };
using Factory = std::function<std::vector<Section>()>;
void Show(HWND owner, Factory factory, int page = -1);
void Refresh();
bool IsVisiblePage(int page);
void RefreshVisible(int page);
void Close();
bool PreTranslate(MSG* msg);
}
