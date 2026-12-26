> 这是 0.38.00 以前的主 README，内容保留，只改了链接和下载文件夹的路径：每个类、每个开关、和原框架不一样的地方都在这里。入门先看 [README.zh-CN.md](../README.zh-CN.md)。
>
> The former main README, with only its links and the download folder's path changed, mostly in Chinese. Start with [README.md](../README.md).

# CowKit — the Cowcat SDK（猫包）0.39.03

![CowKit](logo/svg/cowkit_logo.svg)

可选 [Qt 5 / Qt 6 → Win32RHI 适配层](../win32rhi/qt/README.md) 使用公开 API。独立构建开关 COWKIT_WIN32RHI_QT 默认关闭。

Win32RHI 0.37.35.00 快速测试和运行日志位置见 [win32rhi/README.md](../win32rhi/README.md)。0.37.38.00：Win32RHI 的 Direct3D 11 有了 Look（HDR、FXAA），同一个 README 的开头。0.37.39.00：XEphem 那条线（0.37.35.01 – .20：cowkit_motif 不要 Qt 的一半、cowkit_x11/graphics、显卡直画）并进来了，见 CHANGES.md。0.37.40.00：Nestopia 那条线（xpthunk 给 Qt Multimedia 的函数、cowkit_originals 的十几样、Win32RHI 的垂直同步和 OpenGL 2.1、WasapiSink）并进来了。

**Cowcat SDK, short CowKit** (Forrest Cowcat, 2026-12-18: "还是cowcat sdk 这样吧 简称cowkit"; part of
Beetmatics).  Family: CowKit X11 (cowkit_x11/), CowKit Motif, CowKit JUCE, CowKit POSIX, CowKit Win32,
CowKit Win32RHI (win32rhi/: a Qt-free presenting layer for Windows -- Direct3D 11, 12 and 9 implemented, GDI fallback;
OpenGL Core 4.6 to 3.3 implemented, Vulkan and OpenGL ES 3.x presentation added, macOS Metal experimental; Win32's counterpart of Qt's QRhi); not_cowkit (菲猫包) is the separately managed companion code.

**Cowcat SDK (CowKit, CK)** — the pieces other GUI toolkits have and Qt doesn't, written from scratch in C++17.

Collected while porting real applications to Qt 6 (the first one: Vital, from JUCE). Each layer keeps the original toolkit's names, so ported code keeps its call sites; each class is tested against the original's behaviour. MIT licensed. Not affiliated with JUCE (Raw Material Software) or with any other toolkit named here; the names are used only so that ported code keeps its call sites, and no code of those toolkits is used.

**猫包 CowKit**：别的界面库有、Qt 没有的东西，用 C++17 从头实现。都是移植真实软件时攒下来的，只收移植里真用到、Qt 又确实没有的；名字照原框架，行为和原框架对照测过。Forrest Cowcat 的库，MIT 许可（见 LICENSE）。

**菲猫包 not_cowkit**（2026-12-02 起，Forrest Cowcat）：从 Qt 自己的源码改出来的代码只能用 LGPL / GPL，不放猫包（MIT），放在另一个库 not_cowkit（菲猫包，`LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only`，和 Qt 一样）。移植里碰到 Qt 派生的东西都进菲猫包；猫包里的都是从头写的。

## 目录（0.16.0 起按来源分）
```
cowkit_0.39.03/
  cowkit_juce/                  JUCE 有、Qt 没有的（cowkit::juce），子目录照 JUCE 的模块和文件夹
    juce_core/                    containers/ListenerList、files/FileFunctions_qt、misc/Result_qt、text/NaturalStringCompare、text/StringFunctions_qt、threads/Process_qt、zip/ZipFile_qt
    juce_events/                  messages/Basics_qt
    juce_audio_basics/            midi/、mpe/、buffers/
    juce_audio_plugin_client/     VST3/VST3WrapperState
    juce_graphics/                colour/、contexts/、effects/、fonts/、geometry/
    juce_gui_basics/              buttons/、components/、desktop/、drawables/、keyboard/、layout/、lookandfeel/、misc/、mouse/、widgets/、windows/
    tests/                        cowkit_juce_tests（tests/qt/：cowkit_juce_qt_tests）
  cowkit_originals/              Forrest Cowcat 自己的界面零件（cowkit::originals），子目录按用途
    theme/  settings/  rhi/  window/  input/  slots/  app/  process/（0.16.8：WslRunner）
                                  window/win7_qt（0.16.15：Windows 7 的毛玻璃、任务栏进度、跳转列表；只用 Qt 5）
    deploy/                       打包脚本（0.16.9）：deploy_linux.sh（文件夹、.tar.gz、.deb）、deploy_msvc.ps1 / .bat（文件夹、zip、安装包）、app.iss（Inno Setup）、deploy.conf.example
    tests/                        cowkit_originals_tests、consed_diff
  cowkit_motif/                 Motif、Xt、Xlib 有、Qt 没有的（cowkit::motif，0.16.3 在 Consed 那一支；主线 0.22.0 起），子目录照 Motif 自己的三个库
    Xm/                           DrawingA_qt、Form_qt、ScrollBar_qt、ScrolledW_qt（Motif 的 Xm/DrawingA.h 等）、
                                  MenuHelpWidget_qt、Protocols_qt、SameWidth_qt（0.16.4）
    Xt/                           xtTypes_qt（类型名）、Resources_qt（0.16.4）
    Xlib/                         x11ColorNames_qt（X11 的颜色名；表是 rgb.txt 的，带它自己的许可）、GC_qt、fixedFonts_qt 和 fonts/（0.16.4；字形是 X 的，公有领域）
    tests/                        cowkit_motif_tests、consed_diff/motif_consed_diff
  cowkit_posix/                 POSIX 有、Windows 没有的（cowkit::posix，0.16.6），只用 C / C++ 标准库和系统自己的 API
    msvc/                         msvcPosix.h、unistd.h、strings.h（MSVC 缺的 POSIX 头文件）
    stdio/                        textLine.h（"\r\n" 的行在哪个系统上都读成 "\n"）
    process/                      killListOfProcessesAndDescendants（Windows：结束进程和它所有的子进程）
    prelude/                      [0.37.37.00 起也支持 MinGW-w64（x64、i686）：MinGW 自己有的头文件交给它（#include_next），只补它没有的] 0.37.2：Consed 的 Motif 线（MSVC + CMake）用的 POSIX 补丁：include/cowkit_posix_prelude.h（强制 include）、
                                  include/ 里 MSVC 缺的 POSIX 头文件（unistd.h、dirent.h、pthread.h、regex.h、pwd.h……），src/ 三个实现
                                  （文件、Win32 进程 / 信号 / 文件锁、pthread）；MSVC 的 C4996 在这里给出安全的名字（strtok_s、_fsopen、
                                  sscanf_s……），不用 _CRT_SECURE_NO_WARNINGS。和 msvc/ 那份（Qt 线的 msvcPosix.h）是两套，以后合成一套
    tests/                        cowkit_posix_tests、consed_diff/posix_consed_diff
  cowkit_win32/                 Win32 API 有、Qt 没有的（cowkit::win32，0.16.8），只在 Windows 上编；文件名照 API 所在的 Windows SDK 头文件
    shlobj_qt                     经典的文件夹选择框（shlobj.h 的 SHBrowseForFolderW）
    xpthunk/                      0.16.15：Windows XP 没有的 Win32 函数，让新编译器 + 新 Qt 编的程序在 XP 上启动；不要 Qt
                                  0.16.15：45 个，MinGW-w64 / GNU ld，Qt 5.15 的 XP 版怎么编：build_qt515_xp.sh
                                  0.16.16：加了 Qt 6.12 要的 80 个（MinGW 125 个，MSVC 123 个），也能用 MSVC：msvc/（MASM 写的导入槽、build_msvc.bat）
                                  0.23.5 / 0.23.7：d3d12 的三个、Windows 8 的 CreateFile2 / CopyFile2（MSVC 128 个）
                                  0.23.8：bcrypt / ncrypt（CNG，XP 整个没有）14 个、GetLocaleInfoEx、CreateSymbolicLinkW（MSVC 144 个）
                                  0.23.10：pdh 的 PdhAddEnglishCounterW（MSVC 145 个）
    versionhelpers_sp             0.23.6：最低 Service Pack 检查（XP SP3、2003 / XP x64 SP2、Vista / 2008 SP2），做程序的入口点，不够就弹框退出；不要 Qt
    tests/                        cowkit_win32_tests（Windows）；versionhelpers_sp 的规则测试（各系统）和入口测试（Windows）
  cowkit_winapi/                0.37.45.00：YOURS（Your Old USER32, Recompiled from Source）：用 Win32 API 写的程序，不改源码，重新编译后
                                跑在 Qt 能到的地方（安卓在内）。Linux 上另有不要 Qt 的 xcb 后端（窗口、控件、菜单、对话框、GDI），
                                Nestopia 1.40 原版和 XEphem 靠它在 Linux 上跑。deploy/：打包。desk/：安卓桌面的接口，里面还没写。默认不编，
                                COWKIT_WINAPI=ON。见 cowkit_winapi/README.md
  cowkit_x11/                   0.37.2：libX11，不要 X server（不用 cowkit:: 命名空间：它本身就是 libX11 的 C 接口），从 Consed 的 Motif 线
                                  （tier 3b）搬来：Motif / Xt / Xlib 程序原样链接，窗口、画图、输入走一个后端
    include/                      cowkit_x11.h（自己的 C 函数：等事件、测试用的输入、剪贴板测试；0.37.5：CowkitX11SetTestHook，
                                  程序里的测试驱动从程序自己的事件循环里被叫到）
    core/                         X 的语义：窗口树、事件、grab、属性、选区 / 剪贴板桥、xraster（X 的像素规则）；backend.h（后端接口，不含 X、Qt 的头文件）；
                                  mi/（0.37.15 / 0.37.16：X 服务器的宽线、圆弧光栅化代码）；fonts.cpp + fontdata.inc + text.cpp（0.37.17：X 字体自己的位图，文字由 core 画）
    Xlib/  Xext/                  替换 libX11 里要跟 server 说话的那些文件，一个对一个，同名；Xext 只有 SHAPE 的空壳
    qt/                           后端：Qt 6。顶层窗口是 QWindow；出图两条路（0.37.7）：QRhi（rhipresent_qt.cpp，COWKIT_X11_RHI，
                                  编进去就优先用：Windows 默认 Direct3D 11，mac Metal，别处 OpenGL）∥ QPainter（QBackingStore，必有，
                                  RHI 起不来时用）。rhi/ 是着色器（GLSL 源 + 烤好的 .qsb，make_shaders.sh 重烤）
    win32/                        tier 3a（0.37.11 起）：Win32 窗口、输入、焦点、光标、剪贴板（backend_win32.cpp）；GDI 画图（draw_gdi.cpp，0.37.12 起；
                                  draw_gdi_only.cpp，0.37.17：不带 Qt）。以后：Win32RHI 出图，不行退回 GDI（3a）；Win32RHI 直接画（3d）
    tests/                        0.37.4：x3btest、xdifftest；0.37.14 xfilltest；0.37.17 xfonttest（+ xfont_ref/）（0.37.5：x3btest 多 2 项查测试钩子，共 57 项）（+ xdiff_ref/ 参考图、xdiff_make_reference.sh），从 Consed 的 Motif 树搬来
    cowkit_x11.cmake              0.37.4：猫包自己编 cowkit_x11（COWKIT_X11=ON）；libx11_reused.cmake：照原样编的 130 个 libX11 文件
  win32rhi/                     0.37.18：Win32RHI，猫包自己的 Windows 图形层（不带 Qt / X）：win32rhi.h 接口 + d3d11/（Direct3D 11 出图）+ d3d12/（0.37.19：Direct3D 12 出图）+ opengl/（OpenGL 3.3 Core）+ d3d9/（Direct3D 9，两者待 Windows 验收）；见 win32rhi/README.md
    fonts/                        X 的 misc-fixed 位图字体，ISO 8859-1 的 BDF（0.37.17；以前是 TTF），bdf2glyphs.py 转成 core/fontdata.inc（字形是 X 的，公有领域，见 fonts/NOTICE.txt）
    check_headers.cmake           每次编译查头文件规矩：core / Xlib / Xext 不含 Qt，qt/ 不含 X 头文件
                                  要和 libX11 里不跟 server 说话的那些原文件（MIT/X11 许可，打过补丁的放菲猫包）一起编：0.37.4 起猫包自己的
                                  CMake 编它，libX11 的源码树由用的程序给（COWKIT_X11_LIBX11_DIR；Consed：third_party/x11）
  tools/                        cowkit_test_windows.ps1（0.16.9：Windows 上一次解压、编、测、对数字）、文件头模板、qt_namespace_check.py、bdf2ttf.py、make_test_font.py、move_from_consed/
```
以后移植别的程序时，用到的层再建：`cowkit_vcl/`（SAP、CPRS）、`cowkit_gtk/`、`cowkit_cairo/`（Ardour）……，各自一个命名空间（`cowkit::motif` 等）和一个 CMake 开关。

### 命名规则（Forrest 2026-12-01 定）
- **层按原程序用的框架起名**：`cowkit_<框架>/`，命名空间 `cowkit::<框架>`，CMake 开关 `COWKIT_<框架>`。框架名用小写的通称：juce、motif、vcl（Delphi / C++ Builder）、win32、mfc（Visual C++ 的 MFC）、vb（Visual Basic 6 / 5）、gtk、cairo……。自己设计的、不来自哪个框架的放 `cowkit_originals/`。
- **不知道原程序用的什么框架时，看它的 exe / dll 依赖什么**（Dependencies 或 `dumpbin /dependents`）：MSVBVM60.DLL / MSVBVM50.DLL → `cowkit_vb`；MFC42.DLL 等 → `cowkit_mfc`；VCL 的 .bpl / rtl → `cowkit_vcl`；只有 USER32 / GDI32 → `cowkit_win32`。一个程序用了几种就建几层。
- **层里的子目录照原框架自己的分法**（JUCE 的模块、Motif 的 Xm / Xt / Xlib……），**类名、函数名就用原框架的名字，不改**（Forrest 2026-12-01："原版的名不变 拿纯C++ 实现 qt没有的东西"）：不加前缀、不加 `Qt` 之类的后缀，也不去掉原来的前缀（Motif 的 `XmDrawingArea` 就叫 `cowkit::motif::XmDrawingArea`，Xlib 的 `XSetFunction` 就叫 `cowkit::motif::XSetFunction`），命名空间把它和真的 Motif / X 分开；原框架里没有、移植时自己起的名字照原框架的样子起。文件名也照原框架的头文件名，要 Qt 的文件加 `_qt`。
- **层是用到了才建**：没有移植那种框架的程序之前不建空层（`cowkit_vb` 等真移植 VB 工程时再建）。
- **包里的东西要全**：能 MIT 的都放进来，哪个程序编、哪个版本编，就开自己要的开关直接用，用不到的放着；只在一个程序里有意义的留在那个程序里。

