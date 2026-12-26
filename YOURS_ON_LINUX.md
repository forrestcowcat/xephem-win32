# XEphem 的 Win32 界面在 Linux 上（交接，2026-12-25，requested by Forrest Cowcat）

GUI/win32 原样的源码，USER32、GDI32 换成 CowKit 0.39.03 的 cowkit_winapi（YOURS，菲猫包那条线的"旧 USER32 重编"）。没有 Qt，没有 Wine，没有 Motif。

## 编（Ubuntu 24.04 / WSL）
    sudo apt install -y build-essential cmake pkg-config git libssl-dev libxcb1-dev libfreetype-dev libfontconfig-dev zenity xdg-utils binutils-mingw-w64-x86-64
    cmake -S . -B build-yours -DXEPHEM_GUI=WIN32 -DYOURS_PLATFORM=xcb -DCMAKE_BUILD_TYPE=Release
    cmake --build build-yours --target xephem -j4 2>&1 | tee build-yours.log
    ./build-yours/xephem
Windows 和 Motif 的编法没变，只是 third_party 里的 CowKit 从 0.38.00 换成 0.39.03。

打包给别人（.tar.gz 和 .deb，在 dist/ 里）：

    sudo apt install -y dpkg-dev
    bash third_party/cowkit_0.39.03/cowkit_winapi/deploy/deploy_yours.sh

## XEphem 动了哪 8 个文件（底子是 496d2a1）
- CMakeLists.txt：XEPHEM_GUI=WIN32 不再只准 Windows；非 Windows 时先加 cowkit_winapi（XEPHEM_YOURS）；XEPHEM_DRAW 那边只能 GDI。
- GUI/win32/win32.cmake：XEPHEM_YOURS 时连 CowKit::WinApiMain、CowKit::WinApi，xephem.rc 用 cowkit_winapi_rc 编（窗口图标 72）。
- GUI/xephem/winopen.*、finddata.*：XEPHEM_YOURS 时也编；ShellExecuteW，UTF-8 路径，没有注册表。
- cowkit/cowkit.cmake、cowkit/prelude.cmake：CowKit 版本号。

## 测过的（Linux，Xvfb，openbox；没有真机）
- View 9 个、Tools 8 个、Data 5 个窗口，Fonts、Colors、Save，都有画面；拖天图、滚轮缩放、右键菜单、提示、输入框、退出确认。带 ASan+UBSan 点过一遍，只有 X 老代码 mizerarc.c 报负数左移（原来就有）。
- 同一棵树 MinGW 编 Windows 版：0 警告，Wine 9 上主窗口正常。
## 没测过的
WSLg、真桌面、VcXsrv、安卓、MSVC、下载（https）、INDI、FIFO、保存对话框、QT 后端（-DYOURS_PLATFORM=qt）编 XEphem、用 Qt 的 Motif 版配 0.39.03。ctest 和不带 Qt 的 Motif 版 2026-12-26 补测了，见 TESTS.md 末尾。
## 还没有的（NOT PORTED YET）
- 走 Vulkan：现在是 GDI 画（HUD 写着 GDI）。
- 打印：会说没有打印机。HDR。
- 帮助、提示里还写着 "Windows" 的字样。"Choose browser" 按钮字比框宽。
## 0.38.10 起新增（跟 Nestopia 1.40 用同一份猫包）
窗口图标；固定大小的窗口不再能最大化；没有 zenity 也能打开、保存；菜单条放不下会折行。这一版重编过，0 警告，看过主窗口、Data Table、Sun，别的窗口没重看。

## 规矩
CowKit 的毛病报给主线（Consed 那个对话）统一改、统一编号；XEphem 这条线自己要先改就用 0.39.03.01–.49。

## 0.38.16 起
WSL 里打开链接、帮助页用 Windows 的浏览器（设了 BROWSER 就用它）。Forrest 2026-12-25 在 WSLg 上跑过 0.38.10 的：主窗口、About、Sky View、右键菜单正常；Play Endless Sun 用 Windows 的浏览器打开了（22:03）。0.39.03 只是把猫包两条线合到一起，这部分没变。同一晚又过了：Moon View、Sky View、菜单、帮助手册用 Windows 的 Chrome 打开、Sky FITS 的 Browse...。
