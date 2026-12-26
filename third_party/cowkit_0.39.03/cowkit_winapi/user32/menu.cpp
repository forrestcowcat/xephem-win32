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
struct Item {
    UINT id{},flags{};
    HMENU sub{};
    std::wstring text;
    ULONG_PTR data{};
};
struct Menu {
    std::vector<Item> rows;
    HMENU parent{};
    HWND owner{};
    HBRUSH back{}; // MENUINFO
};
std::map<HMENU,Menu> menus;
constexpr UINT disabled=MF_DISABLED|MF_GRAYED;
constexpr UINT state=disabled|MF_CHECKED|MF_HILITE;
Menu *lookup(HMENU m) {
    auto i=menus.find(m);
    return i==menus.end() ? nullptr : &i->second;
}
Item *findItem(HMENU m,UINT key,UINT flags) {
    auto p=lookup(m);
    if (!p) return nullptr;
    if (flags&MF_BYPOSITION) return key<p->rows.size() ? &p->rows[key] : nullptr;
    for (auto &r:p->rows) {
        if (r.sub) {
            if (auto item=findItem(r.sub,key,flags)) return item;
        } else if (r.id==key) return &r;
    }
    return nullptr;
}
bool attachable(HMENU m,HMENU sub) {
    auto p=lookup(sub);
    if (!p || p->parent || p->owner) return false;
    for (;m;m=lookup(m)->parent) if (m==sub) return false;
    return true;
}
bool eraseItem(HMENU m,UINT key,UINT flags,bool destroy) {
    auto p=lookup(m);
    if (!p) return false;
    for (size_t i=0;i<p->rows.size();++i) {
        auto &r=p->rows[i];
        if (!(flags&MF_BYPOSITION) && r.sub && eraseItem(r.sub,key,flags,destroy)) return true;
        if ((flags&MF_BYPOSITION) ? i!=key : r.sub || r.id!=key) continue;
        auto sub=r.sub;
        p->rows.erase(p->rows.begin()+i);
        if (sub) {
            lookup(sub)->parent=nullptr;
            if (destroy) DestroyMenu(sub);
        }
        return true;
    }
    return false;
}
std::wstring label(const Item &r) {
    std::wstring s;
    for (size_t i=0;i<r.text.size();++i) {
        if (r.text[i]==L'&' && i+1<r.text.size()) ++i;
        s+=r.text[i]==L'\t' ? L"    " : std::wstring(1,r.text[i]);
    }
    return s;
}
int measured(const std::wstring &s) {
    auto d=CreateCompatibleDC(nullptr);
    SIZE z{};
    if (!s.empty()) GetTextExtentPoint32W(d,s.c_str(),int(s.size()),&z);
    DeleteDC(d);
    return z.cx;
}
constexpr int rowHeight=22;
// The program's own drawing (MFT_OWNERDRAW): it is asked how large, then told to draw (CowKit 0.38.08)
bool own(const Item &r) { return r.flags&MFT_OWNERDRAW; }
UINT itemId(const Item &r) { return r.sub ? UINT(uintptr_t(r.sub)) : r.id; }
SIZE extent(HWND h,const Item &r,bool bar) {
    if (own(r)) {
        MEASUREITEMSTRUCT m{ODT_MENU,0,itemId(r),0,0,r.data};
        SendMessageW(h,WM_MEASUREITEM,0,LPARAM(&m));
        // Windows adds the room of its check mark in a popup, of a letter in the bar
        return {int(m.itemWidth)+(bar ? 12 : 15),bar ? menuHeight : std::max(1,int(m.itemHeight))};
    }
    if (bar) return {18+measured(label(r)),menuHeight};
    if (r.flags&MF_SEPARATOR) return {40,9};
    auto tab=r.text.find(L'\t');
    Item a=r,b=r;
    a.text=r.text.substr(0,tab);
    b.text=tab==r.text.npos ? L"" : r.text.substr(tab+1);
    return {40+measured(label(a))+(b.text.empty() ? 0 : 24+measured(label(b))),rowHeight};
}
int width(HWND h,const Item &r) { return extent(h,r,true).cx; }
bool usable(const Item &r) { return !(r.flags&(MF_SEPARATOR|disabled)); }
void ownDraw(HWND h,HMENU m,HDC d,RECT box,const Item &r,bool selected) {
    UINT s=(selected ? ODS_SELECTED : 0)|(r.flags&disabled ? ODS_GRAYED|ODS_DISABLED : 0)|(r.flags&MF_CHECKED ? ODS_CHECKED : 0)|ODS_NOACCEL;
    DRAWITEMSTRUCT i{ODT_MENU,0,itemId(r),ODA_DRAWENTIRE,s,HWND(m),d,box,r.data};
    int saved=SaveDC(d);
    SendMessageW(h,WM_DRAWITEM,0,LPARAM(&i));
    RestoreDC(d,saved);
}
void caption(HDC d,RECT r,const Item &item,bool selected) {
    SetBkMode(d,TRANSPARENT);
    SetTextColor(d,!usable(item) ? 0x808080 : selected ? 0xffffff : 0);
    auto tab=item.text.find(L'\t');
    Item part=item;
    part.text=item.text.substr(0,tab);
    DrawTextW(d,label(part).c_str(),-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
    if (tab==item.text.npos) return;
    part.text=item.text.substr(tab+1);
    DrawTextW(d,label(part).c_str(),-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_RIGHT);
}
}
HMENU CreateMenu() {
    static uintptr_t id=0x400000;
    auto m=HMENU(++id);
    menus.emplace(m,Menu{});
    return m;
}
HMENU CreatePopupMenu() { return CreateMenu(); }
BOOL IsMenu(HMENU m) { return lookup(m)!=nullptr; }
BOOL DestroyMenu(HMENU m) {
    auto p=lookup(m);
    if (!p) return FALSE;
    if (auto w=get(p->owner); w && w->menu==m) w->menu=nullptr;
    if (auto up=lookup(p->parent)) {
        auto &rows=up->rows;
        rows.erase(std::remove_if(rows.begin(),rows.end(),[&](auto &r){return r.sub==m;}),rows.end());
    }
    auto rows=std::move(p->rows);
    menus.erase(m);
    for (auto &r:rows) if (r.sub) DestroyMenu(r.sub);
    return TRUE;
}
BOOL AppendMenuW(HMENU m,UINT f,UINT_PTR id,LPCWSTR text) {
    auto p=lookup(m);
    if (!p || (f&MFT_BITMAP)) return FALSE;
    HMENU sub=(f&MF_POPUP) ? HMENU(id) : nullptr;
    if ((f&MF_POPUP) && !attachable(m,sub)) return FALSE;
    p->rows.push_back({UINT(id),f,sub,text && !(f&MFT_OWNERDRAW) ? text : L"",f&MFT_OWNERDRAW ? ULONG_PTR(text) : 0});
    if (sub) lookup(sub)->parent=m;
    return TRUE;
}
BOOL DeleteMenu(HMENU m,UINT k,UINT f) { return eraseItem(m,k,f,true); }
BOOL RemoveMenu(HMENU m,UINT k,UINT f) { return eraseItem(m,k,f,false); }
HMENU GetMenu(HWND h) { auto w=get(h); return w ? w->menu : nullptr; }
// The bar in rows, as wide as the window: what does not fit goes to the next one (CowKit 0.38.09; before: cut off)
static RECT barItem(HWND h,const Menu &p,int k) { // client coordinates, the bar is above 0
    const int wide=get(h)->area.right-get(h)->area.left;
    int x=0,row=0,at=0,to=0;
    for (int i=0;i<int(p.rows.size());++i) {
        const int w=width(h,p.rows[i]);
        if (x && x+w>wide) x=0,++row;
        if (i==k) at=x,to=row;
        x+=w;
    }
    const int top=(to-row-1)*menuHeight;
    return {at,top,at+(k<int(p.rows.size()) ? width(h,p.rows[k]) : 0),top+menuHeight};
}
static int barTall(HWND h) {
    auto w=get(h);
    auto p=lookup(w->menu);
    return !p || p->rows.empty() ? 0 : -int(barItem(h,*p,0).top);
}
void yours::fitBar(HWND h) { get(h)->bar=barTall(h); }
BOOL SetMenu(HWND h,HMENU m) {
    auto w=get(h);
    auto p=lookup(m);
    if (!w || w->parent || (m && (!p || p->parent || (p->owner && p->owner!=h)))) return FALSE;
    auto old=w->menu;
    if (auto prev=lookup(old)) prev->owner=nullptr;
    if (p) p->owner=h;
    w->menu=m;
    const int tall=barTall(h);
    if (std::exchange(w->bar,tall)!=tall) SendMessageW(h,WM_SIZE,0,clientSize(h));
    InvalidateRect(h,nullptr,TRUE);
    return TRUE;
}
int GetMenuItemCount(HMENU m) { auto p=lookup(m); return p ? int(p->rows.size()) : -1; }
UINT GetMenuItemID(HMENU m,int pos) {
    auto r=findItem(m,pos,MF_BYPOSITION);
    return r && !r->sub ? r->id : UINT(-1);
}
HMENU GetSubMenu(HMENU m,int pos) {
    auto r=findItem(m,pos,MF_BYPOSITION);
    return r ? r->sub : nullptr;
}
UINT GetMenuState(HMENU m,UINT k,UINT f) {
    auto r=findItem(m,k,f);
    return !r ? UINT(-1) : r->sub ? (r->flags&255)|(UINT(GetMenuItemCount(r->sub))<<8) : r->flags;
}
BOOL SetMenuItemInfoW(HMENU m,UINT k,BOOL pos,LPCMENUITEMINFOW info) {
    auto r=findItem(m,k,pos ? MF_BYPOSITION : MF_BYCOMMAND);
    if (!info || info->cbSize!=sizeof(*info) || !r) return FALSE;
    UINT f=info->fMask;
    if (f&~(MIIM_ID|MIIM_STATE|MIIM_FTYPE|MIIM_DATA|MIIM_STRING)) return FALSE;
    if (f&MIIM_ID) r->id=info->wID;
    if (f&MIIM_FTYPE) r->flags=(r->flags&(state|MF_POPUP))|info->fType;
    if (f&MIIM_STATE) r->flags=(r->flags&~state)|(info->fState&state);
    if (f&MIIM_DATA) r->data=info->dwItemData;
    if (f&MIIM_STRING) r->text=info->dwTypeData ? info->dwTypeData : L"";
    return TRUE;
}
BOOL GetMenuItemInfoW(HMENU m,UINT k,BOOL pos,LPMENUITEMINFOW info) {
    auto r=findItem(m,k,pos ? MF_BYPOSITION : MF_BYCOMMAND);
    if (!info || info->cbSize!=sizeof(*info) || !r) return FALSE;
    UINT f=info->fMask;
    if (f&MIIM_ID) info->wID=r->id;
    if (f&MIIM_SUBMENU) info->hSubMenu=r->sub;
    if (f&MIIM_FTYPE) info->fType=r->flags&~(state|MF_POPUP);
    if (f&MIIM_STATE) info->fState=r->flags&state;
    if (f&MIIM_DATA) info->dwItemData=r->data;
    if (f&MIIM_STRING) {
        UINT n=UINT(r->text.size());
        if (info->dwTypeData && info->cch) {
            n=std::min(n,info->cch-1);
            r->text.copy(info->dwTypeData,n);
            info->dwTypeData[n]=0;
        }
        info->cch=n;
    }
    return TRUE;
}
DWORD CheckMenuItem(HMENU m,UINT k,UINT f) {
    auto r=findItem(m,k,f);
    if (!r) return DWORD(-1);
    auto old=r->flags&MF_CHECKED;
    r->flags=(r->flags&~MF_CHECKED)|(f&MF_CHECKED);
    return old;
}
BOOL CheckMenuRadioItem(HMENU m,UINT first,UINT last,UINT chosen,UINT f) {
    auto p=lookup(m);
    if (!p || chosen<first || chosen>last) return FALSE;
    if (!(f&MF_BYPOSITION))
        for (auto &r:p->rows) if (r.sub && CheckMenuRadioItem(r.sub,first,last,chosen,f)) return TRUE;
    auto hit=findItem(m,chosen,f);
    if (!hit || (hit->flags&MF_SEPARATOR)) return FALSE;
    for (UINT i=0;i<p->rows.size();++i) {
        auto &r=p->rows[i];
        UINT k=f&MF_BYPOSITION ? i : r.id;
        if (k>=first && k<=last && !(r.flags&MF_SEPARATOR)) {
            r.flags&=~(MF_CHECKED|MFT_RADIOCHECK);
            if (k==chosen) r.flags|=MF_CHECKED|MFT_RADIOCHECK;
        }
    }
    return TRUE;
}
BOOL EnableMenuItem(HMENU m,UINT k,UINT f) {
    auto r=findItem(m,k,f);
    if (!r) return -1;
    auto old=r->flags&disabled;
    r->flags=(r->flags&~disabled)|(f&disabled);
    return int(old);
}
BOOL SetMenuInfo(HMENU m,const MENUINFO *i) {
    auto p=lookup(m);
    if (!p || !i || i->cbSize!=sizeof *i) return FALSE;
    if (i->fMask&~(MIM_BACKGROUND|MIM_APPLYTOSUBMENUS)) missing("SetMenuInfo other than the background");
    if (i->fMask&MIM_BACKGROUND) p->back=i->hbrBack;
    if (i->fMask&MIM_APPLYTOSUBMENUS) for (auto &r:p->rows) if (r.sub) SetMenuInfo(r.sub,i);
    return TRUE;
}
BOOL GetMenuInfo(HMENU m,MENUINFO *i) {
    auto p=lookup(m);
    if (!p || !i || i->cbSize!=sizeof *i) return FALSE;
    if (i->fMask&MIM_BACKGROUND) i->hbrBack=p->back;
    return TRUE;
}
namespace {
int hotBar=-1; HWND hotBarOwner{}; // the entry of the bar whose menu is open
}
BOOL GetMenuBarInfo(HWND h,LONG what,LONG item,MENUBARINFO *i) {
    auto w=get(h);
    if (!w || !w->menu || !i || i->cbSize!=sizeof *i || what!=OBJID_MENU) return FALSE;
    auto p=lookup(w->menu);
    if (item<0 || item>LONG(p->rows.size())) return FALSE;
    auto r=item ? barItem(h,*p,item-1) : RECT{0,-w->bar,w->area.right-w->area.left,0};
    MapWindowPoints(h,HWND_DESKTOP,reinterpret_cast<POINT *>(&r),2);
    i->rcBar=r;
    i->hMenu=w->menu;
    i->hwndMenu=nullptr;
    i->fBarFocused=hotBarOwner==h;
    i->fFocused=item && hotBarOwner==h && hotBar==item-1;
    return TRUE;
}
BOOL DrawMenuBar(HWND h) {
    auto p=lookup(GetMenu(h));
    if (p) {
        auto w=get(h);
        const int tall=barTall(h);
        if (tall!=w->bar) {
            w->bar=tall;
            InvalidateRect(h,nullptr,TRUE);
            SendMessageW(h,WM_SIZE,0,clientSize(h));
            if (!get(h)) return TRUE;
            p=lookup(GetMenu(h));
        }
        if (!tall) return TRUE;
    }
    if (!p || !IsWindowVisible(h)) return p!=nullptr;
    auto d=frameDC(h);
    if (!d) return FALSE;
    auto w=get(h);
    RECT rc{0,-w->bar,w->area.right-w->area.left,0};
    FillRect(d,&rc,p->back ? p->back : GetSysColorBrush(COLOR_BTNFACE));
    auto m=w->menu;
    for (int i=0;(p=lookup(m)) && i<int(p->rows.size());++i) {
        auto r=p->rows[i];
        const RECT box=barItem(h,*p,i);
        bool hot=hotBarOwner==h && hotBar==i;
        if (own(r)) ownDraw(h,m,d,box,r,hot);
        else {
            if (hot) fill(d,box,GetSysColor(COLOR_HIGHLIGHT));
            caption(d,{box.left+8,box.top,box.right,box.bottom},r,hot);
        }
    }
    ReleaseDC(h,d);
    return TRUE;
}
bool yours::bindMenu(HWND h,HMENU m) {
    if (!attachable(nullptr,m)) return false;
    get(h)->menu=m;
    fitBar(h);
    lookup(m)->owner=h;
    return true;
}
// ---- open menus: each a small window of its own, over the others, so that it can stand outside its program's window
// (CowKit 0.38.08; before: painted into the program's window)
namespace {
bool tracking{},stop{};
struct Level {
    HMENU menu;
    HWND window{};
    RECT box{};                 // on the screen
    std::vector<int> tops;      // of the rows, and the end: inside it, before scrolling
    int index{-1}, scroll{}, from{-1}; // from: which entry of the level before opened it
    int inside() const { return box.bottom-box.top-4; }
    int most() const { return std::max(0,tops.back()-inside()); }
};
std::vector<Level> levels;
HWND asked{};                   // whose menu it is: draws its own entries
void paintLevel(HWND h,HDC d) {
    for (auto &level:levels) {
        if (level.window!=h) continue;
        auto p=lookup(level.menu);
        if (!p) return;
        auto r=client(h);
        if (p->back) outline(d,r,GetSysColor(COLOR_BTNSHADOW)); // its own colours: no white edge around them
        else bevel(d,r,false);
        RECT in{1,1,r.right-1,r.bottom-1};
        if (p->back) FillRect(d,&in,p->back);
        auto m=level.menu;
        auto rows=p->rows;      // the program is asked to draw meanwhile
        auto tops=level.tops;
        int hot=level.index,scroll=level.scroll;
        SaveDC(d);
        IntersectClipRect(d,in.left,in.top,in.right,in.bottom);
        for (int i=0;i<int(rows.size()) && i+1<int(tops.size());++i) {
            RECT box{in.left,in.top+tops[i]-scroll,in.right,in.top+tops[i+1]-scroll};
            if (box.bottom<=in.top || box.top>=in.bottom) continue;
            auto &e=rows[i];
            bool on=i==hot && !(e.flags&MF_SEPARATOR);
            if (own(e)) { ownDraw(asked,m,d,box,e,on); continue; }
            int y=box.top,x=box.left-2;
            if (e.flags&MF_SEPARATOR) {
                int mid=(box.top+box.bottom)/2;
                fill(d,{box.left+3,mid,box.right-3,mid+1},0x808080);
                continue;
            }
            if (on) fill(d,box,GetSysColor(COLOR_HIGHLIGHT));
            caption(d,{x+24,box.top,box.right-14,box.bottom},e,on);
            const COLORREF ink=on ? 0xffffff : 0;
            // CowKit 0.38.03: drawn, not text; a font without these signs showed nothing
            if ((e.flags&MF_CHECKED) && (e.flags&MFT_RADIOCHECK)) {
                for (int k=0;k<6;++k) {
                    int cut=k==0 || k==5 ? 2 : k==1 || k==4 ? 1 : 0;
                    fill(d,{x+9+cut,y+8+k,x+15-cut,y+9+k},ink);
                }
            } else if (e.flags&MF_CHECKED) {
                for (int k=0;k<8;++k) {
                    int dy=k<3 ? k : 4-k;
                    fill(d,{x+8+k,y+10+dy,x+9+k,y+12+dy},ink);
                }
            }
            if (e.sub) for (int k=0;k<4;++k) fill(d,{box.right-11+k,(box.top+box.bottom)/2-4+k,box.right-10+k,(box.top+box.bottom)/2+4-k},ink);
        }
        RestoreDC(d,-1);
        // more above, more below
        if (scroll>0) for (int k=0;k<4;++k) fill(d,{r.right/2-1-k,4+k,r.right/2+1+k,5+k},0);
        if (scroll<level.most()) for (int k=0;k<4;++k) fill(d,{r.right/2-1-k,r.bottom-5-k,r.right/2+1+k,r.bottom-4-k},0);
        return;
    }
}
int nextItem(Menu &p,int index,int dir) {
    int n=int(p.rows.size());
    if (index<0 && dir<0) index=0;
    for (int i=0;i<n;++i) {
        index=(index+n+dir)%n;
        if (usable(p.rows[index])) return index;
    }
    return -1;
}
int mnemonic(Menu &p,UINT k) {
    for (int i=0;i<int(p.rows.size());++i) {
        auto &r=p.rows[i];
        for (size_t j=0;j+1<r.text.size();++j)
            if (r.text[j]==L'&' && r.text[++j]!=L'&' && usable(r) &&
                std::towupper(r.text[j])==std::towupper(k)) return i;
    }
    return -1;
}
// The program's own entries have no text here: it knows the letters (WM_MENUCHAR)
int letter(HWND h,HMENU m,UINT k) {
    auto p=lookup(m);
    if (!p) return -1;
    int i=mnemonic(*p,k);
    if (i>=0 || std::none_of(p->rows.begin(),p->rows.end(),own)) return i;
    auto r=SendMessageW(h,WM_MENUCHAR,MAKEWPARAM(std::towlower(wint_t(k)),MF_POPUP),LPARAM(m));
    p=lookup(m);
    i=LOWORD(r);
    return p && (HIWORD(r)==MNC_EXECUTE || HIWORD(r)==MNC_SELECT) && i<int(p->rows.size()) && usable(p->rows[i]) ? i : -1;
}
void closeTo(size_t n) {
    while (levels.size()>n) {
        auto w=levels.back().window;
        levels.pop_back();
        if (get(w)) DestroyWindow(w);
    }
}
struct Result { UINT id; int move; }; // move: -1, 1: to the bar's neighbour; else 0
Result track(HMENU m,UINT f,POINT pt,HWND h,int barIndex) {
    if (tracking || !lookup(m) || !IsWindowEnabled(h)) return {};
    auto root=GetAncestor(h,GA_ROOT);
    const bool popup=barIndex<0,notify=!(f&TPM_NONOTIFY);
    tracking=true;
    stop=false;
    asked=h;
    auto tell=[&](UINT msg,WPARAM a,LPARAM b) {
        if (notify) SendMessageW(h,msg,a,b);
    };
    auto screen=platform::workArea(root);
    // beside: the entry that opens it, on the screen; the menu goes to its left where there is no room on the right
    auto push=[&](HMENU menu,int x,int y,int index,const RECT *beside) {
        tell(WM_INITMENUPOPUP,WPARAM(menu),MAKELPARAM(std::max(0,index),0));
        auto p=lookup(menu);
        if (!p || p->rows.empty() || !get(h)) { stop=true; return; }
        Level level;
        level.menu=menu;
        level.from=index;
        int wide=100,tall=0;
        auto rows=p->rows;
        for (auto &r:rows) {
            auto z=extent(h,r,false);
            level.tops.push_back(tall);
            tall+=z.cy;
            wide=std::max(wide,int(z.cx));
        }
        level.tops.push_back(tall);
        wide+=4;
        tall=std::min(tall+4,int(screen.bottom-screen.top));
        if (x+wide>screen.right) x=beside ? beside->left-wide+2 : screen.right-wide;
        x=std::max(x,int(screen.left));
        if (y+tall>screen.bottom) y=std::max(int(screen.top),int(screen.bottom)-tall);
        level.box={x,y,x+wide,y+tall};
        levels.push_back(level);
        levels.back().window=openPopup(root,level.box,paintLevel);
    };
    auto choose=[&](Level &level,int k) {
        if (k==level.index) return;
        level.index=k;
        if (k>=0) {
            if (level.tops[k]<level.scroll) level.scroll=level.tops[k];
            if (level.tops[k+1]>level.scroll+level.inside()) level.scroll=level.tops[k+1]-level.inside();
        }
        redraw(level.window);
        auto p=lookup(level.menu);
        if (p && k>=0) {
            auto e=p->rows[k];
            tell(WM_MENUSELECT,MAKEWPARAM(e.sub ? UINT(k) : e.id,e.flags|MF_HILITE),LPARAM(level.menu));
        }
    };
    auto open=[&](size_t at,bool first) { // the submenu of the chosen entry
        auto p=lookup(levels[at].menu);
        int k=levels[at].index;
        if (!p || k<0 || !p->rows[k].sub || !usable(p->rows[k])) return;
        if (levels.size()>at+1 && levels[at+1].from==k) return;
        closeTo(at+1);
        auto &l=levels[at];
        RECT e{l.box.left,l.box.top+2+l.tops[k]-l.scroll,l.box.right,l.box.top+2+l.tops[k+1]-l.scroll};
        push(p->rows[k].sub,e.right-2,e.top-2,k,&e);
        if (first && !stop && levels.size()==at+2)
            if (auto q=lookup(levels.back().menu)) choose(levels.back(),nextItem(*q,-1,1));
    };
    tell(WM_ENTERMENULOOP,popup,0);
    tell(WM_INITMENU,WPARAM(popup ? m : GetMenu(h)),0);
    push(m,pt.x,pt.y,std::max(0,barIndex),nullptr);
    auto old=GetCapture();
    if (!stop) SetCapture(root);
    Result result{};
    auto alive=[&] { return !stop && get(h) && GetCapture()==root && !levels.empty() && get(levels[0].window); };
    while (alive()) {
        MSG msg{};
        int rc=GetMessageW(&msg,nullptr,0,0);
        if (!rc) PostQuitMessage(int(msg.wParam));
        if (rc<=0 || !alive()) break;
        UINT u=msg.message;
        if (u==WM_KEYDOWN || u==WM_SYSKEYDOWN) {
            auto &cur=levels.back();
            auto p=lookup(cur.menu);
            if (!p || p->rows.empty()) break;
            auto key=UINT(msg.wParam);
            if (key==VK_ESCAPE || (key==VK_LEFT && levels.size()>1)) {
                if (levels.size()==1) break;
                closeTo(levels.size()-1);
                continue;
            }
            if (key==VK_LEFT) { if (popup) continue; result.move=-1; break; }
            if (key==VK_MENU || key==VK_F10) break;
            int k=cur.index;
            bool pick=false;
            if (key==VK_UP || key==VK_DOWN) k=nextItem(*p,k,key==VK_UP ? -1 : 1);
            else if (key==VK_HOME || key==VK_END) k=nextItem(*p,key==VK_HOME ? -1 : 0,key==VK_HOME ? 1 : -1);
            else if (key==VK_RETURN) {
                if (k<0) k=nextItem(*p,-1,1);
                pick=true;
            } else if (key==VK_RIGHT) {
                if (k>=0 && p->rows[k].sub) pick=true;
                else if (!popup) { result.move=1; break; }
                else continue;
            } else {
                k=letter(h,cur.menu,key);
                pick=k>=0;
                if (k<0) k=cur.index;
            }
            if (!alive()) break;
            choose(levels.back(),k);
            p=lookup(levels.back().menu);
            if (!alive() || !p) break;
            if (!pick || k<0 || !usable(p->rows[k])) continue;
            if (p->rows[k].sub) { open(levels.size()-1,true); continue; }
            result.id=p->rows[k].id;
            break;
        }
        if (u==WM_MOUSEWHEEL) {
            auto &l=levels.back();
            l.scroll=std::max(0,std::min(l.most(),l.scroll-SHORT(HIWORD(msg.wParam))/4));
            redraw(l.window);
            continue;
        }
        bool down=u==WM_LBUTTONDOWN || u==WM_LBUTTONDBLCLK || u==WM_RBUTTONDOWN || u==WM_RBUTTONDBLCLK,
             up=u==WM_LBUTTONUP || (u==WM_RBUTTONUP && (f&TPM_RIGHTBUTTON));
        if (u==WM_MOUSEMOVE || down || up) {
            POINT q{SHORT(LOWORD(msg.lParam)),SHORT(HIWORD(msg.lParam))};
            ClientToScreen(msg.hwnd,&q);
            int at=int(levels.size());
            while (--at>=0 && !inside(levels[at].box,q.x,q.y)) {}
            if (at<0) {
                if (!popup) { // along the bar: its other menus
                    POINT b=q;
                    ScreenToClient(root,&b);
                    if (auto bar=lookup(GetMenu(root)); bar && b.y<0 && b.y>=-inset(root))
                        for (int i=0;i<int(bar->rows.size());++i) {
                            auto r=barItem(root,*bar,i);
                            if (!inside(r,b.x,b.y)) continue;
                            if (i!=barIndex && bar->rows[i].sub && usable(bar->rows[i])) result.move=1000+i;
                            else if (i==barIndex && down) result.move=2000; // a click on its own entry closes it
                            break;
                        }
                    if (result.move) break;
                    if (b.y<0 && b.y>=-inset(root)) continue;
                }
                if (down) break;
                choose(levels.back(),-1);
                continue;
            }
            auto &l=levels[at];
            int y=q.y-l.box.top-2+l.scroll,k=-1;
            for (int i=0;i+1<int(l.tops.size());++i) if (y>=l.tops[i] && y<l.tops[i+1]) k=i;
            auto p=lookup(l.menu);
            if (!p) break;
            if (k>=0 && (p->rows[k].flags&MF_SEPARATOR)) k=-1;
            // near the edge of one that is longer than the screen: on
            if (u==WM_MOUSEMOVE && l.most() && (q.y<l.box.top+14 || q.y>=l.box.bottom-14)) {
                l.scroll=std::max(0,std::min(l.most(),l.scroll+(q.y<l.box.top+14 ? -rowHeight : rowHeight)));
                redraw(l.window);
            }
            if (k!=l.index) {
                closeTo(size_t(at)+1);
                choose(levels[at],k);
                if (!alive()) break;
                open(size_t(at),false);
                if (!alive()) break;
            } else if (down) open(size_t(at),false);
            p=lookup(levels[at].menu);
            if (!p) break;
            if (up && k>=0 && usable(p->rows[k]) && !p->rows[k].sub) { result.id=p->rows[k].id; break; }
            continue;
        }
        if (u==WM_CANCELMODE || u==WM_CAPTURECHANGED) break;
        if (u==WM_KEYUP || u==WM_SYSKEYUP || u==WM_CHAR) continue;
        DispatchMessageW(&msg);
    }
    closeTo(0);
    if (GetCapture()==root) {
        if (old && get(old)) SetCapture(old);
        else ReleaseCapture();
    }
    tell(WM_MENUSELECT,MAKEWPARAM(0,0xffff),0);
    tell(WM_EXITMENULOOP,popup,0);
    tracking=false;
    if (result.id && notify && !(f&TPM_RETURNCMD)) PostMessageW(h,WM_COMMAND,MAKEWPARAM(result.id,0),0);
    return result;
}
// From the bar: its menus, one after the other as the arrows or the pointer go
void trackBar(HWND root,int k) {
    for (;;) {
        auto p=lookup(GetMenu(root));
        if (!p || k<0 || k>=int(p->rows.size())) break;
        auto e=p->rows[k];
        if (!e.sub) { PostMessageW(root,WM_COMMAND,e.id,0); break; }
        auto r=barItem(root,*p,k);
        POINT at{r.left,r.bottom};
        ClientToScreen(root,&at);
        hotBar=k;
        hotBarOwner=root;
        DrawMenuBar(root);
        auto got=track(e.sub,0,at,root,k);
        hotBar=-1;
        hotBarOwner=nullptr;
        p=lookup(GetMenu(root));
        if (!p) break;
        DrawMenuBar(root);
        if (!got.move || got.move==2000) break;
        if (got.move>=1000) { k=got.move-1000; continue; }
        int n=int(p->rows.size()),next=k;
        do next=(next+n+got.move)%n; while (next!=k && !(p->rows[next].sub && usable(p->rows[next])));
        k=next;
    }
}
}
BOOL EndMenu() { stop=tracking; return tracking; }
BOOL TrackPopupMenu(HMENU m,UINT f,int x,int y,int,HWND h,LPCRECT) {
    auto r=track(m,f,{x,y},h,-1);
    return f&TPM_RETURNCMD ? int(r.id) : 1;
}
BOOL TrackPopupMenuEx(HMENU m,UINT f,int x,int y,HWND h,TPMPARAMS *) { return TrackPopupMenu(m,f,x,y,0,h,nullptr); }
BOOL GetMenuItemRect(HWND h,HMENU m,UINT k,LPRECT r) {
    auto p=lookup(m);
    if (!p || !r || k>=p->rows.size()) return FALSE;
    for (auto &l:levels)
        if (l.menu==m) {
            *r={l.box.left+2,l.box.top+2+l.tops[k]-l.scroll,l.box.right-2,l.box.top+2+l.tops[k+1]-l.scroll};
            return TRUE;
        }
    if (GetMenu(h)!=m) return FALSE;
    *r=barItem(h,*p,int(k));
    MapWindowPoints(h,HWND_DESKTOP,reinterpret_cast<POINT *>(r),2);
    return TRUE;
}
bool yours::menuInput(HWND h,UINT msg,WPARAM a,LPARAM b) {
    if (tracking || (msg!=WM_LBUTTONDOWN && msg!=WM_SYSCHAR && msg!=WM_KEYDOWN && !(msg==WM_SYSKEYDOWN && a==VK_F10))) return false;
    auto root=GetAncestor(h,GA_ROOT);
    auto p=lookup(GetMenu(root));
    if (!p) return false;
    int idx=-1;
    if (msg==WM_LBUTTONDOWN) {
        int x=SHORT(LOWORD(b)),y=SHORT(HIWORD(b));
        if (h!=root || y>=0 || y< -inset(h)) return false;
        for (int i=0;i<int(p->rows.size());++i) {
            auto r=barItem(root,*p,i);
            if (inside(r,x,y)) idx=i;
        }
        if (idx<0) return true;
    } else {
        if (msg==WM_KEYDOWN && a!=VK_F10 && !GetKeyState(VK_MENU)) return false;
        idx=a==VK_F10 ? nextItem(*p,-1,1) : letter(root,GetMenu(root),UINT(a));
        if (idx<0) return false;
    }
    p=lookup(GetMenu(root));
    if (!p || !usable(p->rows[idx])) return true;
    trackBar(root,idx);
    return true;
}
// ---- CowKit 0.38.09
static HMENU holder(HMENU m,UINT id) { // the menu that has the entry with this number, or m
    for (std::vector<HMENU> look{m};!look.empty();) {
        const auto now=look.back();
        look.pop_back();
        for (auto &r:lookup(now)->rows) {
            if (r.sub) look.push_back(r.sub);
            else if (r.id==id) return now;
        }
    }
    return m;
}
BOOL InsertMenuItemW(HMENU m,UINT k,BOOL pos,const MENUITEMINFOW *info) {
    auto p=lookup(m);
    if (!p || !info || info->cbSize!=sizeof *info) return FALSE;
    if (!pos) p=lookup(m=holder(m,k)); // the entry may stand in one of its submenus
    size_t at=p->rows.size();
    if (pos) at=std::min<size_t>(at,k);
    else for (size_t i=0;i<p->rows.size();++i)
        if (!p->rows[i].sub && p->rows[i].id==k) { at=i; break; }
    HMENU sub=(info->fMask&MIIM_SUBMENU) ? info->hSubMenu : nullptr;
    if (sub && !attachable(m,sub)) return FALSE;
    Item r;
    if (info->fMask&MIIM_ID) r.id=info->wID;
    if (info->fMask&(MIIM_FTYPE|MIIM_TYPE)) r.flags|=info->fType;
    if (info->fMask&MIIM_STATE) r.flags|=info->fState&state;
    if (info->fMask&MIIM_DATA) r.data=info->dwItemData;
    if ((info->fMask&(MIIM_STRING|MIIM_TYPE)) && info->dwTypeData && !(r.flags&(MFT_SEPARATOR|MFT_OWNERDRAW))) r.text=info->dwTypeData;
    if (sub) {
        r.sub=sub;
        r.flags|=MF_POPUP;
        lookup(sub)->parent=m;
    }
    p=lookup(m);
    p->rows.insert(p->rows.begin()+ptrdiff_t(at),std::move(r));
    return TRUE;
}
BOOL InsertMenuW(HMENU m,UINT k,UINT f,UINT_PTR id,LPCWSTR text) {
    MENUITEMINFOW i{};
    i.cbSize=sizeof i;
    i.fMask=MIIM_FTYPE|MIIM_STATE|MIIM_ID|(f&MF_POPUP ? MIIM_SUBMENU : 0)|(text ? MIIM_STRING : 0);
    i.fType=f&~(state|MF_POPUP|MF_BYPOSITION);
    i.fState=f&state;
    i.wID=UINT(id);
    i.hSubMenu=f&MF_POPUP ? HMENU(id) : nullptr;
    i.dwTypeData=const_cast<LPWSTR>(text);
    return InsertMenuItemW(m,k,(f&MF_BYPOSITION)!=0,&i);
}
BOOL ModifyMenuW(HMENU m,UINT k,UINT f,UINT_PTR id,LPCWSTR text) {
    auto r=findItem(m,k,f);
    if (!r || (f&MF_POPUP)) return FALSE;
    r->flags=f&~UINT(MF_BYPOSITION);
    r->id=UINT(id);
    r->text=text ? text : L"";
    return TRUE;
}
int GetMenuStringW(HMENU m,UINT k,LPWSTR to,int room,UINT f) {
    auto r=findItem(m,k,f);
    if (!r) return 0;
    if (!to || room<=0) return int(r->text.size());
    lstrcpynW(to,r->text.c_str(),room);
    return lstrlenW(to);
}
UINT GetMenuDefaultItem(HMENU,UINT,UINT) { return UINT(-1); }
BOOL SetMenuDefaultItem(HMENU,UINT,UINT) { missing("SetMenuDefaultItem"); return TRUE; }
namespace {
void fillMenu(HMENU m,Reader &r,bool more) { // the rows of one level
    for (bool last=false;!last && !r.done();) {
        Item i;
        bool popup;
        if (more) {
            r.align();
            i.flags=r.dword();
            i.flags|=r.dword()&state;
            i.id=r.dword();
            const auto res=r.word();
            i.text=r.text();
            popup=res&1;
            last=res&0x80;
            if (popup) { r.align(); r.dword(); }
        } else {
            i.flags=r.word();
            popup=i.flags&MF_POPUP;
            last=i.flags&0x80; // MF_END
            i.flags&=~0x80u;
            if (!popup) i.id=r.word();
            i.text=r.text();
            if (!popup && !i.id && i.text.empty()) i.flags|=MF_SEPARATOR;
        }
        if (popup) {
            i.sub=CreatePopupMenu();
            i.flags|=MF_POPUP;
            fillMenu(i.sub,r,more);
            lookup(i.sub)->parent=m;
        }
        lookup(m)->rows.push_back(std::move(i));
    }
}
}
HMENU LoadMenuW(HINSTANCE from,LPCWSTR name) {
    auto x=resource(from,name,RT_MENU);
    if (!x) return nullptr;
    Reader r(*x);
    const auto version=r.word(),skip=r.word();
    if (version>1) return nullptr;
    r.p+=std::min<ptrdiff_t>(ptrdiff_t(skip),r.end-r.p);
    auto m=CreateMenu();
    fillMenu(m,r,version==1);
    return m;
}
