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
// DirectInput 8 (CowKit 0.38.09): the keyboard from YOURS' own keys, joysticks and gamepads from /dev/input/event*, which
// the user must be allowed to read (systemd's logind sees to that on most desktops; on others the group "input").
// Xbox's hat and sticks as Windows shows them: X Y, RX RY, the triggers as Z and RZ, the hat as a POV.
#include "../core/state.h"
#include <cstring>
#include <dinput.h>
#ifdef __linux__
#include <cerrno>
#include <dirent.h>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>
#endif
const DIDATAFORMAT c_dfDIKeyboard{sizeof(DIDATAFORMAT), 16, 2, 256, 256, nullptr};
const DIDATAFORMAT c_dfDIJoystick{sizeof(DIDATAFORMAT), 16, 1, sizeof(DIJOYSTATE), 44, nullptr};
const DIDATAFORMAT c_dfDIJoystick2{sizeof(DIDATAFORMAT), 16, 1, sizeof(DIJOYSTATE2), 164, nullptr};
namespace yours {
namespace {
struct Counted {
    ULONG count = 1;
};
#define Y_COM(Self, Id) \
    HRESULT QueryInterface(REFIID i, void **p) override { \
        if (!p) \
            return E_POINTER; \
        *p = nullptr; \
        if (i != IID_IUnknown && i != Id) \
            return E_NOINTERFACE; \
        ++count; \
        *p = static_cast<Self *>(this); \
        return S_OK; \
    } \
    ULONG AddRef() override { return ++count; } \
    ULONG Release() override { \
        const auto left = --count; \
        if (!left) \
            delete this; \
        return left; \
    }
DEFINE_GUID(IID_IDirectInputDevice8W_, 0x54d41081, 0xdc15, 0x4833, 0xa4, 0x1b, 0x74, 0x8f, 0x73, 0xa3, 0x81, 0x79);
void name(WCHAR (&to)[260], const std::wstring &s) { lstrcpynW(to, s.c_str(), 260); }
bool deadZone(REFGUID g) { return uintptr_t(&g) == 5; }
bool range(REFGUID g) { return uintptr_t(&g) == 4; }
struct Keyboard final : Counted, IDirectInputDevice8W {
    HWND window{};
    DWORD level = DISCL_FOREGROUND | DISCL_NONEXCLUSIVE;
    bool acquired{};
    virtual ~Keyboard() = default;
    Y_COM(Keyboard, IID_IDirectInputDevice8W_)
    bool front() const { return !(level & DISCL_FOREGROUND) || (active && (!window || active == GetAncestor(window, GA_ROOT))); }
    HRESULT GetCapabilities(DIDEVCAPS *c) override {
        const auto n = c ? c->dwSize : 0;
        if (!c)
            return E_POINTER;
        *c = {};
        c->dwSize = n;
        c->dwFlags = DIDC_ATTACHED;
        c->dwDevType = DI8DEVTYPE_KEYBOARD;
        c->dwButtons = 104;
        return DI_OK;
    }
    HRESULT EnumObjects(LPDIENUMDEVICEOBJECTSCALLBACKW f, LPVOID p, DWORD what) override {
        if (what != DIDFT_ALL && !(what & DIDFT_BUTTON))
            return DI_OK;
        for (UINT code = 1; code < 256; ++code) {
            auto s = scanName(code & 127, code > 127);
            if (!s)
                continue;
            DIDEVICEOBJECTINSTANCEW o{};
            o.dwSize = sizeof o;
            o.guidType = GUID_Key;
            o.dwOfs = code;
            o.dwType = DIDFT_PSHBUTTON | code << 8;
            name(o.tszName, s);
            if (!f(&o, p))
                break;
        }
        return DI_OK;
    }
    HRESULT GetProperty(REFGUID, DIPROPHEADER *) override { return DIERR_UNSUPPORTED; }
    HRESULT SetProperty(REFGUID, const DIPROPHEADER *) override { return DI_OK; }
    HRESULT Acquire() override {
        if (!front())
            return HRESULT(0x80070005u); // DIERR_OTHERAPPHASPRIO
        const bool was = std::exchange(acquired, true);
        return was ? HRESULT(1) : DI_OK;
    }
    HRESULT Unacquire() override { return std::exchange(acquired, false) ? DI_OK : HRESULT(1); }
    HRESULT Poll() override { return !acquired ? DIERR_NOTACQUIRED : HRESULT(1); }
    HRESULT GetDeviceState(DWORD n, LPVOID to) override {
        if (!to || n != 256)
            return DIERR_INVALIDPARAM;
        if (acquired && !front()) {
            acquired = false;
            return DIERR_INPUTLOST;
        }
        if (!acquired)
            return DIERR_NOTACQUIRED;
        std::memset(to, 0, n);
        for (UINT vk = 1; vk < 256; ++vk) {
            bool more;
            if ((vk >= VK_SHIFT && vk <= VK_MENU) || !keyIsDown(vk)) // the left and the right one have numbers of their own
                continue;
            if (auto scan = scanCode(vk, more))
                static_cast<BYTE *>(to)[scan | (more ? 128 : 0)] = 0x80;
        }
        return DI_OK;
    }
    HRESULT SetDataFormat(LPCDIDATAFORMAT f) override { return f == &c_dfDIKeyboard ? DI_OK : DIERR_INVALIDPARAM; }
    HRESULT SetCooperativeLevel(HWND h, DWORD how) override {
        window = h;
        level = how;
        return DI_OK;
    }
    HRESULT GetDeviceInfo(DIDEVICEINSTANCEW *d) override {
        if (!d)
            return E_POINTER;
        *d = {};
        d->dwSize = sizeof *d;
        d->guidInstance = d->guidProduct = GUID_SysKeyboard;
        d->dwDevType = DI8DEVTYPE_KEYBOARD;
        name(d->tszInstanceName, L"Keyboard");
        name(d->tszProductName, L"Keyboard");
        return DI_OK;
    }
};
#ifdef __linux__
struct Pad { // one that is there
    std::string path;
    DIDEVICEINSTANCEW info{};
};
bool has(const unsigned long *bits, int i) { return bits[size_t(i) / (8 * sizeof(long))] >> (size_t(i) % (8 * sizeof(long))) & 1; }
constexpr size_t longs(int n) { return size_t(n) / (8 * sizeof(long)) + 1; }
std::vector<Pad> pads() {
    std::vector<Pad> all;
    std::vector<std::string> names;
    if (auto d = ::opendir("/dev/input")) {
        while (auto e = ::readdir(d))
            if (!std::strncmp(e->d_name, "event", 5))
                names.push_back(e->d_name);
        ::closedir(d);
    }
    std::sort(names.begin(), names.end(), [](auto &a, auto &b) { return a.size() != b.size() ? a.size() < b.size() : a < b; });
    for (auto &n : names) {
        Pad p;
        p.path = "/dev/input/" + n;
        int fd = ::open(p.path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0)
            continue;
        unsigned long keys[longs(KEY_MAX)]{}, axes[longs(ABS_MAX)]{};
        ::ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys);
        ::ioctl(fd, EVIOCGBIT(EV_ABS, sizeof axes), axes);
        bool stick = has(axes, ABS_X) && has(axes, ABS_Y), buttons = false;
        for (int k = BTN_JOYSTICK; k < BTN_DIGI; ++k)
            buttons |= has(keys, k);
        for (int k = BTN_TRIGGER_HAPPY; k <= BTN_TRIGGER_HAPPY40; ++k)
            buttons |= has(keys, k);
        if (buttons && (stick || has(axes, ABS_HAT0X) || has(keys, BTN_DPAD_UP))) {
            input_id id{};
            char text[200]{}, place[200]{};
            ::ioctl(fd, EVIOCGID, &id);
            ::ioctl(fd, EVIOCGNAME(sizeof text - 1), text);
            ::ioctl(fd, EVIOCGPHYS(sizeof place - 1), place);
            auto &i = p.info;
            i.dwSize = sizeof i;
            // the product as Windows makes it: vendor and product numbers, "PIDVID"; the instance: also where it is plugged in
            i.guidProduct = {DWORD(id.product) << 16 | id.vendor, 0, 0, {0, 0, 'P', 'I', 'D', 'V', 'I', 'D'}};
            uint32_t hash = 2166136261u;
            for (auto s : {text, place})
                for (; *s; ++s)
                    hash = (hash ^ BYTE(*s)) * 16777619u;
            for (auto &x : all)
                hash += x.info.guidInstance.Data1 == hash;
            i.guidInstance = {hash, id.vendor, id.product, {0x59, 0x4f, 0x55, 0x52, 0x53, 0, 0, 1}};
            i.dwDevType = has(keys, BTN_GAMEPAD) ? DI8DEVTYPE_GAMEPAD : DI8DEVTYPE_JOYSTICK;
            name(i.tszProductName, wideName(*text ? text : "Joystick"));
            name(i.tszInstanceName, i.tszProductName);
            all.push_back(p);
        }
        ::close(fd);
    }
    return all;
}
struct Joystick final : Counted, IDirectInputDevice8W {
    struct Axis {
        int code;       // ABS_
        DWORD at;       // in DIJOYSTATE
        const GUID *type;
        const wchar_t *text;
        int lo, hi, value;
        LONG min = 0, max = 65535;
        DWORD dead = 0;
    };
    Pad pad;
    int fd;
    bool acquired{};
    std::vector<Axis> axes;
    std::vector<int> buttons; // BTN_, in order
    std::vector<bool> on;
    int hats = 0;
    int hat[4][2]{};
    bool dpad{}; // four buttons that are a hat on Windows
    DWORD size = sizeof(DIJOYSTATE);
    Joystick(const Pad &p, int f) : pad(p), fd(f) {
        unsigned long keys[longs(KEY_MAX)]{}, abs[longs(ABS_MAX)]{};
        ::ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys);
        ::ioctl(fd, EVIOCGBIT(EV_ABS, sizeof abs), abs);
        const bool gamepad = has(keys, BTN_GAMEPAD);
        struct Row { int code; DWORD at; const GUID *type; const wchar_t *text; };
        const Row plain[]{{ABS_X, 0, &GUID_XAxis, L"X Axis"}, {ABS_Y, 4, &GUID_YAxis, L"Y Axis"}, {ABS_Z, 8, &GUID_ZAxis, L"Z Axis"},
                          {ABS_RX, 12, &GUID_RxAxis, L"X Rotation"}, {ABS_RY, 16, &GUID_RyAxis, L"Y Rotation"}, {ABS_RZ, 20, &GUID_RzAxis, L"Z Rotation"},
                          {gamepad ? ABS_GAS : ABS_THROTTLE, 24, &GUID_Slider, L"Slider"}, {gamepad ? ABS_BRAKE : ABS_RUDDER, 28, &GUID_Slider, L"Slider"}};
        for (auto &r : plain)
            if (input_absinfo i{}; has(abs, r.code) && !::ioctl(fd, EVIOCGABS(unsigned(r.code)), &i) && i.maximum > i.minimum)
                axes.push_back({r.code, r.at, r.type, r.text, i.minimum, i.maximum, i.value});
        for (int k = 0; k < 4 && has(abs, ABS_HAT0X + 2 * k); ++k)
            hats = k + 1;
        dpad = !hats && has(keys, BTN_DPAD_UP);
        if (dpad)
            hats = 1;
        for (int k = BTN_JOYSTICK; k <= KEY_MAX && buttons.size() < 128; ++k)
            if (has(keys, k) && !(k >= BTN_DIGI && k < BTN_TRIGGER_HAPPY && !(k >= BTN_DPAD_UP && k <= BTN_DPAD_RIGHT)) && !(dpad && k >= BTN_DPAD_UP && k <= BTN_DPAD_RIGHT))
                buttons.push_back(k);
        on.assign(buttons.size(), false);
        now();
    }
    virtual ~Joystick() {
        if (fd >= 0)
            ::close(fd);
    }
    Y_COM(Joystick, IID_IDirectInputDevice8W_)
    void now() { // all of it, not only what changes
        unsigned long keys[longs(KEY_MAX)]{};
        ::ioctl(fd, EVIOCGKEY(sizeof keys), keys);
        for (size_t i = 0; i < buttons.size(); ++i)
            on[i] = has(keys, buttons[i]);
        input_absinfo a{};
        for (auto &x : axes)
            if (!::ioctl(fd, EVIOCGABS(unsigned(x.code)), &a))
                x.value = a.value;
        for (int k = 0; k < hats && !dpad; ++k)
            for (int j = 0; j < 2; ++j)
                if (!::ioctl(fd, EVIOCGABS(unsigned(ABS_HAT0X + 2 * k + j)), &a))
                    hat[k][j] = a.value;
        if (dpad) {
            hat[0][0] = has(keys, BTN_DPAD_RIGHT) - has(keys, BTN_DPAD_LEFT);
            hat[0][1] = has(keys, BTN_DPAD_DOWN) - has(keys, BTN_DPAD_UP);
        }
    }
    HRESULT read() {
        input_event e[64];
        bool news = false;
        for (;;) {
            auto n = ::read(fd, e, sizeof e);
            if (n < 0 && errno == EINTR)
                continue;
            if (n < 0 && errno != EAGAIN) { // unplugged
                acquired = false;
                return DIERR_INPUTLOST;
            }
            if (n <= 0)
                break;
            news = true;
        }
        if (news)
            now();
        return DI_OK;
    }
    HRESULT GetCapabilities(DIDEVCAPS *c) override {
        if (!c)
            return E_POINTER;
        const auto n = c->dwSize;
        *c = {};
        c->dwSize = n;
        c->dwFlags = DIDC_ATTACHED;
        c->dwDevType = pad.info.dwDevType;
        c->dwAxes = DWORD(axes.size());
        c->dwButtons = DWORD(buttons.size());
        c->dwPOVs = DWORD(hats);
        return DI_OK;
    }
    HRESULT EnumObjects(LPDIENUMDEVICEOBJECTSCALLBACKW f, LPVOID p, DWORD what) override {
        DWORD serial = 0;
        auto tell = [&](const GUID &g, DWORD at, DWORD type, const std::wstring &s) {
            if (what != DIDFT_ALL && !(what & type))
                return true;
            DIDEVICEOBJECTINSTANCEW o{};
            o.dwSize = sizeof o;
            o.guidType = g;
            o.dwOfs = at;
            o.dwType = type | serial++ << 8;
            name(o.tszName, s);
            return f(&o, p) != DIENUM_STOP;
        };
        for (auto &a : axes)
            if (!tell(*a.type, a.at, DIDFT_ABSAXIS, a.text))
                return DI_OK;
        serial = 0;
        for (size_t i = 0; i < buttons.size(); ++i)
            if (!tell(GUID_Button, DWORD(48 + i), DIDFT_PSHBUTTON, L"Button " + std::to_wstring(i)))
                return DI_OK;
        serial = 0;
        for (int i = 0; i < hats; ++i)
            if (!tell(GUID_POV, DWORD(32 + i * 4), DIDFT_POV, L"Hat Switch"))
                return DI_OK;
        return DI_OK;
    }
    template <class F> HRESULT each(const DIPROPHEADER *h, F f) {
        if (!h)
            return DIERR_INVALIDPARAM;
        bool any = false;
        for (size_t i = 0; i < axes.size(); ++i)
            if (h->dwHow == DIPH_DEVICE || (h->dwHow == DIPH_BYID && h->dwObj == (DIDFT_ABSAXIS | DWORD(i) << 8)) || (h->dwHow == DIPH_BYOFFSET && h->dwObj == axes[i].at)) {
                f(axes[i]);
                any = true;
            }
        return any ? DI_OK : DIERR_OBJECTNOTFOUND;
    }
    HRESULT GetProperty(REFGUID g, DIPROPHEADER *h) override {
        if (range(g))
            return each(h, [&](Axis &a) { reinterpret_cast<DIPROPRANGE *>(h)->lMin = a.min, reinterpret_cast<DIPROPRANGE *>(h)->lMax = a.max; });
        if (deadZone(g))
            return each(h, [&](Axis &a) { reinterpret_cast<DIPROPDWORD *>(h)->dwData = a.dead; });
        return DIERR_UNSUPPORTED;
    }
    HRESULT SetProperty(REFGUID g, const DIPROPHEADER *h) override {
        if (range(g))
            return each(h, [&](Axis &a) { a.min = reinterpret_cast<const DIPROPRANGE *>(h)->lMin, a.max = reinterpret_cast<const DIPROPRANGE *>(h)->lMax; });
        if (deadZone(g))
            return each(h, [&](Axis &a) { a.dead = std::min<DWORD>(10000, reinterpret_cast<const DIPROPDWORD *>(h)->dwData); });
        return DI_OK;
    }
    HRESULT Acquire() override {
        if (std::exchange(acquired, true))
            return HRESULT(1);
        const auto r = read();
        if (r == DI_OK)
            now();
        return r;
    }
    HRESULT Unacquire() override { return std::exchange(acquired, false) ? DI_OK : HRESULT(1); }
    HRESULT Poll() override { return acquired ? read() : DIERR_NOTACQUIRED; }
    HRESULT GetDeviceState(DWORD n, LPVOID to) override {
        if (!to || n != size)
            return DIERR_INVALIDPARAM;
        if (!acquired)
            return DIERR_NOTACQUIRED;
        if (auto r = read(); r != DI_OK)
            return r;
        std::memset(to, 0, n);
        auto s = static_cast<DIJOYSTATE2 *>(to); // the shorter one is its beginning, but for the buttons
        for (auto &x : axes) { // the dead zone in 1/100 % around the middle
            double v = 2.0 * (x.value - x.lo) / (x.hi - x.lo) - 1.0, dead = x.dead / 10000.0;
            v = std::abs(v) <= dead ? 0 : dead >= 1 ? 0 : (v - (v > 0 ? dead : -dead)) / (1 - dead);
            const LONG out = LONG((v + 1) / 2 * (double(x.max) - x.min) + x.min + (v ? 0.5 : 0));
            std::memcpy(static_cast<char *>(to) + x.at, &out, 4);
        }
        for (int k = 0; k < 4; ++k) {
            const int x = k < hats ? (hat[k][0] > 0) - (hat[k][0] < 0) : 0, y = k < hats ? (hat[k][1] > 0) - (hat[k][1] < 0) : 0;
            static const int around[3][3]{{31500, 0, 4500}, {27000, -1, 9000}, {22500, 18000, 13500}};
            s->rgdwPOV[k] = DWORD(around[y + 1][x + 1]);
        }
        const size_t most = size == sizeof(DIJOYSTATE) ? 32 : 128;
        for (size_t i = 0; i < on.size() && i < most; ++i)
            s->rgbButtons[i] = on[i] ? 0x80 : 0;
        return DI_OK;
    }
    HRESULT SetDataFormat(LPCDIDATAFORMAT f) override {
        if (f != &c_dfDIJoystick && f != &c_dfDIJoystick2)
            return DIERR_INVALIDPARAM;
        size = f->dwDataSize;
        return DI_OK;
    }
    HRESULT SetCooperativeLevel(HWND, DWORD) override { return DI_OK; }
    HRESULT GetDeviceInfo(DIDEVICEINSTANCEW *d) override {
        if (!d)
            return E_POINTER;
        *d = pad.info;
        return DI_OK;
    }
};
#endif
struct Input final : Counted, IDirectInput8W {
    virtual ~Input() = default;
    Y_COM(Input, IID_IDirectInput8W)
    HRESULT CreateDevice(REFGUID g, IDirectInputDevice8W **out, IUnknown *) override {
        if (!out)
            return E_POINTER;
        *out = nullptr;
        if (g == GUID_SysKeyboard) {
            *out = new Keyboard;
            return DI_OK;
        }
#ifdef __linux__
        for (auto &p : pads())
            if (p.info.guidInstance == g || p.info.guidProduct == g || g == GUID_Joystick) {
                int fd = ::open(p.path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
                if (fd < 0)
                    break;
                *out = new Joystick(p, fd);
                return DI_OK;
            }
#endif
        return DIERR_DEVICENOTREG;
    }
    HRESULT EnumDevices(DWORD kind, LPDIENUMDEVICESCALLBACKW f, LPVOID p, DWORD) override {
        if (!f)
            return DIERR_INVALIDPARAM;
        if (kind == DI8DEVCLASS_ALL || kind == DI8DEVCLASS_KEYBOARD) {
            DIDEVICEINSTANCEW d;
            Keyboard k;
            k.GetDeviceInfo(&d);
            if (f(&d, p) == DIENUM_STOP)
                return DI_OK;
        }
#ifdef __linux__
        if (kind == DI8DEVCLASS_ALL || kind == DI8DEVCLASS_GAMECTRL)
            for (auto &x : pads())
                if (f(&x.info, p) == DIENUM_STOP)
                    break;
#else
        if (kind == DI8DEVCLASS_GAMECTRL)
            missing("joysticks on this system");
#endif
        return DI_OK;
    }
    HRESULT GetDeviceStatus(REFGUID g) override {
        if (g == GUID_SysKeyboard)
            return DI_OK;
#ifdef __linux__
        for (auto &p : pads())
            if (p.info.guidInstance == g)
                return DI_OK;
#endif
        return HRESULT(1); // DI_NOTATTACHED
    }
};
} // namespace
} // namespace yours
HRESULT DirectInput8Create(HINSTANCE, DWORD version, REFIID i, LPVOID *out, LPUNKNOWN) {
    if (!out)
        return E_POINTER;
    *out = nullptr;
    if (version != 0x0800)
        return DIERR_OLDDIRECTINPUTVERSION;
    if (i != IID_IDirectInput8W) {
        yours::missing("IDirectInput8A");
        return E_NOINTERFACE;
    }
    *out = static_cast<IDirectInput8W *>(new yours::Input);
    return S_OK;
}
