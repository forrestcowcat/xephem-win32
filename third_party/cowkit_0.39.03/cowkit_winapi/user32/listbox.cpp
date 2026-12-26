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
#include <climits>
#include <cwctype>

namespace yours {
struct ListState {
    std::vector<std::wstring> items;
    std::vector<BYTE> selected;
    std::vector<LPARAM> data;   // LB_SETITEMDATA; as many as there are items
    DWORD requested{};
    int caret{}, anchor{}, top{}, itemHeight{18}, extent{}, offset{}, wheel{};
    bool ctrl{}, shift{}, layout{};
};

// Visibility of either bar can change the other axis's usable page.
// Start with both hidden and add only requested bars that are needed.
static void layoutList(HWND h,ListState &c) {
    auto w=get(h);
    if (!w || c.layout) return;
    c.layout=true;
    int width=w->area.right-w->area.left, height=w->area.bottom-w->area.top;
    int count=int(c.items.size());
    bool v=false, horiz=false;
    for (int pass=0;pass<2;++pass) {
        v=(c.requested & WS_VSCROLL) && count>std::max(1,(height-(horiz ? barWidth : 0))/c.itemHeight);
        horiz=(c.requested & WS_HSCROLL) && c.extent>std::max(0,width-(v ? barWidth : 0));
    }
    if (v!=bool(w->style&WS_VSCROLL)) ShowScrollBar(h,SB_VERT,v);
    if (horiz!=bool(w->style&WS_HSCROLL)) ShowScrollBar(h,SB_HORZ,horiz);
    c.layout=false;
    if (!get(h)) return;
    auto r=client(h);
    auto set=[&](int axis,int size,int page,int &pos) {
        auto &s=w->bars[axis];
        s.nMin=0;
        s.nMax=std::max(0,size-1);
        s.nPage=UINT(std::clamp(page,1,std::max(1,size)));
        s.nPos=pos=std::clamp(pos,0,scrollLimit(s));
        if (!w->thumbDrag || w->scrollAxis!=axis) s.nTrackPos=pos;
    };
    set(SB_VERT,count,r.bottom/c.itemHeight,c.top);
    set(SB_HORZ,c.extent,r.right,c.offset);
}
static bool exact(const std::wstring &item,const std::wstring &key) {
    return item.size()==key.size() && std::equal(item.begin(),item.end(),key.begin(),
        [](wchar_t x,wchar_t y) { return std::towlower(x)==std::towlower(y); });
}
static int moved(const SCROLLINFO &s, int action) {
    int64_t n = s.nPos, page = std::max(1u,s.nPage);
    switch (action) {
    case SB_TOP: return s.nMin;
    case SB_BOTTOM: return scrollLimit(s);
    case SB_LINEUP: --n; break;
    case SB_LINEDOWN: ++n; break;
    case SB_PAGEUP: n-=page; break;
    case SB_PAGEDOWN: n+=page; break;
    case SB_THUMBPOSITION: case SB_THUMBTRACK: n=s.nTrackPos; break;
    }
    return int(std::clamp<int64_t>(n,s.nMin,scrollLimit(s)));
}
HBRUSH listColours(HWND asks, HWND whom, HDC d, COLORREF &ink) {
    SetTextColor(d,GetSysColor(COLOR_WINDOWTEXT));
    auto brush=HBRUSH(SendMessageW(whom,WM_CTLCOLORLISTBOX,WPARAM(d),LPARAM(asks)));
    ink=SetTextColor(d,0);
    return brush ? brush : GetSysColorBrush(COLOR_WINDOW);
}
LRESULT listProc(HWND h, UINT m, WPARAM a, LPARAM b, Control &control, HDC d) {
    auto w=get(h);
    if (m==WM_NCCREATE) {
        control.list=std::make_shared<ListState>();
        control.list->requested=w->style;
        return TRUE;
    }
    auto &c=*control.list;
    const bool noSel=w->style & LBS_NOSEL;
    int n = int(c.items.size()), i = int(a);
    const bool extended = w->style & LBS_EXTENDEDSEL;
    const bool multi = !noSel && (extended || (w->style & LBS_MULTIPLESEL));
    auto r = client(h);
    int page = std::max(1,r.bottom/c.itemHeight);
    auto update = [&] { layoutList(h,c); redraw(h); };
    auto valid = [&](int k) { return k>=0 && k<n; };
    auto reveal = [&] {
        if (c.caret < c.top) c.top = c.caret;
        if (c.caret >= c.top+page) c.top = c.caret-page+1;
        update();
    };
    auto choose = [&](int k, bool ctrl, bool shift, bool toggle) {
        if (noSel) { c.caret=k; reveal(); return; }
        bool changed = false;
        if (!multi) {
            changed=!c.selected[k];
            c.selected[c.caret]=0;
            c.selected[k]=1;
        } else if (extended && (!ctrl || shift)) {
            int lo=k, hi=k;
            if (shift) { lo=std::min(k,c.anchor); hi=std::max(k,c.anchor); }
            for (int j=0;j<n;++j) {
                bool value = (j>=lo && j<=hi) || (shift && ctrl && c.selected[j]);
                changed |= c.selected[j]!=value;
                c.selected[j]=value;
            }
        } else if (toggle) {
            c.selected[k] ^= 1;
            changed = true;
        }
        if (!shift && (!ctrl || toggle)) c.anchor = k;
        c.caret = k;
        reveal();
        if ((changed || (multi && !toggle)) && (w->style & LBS_NOTIFY)) notify(h,LBN_SELCHANGE);
    };
    if (d) {
        COLORREF ink{};
        auto brush=listColours(h,w->parent,d,ink);
        if (!get(h)) return 0;
        FillRect(d,&r,brush);
        SaveDC(d);
        IntersectClipRect(d,0,0,r.right,r.bottom);
        for (int k=c.top; k<n && k-c.top<=page; ++k) {
            int y = (k-c.top)*c.itemHeight;
            RECT row{0,y,r.right,y+c.itemHeight};
            if (c.selected[k]) fill(d,row,GetSysColor(COLOR_HIGHLIGHT));
            SetTextColor(d,!IsWindowEnabled(h) ? 0x808080 : c.selected[k] ? 0xffffff : ink);
            if (!noSel && GetFocus()==h && k==c.caret) outline(d,row,0x808080);
            row.left = 2-c.offset;
            DrawTextW(d,c.items[k].c_str(),-1,&row,DT_NOPREFIX|DT_SINGLELINE|DT_VCENTER);
        }
        RestoreDC(d,-1);
        if (w->style & WS_BORDER) outline(d,r,0x808080);
        return 0;
    }
    int x=SHORT(LOWORD(b)), y=SHORT(HIWORD(b));
    switch (m) {
    case WM_SETFONT: {
        auto dc=GetDC(h);
        if (dc) {
            if (control.font) SelectObject(dc,control.font);
            TEXTMETRICW metrics{};
            if (GetTextMetricsW(dc,&metrics)) c.itemHeight=std::clamp(metrics.tmHeight,1,32768);
            ReleaseDC(h,dc);
        }
        layoutList(h,c);
        if (b) redraw(h);
        return 0;
    }
    case WM_SIZE: update(); return 0;
    case LB_FINDSTRINGEXACT: {
        if (!b || !n || i < -1 || i>=n) return LB_ERR;
        const std::wstring key{LPCWSTR(b)};
        for (int j=0;j<n;++j) {
            if (++i==n) i=0;
            if (exact(c.items[i],key)) return i;
        }
        return LB_ERR;
    }
    case WM_GETDLGCODE: return DLGC_WANTARROWS;
    case LB_INITSTORAGE:
        if (i<0 || i>INT_MAX-n) return LB_ERR;
        c.items.reserve(n+i);
        c.selected.reserve(n+i);
        return int(std::min<size_t>(INT_MAX,c.items.capacity()));
    case LB_ADDSTRING:
        if (!b || n==INT_MAX) return LB_ERR;
    {
        std::wstring s=LPCWSTR(b);
        int at=n;
        if (w->style & LBS_SORT)
            for (at=0;at<n && lstrcmpiW(c.items[at].c_str(),s.c_str())<=0;) ++at;
        return SendMessageW(h,LB_INSERTSTRING,WPARAM(at),LPARAM(s.c_str()));
    }
    case LB_INSERTSTRING: {
        if (!b || n==INT_MAX || i>n || i<-1) return LB_ERR;
        int at=i<0 ? n : i;
        c.items.emplace(c.items.begin()+at,LPCWSTR(b));
        c.selected.insert(c.selected.begin()+at,BYTE(0));
        c.data.insert(c.data.begin()+at,0);
        if (n && c.caret>=at) ++c.caret;
        update(); return at;
    }
    case LB_DELETESTRING:
        if (!valid(i)) return LB_ERR;
        c.items.erase(c.items.begin()+i);
        c.selected.erase(c.selected.begin()+i);
        c.data.erase(c.data.begin()+i);
        if (c.caret>i || c.caret>=n-1) c.caret=std::max(0,c.caret-1);
        update(); return n-1;
    case LB_GETITEMDATA: return valid(i) ? c.data[i] : LB_ERR;
    case LB_SETITEMDATA:
        if (!valid(i)) return LB_ERR;
        c.data[i]=b;
        return 0;
    case LB_GETCOUNT: return n;
    case LB_GETTEXTLEN: return valid(i) ? int(c.items[i].size()) : LB_ERR;
    case LB_GETTEXT:
        if (!valid(i) || !b) return LB_ERR;
        std::copy_n(c.items[i].c_str(),c.items[i].size()+1,LPWSTR(b));
        return int(c.items[i].size());
    case LB_RESETCONTENT:
        c.items.clear(); c.selected.clear(); c.data.clear();
        c.top=c.caret=c.anchor=c.offset=c.wheel=0;
        update(); return 0;
    case LB_GETSEL: return valid(i) ? c.selected[i] : LB_ERR;
    case LB_GETSELCOUNT:
        return multi ? std::count(c.selected.begin(),c.selected.end(),BYTE(1)) : LB_ERR;
    case LB_GETSELITEMS: {
        if (!multi || i<0 || (i && !b)) return LB_ERR;
        int count=0;
        for (int k=0;k<n && count<i;++k)
            if (c.selected[k]) reinterpret_cast<int *>(b)[count++]=k;
        return count;
    }
    case LB_SETSEL:
        if (!multi) return LB_ERR;
        if (int(b)==-1) std::fill(c.selected.begin(),c.selected.end(),BYTE(a!=0));
        else if (valid(int(b))) c.selected[int(b)]=a!=0;
        else return LB_ERR;
        redraw(h); return 0;
    case LB_SETCURSEL:
        if (noSel || multi || (i!=-1 && !valid(i))) return LB_ERR;
        if (n) c.selected[c.caret]=0;
        if (i<0) { redraw(h); return LB_ERR; }
        c.selected[i]=1;
        c.caret=i; reveal(); return i;
    case LB_GETCURSEL: return !noSel && n && (multi || c.selected[c.caret]) ? c.caret : LB_ERR;
    case LB_SETCARETINDEX:
        if (!multi || !valid(i)) return LB_ERR;
        c.caret=i; reveal(); return 0;
    case LB_GETCARETINDEX: return c.caret;
    case LB_GETTOPINDEX: return c.top;
    case LB_SETTOPINDEX:
        if (i<0 || i>=n) return LB_ERR;
        c.top=i; update(); return 0;
    case LB_GETITEMHEIGHT: return c.itemHeight;
    case LB_GETHORIZONTALEXTENT: return c.extent;
    case LB_SETHORIZONTALEXTENT: c.extent=std::max(0,i); update(); return 0;
    case LB_ITEMFROMPOINT:
        return MAKELPARAM(n ? std::clamp(c.top+y/c.itemHeight,0,n-1) : -1,!inside(r,x,y));
    case WM_KILLFOCUS: c.ctrl=c.shift=false; return 0;
    case WM_KEYUP:
        if (a==VK_SHIFT) c.shift=false;
        if (a==VK_CONTROL) c.ctrl=false;
        return 0;
    }
    if (!IsWindowEnabled(h)) return DefWindowProcW(h,m,a,b);
    if (m==WM_KEYDOWN) {
        if (a==VK_SHIFT) { c.shift=true; return 0; }
        if (a==VK_CONTROL) { c.ctrl=true; return 0; }
        if (a==VK_LEFT || a==VK_RIGHT) {
            SendMessageW(h,WM_HSCROLL,a==VK_LEFT ? SB_LINELEFT : SB_LINERIGHT,0);
            return 0;
        }
        if (!n) return 0;
        int k=c.caret;
        switch (a) {
        case VK_UP: --k; break;
        case VK_DOWN: ++k; break;
        case VK_HOME: k=0; break;
        case VK_END: k=n-1; break;
        case VK_PRIOR: k-=page; break;
        case VK_NEXT: k+=page; break;
        case VK_SPACE: break;
        default: return 0;
        }
        choose(std::clamp(k,0,n-1),c.ctrl,c.shift,a==VK_SPACE);
        return 0;
    }
    if (m==WM_MOUSEWHEEL) {
        c.wheel+=SHORT(HIWORD(a));
        c.top-=3*(c.wheel/120); c.wheel%=120;
        update(); return 0;
    }
    if (m==WM_VSCROLL || m==WM_HSCROLL) {
        bool v=m==WM_VSCROLL;
        auto s=w->bars[v];
        // Only synthetic messages need the 16-bit fallback. Never
        // truncate an active W4a drag to the high word of wParam.
        if ((!w->thumbDrag || w->scrollAxis!=int(v)) &&
            (LOWORD(a)==SB_THUMBTRACK || LOWORD(a)==SB_THUMBPOSITION)) s.nTrackPos=HIWORD(a);
        (v ? c.top : c.offset)=moved(s,LOWORD(a));
        update();
        return 0;
    }
    if ((m==WM_LBUTTONDOWN || m==WM_LBUTTONDBLCLK) && inside(r,x,y)) {
        int k=c.top+y/c.itemHeight;
        if (!valid(k)) return 0;
        SetFocus(h);
        if (!get(h) || k>=int(c.items.size())) return 0;
        if (m==WM_LBUTTONDBLCLK) {
            if (!noSel && (w->style & LBS_NOTIFY)) notify(h,LBN_DBLCLK);
        } else if (n==int(c.items.size())) choose(k,a & MK_CONTROL,a & MK_SHIFT,true);
        return 0;
    }
    return DefWindowProcW(h,m,a,b);
}
} // namespace yours
