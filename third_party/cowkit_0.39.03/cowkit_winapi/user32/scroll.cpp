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
namespace yours {
int scrollLimit(const SCROLLINFO &s) {
    return int(std::max<int64_t>(s.nMin,int64_t(s.nMax)-(s.nPage ? s.nPage-1 : 0)));
}
static SCROLLINFO *bar(HWND h, int which) {
    auto w = get(h);
    if (!w) return nullptr;
    if (which == SB_CTL) {
        if (!w->control || w->control->kind != Kind::Bar) return nullptr;
        which = !!(w->style & SBS_VERT);
    }
    return which == SB_VERT || which == SB_HORZ ? &w->bars[which] : nullptr;
}
struct Geometry {
    int length, arrow, thumb, travel, start;
    int64_t range;
    Geometry(RECT r, bool vert, const SCROLLINFO &s, bool tracking) {
        length = std::max(0,vert ? r.bottom-r.top : r.right-r.left);
        arrow = std::min(16,length/2);
        int track = length-2*arrow;
        range = int64_t(scrollLimit(s))-s.nMin;
        auto total = std::max<int64_t>(1,int64_t(s.nMax)-s.nMin+1);
        thumb = std::min(track,std::max(8,s.nPage ? int(track*int64_t(s.nPage)/total) : 16));
        if (!range) thumb = track;
        travel = track-thumb;
        int pos = tracking ? s.nTrackPos : s.nPos;
        start = arrow + (range ? int((int64_t(pos)-s.nMin)*travel/range) : 0);
    }
};
void paintBar(HDC d, RECT r, bool v, const SCROLLINFO &s, bool tracking) {
    if (empty(r)) return;
    Geometry g(r,v,s,tracking);
    auto section = [&](int a,int b) {
        return v ? RECT{r.left,r.top+a,r.right,r.top+b} : RECT{r.left+a,r.top,r.left+b,r.bottom};
    };
    fill(d,r,0xe5e5e5);
    if (g.arrow < 4) return;
    for (int side : {0,1}) {
        int a = side ? g.length-g.arrow : 0;
        auto button = section(a,a+g.arrow);
        bevel(d,button,false);
        int x = (button.left+button.right)/2, y = (button.top+button.bottom)/2;
        for (int k=0;k<4;++k) {
            int z = (side ? 1 : -1)*(2-k);
            fill(d,v ? RECT{x-k,y+z,x+k+1,y+z+1} : RECT{x+z,y-k,x+z+1,y+k+1},g.range ? 0 : 0x808080);
        }
    }
    if (g.range && g.thumb) bevel(d,section(g.start,g.start+g.thumb),false);
}
static RECT strip(HWND h,int axis) {
    auto r=client(h);
    if (axis==SB_VERT) return {r.right,0,r.right+barWidth,r.bottom};
    return {0,r.bottom,r.right,r.bottom+barWidth};
}
static DWORD flag(int axis) { return axis==SB_VERT ? WS_VSCROLL : WS_HSCROLL; }
static bool standalone(const Ref &w) { return w->control && w->control->kind==Kind::Bar; }
int barUnder(HWND h,POINT p) {
    auto w=get(h);
    if (w && !standalone(w))
        for (int i : {SB_HORZ,SB_VERT})
            if ((w->style&flag(i)) && inside(strip(h,i),p.x,p.y)) return i;
    return -1;
}
bool frameInput(HWND h,UINT m,LPARAM b) {
    if (m!=WM_MOUSEMOVE && m!=WM_LBUTTONDOWN && m!=WM_LBUTTONUP && m!=WM_LBUTTONDBLCLK) return false;
    POINT p{SHORT(LOWORD(b)),SHORT(HIWORD(b))};
    if (barUnder(h,p)<0) return false;
    ClientToScreen(h,&p);
    const LPARAM at=MAKELPARAM(p.x,p.y);
    const auto hit=SendMessageW(h,WM_NCHITTEST,0,at);
    if (!get(h)) return true;
    if (hit!=HTVSCROLL && hit!=HTHSCROLL) return false; // the program wants it for itself
    if (m==WM_MOUSEMOVE) {
        leaveTracked(h,true);
        SendMessageW(h,WM_SETCURSOR,WPARAM(h),MAKELPARAM(hit,m));
        if (!get(h)) return true;
    }
    SendMessageW(h,m==WM_MOUSEMOVE ? WM_NCMOUSEMOVE : m==WM_LBUTTONDOWN ? WM_NCLBUTTONDOWN :
                   m==WM_LBUTTONUP ? WM_NCLBUTTONUP : WM_NCLBUTTONDBLCLK,WPARAM(hit),at);
    return true;
}
void paintScroll(HWND h) {
    auto w=get(h);
    if (!w || w->dying || !IsWindowVisible(h) || !redrawable(h)) return;
    auto d=frameDC(h);
    if (!d) return;
    for (int i : {SB_HORZ,SB_VERT})
        if (w->style & flag(i))
            paintBar(d,strip(h,i),i,w->bars[i],w->scrollAxis==i && w->thumbDrag);
    if ((w->style & WS_HSCROLL) && (w->style & WS_VSCROLL)) {
        auto r=client(h);
        fill(d,{r.right,r.bottom,r.right+barWidth,r.bottom+barWidth},0xc0c0c0);
    }
    ReleaseDC(h,d);
}
static void refresh(HWND h,bool ctl) {
    if (ctl) redraw(h);
    else paintScroll(h);
}
static void report(const Ref &w,int axis,int code,bool ctl) {
    int pos = code==SB_THUMBTRACK || code==SB_THUMBPOSITION ? w->bars[axis].nTrackPos : 0;
    if (!w->dying && get(w->id) && (!ctl || w->parent))
        SendMessageW(ctl ? w->parent : w->id,axis ? WM_VSCROLL : WM_HSCROLL,
                     MAKEWPARAM(code,pos),ctl ? LPARAM(w->id) : 0);
}
static void finishDrag(const Ref &w,bool ctl) {
    int axis=w->scrollAxis;
    if (axis<0) return;
    w->scrollAxis=-1;
    w->thumbDrag=false;
    w->bars[axis].nTrackPos=w->bars[axis].nPos;
    if (GetCapture()==w->id) ReleaseCapture();
    report(w,axis,SB_ENDSCROLL,ctl);
    refresh(w->id,ctl);
}
// Nonclient strips and SCROLLBAR controls share tracking, but only the
// latter report their HWND in lParam. Never commit a position for the app.
bool scrollInput(HWND h,UINT m,LPARAM b) {
    auto w=get(h);
    bool ctl=standalone(w);
    if (m==WM_CAPTURECHANGED || m==WM_CANCELMODE) {
        finishDrag(w,ctl);
        return false;
    }
    if (m!=WM_MOUSEMOVE && m!=WM_LBUTTONDOWN && m!=WM_LBUTTONUP) return false;
    int x=SHORT(LOWORD(b)), y=SHORT(HIWORD(b)), axis=w->scrollAxis;
    if (axis<0) {
        if (ctl) axis=!!(w->style&SBS_VERT);
        else for (int i : {SB_HORZ,SB_VERT})
            if ((w->style&flag(i)) && inside(strip(h,i),x,y)) axis=i;
        if (axis<0) return false;
        if (m!=WM_LBUTTONDOWN || !IsWindowEnabled(h)) return true;
    }
    auto &s=w->bars[axis];
    RECT r=ctl ? client(h) : strip(h,axis);
    Geometry g(r,axis,s,w->thumbDrag);
    int at=axis ? y-r.top : x-r.left;
    if (m==WM_LBUTTONDOWN && w->scrollAxis<0) {
        if (!g.range) return true;
        int action=at<g.arrow ? SB_LINEUP : at>=g.length-g.arrow ? SB_LINEDOWN :
                   at<g.start ? SB_PAGEUP : at>=g.start+g.thumb ? SB_PAGEDOWN : SB_THUMBTRACK;
        SetCapture(h);
        if (GetCapture()!=h || !get(h)) return true;
        w->scrollAxis=axis;
        w->thumbDrag=action==SB_THUMBTRACK;
        w->scrollOffset=at-g.start;
        s.nTrackPos=s.nPos;
        report(w,axis,action,ctl);
        return true;
    }
    if (w->thumbDrag && g.travel) {
        int px=std::clamp(at-w->scrollOffset-g.arrow,0,g.travel);
        if (px!=g.start-g.arrow)
            s.nTrackPos=int(s.nMin+(px*g.range+g.travel/2)/g.travel);
        refresh(h,ctl);
        report(w,axis,m==WM_LBUTTONUP ? SB_THUMBPOSITION : SB_THUMBTRACK,ctl);
    }
    if (m==WM_LBUTTONUP) finishDrag(w,ctl);
    return true;
}
LRESULT barProc(HWND h,UINT m,WPARAM a,LPARAM b,Control &,HDC d) {
    auto w=get(h);
    int axis=!!(w->style&SBS_VERT);
    if (d) { paintBar(d,client(h),axis,w->bars[axis],w->thumbDrag); return 0; }
    if (m==WM_GETDLGCODE) return DLGC_WANTARROWS;
    if (m==WM_LBUTTONDOWN && scrollInput(h,m,b)) return 0;
    if (m==WM_KEYDOWN && IsWindowEnabled(h)) {
        int action=-1;
        switch (a) {
        case VK_LEFT: case VK_UP: action=SB_LINEUP; break;
        case VK_RIGHT: case VK_DOWN: action=SB_LINEDOWN; break;
        case VK_HOME: action=SB_TOP; break;
        case VK_END: action=SB_BOTTOM; break;
        case VK_PRIOR: action=SB_PAGEUP; break;
        case VK_NEXT: action=SB_PAGEDOWN; break;
        }
        if (action>=0) { report(w,axis,action,true); return 0; }
    }
    return DefWindowProcW(h,m,a,b);
}
}
BOOL ShowScrollBar(HWND h,int which,BOOL show) {
    using namespace yours;
    auto w=get(h);
    if (!w || which<0 || which>SB_BOTH) return FALSE;
    if (which==SB_CTL) {
        if (!standalone(w)) return FALSE;
        ShowWindow(h,show ? SW_SHOWNA : SW_HIDE);
        return TRUE;
    }
    DWORD mask=which==SB_BOTH ? WS_HSCROLL|WS_VSCROLL : flag(which);
    auto old=w->style;
    w->style=show ? old|mask : old&~mask;
    if (old!=w->style) {
        if (!show && w->scrollAxis>=0 && (mask&flag(w->scrollAxis))) finishDrag(w,false);
        w->invalid=intersection(w->invalid,client(h));
        InvalidateRect(h,nullptr,TRUE);
        SendMessageW(h,WM_SIZE,0,clientSize(h));
        paintScroll(h);
    }
    return TRUE;
}
int SetScrollInfo(HWND h, int which, LPCSCROLLINFO in, BOOL paint) {
    using namespace yours;
    auto p = bar(h,which);
    if (!p || !in || in->cbSize != sizeof(*in)) return 0;
    auto &s = *p;
    if (in->fMask & SIF_RANGE) {
        s.nMin = in->nMin;
        s.nMax = std::max(s.nMin,in->nMax);
    }
    if (in->fMask & SIF_PAGE) s.nPage = in->nPage;
    s.nPage = UINT(std::min<int64_t>(s.nPage,int64_t(s.nMax)-s.nMin+1));
    s.nPos = std::clamp(in->fMask & SIF_POS ? in->nPos : s.nPos,s.nMin,scrollLimit(s));
    auto w = get(h);
    s.nTrackPos = w->thumbDrag && &w->bars[w->scrollAxis]==p ? std::clamp(s.nTrackPos,s.nMin,scrollLimit(s)) : s.nPos;
    if (which!=SB_CTL && (in->fMask & (SIF_RANGE|SIF_PAGE)))
        ShowScrollBar(h,which,scrollLimit(s)>s.nMin || (in->fMask&SIF_DISABLENOSCROLL));
    if (paint) refresh(h,which==SB_CTL);
    return s.nPos;
}
BOOL GetScrollInfo(HWND h, int which, LPSCROLLINFO out) {
    auto p = yours::bar(h,which);
    if (!p || !out || out->cbSize != sizeof(*out)) return FALSE;
    if (out->fMask & SIF_RANGE) { out->nMin=p->nMin; out->nMax=p->nMax; }
    if (out->fMask & SIF_PAGE) out->nPage=p->nPage;
    if (out->fMask & SIF_POS) out->nPos=p->nPos;
    if (out->fMask & SIF_TRACKPOS) out->nTrackPos=p->nTrackPos;
    return TRUE;
}
BOOL GetScrollBarInfo(HWND h,LONG which,SCROLLBARINFO *out) {
    using namespace yours;
    auto w=get(h);
    if (!w || !out || out->cbSize!=sizeof *out) return FALSE;
    const bool ctl=which==LONG(OBJID_CLIENT);
    if (ctl ? !standalone(w) : which!=OBJID_HSCROLL && which!=OBJID_VSCROLL) return FALSE;
    const int axis=ctl ? !!(w->style&SBS_VERT) : which==OBJID_VSCROLL ? SB_VERT : SB_HORZ;
    *out={};
    out->cbSize=sizeof *out;
    if (!ctl && !(w->style&flag(axis))) {
        out->rgstate[0]=STATE_SYSTEM_INVISIBLE;
        return TRUE;
    }
    RECT r=ctl ? client(h) : strip(h,axis);
    Geometry g(r,axis,w->bars[axis],w->scrollAxis==axis && w->thumbDrag);
    MapWindowPoints(h,HWND_DESKTOP,reinterpret_cast<POINT *>(&r),2);
    out->rcScrollBar=r;
    out->dxyLineButton=g.arrow;
    out->xyThumbTop=g.start;
    out->xyThumbBottom=g.start+g.thumb;
    if (!g.range || !IsWindowEnabled(h)) out->rgstate[0]=STATE_SYSTEM_UNAVAILABLE;
    return TRUE;
}
int GetScrollPos(HWND h,int which) {
    auto s=yours::bar(h,which);
    return s ? s->nPos : 0;
}
int SetScrollPos(HWND h,int which,int pos,BOOL paint) {
    int old=GetScrollPos(h,which);
    SCROLLINFO s{sizeof(s),SIF_POS,0,0,0,pos,0};
    SetScrollInfo(h,which,&s,paint);
    return old;
}
// Copy only the common source/destination area. Diagonal exposure is
// represented by an outer rectangle with the retained pixels excluded.
int ScrollWindowEx(HWND h,int dx,int dy,LPCRECT scroll,LPCRECT clip,HRGN update,LPRECT out,UINT flags) {
    using namespace yours;
    auto w=get(h);
    if (!w) return 0;
    auto bounds=client(h);
    auto src=scroll ? intersection(bounds,*scroll) : bounds;
    auto area=clip ? intersection(src,*clip) : src;
    RECT exposed{},hole{};
    int result=NULLREGION;
    if (!empty(area) && (dx || dy)) {
        auto shift=[](int a,int b) { return int(std::clamp<int64_t>(int64_t(a)+b,INT32_MIN,INT32_MAX)); };
        RECT dst=intersection(area,{shift(area.left,dx),shift(area.top,dy),
                                    shift(area.right,dx),shift(area.bottom,dy)});
        exposed=area;
        result=SIMPLEREGION;
        if (!empty(dst)) {
            auto d=GetDC(h);
            if (!d) return 0;
            auto ok=BitBlt(d,dst.left,dst.top,dst.right-dst.left,dst.bottom-dst.top,
                           d,dst.left-dx,dst.top-dy,SRCCOPY);
            ReleaseDC(h,d);
            if (!ok) return 0;
            if (dx && dy) { result=COMPLEXREGION; hole=dst; }
            else if (dx>0) exposed.right=dst.left;
            else if (dx<0) exposed.left=dst.right;
            else if (dy>0) exposed.bottom=dst.top;
            else exposed.top=dst.bottom;
            auto dirty=intersection(w->invalid,area);
            if (!empty(dirty)) {
                RECT moved=intersection(area,{shift(dirty.left,dx),shift(dirty.top,dy),
                                              shift(dirty.right,dx),shift(dirty.bottom,dy)});
                if (!empty(moved)) InvalidateRect(h,&moved,w->erase);
            }
        }
    }
    if (update && !updateRegion(update,exposed,hole)) return 0;
    if (out) *out=exposed;
    if ((flags&SW_INVALIDATE) && !empty(exposed)) InvalidateRect(h,&exposed,flags&SW_ERASE);
    if ((flags&SW_SCROLLCHILDREN) && (dx || dy)) {
        auto children=w->children;
        for (auto id:children) {
            auto c=get(id);
            if (!c || empty(intersection(src,c->area))) continue;
            auto r=c->area;
            if (int64_t(r.left)+dx<INT32_MIN || int64_t(r.right)+dx>INT32_MAX ||
                int64_t(r.top)+dy<INT32_MIN || int64_t(r.bottom)+dy>INT32_MAX) return 0;
            SetWindowPos(id,nullptr,r.left+dx,r.top+dy,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
        }
    }
    return result;
}
