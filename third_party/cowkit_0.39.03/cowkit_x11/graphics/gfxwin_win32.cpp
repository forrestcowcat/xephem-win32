/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11/graphics (0.37.35.08): the graphics options of Forrest Cowcat's Qt port of Consed
 * (performance display, HDR switch, shadows, anti-aliasing, vertical sync) for windows shown by
 * cowkit_x11 or by cowkit_motif's XPresenter. His design; no Consed code is used. No Qt, no X.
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
// gfxwin_win32.cpp -- see gfxwin_win32.h.  CowKit 0.37.35.08, requested by Forrest Cowcat.
// dxgi.dll, dwmapi.dll and user32's display configuration are found at run time: the program imports
// nothing more, and starts where they are not there.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#ifdef _WIN32
#include <dxgi1_6.h>
#endif   // 0.38.08, requested by Forrest Cowcat: on YOURS (cowkit_winapi) too, without DXGI: no HDR there yet

#include "gfxwin_win32.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <vector>

namespace cowkit::graphics {

namespace {

template <class F> F find(HMODULE m, const char* name)
{
    return m ? reinterpret_cast<F>(reinterpret_cast<void*>(GetProcAddress(m, name))) : nullptr;
}

#ifdef _WIN32
template <class T> void release(T*& p)
{
    if (p)
        p->Release();
    p = nullptr;
}

// ---- the display

// Windows 10 1709: how bright SDR white is on an HDR display (Settings > Display > HDR > SDR content brightness)
float sdrWhiteOf(const wchar_t* device)
{
    const HMODULE u = GetModuleHandleW(L"user32.dll");
    auto sizes = find<decltype(&GetDisplayConfigBufferSizes)>(u, "GetDisplayConfigBufferSizes");
    auto query = find<decltype(&QueryDisplayConfig)>(u, "QueryDisplayConfig");
    auto info = find<decltype(&DisplayConfigGetDeviceInfo)>(u, "DisplayConfigGetDeviceInfo");
    UINT32 np = 0, nm = 0;
    if (!sizes || !query || !info || sizes(QDC_ONLY_ACTIVE_PATHS, &np, &nm) != ERROR_SUCCESS || !np || !nm)
        return 1.0f;
    std::vector<DISPLAYCONFIG_PATH_INFO> paths(np);
    std::vector<DISPLAYCONFIG_MODE_INFO> modes(nm);
    if (query(QDC_ONLY_ACTIVE_PATHS, &np, paths.data(), &nm, modes.data(), nullptr) != ERROR_SUCCESS)
        return 1.0f;
    for (UINT32 i = 0; i < np; ++i) {
        DISPLAYCONFIG_SOURCE_DEVICE_NAME name = {};
        name.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME;
        name.header.size = sizeof name;
        name.header.adapterId = paths[i].sourceInfo.adapterId;
        name.header.id = paths[i].sourceInfo.id;
        if (info(&name.header) != ERROR_SUCCESS || lstrcmpiW(name.viewGdiDeviceName, device) != 0)
            continue;
        struct { DISPLAYCONFIG_DEVICE_INFO_HEADER header; ULONG level; } white = {};   // DISPLAYCONFIG_SDR_WHITE_LEVEL
        white.header.type = static_cast<DISPLAYCONFIG_DEVICE_INFO_TYPE>(11);
        white.header.size = sizeof white;
        white.header.adapterId = paths[i].targetInfo.adapterId;
        white.header.id = paths[i].targetInfo.id;
        if (info(&white.header) == ERROR_SUCCESS && white.level)
            return static_cast<float>(white.level) / 1000.0f;   // 1000: 80 nits
    }
    return 1.0f;
}
#endif

DisplayHdr ask([[maybe_unused]] HMONITOR here)
{
    DisplayHdr r;
    char test[64];
    const DWORD n = GetEnvironmentVariableA("COWKIT_GRAPHICS_TEST_HDR", test, sizeof test);
    if (n > 0 && n < sizeof test && std::sscanf(test, "%f,%f", &r.sdrWhite, &r.peak) == 2) {
        r.on = true;
        return r;
    }
#ifdef _WIN32
    static const HMODULE dll = LoadLibraryW(L"dxgi.dll");
    static const auto create = find<HRESULT(WINAPI*)(REFIID, void**)>(dll, "CreateDXGIFactory1");
    IDXGIFactory1* factory = nullptr;   // a new one each time: an old one does not see changes
    if (!create || FAILED(create(IID_PPV_ARGS(&factory))))
        return r;
    IDXGIAdapter1* adapter = nullptr;
    for (UINT a = 0; !r.on && SUCCEEDED(factory->EnumAdapters1(a, &adapter)); ++a) {
        IDXGIOutput* output = nullptr;
        for (UINT o = 0; !r.on && SUCCEEDED(adapter->EnumOutputs(o, &output)); ++o) {
            IDXGIOutput6* o6 = nullptr;
            DXGI_OUTPUT_DESC1 d;
            if (SUCCEEDED(output->QueryInterface(IID_PPV_ARGS(&o6))) && SUCCEEDED(o6->GetDesc1(&d)) && d.Monitor == here &&
                d.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020) {
                r.on = true;
                r.sdrWhite = sdrWhiteOf(d.DeviceName);
                r.peak = picturePeak(r.sdrWhite, d.MaxLuminance / 80.0f);   // 0.37.40.00: Nestopia's cap (gfxwin_win32.h)
            }
            release(o6);
            release(output);
        }
        release(adapter);
    }
    release(factory);
#endif
    return r;
}

// ---- a tick at every screen refresh: a thread that waits for the screen, so that the window's own
// thread never does

struct Ticker {
    CRITICAL_SECTION lock;
    HANDLE wake;
    std::map<HWND, bool> windows;   // true: its tick is still on the way
};

DWORD WINAPI ticking(void* p)
{
    Ticker* t = static_cast<Ticker*>(p);
    const auto flush = find<HRESULT(WINAPI*)()>(LoadLibraryW(L"dwmapi.dll"), "DwmFlush");
    for (;;) {
        std::vector<HWND> now;
        EnterCriticalSection(&t->lock);
        for (auto& w : t->windows)
            if (!w.second) {
                w.second = true;
                now.push_back(w.first);
            }
        const bool none = t->windows.empty();
        LeaveCriticalSection(&t->lock);
        for (HWND h : now)
            PostMessageW(h, tickMessage(), 0, 0);
        if (none) {
            WaitForSingleObject(t->wake, INFINITE);
            continue;
        }
        if (!options().vsync) {
            Sleep(now.empty() ? 1 : 0);
            continue;
        }
        LARGE_INTEGER f, a, b;
        QueryPerformanceFrequency(&f);
        QueryPerformanceCounter(&a);
        const bool ok = flush && SUCCEEDED(flush());   // returns when the screen has been composed
        QueryPerformanceCounter(&b);
        if (!ok || (b.QuadPart - a.QuadPart) * 1000 < f.QuadPart)   // no composition, or it does not wait (Wine)
            Sleep(16);
    }
}

Ticker& ticker()
{
    static Ticker* t = [] {   // never freed: its thread ends with the process
        Ticker* n = new Ticker;
        InitializeCriticalSection(&n->lock);
        n->wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        HANDLE th = CreateThread(nullptr, 0, ticking, n, 0, nullptr);
        if (th)
            CloseHandle(th);
        return n;
    }();
    return *t;
}

// ---- twice a second: a timer, which waits for everything else
const UINT_PTR kSlow = 0x47665831;

void CALLBACK slow(HWND h, UINT, UINT_PTR, DWORD) { SendMessageW(h, tickMessage(), 0, 0); }

// ---- the displays, asked by a thread of the system's
struct Known { DWORD when; DisplayHdr hdr; bool asking; };
struct Displays {
    CRITICAL_SECTION lock;
    std::map<HMONITOR, Known> known;
};
Displays& displays()
{
    static Displays* d = [] {   // never freed, as above
        Displays* n = new Displays;
        InitializeCriticalSection(&n->lock);
        return n;
    }();
    return *d;
}

DWORD WINAPI askAgain(void* p)
{
    const HMONITOR m = static_cast<HMONITOR>(p);
    const DisplayHdr r = ask(m);
    Displays& d = displays();
    EnterCriticalSection(&d.lock);
    d.known[m] = {GetTickCount(), r, false};
    LeaveCriticalSection(&d.lock);
    return 0;
}

const wchar_t kFloat[] = L"CowKitGraphicsFloat";

}  // namespace

DisplayHdr displayHdr(Hwnd h)
{
    const HMONITOR m = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST);
    Displays& d = displays();
    EnterCriticalSection(&d.lock);
    const auto i = d.known.find(m);
    const bool have = i != d.known.end();
    DisplayHdr r;
    bool again = false;
    if (have) {
        r = i->second.hdr;
        again = !i->second.asking && GetTickCount() - i->second.when >= 3000;
        i->second.asking = i->second.asking || again;
    }
    LeaveCriticalSection(&d.lock);
    if (!have) {   // the first time: the first picture is to be right
        r = ask(m);
        EnterCriticalSection(&d.lock);
        d.known[m] = {GetTickCount(), r, false};
        LeaveCriticalSection(&d.lock);
    } else if (again && !QueueUserWorkItem(askAgain, m, WT_EXECUTELONGFUNCTION))
        askAgain(m);
    return r;
}