**文件名带 `_qt` 的要 Qt，不带的只用 C++ 标准库**（音频线程里能用，不用 Qt 的项目也能用）。每层编成两个库：`cowkit_juce`（不带 `_qt` 的）和 `cowkit_juce_qt`（带 `_qt` 的，`COWKIT_QT` 开着才编）。cowkit_originals 全要 Qt，是一个库。测试都用 QtTest。

## cowkit_juce：只用标准库的（库 `cowkit_juce`）
| 头文件 | 类 | 做什么 |
|---|---|---|
| `cowkit_juce/juce_audio_basics/midi/MidiMessage.h` | `cowkit::juce::MidiMessage` | 一条短 MIDI 消息（1–3 字节）。不支持 SysEx 和 meta 事件。0.4.0 加 controllerEvent、pitchWheel、channelPressureChange、aftertouchChange |
| `cowkit_juce/juce_audio_basics/midi/MidiBuffer.h` | `cowkit::juce::MidiBuffer`、`cowkit::juce::MidiMessageMetadata` | 一块音频里的消息，带采样位置，按时间排序。0.15.1：ensureSize 照 JUCE 按字节数；MidiMessageMetadata 的成员照 JUCE 有初始值 |
| `cowkit_juce/juce_audio_basics/midi/MidiKeyboardState.h` | `cowkit::juce::MidiKeyboardState` | 16 个通道上哪些键按着；界面上按的音符排队，音频线程取走并进 MIDI 流 |
| `cowkit_juce/juce_audio_basics/midi/MidiRPNDetector.h` | `cowkit::juce::MidiRPNDetector`、`cowkit::juce::MidiRPNMessage` | 从 CC 里认出 RPN / NRPN |
| `cowkit_juce/juce_audio_basics/mpe/MPEZoneLayout.h` | `cowkit::juce::MPEZoneLayout` | MPE 的 lower / upper 区 |
| `cowkit_juce/juce_audio_basics/buffers/AudioBuffer.h` | `cowkit::juce::AudioBuffer<T>`、`cowkit::juce::AudioSampleBuffer` | 多声道的音频采样；自己分配，或者引用别人（比如插件宿主）的声道指针。0.2.0 加。0.15.1：32 个声道以内的声道指针放在对象里面（JUCE 的 preallocatedChannelSpace），音频线程上包宿主的声道不分配内存；空指针、负数当 0 |
| `cowkit_juce/juce_core/text/NaturalStringCompare.h` | `cowkit::juce::compareNatural` | JUCE `String::compareNatural` 的排序（数字按数值比，"track 2" 在 "track 10" 前面）。参数是 UTF-32 字符串（`QString::toStdU32String()`）。0.2.0 加 |
| `cowkit_juce/juce_audio_plugin_client/VST3/VST3WrapperState.h`（0.8.0） | `hashCode`、`generateVSTParamIDForParam` / `ForIndex`、`getUUIDForVST2ID`、`createSafeChannel`、`createSafeNote`、`denormaliseToMidiValue`、`createVST2CompatibleState`、`loadVST2CompatibleState`、`setStateWithoutJucePrivateData` | JUCE 的 VST3 外壳替插件做的事：类 ID、参数 ID、MIDI 事件的几个小函数、存档的格式（VstW 头 + VST 2 bank + 插件自己的数据 + JUCE 的私有数据；读的时候也认 .vstpreset）。给直接写在 VST3 SDK 上、又要和自己的 JUCE 版兼容的插件用：宿主里用 JUCE 版存的工程和预设照样打开。不用 SDK 的类型 |
| `cowkit_juce/juce_core/containers/ListenerList.h`（0.12.0，只用标准库） | `cowkit::juce::ListenerList` | JUCE 的 ListenerList：后加的先调，调的时候名单能变，bail-out checker |

和 JUCE 6.0.5 不一样的地方（都是有意的，见 TESTS.md）：
- 只有用到的函数。
- `MPEZoneLayout` 收到 RPN 0（弯音范围）不改弯音范围。
- `MidiBuffer::clear(start, n)` 按说明删除范围内的事件；JUCE 6.0.5 在 start 不在第一个事件时删错（JUCE 的 bug）。
- 2 字节消息（program change、channel pressure）的第 3 个字节是 0；JUCE 里没有初始化。
- 通道号不在 1–16 的 noteOn / noteOff 直接忽略（这是 MidiKeyboardState 的；建消息的函数照 JUCE 把通道号夹到 1–16，0.4.0 起）。
- `AudioBuffer`：只有 Vital 用到的函数；`setSize` 总是重新分配并清零（JUCE 的 setSize 默认不清零，内容不确定）；没有 JUCE 的 "isClear" 优化标记。

