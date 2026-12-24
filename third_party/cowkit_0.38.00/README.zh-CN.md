# CowKit（猫包）0.38.00

[English](README.md) · 中文

![CowKit](docs/logo/svg/cowkit_logo.svg)

猫包收的是**别的界面库和系统有、而你手上这套没有的东西**，用 C++17 写成，MIT 许可。它全名叫 Cowcat SDK，简称 CowKit，作者 Forrest Cowcat。

这些代码都来自真实的移植：把 JUCE、Motif、Win32 的老程序搬到 Qt 6、Windows、Linux 和安卓时，缺什么就补什么。用过它的程序有 Vital（JUCE → Qt 6）、Consed（Motif → Qt、Win32、安卓）、Nestopia（Win32 → Qt 6）和 XEphem（Motif → 原生 Win32）。名字照原来的框架，所以搬过来的代码调用处基本不用改。

## 我该看哪一层

| 你想做的事 | 看这里 |
|---|---|
| 把 JUCE 程序搬到 Qt 6 | [cowkit_juce](#cowkit_juce) |
| 把 Motif / X11 程序原样编成 Windows 程序，不装 X server | [cowkit_x11](#cowkit_x11) 加 [cowkit_posix](#cowkit_posix) |
| 把 Motif 程序改写成原生 Win32 界面或 Qt 界面 | [cowkit_motif](#cowkit_motif) |
| 把 Win32 程序不改源码搬到 Linux 和安卓 | [cowkit_winapi（YOURS）](#cowkit_winapiyours)，**还没做完** |
| 把 Qt Widgets 程序搬到安卓 | [cowkit_originals/android](#安卓) |
| 把内存里的画面用显卡送上窗口，不要 Qt | [win32rhi](#win32rhi) |
| 给 Qt 程序加主题、性能显示、HDR、打包脚本 | [cowkit_originals](#cowkit_originals) |
| 让新编译器和新 Qt 编的程序在 Windows XP 上启动 | [cowkit_win32](#cowkit_win32) |

每一层单独一个 CMake 开关，用哪层开哪层。文件名带 `_qt` 的要 Qt，不带的不要。

## 里面有什么，能干什么

### cowkit_juce
JUCE 有、Qt 没有的，命名空间 `cowkit::juce`，照 JUCE 6.0.5 的行为做，和 JUCE 对照测过。

**只要 C++ 标准库的**（库 `cowkit_juce`，音频线程里也能用）：
- MIDI：`MidiMessage`、`MidiBuffer`、`MidiKeyboardState`、RPN / NRPN 识别、MPE 分区。
- 音频：`AudioBuffer`，多声道采样，可以自己分配，也可以引用宿主的声道指针。
- 其他：`ListenerList`、自然排序 `compareNatural`（"track 2" 排在 "track 10" 前面）、VST3 状态的读写和参数编号。

**要 Qt 6 的**（库 `cowkit_juce_qt`）：
- 控件：`Slider`（旋钮、推子、速度模式）、`Button`、`ToggleButton`、`TextButton`、`ShapeButton`、`HyperlinkButton`、`ComboBox`、`Label`、`ScrollBar`、`Viewport`、`CallOutBox`、右下拖角和窗口尺寸约束。
- 外观：`LookAndFeel`、`LookAndFeel_V4`、颜色 ID 和颜色运算。
- 画图：路径函数、带箭头的描边、`GlyphArrangement` 排字、`DropShadow`、SVG 转轮廓。
- 输入：组合键、按键查询、滚轮、无边界拖动、文件拖放。
- 工具：zip 读写、文件函数、网络下载、字符串和数字互转。

**声卡和 MIDI 设备**（库 `cowkit_juce_audio_devices`）：`AudioDeviceManager`、`MidiInput` 和声卡设置界面，底下是随包带的 RtAudio 6.0.1 和 RtMidi 6.0.0。

它不是整个 JUCE，只有移植时用到的类和函数。

### cowkit_originals
Forrest Cowcat 自己设计的零件，命名空间 `cowkit::originals`，大多要 Qt。

| 文件夹 | 能干什么 |
|---|---|
| `theme/` | Classic 和 Glass 两个主题，运行时切换；Cowcat Blue 配色；界面字体开关 |
| `window/` | Windows 11 的圆角、Mica、深色标题栏；Windows 7 的毛玻璃、任务栏进度、跳转列表（要 Qt 5）；判断窗口是不是真的看得见；整个窗口接受文件拖放 |
| `rhi/` | 性能显示（图形 API、FPS、1% low、GPU 占用）；HDR 窗口和开关；着色器缓存；画面上贴图；让不是 Qt 的程序用 Qt 的 QRhi 出图（`QrhiPresenter_qt`） |
| `rhi_qt5/` | 给 Qt 5.15 补一个 `QRhiWidget`，要先打菲猫包的 Qt 5.15.2 补丁 |
| `input/` | 控件不上屏、自己用显卡画界面时，把鼠标键盘交给那些控件；从 Windows 的键盘消息和 raw input 读按键 |
| `settings/` | 程序的设置存哪里；便携模式 |
| `app/` | 日志文件、崩溃报告（Windows）、放在用户目录里的程序数据 |
| `dialog/` | Windows 自己的选色框；按对话框单位（DLU）排版 |
| `win32res/` | 读只有资源的 Windows DLL（对话框、菜单、字符串），任何系统都能读，不运行里面的代码 |
| `process/` | 从 Windows 程序里运行 WSL 的命令；让程序优先用 CPU 的大核 |
| `audio/`、`midi/`、`dj/` | 拍子检测、WASAPI 放音、DJ 控制器的 MIDI、CDJ 样子的速度面板 |
| `slots/` | 广告位和音乐位控件（要 Qt Multimedia） |
| `deploy/` | 打包脚本：Linux 出文件夹、`.tar.gz`、`.deb`；Windows 出文件夹、zip、安装包。设置都在一个 `deploy.conf` 里 |

#### 安卓
`cowkit_originals/android/` 补 Qt Widgets 程序上安卓缺的东西：
- 一个桌面，给每个窗口加上标题栏和边框，可以拖动、叠放、切换。
- 触摸当鼠标：直接触摸和触摸板两种模式，长按是右键，双指是滚轮，另有中键。
- 缩放和界面大小、屏幕上的控制台、壁纸。
- 运行 APK 里自带的命令行程序，请求存储权限，把文件选择器给的地址换成真实路径。

用法和例子见 [cowkit_originals/android/README.md](cowkit_originals/android/README.md)。

### cowkit_motif
Motif、Xt、Xlib 有的东西，命名空间 `cowkit::motif`，分两半。

- **给 Qt 程序的**（库 `cowkit_motif`）：`XmDrawingArea`、`XmForm`、`XmScrollBar`、`XmScrolledWindow`、X 的颜色名、`GXxor` 画法、9x15 和 7x13B 位图字体，以及让 Motif 的函数签名原样编过的类型名。
- **给原生 Win32 程序的**（不要 Qt，开关 `COWKIT_MOTIF_CORE`）：
  - `cowkit_motif_core`：读 X 资源文件，按 Xrm 的先后规则查。
  - `cowkit_motif_xcanvas`：在内存里照 X 服务器的像素规则画图。
  - `cowkit_motif_xm`：画图区、刻度条、滚动窗口、分隔条、图片按钮、命名管道 FIFO、PostScript 页，以及整个 Win32 程序的浅色、深色、Glass 主题。

XEphem 的 Win32 版用的就是第二半。

### cowkit_x11
**不要 X server 的 libX11。** Motif / Xt / Xlib 程序不改源码，重新编译、链接它，就成了普通的桌面程序。窗口、画图、输入、剪贴板都由它接到本机系统上，画图按 X 服务器的像素规则算。

- 窗口后端有两种：`QT`（Qt 6）和 `WIN32`（只在 Windows，可以完全不带 Qt）。
- 出图：QT 后端用 QRhi 或 QPainter；WIN32 后端用 Win32RHI 或 GDI。显卡不行时自动退回后一种。
- `graphics/` 给 Motif 和 Win32 程序共用：性能显示、HDR、抗锯齿，还能让显卡直接画线和形状（MSAA）。
- 顶层窗口可以选成 `QWidget`（`COWKIT_X11_QT_WINDOWS=WIDGET`），为的是放进安卓桌面。

要自备一份 libX11 源码树，用 `COWKIT_X11_LIBX11_DIR` 指过去；Motif 和 Xt 也由程序自己带。用不到的 X 扩展没有做，SHAPE 只有空壳。

### cowkit_posix
Unix 程序搬到 Windows 时缺的 POSIX。
- `prelude/`：给 MSVC 和 MinGW-w64 补 `unistd.h`、`dirent.h`、`pthread.h`、`regex.h`、`pwd.h` 等头文件和实现，包括文件、进程、信号、文件锁和线程。
- `msvc/`：较小的一份，只补几个头文件和宏。
- `stdio/`、`process/`：统一换行、结束一个进程和它所有的子进程。
- `bionic/`：安卓的 C 库缺的 `<sys/timeb.h>`。

### cowkit_win32
- `xpthunk/`：Windows XP 没有的 Win32 函数，MSVC 版 161 个。链接进去以后，Qt 5.15 或 6.12 的程序在 XP 上不会因为缺函数而起不来；新系统上仍然用系统自己的函数。
- `versionhelpers_sp`：启动时检查最低 Service Pack，不够就弹框退出。
- `shlobj_qt`：经典的文件夹选择框。

### cowkit_winapi（YOURS）
**YOURS = Your Old USER32, Recompiled from Source。** 目标是用 Win32 API 写的程序不改源码，重新编译就能在 Linux 和安卓上跑。它是源码级的：提供自己的 `windows.h` 和函数实现，不运行 exe，也不是模拟器。

XEphem 的原生 Win32 版要靠它搬到安卓和 Linux。**现在还不行**，API 正在一批一批补。

| 部分 | 状态 |
|---|---|
| 类型、头文件 | 有 |
| 窗口、消息循环、定时器、焦点、鼠标、键盘 | 有，只支持一个界面线程 |
| GDI：线、形状、画笔画刷、区域裁剪、位图、`BitBlt`、文字 | 有，画在 32 位内存里 |
| Qt 6 平台层（Linux、安卓，安卓用上面那个桌面） | 有 |
| xcb 平台层（Linux，完全不要 Qt；Vulkan 或 XPutImage 出图） | 有 |
| 按钮、编辑框、列表、组合框等控件 | **还没有** |
| 菜单、对话框、快捷键表、消息框 | **还没有** |
| 剪贴板、文件选择框、打印 | **还没有** |
| 滚动条、光标、图标、多显示器查询 | **还没有** |
| 文件、线程、事件、命名管道等 kernel32 函数 | **还没有**，只有 `Sleep`、`GetTickCount` 等几个 |

现在一共有一百个出头的 Win32 函数。xcb 那层另外还缺中文输入法和字体替补。

不要 Qt，在 Ubuntu 上试一下：
```sh
sudo apt install build-essential cmake ninja-build libxcb1-dev libfreetype-dev libfontconfig-dev libvulkan1
cmake -S cowkit_winapi -B build_yours -G Ninja -DYOURS_PLATFORM=xcb
cmake --build build_yours
./build_yours/hellowin
```
`hellowin` 是一份纯 Win32 源码，开两个能打字、能点的窗口。安卓的编译脚本是 `cowkit_winapi/tests/run_android.sh`。细节见 [cowkit_winapi/README.md](cowkit_winapi/README.md)。

### win32rhi
把内存里的一张 32 位图送上窗口的显卡层，**不要 Qt，也不要 X**。只要包含一个头文件 `win32rhi.h`。

| 系统 | 图形 API |
|---|---|
| Windows | Direct3D 11、12、9，OpenGL 4.6 到 2.1，Vulkan，OpenGL ES 3.x |
| Linux | Vulkan（X 窗口） |
| macOS | Metal（试验） |

- 只上传改过的那一块。显卡用不了时它会告诉你原因，程序自己退回 GDI。
- 垂直同步可以开关。
- HDR 有两种做法：`setHdr()` 用于 Direct3D 11 和 12，`Look` 用于 Direct3D 11。`Look` 还带 FXAA。
- Direct3D 11 上可以交一批三角形，由显卡带 MSAA 画出来。
- `win32rhi/qt/` 是给 Qt 5 / Qt 6 程序用的可选适配层。

它可以单独用：`add_subdirectory(cowkit_0.38.00/win32rhi)`，链接 `CowKit::Win32RHI`。

## 怎么用

把整个文件夹放进你的项目，在 CMake（3.21 以上）里打开要的层：
```cmake
set(COWKIT_QT ON CACHE BOOL "" FORCE)          # 要 cowkit_juce_qt 时
set(COWKIT_ORIGINALS ON CACHE BOOL "" FORCE)   # 要 cowkit_originals 时
add_subdirectory(third_party/cowkit_0.38.00)
target_link_libraries(my_audio PRIVATE cowkit_juce)
target_link_libraries(my_gui   PRIVATE cowkit_juce_qt cowkit_originals)
```
```cpp
#include <cowkit_juce/juce_core/text/NaturalStringCompare.h>
#include <cowkit_juce/juce_gui_basics/widgets/Slider_qt.h>

cowkit::juce::compareNatural( U"track 2", U"track 10" );   // 小于 0
```

常用开关（作为子目录用时，除了 `COWKIT_JUCE` 都默认关）：

| 开关 | 库 | 要什么 |
|---|---|---|
| `COWKIT_JUCE` | `cowkit_juce` | 只要标准库 |
| `COWKIT_QT` | `cowkit_juce_qt` | Qt 6 |
| `COWKIT_JUCE_AUDIO_DEVICES` | `cowkit_juce_audio_devices` | 上一项；Linux 还要 ALSA 开发包 |
| `COWKIT_ORIGINALS` | `cowkit_originals` | Qt 6；一部分能用 Qt 5 |
| `COWKIT_MOTIF` | `cowkit_motif` | Qt 6 或 Qt 5 |
| `COWKIT_MOTIF_CORE` | `cowkit_motif_core`、`_xcanvas`、`_xm` | 不要 Qt；后两个要 `COWKIT_X11_LIBX11_DIR` |
| `COWKIT_POSIX`、`COWKIT_POSIX_PRELUDE` | `cowkit_posix`、`cowkit_posix_prelude` | 不要 Qt；prelude 只在 Windows |
| `COWKIT_WIN32` | `cowkit_win32_qt` | Windows 和 Qt |
| `COWKIT_WIN32_XPTHUNK` | `cowkit_win32_xpthunk` | MinGW-w64 或 MSVC，不要 Qt |
| `COWKIT_X11` | `cowkit_x11` | `COWKIT_X11_LIBX11_DIR`；QT 后端要 Qt 6 |
| `COWKIT_WINAPI` | `cowkit_winapi` | 只给 Windows 以外的系统；Qt 6，或 xcb |

用哪个 Qt：在 Windows 上用的是 Qt 6.12。用 Qt 6.8 时，`cowkit_originals` 里的 `WidgetTreeInput_qt.cpp` 编不过，`cowkit_juce` 有两个测试文件也编不过；别的库没有这个问题。

全部开关、每个类的说明、和原框架不一样的地方，都在 [docs/DETAILS.md](docs/DETAILS.md)。

## 测到什么程度

- **真的 Windows**：猫包随 XEphem 用 MSVC 和 Qt 6.12 编过、跑过（libX11、Win32 主题、Direct3D 11 出图）；JUCE 层和 originals 随 Vital 测过。
- **Linux**：0.38.00 的默认各层用 Qt 6.8 编过（上面说的那几处临时改了），0 警告，测试通过，例外写在 TESTS.md 里。YOURS 的两个平台层测试全过；WSL 上开过 `hellowin` 的窗口。
- **没有测过**：YOURS 在真手机上，YOURS 和真 Windows 的逐项对照，xpthunk 在真的 XP 上（只对照过 XP SP3 的导出表，一个不缺），真的 HDR 显示器，Mac 实机上的 Metal。

每个版本测了什么、没测什么，见 [TESTS.md](TESTS.md)。改动记录见 [CHANGES.md](CHANGES.md)。

## 许可

MIT，见 [LICENSE](LICENSE)。例外有三样，各带自己的许可：X.Org 的颜色名表；X 的 misc-fixed 字体的字形（公有领域）；`cowkit_x11/fonts` 里 B&H 的 LucidaTypewriter 和 Adobe 的 Helvetica、Times、Symbol 点阵字体，见那里的 NOTICE.txt。`cowkit_x11/core/mi` 来自 X.Org 服务器，见那里的 NOTICE.txt；`third_party/` 里的 RtAudio 和 RtMidi 用它们自己的许可。

从 Qt 源码改来的代码只能用 LGPL / GPL，不在这里，在另一个包 **not_cowkit（菲猫包）** 里。

猫包和 JUCE、Qt、Motif、X.Org、微软以及上面提到的程序的原作者没有隶属关系。