// ---- the title bars (0.37.35.20)

static struct { bool given, dark; uint32_t caption, text; } titles;

void setTitleColors(bool dark, uint32_t caption, uint32_t text)
{
    titles = {true, dark, caption, text};
}

void titleBar(Hwnd h)
{
    typedef HRESULT(WINAPI * Fn)(HWND, DWORD, LPCVOID, DWORD);
    static const Fn f = find<Fn>(LoadLibraryW(L"dwmapi.dll"), "DwmSetWindowAttribute");
    if (!f || !titles.given || !h)
        return;
    const auto bgr = [](uint32_t c) { return COLORREF((c & 0xff) << 16 | (c & 0xff00) | (c >> 16 & 0xff)); };
    const BOOL dark = titles.dark;
    const COLORREF def = 0xffffffff;   // DWMWA_COLOR_DEFAULT
    const COLORREF cap = titles.dark ? bgr(titles.caption) : def, txt = titles.dark ? bgr(titles.text) : def;
    (void)f(h, 20, &dark, sizeof dark);   // DWMWA_USE_IMMERSIVE_DARK_MODE; before Windows 10 2004 it says no
    (void)f(h, 35, &cap, sizeof cap);     // DWMWA_CAPTION_COLOR, _TEXT_COLOR: Windows 11
    (void)f(h, 36, &txt, sizeof txt);
    if (IsWindowVisible(h)) {             // Windows 10 paints it anew only when the window becomes active or not
        const BOOL active = GetForegroundWindow() == h;
        DefWindowProcW(h, WM_NCACTIVATE, !active, 0);
        DefWindowProcW(h, WM_NCACTIVATE, active, 0);
    }
}