## cowkit_juce：要 Qt 的（库 `cowkit_juce_qt`，0.5.0 起；0.15.2 以前叫 cowkit_gui）
| 头文件 | 函数 / 类 | 做什么 |
|---|---|---|
| `cowkit_juce/juce_graphics/geometry/PathFunctions_qt.h` | `addLineSegment`、`addEllipse`（0.14.0）、`addCentredArc`、`addArc`、`addPieSegment`、`addStar`、`createStrokeWithArrowheads`、`getBounds`、`getTransformToScaleToFit`；`addLonePoint`（0.19.0）；`addBubble`（0.23.0） | JUCE Path 上这些函数，用在 QPainterPath 上（第一个参数是路径）。addLonePoint 是 JUCE 的 startNewSubPath (p) 加 closeSubPath()：只有一个点的子路径，不画东西但算进大小（QPainterPath 会把单独的 moveTo 丢掉）。角度是弧度、从 12 点顺时针（JUCE 的规矩）；坐标照 JUCE 用 float 算，点和 JUCE 的一个不差。圆弧和 JUCE 一样是每 0.05 弧度一段的折线 |
| `cowkit_juce/juce_gui_basics/drawables/Drawable_qt.h` | `cowkit::juce::Drawable` | `createFromImageData` 读 SVG，`getOutlineAsPath` 给出里面所有形状合成的一条路径（QSvgRenderer 只能画、拿不到轮廓）。读法照 JUCE：有可见描边的形状给描边的轮廓；svg 的 viewBox 只在有 preserveAspectRatio 时才变换 |
| `cowkit_juce/juce_graphics/colour/ColourFunctions_qt.h`（0.6.0） | `overlaidWith`；`interpolatedWith`、`withMultipliedAlpha`（0.12.0）；`withAlpha`（0.13.0）；`darker`、`brighter`（0.17.0）；`withSaturation`、`getBrightness`、`getPerceivedBrightness`、`contrasting`（0.18.0） | JUCE Colour 的这些：叠加、两个颜色之间（先预乘、1/256 一步）、alpha 乘一个数、变暗变亮（JUCE 的 1 / (1 + amount)，截成 8 位，alpha 不变）、JUCE 的 HSB（不是 QColor 的 HSV：取整不同）、黑或白按比例叠上去；按 JUCE 的 8 位整数算法，结果和 JUCE 一位不差 |
| `cowkit_juce/juce_graphics/fonts/GlyphArrangement_qt.h`（0.7.0） | `GlyphArrangement`、`PositionedGlyph`、`drawText`、`drawFittedText`、`withPointHeight`、`getHeight`、`getStringWidth`（0.17.0：JUCE Font::getStringWidth，浮点宽度向上取整） 等 | JUCE 的文字排版：一行放不下先横向压缩（最多到 70%），再不行切掉加 "..."；多行时按 JUCE 的规则拆行、缩字；对齐用 Qt::Alignment。字形、字距来自 Qt（QRawFont，不 hint，按字体设计单位量），字体缺的字用 Qt 自己的后备字体。字号是 em 大小（逻辑像素，同 JUCE 的 withPointHeight） |
| `cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.h`（0.9.0） | `cowkit::juce::LookAndFeel`、`setLookAndFeel`、`getLookAndFeel`、`getOwnLookAndFeel`、`lookAndFeelChangedEvent` | JUCE 的 LookAndFeel 对象（颜色表、默认的那个）和控件怎么找适用于自己的那个（自己的，没有就外层的，再没有就默认的）；look-and-feel 变了时控件收到一个事件（JUCE 的 lookAndFeelChanged）。画法函数由程序自己的 look-and-feel 类声明 |
| `cowkit_juce/juce_graphics/contexts/GraphicsFunctions_qt.h`（0.13.0） | `fillRoundedRectangle`、`drawRoundedRectangle`、`drawRect`、`fillRect`、`fillPath`、`strokePath`；`fillEllipse`、`drawEllipse`、`expanded`、`reduced`、带连接和端头的 `strokePath`（0.14.0）；横竖分开的 `expanded` / `reduced`（0.18.0）；`fillAll`（0.19.0）；`fillCheckerBoard`（0.36.0） | JUCE Graphics 的这些画法：JUCE 的圆角、曲线照 JUCE 拆、斜接平头的描边、drawRect 的切法、负大小不画；一律平滑边缘。颜色或渐变作参数。0.18.0 起 fillPath 照路径自己的填充规则（JUCE 的 setUsingNonZeroWinding；以前一律非零）。fillAll 填裁剪区的外框（取整到整像素），没有裁剪时填整个画布，和 JUCE 对照 3000 例像素一样 |
| `cowkit_juce/juce_graphics/effects/DropShadow_qt.h`（0.13.0） | `cowkit::juce::DropShadow`、`blurSingleChannelImage` | JUCE 的 DropShadow::drawForPath：遮罩、JUCE 的三点平均糊、透过遮罩画颜色 |
| `cowkit_juce/juce_gui_basics/buttons/Button_qt.h`（0.12.0；TextButton 0.33.0） | `cowkit::juce::Button`、`cowkit::juce::ToggleButton`、`ToggleButton::LookAndFeelMethods`、`cowkit::juce::TextButton`、`TextButton::LookAndFeelMethods` | JUCE 的 Button / ToggleButton：三种状态、松开时点（或按下就点）、点了切换、单选组、setToggleState 和它的通知、消息的顺序（clicked、Listener、onClick；状态同样）、triggerClick、回车键、自动连发；鼠标回调用 JUCE 的名字。和 JUCE 6.0.5 对照 480 万项一样。不做命令、快捷键、Value、默认画法 |
| `cowkit_juce/juce_gui_basics/keyboard/ModifierKeys_qt.h`（0.12.0） | `cowkit::juce::ModifierKeys` | JUCE 的 ModifierKeys：键和鼠标键合在一个值里（isPopupMenu、isCommandDown …），从 Qt 的事件来；松开的事件里松开的那个键还算；`getCurrentModifiersRealtime`（0.30.0）：现在按着的键问系统（queryKeyboardModifiers），鼠标键 Windows 照 JUCE 问 GetAsyncKeyState、别处是最后一个事件留下的（Qt 问不了 X11 / Wayland） |
| `cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h`（0.12.0） | `findParentComponentOfClass`、`BailOutChecker`；`setAlwaysOnTop`、`isAlwaysOnTop`、`toFront`、`addChildComponent`、`addAndMakeVisible`（0.13.0）；`removeChildComponent`、`parentHierarchyChangedEvent`、`sendParentHierarchyChanged`（0.14.0）；`setInterceptsMouseClicks`（0.17.0）；`startWithEmptyBounds`（0.26.0）；`setBounds`（0.28.0）；`getLocalPoint`、`getLocalArea`（0.31.0） | JUCE Component 的这些：往外找某个类的控件（到窗口为止）；控件被删了没有；子控件"总在最上"的顺序、加子控件时保留它自己显不显示；放进 / 拿出父控件时告诉它和它里面所有的控件（JUCE 的 parentHierarchyChanged）；鼠标点不点得中它自己、它的子控件（(false, false) 整个透明；(false, true) 只有子控件点得中，用遮罩跟着子控件的位置和显示变；(true, false) NOT PORTED YET，当 (true, true)；(false, true) 套在 (false, true) 里也跟着变（0.31.0））；刚建出来时边界是空的、不调 resized（Qt 的控件一开始 640 × 480，没人给它边界时会盖住别的子控件；Button、Slider、ScrollBar、Viewport 建出来就调它，和 JUCE 对照 62,400 项一样）；setBounds 照 JUCE 马上调 moved / resized（藏着的控件 Qt 要等显示才发，这里当场发；负的宽高当 0），和 JUCE 对照 18,300 项一样；任两个控件之间换算点和框（不必是上下级：同一个窗口里经过窗口、不同窗口经过屏幕；空的当屏幕），和 JUCE 对照 120,000 对一样 |
| `cowkit_juce/juce_events/messages/Basics_qt.h`（0.12.0） | `NotificationType`、`roundToInt` | 原来在 Slider_qt.h 里 |
| `cowkit_juce/juce_gui_basics/widgets/Slider_qt.h`（0.10.0） | `cowkit::juce::Slider`、`NotificationType`、`roundToInt` | JUCE 的 Slider：值、范围、步长、skew，旋钮和推子的各种拖法、灵敏度、速度模式、双击 / Alt 点回默认值、滚轮、文字和值互转、通知（valueChanged、Listener、拖动开始 / 结束）。和 JUCE 6.0.5 对照 329 万项一样。0.14.0：JUCE 名字的鼠标回调（双击在松开之后）、虚的 resized、ColourIds、LookAndFeelMethods 和 JUCE 的 paint。不做文字框、数值气泡、右键菜单、IncDecButtons、两值 / 三值 |
| `cowkit_juce/juce_core/text/StringFunctions_qt.h`（0.14.0） | `stringFromDouble`、`getDoubleValue`；`toLowerCase`、`toUpperCase`（0.17.0）；`trim`（0.19.0）；`createStringFromData`、`fromUTF8`（0.25.0）；`addLines`（0.34.0）；`getIntValue`、`getFloatValue`（0.35.0） | JUCE 的 String(double)、String(double, 小数位)、String::getDoubleValue，C 区域设置；和 JUCE 对照 1200 万项一样。大小写照 JUCE（C 区域设置的 towlower / towupper）只改 ASCII 字母。trim 照 JUCE 只去掉两头的空格和 9–13（QString::trimmed 还去掉不换行空格等 Unicode 空白），和 JUCE 对照 26 万项一样。createStringFromData 照 JUCE 认 BOM、UTF-8（JUCE 的读法）、不然 Windows-1252；fromUTF8 照 JUCE 不检查就读 |
| `cowkit_juce/juce_gui_basics/layout/ScrollBar_qt.h`（0.15.0） | `cowkit::juce::ScrollBar`、`ScrollBar::Listener` | JUCE 的 ScrollBar（一个 QScrollBar）：范围是 double 的起点和长度（Qt 的是整数），setRangeLimits / setCurrentRange / setCurrentRangeStart 照 JUCE 的 Range 算法夹住；通知默认异步（handleUpdateNowIfNeeded 马上送，cancelPendingUpdate 取消，0.17.0）；滚轮照 JUCE（10 × delta、至少 1 步）；setAutoHide、用户的 setVisible 照 JUCE 两个一起决定显不显示。和 JUCE 6.0.5 对照 180 万项一样。不做按钮、颜色以外的画法 |
| `cowkit_juce/juce_gui_basics/layout/Viewport_qt.h`（0.15.0） | `cowkit::juce::Viewport` | JUCE 的 Viewport：看着的控件（可以交给它删）、setViewPosition 照 JUCE 夹住、visibleAreaChanged、竖横两个 cowkit::juce::ScrollBar（显不显示、厚度 8、位置）、滚轮照 JUCE（delta × 14 × 步长 16、至少 1 像素；Alt / Ctrl / Cmd 不滚）；看着的控件被挪动、改大小时跟着重算。和 JUCE 6.0.5 对照 315 万项一样。不做键盘、拖着滚 |
| `cowkit_juce/juce_gui_basics/misc/BubbleComponent_qt.h`（0.14.0） | `cowkit::juce::BubbleComponent` 的名字 | JUCE BubbleComponent 的 BubblePlacement 和 ColourIds（气泡本身不做） |
| `cowkit_juce/juce_gui_basics/mouse/MouseWheelDetails_qt.h`（0.14.0） | `cowkit::juce::MouseWheelDetails` | JUCE 的 MouseWheelDetails，从 QWheelEvent 照 JUCE 算 |
| `cowkit_juce/juce_gui_basics/mouse/MouseInputSource_qt.h`（0.21.0） | `cowkit::juce::MouseInputSource` | JUCE 鼠标源的无边界移动和光标：控件拖动时藏起光标，快到显示器可用区的边（缩 2 像素）时把光标放回控件中间、差的距离加到给控件的位置上，拖动不会在屏幕边上停住；松开时光标回到控件里。控件自己留一个，把按下、移动、松开的 Qt 事件交给它，它照 JUCE 的顺序把带偏移的事件给控件（新位置上的按下先给一个移动；同一个屏幕位置的移动不算）。光标照 JUCE：开着无边界时一律没有光标；hideCursor 到下一次移动为止。和 JUCE 6.0.5 的 MouseInputSourceInternal 对照 10 万个场景、212 万步一样 |
| `cowkit_juce/juce_gui_basics/mouse/FileDragAndDropTarget_qt.h`（0.24.0） | `cowkit::juce::FileDragAndDropTarget` | JUCE 的 FileDragAndDropTarget：从程序外面拖进来的文件。控件也派生它、开 acceptDrops，把拖放事件交给 handleFileDragEvent，就照 JUCE 收到 fileDragEnter（变成目标时，紧跟着同一位置的 fileDragMove）、fileDragMove、fileDragExit（离开）、放下时再一个 fileDragMove、之后异步的 filesDropped（没有 exit；控件删了就不给）。isInterestedInFileDrag 说不要就不接这次拖放。文件是系统写法的完整路径（Windows 用反斜杠）。和 JUCE 6.0.5 的 ComponentPeer 对照 2 万次拖放 0 不同 |
| `cowkit_juce/juce_gui_basics/windows/CallOutBox_qt.h`（0.23.0） | `cowkit::juce::CallOutBox`（`LookAndFeelMethods`） | JUCE 的 CallOutBox：带箭头指向一块区域的气泡，里面放一个控件。有父控件时是它的子控件；没有时自己一个窗口（无边框、透明、不进任务栏），放在那块区域所在显示器的可用区里。位置照 JUCE 的 updatePosition（四边里离得最近、放得下的一边），轮廓是 addBubble；内容改大小时跟着。launchAsynchronously：拥有内容、显示、模态，结束后删掉；程序不在前台时 200 ms 内收起。模态照 JUCE：点别处先算一次输入尝试，箱子收了才把这一下交给点到的控件（点在箭头指的区域上、或设了总是吃掉时不交，过 200 ms 才在之后收起）；别的鼠标、滚轮、键盘在模态时给不到别处（模态前按下的那一下的松开除外，同 JUCE）；从外面拖进来的文件照 JUCE：进入、移动照给，放下算一次输入尝试，箱子还在就吃掉（0.24.0）；Esc 一样。外观由 look-and-feel（也派生 LookAndFeelMethods 时）画，否则照 JUCE V4 的默认。和 JUCE 6.0.5 对照 8 万步、addBubble 20 万例一样 |
| `cowkit_juce/juce_gui_basics/desktop/Displays_qt.h`（0.23.0） | `getDisplayUserAreaForRect` | JUCE 的 Displays::getDisplayForRect (rect)->userArea：和矩形重叠最多的屏幕（一样多取后面的）的可用区 |
| `cowkit_juce/juce_gui_basics/layout/ComponentBoundsConstrainer_qt.h`（0.32.0） | `cowkit::juce::ComponentBoundsConstrainer` | JUCE 的 ComponentBoundsConstrainer：最小 / 最大宽高、宽高比、留在屏幕上的量；checkBounds 照 JUCE 算（拉哪条边、按旧形状保宽或保高），setBoundsForComponent 按父控件或屏幕可用区；resizeStart / resizeEnd / applyBoundsToComponent 可以改。和 JUCE 对照 400,000 次一样 |
| `cowkit_juce/juce_gui_basics/layout/ResizableCornerComponent_qt.h`（0.32.0） | `cowkit::juce::ResizableCornerComponent` | JUCE 的右下拖角：点中区照 JUCE 的三角（遮罩）、拖动经过约束、开始 / 结束告诉约束；画斜线 NOT PORTED YET |
| `cowkit_juce/juce_core/zip/ZipFile_qt.h`（0.29.0） | `cowkit::juce::ZipFile::Builder`（addFile、writeToStream）、`ZipFile::crc32`；读（0.30.0）：`ZipFile(QIODevice&)`、`getNumEntries`、`getEntry`（`ZipEntry`）、`uncompressTo`、`uncompressEntry`、`ZipFile::inflateRaw` | JUCE 的 ZipFile：写照 JUCE 6.0.5，逐字节一样（UTF-8 名字、raw deflate 用 Qt 的 zlib、JUCE 打包时间的办法——秒没除以 2、符号链接存目标路径），和 JUCE 对照 2,000 个 zip 0 不同。读照 JUCE 6.0.5（从后往前找结尾记录、偏移差 4 的照 JUCE 拿回来、DOS 时间按本地时间、链接条目做成链接、坏的 deflate 数据照 JUCE 的读法截到整块、链接目标照 JUCE 读文字的办法不超过写明的大小），inflate 自己写、照 zlib 1.2.3 拒收的规矩；一处不同：JUCE 6.1.6 修 CVE-2021-23520（Zip Slip）加的两个检查也做了——条目落到目标文件夹外面、或经过文件夹里的符号链接，就停下报错。和 JUCE 对照 9,000 个随机 zip（坏的、截断的、Zip Slip、链接；四个时区）0 不同，inflate 260 万条随机流 0 不同 |
| `cowkit_juce/juce_core/network/URL_qt.h`（0.25.0；DownloadTask 0.34.0） | `cowkit::juce::URL`、`URL::DownloadTask`、`downloadToFile` | 下到文件（0.34.0）照 JUCE 的 FallbackDownloadTask：先删再建目标、连不上不给任务、32 KB 一块、读前报进度、没读够算出错（状态码不算）、finished 在任务线程上，和 JUCE 对照 906 种情形 0 不同。JUCE 的 URL：文字原样留着，参数拆开、用时照 JUCE 重新拼；addEscapeChars / removeEscapeChars；readEntireTextStream（等着读完，状态码不管，内容照 createStringFromData；跳转照 JUCE 最多 5 次）。和 JUCE 6.0.5 对照 3000 万项纯函数、5,020 个网络场景 0 不同（不同的几条写在头文件里：https、204/304、请求头、代理、file:） |
| `cowkit_juce/juce_audio_devices/audio_io/AudioDeviceManager_qt.h`（0.35.0） | `AudioDeviceManager`、`AudioIODevice`、`AudioIODeviceCallback`、`AudioIODeviceType` | JUCE 6.0.5 的设备管理器，底下是 RtAudio（third_party/rtaudio-6.0.1）：Windows Audio、DirectSound、CoreAudio、ALSA、JACK（JUCE 的名字和顺序）；initialise、setAudioDeviceSetup、换类型、回调相加、测试音、MIDI 输入的开关和分发、变化消息照 JUCE，和 JUCE 对照 2,000 个场景 0 不同。不做 XML、MIDI 输出、CPU 负载、电平表 |
| `cowkit_juce/juce_audio_devices/midi_io/MidiDevices_qt.h`、`MidiMessageCollector.h`、`MidiInputCallback.h`（0.35.0） | `MidiInput`、`MidiDeviceInfo`、`MidiInputCallback`、`MidiMessageCollector` | MIDI 输入用 RtMidi（third_party/rtmidi-6.0.0；Linux ALSA、Windows MM、macOS CoreMIDI），名字 = 标识 = RtMidi 的端口名，收到时打时间戳；收集器照 JUCE（不要 Qt，音频线程用），和 JUCE 对照 0 不同 |
| `cowkit_juce/juce_audio_devices/sources/AudioSourcePlayer_qt.h`、`juce_audio_utils/gui/AudioAppComponent_qt.h`、`juce_audio_basics/sources/AudioSource.h`（0.35.0） | `AudioSourcePlayer`、`AudioAppComponent`、`AudioSource`、`AudioSourceChannelInfo` | JUCE 的，和 JUCE 对照 0 不同 |
| `cowkit_juce/juce_events/broadcasters/ChangeBroadcaster_qt.h`（0.35.0） | `ChangeBroadcaster`、`ChangeListener` | 发一次（有监听者时）、之后在 Qt 主线程上调一轮 |
| `cowkit_juce/juce_audio_utils/gui/AudioDeviceSelectorComponent_qt.h`（0.36.0） | `AudioDeviceSelectorComponent` | JUCE 6.0.5 的声卡设置界面（类型、设备、Test、声道、采样率、缓冲、MIDI 输入），和 JUCE 对照 2,000 个场景 0 不同；没有电平表、MIDI 输出 |
| `cowkit_juce/juce_gui_basics/widgets/ComboBox_qt.h`、`Label_qt.h`（0.36.0） | `ComboBox`、`Label` | ComboBox 在 QComboBox 上（JUCE 的 id、字、通知；弹出的是 Qt 的列表）；Label 照 JUCE 画、attachToComponent |
| `cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_V4_qt.h`（0.36.0） | `LookAndFeel_V4` | JUCE V4 画 TextButton、ToggleButton、ComboBox、Label，V4 深色方案的颜色；不是默认的 look-and-feel |
| `cowkit_juce/juce_gui_basics/misc/ColourIds_qt.h`（0.36.0） | `PopupMenu`、`ListBox`、`TextEditor` 的颜色 ID | 只有 ID |
| `cowkit_juce/juce_gui_basics/keyboard/KeyPress_qt.h`（0.35.0） | `KeyPress`、`KeyListener` | isKeyCurrentlyDown：Windows 照 JUCE 问系统，别处记程序收到的按键 |
| `cowkit_juce/juce_core/system/SystemStats.h`、`juce_core/time/Time.h`、`juce_core/maths/BigInteger.h`（0.35.0） | `SystemStats`、`Time`、`BigInteger` | 崩溃处理和调用栈（照 JUCE）、高精度毫秒计数、当一组位用的 BigInteger |
| `cowkit_juce/juce_core/memory/MemoryBlockFunctions_qt.h`（0.25.0） | `loadFromHexString` | JUCE MemoryBlock::loadFromHexString：从头读，所有字母都算数字（g = 16 … z = 35），别的跳过，最后半个字节丢掉（Qt 的 fromHex 从后读、只认 a-f） |
| `cowkit_juce/juce_core/threads/Process_qt.h`（0.23.0） | `isForegroundProcess` | JUCE 的 Process::isForegroundProcess：Windows 照 JUCE 看前台窗口属于不属于本进程（插件在宿主里时宿主的窗口也算）；别处用 Qt 的 applicationState |
| `cowkit_juce/juce_core/files/FileFunctions_qt.h`（0.17.0） | `TypesOfFileToFind`、`areFileNamesCaseSensitive`、`getFullPathName`、`isSameFile`、`getFileNameWithoutExtension`、`withFileExtension`（0.20.0）、`findChildFiles`、`getNumberOfChildFiles`、`matchesWildcard`、`revealToUser`；`deleteFile`、`deleteRecursively`（0.18.0）；`copyFileTo`、`hasWriteAccess`（0.27.0）；`moveFileTo`、`getCreationTime`、`createLegalFileName`、`appendText`、`replaceWithText`（0.28.0）；`getChildFile`、`getParentDirectory`、`isAChildOf`、`createDirectory`（0.30.0）；`create`、`loadFileAsString`、`readLines`（0.34.0） | JUCE File 的这些，用在 QFileInfo 上：完整路径照 JUCE 去掉 "." ".."（JUCE 自己的规矩）、统一分隔符、去掉结尾的分隔符；两个文件相同 = 完整路径相同（Windows、Mac 不分大小写，Linux 分）；找子文件照 JUCE 的 DirectoryIterator（通配符用 ';' ',' 分开，只有一个通配符又不往下找时交给系统、不分大小写，否则 JUCE 自己的匹配、Linux 分大小写；隐藏文件也算，除非 ignoreHiddenFiles；文件夹遇到就进去）；在文件管理器里显示（Windows 选中它；Linux 打开它或它所在的文件夹；macOS NOT PORTED YET）；删除照 JUCE（不存在算删了；文件夹先删里面的，隐藏的也删；链接本身删掉、不跟进去）；换扩展名照 JUCE（".hidden" 只剩新扩展名，新名字开头的 "./" "../" 照 JUCE 的 getChildFile）；复制照 JUCE（同一个文件直接算成；先删掉目标；Windows 用 CopyFile，Linux 读写到新文件 0644，读到的字节和原文件一样大才算成，不然删掉；写失败也算失败，这点不同于 JUCE；macOS 照 Linux，NOT PORTED YET）；能不能写照 JUCE（Windows 只看只读属性、文件夹都算能写；Linux / macOS 存在的看写权限、Linux 上 root 都能写，不存在的问它的文件夹）。和 JUCE 6.0.5 对照 192 万项一样；复制、能不能写另 25,900 项（root 和普通用户）一样；移动（先删目标，Windows、macOS 只改大小写时不删；Linux rename 不成就复制再删）、"建立时间"（Windows 真的建立时间，macOS 出生时间，Linux 是 st_ctime 整秒——JUCE 这样取的）、合法文件名（去掉 JUCE 那几个字符，超过 128 个字符截断、保留短扩展名，按整字符数）、写文本（UTF-8，"\n" 写成 "\r\n"；replaceWithText 先写同文件夹里的隐藏临时文件再换进去）另 641,520 项（root 和普通用户）一样；子文件照 JUCE 的 getChildFile（绝对的名字先去 ".."、合分隔符，再展开 "~" 和 "~用户"——没有这个用户时 JUCE 留着 "~用户/…" 这个不成路径的名字，QFileInfo 放不下，这里从工作文件夹算，唯一的不同）、上一级、在不在某文件夹下面（按路径，Windows、macOS 不分大小写）、建文件夹（先建上一级，失败带系统的错误信息，同 JUCE 的 Result）另 130 万个名字 0 不同 |
| `cowkit_juce/juce_core/misc/Result_qt.h`（0.30.0） | `cowkit::juce::Result` | JUCE 的 Result：成或者失败带错误信息（ok、fail、wasOk、failed、getErrorMessage、==）；失败没写信息时是 "Unknown Error" |
| `cowkit_juce/juce_graphics/geometry/RectangleFunctions_qt.h`（0.18.0，只有头文件） | `getRight`、`getBottom`、`getCentreX`、`getCentreY`、`getCentre`、`withLeft`、`withRight`、`withTop`、`withBottom`、`withWidth`、`withHeight`、`removeFromTop` / `Bottom` / `Left` / `Right`、`expanded`、`reduced`、`translated`、`isEmpty`、`getUnion` | JUCE Rectangle<int> 的这些，用在 QRect 上：right / bottom 是 x + 宽（QRect 的 right() 是最后一格）；JUCE 的夹法（大小不小于 0，withRight / withBottom 把角挪到新边前面）。和 JUCE 对照 20 万组一样。同一处同时 include GraphicsFunctions 时，QRect 配 float 参数会有歧义（照 JUCE 传整数） |
| `cowkit_juce/juce_gui_basics/buttons/ShapeButton_qt.h`（0.18.0） | `cowkit::juce::ShapeButton` | JUCE 的 ShapeButton：画一条缩放到按钮里的路径，三种状态三种颜色（打开时可用 on 颜色），按下时小 4%，可以加轮廓、边距；setShape 照 JUCE 把形状挪到角上、把按钮改成它的大小。和 JUCE 对照 4000 例大小一样，像素差 > 8 的 0.35%（边上一像素） |
| `cowkit_juce/juce_gui_basics/buttons/HyperlinkButton_qt.h`（0.18.0） | `cowkit::juce::HyperlinkButton` | JUCE 的 HyperlinkButton：textColourId 的字（悬停暗 0.4、按下暗 1.3、禁用 40% alpha），点了照 launchInDefaultBrowser 开网址（'?' 前是空的不开）；手形光标，提示是不带参数的网址。NOT PORTED YET：打开时参数重新编码、下划线的画法 |
| `cowkit_juce/juce_gui_basics/components/ComponentColours_qt.h` | `setColour`、`removeColour`、`isColourSpecified`、`findColour`、`setDefaultLookAndFeelColour` 等 | JUCE Component 的颜色 ID：颜色记在 QWidget 上，`findColour(控件, ID, true)` 往外层控件找（到窗口为止），都没有就用默认 look-and-feel 的颜色，再没有是不透明黑（和 JUCE 一样） |

