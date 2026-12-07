#include "settings_center.h"
#include "i18n.h"
#include <algorithm>
#include <utility>
#include <commctrl.h>

namespace settings_center {
namespace {
constexpr wchar_t kRoot[] = L"BatteryHubSettingsCenter";
constexpr wchar_t kPanel[] = L"BatteryHubSettingsPanel";
constexpr UINT kRebuild = WM_APP + 71;
constexpr int kNav = 100;
constexpr int kFirst = 1000;
HWND root = nullptr, nav = nullptr, panel = nullptr;
HFONT font = nullptr;
Factory model;
std::vector<Section> sections;
struct Item { HWND control; HWND label; int top, height; Kind kind; size_t row; };
std::vector<Item> items;
int page = 0, scroll = 0, total = 0;
bool building = false, pending = false, deferred = false;
int Scale(int v) { return MulDiv(v, root ? (int)GetDpiForWindow(root) : 96, 96); }
void Layout();
void Rebuild(bool resetScroll);
void RequestRebuild() {
    if (root && !pending) { pending = true; PostMessageW(root,kRebuild,0,0); }
}
HWND Control(HWND parent, const wchar_t* cls, const std::wstring& text, DWORD style, int id=0, DWORD ex=0) {
    HWND h=CreateWindowExW(ex,cls,text.c_str(),WS_CHILD|WS_VISIBLE|style,0,0,0,0,parent,
                           id ? (HMENU)(INT_PTR)id : nullptr,GetModuleHandleW(nullptr),nullptr);
    if(h && font) SendMessageW(h,WM_SETFONT,(WPARAM)font,TRUE);
    return h;
}
void ClearItems() {
    for(const auto& item:items) { if(item.control) DestroyWindow(item.control); if(item.label) DestroyWindow(item.label); }
    items.clear();
}
void Font() {
    HFONT old=font;
    font=CreateFontW(-Scale(15),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
                     CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    if(nav && font) SendMessageW(nav,WM_SETFONT,(WPARAM)font,TRUE);
    if(old) DeleteObject(old);
}
void LayoutRows() {
    if(!panel) return;
    RECT rc{}; GetClientRect(panel,&rc);
    const int w=std::max(Scale(120),(int)rc.right-Scale(30));
    SCROLLINFO si{sizeof(si),SIF_RANGE|SIF_PAGE|SIF_POS};
    si.nMin=0; si.nMax=std::max(0,total-1); si.nPage=std::max(0L,rc.bottom);
    scroll=std::clamp(scroll,0,std::max(0,total-(int)rc.bottom)); si.nPos=scroll;
    SetScrollInfo(panel,SB_VERT,&si,TRUE);
    for(const auto& item:items) {
        const int y=item.top-scroll;
        if(item.label) MoveWindow(item.label,Scale(15),y,w,Scale(24),TRUE);
        int dy=item.label?Scale(26):0;
        int height=item.kind==Kind::Choice?Scale(240):item.height-dy-Scale(5);
        MoveWindow(item.control,Scale(15),y+dy,w,std::max(Scale(20),height),TRUE);
        // Keep off-page controls out of the tab order until they enter the viewport.
        bool visible=y+item.height>0 && y<rc.bottom;
        ShowWindow(item.control,visible?SW_SHOWNA:SW_HIDE);
        if(item.label) ShowWindow(item.label,visible?SW_SHOWNA:SW_HIDE);
    }
    InvalidateRect(panel,nullptr,TRUE);
}
void Layout() {
    if(!root || !nav || !panel) return;
    RECT rc{}; GetClientRect(root,&rc);
    int pad=Scale(10), side=std::min(Scale(190),std::max(Scale(115),(int)rc.right/3));
    MoveWindow(nav,pad,pad,side,std::max(0,(int)rc.bottom-2*pad),TRUE);
    MoveWindow(panel,side+2*pad,pad,std::max(0,(int)rc.right-side-3*pad),std::max(0,(int)rc.bottom-2*pad),TRUE);
    LayoutRows();
}
void Mirror(HWND h) {
    if(!h) return;
    LONG_PTR style=GetWindowLongPtrW(h,GWL_EXSTYLE);
    LONG_PTR desired=i18n::Rtl()?style|WS_EX_LAYOUTRTL:style&~(LONG_PTR)WS_EX_LAYOUTRTL;
    if(style!=desired) {
        SetWindowLongPtrW(h,GWL_EXSTYLE,desired);
        SetWindowPos(h,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
    }
}
void Rebuild(bool resetScroll) {
    if(!root || !model || building) return;
    building=true; deferred=false;
    HWND focused=GetFocus();
    const int focusId=focused && IsChild(panel,focused) ? GetDlgCtrlID(focused) : 0;
    Mirror(root);Mirror(nav);Mirror(panel);
    ClearItems();
    sections=model();
    if(sections.empty()) { building=false; return; }
    page=std::clamp(page,0,(int)sections.size()-1);
    if(resetScroll) scroll=0;
    SetWindowTextW(root,T(L"BatteryHub Settings"));
    SendMessageW(nav,LB_RESETCONTENT,0,0);
    for(const auto& section:sections) SendMessageW(nav,LB_ADDSTRING,0,(LPARAM)section.name.c_str());
    SendMessageW(nav,LB_SETCURSEL,page,0);
    int y=Scale(12);
    const auto& rows=sections[page].rows;
    for(size_t i=0;i<rows.size();++i) {
        const auto& r=rows[i]; HWND c=nullptr,label=nullptr; int height=Scale(34);
        const int id=kFirst+(int)i;
        switch(r.kind) {
        case Kind::Text:
            c=Control(panel,L"STATIC",r.label,SS_LEFT|SS_NOPREFIX);
            height=Scale(50); break;
        case Kind::Check:
            c=Control(panel,L"BUTTON",r.label,BS_AUTOCHECKBOX|BS_MULTILINE|WS_TABSTOP,id);
            SendMessageW(c,BM_SETCHECK,r.checked?BST_CHECKED:BST_UNCHECKED,0);
            height=Scale(38); break;
        case Kind::Choice:
            label=Control(panel,L"STATIC",r.label,SS_LEFT|SS_NOPREFIX);
            c=Control(panel,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,id);
            for(const auto& choice:r.choices) SendMessageW(c,CB_ADDSTRING,0,(LPARAM)choice.c_str());
            SendMessageW(c,CB_SETCURSEL,r.selected,0);
            height=Scale(63); break;
        case Kind::Button:
            c=Control(panel,L"BUTTON",r.label,BS_PUSHBUTTON|BS_MULTILINE|WS_TABSTOP,id);
            height=Scale(39); break;
        case Kind::Report:
            c=Control(panel,L"EDIT",r.label,ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP,id,WS_EX_CLIENTEDGE);
            height=Scale(230); break;
        }
        if(c) EnableWindow(c,r.enabled);
        if(label) EnableWindow(label,r.enabled);
        items.push_back({c,label,y,height,r.kind,i}); y+=height;
    }
    total=y+Scale(10); building=false;
    Layout();
    if(focusId>=kFirst) { HWND h=GetDlgItem(panel,focusId); if(h && IsWindowEnabled(h) && IsWindowVisible(h)) SetFocus(h); }
}
void Command(WPARAM wp) {
    if(building || sections.empty()) return;
    int id=LOWORD(wp), code=HIWORD(wp);
    if(id==kNav && code==LBN_SELCHANGE) {
        int next=(int)SendMessageW(nav,LB_GETCURSEL,0,0);
        if(next>=0 && next!=(int)page) { page=next; Rebuild(true); }
        return;
    }
    const int i=id-kFirst;
    if(i<0 || page<0 || page>=(int)sections.size() || i>=(int)sections[page].rows.size()) return;
    auto& r=sections[page].rows[i];
    if(r.kind==Kind::Choice && code==CBN_CLOSEUP && deferred) { deferred=false; RequestRebuild(); }
    if(!r.enabled || !r.apply) return;
    HWND h=GetDlgItem(panel,id); int value=0;
    if(r.kind==Kind::Check && code==BN_CLICKED) value=SendMessageW(h,BM_GETCHECK,0,0)==BST_CHECKED;
    else if(r.kind==Kind::Choice && code==CBN_SELCHANGE) {
        value=(int)SendMessageW(h,CB_GETCURSEL,0,0);
        if(value<0 || value>=(int)r.choices.size()) return;
    } else if(r.kind!=Kind::Button || code!=BN_CLICKED) return;
    auto apply=r.apply;
    apply(value); // copy before invoking: a command may open a nested message loop
    RequestRebuild();
}
LRESULT CALLBACK PanelProc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_COMMAND) { Command(wp); return 0; }
    if(msg==WM_MOUSEWHEEL || msg==WM_VSCROLL) {
        RECT rc{};GetClientRect(h,&rc);
        if(msg==WM_MOUSEWHEEL) scroll-=MulDiv(GET_WHEEL_DELTA_WPARAM(wp),Scale(90),WHEEL_DELTA);
        else switch(LOWORD(wp)) {
            case SB_LINEUP:scroll-=Scale(30);break; case SB_LINEDOWN:scroll+=Scale(30);break;
            case SB_PAGEUP:scroll-=rc.bottom;break; case SB_PAGEDOWN:scroll+=rc.bottom;break;
            case SB_TOP:scroll=0;break;case SB_BOTTOM:scroll=total;break;
            case SB_THUMBTRACK:case SB_THUMBPOSITION:{
                SCROLLINFO si{sizeof(si),SIF_TRACKPOS};GetScrollInfo(h,SB_VERT,&si);scroll=si.nTrackPos;break;
            }
        }
        LayoutRows();return 0;
    }
    return DefWindowProcW(h,msg,wp,lp);
}
LRESULT CALLBACK RootProc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_CREATE:
        root=h; Font();
        nav=Control(h,L"LISTBOX",L"",LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|WS_TABSTOP|WS_VSCROLL,kNav,WS_EX_CLIENTEDGE);
        panel=Control(h,kPanel,L"",WS_VSCROLL|WS_CLIPCHILDREN,0,WS_EX_CONTROLPARENT);
        Rebuild(true);return 0;
    case WM_SIZE:Layout();return 0;
    case WM_GETMINMAXINFO:{
        auto* m=(MINMAXINFO*)lp;m->ptMinTrackSize={Scale(520),Scale(400)};return 0;
    }
    case WM_DPICHANGED:{
        RECT* r=(RECT*)lp;SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
        ClearItems();Font();Rebuild(true);return 0;
    }
    case WM_MOUSEWHEEL:return SendMessageW(panel,msg,wp,lp);
    case WM_COMMAND:Command(wp);return 0;
    case kRebuild:
        pending=false;
        for(const auto& item:items) if(item.kind==Kind::Choice && SendMessageW(item.control,CB_GETDROPPEDSTATE,0,0)) { deferred=true;return 0; }
        Rebuild(false);return 0;
    case WM_CLOSE:DestroyWindow(h);return 0;
    case WM_DESTROY:
        root=nav=panel=nullptr;items.clear();sections.clear();model={};pending=building=deferred=false;
        if(font){DeleteObject(font);font=nullptr;}return 0;
    }
    return DefWindowProcW(h,msg,wp,lp);
}
}
void Show(HWND owner,Factory factory,int section) {
    if(root && IsWindow(root)) {
        if(section>=0) { page=section; Rebuild(true); }
        else RequestRebuild();
        ShowWindow(root,SW_RESTORE);SetForegroundWindow(root);return;
    }
    model=std::move(factory); if(section>=0) page=section;
    HINSTANCE inst=GetModuleHandleW(nullptr);
    WNDCLASSW wc{};wc.hInstance=inst;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
    wc.lpszClassName=kPanel;wc.lpfnWndProc=PanelProc;RegisterClassW(&wc);
    wc.lpszClassName=kRoot;wc.lpfnWndProc=RootProc;wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(1));RegisterClassW(&wc);
    HWND h=CreateWindowExW(WS_EX_APPWINDOW|(i18n::Rtl()?WS_EX_LAYOUTRTL:0),kRoot,T(L"BatteryHub Settings"),WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        CW_USEDEFAULT,CW_USEDEFAULT,760,630,owner,nullptr,inst,nullptr);
    if(h){ShowWindow(h,SW_SHOW);SetForegroundWindow(h);}
}
void Refresh(){RequestRebuild();}
bool IsVisiblePage(int section){return root && IsWindowVisible(root) && page==section;}
void RefreshVisible(int section){if(IsVisiblePage(section))RequestRebuild();}
void Close(){if(root)DestroyWindow(root);}
bool PreTranslate(MSG* msg){return root && (msg->hwnd==root || IsChild(root,msg->hwnd)) && IsDialogMessageW(root,msg)!=FALSE;}
}