std::string whyNoHdr(bool capable, const std::string& api, const DisplayHdr& d)
{
    const std::string me = productName();
    if (!capable && d.on && (api.find("Direct3D 11") != std::string::npos || api.find("Direct3D 12") != std::string::npos))
        return "This display is in HDR, but Windows or the graphics driver did not take an HDR picture from " + me + " (it needs "
               "Windows 10 1703 or newer).";
    if (!capable && d.on)
        return "HDR works with Direct3D 11 and 12. " + me + " is drawing with " + api + " now (Graphics Settings > Graphics API).";
    if (!d.on)
        return "HDR is not turned on for this display, so " + me + " cannot use it. Turn on Settings > System > Display > "
               "\"Use HDR\" in Windows, or move the window to an HDR display.";
    return "HDR is available here.";
}

unsigned tickMessage()
{
    static const UINT m = RegisterWindowMessageW(L"CowKitGraphicsTick");
    return m;
}

void tick(Hwnd h, Tick how)
{
    const bool on = how == Tick::Refresh;
    if (how == Tick::Slow)
        SetTimer(h, kSlow, 500, slow);
    else if (IsWindow(h))
        KillTimer(h, kSlow);
    Ticker& t = ticker();
    EnterCriticalSection(&t.lock);
    if (on)
        t.windows.emplace(h, false);
    else
        t.windows.erase(h);
    LeaveCriticalSection(&t.lock);
    if (on)
        SetEvent(t.wake);
}