`Basics_qt.h` 其实只用标准库（名字带 `_qt` 是 0.12.0 起的老名字，0.16.0 只搬家不改名）；`roundToInt` 在 JUCE 里属于 juce_core/maths，以后别的文件只要其中一个时再拆。

和 JUCE 6.0.5 不一样的地方（都是有意的，见 TESTS.md）：
- **QPainterPath 会丢掉重复的点、合并连着的 moveTo**，JUCE 的路径把它们留着、算进边界。Vital 用这点给图标标出方框（零长度的线段、SVG 里只有 M 的子路径）。CowKit 把这种点做成长 1e-6、面积为零的细条：不填任何像素，边界和 JUCE 一样（宽 1e-6）。
- `createStrokeWithArrowheads`：箭头比它所在的那段线还长时，JUCE 的箭头会折回来、中间裂开一道缝；CowKit 画完整的三角。线段比线宽还短、又有圆角拐弯时，JUCE 的描边会留小洞，Qt 的没有。
- 描边用 Qt 的 QPainterPathStroker：曲线和圆角保持曲线（JUCE 变成折线），边界差不到尺寸的 0.05%。
- `Drawable`：只给轮廓，不读 text、image、渐变、裁剪、CSS class、虚线；不是 SVG 的数据（JUCE 当图片读）给 nullptr。
- 颜色：`findColour` 在窗口处停（JUCE 放在桌面上的组件没有父组件）。0.9.0 起有控件自己的 look-and-feel，findColour 照 JUCE 用它。
- LookAndFeel：只有对象、颜色和"找哪个"这一层；JUCE LookAndFeel_V4 的画法函数和它自带的配色不在这里（默认 look-and-feel 是空的，没设的颜色是不透明黑）。

## cowkit_originals（0.3.0 起；0.15.2 以前叫 cowkit_ui）
Forrest Cowcat 自己设计的 Qt 界面零件：从他的 Consed Qt 移植版（29.2.5.60）搬来的 Cowcat Blue 配色、Glass 主题、Windows 11 窗口效果、性能显示（HUD）、HDR 角开关和 HDR 窗口，从他的 Vital Qt 移植版搬来的控件树输入和窗口可见性。这些在原来的程序里就是移植版自己写的（原版没有），没有 Consed、Vital、JUCE 的代码，所以可以用 MIT。类名、文件名照 Consed 里的不改。要 Qt 6 Widgets；HDR 窗口要 Qt 6.7 以上。

| 头文件 | 类 / 函数 | 做什么 |
|---|---|---|
| `cowkit_originals/theme/CowcatBlue_qt.h` | `cowkit::originals::CowcatBlue::rgb…` | Cowcat Blue 的颜色（2026-11-25 在 Ardour 那边定的），只有头文件 |
| `cowkit_originals/settings/UiSettings_qt.h` | `cowkit::originals::UiSettings` | 用它的程序告诉 cowkit_originals 的东西：设置存哪（QSettings 的组织名和程序名、格式）、环境变量前缀、日志前缀、给用户看的程序名、版本和包名、HDR 提示标题的颜色、换主题以后要做的事 |
| `cowkit_originals/theme/UiTheme_qt.h` | `cowkit::originals::UiTheme` | Classic / Glass 两个主题，立刻切换，记住选择；环境变量 `<前缀>UI_THEME=classic/glass` 优先 |
| `cowkit_originals/window/win11_qt.h` | `cowkit::originals::win11LookActive_qt` 等 | Windows 11 版的窗口效果（圆角、Mica、深色标题栏、Glass 的蓝边框、Segoe UI Variable），运行时决定：Windows 11 上有，Windows 10 上什么都不做（0.16.4 起，同 Consed 29.2.5.61；环境变量 `<前缀>WIN11_LOOK=off/on` 优先）。Windows + Qt 6.7 以上默认编（`COWKIT_ORIGINALS_WIN11`） |
| `cowkit_originals/rhi/rhiCornerSwitch_qt.h` | `cowkit::originals::RhiUiQt`、`HdrNoticeQt`、`PerfFloatWindowQt` | 三角和 HDR 角的样子、阴影、抗锯齿、垂直同步、图形 API 的设置、"HDR Unavailable" 玻璃小面板、浮动的性能显示小窗（0.37.35.55.03：`bImageInScreenPixels`，图是屏幕像素时 300 % 下不再变 3 倍大） |
| `cowkit_originals/rhi/rhiPerfOverlay_qt.h` | `cowkit::originals::PerfOverlayQt`、`GpuLoadQt` | 性能显示：图形 API、HDR、FPS、1% low、GPU 占用（Windows 用性能计数器，Linux 用 AMD 的 gpu_busy_percent）；画成一张图，程序自己贴到画面上 |
| `cowkit_originals/rhi/rhiHdrBrightness_qt.h`（0.37.35.55.03） | `cowkit::originals::RhiHdrBrightnessQt` | 画面亮度存两份：HDR 开一份、HDR 关一份，开关 HDR 时换过去。程序给 get / set、存哪里、日志；纯 C++，不要 Qt。从 Nestopia Qt 1.540.83 来 |
| `cowkit_originals/rhi/rhiShaderCache_qt.h`（0.37.35.55.03） | `cowkit::originals::RhiShaderCacheQt` | QRhi 编好的着色器（管线缓存）存成文件，一个图形 API、一块显卡一个：文件名、读、写（一样就不写）；第一次没有文件时程序自己的几步在进度窗口里做。跟 rhiHdr_qt 一起编（`COWKIT_ORIGINALS_RHI`）。从 Nestopia Qt 1.540.55 来 |
| `cowkit_originals/audio/OnsetBeatDetector.h`（0.37.35.55.03） | `cowkit::originals::OnsetBeatDetector` | 从响度（每帧一个数）测歌的拍子：音头的自相关，拍子连它的两倍一起打分，抛物线插值，最近 7 次取中位数。参数可调，默认 60 帧 / 秒、78–180 BPM。纯 C++11。从 Nestopia Qt 1.540.48 的 BPM Adjust 来 |
| `cowkit_originals/midi/DjDeckMidi.h`（0.37.35.55.03） | `cowkit::originals::DjDeckMidi` | DJ 控制器一个 deck 的 MIDI 变成动作：14 位的 TEMPO 推子、BEAT SYNC、PLAY、CUE、SHIFT 组合、8 个 HOT CUE 打击垫、jog 顶面；左、右或两边。号码是 Pioneer DDJ-FLX4 的（照 Mixxx 的映射）。纯 C++11。从 Nestopia Qt 1.540.87 来 |
| `cowkit_originals/settings/PortableSettings_qt.h`（0.37.35.55.05） | `cowkit::originals::PortableSettingsQt` | 程序自己的设置放哪：程序旁边（便携），或环境变量指的文件夹（测试程序用自己的）；Windows 上没换文件夹时进注册表，第一次把旁边的 ini 导进去；别处是 ini。接到 UiSettings 的 fnSettings 上。从 Nestopia Qt 来 |
| `cowkit_originals/dj/CdjTempoPanel_qt.h`（0.37.35.55.05） | `cowkit::originals::CdjTempoPanelQt` | Pioneer CDJ 速度区的小窗：TEMPO 推子（中间 0 %，上慢下快）、±6 / ±10 / ±16 / WIDE、TEMPO RESET、MASTER TEMPO 红灯、÷2 / ×2、歌的 BPM、输入 BPM；玻璃样子，跟着主窗口右边。做什么由程序的回调决定。从 Nestopia Qt 的 BPM Adjust 来 |
| `cowkit_originals/rhi/rhiSwitchReveal_qt.h`（0.37.35.55.05） | `cowkit::originals::RhiSwitchRevealQt` | 开关三角鼠标靠近才淡入（180 ms），"Always Show Switches" 时一直在。从 Nestopia Qt 1.540.54 来 |
| `cowkit_originals/rhi/rhiSpriteLayer_qt.h`（0.37.35.55.05） | `cowkit::originals::RhiSpriteLayerQt` | 在 QRhi 交换链的画面上贴图（HUD、三角、提示……）：一条预乘 alpha 管线、一个采样器、程序的 uniform；每张图一个 Sprite（尺寸变了才重建纹理，变了才上传）。着色器是程序的。`COWKIT_ORIGINALS_RHI`。从 Nestopia Qt 的 HUD 来 |
| `cowkit_originals/audio/WasapiSink.h`（0.37.35.55.07） | `cowkit::originals::WasapiSink` | 往 WASAPI 推声音（Vista 以后 Windows 自己的声音接口，共享模式）：devices 列输出，open（设备、采样率、8 / 16 位、声道数、缓冲多少字节 = 延迟）、start（先放一缓冲的静音）、nBytesFree / write（"上次到现在播掉多少就写多少"，像一个一直填满的循环缓冲，或 QAudioSink 的 push 模式）、stop、lost（设备没了）。采样率和声道由系统转换；系统不收 8 位时自己加宽成 16 位。不带 Qt，头文件不带 <windows.h>，只在 Windows 上有内容。只按微软公开的 WASAPI 接口写的，没有用 Qt、Nestopia 或别人的代码。给 Nestopia 原版 Win32 界面的现代版用 |
| `cowkit_originals/audio/SoundSink.h`（0.38.07） | `cowkit::originals::SoundSink` | 往系统推声音，一个名字三家用：Windows 是 WasapiSink，安卓是 AaudioSink（安卓 8 起），Linux 是 AlsaSink（PulseAudio、PipeWire 接管的 default）。接口一样，见 WasapiSink.h。不用 Qt；CMake 目标 CowKit::Sound，单独编用 -DCOWKIT_SOUND=ON |
| `cowkit_x11/qt/backend_widget_qt.cpp`（0.37.42.00；`COWKIT_X11_QT_WINDOWS=WIDGET`） | cowkit_x11 的 X 顶层窗口是 QWidget | X / Motif 程序上安卓：窗口能进 `cowkit_originals/android` 的桌面 |
| `cowkit_originals/android/`（0.37.41.00；[README](../cowkit_originals/android/README.md)） | `androidDesktop_qt`、`androidInput_qt`、`androidZoom_qt`、`androidConsole_qt`、`androidTools_qt`、`androidStartup_qt`…… 配置 `AndroidConfig` | Qt 6 的 Widgets 程序上安卓缺的那些：给窗口加边框的桌面、触屏当鼠标（触摸板 / 直接触摸 / 重按 / 中键扇形）、整屏缩放、UI 大小、控制台、切后台回来黑屏的修复、进程为什么被杀、APK 里带命令行程序、启动和“所有文件访问权限”、壁纸。从 Consed 安卓版（29.3.0.28）来。`COWKIT_ORIGINALS_ANDROID`，安卓上默认开。**主干这边没在安卓上编过** |
| `cowkit_posix/bionic/include/sys/timeb.h`（0.37.41.00） | `struct timeb`、`ftime()` | 安卓的 C 库没有 `<sys/timeb.h>`；只在安卓构建时放进 include 路径 |
| `cowkit_originals/rhi/rhiHdr_qt.h` | `cowkit::originals::RhiHdrQt`、`RhiHdrWindowQt` | HDR：给 GPU 画的区域一个自己的原生窗口（FP16 交换链），把画面提亮；QPainter 画的东西用不了。`COWKIT_ORIGINALS_RHI`（Qt 6.7 以上默认开）。0.37.35.55.04：RhiHdrQt（开不开 HDR 的决定，不要 QRhi）挪到 rhiHdrDecide_qt.cpp，Qt 6 都编；只决定一次、soDecision、reset、fPicturePeak（画面最亮到 SDR 白的 2 倍） |
| `cowkit_originals/input/WidgetTreeInput_qt.h`（0.8.0） | `cowkit::originals::WidgetTreeInputQt` | 自己画界面（GPU 上、或者画进 backing store）的 QWindow，界面的控件还是 QWidget、放在一棵不上屏的控件树里：它把窗口的鼠标、滚轮、键盘焦点、进入离开、提示文字、光标、拖放照 Qt 自己窗口的规矩转给控件树（按下的控件收全部拖动和松开，JUCE 也是这样）。用到 Qt 的私有函数，所以只在 Qt 带私有头文件时编（Qt 安装器装的、自己编的 Qt 都带；`COWKIT_ORIGINALS_WIDGET_TREE_INPUT` 说明有没有）。最早写给 Vital 移植（1.0.6.12 的 RhiWindow） |
| `cowkit_originals/input/WidgetPainting_qt.h`（0.37.4） | `cowkit::originals::paintWidget`、`sendPendingGeometry` | 把一大棵控件树里的一个控件画成图，画很多次也快：`QWidget::render` 每次都先把整个窗口的控件走一遍、把欠着的 resizeEvent 补给它们，一万个控件的界面里大半时间花在这上面，控件在 resizeEvent 里又画图的话还会一层套一层；paintWidget 只管这一个控件和它里面的。sendPendingGeometry 一次把整棵树欠着的 move / resize 补完（JUCE 藏着的组件也是马上知道大小）。用到 Qt 的私有类 QWidgetPrivate，编不编和 WidgetTreeInputQt 一起 |
| `cowkit_originals/slots/AdSlotWidget_qt.h`、`MusicSlotWidget_qt.h`、`adAndMusic_qt.h`（0.16.4） | `cowkit::originals::AdSlotWidget`、`MusicSlotWidget`、`adAndMusic_qt`、`createAdAndMusicWidgets_qt` | 从 Consed 29.2.5.64 搬来。要 Qt 6 Multimedia、Network（`COWKIT_ORIGINALS_SLOTS`） |
| `cowkit_originals/theme/UiFontPreference_qt.h`（0.16.6） | `cowkit::originals::UiFontPreference` | Options > Use Modern UI Font：菜单、按钮、标签的字体。开（默认）：系统的字体（Windows 11 外观下 Segoe UI Variable，Android 15 像素的系统字体）；关：程序原来的字体（`setOriginalFont`，比如 X 的 7x13B：cowkit_motif 的 `XLoadQueryFont`；不设就是系统等宽字体加粗 13 像素）。选择存在 UiSettings 的设置里（"useModernUiFont"，和 Consed 的同名，换用后用户的选择还在）。程序把 `setFontForThemeClasses` 接到 `UiSettings::Config::fnAfterStyleChange` |
| `cowkit_originals/app/appLog_qt.h`（0.16.6） | `cowkit::originals::setUpAppLog_qt` | Windows 的图形程序没有控制台，Qt 自己的警告、错误没处去：每条带时间写到 stderr 和程序旁边的 `<日志前缀>.log`，第一行写程序名、版本、开始时间，崩溃时最后几条留在文件里。别的系统不写（有终端），除非给了路径 |
| `cowkit_originals/app/appHomeAppData.h`（0.16.6） | `cowkit::originals::appHomeAppDataStartup`、`AppHomeConfig` | Windows：程序的 home 文件夹（Consed 的 consed_home：帮手程序和数据）放在用户的 %LOCALAPPDATA% 里，不放在程序文件夹（Program Files 下用户改不了）。第一次启动时把安装包带的那份拷过去（已有的不覆盖），再给本进程和它启动的程序设好 home 变量、PATH（bin 放最前）和几个文件变量；用户自己设了、而且文件夹在的话不动。只用 C++ 标准库 |
| `cowkit_originals/process/WslRunner_qt.h`（0.16.8） | `cowkit::originals::WslRunner` | Windows 的 Qt 程序在 WSL 里跑 Linux 命令（`wsl.exe --exec bash -c`；0.37.5 以前没有 `--exec`，参数里的 `$`、反引号会先被默认 shell 展开）：`soWindowsPathToWsl`（C:\… → /mnt/c/…，\\wsl.localhost\发行版\… → /…）、`bRunCommand`（每个参数用单引号包好，等它结束，拿 stdout / stderr 和退出码，超时就结束它）、`bIsWslAvailable`、`bCheckToolExists`（command -v）、`bIsX11Available`（xset q）、`bLaunchGuiApp`（不等，带给定的 DISPLAY）。每个命令的 PATH 后面加上 WSL 家目录下的一个文件夹：`setToolsFolder`，默认 "/tools"（Consed 的 ~/tools）。从 Consed 29.2.5.64 搬来（`tools/move_from_consed/move_wsl.py`） |
| `cowkit_originals/window/win7_qt.h`（0.16.15） | `cowkit::originals::win7PrepareMainWindow_qt`、`win7TaskbarBusy_qt`、`win7AddRecentAceFile_qt`、`win7SetJumpList_qt` | Windows 7 的三样，运行时按系统决定（一个 exe 从 XP 跑到 11）：主窗口的 Aero 毛玻璃（只在 Vista / 7 开着 Aero 主题时；用户关了开了窗口跟着变）、任务栏按钮的绿色忙碌进度（7 以上；嵌套的忙碌计数）、跳转列表里最近打开的文件（7 以上；最多 10 个，新的在前，同一个文件不分大小写只留一个，存在 UiSettings 的设置里；点了用 `win7SetJumpList_qt` 给的参数再开一个程序，在文件所在的文件夹里）。**只用 Qt 5**（Qt 5 的 QtWinExtras，Qt 6 没有），Windows 上 `COWKIT_QT_MAJOR=5` 且有 WinExtras 时默认编（`COWKIT_ORIGINALS_WIN7`）。从 Consed 29.1.0.10（part 4）搬来：函数名不变；Consed 的 "Recent Assemblies" 和 "-ace" 改成程序给（`win7SetJumpList_qt( "Recent Assemblies", "-ace" )`），不给就是 "Recent Files" 和只有文件名 |
| `cowkit_originals/window/NativeWindowVisibility_qt.h`（0.11.0） | `cowkit::originals::isNativeWindowVisibleQt` | 用户能不能看见一个系统窗口的任何一部分（藏起来、最小化、被别的窗口整个挡住都算看不见），界面只在看得见时画。Windows：IsWindowVisible、最小化、DWM 隐藏，再减去叠在上面的窗口；X11：没映射就看不见（被挡 NOT PORTED YET）；macOS NOT PORTED YET。最早写给 Vital 移植（1.0.6.19） |

