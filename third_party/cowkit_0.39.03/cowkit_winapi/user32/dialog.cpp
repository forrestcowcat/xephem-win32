/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * YOURS (cowkit_winapi), requested by Forrest Cowcat. Source-level Win32 subset.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
#include "../kernel32/resources.h"
#include "controls.h"
#include <cwctype>
namespace {
using namespace yours;
std::map<HACCEL,std::vector<ACCEL>> tables;
bool keys[256]{};
HCURSOR current=HCURSOR(32512);
std::vector<HWND> children(HWND h) {
    auto w=get(h);
    if (!w) return {};
    return w->children;
}
bool available(HWND h) { return IsWindowVisible(h) && IsWindowEnabled(h); }
void collect(HWND h,std::vector<HWND> &tabs) {
    for (auto k:children(h)) {
        auto w=get(k);
        if (!w || !(w->style&WS_VISIBLE) || !IsWindowEnabled(k)) continue; // the dialog itself may be hidden yet
        if (w->ex&WS_EX_CONTROLPARENT) collect(k,tabs);
        else if (w->style&WS_TABSTOP) tabs.push_back(k);
    }
}
}
HWND yours::nextTab(HWND h,HWND from,bool reverse) {
    std::vector<HWND> tabs;
    collect(h,tabs);
    int n=int(tabs.size());
    if (!n) return nullptr;
    int at=int(std::find(tabs.begin(),tabs.end(),from)-tabs.begin());
    if (at==n) at=reverse ? 0 : -1;
    return tabs[(at+n+(reverse ? -1 : 1))%n];
}
namespace {
void moveTab(HWND h,HWND from,bool reverse) {
    auto to=nextTab(h,from,reverse);
    if (!to) return;
    SetFocus(to);
    if (GetFocus()==to && (SendMessageW(to,WM_GETDLGCODE,0,0)&DLGC_HASSETSEL)) SendMessageW(to,EM_SETSEL,0,-1);
}
bool groupArrow(HWND from,bool reverse) {
    auto group=children(GetParent(from));
    int at=int(std::find(group.begin(),group.end(),from)-group.begin());
    if (at==int(group.size())) return false;
    int lo=at,hi=at+1;
    while (lo && !(get(group[lo])->style&WS_GROUP)) --lo;
    while (hi<int(group.size()) && !(get(group[hi])->style&WS_GROUP)) ++hi;
    for (int i=1;i<hi-lo;++i) {
        auto k=group[lo+(at-lo+(reverse ? -i : i)+hi-lo)%(hi-lo)];
        if (!available(k)) continue;
        auto code=SendMessageW(k,WM_GETDLGCODE,0,0);
        if (code&DLGC_STATIC) continue;
        SetFocus(k);
        if (code&DLGC_RADIOBUTTON) SendMessageW(k,BM_CLICK,0,0);
        return true;
    }
    return false;
}
struct Box { int result{}; bool yesNo{}; HICON icon{}; };
LRESULT CALLBACK boxProc(HWND h,UINT m,WPARAM a,LPARAM b) {
    if (m==WM_NCCREATE) {
        auto cs=reinterpret_cast<CREATESTRUCTW *>(b);
        SetWindowLongPtrW(h,GWLP_USERDATA,LONG_PTR(cs->lpCreateParams));
        return TRUE;
    }
    auto box=reinterpret_cast<Box *>(GetWindowLongPtrW(h,GWLP_USERDATA));
    if (box && (m==WM_COMMAND || m==WM_CLOSE)) {
        int id=m==WM_CLOSE ? IDCANCEL : LOWORD(a);
        if (id==IDCANCEL && box->yesNo) return 0;
        if (id==IDCANCEL && !GetDlgItem(h,IDCANCEL)) id=IDOK;
        box->result=id;
        return 0;
    }
    if (box && m==WM_PAINT && box->icon) {
        PAINTSTRUCT ps;
        DrawIconEx(BeginPaint(h,&ps),14,16,box->icon,32,32,0,nullptr,DI_NORMAL);
        EndPaint(h,&ps);
        return 0;
    }
    return DefWindowProcW(h,m,a,b);
}
}
void yours::keyState(UINT msg,WPARAM key) {
    if (key>=256) return;
    if (msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN) keys[key]=true;
    if (msg==WM_KEYUP || msg==WM_SYSKEYUP) keys[key]=false;
}
void yours::releaseKeys() { physicalNone(); std::fill(std::begin(keys),std::end(keys),false); }
SHORT GetKeyState(int code) { return code>=0 && code<256 && keys[code] ? SHORT(-32768) : 0; }
HCURSOR SetCursor(HCURSOR cursor) {
    auto old=current;
    if (cursor!=old) {
        current=cursor;
        for (auto h:roots) platform::cursor(h,int(uintptr_t(cursor)));
    }
    return old;
}
HCURSOR GetCursor() { return current; }
int CopyAcceleratorTableW(HACCEL token,LPACCEL out,int room) {
    auto it=tables.find(token);
    if (it==tables.end()) return 0;
    if (!out) return int(it->second.size());
    int n=std::min(room,int(it->second.size()));
    std::copy_n(it->second.begin(),std::max(0,n),out);
    return n;
}
HACCEL CreateAcceleratorTableW(LPACCEL entries,int count) {
    if (!entries || count<=0 || count>32767) return nullptr;
    static uintptr_t serial=0x800000;
    auto token=HACCEL(++serial);
    tables[token].assign(entries,entries+count);
    return token;
}
HACCEL LoadAcceleratorsW(HINSTANCE from,LPCWSTR name) {
    auto x=resource(from,name,RT_ACCELERATOR);
    if (!x) return nullptr;
    std::vector<ACCEL> all;
    for (Reader r(*x);!r.done();) {
        const auto f=r.word(),key=r.word(),cmd=r.word();
        r.word();
        ACCEL a{};
        a.fVirt=BYTE(f&0x7f);
        a.key=WORD(key);
        a.cmd=WORD(cmd);
        all.push_back(a);
        if (f&0x80) break;
    }
    return all.empty() ? nullptr : CreateAcceleratorTableW(all.data(),int(all.size()));
}
BOOL DestroyAcceleratorTable(HACCEL token) { return tables.erase(token)!=0; }
int TranslateAcceleratorW(HWND h,HACCEL token,LPMSG msg) {
    auto it=tables.find(token);
    if (!msg || it==tables.end() || !IsWindowEnabled(h)) return 0;
    bool vk=msg->message==WM_KEYDOWN || msg->message==WM_SYSKEYDOWN;
    if (!vk && msg->message!=WM_CHAR && msg->message!=WM_SYSCHAR) return 0;
    int mod=(keys[VK_CONTROL] ? FCONTROL : 0)|(keys[VK_SHIFT] ? FSHIFT : 0)|
            ((keys[VK_MENU] || (msg->lParam&(1L<<29))) ? FALT : 0);
    for (auto e:it->second) {
        if (bool(e.fVirt&FVIRTKEY)!=vk || e.key!=msg->wParam) continue;
        int mask=vk ? FSHIFT|FCONTROL|FALT : FALT;
        if ((e.fVirt&mask)!=(mod&mask)) continue;
        auto state=GetMenuState(GetMenu(h),e.cmd,MF_BYCOMMAND);
        if (state==UINT(-1) || !(state&(MF_DISABLED|MF_GRAYED)))
            SendMessageW(h,WM_COMMAND,MAKEWPARAM(e.cmd,1),0);
        return 1;
    }
    return 0;
}
BOOL IsDialogMessageW(HWND h,LPMSG msg) {
    if (!msg || !get(h) || (msg->hwnd!=h && !IsChild(h,msg->hwnd))) return FALSE;
    auto k=msg->hwnd;
    auto key=msg->wParam;
    if (msg->message!=WM_KEYDOWN && msg->message!=WM_SYSCHAR) return FALSE;
    auto code=SendMessageW(k,WM_GETDLGCODE,key,LPARAM(msg));
    if (code&DLGC_WANTALLKEYS) return FALSE;
    if (msg->message==WM_SYSCHAR) {
        for (auto child:children(h)) {
            auto w=get(child);
            if (!w || !available(child)) continue;
            auto i=w->title.find(L'&');
            if (i==std::wstring::npos || i+1>=w->title.size() ||
                std::towupper(w->title[i+1])!=std::towupper(wint_t(key))) continue;
            if (SendMessageW(child,WM_GETDLGCODE,0,0)&DLGC_BUTTON) SendMessageW(child,BM_CLICK,0,0);
            else SetFocus(child);
            return TRUE;
        }
        return FALSE;
    }
    if (key==VK_TAB && !(code&DLGC_WANTTAB)) { moveTab(h,k,keys[VK_SHIFT]); return TRUE; }
    if (key>=VK_LEFT && key<=VK_DOWN && !(code&DLGC_WANTARROWS))
        return groupArrow(k,key==VK_LEFT || key==VK_UP);
    if (key!=VK_RETURN && key!=VK_ESCAPE) return FALSE;
    auto button=GetDlgItem(h,key==VK_ESCAPE ? IDCANCEL : IDOK);
    if (key==VK_RETURN) {
        const auto wish=SendMessageW(h,DM_GETDEFID,0,0);
        if (code&(DLGC_DEFPUSHBUTTON|DLGC_UNDEFPUSHBUTTON)) button=k;
        else if (HIWORD(wish)==DC_HASDEFID) {
            button=GetDlgItem(h,LOWORD(wish));
            if (!button) { SendMessageW(h,WM_COMMAND,LOWORD(wish),0); return TRUE; }
        }
        else for (auto child:children(h))
            if (SendMessageW(child,WM_GETDLGCODE,0,0)&DLGC_DEFPUSHBUTTON) { button=child; break; }
    }
    if (!button) SendMessageW(h,WM_COMMAND,key==VK_ESCAPE ? IDCANCEL : IDOK,0);
    else if (available(button)) SendMessageW(button,BM_CLICK,0,0);
    return TRUE;
}
int MessageBoxW(HWND owner,LPCWSTR text,LPCWSTR title,UINT flags) {
    static ATOM atom{};
    if (!atom) {
        WNDCLASSEXW wc{};
        wc.cbSize=sizeof wc;
        wc.lpszClassName=L"YOURS.MessageBox";
        wc.lpfnWndProc=boxProc;
        wc.hbrBackground=GetSysColorBrush(COLOR_BTNFACE);
        atom=RegisterClassExW(&wc);
    }
    struct Kind { int ids[3]; };
    static const Kind kinds[]{{{IDOK}},{{IDOK,IDCANCEL}},{{IDABORT,IDRETRY,IDIGNORE}},{{IDYES,IDNO,IDCANCEL}},{{IDYES,IDNO}},{{IDRETRY,IDCANCEL}}};
    static const wchar_t *const names[]{L"",L"OK",L"Cancel",L"&Abort",L"&Retry",L"&Ignore",L"&Yes",L"&No"};
    const UINT type=flags&15;
    if (!atom || type>=std::size(kinds)) return 0;
    const auto &ids=kinds[type].ids;
    const int count=ids[1] ? ids[2] ? 3 : 2 : 1;
    Box box{0,type==MB_YESNO || type==MB_ABORTRETRYIGNORE,LoadIconW(nullptr,(flags&0xf0)==MB_ICONERROR ? IDI_ERROR : (flags&0xf0)==MB_ICONQUESTION ? IDI_QUESTION :
        (flags&0xf0)==MB_ICONWARNING ? IDI_WARNING : (flags&0xf0)==MB_ICONINFORMATION ? IDI_INFORMATION : IDI_APPLICATION)};
    if (!(flags&0xf0)) box.icon=nullptr;
    auto prev=GetFocus();
    auto root=owner ? GetAncestor(owner,GA_ROOT) : nullptr;
    bool disable=root && IsWindowEnabled(root);
    // as large as its text, in the middle of the screen, as Windows'
    const auto screen=platform::workArea(root);
    const int left=box.icon ? 60 : 16;
    RECT t{0,0,std::min<LONG>(560,std::max<LONG>(200,(screen.right-screen.left)*5/8)),0};
    if (auto d=GetDC(nullptr)) {
        auto font=SelectObject(d,GetStockObject(DEFAULT_GUI_FONT));
        DrawTextW(d,text ? text : L"",-1,&t,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX|DT_EXPANDTABS);
        SelectObject(d,font);
        ReleaseDC(nullptr,d);
    }
    t.right+=4;
    const int wide=std::max({int(t.right)+left+16,count*94+24,160}),body=std::max(int(t.bottom),box.icon ? 32 : 16),tall=body+78;
    auto h=CreateWindowExW(WS_EX_DLGMODALFRAME,L"YOURS.MessageBox",title ? title : L"Error",WS_POPUP|WS_CAPTION|WS_SYSMENU,
        screen.left+std::max(0,int(screen.right-screen.left)-wide)/2,screen.top+std::max(0,int(screen.bottom-screen.top)-tall)/2,
        wide,tall,root,nullptr,nullptr,&box);
    if (!h) return 0;
    CreateWindowExW(0,L"STATIC",text,WS_CHILD|WS_VISIBLE|SS_NOPREFIX,left,16+(body-int(t.bottom))/2,t.right,t.bottom,h,HMENU(10),nullptr,nullptr);
    HWND first{};
    const int chosen=std::min(count-1,int((flags>>8)&3));
    for (int k=0;k<count;++k) {
        auto button=CreateWindowExW(0,L"BUTTON",names[ids[k]],WS_CHILD|WS_VISIBLE|WS_TABSTOP|(k==chosen ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON),
            (wide-count*94+8)/2+k*94,body+34,86,30,h,HMENU(intptr_t(ids[k])),nullptr,nullptr);
        if (k==chosen) first=button;
    }
    if (disable) EnableWindow(root,FALSE);
    ShowWindow(h,SW_SHOW);
    SetFocus(first);
    while (!box.result && IsWindow(h)) {
        MSG msg{};
        int rc=GetMessageW(&msg,nullptr,0,0);
        if (!rc) PostQuitMessage(int(msg.wParam));
        if (rc<=0) break;
        if (!IsDialogMessageW(h,&msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
    if (disable) EnableWindow(root,TRUE);
    DestroyWindow(h);
    if (available(prev)) SetFocus(prev);
    return box.result;
}