void tickTaken(Hwnd h)
{
    Ticker& t = ticker();
    EnterCriticalSection(&t.lock);
    const auto i = t.windows.find(h);
    if (i != t.windows.end())
        i->second = false;
    LeaveCriticalSection(&t.lock);
}

// ---------------------------------------------------------------------------
// WindowGraphics
// ---------------------------------------------------------------------------

WindowGraphics::WindowGraphics(Hwnd h) : hwnd_(h) {}

WindowGraphics::~WindowGraphics()
{
    if (ticking_ != Tick::Off)
        tick(hwnd_, Tick::Off);
}

// the views told how they are shown; hdr_; true: one of them has something to lay over its picture
bool WindowGraphics::ask(const std::vector<Placed>& views, const std::string& api, bool capable)
{
    bool any = false, wanted = false;
    if (options().hdrSwitch && !views.empty())
        display_ = displayHdr(hwnd_);
    else
        display_ = DisplayHdr();
    for (const Placed& p : views) {
        p.view->setSize(p.at.w, p.at.h);
        p.view->setApi(api);
        p.view->setHdrState(capable && display_.on, whyNoHdr(capable, api, display_));
        any = any || p.view->visible();
        wanted = wanted || p.view->hdrOn();
    }
    hdr_ = display_;
    hdr_.on = wanted;
    return any;
}

bool WindowGraphics::prepareDrawn(const std::vector<Placed>& views, const std::vector<const Scene*>& scenes, const std::string& api,
                                  bool capable, bool covered, const uint32_t* px, int w, int h, int stride, const Rect* dirty, int n,
                                  GpuFrame& f)
{
    for (size_t i = 0; i < views.size(); ++i)
        if (i >= scenes.size() || !scenes[i] || !scenes[i]->ok())
            return false;
    ask(views, api, capable);
    const Rect whole = {0, 0, w, h};
    if (!gpuFrame(views, scenes, hdr_.on, covered ? &whole : nullptr, f))
        return false;
    if (!drawn_)
        n = -1;                                      // the card has another picture
    drawn_ = true;
    composed_ = false;
    bare_ = covered || n < 0;
    if (covered)
        pixels_ = nullptr;
    else {                                           // (HDR: its top bytes, too)
        pixels_ = composer_.compose(px, w, h, stride, dirty, n, {}, hdr_.on);
        bare_ = false;
    }
    return true;
}

bool WindowGraphics::prepare(const std::vector<Placed>& views, const std::string& api, bool capable, const uint32_t* px, int w,
                             int h, int stride, const Rect* dirty, int n)
{
    const bool any = ask(views, api, capable), wanted = hdr_.on;
    if (drawn_) {
        drawn_ = composed_ = false;
        composer_.reset();
    }
    bare_ = false;
    if (!any && !wanted) {
        if (composed_)
            composer_.reset();
        composed_ = false;
        return false;
    }
    pixels_ = composer_.compose(px, w, h, stride, dirty, composed_ ? n : -1, views, hdr_.on);
    composed_ = true;
    return true;
}

void WindowGraphics::presented(const std::vector<Placed>& views, bool drawn)
{
    Tick run = Tick::Off;
    for (const Placed& p : views)
        if (p.view->visible()) {
            p.view->frame(drawn);
            run = std::max(run, p.view->running() ? Tick::Refresh : p.view->ticking() ? Tick::Slow : Tick::Off);
        }
    if (!IsWindowVisible(hwnd_))
        run = Tick::Off;
    if (run != ticking_) {
        ticking_ = run;
        tick(hwnd_, run);
    }
}

// ---------------------------------------------------------------------------
// FloatWindow
// ---------------------------------------------------------------------------

struct FloatWindow::Impl {
    View* view;
    FloatWindow* me = nullptr;
    HWND hwnd = nullptr;
    int w = 0, h = 0;
    DWORD drawn = 0;
    POINT grab = {0, 0};
    bool dragging = false, hover = false, arrow = false, tracking = false;