注释里写的还是 Consed 的用法（`CONSED_…` 变量、Consed / QtPort、Aligned Reads 等），那是它们最早用在哪；别的程序用时换成自己的名字。

没有搬的：Consed 的绘图区本身（rhiDrawingArea_qt：把性能显示贴上去、把 HDR 窗口接上）留在各程序里。**Consed 的 GPU 那套（ScenePainterQt、RhiSceneQt、RhiDrawingAreaQt、它们的着色器）不搬**（Forrest 2026-12-01 定）：里面混着 Consed 自己的碱基格子和色谱，还用到不能进猫包的 Qt 派生代码（细线、宽线），留在 Consed。猫包里 GPU 相关的只有已经独立的性能显示、角上的开关、HDR 窗口。0.16.6 起 UiFontPreference 在猫包里（以前留在 Consed），还是经 `fnAfterStyleChange` 接上。Nestopia 1.540.5x 里后来改的（三角只在鼠标放上去时显示、BPM 悬窗统一成 HDR 提示的风格）还没合进来，要等它的源码。

### 用法
QApplication 建好以后、用任何 cowkit_originals 之前设一次。Consed 换用猫包时这样设，读写的就和现在一模一样（同一个注册表位置、同样的变量和日志）：
```cpp
#include <cowkit_originals/settings/UiSettings_qt.h>
#include <cowkit_originals/theme/UiTheme_qt.h>

cowkit::originals::UiSettings::Config c;
c.soOrganization = "Consed";  c.soApplication = "QtPort";
c.abEnvPrefix = "CONSED_";    c.abLogPrefix = "consed";
c.soProductName = "Consed";   c.soVersion = CONSED_PORT_VERSION_STRING;  c.soPackagePrefix = "consed_qt6";
c.colorNoticeTitle = GuiColorText( ColorDefaults::pGetColorDefaults()->soColorScale_, "Black" ).gcGet().color();
c.fnAfterStyleChange = []() { UiFontPreference::setFontForThemeClasses(); };
cowkit::originals::UiSettings::setConfig( c );
cowkit::originals::UiTheme::setUpApplicationTheme();
```
不设的话：组织名和程序名用 QCoreApplication 的，前缀 `COWKIT_`，日志 `cowkit:`。HDR 的着色器是资源 `:/cowkit/rhi_qt/…`，CMake 会自动连进用它的程序。

## cowkit_motif（Consed 那一支 0.16.3 起；主线 0.22.0 起）
Motif、Xt、Xlib 给程序的、Qt 没有的东西：从 Forrest Cowcat 的 Consed Qt 移植版（29.2.5.63）搬来，在那里是移植版自己写的（Consed 原版的代码里没有），没有 Consed、Motif、X 的代码。类名和类型名照 Motif / X（`XmDrawingAreaQt`、`XEvent`、`XmDrawingAreaCallbackStruct`……），移植过来的代码调用处不用改；文件名照 Motif 自己的头文件（Xm/DrawingA.h → `Xm/DrawingA_qt.h`）。要 Qt 6 Widgets，一个库 `cowkit_motif`。

| 头文件 | 类 / 函数 | 做什么 |
|---|---|---|
| `cowkit_motif/Xm/DrawingA_qt.h` | `cowkit::motif::XmDrawingArea` | XmDrawingArea：画进一张一直留着的图（X 服务器的 backing store），程序随时能画，不用等 paintEvent；expose / resize / input 回调和 XtAddEventHandler 的几种处理函数照 X 的规矩调（从事件循环里调、连续几次改大小只调一次；按键、鼠标、滚轮变成带 Xlib 字段的 XEvent，滚轮是第 4、5 键，state 是事件之前的）；"名字.background: 颜色" 资源 |
| `cowkit_motif/Xm/Form_qt.h` | `cowkit::motif::XmForm` | XmForm 的 XmATTACH_POSITION：子控件按 XmNtopPosition / XmNbottomPosition 和 XmNfractionBase 摆放，随时能改；藏起来的子控件（unmanaged）不算 |
| `cowkit_motif/Xm/ScrollBar_qt.h` | `cowkit::motif::XmScrollBar` | XmScrollBar 的数：value 最大到 maximum − sliderSize，XmNincrement、XmNpageIncrement（翻页按 pageIncrement，不按滑块大小），程序设值不调回调 |
| `cowkit_motif/Xm/ScrolledW_qt.h` | `cowkit::motif::XmScrolledWindow` | XmScrolledWindow（XmAUTOMATIC）裁剪窗口的 XmNresizeCallback，从事件循环里调 |
| `cowkit_motif/Xt/xtTypes_qt.h` | `Widget`、`XtPointer`、`XEvent`、`XButtonEvent`……、Motif 的回调结构、reason 码、掩码、keysym | **只有类型名**，没有函数、宏、行为，让照着 Motif 写的头文件和函数签名原样编过（不是垫片）。事件类型、掩码在这里是 enum：X11 自己的 `<X11/X.h>` 把它们定义成宏，同一个文件里不能两个都 include |
| `cowkit_motif/Xlib/x11ColorNames_qt.h` | `cowkit::motif::XParseColor`、`ax11NamedColors` | X11 的颜色名（658 个，小写去空格），照 XAllocNamedColor 查：大小写、空格不管，"#rrggbb" 也认；X11 的 gray 是 190（CSS 的是 128）。**颜色表是 X.Org 的 rgb.txt，不是 Forrest 做的**——猫包里唯一的例外，Forrest 定的留着，用它自己的许可（The Open Group 的 X11 许可，和 MIT 一样宽松；要保留它的版权和许可说明，不能用 The Open Group 的名字做宣传），说明在 `x11ColorNames_LICENSE.txt` 和表的上面；查表的函数是移植版自己写的（MIT） |
| `cowkit_motif/Xm/MenuHelpWidget_qt.h`（0.16.4） | `cowkit::motif::XmMenuHelpWidget` | XmNmenuHelpWidget：Help 菜单放在菜单栏最右边（Qt 没有这个位置：放进菜单栏右上角的另一个小菜单栏） |
| `cowkit_motif/Xm/Protocols_qt.h`（0.16.4） | `cowkit::motif::XmAddWMProtocolCallback` | WM_DELETE_WINDOW 的 XmAddWMProtocolCallback：点窗口管理器的关闭，窗口不关（XmDO_NOTHING），调回调（窗口、closure、空的 call data）。Qt 只有关闭事件，所以每个关闭事件都算，`QWidget::close()` 也算 |
| `cowkit_motif/Xm/SameWidth_qt.h`（0.16.4） | `cowkit::motif::sameWidth`、`FitToFontOnChange` | Form 的附着让一列控件一样宽：都用最宽那个的宽度（按现在的字体）；字体变了（自己的、或者程序的）再算一次，等所有字体变化事件过去以后、只算一次 |
| `cowkit_motif/Xt/Resources_qt.h`（0.16.4） | `cowkit::motif::XtSetForegroundBackground`、`XtGetForegroundBackground` | XmNforeground / XmNbackground（XtVaSetValues / XtVaGetValues）放到控件的调色板上，Pixel 是 0xRRGGBB；设成程序调色板本来的 Text / Base 就还原成控件自己的颜色 |
| `cowkit_motif/Xlib/GC_qt.h`（0.16.4） | `cowkit::motif::XSetFunction`、`GXcopy`、`GXxor` | GC 的 function：GXcopy（默认）和 GXxor（异或，同样的东西画两遍就还原，X 的光标、橡皮筋框就这么画）。GXxor 要画在光栅设备上（QImage、光栅引擎的 QPixmap），Qt 的光栅运算都是这样 |
| `cowkit_motif/Xlib/fixedFonts_qt.h`（0.16.4） | `cowkit::motif::XLoadQueryFont` | X 的位图字体照 X 服务器那样画：字体的 TrueType 版按自己的像素大小、不抗锯齿、不借别的字体的字形、等宽、不调字距。**自带 9x15 和 7x13B**（`XLoadQueryFont( "9x15", font )`，像 XLoadQueryFont 那样，字体名 "CowKit 9x15"、"CowKit 7x13B"，编进库里；字形是 X 的 misc-fixed 字体，公有领域，不是 Forrest 做的，他定的留在猫包里，让以后把 X 程序搬到 Qt 的人直接用，见 `fonts/NOTICE.txt`）。0.16.5 起程序也可以带自己的字体：QFontDatabase::addApplicationFont 加进来，`XLoadQueryFont( 字体名, 像素大小, font )` 做出画它的 QFont（没加进来返回 false，程序自己选后备）。每个字的每个像素和 X 的位图对照测过 |
| `cowkit_motif/Xlib/Xrm.h`（0.37.35.03，不要 Qt） | `cowkit::motif::XrmDatabase` | X 的资源库：读资源文件，按 Xrm 的先后规则查（给没有 X 的 Win32 界面用；库 `cowkit_motif_core`，`COWKIT_MOTIF_CORE`） |
| `cowkit_motif/Xlib/XCanvas.h`（0.37.35.03，不要 Qt） | `cowkit::motif::XCanvas`、`XPen` | 在 32 位像素的内存上照 X 的规则画，像素和真 X server 一样；画好的内存就是 Windows 32 位 DIB 的排法（库 `cowkit_motif_xcanvas`，要 X 的头文件：`COWKIT_X11_LIBX11_DIR`） |
| `cowkit_motif/Xlib/XPresenter.h`（0.37.35.04） | `cowkit::motif::XPresenter` | 把 XCanvas 显示到 Win32 窗口：GDI、Win32RHI、Qt 的 QPainter 或 QRhi（`COWKIT_MOTIF_PRESENT`） |
| `cowkit_motif/Xm/DrawingA_win32.h`、`Scale_win32.h`、`Palette_win32.h`（0.37.35.04，不要 Qt） | `cowkit::motif::win32::createDrawingArea`、`createScale` | 给原生 Win32 程序的 XmDrawingArea 和 XmScale（库 `cowkit_motif_xm`） |
| `cowkit_motif/Xm/ScrolledW_win32.h`（0.37.35.05，不要 Qt） | `cowkit::motif::win32::createScrolledWindow` | 给原生 Win32 程序的 XmScrolledWindow（库 `cowkit_motif_xm`） |
| `cowkit_motif/Xm/PanedW_win32.h`（0.37.35.12，不要 Qt） | `cowkit::motif::win32::createSash` | 给原生 Win32 程序的 XmPanedWindow 分隔条（库 `cowkit_motif_xm`） |
| `cowkit_motif/Xm/Fifo_win32.h`（0.37.35.16，不要 Qt） | `cowkit::motif::win32::FifoIn`、`FifoOut` | 给原生 Win32 程序的 FIFO：命名管道，按行收（库 `cowkit_motif_xm`） |
| `cowkit_motif/Xm/Theme_win32.h`（0.37.35.06，不要 Qt） | `cowkit::motif::win32::themeStart`、`setTheme`、`glassTheme` | 整个 Win32 程序换主题：菜单、按钮、文本框、状态栏、标题栏（库 `cowkit_motif_xm`） |
| `cowkit_motif/Xm/PushB_win32.h`（0.37.35.07，不要 Qt） | `cowkit::motif::win32::createPixmapButton`、`pixmapButtonSet` | 带 X 位图的按钮和开关按钮，做工具条用（库 `cowkit_motif_xm`） |
| `cowkit_motif/Xm/GraphicsMenu_win32.h`（0.37.35.08，不要 Qt） | `cowkit::motif::win32::graphicsMenu`、`graphicsMenuOpening`、`graphicsMenuCommand` | Consed 的 Graphics Settings 菜单：图形 API、性能显示、HDR、阴影、垂直同步；画图区用 `drawingAreaGraphics` 打开 |
| `cowkit_x11/graphics/gfxhud.h`（0.37.35.08，不要 Qt、不要 X） | `cowkit::graphics::View`、`Composer`、`setOption` | 上面那些的共同部分，Motif 程序和 Win32 程序都用；X 程序走 `cowkit_x11.h` 的 `CowkitX11GraphicsView` 等 |
| `cowkit_x11/graphics/gfxscene.h`、`cowkit_x11/core/scenetap.h`（0.37.35.10，不要 Qt、不要 X） | `cowkit::graphics::Scene`；选项 `draw`、`msaa` | 显卡直接画：画图调用同时记成图形，Win32RHI 的 Direct3D 11 或 QRhi（0.37.35.17，`cowkit_x11/qt/rhidraw_qt.h`，哪种 API 都行） 用 MSAA 画出来，不和 X 逐像素相同；像素照旧留着 |
| `cowkit_motif/Xlib/XText_win32.h`（0.37.35.06，不要 Qt） | `cowkit::motif::windowsText`、`XCanvas::setTextEngine` | XCanvas 用 Windows 的字体画字，抗锯齿 |

