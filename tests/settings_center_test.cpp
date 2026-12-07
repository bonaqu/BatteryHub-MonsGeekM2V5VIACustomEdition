// Exercise the actual native settings window without registry writes or hardware.
#include "../src/settings_center.cpp"
#include <cassert>
#include <cstdio>
static bool rtl=false;
const wchar_t* T(const wchar_t* s){return s;}
std::wstring T(const std::wstring& s){return s;}
bool i18n::Rtl(){return rtl;}
int main() {
    using namespace settings_center;
    bool enabled=false;int selected=0, clicked=0;
    auto factory=[&]{
        std::vector<Section> result;
        for(int p=0;p<7;++p) {
            Section s;s.name=std::to_wstring(p);
            Row c;c.kind=Kind::Check;c.label=L"Check";c.checked=enabled;c.apply=[&](int i){enabled=i!=0;};
            Row v;v.kind=Kind::Choice;v.label=L"Choice";v.choices={L"A",L"B"};v.selected=selected;v.apply=[&](int i){selected=i;};
            Row b;b.kind=Kind::Button;b.label=L"Button";b.apply=[&](int){++clicked;};
            s.rows={c,v,b};
            for(int i=0;i<30;++i){Row row;row.label=L"Text";s.rows.push_back(row);}
            result.push_back(s);
        }
        return result;
    };
    auto pump=[] {MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}};
    Show(nullptr,factory,0);pump();
    assert(root && nav && panel);
    assert(SendMessageW(nav,LB_GETCOUNT,0,0)==7);
    HWND h=GetDlgItem(panel,kFirst);assert(h);
    SendMessageW(h,BM_SETCHECK,BST_CHECKED,0);
    SendMessageW(panel,WM_COMMAND,MAKEWPARAM(kFirst,BN_CLICKED),(LPARAM)h);pump();assert(enabled);
    h=GetDlgItem(panel,kFirst+1);assert(h);
    SendMessageW(h,CB_SETCURSEL,1,0);
    SendMessageW(panel,WM_COMMAND,MAKEWPARAM(kFirst+1,CBN_SELCHANGE),(LPARAM)h);pump();assert(selected==1);
    h=GetDlgItem(panel,kFirst+2);assert(h);
    SendMessageW(panel,WM_COMMAND,MAKEWPARAM(kFirst+2,BN_CLICKED),(LPARAM)h);pump();assert(clicked==1);
    SendMessageW(panel,WM_VSCROLL,SB_BOTTOM,0);assert(scroll>0);
    SendMessageW(nav,LB_SETCURSEL,6,0);
    SendMessageW(root,WM_COMMAND,MAKEWPARAM(kNav,LBN_SELCHANGE),(LPARAM)nav);
    assert(IsVisiblePage(6)&&scroll==0);
    rtl=true;Refresh();pump();assert(GetWindowLongPtrW(root,GWL_EXSTYLE)&WS_EX_LAYOUTRTL);
    rtl=false;Refresh();pump();assert(!(GetWindowLongPtrW(root,GWL_EXSTYLE)&WS_EX_LAYOUTRTL));
    Close();assert(!root);
    std::puts("Settings center: 7 sections, checkboxes, choices, callbacks, scrolling, RTL and lifecycle passed.");
}