    void size()
    {
        const Image& im = view->floatImage();
        if (im.w == w && im.h == h)
            return;
        RECT r;
        GetWindowRect(hwnd, &r);
        const int right = w ? r.right : r.left + im.w;   // its right edge stays
        w = im.w;
        h = im.h;
        SetWindowPos(hwnd, nullptr, right - w, r.top, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    void paint()
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        const Image& im = view->floatImage();
        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof bi.bmiHeader;
        bi.bmiHeader.biWidth = im.w;
        bi.bmiHeader.biHeight = -im.h;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        if (im.w > 0)
            SetDIBitsToDevice(dc, 0, 0, static_cast<DWORD>(im.w), static_cast<DWORD>(im.h), 0, 0, 0, static_cast<UINT>(im.h),
                              im.px.data(), &bi, DIB_RGB_COLORS);
        EndPaint(hwnd, &ps);
        drawn = GetTickCount();
    }
    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM wp, LPARAM lp)
    {
        if (m == WM_NCCREATE)
            SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams));
        Impl* d = reinterpret_cast<Impl*>(GetWindowLongPtrW(h, GWLP_USERDATA));
        if (!d)
            return DefWindowProcW(h, m, wp, lp);
        const int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        switch (m) {
        case WM_PAINT:
            d->paint();
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
            if (d->view->onFloatArrow(x, y)) {
                d->view->narrowOrWiden();
                return 0;
            }
            if (m == WM_LBUTTONDBLCLK) {
                d->view->floatOrDock();   // (this window goes)
                return 0;
            }
            d->grab = {x, y};
            d->dragging = true;
            SetCapture(h);
            return 0;
        case WM_LBUTTONUP:
            d->dragging = false;
            ReleaseCapture();
            return 0;
        case WM_RBUTTONDOWN: {
            POINT p = {x, y};
            ClientToScreen(h, &p);
            if (d->me->onMenu)
                d->me->onMenu(p.x, p.y);
            else if (menuHook())
                menuHook()(*d->view, p.x, p.y);
            return 0;
        }
        case WM_MOUSEMOVE:
            if (d->dragging) {
                RECT r;
                GetWindowRect(h, &r);
                SetWindowPos(h, nullptr, r.left + x - d->grab.x, r.top + y - d->grab.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                return 0;
            }
            if (!d->tracking) {
                TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, h, 0};
                d->tracking = TrackMouseEvent(&t) != 0;
            }
            if (d->hover != d->view->onFloatTriangle(x, y)) {
                d->hover = !d->hover;
                d->view->setFloatHover(d->hover);
                InvalidateRect(h, nullptr, FALSE);
            }
            if (d->arrow != d->view->onFloatArrow(x, y)) {
                d->arrow = !d->arrow;
                d->view->setFloatArrow(d->arrow);
                InvalidateRect(h, nullptr, FALSE);
            }
            return 0;
        case WM_MOUSELEAVE:
            d->tracking = false;
            if (d->arrow) {
                d->arrow = false;
                d->view->setFloatArrow(false);
                InvalidateRect(h, nullptr, FALSE);
            }
            if (d->hover) {
                d->hover = false;
                d->view->setFloatHover(false);
                InvalidateRect(h, nullptr, FALSE);
            }
            return 0;
        default:
            return DefWindowProcW(h, m, wp, lp);
        }
    }
};

static RECT rectOf(HWND h)
{
    RECT r = {0, 0, 0, 0};
    GetWindowRect(h, &r);
    return r;
}

FloatWindow::FloatWindow(View& v, Hwnd owner) : FloatWindow(v, owner, rectOf(owner).left + 24, rectOf(owner).top + 24) {}

FloatWindow::FloatWindow(View& v, Hwnd owner, int x, int y) : d(new Impl)
{
    const HINSTANCE inst = GetModuleHandleW(nullptr);
    WNDCLASSW wc = {};
    if (!GetClassInfoW(inst, kFloat, &wc)) {
        wc = WNDCLASSW{};
        wc.style = CS_DBLCLKS;
        wc.lpfnWndProc = Impl::proc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_ARROW));
        wc.lpszClassName = kFloat;
        RegisterClassW(&wc);
    }
    d->view = &v;
    d->me = this;
    const HWND top = GetAncestor(owner, GA_ROOT);
    d->hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kFloat, L"Performance", WS_POPUP, x, y, 10, 10,
                              top, nullptr, inst, d.get());
    if (d->hwnd) {
        d->size();
        ShowWindow(d->hwnd, SW_SHOWNOACTIVATE);
    }
}