注释里写的还是 Consed 的用法，那是它们最早用在哪。Consed 里绘图区的 GPU 部分（RHI、性能显示）留在 Consed；这里的 XmDrawingArea 总是用 paintEvent 显示那张图。搬的办法在 `tools/move_from_consed/move_motif.py`（每处改动都在脚本里）。

0.16.4 的几个（Help 菜单、关窗回调、列等宽、前景色 / 背景色、GC、字体）在 Consed 里是写在原版文件里的几行，这里重新写成单独的文件，和 Consed 的那几行对照测过（motif_consed_diff 用 `tests/consed_diff/extract_helpers.py` 从 Consed 的文件里原样取出来）。`tools/bdf2ttf.py` 是 Consed 的 fonts/bdf2ttf.py 改了两处毛病：每个字形的左边距（hmtx 的 lsb）写成轮廓的起点（Consed 的写 0，FreeType 就把第一列不是黑点的字往左画，9x15 的 A 左移一个像素）；每像素 64 个字体单位（Consed 的每像素 1000 / 高度 个，字宽截成整数后 7x13B 的字是 6.994 像素宽，一行字从第二个起往左错一个像素）。猫包的两个字体和 Consed 的字形、字宽一样，只是用改好的脚本转的；Consed 用它重新转一遍自己的就好了，见 `tools/move_from_consed/move_fonts.py`。

## cowkit_posix（0.16.6 起）
POSIX / Unix 给程序的、Windows 没有的东西（反过来的也算）：从 Forrest Cowcat 的 Consed Qt 移植版（29.2.5.64）搬来，在那里是移植版自己写的，没有 Consed、MinGW、POSIX 的代码。名字照 POSIX 和 C 库，移植过来的代码调用处不用改。不要 Qt（只有测试用 QtTest），一个库 `cowkit_posix`。搬的办法在 `tools/move_from_consed/move_posix.py`。

| 头文件 | 名字 | 做什么 |
|---|---|---|
| `cowkit_posix/msvc/msvcPosix.h` | `off_t`（64 位）、`lseek`、`fseeko`、`ftello`、`strcasecmp`、`strncasecmp`、`ssize_t`、`popen`、`pclose`、`pid_t`、`S_IRUSR`… | 强制加进 MSVC 编的每个文件（`/FI`），给 MSVC 补上 MinGW 不问就给的东西，原来的 .c / .cpp 一行不改就能编。都是宏和 typedef（C 文件也要用），没有命名空间。只在 MSVC 下起作用 |
| `cowkit_posix/msvc/unistd.h`、`strings.h` | `sleep`、`usleep`、`ftruncate`、`F_OK`…、`STDIN_FILENO`… | MSVC 没有的 POSIX 头文件，照 MinGW 的给。unistd.h 会 include 程序自己的 getopt.h（猫包没有：MinGW-w64 的那个不是 Forrest 做的；Consed 的在 third_party/msvc_qt/），不要 getopt 的程序定义 `COWKIT_POSIX_NO_GETOPT` |
| `cowkit_posix/stdio/textLine.h` | `cowkit::posix::fgetsWithoutCarriageReturn` | Windows 上写的文本文件行尾是 "\r\n"，Linux 的 C 库不管：用它代替 fgets（在 include 之后 `#define fgets cowkit::posix::fgetsWithoutCarriageReturn`），行尾的 "\r" 去掉，两边读出来一样 |
| `cowkit_posix/process/killListOfProcessesAndDescendants.h` | `cowkit::posix::killListOfProcessesAndDescendants` | Windows 没有 kill() 和 ps：结束列表里的每个进程和它所有的子孙进程，先子后父（Toolhelp 快照、TerminateProcess）。只在 Windows 上有 |

没有搬的：Consed 的 msvc_qt 文件夹里的 dirent.h（Toni Ronkko 的）、getopt.h / getopt.c（MinGW-w64 的）不是 Forrest 做的；regex.h 只是把 POSIX 的名字对到 TRE 上，跟着 Consed 的 tre-0.9.0 文件夹。

## cowkit_originals/deploy：打包脚本（0.16.9 起）
把一个 Qt 6 程序做成别的电脑上能直接跑的包：从 Forrest Cowcat 的 Consed Qt 移植版的 deploy_linux.sh、deploy_msvc.ps1、consed.iss（29.2.5.64）重新写成通用的，Consed 的东西（程序名、home 文件夹、变量、.deb 的名字和说明、AppId……）都挪进一个设置文件 `deploy.conf`（照 `deploy.conf.example` 写，放在程序的源码文件夹里；两个脚本读同一个）。用 Consed 的设置时做出来的包和 Consed 自己的脚本做的一样（Linux 上对照测过；Windows 上的对照要在 Windows 跑，见下）。

| 文件 | 做什么 |
|---|---|
| `deploy_linux.sh` | 文件夹（bin/ 里的程序和 qt.conf、lib/ 里程序和插件用到的 Qt 库和 ICU、plugins/、home 文件夹、启动用的脚本、README.txt），`-z` .tar.gz，`-d` .deb（装到 DEB_DEST，/usr/bin 里的命令、菜单项和图标，Depends / Recommends 从这台电脑上的系统库查出来，这台电脑上查不到的库（在 x86_64 电脑上交叉编译或用 qemu 打 arm64 的 .deb 时全都查不到）按脚本自带的"库名 → Debian / Ubuntu 包名"表填，Qt 6 和它的插件用到的系统库都在表里；表里也没有的，脚本列出来，写进 `DEB_DEPENDS_EXTRA`）。arm64 的程序也能打（用 readelf，不用 ldd） |
| `deploy_msvc.ps1`、`deploy_msvc.bat` | 在 VS 的 x64 Native Tools 命令行里跑：文件夹（exe、windeployqt 的 Qt DLL 和插件、VC++ 运行库 DLL、home 文件夹、perl、启动用的 .bat、README.txt、licenses\），`-z` zip，`-s` 安装包（Inno Setup，用 app.iss，带 vc_redist）。exe 是 x64 还是 arm64 从它的 PE 头读。只管 Qt 6：Qt 5 / Windows 7 那些（-w7、VC142、UCRT、OpenSSL 1.1）是 part 4 的 |
| `app.iss` | Inno Setup 6 的脚本，程序的东西都从 `/D` 传进来（deploy_msvc.ps1 -s 传）。home 文件夹装到 %LOCALAPPDATA%（所有用户安装时每个账户各自一份），设变量、PATH（用户可以不勾）；文件变量的文件升级时不覆盖（用户可能改过） |

启动脚本（Linux 的 `<程序>`、Windows 的 `<程序>.bat`）设好 home 文件夹的变量、把它的 bin 放在 PATH 最前、设 HOME_FILE_VARIABLES 里的每个文件变量（文件在的话）。

## cowkit_win32（0.16.8 起）
Win32 API 给 Windows 程序的、Qt 没有的东西：从 Forrest Cowcat 的 Consed Qt 移植版（29.2.5.64）搬来，在那里是移植版自己写的，没有 Consed、Windows SDK 的代码。文件名照 API 所在的 Windows SDK 头文件（shlobj.h → `shlobj_qt.h`），函数名用移植版的（Windows 没有同名的函数）。只在 Windows 上编：带 `_qt` 的文件编成库 `cowkit_win32_qt`（要 Qt Widgets，6 或 5），别的系统上什么都不编。

| 头文件 | 名字 | 做什么 |
|---|---|---|
| `cowkit_win32/xpthunk/`（0.16.15） | 对象库 `cowkit_win32_xpthunk`（不是函数：链进去就生效） | **Windows XP 没有的 45 个 Win32 函数**（GetTickCount64、CompareStringEx、SHGetKnownFolderPath、dwmapi / d3d11 / dxgi 整个 DLL、msvcrt 的 _wgetenv_s / swprintf_s……：Qt 5.15 的 Core / Gui / Widgets / Network / WinExtras、qwindows 等插件、MinGW-w64 的运行库和 Consed 用到的全部）。链进模块（exe、每个 Qt DLL 和插件、libwinpthread-1.dll）后，这个模块就不再导入这些函数，XP 的加载器不再拒绝；运行时第一次调用先问系统有没有真的（Vista / 7 / 10 上用真的，和没链一样），没有（XP）就用猫包的替代。`COWKIT_XPTHUNK_FALLBACK=1` 时在 Win10 上也走替代，先看 XP 上会怎样。MinGW-w64 / GNU ld 和（0.16.16 起）MSVC 都能用（它自己定义模块的 `__imp_` 导入槽；MSVC 下槽在 `msvc/` 的 MASM 文件里），不要 Qt；它自己只导入 kernel32（MinGW 下还有 msvcrt）。**0.16.16 起 MinGW 125 个、MSVC 123 个**（MSVC 不要 msvcrt 那 2 个）：加了 80 个， Qt 6.12 的 Core / Gui / Widgets / Network、qwindows 等插件和 MSVC 运行库要的（SRW 锁、条件变量、InitOnce、WaitOnAddress、线程池的等待对象、按名字的区域设置、DPI、指针输入、WinRT、UI Automation、DirectWrite、DXGI 1.3……；清单 `msvc/qt612_needs.txt`，98 个全有）。附带：`build_qt515_xp.sh`（在 Linux / WSL 上交叉编 XP 用的 Qt 5.15.2，每个 DLL 和插件都链上它；libwinpthread-1.dll 重新链一份，导出和 MinGW 的一样）、mkspec `qt/win32-g++-xpthunk`、`tools/xpcheck.py`（查一组 exe / dll 有没有 XP 没有的导入）、测试程序 `cowkit_win32_xpthunk_test`（单独一个 exe，XP 上也能直接跑）。从 Consed 29.1.0.10（part 4）搬来；YY-Thunks（Chuyu-Team，MIT）的思路，代码是自己写的。详见 `cowkit_win32/xpthunk/README.md` |
| `cowkit_win32/versionhelpers_sp.h`（0.23.6） | 静态库 `cowkit_win32_servicepack`：`cowkitServicePackWinMainEntry` / `cowkitServicePackMainEntry`（入口点）、`cowkitServicePackOk`、`cowkitRequiredServicePack` | **给老 Windows 编的程序的最低 Service Pack**（Forrest Cowcat 2026-12-02 定的）：XP（5.1）SP3，Server 2003 / XP x64（5.2）SP2，Vista / Server 2008（6.0）SP2，7 及以后不管，2000 及更老不行。用 ntdll 的 RtlGetVersion 读版本（兼容模式骗不了它）；不够时弹框 "<程序> needs Windows Vista / Windows Server 2008 Service Pack 2. Please install Service Pack 2 and start <程序> again."，然后退出（退出码 1）。做程序的入口点（MSVC `/ENTRY:cowkitServicePackWinMainEntry`，MinGW `-Wl,-e,cowkitServicePackWinMainEntry`，i686 前面加 `_`），所以在 C 运行库和 Qt 启动之前就查（它们可能已经要调用老 SP 没有的函数）；查过再交给运行库自己的入口 WinMainCRTStartup / mainCRTStartup。程序自己定义 `extern "C" const wchar_t* cowkitServicePackProgramName( void )`（弹框里的名字）。不用 C 运行库、不用静态数据，编的时候不要栈保护（MSVC `/GS-`）。老 SP 没有的函数不能直接导入（不然 Windows 在检查之前就拒绝加载）：交给 xpthunk 的槽。Consed 的 Qt 6 Vista / XP 版用 |
| `cowkit_win32/shlobj_qt.h` | `cowkit::win32::soClassicBrowseForFolder` | 经典的 Windows 文件夹选择框（SHBrowseForFolderW：一棵文件夹树，带"新建文件夹"），从给的文件夹开始（BFFM_INITIALIZED 时选上），返回选的文件夹，取消返回空字符串。QFileDialog::getExistingDirectory 给的是新式的资源管理器样子的那个。Consed 在 Windows 上从资源管理器启动时先用它选 ace 文件所在的文件夹。搬的办法在 `tools/move_from_consed/move_win32.py` |

