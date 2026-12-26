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
#include "controls.h"
#include <cstdlib>
namespace yours {
void bevel(HDC d, RECT r, bool down) {
    const COLORREF light = down ? 0x404040 : 0xffffff;
    const COLORREF dark = down ? 0xffffff : 0x404040;
    fill(d, r, GetSysColor(COLOR_BTNFACE));
    fill(d, {r.left,r.top,r.right,r.top+1}, light);
    fill(d, {r.left,r.top,r.left+1,r.bottom}, light);
    fill(d, {r.left,r.bottom-1,r.right,r.bottom}, dark);
    fill(d, {r.right-1,r.top,r.right,r.bottom}, dark);
}
static std::wstring displayText(const std::wstring &s, bool literal) {
    if (literal) return s;
    std::wstring out;
    for (size_t i=0;i<s.size();++i) {
        if (s[i]==L'&') {
            if (i+1==s.size()) break;
            ++i;
        }
        out+=s[i];
    }
    return out;
}
static int width(HDC d, const std::wstring &s) {
    SIZE sz{};
    return GetTextExtentPoint32W(d,s.c_str(),int(s.size()),&sz) ? sz.cx : 0;
}
static void caption(HDC d, RECT r, std::wstring s, UINT flags, bool multiline, bool dots=false) {
    if (s.empty() || empty(r)) return;
    const int room = r.right-r.left;
    if (dots && width(d,s)>room) {
        size_t lo=0, hi=s.size();
        while (lo<hi) {
            size_t mid=lo+(hi-lo+1)/2;
            if (width(d,s.substr(0,mid)+L"...")<=room) lo=mid;
            else hi=mid-1;
        }
        s.resize(lo);
        s+=L"...";
    }
    if (!multiline) {
        DrawTextW(d,s.c_str(),-1,&r,flags|DT_SINGLELINE|DT_NOPREFIX);
        return;
    }
    TEXTMETRICW tm{};
    if (!GetTextMetricsW(d,&tm)) return;
    const int step=std::max(1,tm.tmHeight);
    std::vector<std::wstring> lines;
    size_t pos=0;
    while (pos<s.size() && lines.size()<=size_t((r.bottom-r.top)/step+1)) {
        auto end=s.find(L'\n',pos);
        if (end==s.npos) end=s.size();
        auto len=end-pos;
        if (len && s[end-1]==L'\r') --len;
        auto part=s.substr(pos,len);
        while (!part.empty() && width(d,part)>room) {
            auto split=part.find_last_of(L' ');
            while (split!=part.npos && split && width(d,part.substr(0,split))>room)
                split=part.find_last_of(L' ',split-1);
            if (!split || split==part.npos) break;
            lines.push_back(part.substr(0,split));
            part.erase(0,split+1);
        }
        lines.push_back(part);
        pos=end+1;
    }
    if (flags & DT_VCENTER)
        r.top+=std::max(0,(r.bottom-r.top-int(lines.size())*step)/2);
    for (const auto &line:lines) {
        if (r.top>=r.bottom) break;
        DrawTextW(d,line.c_str(),-1,&r,(flags & ~DT_VCENTER)|DT_SINGLELINE|DT_NOPREFIX);
        r.top+=step;
    }
}
static void paintBasic(HWND h, Control &c, HDC d) {
    auto w = get(h);
    RECT r = client(h);
    const bool label = c.kind == Kind::Label;
    auto type = w->style & (label ? SS_TYPEMASK : BS_TYPEMASK);
    bool custom = label ? type==SS_OWNERDRAW : type==BS_OWNERDRAW;
    if (custom) {
        UINT state = (c.pressed ? ODS_SELECTED : 0) | (GetFocus()==h ? ODS_FOCUS : 0) |
                     (IsWindowEnabled(h) ? 0 : ODS_DISABLED);
        DRAWITEMSTRUCT item{UINT(label ? ODT_STATIC : ODT_BUTTON),UINT(w->cid),0,ODA_DRAWENTIRE,
                            state,h,d,r,0};
        SendMessageW(w->parent,WM_DRAWITEM,item.CtlID,LPARAM(&item));
        return;
    }
    bool push = !label && (type==BS_PUSHBUTTON || type==BS_DEFPUSHBUTTON);
    auto brush=HBRUSH(SendMessageW(w->parent,push ? WM_CTLCOLORBTN : WM_CTLCOLORSTATIC,WPARAM(d),LPARAM(h)));
    if (!get(h)) return;
    if (!brush) brush=GetSysColorBrush(COLOR_BTNFACE);
    auto title=displayText(w->title,label && (w->style & SS_NOPREFIX));
    if (!label && type==BS_GROUPBOX) {
        TEXTMETRICW tm{};
        if (!title.empty()) GetTextMetricsW(d,&tm);
        int y=std::max(5,tm.tmHeight/2);
        outline(d,{1,y+1,r.right,r.bottom},0xffffff);
        outline(d,{0,y,r.right-1,r.bottom-1},0x808080);
        if (!title.empty()) {
            int span=std::min(r.right-12,width(d,title)+6);
            int left=(w->style & BS_CENTER)==BS_RIGHT ? r.right-8-span : 8;
            RECT text{left,0,left+span,tm.tmHeight};
            FillRect(d,&text,brush);
            caption(d,text,title,DT_CENTER,false);
        }
        return;
    }
    FillRect(d,&r,brush);
    if (label) {
        if (type==SS_ETCHEDHORZ) {
            fill(d,{0,0,r.right,1},0x808080);
            fill(d,{0,1,r.right,2},0xffffff);
            return;
        }
        if (type==SS_ICON) {
            if (c.icon) {
                int w0=32,h0=32;
                const uint32_t *px=nullptr;
                iconPixels(c.icon,w0,h0,px);
                auto all=client(h);
                bool mid=w->style&SS_CENTERIMAGE;
                DrawIconEx(d,mid ? (all.right-w0)/2 : 0,mid ? (all.bottom-h0)/2 : 0,c.icon,0,0,0,nullptr,DI_NORMAL);
            }
            return;
        }
        if (type == SS_BITMAP) {
            BITMAP bm{};
            if (c.bitmap && GetObjectW(c.bitmap,sizeof bm,&bm)) {
                HDC src = CreateCompatibleDC(d);
                auto old = SelectObject(src,c.bitmap);
                if (old) {
                    bool center = w->style & SS_CENTERIMAGE;
                    BitBlt(d,center ? (r.right-bm.bmWidth)/2 : 0,center ? (r.bottom-bm.bmHeight)/2 : 0,
                           bm.bmWidth,bm.bmHeight,src,0,0,SRCCOPY);
                    SelectObject(src,old);
                }
                DeleteDC(src);
            }
            return;
        }
        UINT align = type==SS_CENTER ? DT_CENTER : type==SS_RIGHT ? DT_RIGHT : DT_LEFT;
        bool center = w->style & SS_CENTERIMAGE;
        bool dots = w->style & SS_ENDELLIPSIS;
        caption(d,r,title,align | (center ? DT_VCENTER : 0),!center && !dots,dots);
        return;
    }
    const bool radio = type == BS_RADIOBUTTON || type == BS_AUTORADIOBUTTON;
    const bool box = radio || type == BS_CHECKBOX || type == BS_AUTOCHECKBOX || type == BS_3STATE || type == BS_AUTO3STATE;
    if (box) {
        int y = std::max(0,(r.bottom-13)/2);
        RECT mark{2,y,15,y+13};
        if (radio) {
            auto old = SelectObject(d,GetStockObject(WHITE_BRUSH));
            Ellipse(d,2,y,15,y+13);
            if (c.checked) {
                SelectObject(d,GetStockObject(BLACK_BRUSH));
                Ellipse(d,6,y+4,11,y+9);
            }
            SelectObject(d,old);
        } else {
            fill(d,mark,c.pressed ? 0xc0c0c0 : 0xffffff);
            outline(d,mark,0x404040);
            if (c.grey) fill(d,{5,y+3,12,y+10},0x808080);
            if (c.checked) {
                MoveToEx(d,4,y+6,nullptr);
                LineTo(d,7,y+9);
                LineTo(d,13,y+3);
            }
        }
        r.left += 18;
    } else {
        if (type == BS_DEFPUSHBUTTON) {
            outline(d,r,0);
            r = {1,1,r.right-1,r.bottom-1};
        }
        bevel(d,r,c.pressed);
    }
    if (GetFocus()==h) {
        RECT focus{r.left+3,3,r.right-3,r.bottom-3};
        DrawFocusRect(d,&focus);
    }
    if (c.pressed && !box) { r.left += 2; r.top += 2; }
    UINT align = w->style & BS_CENTER;
    UINT flags = align==BS_LEFT ? DT_LEFT : align==BS_RIGHT ? DT_RIGHT :
                 align==BS_CENTER || !box ? DT_CENTER : DT_LEFT;
    caption(d,r,title,DT_VCENTER | flags,w->style & BS_MULTILINE);
}
static void click(HWND h, Control &c) {
    auto w = get(h);
    if (!w || w->dying || !IsWindowEnabled(h)) return;
    const UINT type = w->style & BS_TYPEMASK;
    if (type == BS_AUTOCHECKBOX) c.checked = !c.checked;
    if (type == BS_AUTO3STATE) {
        bool grey = c.checked;
        c.checked = !c.checked && !c.grey;
        c.grey = grey;
    }
    if (type == BS_AUTORADIOBUTTON) {
        c.checked = true;
        if (auto p = get(w->parent)) {
            // Children are stored front-to-back, newest first.
            bool inGroup = false;
            std::vector<HWND> group;
            for (auto it=p->children.begin(); it!=p->children.end(); ++it) {
                auto peer = get(*it);
                if (!peer) continue;
                if (peer->style & WS_GROUP) {
                    if (inGroup) break;
                    group.clear();
                }
                if (*it == h) inGroup = true;
                else if (peer->control && peer->control->kind == Kind::Button &&
                         (peer->style & BS_TYPEMASK) == BS_AUTORADIOBUTTON)
                    group.push_back(*it);
            }
            for (auto k:group) SendMessageW(k,BM_SETCHECK,0,0);
        }
    }
    redraw(h);
    notify(h,BN_CLICKED);
}
static LRESULT basic(HWND h, UINT m, WPARAM a, LPARAM b, Control &c, HDC d) {
    if (m == WM_LBUTTONDBLCLK && c.kind == Kind::Button) m = WM_LBUTTONDOWN;
    if (d) { paintBasic(h,c,d); return 0; }
    auto w=get(h);
    auto type=w->style & BS_TYPEMASK;
    if (c.kind == Kind::Label) {
        if (m==WM_GETDLGCODE) return DLGC_STATIC;
        if ((w->style & SS_NOTIFY) && IsWindowEnabled(h) &&
            (m==WM_LBUTTONDOWN || m==WM_LBUTTONDBLCLK)) {
            notify(h,m==WM_LBUTTONDOWN ? STN_CLICKED : STN_DBLCLK);
            return 0;
        }
        if (m==STM_GETICON || (m==STM_GETIMAGE && a==IMAGE_ICON)) return LRESULT(c.icon);
        if (m==STM_SETICON || (m==STM_SETIMAGE && a==IMAGE_ICON)) {
            auto old=c.icon;
            c.icon=HICON(m==STM_SETICON ? a : WPARAM(b));
            if (c.icon && !(w->style&SS_CENTERIMAGE)) { // as large as its picture (some resource compilers give an ICON no size)
                int w0=32,h0=32;
                const uint32_t *px;
                iconPixels(c.icon,w0,h0,px);
                SetWindowPos(h,nullptr,0,0,w0,h0,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
                if (!get(h)) return LRESULT(old);
            }
            redraw(h);
            return LRESULT(old);
        }
        if (m == STM_GETIMAGE && a == IMAGE_BITMAP) return LRESULT(c.bitmap);
        if (m == STM_SETIMAGE && a == IMAGE_BITMAP) {
            auto old = c.bitmap;
            c.bitmap = HBITMAP(b);
            BITMAP bm{};
            if (c.bitmap && !(w->style & SS_CENTERIMAGE) && GetObjectW(c.bitmap, sizeof bm, &bm)) {
                SetWindowPos(h, nullptr, 0, 0, bm.bmWidth, bm.bmHeight, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
                if (!get(h))
                    return LRESULT(old);
            }
            redraw(h);
            return LRESULT(old);
        }
        return DefWindowProcW(h,m,a,b);
    }
    if (type==BS_GROUPBOX && m!=WM_GETDLGCODE) return DefWindowProcW(h,m,a,b);
    switch (m) {
    case WM_GETDLGCODE:
        if (type==BS_GROUPBOX) return DLGC_STATIC;
        if (type==BS_AUTORADIOBUTTON || type==BS_RADIOBUTTON) return DLGC_BUTTON | DLGC_RADIOBUTTON;
        if (type==BS_DEFPUSHBUTTON) return DLGC_BUTTON | DLGC_DEFPUSHBUTTON;
        return type==BS_PUSHBUTTON ? DLGC_BUTTON | DLGC_UNDEFPUSHBUTTON : DLGC_BUTTON;
    case BM_GETSTATE: return (c.grey ? BST_INDETERMINATE : c.checked) | (c.pressed ? BST_PUSHED : 0) | (GetFocus()==h ? BST_FOCUS : 0);
    case BM_SETSTATE: c.pressed = a != 0; redraw(h); return 0;
    case BM_GETCHECK: return c.grey ? BST_INDETERMINATE : c.checked;
    case BM_SETSTYLE:
        w->style=(w->style&~DWORD(0xffff))|LOWORD(a);
        if (b) redraw(h);
        return 0;
    case BM_SETCHECK:
        if (type==BS_CHECKBOX || type==BS_AUTOCHECKBOX || type==BS_RADIOBUTTON || type==BS_AUTORADIOBUTTON) c.checked = a != 0;
        if (type==BS_3STATE || type==BS_AUTO3STATE) { c.checked = a==BST_CHECKED; c.grey = a==BST_INDETERMINATE; }
        redraw(h);
        return 0;
    case BM_CLICK:
        if (IsWindowEnabled(h) && !c.armed) {
            SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,0);
            if (get(h)) SendMessageW(h,WM_LBUTTONUP,0,0);
        }
        return 0;
    case WM_LBUTTONDOWN:
        if (IsWindowEnabled(h)) {
            SetFocus(h);
            if (!get(h) || !IsWindowEnabled(h)) return 0;
            SetCapture(h);
            if (GetCapture()==h) c.armed = c.pressed = true;
            redraw(h);
            if (type==BS_OWNERDRAW) UpdateWindow(h);
        }
        return 0;
    case WM_MOUSEMOVE:
        if (c.armed) {
            c.pressed = inside(client(h),SHORT(LOWORD(b)),SHORT(HIWORD(b)));
            redraw(h);
        }
        return 0;
    case WM_LBUTTONUP:
        if (c.armed && GetCapture()==h) {
            bool fire = inside(client(h),SHORT(LOWORD(b)),SHORT(HIWORD(b)));
            c.armed = c.pressed = false;
            ReleaseCapture();
            redraw(h);
            if (type==BS_OWNERDRAW) UpdateWindow(h);
            if (fire) click(h,c);
        }
        return 0;
    case WM_KEYDOWN:
        if (a == VK_SPACE && IsWindowEnabled(h)) c.space = c.pressed = true;
        redraw(h);
        return 0;
    case WM_KEYUP:
        if (a == VK_SPACE && c.space) {
            c.space = c.pressed = false;
            click(h,c);
        }
        return 0;
    case WM_CAPTURECHANGED: case WM_CANCELMODE: case WM_KILLFOCUS:
        c.space = c.armed = c.pressed = false;
        if (GetCapture()==h) ReleaseCapture();
        redraw(h);
        return 0;
    }
    return DefWindowProcW(h,m,a,b);
}
// Each kind's own: messages when d is null, the painting else
template<Kind K>
static LRESULT serve(HWND h, UINT m, WPARAM a, LPARAM b, Control &c, HDC d) {
    if constexpr (K==Kind::List) return listProc(h,m,a,b,c,d);
    else if constexpr (K==Kind::Edit) return editProc(h,m,a,b,c,d);
    else if constexpr (K==Kind::Combo) return comboProc(h,m,a,b,c,d);
    else if constexpr (K==Kind::Table) return tableProc(h,m,a,b,c,d);
    else if constexpr (K==Kind::Header) return headerProc(h,m,a,b,c,d);
    else if constexpr (K==Kind::Tip) return tipProc(h,m,a,b,c,d);
    else if constexpr (K==Kind::Meter) return meterProc(h,m,a,b,c,d);
    else if constexpr (K==Kind::Slide) return slideProc(h,m,a,b,c,d);
    else if constexpr (K==Kind::Tree) return treeProc(h,m,a,b,c,d);
    else if constexpr (K==Kind::Status) return footProc(h,m,a,b,c,d);
    else if constexpr (K==Kind::Bar) return barProc(h,m,a,b,c,d);
    else if constexpr (K==Kind::Popup) {
        if (d && c.draw) c.draw(h,d);
        return d ? 0 : DefWindowProcW(h,m,a,b);
    } else return basic(h,m,a,b,c,d);
}
template<Kind K>
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM a, LPARAM b) {
    auto w = get(h);
    if (!w) return 0;
    if (m == WM_NCCREATE) {
        w->control = std::make_shared<Control>();
        w->control->kind = K;
        if constexpr (K!=Kind::Button && K!=Kind::Label && K!=Kind::Bar && K!=Kind::Popup) return serve<K>(h,m,a,b,*w->control,nullptr);
        return TRUE;
    }
    auto &c = *w->control;
    if (m == WM_GETFONT && K != Kind::Header) return LRESULT(c.font);
    if (m == WM_SETFONT) {
        c.font = HFONT(a);
        if constexpr (K!=Kind::Button && K!=Kind::Label && K!=Kind::Bar && K!=Kind::Popup) return serve<K>(h,m,a,b,c,nullptr);
        if (b) redraw(h);
        return 0;
    }
    if (m == WM_ENABLE || m == WM_SETFOCUS || m == WM_KILLFOCUS) redraw(h);
    if (m == WM_ERASEBKGND) return TRUE;
    PAINTSTRUCT ps{};
    HDC d = nullptr;
    if (m == WM_PAINT) {
        d = BeginPaint(h,&ps);
        if (!d) return 0;
        if (c.font) SelectObject(d,c.font);
        SetBkMode(d,TRANSPARENT);
        SetTextColor(d,IsWindowEnabled(h) ? 0 : 0x808080);
    }
    auto result = serve<K>(h,m,a,b,c,d);
    if (d) EndPaint(h,&ps);
    return result;
}
void registerControls() {
    static bool done = false;
    if (done) return;
    done = true;
    // Windows' own: a cursor of their own, or an EDIT's would stay over the button beside it
    auto add = [](LPCWSTR name, WNDPROC fn, LPCWSTR cursor) {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof wc;
        wc.lpszClassName = name;
        wc.lpfnWndProc = fn;
        wc.hCursor = LoadCursorW(nullptr,cursor);
        RegisterClassExW(&wc);
    };
    add(L"Button",proc<Kind::Button>,IDC_ARROW);
    add(L"ComboBox",proc<Kind::Combo>,IDC_ARROW);
    add(L"Edit",proc<Kind::Edit>,IDC_IBEAM);
    add(L"ListBox",proc<Kind::List>,IDC_ARROW);
    add(L"ScrollBar",proc<Kind::Bar>,IDC_ARROW);
    add(L"Static",proc<Kind::Label>,IDC_ARROW);
    add(L"YOURS.Popup",proc<Kind::Popup>,IDC_ARROW);
    add(L"SysListView32",proc<Kind::Table>,IDC_ARROW);
    add(L"SysHeader32",proc<Kind::Header>,IDC_ARROW);
    add(L"tooltips_class32",proc<Kind::Tip>,IDC_ARROW);
    add(L"msctls_trackbar32",proc<Kind::Slide>,IDC_ARROW);
    add(L"SysTreeView32",proc<Kind::Tree>,IDC_ARROW);
    add(L"msctls_statusbar32",proc<Kind::Status>,IDC_ARROW);
    add(L"msctls_progress32",proc<Kind::Meter>,IDC_ARROW);
}
HWND openPopup(HWND owner, RECT r, std::function<void(HWND, HDC)> draw) {
    auto h=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"YOURS.Popup",L"",WS_POPUP,
                           r.left,r.top,r.right-r.left,r.bottom-r.top,GetAncestor(owner,GA_ROOT),nullptr,nullptr,nullptr);
    if (auto w=get(h)) {
        w->tip=true; // the keyboard and the mouse stay with the owner, which has the capture
        w->control->draw=std::move(draw);
        ShowWindow(h,SW_SHOWNOACTIVATE);
    }
    return h;
}
// Lists and notifying labels share double-click recognition on both hosts.
UINT pointerMessage(HWND h, UINT message, POINT p) {
    static HWND previous{};
    static DWORD time{};
    static POINT location{};
    if (message!=WM_LBUTTONDOWN && message!=WM_RBUTTONDOWN && message!=WM_MBUTTONDOWN) return message;
    static UINT button{};
    if (button!=message) { previous=nullptr; button=message; }
    auto w=get(h);
    const bool asks=w && !w->control && (w->classStyle&CS_DBLCLKS); // the program's own classes, any button
    const DWORD now=GetTickCount();
    const bool repeated=previous==h && now-time<=500 && std::abs(p.x-location.x)<=4 &&
                        std::abs(p.y-location.y)<=4;
    previous=nullptr;
    if (asks || (w && message==WM_LBUTTONDOWN && w->control && ((w->control->kind==Kind::Label && (w->style & SS_NOTIFY)) ||
        ((w->control->kind==Kind::List || w->control->kind==Kind::Edit || w->control->kind==Kind::Table || w->control->kind==Kind::Tree) && inside(client(h),p.x,p.y))))) {
        if (repeated) return message+2;
        previous=h;
        time=now;
        location=p;
    }
    return message;
}
// Keep hit testing and focus policy identical for both hosts.
bool acceptsPointerFocus(HWND h) {
    auto w=get(h);
    return w && (!w->control || w->control->kind==Kind::List || w->control->kind==Kind::Bar ||
        w->control->kind==Kind::Edit || w->control->kind==Kind::Combo ||
        w->control->kind==Kind::Slide || w->control->kind==Kind::Tree ||
        w->control->kind==Kind::Table || (w->control->kind==Kind::Button && (w->style & BS_TYPEMASK)!=BS_GROUPBOX));
}
HWND hitChild(HWND h, POINT p) {
    auto w=get(h);
    if (!w) return nullptr;
    if (!inside(client(h),p.x,p.y)) return h;
    for (auto k:w->children) {
        auto c=get(k);
        if (!c || !(c->style & WS_VISIBLE) || (c->style & WS_DISABLED) || !inside(c->area,p.x,p.y)) continue;
        HWND target=hitChild(k,{p.x-c->area.left,p.y-c->area.top});
        if (target!=k || acceptsPointerFocus(k) || c->control->kind==Kind::Header || c->control->kind==Kind::Meter || c->control->kind==Kind::Status ||
            (c->control->kind==Kind::Label && (c->style & SS_NOTIFY))) return target;
    }
    return h;
}
}
int GetDlgCtrlID(HWND h) { return int(GetWindowLongPtrW(h,GWLP_ID)); }
BOOL MoveWindow(HWND h,int x,int y,int width,int height,BOOL paint) {
    if (!SetWindowPos(h,nullptr,x,y,width,height,SWP_NOZORDER|SWP_NOACTIVATE|(paint ? 0 : SWP_NOREDRAW))) return FALSE;
    return !paint || UpdateWindow(h);
}
BOOL DrawFocusRect(HDC d,LPCRECT r) {
    if (!d || !r || yours::empty(*r)) return FALSE;
    auto invert=[&](int x,int y) {
        if ((x^y)&1) return;
        auto color=GetPixel(d,x,y);
        if (color!=CLR_INVALID) SetPixelV(d,x,y,color^0xffffff);
    };
    for (int x=r->left;x<r->right;++x) {
        invert(x,r->top);
        if (r->bottom-1!=r->top) invert(x,r->bottom-1);
    }
    for (int y=r->top+1;y<r->bottom-1;++y) {
        invert(r->left,y);
        if (r->right-1!=r->left) invert(r->right-1,y);
    }
    return TRUE;
}