FloatWindow::~FloatWindow()
{
    if (d->hwnd) {
        SetWindowLongPtrW(d->hwnd, GWLP_USERDATA, 0);
        // its owner may have taken it along already
        if (IsWindow(d->hwnd))
            DestroyWindow(d->hwnd);
    }
}

void FloatWindow::refresh()
{
    if (d->hwnd && IsWindow(d->hwnd) && (d->view->running() || GetTickCount() - d->drawn >= 250)) {
        d->size();
        InvalidateRect(d->hwnd, nullptr, FALSE);
        if (!IsWindowVisible(d->hwnd))
            ShowWindow(d->hwnd, SW_SHOWNOACTIVATE);
    }
}

void FloatWindow::hide()
{
    if (d->hwnd && IsWindow(d->hwnd))
        ShowWindow(d->hwnd, SW_HIDE);
}

// ---------------------------------------------------------------------------
// text
// ---------------------------------------------------------------------------

namespace {

class WindowsText : public TextPainter {
public:
    int ascent(bool b) override { return metrics(b).tmAscent; }
    int height(bool b) override { return metrics(b).tmHeight; }
    int width(const std::string& s, bool b) override
    {
        SIZE z = {0, 0};
        use(b);
        GetTextExtentPoint32A(dc, s.c_str(), static_cast<int>(s.size()), &z);
        return z.cx;
    }
    void draw(std::vector<uint8_t>& mask, int w, int h, int x, int y, const std::string& s, bool b) override
    {
        const int tw = width(s, b) + 4, th = height(b), top = y - ascent(b);
        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof bi.bmiHeader;
        bi.bmiHeader.biWidth = tw;
        bi.bmiHeader.biHeight = -th;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        void* bits = nullptr;
        HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!bm)
            return;
        const HGDIOBJ old = SelectObject(dc, bm);
        SetTextColor(dc, RGB(255, 255, 255));   // white on black: the gray is the coverage
        SetBkMode(dc, TRANSPARENT);
        TextOutA(dc, 2, 0, s.c_str(), static_cast<int>(s.size()));
        GdiFlush();
        const uint32_t* p = static_cast<const uint32_t*>(bits);
        for (int j = 0; j < th; ++j)
            for (int i = 0; i < tw; ++i) {
                const int mx = x + i - 2, my = top + j;
                if (mx >= 0 && my >= 0 && mx < w && my < h) {
                    uint8_t& m = mask[static_cast<size_t>(my) * static_cast<size_t>(w) + static_cast<size_t>(mx)];
                    m = std::max(m, static_cast<uint8_t>((p[j * tw + i] >> 8) & 255));
                }
            }
        SelectObject(dc, old);
        DeleteObject(bm);
    }

private:
    HDC dc = nullptr;
    HFONT fonts[2] = {nullptr, nullptr};
    void use(bool b)
    {
        if (!dc)
            dc = CreateCompatibleDC(nullptr);
        if (!fonts[b]) {
            NONCLIENTMETRICSW nm = {};
            nm.cbSize = sizeof nm;
            SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof nm, &nm, 0);
            nm.lfMessageFont.lfQuality = ANTIALIASED_QUALITY;
            if (b)
                nm.lfMessageFont.lfWeight = FW_BOLD;
            fonts[b] = CreateFontIndirectW(&nm.lfMessageFont);
        }
        SelectObject(dc, fonts[b]);
    }
    TEXTMETRICW metrics(bool b)
    {
        TEXTMETRICW tm = {};
        use(b);
        GetTextMetricsW(dc, &tm);
        return tm;
    }
};

}  // namespace

TextPainter& windowsTextPainter()
{
    static WindowsText t;
    return t;
}

void connectView(View& v, Hwnd h, std::unique_ptr<FloatWindow>& slot, std::function<Rect()> at, double scale)
{
    v.onFloat = [&v, h, &slot](bool on) {
        slot.reset();
        if (on)
            slot.reset(new FloatWindow(v, h));
    };
    v.onMenu = [&v, h, at, scale](int x, int y) {
        const Rect r = at();
        POINT p = {static_cast<LONG>((r.x + x) * scale), static_cast<LONG>((r.y + y) * scale)};
        ClientToScreen(h, &p);
        if (menuHook())
            menuHook()(v, p.x, p.y);
    };
}

}  // namespace cowkit::graphics