## 在别的项目里用
整个目录连版本号拷进项目的 `third_party/`（像 samtools 那样，升级时换文件夹、改一行路径），在 CMake 里：
```cmake
set(COWKIT_QT ON CACHE BOOL "" FORCE)         # 要 cowkit_juce_qt 时
set(COWKIT_ORIGINALS ON CACHE BOOL "" FORCE)   # 要 cowkit_originals 时
set(COWKIT_MOTIF ON CACHE BOOL "" FORCE)       # 要 cowkit_motif 时（0.22.0）
set(COWKIT_ORIGINALS_SLOTS ON CACHE BOOL "" FORCE)   # 要 cowkit_originals/slots 时（要 Qt 6 Multimedia、Network）
set(COWKIT_POSIX ON CACHE BOOL "" FORCE)        # 要 cowkit_posix 时
set(COWKIT_POSIX_MSVC_HEADERS ON CACHE BOOL "" FORCE)   # MSVC 下要 unistd.h 等和强制的 msvcPosix.h 时
set(COWKIT_WIN32 ON CACHE BOOL "" FORCE)        # 要 cowkit_win32 时（Windows；库 cowkit_win32_qt）
add_subdirectory(third_party/cowkit_0.39.03)
target_link_libraries(音频的目标 PRIVATE cowkit_juce)              # 只用标准库
target_link_libraries(界面的目标 PRIVATE cowkit_juce_qt cowkit_originals)
```
代码里写路径的全名，类在各层自己的命名空间：
```cpp
#include <cowkit_juce/juce_audio_basics/midi/MidiMessage.h>     // cowkit::juce::MidiMessage
#include <cowkit_juce/juce_gui_basics/widgets/Slider_qt.h>      // cowkit::juce::Slider
#include <cowkit_originals/theme/UiTheme_qt.h>                   // cowkit::originals::UiTheme
#include <cowkit_motif/Xm/DrawingA_qt.h>                         // cowkit::motif::XmDrawingArea
#include <cowkit_win32/shlobj_qt.h>                              // cowkit::win32::soClassicBrowseForFolder
```
CMake 开关：

| 开关 | 默认（单独编 / 作为子目录） | 编什么 |
|---|---|---|
| `COWKIT_JUCE` | 开 / 开 | `cowkit_juce` |
| `COWKIT_QT` | 开 / 关 | 每个开着的层里带 `_qt` 的那半（现在是 `cowkit_juce_qt`），要 Qt 6 Gui、Widgets、Network（0.25.0：URL） |
| `COWKIT_ORIGINALS` | 开 / 关 | `cowkit_originals`，要 Qt 6 Widgets（Qt 5 编其中能编的，见"Qt 5"） |
| `COWKIT_MOTIF` | 开 / 关 | `cowkit_motif`，要 Qt Widgets（0.16.3；0.16.15 起 Qt 5 也行） |
| `COWKIT_POSIX` | 开 / 关 | `cowkit_posix`，不要 Qt（0.16.6） |
| `COWKIT_WIN32` | 开 / 关 | `cowkit_win32_qt`，只在 Windows 上编，要 Qt Widgets（0.16.8；0.16.15 起 Qt 5 也行） |
| `COWKIT_POSIX_MSVC_HEADERS` | 关 | MSVC 下把 `cowkit_posix/msvc` 加进用 cowkit_posix 的目标的头文件路径，并强制 include msvcPosix.h（它定义 off_t、strcasecmp 等宏，所以默认关） |
| `COWKIT_ORIGINALS_RHI` | Qt 6.7 以上开 | cowkit_originals 的 HDR 窗口（要 Qt 的 GuiPrivate） |
| `COWKIT_ORIGINALS_WIN11` | Windows + Qt 6.7 以上开 | cowkit_originals 的 Windows 11 效果（运行时决定，Windows 10 上什么都不做；0.16.3 以前默认关、程序在 Windows 10 上拒绝运行） |
| `COWKIT_ORIGINALS_SLOTS` | 有 Qt 6 Multimedia 和 Network 时开 / 关 | cowkit_originals/slots（0.16.4） |
| `COWKIT_QT_MAJOR` | 6 | 要 Qt 的部分用哪个 Qt：6 或 5（0.16.15；见下面"Qt 5"） |
| `COWKIT_ORIGINALS_WIN7` | Windows + Qt 5（有 WinExtras）开 | cowkit_originals 的 win7_qt（0.16.15） |
| `COWKIT_WIN32_XPTHUNK` | MinGW 且 COWKIT_WIN32 开时开 | `cowkit_win32_xpthunk` 对象库和它的两个测试程序（0.16.15；不要 Qt：只要它时 `-DCOWKIT_WIN32=OFF -DCOWKIT_WIN32_XPTHUNK=ON`）。0.16.16 起 MSVC 也行，但默认关：给 XP / Vista 编时自己打开（要 MASM，VS 自带） |
| `COWKIT_WIN32_SERVICEPACK` | Windows（MinGW / MSVC）开 | `cowkit_win32_servicepack` 静态库和它的两个入口测试程序（控制台、GUI；0.23.6；不要 Qt：只要它时 `-DCOWKIT_WIN32=OFF -DCOWKIT_WIN32_SERVICEPACK=ON`） |
| `COWKIT_BUILD_TESTS` | 开 / 关 | 测试程序（要 Qt Test；0.23.6 起也编 versionhelpers_sp 的规则测试，不要 Qt） |

### XP / Vista：MSVC 编的 xpthunk（0.16.16 起）
给 Qt 6 的 XP 版（32 位）和 Vista 版（64 位，Vista / 7 都能跑）用。在 VS 的 **x86 Native Tools Command Prompt**（XP）或 **x64 Native Tools Command Prompt**（Vista）里：
```bat
cd /d G:\dev\cowkit_0.39.03\cowkit_win32\xpthunk\msvc
build_msvc.bat
```
它编出 `x86\xpthunk_msvc.lib`（或 `x64\`）和两个测试程序，每个测试跑两遍（系统自己的函数、`COWKIT_XPTHUNK_FALLBACK=1` 时猫包的替代），最后说 `all six test runs: all ok`（0.23.6 起还编 `versionhelpers_sp.lib` 和它的两个入口测试程序，跑完共六次）。日志在同一个文件夹：`build.log`（所有编译信息，警告不藏）、`tests.log`、`imports.txt`（`dumpbin /imports`：MSVC 的静态运行库导入了什么，XP 上缺不缺，要拿它查）。
程序里怎么用：链接时加 `/WHOLEARCHIVE:xpthunk_msvc.lib`（放在系统的导入库前面也行，WHOLEARCHIVE 保证每个槽都在），用静态运行库 `/MT`，XP 版再加 `/SUBSYSTEM:WINDOWS,5.01`（控制台程序 `CONSOLE,5.01`）。Qt 自己也要这样编（静态的 Qt 6，每个模块都链上它），还要关掉 D3D12 和系统的 ICU；XP 上 Qt 6 要用 GDI 画字：`-platform windows:fontengine=gdi`。详见 `cowkit_win32/xpthunk/README.md` 的 "MSVC"。

### Qt 5（0.16.15 起）
`-DCOWKIT_QT_MAJOR=5` 用 Qt 5（5.15）编要 Qt 的部分：Consed 的 Qt 5 版（VS2019 的 Windows 7 版、XP 版）用。用 Qt 5.15.13（Linux）和 Qt 5.15.2（MinGW i686 交叉编译）实际编过：
- **能用 Qt 5 的**：cowkit_motif、cowkit_posix、cowkit_win32（shlobj_qt），cowkit_originals 里的 UiSettings、UiTheme、UiFontPreference、appLog、appHomeAppData、WslRunner，还有只能用 Qt 5 的 win7_qt。测试都过（Linux：juce、originals、posix、motif 四个程序全过）。
- **只能用 Qt 6 的，用 Qt 5 时 CMake 自动不编、说一句**：cowkit_juce_qt（QMouseEvent::position、QList 当 QVector 用……）；cowkit_originals 的 rhiCornerSwitch_qt、rhiPerfOverlay_qt、NativeWindowVisibility_qt（QNativeInterface 等）、WidgetTreeInput_qt（Qt 6 的私有函数）、slots（Qt 6 Multimedia）、HDR 窗口和 win11_qt（Qt 6.7）；deploy 的脚本（打包 Qt 6）。
- 资源（字体、着色器）：Qt 6 的 `qt_add_resources( 目标 … )` Qt 5 没有，CMake 里的 `cowkit_add_resources` 用 Qt 5 时写一个 .qrc 再编。
- 用 Qt 5 时库要用到的 Qt 名字都是 `Qt5::…`（CMake 里写成 `Qt${COWKIT_QT_MAJOR}::…`）。

`COWKIT_ORIGINALS_WIDGET_TREE_INPUT`（宏和 CMake 变量）告诉用它的程序这次编没编 WidgetTreeInputQt（Qt 没带私有头文件、或者低于 6.5 时不编）。

Vital 1.0.6.83 用 `third_party/cowkit_0.37.0`（两支合并），1.0.6.84 起用 0.37.1，1.0.6.85 起用 0.37.2。更早：Vital 1.0.6.54 起用 `third_party/cowkit_0.28.0`（1.0.6.53 用 0.27.0，1.0.6.51–52 用 0.26.0，1.0.6.49–50 用 0.25.0，1.0.6.48 用 0.24.0，1.0.6.47 用 0.23.0，1.0.6.46 用 0.22.0，1.0.6.45 用 0.21.0，1.0.6.40–44 用 0.20.0，1.0.6.37–39 用 0.19.0，1.0.6.36 用 0.18.0，1.0.6.35 用 0.17.0，1.0.6.34 用 0.16.0）：`cowkit_juce`（合成部分）、`cowkit_juce_qt` 和 `cowkit_originals`（界面；HDR 窗口不编：`COWKIT_ORIGINALS_RHI=OFF`）。

Consed 的 Motif 线（MSVC + CMake，tier 3b）从 consed29_motif_qt3b_m5_03 起用 `third_party/cowkit_0.37.2`（m5_04 起 0.37.3） 里的 cowkit_x11 和 cowkit_posix/prelude（m5_04 以前目录直接引用，Consed 自己编）。**m5_05 起用 0.37.4，`add_subdirectory`**（m5_07 起 0.37.5，m5_08 起 0.37.6，m6_01 起 0.37.7，m6_02 起 0.37.8，m6_04 起 0.37.9，m6_05 起 0.37.10，3a_m1_01 起 0.37.11，3a_m2_01 起 0.37.12，3a_m2_02 起 0.37.13，3a_m3_01 起 0.37.14，3a_m4_01 起 0.37.15，3a_m5_01 起 0.37.16，3a_m6_01 起 0.37.17，3a_m7_01 起 0.37.18，3a_m8_01 起 0.37.19，qt3b_m6_07 起 0.37.20，3a_m8_02 / qt3b_m6_08 起 0.37.21，3a_m8_03 起 0.37.22，3a_m8_04 起 0.37.23）。0.37.23.01 / .02 是在 XEphem 的 C++17 移植里做的（见 CHANGES），Consed 拿去以后出 0.37.24：
```cmake
enable_testing()
set(COWKIT_JUCE OFF CACHE BOOL "" FORCE)
set(COWKIT_X11 ON CACHE BOOL "" FORCE)
set(COWKIT_X11_LIBX11_DIR ${CMAKE_SOURCE_DIR}/third_party/x11 CACHE PATH "" FORCE)
set(COWKIT_X11_TESTS ON CACHE BOOL "" FORCE)
add_subdirectory(third_party/cowkit_0.39.03 cowkit)
add_library(X11 ALIAS cowkit_x11)                       # Xt、Motif、Consed 照旧链 X11
add_library(Xext ALIAS cowkit_x11_xext)
add_library(cowkit_posix_compat ALIAS cowkit_posix_prelude)
```

### cowkit_x11（0.37.4 起猫包自己编）
| 选项 | 默认 | 作用 |
|---|---|---|
| `COWKIT_X11` | OFF | 编 cowkit_x11（要 Qt 6 Gui） |
| `COWKIT_X11_LIBX11_DIR` | （空，必须给） | libX11 源码树，布局同 VcXsrv / Consed 的 third_party/x11（include/、generated/、libX11/src/、libX11/modules/） |
| `COWKIT_X11_BACKEND` | QT | 窗口那一半（0.37.11 起分两半，core/backend_draw.h）：QT = tier 3b（Qt 6 窗口，qt/backend_qt.cpp）；WIN32 = tier 3a（Win32 窗口，GDI 的 StretchDIBits 出图，win32/backend_win32.cpp，只在 Windows）。画图那一半：QT 是 QPainter（qt/draw_qt.cpp）；WIN32 见下一行（GDI 一块块接手，全接完就没有 Qt） |
| `COWKIT_X11_WIN32_DRAW` | GDI_QPAINTER | WIN32 后端的画图（0.37.12 起；0.37.13 改名；0.37.17 GDI 成真）：**GDI** = 只用 GDI、不带 Qt（3a 本身，MINE 名副其实：win32/draw_gdi_only.cpp；Qt 不找也不链接）。后端只剩填充、复制、CopyPlane、读写像素——线、多边形、圆弧由 core 按 X 服务器的规则算（xraster.cpp、core/mi），文字由 core 用 X 字体自己的位图画（core/text.cpp，经 PaintState::textMask 填充）。GDI_QPAINTER = 同样全用 GDI，surface 同时给 QPainter 看，运行时 `COWKIT_X11_GDI_CHECK=1` 每次 GDI 画完再用 QPainter 画一遍比对，退出时打印 "N calls, M differed"。QPAINTER = 只用 QPainter。（CowKit 自己的默认仍是 GDI_QPAINTER；Consed 3a_m6_01 起默认 GDI） |
| `COWKIT_X11_WIN32RHI` | ON | WIN32 后端（0.37.18）：编 Win32RHI，窗口优先用 Direct3D 11 出图（GDI 照样画；0.37.19：11 起不来依次试 Direct3D 12、OpenGL、9），都起不来或运行中坏了就 GDI 出图。运行时 `COWKIT_X11_RHI=off\|d3d11\|d3d12\|opengl\|d3d9` 强制；否则存下的选择（Graphics API 菜单）；否则自动。opengl32.dll / d3d9.dll / d3d11.dll / d3d12.dll / dxgi.dll / d3dcompiler_47.dll 运行时才找，程序导入表不变 |
| `COWKIT_X11_RHI` | ON（0.37.7 起；0.37.10 起程序可存用户的选择：CowkitX11SetSettings / CowkitX11SetSavedPresenter，QSettings 的 rhiBackend，跟 Consed Qt6 线一样；环境变量优先；测试用 COWKIT_X11_SETTINGS_INI） | QT 后端编 QRhi 出图那条路（编进去就优先用，QPainter 那条总在）。要 Qt 6.6+ 和 Qt6::GuiPrivate，没有就自己关掉、配置时说一声。运行时环境变量 `COWKIT_X11_RHI=auto|off|d3d11|d3d12|vulkan|opengl|metal`；软件渲染（WARP、llvmpipe 等）默认不用、走 QPainter，`COWKIT_X11_RHI_SOFTWARE=1` 才用 |
| `COWKIT_X11_TESTS` | 顶层时 ON | x3btest、xdifftest，加进 ctest（输出在顶层编译文件夹） |
| `COWKIT_X11_DATA_DIR` | 空 | 单独编时给一个有 Xlib 的 locale/ 和 XKeysymDB 的文件夹，拷到测试程序旁边 |
| `COWKIT_POSIX_PRELUDE` | OFF | 编 cowkit_posix/prelude（只 Windows）；COWKIT_X11 在 Windows 上会自己带上 |
| `COWKIT_X11_EXTRA_INCLUDE_DIRS` / `_EXTRA_SOURCES` / `_EXCLUDE_SOURCES` / `_TEST_LINK_OPTIONS` | 空 | 只在 libX11 树缺东西的地方试编用（比如 Linux 上换 config.h），Windows 上都不用 |

目标：`cowkit_x11`（程序的 libX11：130 个照原样编的 libX11 文件 + cowkit_x11）、`cowkit_x11_xext`（SHAPE 空壳）、`cowkit_posix_prelude`、`cowkit_posix_prelude_forced`（同上，再用 /FI 强制 include cowkit_posix_prelude.h）、`cowkit_x11_header_check`（头文件规矩，每次编都查）。文件、宏、编译选项和 Consed m5_04 自己编的时候一样，只是挪了地方。

单独编、测（x64 Native Tools Command Prompt for VS 2026；libX11 树和 locale 借 Consed m6_05 的）：
```
set DL=D:\BaiduNetdiskDownload
G:
cd \dev
tar -xzf "%DL%\cowkit_0.39.03.tar.gz"
cd cowkit_0.39.03
cmake -S . -B build_x11 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\6.12.0\msvc2022_64 -DCOWKIT_JUCE=OFF -DCOWKIT_QT=OFF -DCOWKIT_ORIGINALS=OFF -DCOWKIT_MOTIF=OFF -DCOWKIT_POSIX=OFF -DCOWKIT_WIN32=OFF -DCOWKIT_BUILD_TESTS=OFF -DCOWKIT_JUCE_AUDIO_DEVICES=OFF -DCOWKIT_X11=ON -DCOWKIT_X11_LIBX11_DIR=G:/dev/consed29_motif_qt3b_m6_05/third_party/x11 -DCOWKIT_X11_DATA_DIR=G:/dev/consed29_motif_qt3b_m6_05 > configure_x11.log 2>&1
cmake --build build_x11 -- -k 0 > build_x11.log 2>&1
findstr /c:"error C" /c:"error LNK" /c:"FAILED:" /c:"header rule" build_x11.log
find /c "warning C" build_x11.log
cd build_x11
ctest --output-on-failure > ..\ctest_x11.log 2>&1
type ..\ctest_x11.log
cd ..
```
0.37.35.08 起多一项 cowkit_x11_xgraphicstest（性能显示、HDR 角）。ctest 4 项（0.37.7 起）：cowkit_x11_x3btest、cowkit_x11_xdifftest、cowkit_x11_xpresenttest（QRhi）、cowkit_x11_xpresenttest_qpainter（COWKIT_X11_RHI=off）。xpresenttest 开真窗口、截屏对比，桌面锁着或最小化时可能 SKIP。
Linux 上（Qt 6.8.3，offscreen）这样编过、ctest 都过；要用 `COWKIT_X11_EXTRA_*` 换掉那棵 Windows 配置的 libX11 树里的 config.h、imTrans.c（见 CHANGES 0.37.4）。
0.37.23.01：用 GCC / Clang 自己编 Xt、Motif 的程序，给它们也加 `-fno-strict-aliasing`（不加的话 Motif 在 -O2 下崩在 XmString.c），GCC 下再加 `-include stdint.h`；链接加 `-Wl,--exclude-libs,ALL`。现成的例子：XEphem C++17 移植版（xephem-cpp17_4.3.0.05 起）的 cowkit/cowkit.cmake。ctest 多一项 cowkit_x11_xephemtest。

Consed 29.2.5.68 起用 `third_party/cowkit_0.23.1`（29.2.5.67 用 0.23.0，29.2.5.64–66 用 Consed 那一支的 0.16.3）；Consed 的 skeleton.pro 还不编猫包（移植版还用自己的那几份，见 Consed 的 third_party/README.txt）。

## Windows 单独编译和测试
（0.32.1 起：版本号在 `VERSION.txt`——Windows 的文件名不分大小写，原来的 `VERSION` 会被 MSVC 的 `#include <version>` 当成标准头文件；include `windows.h` 之前都要 `#define NOMINMAX`。）
编一遍（0.16.6 起 win11_qt 在默认的编译里，不用另外编 `build-win11`；Qt 6.12 会带上 HDR 窗口；slots 要 Qt 安装器里勾了 Qt Multimedia）。测试的设置写进临时文件夹的 ini 文件，不碰注册表；和 Consed 原文件的对照（consed_diff）只在 Linux 跑，因为 Consed 自己的代码在 Windows 上一定写注册表里你真正的 Consed 设置。
```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
$env:Path = ($env:Path -split ';' | Where-Object { $_ -notmatch 'msys64|mingw|cygwin' }) -join ';'
[Console]::OutputEncoding = [Text.UTF8Encoding]::new()
New-Item -ItemType Directory -Force C:\dev\logs | Out-Null
Set-Location C:\dev
Copy-Item (Get-ChildItem $env:USERPROFILE\Downloads\cowkit_*.tar.gz | Sort-Object LastWriteTime | Select-Object -Last 1).FullName C:\dev\
tar -xzf D:\BaiduNetdiskDownload\cowkit_0.39.03.tar.gz -C G:\dev
Set-Location G:\dev\cowkit_0.39.03
cmd /c "cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\6.12.0\msvc2022_64 -DCMAKE_IGNORE_PREFIX_PATH=C:/msys64;C:/msys64/mingw64;C:/msys64/ucrt64;C:/msys64/usr 2>&1" | Tee-Object -FilePath C:\dev\logs\cowkit-0.37.23-configure.log
cmd /c "cmake --build build 2>&1" | Tee-Object -FilePath C:\dev\logs\cowkit-0.37.23-build.log
(Select-String -Path C:\dev\logs\cowkit-0.37.23-build.log -Pattern 'warning (C|LNK|D)\d').Count
(Select-String -Path C:\dev\logs\cowkit-0.37.23-build.log -Pattern 'error (C|LNK)\d|fatal error').Count
(Select-String -Path C:\dev\logs\cowkit-0.37.23-build.log -Pattern 'rhiHdr_qt.cpp').Count
(Select-String -Path C:\dev\logs\cowkit-0.37.23-build.log -Pattern 'win11_qt.cpp').Count
(Select-String -Path C:\dev\logs\cowkit-0.37.23-build.log -Pattern 'MusicSlotWidget_qt.cpp').Count
(Select-String -Path C:\dev\logs\cowkit-0.37.23-build.log -Pattern 'shlobj_qt.cpp').Count
(Select-String -Path C:\dev\logs\cowkit-0.37.23-build.log -Pattern 'versionhelpers_sp\.cpp').Count
(Select-String -Path C:\dev\logs\cowkit-0.37.23-configure.log -Pattern 'WidgetTreeInputQt left out').Count
$env:Path = "C:\Qt\6.12.0\msvc2022_64\bin;$env:Path"
$env:QT_QPA_PLATFORM = "offscreen"
cmd /c "build\cowkit_juce_tests.exe 2>&1" | Tee-Object -FilePath C:\dev\logs\cowkit-0.37.23-juce-tests.log
cmd /c "build\cowkit_juce_qt_tests.exe 2>&1" | Tee-Object -FilePath C:\dev\logs\cowkit-0.37.23-juce-qt-tests.log
cmd /c "build\cowkit_originals_tests.exe 2>&1" | Tee-Object -FilePath C:\dev\logs\cowkit-0.37.23-originals-tests.log
cmd /c "build\cowkit_motif_tests.exe 2>&1" | Tee-Object -FilePath C:\dev\logs\cowkit-0.37.23-motif-tests.log
cmd /c "build\cowkit_posix_tests.exe 2>&1" | Tee-Object -FilePath C:\dev\logs\cowkit-0.37.23-posix-tests.log
(Select-String -Path C:\dev\logs\cowkit-0.37.23-juce-tests.log -Pattern 'Totals: \d+ passed, 0 failed').Count
(Select-String -Path C:\dev\logs\cowkit-0.37.23-juce-qt-tests.log -Pattern 'Totals: \d+ passed, 0 failed').Count
(Select-String -Path C:\dev\logs\cowkit-0.37.23-originals-tests.log -Pattern 'Totals: \d+ passed, 0 failed').Count
(Select-String -Path C:\dev\logs\cowkit-0.37.23-motif-tests.log -Pattern 'Totals: \d+ passed, 0 failed').Count
(Select-String -Path C:\dev\logs\cowkit-0.37.23-posix-tests.log -Pattern 'Totals: \d+ passed, 0 failed').Count
Remove-Item Env:QT_QPA_PLATFORM
cmd /c "build\cowkit_win32_tests.exe 2>&1" | Tee-Object -FilePath C:\dev\logs\cowkit-0.37.23-win32-tests.log
(Select-String -Path C:\dev\logs\cowkit-0.37.23-win32-tests.log -Pattern 'Totals: \d+ passed, 0 failed').Count
powershell -NoProfile -ExecutionPolicy Bypass -File cowkit_originals\tests\deploy_msvc_test.ps1 C:\dev\cowkit_0.37.23 | Tee-Object -FilePath C:\dev\logs\cowkit-0.37.23-deploy-msvc-test.log
(Select-String -Path C:\dev\logs\cowkit-0.37.23-deploy-msvc-test.log -Pattern 'Totals: \d+ passed, 0 failed').Count
```

Windows PowerShell 5.1 的 `Tee-Object` 写出来的 log 是 UTF-16，`findstr` 读不出来（数出来总是 0）；数 log 里的东西用上面的 `Select-String`，或者 cmd 的 `find /c "warning C" 文件`（先用 `find /c` 数一个一定在里面的文件名，确认读得到）。
数字应该依次是：`0`（警告）、`0`（错误）、`1`（HDR 窗口编了）、`1`（win11 编了）、`1`（slots 编了）、`1`（cowkit_win32 编了）、`1`（cowkit_win32_servicepack 编了，0.23.6）、`0`（WidgetTreeInputQt 编了，没有被略过）、`8`、`16`、`12`、`11`、`3`（五个测试程序里每个测试类都没有失败；cowkit_originals_tests 0.16.8 起多了 WslRunnerTest：装了 WSL 时它真在 WSL 里跑命令，没装就跳过那几项；cowkit_posix_tests 的 3 个类里有 MSVC 头文件的测试和真结束进程树的测试，只在 Windows 上跑）、`1`（cowkit_win32_tests：真的文件夹选择框会在屏幕上闪几下，测试自己按确定 / 取消，**测试时别动鼠标键盘**；它不用 offscreen，所以先去掉 QT_QPA_PLATFORM）、`1`（deploy_msvc_test：打包脚本里不用 VS / Qt / Inno Setup 就能跑的部分）。

**一步做完上面所有的（0.16.9 起）**：`powershell -NoProfile -ExecutionPolicy Bypass -File C:\dev\cowkit_0.37.23\tools\cowkit_test_windows.ps1`（它自己找 Downloads 里最新的包；解压过的话加 `-Package` 指给它，或者先把 tools 里的这个文件拷到 Downloads 再跑）：最后一张表写每一项的预期和实际，存在 `C:\dev\logs\cowkit-0.37.23-summary.log`。

**打包脚本和 Consed 自己的对照（Windows，要编好的 Consed 树）**：在 VS 的 x64 Native Tools 命令行里、Qt 的 bin 在 PATH 上时：
```bat
powershell -NoProfile -ExecutionPolicy Bypass -File C:\dev\cowkit_0.37.23\cowkit_originals\tests\consed_diff\deploy_msvc_consed_compare.ps1 -Consed <编好的 Consed 树> -CowKit C:\dev\cowkit_0.37.23 -ConsedHome $env:USERPROFILE\Documents\consed_home\win_x64
```
最后一行是 `SAME` 就是两边做出来的文件夹一样（.bat 去掉 rem 行比）。安装包不比（Inno Setup 的输出带时间），两边各加 `-s` 编一次，看 app.iss 能编过。
（在 Vital 里一起编、一起跑的话不用另外编这个包：Vital 的 Windows 步骤里有这三个测试程序。）

## Linux
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build 2>&1 | tee build.log
python3 -I tools/qt_namespace_check.py build --negative   # 0.10.1：Qt 编在命名空间里时也编得过
./build/cowkit_juce_tests
QT_QPA_PLATFORM=offscreen ./build/cowkit_juce_qt_tests
QT_QPA_PLATFORM=offscreen ./build/cowkit_originals_tests
QT_QPA_PLATFORM=offscreen ./build/cowkit_motif_tests
./build/cowkit_posix_tests
bash cowkit_originals/tests/deploy_linux_test.sh . build/cowkit_motif_tests $(command -v qmake6)   # 0.16.9：打包脚本（要 dpkg-deb）；0.16.13 起打包的是 cowkit_motif_tests（不带 Qt Multimedia）
# 0.16.15：用 Qt 5 编（能用 Qt 5 的那几层，见"Qt 5"）
cmake -S . -B build5 -G Ninja -DCOWKIT_QT_MAJOR=5 && cmake --build build5 2>&1 | tee build5.log && (cd build5 && QT_QPA_PLATFORM=offscreen ctest)
# 0.16.15：xpthunk（MinGW-w64 i686 交叉编译，不要 Qt；工具链文件写 i686-w64-mingw32-gcc / g++）
cmake -S . -B buildxp -G Ninja -DCMAKE_TOOLCHAIN_FILE=mingw-i686.cmake -DCOWKIT_JUCE=OFF -DCOWKIT_ORIGINALS=OFF -DCOWKIT_MOTIF=OFF -DCOWKIT_POSIX=OFF -DCOWKIT_WIN32=OFF -DCOWKIT_WIN32_XPTHUNK=ON -DCOWKIT_BUILD_TESTS=OFF && cmake --build buildxp
python3 -I cowkit_win32/xpthunk/tools/imports.py buildxp/cowkit_win32_xpthunk_test.exe > imports.txt   # 只导入 kernel32、msvcrt、ole32
# 和 Consed 原文件对照（要 Consed 29 的源码树）：
cmake -S . -B build -DCOWKIT_CONSED_DIR=/path/to/skeleton29_v29.2.5.67 && cmake --build build && (cd build && ctest)
```
