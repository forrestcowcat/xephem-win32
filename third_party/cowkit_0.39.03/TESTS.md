# CowKit 测试清单和记录

## 0.39.03 · deploy_yours.sh

### 要测的
1. XEphem（设置在 ~/.xephem）、Nestopia（设置在程序旁边）各打一次包；.tar.gz 解到别处能跑；.deb 装上、菜单里有、能跑、能卸。
2. 普通用户（不是 root）跑装好的 Nestopia：设置存得住，升级后还在。
3. **Forrest**：WSL 里装两个 .deb；真 Ubuntu 24.04。

### 实际测过的（Linux，2026-12-25）
1. XEphem 4.3.0.74、Nestopia 1.540.120：编译 0 警告；两个 .deb 装上、/usr/bin 的命令能跑、dpkg -r 卸干净；XEphem 的 .tar.gz 解到别处能跑（Nestopia 的没跑）。菜单没看（Xvfb 没有桌面）。
2. 新建的普通用户跑：Nestopia 在 ~/.local/share/nestopia140-win32 里有自己的一份；把版本号改旧再开，程序换新，存档还在。
3. README 的本地链接都对得上（脚本查）。
4. 没测：真 Ubuntu 桌面、WSL 里装、aarch64、别的发行版。库的代码跟 0.39.02 一样，没重跑全套。

## 0.39.02 · 安卓桌面的接口、Windows 测试脚本

### 要测的
1. 五个头文件单独各编一遍，0 警告；跟 cowkit_winapi 的 core/backend.h 放在一起不打架。
2. 库没变：源码除头文件、文档、测试脚本外跟 0.39.01 一样；xcb 全套测试。
3. **Windows（Forrest）**：tools/cowkit_test_windows.ps1 能跑起来。

### 实际测过的（Linux，2026-12-25）
1. GCC 13 和 MinGW-w64 13 各编一遍：0 警告。跟 core/backend.h 一起编，不打架。
2. 跟 0.39.01 比，源码只多 desk/ 五个头文件，PulseStream.h 改了一句注释；xcb 22/22，0 警告。
3. 脚本的大括号数对上了（0.39.01 是 229 对 228）。这台机器没有 PowerShell，没跑过。

## 0.39.01 · 主线 0.38.16 + Vital 0.39.00

### 要测的
1. Linux：整个猫包单独编、ctest；qt_namespace_check（主线 0.38.01–0.38.16 新加的文件也要守命名空间的规矩）。
2. YOURS 两个后端的全套测试（xcb、qt），ASan/UBSan。
3. Nestopia 1.40、XEphem 换进 0.39.01：全新编译 0 警告，菜单和按键照旧。
4. **Vital 那边**：把 0.39.00 换成 0.39.01，全套和 render MD5 不变。
5. **Windows（Forrest）**：Vital 用 0.39.01 编得过、0 警告。

### 实际测过的（Linux，Qt 6.8.3，2026-12-25）
1. 猫包单独编：Qt 6.8.3 上 3 个文件编不过（WidgetTreeInput_qt.cpp 和拖放的测试）：QDragEnterEvent / QDragMoveEvent 收 QPointF 的构造函数 6.8.3 没有，0.39.00 自己在 6.8.3 上也一样；Forrest 用 6.12.0。在临时副本里换成旧写法后 juce_qt 25 个类、originals 13 个类全过（包里的源码没改）。deploy_linux_test 挂 2 项 cross（这台机器一直这样，见 0.39.00）；cowkit_sound_smoke 在这里挂：声卡是 ALSA 的 null，不按时间走。
2. qt_namespace_check：查了 173 个文件，没有一个因为命名空间出错；17 个没查成：3 个是上面的构造函数，14 个测试文件缺 moc（同一个原因没生成），这 14 个和 0.39.00 里的一样。反面对照照样挂。
3. YOURS：xcb 22/22，qt 24/24（ASan/UBSan）。
4. Nestopia 1.540.119、XEphem：全新克隆上盖包、全新编译，结果见它们各自的文档。
5. 没测：Qt 6.12、Windows、Vital。

## 0.39.00

### 要测的
1. Linux：单独编 0 警告、ctest 全过；换进 Vital 1.0.6.91，全套照旧过，render MD5 不变。
2. Qt 编在命名空间里：qt_namespace_check；按 Windows 的头文件（Qt 6.12.0，MinGW-w64）查语法，带和不带 QT_NAMESPACE 各一遍。反面对照：0.38.00 要挂。
3. **Windows（Forrest）**：Vital 1.0.6.91 两份都编得过、0 警告；cowkit_juce_qt_tests 25 个类、cowkit_originals_tests 13 个类。

### 实际测过的（Linux，2026-12-24）
1. 单独编（全部默认层，Qt 6.12.0）0 警告，ctest 9/9 过（deploy_linux_test 也全过，主线那边挂的 2 项在这里不挂）。Vital 1.0.6.91：全新编译 0 警告，v051 全套 20 项 rc 全 0，render MD5 不变；juce 10、juce_qt 25、originals 13 个类（offscreen、xcb 都过）。
2. 128 个文件按 Windows 的 Qt 6.12.0 头文件查语法（MinGW-w64，-Wall -Wextra -Wfloat-conversion）：带和不带 QT_NAMESPACE 都 0 错误 0 警告。反面对照：0.38.00 带 QT_NAMESPACE 时 4 个文件编译出错（DialogUnits、ColorDialog、KeyMessages、WindowDrops）。17 个头文件单独各编一遍，带和不带都过（android、x11 的只查了头文件，没编它们的 .cpp）。项目标准的转换参数：127 个文件只有 ComponentFunctions_qt.cpp 一处，改了。
3. 等 Windows。

## 0.38.16 · 打开链接

| # | 要测的 | 结果 |
|---|---|---|
| M1 | WSL：XEphem 点太阳 → Play Endless Sun，Windows 的浏览器打开 Spotify | **待测** |
| M2 | WSL：XEphem 的 Help → Introduction 打开帮助页 | **待测** |
| M3 | 这边用假的 rundll32.exe、xdg-open、wslpath：链接、文件、带空格和 # 的 file://、设了 BROWSER、不在 WSL、都打不开 | 每种都走对了路，打不开时返回 31 |

## 0.38.15 · WSL 里直接跟 PulseAudio 说话

| # | 要测的 | 结果 |
|---|---|---|
| L1 | WSLg 上声音连着响 | Forrest 21:55：**没声，算 WSLg 的已知问题，先不修**。游戏开着时 pactl：没静音、没暂停，Buffer Latency 0，Sink Latency 1.28 秒（configured 0.08 秒）；同时 paplay 返回 0 |
| L2 | WSLg 上切出去再回来、点菜单不卡 | **待测** |
| L3 | WSLg 上退出不卡（0.38.14 已经好了） | Forrest 21:36："能马上退出"。这边服务器冻住时两次，0.8 秒内退干净 |
| L4 | 这边，WSLg 的声音模块，录 440 Hz，缓冲 84 / 120 / 200 / 300 | 都连续 |
| L5 | 这边，开关六次菜单；程序自己卡顿（最长 0.1 秒一次） | 200 毫秒缓冲都没断；0.38.14 卡顿时 10 秒里断 0.37 秒 |
| L6 | 这边，服务器每次停最长 80 毫秒、只跑 30 | 10 秒里断 2 秒：太慢的服务器还是救不了 |
| L7 | sound_sink_smoke 走 PulseAudio | 普通 PulseAudio、84 毫秒全过；200 毫秒和 WSLg 的模块上不过，因为测试按 84 毫秒的数算。走 ALSA 照旧全过（0.38.14） |

## 0.38.14 · 声音退回 0.38.10，退出不卡

| # | 要测的 | 结果 |
|---|---|---|
| K1 | WSLg 上声音连着响 | **待测** |
| K2 | WSLg 上退出、点菜单不卡 | **待测**。这边把 PulseAudio 冻住 4 秒：三次都在 0.8 秒内退干净（里面 0.7 秒是测试自己按键等的） |
| K3 | wsl --shutdown 后马上开，声音能接上 | **待测** |
| K4 | 这边录 440 Hz | 12 秒连续，开关六次菜单后也连续；sound_sink_smoke 在 ASan + UBSan 下全过 |

## 0.38.13 · 没声

| # | 要测的 | 结果 |
|---|---|---|
| J1 | WSLg 上声音连着响，HUD 一直是 `sound 83 ms` 左右 | **待测** |
| J2 | 重测：点菜单、全屏、换 ROM 后声音还在 | **待测** |
| J3 | 这边：让服务器只按 30 到 55 毫秒的整块要声音 | 旧版自己乱收（54 到 79），没收到 0；新版一直 83，一直在送 |
| J4 | 这边：Nestopia 在 WSLg 的声音模块上录 440 Hz | 连续；开关六次菜单后也连续；sound_sink_smoke 全过 |

## 0.38.12 · OpenGL 黑屏、没声、HUD

### 要测的
| # | 测什么 | 怎么算过 |
|---|---|---|
| H1 | WSLg，什么都不加，开 Nestopia | 有画面，没有 "Failed to attach to x11 shm" |
| H2 | WSLg，YOURS_RHI=opengl | 有画面，HUD 写 OpenGL，记下 FPS |
| H3 | WSLg 的声音 | 连着响，跟 0.38.10 一样 |
| H4 | COWKIT_SOUND_PIECE_MS=10 | 要是又没声，就证实是块太小 |
| H5 | HUD：点三角收起、再点出来；点左边箭头折起来；全屏 | 都对，不挡菜单 |
| H6 | 重测：菜单、改大小、对话框；XEphem | 同以前 |

### 实际测过的（2026-12-25）
| # | 结果 |
|---|---|
| Forrest，WSLg，0.38.11 | OpenGL 认到 D3D12（AMD Radeon），窗口全黑；YOURS_RHI=off 有画面，共享内存通了，声音大部分时候没有 |
| 黑屏 | 用 unshare -i 隔开进程间通信，重现了；修后 EGL、GLX 两种都跟 XPutImage 差 0 个像素 |
| 全套 | xcb + ASan + UBSan 22 / 22，隔开的再一遍 22 / 22；Qt 6.8.3 24 / 24 |
| 没声 | 编了 WSLg 自己的 module-rdp-sink，**没有重现**（缺 Windows 那一头）；新版在它上面录音连续，sound_sink_smoke 全过 |
| HUD | 数字、收起、出来、全屏看过；箭头没点 |

## 0.38.11 · Linux 的 OpenGL、声音的线程和延迟

### 要测的
| # | 测什么 | 怎么算过 |
|---|---|---|
| G1 | WSLg 上开 Nestopia，看终端第一行 | "YOURS: OpenGL on 显卡名"；没有的话写着为什么 |
| G2 | 有声音时点菜单 | 马上出来 |
| G3 | 声音延迟，`COWKIT_SOUND_REPORT=1` | 排队的声音五秒后降到 84 毫秒的一半左右，不断音 |
| G4 | 重测：改窗口大小、全屏来回、对话框、菜单伸出窗口外 | 不黑、不花 |
| G5 | 重测：XEphem（同一份猫包） | 同 0.38.10 |
| G6 | 真显卡的 Linux：Vulkan、OpenGL 各一遍 | 画面对，不卡 |

### 实际测过的（2026-12-25）
| # | 结果 |
|---|---|
| 全套 | xcb + ASan + UBSan 22 / 22，YOURS_SHM=off 再一遍 22 / 22；Qt 6.8.3 24 / 24 |
| G1 | llvmpipe 上 EGL、GLX 都行；Nestopia 四个画面跟 XPutImage 比，差 0 个像素。真显卡 **待测** |
| G2 | 把 PulseAudio 拖慢（每 66 毫秒只让它跑 6）：点 File 到菜单画出来，声音线程之前平均 29、最慢 78 毫秒，之后平均 7、最慢 19。WSLg **待测** |
| G3 | PulseAudio 录 440 Hz 30 秒，三遍：跟满缓冲录的一样，没有断；排队的从 65～75 毫秒降到 20～48 |
| 声音线程 | sound_sink_smoke 在 ASan + UBSan 下四遍全过；TSan 只报 libpulse 自己的一处 |

## 0.38.10 · WSL 的声音、打开文件的窗口

### 要测的
| # | 测什么 | 怎么算过 |
|---|---|---|
| P1 | WSLg 里开 Nestopia（装了 libasound2-plugins，不写 ~/.asoundrc） | 不弹 CreateSoundBuffer 的框，有声音，不断 |
| P2 | File → Open | 停在上次的文件夹，过滤器是 "All supported files"，.NES 也看得到 |
| P3 | 重测：保存（F5）、挑文件夹 | 停对地方 |

### 实际测过的（2026-12-25）
| # | 结果 |
|---|---|
| Forrest，WSLg，Windows 10，0.38.09 | 编过；菜单、About、打开文件都行，64-in-1 里的马里奥用键盘能玩；没有 Vulkan，走 XPutImage；没声音（这一版修） |
| P1 | Linux，没有声卡、只有一个 PulseAudio 服务：0.38.09 报的跟 Forrest 的一样；0.38.10 的 sound_sink_smoke 全 PASS；Nestopia 按 A 录到 440 Hz。真 WSLg **待测** |
| P2 P3 | zenity 4.0.1 上打开、保存过；挑文件夹没重看 |

## 0.38.09 · 整个 Windows 程序，Nestopia 1.40

### 要测的
| # | 测什么 | 怎么算过 |
|---|---|---|
| N1 | WSL 里编原版 Nestopia（NST_GUI=WIN32），WSLg 上开一个 ROM | 有画面、有声音、键盘能玩 |
| N2 | 手柄（要能读 /dev/input/event*，WSL 里一般没有） | Options → Input 里列得出来，能设 |
| N3 | 对话框：Options 九个、Launcher、About、License、Log | 都开得出来，字不挤 |
| N4 | 全屏 Alt+Enter 来回；Alt+1 到 Alt+4 | 没有标题栏，回来还在原位 |
| N5 | 真显卡的 Vulkan | 终端第一行 "YOURS: Vulkan on 显卡名" |
| N6 | 没装 zenity 时打开文件 | 我们自己的窗口出来 |
| N7 | 重测：XEphem 全部窗口（同一份猫包） | 同 0.38.08，窗口图标是 72 |
| N8 | 重测：菜单条、消息框、对话框里的 Tab、右 Shift | 同 0.38.08 |

### 实际测过的（Linux，2026-12-25，没有显卡、没有声卡、没有手柄）
| # | 结果 |
|---|---|
| 测试 | xcb 加 ASan+UBSan 21/21；Qt 6.8.3 offscreen 接手机桌面、加 ASan+UBSan 24/24。新的 programs_test 同一份在 Wine 9 上全过。PNG 用 Pillow 读回来一个像素不差 |
| N1 | Xvfb + openbox 过：自己做的小 ROM，八个键都到；60.5 FPS；录成 WAV、截成 PNG、存档读档都对。声音走 ALSA 的空设备，**没听过** |
| N3 N4 N6 | 过（xdotool 点的，大部分带 ASan+UBSan） |
| N5 | 只有 llvmpipe（CPU 的 Vulkan），过；真显卡**没测** |
| N2 | **没测** |
| N7 | 编过，0 警告；主窗口、Data Table、Sun 看过，别的窗口这一版没重看 |
| 没碰 | WSLg、真桌面、VcXsrv、安卓、MSVC |

## 0.38.08 · YOURS W8 补完，XEphem

### 要测的
| # | 测什么 | 怎么算过 |
|---|---|---|
| X1 | WSL 里编 XEphem 的 Win32 界面，WSLg 上开 | 主窗口和 View 里每个窗口都有画面 |
| X2 | 天图：拖、滚轮、右键菜单、图标上的提示 | 跟 Windows 版一样 |
| X3 | 菜单在屏幕边上、两块屏、缩放 125%/150% | 菜单贴着该在的位置 |
| X4 | 打开、保存文件（装 zenity） | 系统的对话框出来，选了有用 |
| X5 | 接 VcXsrv | 同 X1 |
| X6 | 下载星表（https）、INDI、FIFO | 有数据 |
| X7 | 重测：菜单和下拉（现在是单独窗口）、滚动条、Tab 次序（子窗口次序改了）、滚轮（归鼠标底下的窗口） | 同 0.38.06 |
| X8 | Windows MSVC 重编 XEphem（XPresenter、gfxwin、Fifo 的头动过） | 0 警告，画面不变 |

### 实际测过的（Linux，2026-12-25）
| # | 结果 |
|---|---|
| 测试 | xcb 加 ASan+UBSan 20/20；Qt 6.8.3 offscreen 接手机桌面、加 ASan+UBSan 23/23。新的 wider_test 同一份在 Wine 9 上全过 |
| X1 | Xvfb 上过：9 个 View 窗口、8 个 Tools、5 个 Data、Fonts、Colors、Save。带 ASan+UBSan，只有 X 老代码 mizerarc.c 报过两处负数左移（原来就有） |
| X2 | 过（xdotool 点的）：拖、滚轮缩放、右键菜单、提示 |
| X3 X4 X5 X6 | **没测** |
| X8 | MinGW 编过，0 警告，Wine 上主窗口正常；MSVC **没测** |

## 0.38.07 · SoundSink（AlsaSink、AaudioSink）

### 要测的
| # | 测什么 | 怎么算过 |
|---|---|---|
| S1 | cowkit_sound_smoke（有声音输出的机器） | 四行 PASS（放空、停了再开都在里面）、该拒绝的 PASS、最后 "SoundSink PASS" |
| S2 | cowkit_sound_smoke --listen | 三秒 440 Hz，听着不断、不爆 |
| S3 | cowkit_aaudio_test（要 -DCOWKIT_AAUDIO_INCLUDE=…/sysroot/usr/include） | "AaudioSink on the stand-in PASS" |
| S4 | 真手机：出声、拔插耳机、蓝牙 | 出声；拔了以后 lost()，重开接着响 |
| S5 | WSL、真 Linux 声卡 | 同 S1、S2 |
| S6 | WasapiSink 换了编的地方：Nestopia 的 WASAPI 版重编 | 编得过，声音和以前一样 |

### 实际测过的（Linux，2026-12-25）
| # | 结果 |
|---|---|
| S1 | PulseAudio 16.1 和 PipeWire 1.0.5，都接虚拟声卡，AlsaSink 带 ASan+UBSan：全过 |
| S2 | 录回来量的：2.9 秒，439.7–439.9 Hz，断口 0，没有跳变 |
| S3 | 过，带 ASan+UBSan。头文件是 AOSP 的真 AAudio.h，AAudio 本身是假的（tests/aaudio_stand_in_test.cpp） |
| S4 | **没测**：没有手机，没有 NDK |
| S5 | **没测** |
| S6 | MinGW x64 编过，0 警告；MSVC **没测** |
| 另 | PipeWire 半路杀掉：lost() 为真。没有声音服务、没装 alsa-lib：都说得清楚，不崩 |
## 0.38.00

### 实际测过的（Linux，2026-12-24，Qt 6.8.3，offscreen）
- 全部默认层（juce、声卡、originals 带 HDR 窗口、motif、posix）0 警告：juce 10 个类、juce_qt 25、originals 13、motif 11、posix 2，除下面一项全过。再照 Vital 的开关当子目录编（COWKIT_ORIGINALS_RHI 关）：juce 10、juce_qt 25、originals 13，结果一样。
  - 编的是临时副本：WidgetTreeInput_qt.cpp 和两个测试里 QDragEnterEvent / QDragMoveEvent 的 QPointF 换成 QPoint（6.8.3 只有 QPoint 的；正本要更新的 Qt，6.12 有）。
  - GlyphArrangementTest::smallLettersOnWholeRows 看系统默认字体：这台机器的 Selawik 挂，换成 DejaVu Sans、Liberation Sans 都是 257 项全过。
- 反面对照：去掉 `--exec`，argumentsArrive、display 挂。
- Vital 改过的 6 个源文件的正本：MinGW-w64、Qt 6.12.1 只查语法，-Wall -Wextra 0 警告。
- deploy_linux_test 54 过、2 挂（cross: nothing missing / unknown library）：脚本和测试跟 0.37.46.00 一字不差，没去查原因。

### 没测的
- MSVC、真的 Windows；Vital 本身没用这个包编过；xcb 平台。

### 要在 Windows 上测的
- V1 Vital 换成 0.38.00：编译 0 警告，它的全套照旧过，Vial 启动不闪小窗口，字清楚。
- V2 cowkit_originals_tests 13 个类（多了 NestopiaPartsTest）、cowkit_juce_qt_tests 25 个类。
- V3 Consed 29.4.0.101（Qt 6、Win32、Motif 各一次）：Check External Tools，WSL 里的工具照旧都找得到。

### Vital 那支的 0.37.5（wsl.exe --exec、文件变量的分隔符）

#### 要测的
1. Linux：单独编 0 警告、ctest 全过；反面对照：去掉 `--exec`，argumentsArrive 要挂，而且和 Windows 上挂得一样（`$HOME`、`` `date` `` 被展开）。
2. Vital 1.0.6.89 里编：全套照旧过，render MD5 不变。
3. **Windows（Forrest）**：cowkit_originals 12 个类全过（0.37.4 挂的 AppHomeTest::firstStart、WslRunnerTest::argumentsArrive 也过；真的 WSL 上跑）；cowkit_juce_qt 25 个照旧。

#### 实际测过的（Linux，2026-12-23）
1. 单独编（所有层）0 警告，ctest 7/7 过。反面对照：去掉 `--exec`，argumentsArrive 挂，输出和 Windows 上一样（`$HOME`、`` `date` `` 被展开），display 也挂——bLaunchGuiApp 指定的 DISPLAY 以前也会被外面那层 shell 换掉。改过的文件用项目标准的转换参数 clang、gcc 各一遍 0 处；MinGW 编语法 0 处。
2. Vital 1.0.6.89：v050 全套 20 项 rc 全 0，render MD5 不变。
3. Windows（Vital 1.0.6.89，Forrest 2026-12-24）：过。编译 0 警告；cowkit_juce_qt 25、cowkit_originals 12 个类全过，AppHomeTest::firstStart 和 WslRunnerTest::argumentsArrive（真的 WSL）都过。

### Vital 那支的 0.37.4（画字照 JUCE、paintWidget、标签的小窗口、两个测试）

#### 要测的
1. Linux：单独编 0 警告、ctest 全过；新的 WidgetPaintingTest、GlyphArrangementTest 三项、labelAttachedOpensNoWindow 过；反面对照挂。
2. 和 JUCE 6.0.5 的软件渲染器逐像素比画出来的字（开、关竖直对齐，正着、转 90 度、放大两倍，白、深灰、半透明黄），和 0.37.3 的差对比。
3. Vital 1.0.6.88 里编：全套照旧过，render MD5 不变；改窗口大小、换皮肤、换预设的时间和画面与 87 对比。
4. **Windows（Forrest）**：cowkit_juce_qt、cowkit_originals 全过（上次挂的 AppHomeTest 3 项、AppLogTest 1 项也过）；Vial 启动不再闪小窗口；小窗口里的字清楚、没有彩边。

#### 实际测过的（Linux，2026-12-23）
1. 单独编（juce、originals、motif、posix）0 警告，ctest 7/7 过。反面对照：0.37.3 的标签代码 labelAttachedOpensNoWindow 挂；不对齐、不加浓时 smallLettersOnWholeRows、lightTextStronger 挂；WidgetPaintingTest::rowsDoNotNest 自己拿 QWidget::render 比（一层套一层超过 5 层，paintWidget 是 1 层）。标签那项第一版抓不到（Linux 上 0×0 的控件不开系统窗口），改过。
2. 和 JUCE 6.0.5 比（对照程序要 JUCE，不进包）：Lato、Montserrat、Droid Sans Mono、DejaVu Sans 四个字体，17 种字高 5–40、8 段字、4 个小数位置、3 种摆法，每种设置 1,632 张图。白字、有竖直对齐、正着：有字的像素平均差（0–255）Lato 5.8（0.37.3 是 44）；转 90 度 3.1（0.37.3 是 35）。其他三个字体 0.37.3 是 44–50，0.37.4 是 8–11（这三个是在左右位置改成取最近的 1/16 之前量的）。剩下的是抗锯齿精度：JUCE 左右按 1/256 像素，这里 1/16。JUCE 在 Linux 上的字体类不做竖直对齐，对照时包了一层，让它走 Windows 那条路。
3. Vital 1.0.6.88：v049 全套 20 项 rc 全 0，render MD5 不变，interface_check 227、rhi_window 43。时间见 Vital 的 TESTS 1.0.6.88 L3。
4. Windows（Vital 1.0.6.88，Forrest 2026-12-23）：编译 0 警告；cowkit_juce_qt 25 个类全过；cowkit_originals 12 个类里 10 个全过，两项挂：AppHomeTest::firstStart（文件变量 `…\lib/par.dat`）、WslRunnerTest::argumentsArrive（`$HOME`、`` `date` `` 被展开），0.37.5 改。小窗口、字等 Forrest 看 Vial。

### Vital 那支的 0.37.3（字体缓存、setComponentPaintingEnabled、改名）

#### 要测的
1. Linux：单独编 0 警告、ctest 全过；WidgetTreeInputTest 新的 componentPaintingOff 过，反面对照挂；GlyphArrangementTest 照旧全过（排字结果不变）。
2. Vital 1.0.6.87 里编：全套照旧过，render MD5 不变。
3. **Windows（Forrest）**：Vital 87 在 FL 和 Vial 里不再卡在 `QRawFont::setPixelSize`；cowkit_juce_qt、cowkit_originals 全过。

#### 实际测过的（Linux，2026-12-22）
1. 单独编（所有层）0 警告，ctest 7/7 过（cowkit_originals_tests 13 项，offscreen、xcb 都过）；反面对照（过滤器不吃 UpdateRequest）componentPaintingOff 挂。改过的 3 个文件用项目标准的转换参数 clang、gcc 各一遍 0 处；qt_namespace_check（在 Vital 87 的编译里）397 个文件全过。
2. Vital 1.0.6.87：v048 全套 20 项 rc 全 0，render MD5 不变，interface_check 226、rhi_window 43。
3. 等 Windows。


### Vital 那支的 0.37.2（按下时的 requestActivate）

#### 要测的
1. Linux：单独编 0 警告、ctest 全过（WidgetTreeInputTest 照旧全过：第一次按下照旧把键盘给窗口）。
2. **Windows（Forrest）**：Vital 1.0.6.85 在 FL 里点 ≡，菜单出来、不马上关；Vial.exe 点击不卡。

#### 实际测过的（Linux，2026-12-11）
1. 单独编（所有层）0 警告，ctest 7/7 过；改过的文件用项目标准的转换参数 clang、gcc 各一遍 0 处。Vital 1.0.6.85 全套 21 项 rc 全 0。
2. 等 Windows。

## 0.37.46.00

Run (Linux x64, GCC 13.3, Xvfb, 2026-12-24):
- YOURS_PLATFORM=xcb: 0 warnings, 5/5 (emptywin, msgtrace, gditest, xcb_smoke with XPutImage and with Vulkan on llvmpipe); ASan + UBSan 5/5. msgtrace's output is the Qt backend's, line for line.
- hellowin by XTest: typing, Shift, left / right / wheel; the pictures of the two ways to the screen: 0 pixels differ. Under openbox: frames, focus, title bar drag.
- YOURS_PLATFORM=qt again: 5/5.
- win32rhi: rhi_vulkan.cpp and win32rhi.cpp compiled for Windows by MinGW, 0 warnings.
Not run: a real graphics card, WSLg, Wayland's XWayland, a real desktop, MSVC, big-endian or 30-bit X servers.

To test by hand:
- YL1 WSL: `ctest` 5/5 (the two xcb_smoke say Skipped under WSLg: its window manager frames the window).
- YL2 hellowin on the desktop: type in A, click, right click, wheel in B, drag, resize, close both.
- YL3 The line it prints: Vulkan or XPutImage.
  Done by Forrest Cowcat, WSL Ubuntu (WSLg), 2026-12-24 11:20-11:25: YL2 and YL3 pass, with XPutImage and with YOURS_RHI=software (llvmpipe); closing by the button and YL1 not reported.
- YL4 Win32RHI's Vulkan on Windows again (rhi_vulkan.cpp was changed): Consed's Win32 GUI, Graphics Settings, Vulkan.

## 0.37.45.00 · cowkit_winapi（YOURS）W0–W3a

- 测过（主线，Linux，GCC 13，Qt 6.8.3，offscreen）：`cmake -S cowkit_winapi -B b`：5/5；`-DYOURS_DESKTOP_TEST=ON`：8/8；加
  `-fsanitize=address,undefined`、遇错就停：见 CHANGES。
- 要测：真 Windows 上的 `msgtrace`、`gditest`、`hellowin`（标准答案）；手机上的 `hellowin`；手机桌面拖边框改窗口大小（465 行那处）。

## 0.37.44.00 · 文字框弹键盘、性能显示用程序的字体

- Linux：`xwidgettest` PASS（17 项，新加 3 项：程序说在文字框里才算）；`xgraphicstest` 两种窗口都 PASS；Consed 里真点过主窗口和 Aligned Reads
  的文字框、按钮、列表。
- 安卓：没跑。

## 0.37.43.00 · 性能显示在 QWidget 窗口上、在程序留的位置

- Linux，QWINDOW 和 WIDGET 各一遍：`xgraphicstest` PASS（22 项）；Consed 的 Motif 界面里用眼看过：角上的、Aligned Reads 名字栏上的、浮动的。
- Win32 / MSVC：没跑（`gfxhud`、`core/graphics` 用 MinGW 编过语法）。

## 0.37.42.00 · X 窗口是 QWidget

主干这边（2026-12-24，Linux，GCC 13.3、Clang 18，Qt 6.8.3，Xvfb）：
- `COWKIT_X11_QT_WINDOWS=QWINDOW`：cowkit_x11 的测试 11 项全过，2 项跳过（要显卡）。
- `WIDGET`：11 项全过（含新的 `cowkit_x11_xwidgettest`，14 个检查），2 项跳过，`xgraphicstest` 关掉（那些选项还没移过来）。
- Consed 的 Motif 界面（29.4.0.96）放进安卓桌面跑 `consed_autotest`：全过；再用真鼠标、真键盘（XTEST）在 100% 和 200% 下点过。
- 对着安卓自己的 C 库头文件（AOSP Bionic，arm64，API 28）过语法：0 错误；用到的 C 库函数都在 API 28 以内。
- 改到的 Win32 侧文件：MinGW 64 / 32 位过语法，没有新警告。
- **没做的**：安卓上没编过、没跑过；MSVC 没编过；真显卡上的 `WIDGET` 没看过。

## 0.37.41.00 · 安卓那条线的东西收进来（`cowkit_originals/android`）

在主干这边查的（Consed 的对话，2026-12-23；Linux，GCC 13.3，clang 18，Qt 6.8.3 offscreen。**这里没有 NDK，也没有 Qt for Android：
安卓上一次都没编过、没跑过**）：
- **编译**（`-DCOWKIT_ORIGINALS_ANDROID=ON -DCOWKIT_JUCE=OFF -DCOWKIT_X11=OFF -DCOWKIT_ORIGINALS_RHI=OFF`，仍是那份改了 5 行拖放事件的临时拷贝）：
  整个猫包 0 警告。安卓以外能编的 11 个 android 文件都在里面。
- **新测试程序 `cowkit_android_parts_tests`**（单独一个程序：这些件会把程序的每个窗口收进桌面、吃掉所有触摸事件，不能和别的测试混在一起）：7 项全过，
  `QT_SCALE_FACTOR=2` 再跑一遍也全过。查的是：
  - 名字：什么都没设时的默认值；**按 Consed 的值配，产品名 / 短名 / 共享文件夹 / 版本 / UI 大小文件 / 工具清单都和安卓线原来的一样**；
  - UI 大小：没存过是 200%，存进文件、读回来；
  - 工具：拿一个文件夹冒充 APK 的原生库目录，里面放两个脚本当 libphred.so、libphrap.so——`$HOME/bin` 里的链接、PATH、
    没带的三个报 “NOT in the APK”、phredpar.dat 拷到 `$HOME/consed_tools/` 并设好 PHRED_PARAMETER_FILE、每个跑一次并读到输出、
    第二次不重跑、已设的环境变量不覆盖；
  - 桌面：启动后桌面窗口标题是产品名；新开一个顶层窗口，自动进了 QMdiArea 的边框；改标题边框跟着改；窗口删了边框也没了；
  - 壁纸：资源里那张图在，1440 × 1440；
  - 触摸 / 缩放 / 中键：三个菜单加上了，默认触摸板模式，指针位置读写，模式存进设置；缩放 1 → 2 → 1；
    **两个 3dr 给的答案和直接问本尊一样**（摇杆、扇形各 4 个点，像素比）。
- **`cowkit_android_manifest_test`**（纯 Python，哪都能跑）：21 项全过。模板是测试里自己写的替身（带 Qt 6.12 模板那几个占位符，不是 Qt 的文件）。
  另外手工比过一次：Consed 自己的脚本和猫包的脚本按 Consed 的参数，在同一份替身模板上生成的 AndroidManifest.xml、build.gradle、icon.png **逐字节相同**。
- **`cowkit_bionic_timeb_test`**（C，非安卓的 Unix 上跑）：4 项全过。
- **只在安卓上编的部分**（Console、ExitInfo、Startup 全文，Input 的震动、Tools 的 `androidToolsStart_qt`）：只做了语法检查——
  把 `__ANDROID__` 换个名字打开那些段，JNI 和 `<android/log.h>` 用自己写的替身头（只有这些文件用到的那些调用的形状，不是 Qt / NDK 的头）。
  14 个 .cpp × g++ 和 clang++（`-Wall -Wextra -fsyntax-only`）= 28 次，0 条信息。故意改错一个名字再查，能报出来。
  这个检查只能说明我改的地方没有打错；JNI 那些行本身没动过，是安卓线在手机上跑过的。
- 原有的：`cowkit_originals_tests` 103 项全过（3 项 SKIP，和 0.37.40.00 一样），`cowkit_posix_tests`、`cowkit_motif_tests`、versionhelpers 规则测试过。
  默认配置（不开 `COWKIT_ORIGINALS_ANDROID`）也配置得过，构建里没有一个 android 文件。

**要在安卓上查的**（Forrest 的 WSL：NDK、Qt 6.12 android_arm64_v8a；手机 S23+）——等有程序真用上这一层时：
1. `-DCOWKIT_ORIGINALS_ANDROID=ON`（安卓上默认就是）整层编过，0 警告。安卓的 clang 比这里的更严，以它为准。
2. 一个用了这层的程序装到手机上：桌面、触摸板、重按、中键扇形、缩放、UI Size、控制台、切后台回来不黑屏。
3. 共享文件夹里的文件名都是 `<短名>_…`；Consed 用的话和 29.3.0.28 的文件名一样（`consed_console_qt.txt` 等）。
4. 带工具的程序：`<短名>_android_tools_qt.txt` 里每个工具都 “ran”。

## 0.37.40.00 · Nestopia 那条线并进主干

在主干这边查的（Consed 的对话，2026-12-23；Linux，GCC 13.3，MinGW-w64 13 交叉编译，Wine 9 64 位，wined3d 的 Direct3D 11）：
- **Linux，Qt 6.8.3，offscreen**（这台机器的 Qt 6.8.3 以前缺 ICU 73 起不来，这次补上了；`-DCOWKIT_JUCE=OFF -DCOWKIT_X11=OFF
  -DCOWKIT_ORIGINALS_RHI=OFF`）：编译 0 警告；`cowkit_originals_tests` 12 组 103 项全过（3 项只在 Windows / xcb 上跑，SKIP），
  其中 **NestopiaPartsTest 16 / 16**、PerfOverlayTest 7、CornerSwitchTest 11；`QT_SCALE_FACTOR=3` 再跑一遍 103 项全过。
  `cowkit_posix_tests`、`cowkit_motif_tests`、`cowkit_win32_versionhelpers_sp_rule_test` 过。
  （是在一份临时拷贝上编的：`cowkit_originals/input/WidgetTreeInput_qt.cpp` 和它的测试里共 5 处把 QPointF 传给 QDragEnterEvent /
  QDragMoveEvent，Qt 6.8.3 只收 QPoint；这两个文件三边都没动过，是 0.37.35.00 就有的，主干里没改——Qt 6.12 上是编得过的。）
  `deploy_linux_test` 56 项里 2 项不过（“cross”那两条）：脚本三边都没动，是这台机器的环境。
- **整个猫包用 MinGW-w64 编成 Windows 程序**（和 0.37.39.00 同一种编法）：366 步全过；警告 342 个，全在 libX11 自己的文件里；猫包自己的文件 0 个。
- **在 Wine 里跑**：35 个测试 23 个过——prelude、x3btest、xdifftest、xfilltest、xfonttest、xephemtest、**xgraphicstest**（性能显示、设置；FPS 和 HDR
  峰值这次改过）、xgpudrawtest、xgpudrawtest_lost、xpresenttest 和它的 13 个变体。另外 12 个要 OpenGL / Vulkan / OpenGL ES，这台机器没有，和 0.37.39.00 一样。
- `rhi_look`：`Win32RHI look PASS (39 checks, 0 failed)`——Look 35 项、`setHdr()` 被 Wine 拒绝 1 项、新加的 `setVsync()` 3 项（Wine 里 30 次 present
  用 16 ms：没有真的垂直同步可等，只查画面）。真 Windows 上应该是 47 项。
- Win32RHI 七个源文件 g++ `-Wall -Wextra`：0 警告；rhi_d3d11 / rhi_d3d12 / win32rhi / rhi_look 用 clang `-pedantic`：0。
- **xpthunk**：MinGW i686、x86_64 `make`：0 警告。`xpthunk_qt6_test`（x86_64）在 Wine 里用猫包自己的后备（`COWKIT_XPTHUNK_FALLBACK=1`）：74 项过，
  1 项不过（PdhLookupPerfNameByIndexW——0.37.35.00 的 xpthunk 在同一个 Wine 里也是这一项不过，是 Wine 的 pdh）。不用后备时另有 4 项不过，
  都是 Wine 自己的 propsys 函数答得和 Windows 不一样。`xpthunk_test`：all ok。
- **WasapiSink**：MinGW x64、x86 编过，0 警告；`wasapi_smoke` 在 Wine 里：“no sound output here: nothing to test, PASS”（这台机器没有声卡）。
- CMake 的“根目录文件名”检查：正常的树通过；往拷贝里放一个叫 `Version` 的文件，configure 停下并说明原因。

**没试过**：MSVC 和真 Windows——主干这边从 0.37.35.00 起一直没在 MSVC 上编过。Nestopia 那边在真机上试过的是它自己的 0.37.35.55.05 – .07
（见下面它的记录），不是合并以后的这一版：合并后 `rhi_d3d11.cpp` 里多了 XEphem 的 `setHdr` / 显卡直画和主干的 Look。
Qt 的 RHI 部分（`COWKIT_ORIGINALS_RHI`、QrhiPresenter、rhiSpriteLayer、cowkit_x11 的 QT 后端）：这台机器的 Qt 6.8.3 没有 GuiPrivate 的 CMake 包，没编。
`setVsync()` 真的等没等、`rhi_smoke` 的 vsyncFrames、OpenGL 2.1：要真显卡。HDR 那个 2 倍上限在真 HDR 显示器上的样子（XEphem 那边）。

**Nestopia 交接单里要主干记住的几条**（2026-12-23）：`cowkit_originals_tests` 里 NestopiaPartsTest 要排在别的测试后面（它设了抗锯齿，
RhiUiQt 记住以后 CornerSwitchTest 看环境变量的那条就过不了）；CMake 的版本号最多四段，完整版本号在 VERSION.txt。

## 0.37.39.00 · XEphem 那条线并进主干

在主干这边查的（Consed 的对话，2026-12-23；Linux，MinGW-w64 13 交叉编译，Wine 9 64 位，wined3d 的 Direct3D 11）：
- **整个猫包用 MinGW-w64 编成 Windows 程序**（`-DCOWKIT_X11=ON -DCOWKIT_X11_BACKEND=WIN32 -DCOWKIT_X11_WIN32_DRAW=GDI
  -DCOWKIT_X11_WIN32RHI=ON -DCOWKIT_MOTIF_CORE=ON -DCOWKIT_X11_TESTS=ON`，Qt 的部分全关）：324 步全过。
  libX11（主干的 prelude）、cowkit_x11 的 WIN32 后端、合并后的 Win32RHI、cowkit_motif_core / _xcanvas / _xm、8 个测试程序。
  警告 343 个：342 个在 libX11 自己的文件和头文件里（第三方，照旧不改），1 个在 cowkit_x11/tests（C 文件里 `_putenv_s` 没有声明，
  XEphem 那边的测试，MinGW 才报）。猫包自己的库文件 0 个。
- **在 Wine 里跑**（Direct3D 11）：`cowkit_posix_mingw_prelude_test`、`x3btest`、`xdifftest`、`xpresenttest`、`xfilltest`、`xfonttest`、
  `xephemtest`、`xgraphicstest`（设置、性能显示）、`xgpudrawtest`（显卡直画，从屏幕读回）、`xgpudrawtest_lost`（设备丢失）：10 个全过，
  没有一个里面写 SKIP。另外 25 个 `xpresenttest_*`（别的图形 API、故意失败的几种）：13 个过（QPainter、设备丢失、启动失败、
  Direct3D 12、Direct3D 9 五种、三个 refused、autonext）；12 个不过，都是这台机器没有那个图形 API——OpenGL 只有软件的
  （“software OpenGL refused: llvmpipe”）、没有 Vulkan 的显卡队列、没有 libGLESv2.dll，测试要求它能启动。和合并无关，要真显卡才能跑。
- `rhi_look`：`Win32RHI look PASS (36 checks, 0 failed)`——Look 的 35 项和 0.37.38.00 一样，在合并后的 Direct3D 11 上；
  第 36 项是 `setHdr()` 被 Wine 拒绝以后画面不变。`setHdr()` 的 9 项检查要真 Windows 才跑（那时一共 44 项）。
- Win32RHI 七个源文件 g++ `-Wall -Wextra`：0 警告；rhi_d3d11.cpp、rhi_look.cpp 用 clang `-pedantic -Wall -Wextra
  -Wshorten-64-to-32 -Wfloat-conversion`：0。
- prelude 的 29 个头文件，MSVC 这一侧（没有 `__GNUC__`）带和不带 `-D__MINGW32__`：和 0.37.36.00 逐行相同。
- XEphem 那边的 rhi_d3d11.cpp 和合并后的比：它的行只有 4 行改过，其余都在。
- Consed 29.4.0.91 的 Win32 界面换上这一版：见那一版的 README。

**没试过**：MSVC（主干从 0.37.35.00 起就没在 MSVC 上编过，现在又多了 XEphem 的 20 版）；真 Windows；QT 后端和 QRhi 的显卡直画
（rhidraw_qt）、cowkit_motif 的 Qt 一半——这台机器的 Qt 6.8.3 缺 ICU，链接不了，`rcc` 也起不来；Linux 上的 ctest（XEphem 那边自己
报的是 26/26，Qt 6.4.2）；`setHdr()` 和 Look 在真的 HDR 显示器上；Direct3D 12 的 `setHdr()`。

在 Windows 上要做的（x64 Native Tools，猫包目录）：`win32rhi\tests\run_rhi.cmd`（/W4 /WX 编 Win32RHI，跑 rhi_smoke 和 rhi_look——
rhi_look 应该是 44 项，输出里有 `setHdr: ...` 几行 ok；如果是 36 项加一行 “setHdr() is not checked”，说明那台机器的交换链不收 scRGB）。XEphem 那边换上这一版后，它自己的大测再跑一遍。

## 0.37.38.00 · Win32RHI: the Look (HDR, FXAA)

Checked in the trunk (Consed chat, 2026-12-23; Linux, MinGW-w64 13 cross compiler, Wine 9 64-bit, wined3d's Direct3D 11):
- All seven Win32RHI sources with x86_64-w64-mingw32-g++ `-Wall -Wextra`: 0 warnings.  rhi_d3d11.cpp, win32rhi.cpp and
  tests/rhi_look.cpp with clang `-pedantic -Wall -Wextra -Wshorten-64-to-32 -Wfloat-conversion` (MinGW target): 0.
  rhi_d3d11.cpp also with `-DCOWKIT_WIN32RHI_HDR=0`: 0 warnings, no HDR function in the object.
- `rhi_look` under Wine: `Win32RHI look PASS (35 checks, 0 failed)`:
  - Look off: all 3072 pixels as drawn (the picture has marks in its top bytes: not looked at); HDR not on.
  - FXAA: 40 pixels of a black / white staircase changed, all to grays between; the same staircase marked `MarkSharp`
    and the column next to it unchanged; flat colours unchanged; nothing changed more than 6 pixels from the edge.
  - HDR with test values: white 80 peak 80 -- the frame, sRGB-encoded again, is the picture within 2 / 255 at every
    pixel; white 80 peak 1000 -- red 1.5, the green 1.5 x its linear value, gray and black and white unchanged, red
    marked `MarkUi` 1.0; white 240 peak 1000 -- red 4.5 (360 nits), gray 3 x, `MarkUi` red 3.0; white 240 peak 300 --
    red 3.75 (the peak); boost 1 -- red 3.0; HDR and FXAA together -- the staircase smoothed.
  - HDR off again: all pixels as drawn, the 8-bit swap chain; `Look()` again: nothing kept.
  - The real question to the display runs (Wine answers through IDXGIOutput6: "the display's HDR is off").
  - With `COWKIT_WIN32RHI_HDR=0`: `PASS (13 checks)`, "HDR is not checked: not in this build".
- Consed 29.4.0.90's Win32 GUI on it -- see that version's README (Graphics Settings' HDR and FXAA, on the trace
  window's peaks and Aligned Reads' text; the whole test of the GUI with the Look off).

NOT tested: a display with HDR on (the question's "on" answer, the SDR white from Windows, scRGB on a real compositor,
what it looks like); Windows at all -- MSVC has not compiled this version, wined3d is not Direct3D; a blit-model swap
chain (Windows 7: HDR must say "needs a flip-model swap chain", FXAA must work); the Direct3D 11 presenter's HDR path
when the device is lost in between.  `rhi_smoke d3d11` under Wine fails at reading the screen (GetPixel gives the
desktop's gray) in 0.37.37 and here alike, so it says nothing either way; `rhi_look` reads the swap chain instead.

To do on Windows (x64 Native Tools prompt, the CowKit folder):
```bat
cmake -S win32rhi -B build-rhi -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON > build-rhi.log 2>&1
cmake --build build-rhi >> build-rhi.log 2>&1
ctest --test-dir build-rhi --output-on-failure >> build-rhi.log 2>&1
build-rhi\rhi_look.exe
```
The last lines of `rhi_look` say what this machine's display answers ("this display: HDR on, SDR white ... nits, peak
... nits", or why not).  On a display with HDR on, also look: a program using the Look with `hdr` shows grays as
bright as the rest of the desktop, saturated colours brighter.

## 0.37.37.00 · the POSIX prelude for MinGW-w64

Checked in the trunk (Consed chat, 2026-12-22 / 23; Linux, cross compilers, Wine 9 64-bit):
- The four prelude sources and tests/mingw_prelude_test.cpp with x86_64-w64-mingw32-g++ 13 and i686-w64-mingw32-g++ 13,
  each in gcc's win32 and posix thread model (four compilers), `-Wall -Wextra`: 0 warnings, 0 errors, linked `-static`.
- mingw_prelude_test under Wine, the two x64 programs: `MINGW PRELUDE TEST: PASS` -- uname, the user, fork refused,
  getcwd with '/', mkdir( path, mode ), MinGW-w64's opendir, realpath, basename, stat, flock, fcntl F_SETLK, setenv /
  unsetenv, localtime_r / ctime_r, strptime, regcomp / regexec, fnmatch, drand48, a socket pair on this computer through
  cowkit_socket_read / cowkit_socket_close (20 bytes, then end of file), waitpid on a child's exit code, MinGW-w64's own
  pthread_create / pthread_join and sleep.
- CowKit's CMake with the MinGW toolchains (x64, i686), COWKIT_POSIX_PRELUDE=ON, the Qt parts off: configures, builds
  with 0 messages, ctest lists cowkit_posix_mingw_prelude_test; the x64 program PASS under Wine.
- A whole program on it: Consed 29.4.0.87's Qt 5 GUI, the Windows XP build (i686, xpthunk) -- see that version's README.

- The MSVC side, without MSVC: the 29 headers of prelude/include run through a preprocessor with `_MSC_VER` defined
  (x64 and x86, as C and as C++, empty stand-ins for the system's headers) give the same text as 0.37.36.00's, all 29.
  The four sources without the new `__MINGW32__` lines are 0.37.36.00's but for fork's name.

NOT tested: the i686 programs were built, not run (this machine's Wine is 64-bit only). Nothing on real Windows, nothing
with MSYS2's own gcc (the posix thread model was Debian's). MSVC: not compiled here; the MSVC lines were not edited, only
moved behind `#else /* MSVC */` in nine headers -- to be confirmed by the next MSVC build of a program on the prelude
(Consed's `test_win32.cmd` or the Motif build).

To do on Windows: in an MSYS2 MinGW64 shell, the command at the top of tests/mingw_prelude_test.cpp, then run it.

## 0.37.36.00 · rhi_qt5

Checked in part 4's container (2026-12-22), before the move into the trunk:
- MinGW x64 + Wine 9, Qt 5.15.2 patched with not_cowkit_qtbase/5.15.2: rhiWidget_qt5_test PASS: D3D11, D3D11 with 4
  samples, D3D9, OpenGL, HDR (simulated) on and off again: 0 pixels differ, before and after a resize. 0 warnings with
  -Wall -Wextra.
- dxbcForQsb_qt5: 3 of 3 / 2 of 2.
- CowKit's CMake with COWKIT_QT_MAJOR=5: the patched Qt: cowkit_rhi_qt5 builds; a distribution's Qt 5: left out, configures.

Checked in the trunk (Consed chat, 2026-12-22):
- The files are the package's, byte for byte (cmp); the CMake patch applies to 0.37.35.00 without a fuzz.
- Linux, CMake 3.28, Qt 5.15.2 as Qt ships it (no public QRhi), COWKIT_QT_MAJOR=5: configures; the log says
  "cowkit_rhi_qt5: this Qt has no public QRhi (not_cowkit_qtbase/5.15.2): left out".
- Linux, Qt 6.8.3 (COWKIT_JUCE, COWKIT_ORIGINALS_RHI and COWKIT_ORIGINALS_SLOTS off: this machine has no ALSA headers
  and no Qt6GuiPrivate): configures with the same 466 targets as 0.37.35.00.
- Inside Consed 29.4.0.85: CMake configures as with 0.37.35.00 (Motif tiers 1 / 2 / 3: 3 / 3 / 47 tests; Qt 6: 3;
  Win32: 38); the Win32 GUI's test "main" passes under Wine (73 checks).
- Nothing of rhi_qt5 was compiled in the trunk: it needs the patched Qt 5.

NOT tested anywhere: this copy with MSVC or on real Windows (the code it comes from was, as Consed 29.1.0.18 / 19).
To do there: build with the patched Qt, `dxbcForQsb_qt5 <shaders folder>`, then `rhiWidget_qt5_test`.
## 0.37.35.55.07 · WasapiSink

### 要测的
| # | 测什么 | 怎么算过 |
|---|---|---|
| H1 | cowkit_wasapi_smoke（Windows，要有声音输出；会听到三声很轻的"嘟"） | 三行都 PASS，最后 "WasapiSink PASS" |
| H2 | Windows MSVC /W4 编 WasapiSink.cpp | 0 警告 |
| H3 | Nestopia 1.540.109 第 4 种（原版界面 + WASAPI） | 见它的 docs/TESTING.md T350–T352 |

### 实际测过的（Claude，2026-12-23）
| # | 结果 |
|---|---|
| H1 | 这边没有 Windows、没有声卡，**待测**。MinGW x64 编过、链过（-Wall -Wextra -Wshadow 0 警告），x86 编过 |
| H2 | **待测**（MinGW 0 警告） |
| H3 | **待测** |

## 0.37.35.55.06 · Win32RHI 垂直同步、Qt 适配层马上画

### 要测的
| # | 测什么 | 怎么算过 |
|---|---|---|
| G1 | rhi_smoke d3d11 / d3d12 / d3d9 / opengl / gles / vulkan（加了 vsyncFrames） | 每个 PASS，"60 frames with vsync" 那行 ≥ 200 ms |
| G2 | win32rhi Qt 适配层的 8 项 CTest（setPresentAtOnce 默认关，行为不变） | 全过 |
| G3 | Consed（不调 setVsync / setPresentAtOnce） | 和 0.37.35.55.05 一样 |
| G4 | Nestopia 1.540.107 第 2、4 种 | 见它的 docs/TESTING.md T341–T345 |

### 实际测过的（Claude，2026-12-23）
| # | 结果 |
|---|---|
| G1–G4 | 这边没有 Windows 显卡，**待测**。mingw x64 / x86 编过（-Wall -Wextra -Wshadow 0 警告）：win32rhi.cpp、d3d11、d3d12、d3d9、opengl、gles、tests/rhi_smoke.cpp |

## 0.37.35.55.05 · Nestopia 的又四样

### 要测的
| # | 测什么 | 怎么算过 |
|---|---|---|
| F1 | cowkit_originals_tests（NestopiaPartsTest 16 条） | 全过 |
| F2 | Windows MSVC /W4：PortableSettings 的注册表那条、SpriteLayer（Qt 6.12 的公开 QRhi） | 0 警告 |
| F3 | Nestopia 1.540.104 | 见它的 docs/TESTING.md T332–T337 |

### 实际测过的（Claude，2026-12-22）
- Linux GCC 13.3，Qt 6.4.2，offscreen：cowkit_originals_tests 全过（NestopiaPartsTest 16 / 16），编译 0 警告。
- PortableSettings_qt：MinGW-w64 按 Windows 编（注册表那条），0 警告 0 错误。rhiSpriteLayer_qt：Qt 6.4 的私有 QRhi 头，-Wall -Wextra 0 警告；Nestopia 1.540.104 的 HUD 用它。
- 没测：MSVC、Windows 上真跑。

## 0.37.35.55.04 · Nestopia 那几份的改动回流

### 要测的
| # | 测什么 | 怎么算过 |
|---|---|---|
| R1 | cowkit_originals_tests（NestopiaPartsTest 13 条，其余照旧） | 全过，QT_SCALE_FACTOR=3 也全过 |
| R2 | Windows MSVC /W4，Qt 6.12（win11_qt、rhiHdrDecide_qt、rhiPerfOverlay_qt 的 Windows 部分） | 0 警告 |
| R3 | Consed（主干合并以后）：主题、HUD、HDR、Windows 11 外观照旧 | 不设新开关，行为和 0.37.35.55.03 一样（win11 那行日志字不一样） |
| R4 | Nestopia 1.540.103 | 见它的 docs/TESTING.md T324–T331 |

### 实际测过的（Claude，2026-12-22）
- Linux GCC 13.3，Qt 6.4.2，offscreen：cowkit_originals_tests 全过（NestopiaPartsTest 13 / 13）；QT_SCALE_FACTOR=3 也全过；编译 0 警告。
- MinGW-w64 按 Windows 编 rhiHdrDecide_qt、UiTheme_qt（COWKIT_ORIGINALS_WIN11）：0 警告 0 错误；win11_qt 在 Qt 6.4 的头文件上只报 Qt 6.5 才有的 colorScheme（本来就要 Qt 6.7）。
- 没测：MSVC、Windows 上真跑、Consed。

## 0.37.35.55.03 · Nestopia 的四样，浮动 HUD 修 300 %

### 要测的
| # | 测什么 | 怎么算过 |
|---|---|---|
| N1 | cowkit_originals_tests 的 NestopiaPartsTest（测 BPM 两条、DJ MIDI、HDR 亮度、浮动窗口；有 COWKIT_ORIGINALS_RHI 时加着色器缓存） | 全过 |
| N2 | 同上，`QT_SCALE_FACTOR=3` | 全过（浮动窗口宽 = 图宽 / 3 + 边） |
| N3 | Windows MSVC /W4 | 0 警告 |
| N4 | Consed（主干合并以后）：浮动 HUD 照旧 | 不开 bImageInScreenPixels，和以前一样 |
| N5 | Nestopia 1.540.102 | 见它的 docs/TESTING.md T318–T323 |

### 实际测过的（Claude，2026-12-22）
- Linux GCC 13.3，Qt 6.4.2，offscreen：cowkit_originals_tests 全过，NestopiaPartsTest 6 / 6（Qt 6.4 不到 6.7，没有 COWKIT_ORIGINALS_RHI，着色器缓存那条没进来）；`QT_SCALE_FACTOR=3` 再跑一遍也全过。编译 0 警告。
- 三个纯 C++ 的文件单独按 C++11 / 17 `-Wall -Wextra -Wpedantic` 编：0 警告。
- rhiShaderCache_qt 在 Nestopia 1.540.102 里编过（Qt 6.4 的私有 QRhi 头），Nestopia 的着色器缓存测试照旧过（nst_cpptest 606 / 0）。
- 没测：MSVC、Qt 6.7 以上的 COWKIT_ORIGINALS_RHI 那条（N1 的着色器缓存）、Consed。

## 0.37.35.55.02 · QrhiPresenter_qt

### 要测的（Windows，Nestopia 1.540.98 的 Win32 + QRHI 就是它的第一个用户：T292–T297）
| # | 测什么 | 怎么算过 |
|---|---|---|
| Q1 | 配置：x86 静态 Qt 6.12.0（打过 D3D9 补丁），x86 Native Tools 里 | 日志 `cowkit_qrhi_presenter(...): Qt 6.12.0, qsb ..., fxc '...fxc.exe', Direct3D 9 backend in Qt: ON, SM3 shaders: ON` |
| Q2 | 编译 | 0 警告（/W4） |
| Q3 | D3D11、D3D9、OpenGL、D3D12 各出画面 | 画面和 WIN32RHI 那版一样；窗口拖大小、最大化、最小化回来都对 |
| Q4 | 鼠标穿过子窗口 | 程序窗口照样收到点击、右键、双击 |
| Q5 | COWKIT_QRHI_RGBA8=1 | 颜色不变（换字节那条路） |

### 实际测过的（Claude，2026-12-22）
- Linux，Qt 6.4.2（QRhi 那时还是私有头文件，只为在这边检查这个文件），Xvfb + Mesa llvmpipe，OpenGL：别处建的一个窗口把 id 当 HWND 传进去，present 一张 300×200 的已知图（stride 比宽多 7），截屏逐像素比（程序是 cowkit_originals/tests/qrhi_presenter_linux_test.cpp，用法写在它开头）：**0 / 60000 不同**；窗口缩到 160×120 再 present：**0 / 19200 不同**；`COWKIT_QRHI_RGBA8=1` 再来一遍：同样 0。（Linux 上用的是 Qt 自己的子窗口，不是 Windows 那条 Win32 子窗口的路。）
- 0 警告（-Wall -Wextra）；MinGW-w64 x86 / x64 编 Windows 那条路（Linux 的 Qt 6.4 头文件，D3D11 走私有头）：0 警告 0 错误；头文件按 C++11 单独编：0 / 0。
- 没测：MSVC、Qt 6.12 的公开 QRhi 头文件、D3D9（这边没有打过补丁的 Qt）、Windows 上的子窗口和鼠标。

## 0.37.35.55.01 · 合并（Nestopia Qt 1.540.97）

| # | 测什么 | 怎么算过 | 结果 |
|---|---|---|---|
| G1 | xpthunk 和 0.37.35.55 包一样 | diff -r cowkit_win32/xpthunk | **一样**（Claude，2026-12-22） |
| G2 | Nestopia 支线的文件和 0.37.35.03 一样 | diff -r，除 CHANGES / TESTS / README / VERSION.txt / CMakeLists.txt | **一样**（Claude，2026-12-22） |
| G3 | Nestopia 1.540.97 Linux 全编、nst_cpptest | 0 移植警告，606 / 0 | 见 Nestopia 的 docs/TESTING.md 1.540.97 |
| G4 | Windows：上面 0.37.35.55 的 U1–U4、Nestopia 支线的测试 | 同各自那一节 | 未测 |

## 0.37.35.55 · xpthunk：线程池 work 4 个（std::async）

| # | 测什么 | 怎么算过 | 结果 |
|---|---|---|---|
| U1 | x86 / x64 build_msvc.bat | build.log 0 警告；tests.log 六次全 ok（新：thread-pool work 两行） | 未测 |
| U2 | mm4test XP 版导入表（not_cowkit 的 run_all_win10.bat，设 YYX） | `0 missing on XP SP3` | 未测 |
| U3 | mm4test XP 版，COWKIT_XPTHUNK_FALLBACK=1（Win10） | M4 RESULT: PASS——这回 std::async 走的是后备 | 未测 |
| U4 | XP SP3 真机：mm4test | 起得来，M4 RESULT: PASS，听得到 | 未测 |

## 0.37.35.54 · xpthunk：Media Foundation 4 个

| # | 测什么 | 怎么算过 | 结果 |
|---|---|---|---|
| V1 | x86 / x64 build_msvc.bat | build.log 0 警告；tests.log 六次全 ok（新：MF 两行；Y1、Z1 一起测到） | 未测 |
| V2 | M4 的 mm4test XP 版导入表 | 对 XP SP3 0 个缺（没有 mf.dll / mfplat.dll / mfreadwrite.dll） | 2026-12-22 Forrest：没有 mf*.dll 了（MF 这 4 个过）；但还缺 kernel32 的 4 个线程池 work 函数 → 0.37.35.55（U2） |

## 0.37.35.53 · xpthunk：BCryptGenRandom

| # | 测什么 | 怎么算过 | 结果 |
|---|---|---|---|
| Z1 | x86 / x64 build_msvc.bat | build.log 0 警告；tests.log 六次全 ok（新：BCryptGenRandom 两行；0.37.35.52 的 Y1 一起测到） | 未测 |
| Z2 | M3 的 FFmpeg 导入表 | 对 XP SP3 + xpthunk 0 个缺 | 未测 |

## 0.37.35.52 · xpthunk：VT_EMPTY、功耗节流

| # | 测什么 | 怎么算过 | 结果 |
|---|---|---|---|
| Y1 | x86 build_msvc.bat | build.log 0 警告；tests.log 六次全 ok（新：PropVariantToUInt32 VT_EMPTY、SetThreadInformation 三行） | 未测 |
| Y2 | x64 build_msvc.bat | 同上 | 未测 |
| Y3 | mmxp 0.2 build_xp_and_measure.bat 用 0.37.35.52 的 xpthunk_msvc.lib | run_xp_fallback.log 没有 "PropVariantToUInt32 failed" 和 "power throttling" 两种警告，只剩 AvSetMm... 两行 | 未测 |

### 0.37.35.01 的实测（Forrest，Win10，2026-12-22 09:49；xpthunk 自己的 tests.log 还没收到）
- mmxp 0.2 XP 版：build_xp.log 0 警告；headers 5.01 / 5.01、x86、CUI；imports_xp.txt 25 个 DLL、530 个导入，对 YY-Thunks XP SP3 **0 个缺**（没有 avrt、propsys、MF、d3d11、dxgi、bcrypt）。
- run_xp_native：测试音 2025 ms PASS，设备名和 M0 一样；"No QtMultimedia backends found"（插件拿掉了，预料中）。
- run_xp_fallback：测试音 2046 ms PASS，设备名一样（propsys 后备读名字是对的）；多出的警告见 0.37.35.52。

## 0.37.35.01 · xpthunk：Qt Multimedia 的 7 个

只动了 xpthunk。VS 2026 的 **x86** 和 **x64** Native Tools 命令行各跑一次 `cowkit_win32\xpthunk\msvc\build_msvc.bat`。

| # | 测什么 | 怎么算过 | 结果 |
|---|---|---|---|
| X1 | x86 build_msvc.bat | build.log 0 警告；tests.log 六次全 ok（xpthunk_qt6_test 两遍里新加的 InitOnce / avrt / propsys 行） | 未测 |
| X2 | x64 build_msvc.bat | 同上 | 未测 |
| X3 | imports.txt（x86） | 测试程序不导入 avrt.dll、propsys.dll、InitOnceBeginInitialize、InitOnceComplete | 未测 |
| X4 | 回归 | 以前的行（CNG、pdh、GetLocaleInfoEx、CreateFile2 ……）照旧全 ok | 未测 |
| X5 | 打印的两行 | VT_BOOL 转字符串、VT_EMPTY 转 UInt32：两遍的答案记下来，不一样的话后备改成跟 Windows 一样 | 未测 |

## Nestopia 支线 0.37.35.03 · ResourceDll、rc2ui_core

### 要测的
1. Windows（Nestopia Qt 1.540.95，`py tools\win_test.py --clean`）：nst_cpptest、nst_nlgtest 全过（读原版 .nlg 语言包：40 个对话框、2 个菜单、字符串、版本号，坏文件报错）。
2. Windows：Nestopia 里换一个原版语言包（language\*.nlg，比如中文的），对话框、菜单、字符串是那个语言的；Help > About 的版本号对。
3. rc2ui：`python3 tools/rc2ui.py gui/win32/language/language.rc <空文件夹>`，出来的 41 个 .ui、NstQtDialogList.inl、NstQtDialogUi.hpp 和 gui/qt6/language 里的一样。

### 实际测过的
- Linux：Nestopia Qt 1.540.95 的 tools/rc2ui.py（现在 import rc2ui_core）和 1.540.94 的 rc2ui.py 各跑一遍原版 language.rc：41 个 .ui 和两个生成文件逐字节一样（diff -r 无差别）；报告只差一行（DS_SETFONT 那行的说明从 NstQtDialogUnits 改成 DialogUnits_qt）。
- Linux GCC 13.3，Qt 6.4.2 offscreen，Nestopia Qt 1.540.95 整个编、nst_cpptest：见 Nestopia 的 TESTING.md T280。

## Nestopia 支线 0.37.35.02 · 原版 Win32 有、Qt 没有的（从 Nestopia Qt 收进来）

### 要测的
1. Windows（Nestopia Qt 1.540.94 里，`py tools\win_test.py --clean`）：nst_cpptest 全过——它测的就是这五样：DialogUnits（对话框大小、NeededWidth、加宽）、ChooseColor（取消时不改颜色）、KeyMessages::Code / RawCode（方向键带扩展位、Pause、Num Lock、假 Shift）、CpuScheduling（GetInfo、ApplyToProcess、PreferPerformanceCores）。
2. Windows：Nestopia 里方向键、小键盘、Pause 照旧；Options > Input 设键；设 NESTOPIA_KEYLOG=1 玩一会，nestopia-keys.txt 里照旧有 RAW 行和 "keys from raw input"（这回经过 KeyMessages::Observer）。
3. Windows：Options > Preferences 的颜色、Launcher 的颜色用的还是系统的颜色对话框，16 个自定义颜色记得住。
4. 对话框（40 个）大小和以前一样：nst_uipreview。
5. 别的层没动：run_regression.cmd 照旧。

### 实际测过的
- Linux（Ubuntu 24.04，GCC 13.3，Qt 6.4.2 offscreen），Nestopia Qt 1.540.94 整个编（546 个目标）：移植部分 0 警告；nst_cpptest `606 passed, 0 failed`（和 1.540.93 一样）。Windows 那边的代码路（ChooseColorW、WM_INPUT、CPU Sets）这边编不到，要在 Windows 上测。

## Nestopia 支线 0.37.35.01 · OpenGL 2.1

### 要测的
1. Windows：`call win32rhi\tests\run_rhi.cmd`，新加的 `opengl 2.1` 一项（COWKIT_GL_VERSION=2.1）要过；日志里 "requested 2.1, actual …"。老的 opengl auto / 3.3 和别的后端照旧过（OpenGL 的 Core 路改了结构：函数表拆三组、program() 共用）。
2. 没有 WGL_ARB_create_context 的机器（XP、老显卡、或 Windows 自带的 GDI Generic——那个是软件的，默认拒绝，`allowSoftware` 时才用）：auto 要落到 2.1。
3. Qt 适配层的 OpenGL 测试（run_qt.cmd 6）——Forrest 说之后做。

### 实际测过的
- Linux：mingw-w64（GCC 13）x86 和 x64，`-std=c++17 -Wall -Wextra -Wpedantic -Werror -D_WIN32_WINNT=0x0501` 编 rhi_opengl.cpp：0 诊断。
- Linux：tests/run_gl21_headless.sh，Mesa 25.2.8 llvmpipe（兼容上下文，GL 4.5 Compatibility，用 #version 120 的着色器）：7 种尺寸共 2,618,848 个像素，和 Core 路的整数公式不一样的 0 个。没测 WGL 本身（这边没有 Windows）。

## 0.37.35.00 · Qt Adapter

Linux 上 Qt 5.15.15 和 6.8.2 的 offscreen 测试分别在 QT_SCALE_FACTOR=1 和 1.5 通过。Qt 是真实库，GPU 端用测试 Presenter 替代。检查了初次显示、RGB32 行距与地址、区域合并、空更新、透明度、格式转换、隐藏恢复、重建、故障回退像素和双入口。CMake 契约测试采用临时导入目标指向本地 Qt，未验证 Windows SDK 的包发现。Windows MSVC 和实际后端请按 win32rhi/qt/README.md 单独验证。

## 0.37.34.01 · Windows 回归

VS x64 Native Tools 命令行在猫包根目录运行 call run_regression.cmd。保持桌面可见。也可单跑以下各项。

- call cowkit_posix\tests\run_prelude.cmd 测试记录释放、显式退出和清理、join、1024 次创建、固定种子、8 线程混合随机数、UID 和 passwd。使用测试专用记录计数器，正式构建不启用。日志 cowkit_posix\out\prelude_build.log、prelude_run.log。
- call win32rhi\tests\run_rhi.cmd 检查六个 Windows 后端，包含非对称 RGB、忽略高字节、左右和上下裁剪、空帧恢复、重复启动拒绝、停止后重启和首帧。日志 win32rhi\out\rhi_build.log、rhi_run.log。
- call win32rhi\tests\validate_vulkan.cmd 需要 x64 Vulkan SDK 验证层，脚本以 1.4.363.0 这次的英文加载记录为准。日志格式变化时请人工核对 win32rhi\out\vulkan_validation.log。

验证范围：0.37.34.00 基线由用户在 AMD Radeon 上实测六个 Windows 后端通过，ES 3.2 为原生 WGL。本版 Linux 使用临时线程替身运行提取的 POSIX 代码，ASan、UBSan 下测试完成后计数为零，LeakSanitizer 受 ptrace 限制未运行。Mesa 无窗口 Vulkan 测试注入一次表面丢失，含重启和空帧恢复的 9 帧回读通过。Mesa ES 3.0、3.1、3.2 各 7 帧离屏回读通过。Windows MSVC、实际 GPU 故障、Consed 和 XEphem 启动、用户设置路径均待实机验证。

## 0.37.34.00 · ES 验证记录

- 0.37.33.00 基线由用户实测 Windows 10 AMD Radeon，OpenGL 4.6 和 3.3、D3D9/11/12、Vulkan 全通过。Vulkan 设备报告 API 1.3，头文件 363。实例和设备均加载 Khronos 验证层，所提供日志未见 VUID、同步危险或验证错误。
- 本版 Linux Mesa llvmpipe，使用 MESA_GLES_VERSION_OVERRIDE 限定 ES 3.2、3.1、3.0，分别使用独立 EGL 上下文和两个 pbuffer，每次 7 帧 86,016 像素通过。含首次零脏区、填色、DIB 高字节、带填充的行、局部重叠上传、跨表面纹理隔离、裁剪和非整数缩放。强制在 3.0 上请求 3.2 按预期失败。通过 UBSan、公共参数及裁剪测试。分派使用替身后端，Windows ES 文件使用临时 Win32 声明做语法检查。未在 Windows 编译、验证 WGL 或 ANGLE 窗口呈现。Metal 状态不变。

## 0.37.33.00 · 验证范围

Linux GCC C++17 通过版本协商、参数和 1728 项裁剪测试。Windows 与 macOS 分派表用替身后端验证了名称、启动、重复启动和停止。Windows Vulkan 源文件用临时 Win32 声明做语法检查。

在 Linux 用临时测试程序将 Win32 表面换成 VK_EXT_headless_surface，增加交换链回读，Mesa llvmpipe 设备 API 1.4，UBSan 开启。7 帧共 107264 像素与 CPU 预期逐点一致。覆盖软件设备拒绝与允许、双表面、行距、整帧、重叠脏区、调整尺寸、单轴和双轴裁剪、填色。这不覆盖 Windows WSI、实际 AMD 硬件或验证层。

Metal 的 Objective-C++ 代码和离屏测试用 Clang 19 配合临时接口声明检查语法，未使用 Apple SDK，未编译 MSL，未运行。Windows 原生编译、显示、验证层和 Mac 实机测试待做。命令见 win32rhi/README.md。

## 0.37.31.02（2026-12-21）· 原生 OpenGL 3.3 Core

增加 WGL、GLSL 330、独立窗口纹理、局部上传、动态加载、分派与菜单候选键。自动顺序 D3D11 → D3D12 → OpenGL → D3D9 → GDI。D3D9 自动测试同时拒绝 OpenGL。新增独立测试、双后端脚本和五项 OpenGL CTest。计划中 D3D9、OpenGL 已实现，Vulkan 待做，2.1 未启用。

实测：Clang 19 + MinGW-w64 Windows 10 目标，x86/x64，-Wall -Wextra -Werror，OpenGL、分派、Win32 窗口、D3D9、OpenGL 独立测试、xpresenttest 语法检查均零诊断。Linux 下临时用 EGL 代替窗口调用，Mesa llvmpipe 3.3 Core 实跑原后端的 GL 代码和 GLSL。7 帧各 128×96，86,016 个像素与 CPU 预期一致。覆盖缩放、裁剪、行距、填色、局部更新、两张纹理隔离和软件渲染器拒绝。该测试未验证 WGL 和 Windows 桌面。

待测：Win10 MSVC x64/x86、WGL 实机像素、窗口事件、丢失和回退、D3D9/11/12/GDI、Nestopia win_test.py。

- 见 win32rhi/README.md，先运行 run_smoke.cmd，再在启用 Win32RHI 的宿主构建目录执行 `ctest -C Release -R xpresenttest -V --output-on-failure -O present.log`。
- opengl、d3d9 各测 forced、lost、fail、auto、refused。前两个需要实际选中指定后端；fail 验证转 GDI；auto 验证前序拒绝后选中目标；refused 验证强制后端被拒绝时不尝试其他 GPU。抓屏失败为 SKIP，不能算通过。
- 用真实 Motif 窗口检查拖动、遮挡后重绘、菜单点击、跨屏 DPI、最小化恢复、退出、再次创建。确认无 opengl32.dll 静态导入。

## 0.37.31.01（2026-12-21）· Win32RHI D3D9

合并 0.37.31 和 Nestopia 0.37.30.01 的 CrashReport、WindowDrops_qt。增加原生 D3D9 呈现、动态加载、分派和菜单候选键。自动按 11 → 12 → 9 → GDI，强制时只尝试指定 GPU API。测试拒绝列表支持逗号。增加独立测试和五项 CTest。三个计划后端中完成第一项代码，OpenGL、Vulkan 待做。

已测：Clang 19 + MinGW-w64 头，x86 / x64，_WIN32_WINNT=0x0501，-Wall -Wextra -Werror 语法检查通过（D3D9、分派、Win32 窗口、独立测试、xpresenttest）。Linux 临时模拟设备测试通过（ASan/UBSan，容器不支持 LeakSanitizer，未检查泄漏）。尚未在 Windows 链接或运行。

- 本地模拟覆盖缺 DLL、键映射、重复启动、带行距的纹理、脏区裁剪、双窗口释放交换链后 Reset、零尺寸恢复、绘制失败和设备丢失。未模拟真实驱动和屏幕。
- Windows 待跑：win32rhi/README.md 的独立测试，验证颜色、双窗隔离、缩放、边缘填色、局部更新和尺寸变化。检查 dumpbin /imports 不静态加载 d3d9.dll。另测 XP x86。
- 新 CTest 后缀 forced / lost / fail / auto / refused 分别检查 D3D9、模拟丢失后恢复、出错转 GDI、拒绝 11 和 12 后选 9、强制 9 被拒时只走 GDI。检查实际呈现信息和屏幕像素，抓屏失败返回 77 记跳过。注入丢失测试走外层重建，另需实测驱动重置。
- 回归自动、强制 11/12、off、保存选择、缩放、多窗口、休眠恢复和关闭 Win32RHI 的 GDI 构建。Nestopia 重跑 win_test.py、MIDI、拖放和崩溃报告。

## 0.37.30.01（WindowDrops_qt、CrashReport，从 Nestopia Qt 来）

### 要测的
1. Nestopia Qt 1.540.90 的 win_test：nst_cpptest 的 T228（拖文件进主窗口，现在走 CowKit 的 WindowDrops）、T139 等用到 CrashReport 的地方照旧全过；CowKit 的文件 MSVC 0 警告。
2. Nestopia 手动：把 .nes 拖进窗口能开（同 1.540.83 的 T228）。
3. 以后同步回 Consed 时：CowKit 自己的 ctest（cowkit_originals 多了两个文件、dbghelp）。

### 实际测过的
- Linux（Qt 6.4.2）：编进 Nestopia 1.540.90，0 警告。没跑测试（Forrest："只搬不测"）。

## 0.37.23（CMake AUTOGEN 警告）

### 要测的
1. Windows，3a_m8_04：configure_x64.log 里没有 "AUTOGEN: No valid Qt version"、没有 "Win32RHI comes later"；其余同 3a_m8_03（22/22、2164、CowKit 0）。

### 实际测过的
- Windows（Forrest，2026-12-18 19:03）：3a_m8_03（0.37.22）ctest 22/22、run_consed_tests 9/9、警告 2164 / CowKit 0；xfilltest 672、x3btest PASS。
- Linux（QT）：配置 0 条 CMake 警告，ctest 9/9。

## 0.37.22（3a GDI：图案 + 遮罩；设置 ini 路径）

### 要测的
1. Windows，3a_m8_03：ctest 22/22（xfilltest 672 全过、x3btest 全过）；警告 2164、cowkit_0.37.22 0。
2. 顺便：3a 的 Consed 照常（Aligned Reads 滚动、菜单）。

### 实际测过的
- Windows（Forrest，2026-12-18 17:42–18:07）：qt3b_m6_08 22/22，警告 2164、CowKit 0；Direct3D 11 / 12 在 AMD Radeon 上（3b QRhi、3a Win32RHI 都是）；3a_m8_02 20/22（本版修的两项），3a 标题栏好了（17:36 "有了 而且都好使"）。
- Wine：见 CHANGES 0.37.22。

## 0.37.21（MSVC 警告、3a 标题栏）

### 要测的
1. Windows：3a_m8_02、qt3b_m6_08 的 build_x64.log 里 cowkit_0.37.21 的 warning C 是 0；总数 3a 2164、3b 2164（两边都回到 m6_05 的数）。
2. 3a：Consed 主窗口、Aligned Reads 等都有标题栏，能拖、能最大化 / 最小化 / 关；改窗口大小后窗口不跳到屏幕左上角。
3. 两边的 run_tests.bat 照旧全过（22 / 22）。

### 实际测过的
- Windows（Forrest，2026-12-18 16:29 / 16:42）：qt3b_m6_07、3a_m8_01 编译 0 错误；警告 2172 / 2171（新增的都在 CowKit，本版修）；3a 的 win32rhi、backend_win32、GDI 代码 MSVC 0 警告；3a 主窗口无标题栏（本版修）。
- Linux / Wine：见 CHANGES 0.37.21。

## 0.37.20（3b：运行中退回 QPainter、往下试的顺序）

### 要测的
1. Windows，Consed qt3b_m6_07：rhipresent_qt.cpp / backend_qt.cpp MSVC 0 警告。
2. ctest 22 个全过：_rhilost "started again"、_rhifail "QRhi Direct3D 11 stopped: a present failed"（之后窗口是 QPainter，屏幕像素仍对）、_autonext "Direct3D 12 …（Direct3D 11 not possible: refused for the test）"、_d3d12。
3. 手动：Consed 开着时设 TEST_FAIL（set COWKIT_X11_RHI_TEST_FAIL=50 再启动，用一会儿）：窗口切成 QPainter 时有没有跳位置、丢焦点、闪；菜单、对话框还正常。有条件：更新显卡驱动 / 远程桌面。

### 实际测过的（Linux，2026-12-18）
见 CHANGES 0.37.20。Windows：等 Forrest。

## 0.37.19（Win32RHI：Direct3D 12）

### 要测的
1. Windows，Consed 3a_m8_01：win32rhi/d3d12/rhi_d3d12.cpp MSVC 0 警告；header rule "10 Win32-side files"；dumpbin 仍没有 d3d12.dll / dxgi.dll / d3d11.dll。
2. ctest 22 个全过：_d3d12 打 "Direct3D 12 on <你的显卡>"；_autonext 打 "Direct3D 12 on …（Direct3D 11 not possible: refused for the test …）"。
3. 手动：Graphics API 菜单选 Direct3D 12 重启 → "Now: Direct3D 12 on …"；同 0.37.18 的手动项（滚动、拖动改大小、最小化、高 DPI）在 Direct3D 12 下再看一遍，和 Direct3D 11 比有没有不同（闪、黑块、慢）。

### 实际测过的（Wine / Linux，2026-12-18）
见 CHANGES 0.37.19。Windows：等 Forrest。

## 0.37.18（Win32RHI：Direct3D 11 出图）

### 要测的
1. **Windows，Consed 3a_m7_01**：编译 0 错误、cowkit 0 警告（新的 win32rhi/*.cpp 在 MSVC 下也要 0）；配置里 "Win32RHI presenter ON"；header rule "8 Win32-side files"；dumpbin consed.exe 仍没有 d3d11.dll / Qt6（运行时才找）。
2. ctest 全过（20 个）：xpresenttest 打 "presented by: Direct3D 11 on <你的显卡> (feature level 11_x)"，PASS；_qpainter（COWKIT_X11_RHI=off）是 GDI；_rhilost 有 "started again"；_rhifail 有 "Direct3D 11 stopped"。
3. 手动：Consed 平常用（滚 Aligned Reads、开菜单、拖窗口、改窗口大小、最小化再恢复），看有没有黑块、闪、慢；Graphics API 菜单选 Off 重启 → GDI，选回 Automatic → Direct3D 11；高 DPI 屏上字和线是不是清楚的像素。
4. 有条件的话：开着 Consed 更新显卡驱动或远程桌面连进来（设备丢失 / 没有 GPU），看是不是自己重建或改回 GDI。

### 实际测过的（Linux / Wine，2026-12-18）
见 CHANGES 0.37.18。Windows：等 Forrest。

## 0.37.17（文字归 core；GDI 不带 Qt；xfonttest）

### 要测的
1. **Windows，Consed 3a_m6_01（默认 GDI，不带 Qt）**：配置时 "Consed: no Qt"；编译 0 错误、cowkit 0 警告；header rule "156 X-side files, ..., 4 Win32-side files"；dumpbin /dependents consed.exe 里没有 Qt6*.dll（run_consed_tests.py T1 查）。
2. ctest 全过（18 个）；xfonttest "7 fonts the same"；xdifftest "29 same"。
3. 手动：Consed 的字（Aligned Reads 的碱基、菜单、按钮、对话框）看起来和以前一样（字形一样，字宽一样）；把 build_x64 文件夹拷到没装 Qt 的地方 consed.exe 照样能开。
4. （可选）GDI_QPAINTER：ctest 25 个，所有 GDI check 0 differed；3b（-DCONSED_COWKIT_X11_BACKEND=QT）：xfonttest、xdifftest 也全过。

### 实际测过的（Linux / Wine，2026-12-18）
见 CHANGES 0.37.17。Windows：等 Forrest。

## 0.37.16（miarc.c：宽圆弧；后端不画形状）

### 要测的
1. **Windows，Consed 3a_m5_01**：编译 0 错误、cowkit 0 警告（新的 core/mi/miarc.c 在 MSVC /W4 下也要 0）；header rule "155 X-side files"。
2. ctest 全过；xdifftest "27 same as the real X server, 0 known differences"（新的两项 wide_arcs、wide_arcs_dash_xor 都 ok；3a 和 3b 都是）。
3. 手动：Consed 里用宽圆弧的地方如果有就看一眼；Motif 的单选按钮、虚线框照旧。
4. 3b 编译（-DCONSED_COWKIT_X11_BACKEND=QT）：draw_qt.cpp 去掉 7 个函数后 0 警告（没有没用到的函数）。

### 实际测过的（Linux / Wine，2026-12-18）
见 CHANGES 0.37.16。Windows：等 Forrest。

## 0.37.15（mi：宽线、圆弧）

### 要测的
1. **Windows，Consed 3a_m4_01**：编译 0 错误、cowkit 0 警告（新的 core/mi/*.c 在 MSVC /W4 下也要 0：这边只能用 gcc -Wconversion 近似，MSVC 实际怎样要看你的日志）；header rule "154 X-side files"。
2. ctest 全过；xdifftest "25 same as the real X server, 0 known differences"（3a 和 3b 都是）。
3. 手动：Motif 的单选按钮（圆）、Consed 里有圆弧或宽线的地方（如果有）、虚线框。

### 实际测过的（Linux / Wine，2026-12-18）
见 CHANGES 0.37.15。Windows：等 Forrest。

## 0.37.14（填充和复制全归 GDI；xfilltest）

### 要测的
1. **Windows，Consed 3a_m3_01（WIN32 + GDI_QPAINTER）**：编译 0 错误 0 警告（cowkit）；ctest 23/23，新的 cowkit_x11_xfilltest 和 xfilltest_gdicheck 都是 "XFILLTEST RESULT: PASS (672 cases)"、"0 differed"。
2. 3b（-DCONSED_COWKIT_X11_BACKEND=QT）：xfilltest 也是 672/672（QPainter 的 stipple 修好了）。
3. 手动：Motif 里灰掉（insensitive）的按钮和菜单项（stipple）、选中高亮、滚动。

### 实际测过的（Linux / Wine，2026-12-18）
见 CHANGES 0.37.14。Windows：等 Forrest。

## 0.37.13（开关改名）

### 要测的
1. Consed 3a_m2_02：配置那行写 "drawing GDI_QPAINTER"；其余同 0.37.12。
2. `-DCONSED_COWKIT_X11_WIN32_DRAW=GDI` 配置时停下，说 NOT PORTED YET。

### 实际测过的（Linux / Wine，2026-12-18）
Wine 测试和 0.37.12 同一份代码（只改名字）；cmake 那几行见 CHANGES。

## 0.37.12（GDI 画图，tier 3a-M2）

### 要测的
1. **Windows，Consed 3a_m2_01（build_x64 = WIN32 + GDI）**：编译 0 错误，cowkit 0 警告；header rule "… 3 Win32-side files"。
2. ctest 全过，多了 cowkit_x11_x3btest_gdicheck、cowkit_x11_xdifftest_gdicheck、consed_autotest_gdicheck（三个都要 "0 differed"）；xpresenttest 信息行 "drawing: GDI + QPainter"。
3. 手动同 0.37.11 的单子，再看：滚动 Aligned Reads（CopyArea 走 GDI）、选中高亮（GXxor 填充）、各种线。
4. 按 QPAINTER 编一份（-DCONSED_COWKIT_X11_WIN32_DRAW=QPAINTER）还和 3a_m1_01 一样。

### 实际测过的（Linux / Wine，2026-12-18）
见 CHANGES 0.37.12。Windows：等 Forrest。

## 0.37.11（Win32 窗口那一半，tier 3a-M1）

### 要测的
1. **Windows，Consed 3a_m1_01（build_x64 = WIN32 后端）**：编译 0 错误，cowkit 0 警告（win32/backend_win32.cpp、qt/draw_qt.cpp）；header rule 那行写 "1 Win32-side files"。
2. ctest 全过（x3btest 60、xdifftest、xpresenttest 两次——信息行是 "GDI (Win32 windows, StretchDIBits…"）、Consed 的 16 个；A11 菜单只列 Automatic 和 Off；R2 "GDI (off: chosen in the menu…"。
3. 手动：窗口能拖、能缩放、最小尺寸；菜单弹出不抢焦点，点菜单外面菜单关；Aligned Reads 打字（含 Caps Lock、Shift、小键盘）、方向键、滚轮；中键；复制粘贴跟记事本来回（多行）；光标（等待、I 形）；Alt+F4 关窗；150% 缩放下窗口大小对、像素清楚、点的位置对。
4. **Consed 3a_m1_01 按 QT 后端编（-DCONSED_COWKIT_X11_BACKEND=QT，build_x64_qt）**：和 m6_05 一样（拆开没改行为）。

### 实际测过的（Linux / MinGW，2026-12-18）
见 CHANGES 0.37.11。Windows：等 Forrest。

## 0.37.10（存出图方式）

### 要测的
1. **Windows，Consed m6_05**：x3btest 60 项过；consed_autotest A11（菜单列出 Direct3D 11、Direct3D 12、Vulkan（编进去才有）、OpenGL；选 Off 存下）、consed_autotest_reopen R2（这次启动是 "QPainter (off: chosen in the menu)"，再改回 Automatic）。测试用的设置文件在 build_x64\autotest_data\edit_dir\consed_settings.ini，不碰注册表。
2. 手动：Consed 的 Options > Graphics Settings > Graphics API 选 Direct3D 12，重开 Consed，Graphics Settings 里 "Now:" 那行是 Direct3D 12；`set COWKIT_X11_RHI=off` 再开，Now 是 QPainter (COWKIT_X11_RHI=off)，菜单底下写着环境变量优先。注册表 HKCU\Software\Consed\Motif\rhiBackend 跟着变。
3. 编译 0 警告；默认编译和 0.37.9 一样。

### 实际测过的（Linux，2026-12-18）
见 CHANGES 0.37.10。Windows：等 Forrest。

## 0.37.9（prelude stat 64 位）

### 要测的
1. **Windows，Consed m6_04**：bigfiletest 的 C1（prelude 下的 stat）ok，st_size = 2147487744；C0（不经 prelude 的 _stat64i32）是说明用的，预计失败（EOVERFLOW），以此证明改动有必要。
2. 编译 0 警告（cowkit_0.37.9）；Consed 其余测试照旧。

### 实际测过的
1. MinGW 头文件语法检查；Linux 不涉及。Windows：等 Forrest。

## 0.37.8（C4702）

### 要测的
1. **Windows，Consed m6_02**：警告 2164，cowkit 0 条（不再有 qnumeric.h 的 C4702）；其余同 0.37.7。

### 实际测过的
1. 0.37.7 在 Windows 上（Consed m6_01，2026-12-18 06:27 的 build_x64.log）：1118 步 0 错误，只多这 2 条。
2. Linux gcc：改动只在 `#ifdef _MSC_VER` 里，编译结果不变。

## 0.37.7（QRhi 出图）

### 要测的
1. **Windows，Consed m6_01**：编译 0 错误；configure 日志里 `cowkit_x11: QRhi presenter ON`；头文件规矩 141 / 3 / 2；警告 2164（cowkit 0 条）。
2. ctest 7/7：多了 cowkit_x11_xpresenttest（QRhi）、cowkit_x11_xpresenttest_qpainter；两个都 PASS（桌面锁着时可能 SKIP）。xpresenttest 的 `presented by:` 应是 `QRhi: Direct3D 11 on <你的显卡>`，_qpainter 那个是 QPainter。
3. Consed 照常开，界面看着和 m5_08 一样（画图没变，只是怎么送上屏变了）；`set COWKIT_X11_RHI=d3d12`、`vulkan`、`opengl`、`off` 各开一次也一样。
4. 拖窗口、缩放、遮住再露出、最小化再还原：不花屏、不留黑块；Aligned Reads 按 `>>` 不卡。
5. 默认编译（不开 COWKIT_X11）和 0.37.6 一样（tools/cowkit_test_windows.ps1）。

### 实际测过的（Linux，2026-12-18）
1. Xvfb + xcb：xpresenttest QPainter / QRhi OpenGL（llvmpipe）/ QRhi Vulkan（lavapipe）PASS；Y 翻转弄反 → FAIL 768/768；RGBA8 路 PASS；offscreen ctest 4/4。
2. Consed m6_01 的 consed_autotest（Linux 测试版）：QRhi OpenGL 40/40、QPainter 40/40 过。（以前 ~10% 在 A7 崩，是 Consed 树里 libXt 的毛病，不是猫包的；见 Consed m6_01 的 README。）
Windows：等 Forrest。

## 0.37.6（x3btest C4456）

### 要测的
1. **Windows**：Consed m5_08 编译警告 2164（cowkit 0 条），ctest 5/5。

### 实际测过的（Linux，2026-12-18）
1. x3btest 用 gcc -Wshadow 编，这一处不再报；ctest 2/2。
0.37.5 在 Windows 上（Consed m5_07，2026-12-18 01:16–01:18）：0 错误，ctest 5/5（cowkit_x11_x3btest、cowkit_x11_xdifftest、consed_autotest），只有这 1 条警告。

## 0.37.5（测试钩子）

### 要测的
1. **Windows**：Consed m5_07 里 ctest 全过（cowkit_x11_x3btest 57 项，含钩子 2 项；consed_autotest A1–A8）。
2. 默认编译和 0.37.4 一样。

### 实际测过的（Linux，2026-12-18）
1. COWKIT_X11 单独编，ctest 2/2，x3btest 57 项全过；Consed m5_07 的 consed_autotest（Linux 测试版，同一份驱动文件）A1–A8 过、退出码 0；把 ContigList 名字故意写错时在 A2 停下、退出码 1。
Windows：等 Forrest。

## 0.37.4（猫包自己编 cowkit_x11、prelude）

### 要测的
1. **Windows：猫包单独编 cowkit_x11**（README 的"cowkit_x11（0.37.4 起猫包自己编）"那几行命令，libX11 树借 Consed m5_05 的）：0 错误；`cowkit_x11: checking the header rule` 那行 ok（141 / 1 / 2）；cowkit_x11 自己的文件 0 警告（警告只在 third_party\x11 的 libX11 文件里）；ctest 2/2 过（cowkit_x11_x3btest：55 项；cowkit_x11_xdifftest：20 同 + 5 已知）。
2. **Windows：Consed m5_05 改走猫包的 CMake 以后，结果和 m5_04 一样**（m5_05 的 README）：x3btest、xmmenutest、xdifftest 全过；Consed 照常开。
3. 默认编译（不开 COWKIT_X11）和 0.37.3 一样（tools/cowkit_test_windows.ps1）。

### 实际测过的（Linux，2026-12-17）
1. 单独编（Qt 6.8.3 offscreen，借 m5_04 的 libX11 树，换 config.h、去掉 imTrans.c、符号收成局部）：0 错误，ctest 2/2 过。
2. Consed m5_05 的 CMake 在 Linux 上配置、生成通过，链接关系对（cowkit_x11、cowkit_x11_xext 进了 consed、Xt、Motif 的链接）。
3. 默认编译：这次没碰默认编译用到的任何文件。
1–3 的 Windows 部分：等 Forrest。

## 0.37.1（D9025、servicepack 默认）

### 要测的
1. **Windows（Forrest）**：Vital 1.0.6.84 编译日志 `warning|error`（除 vst3sdk）一条都没有；cowkit_juce_qt 照旧全过。
2. **Windows**：CowKit 单独编（tools/cowkit_test_windows.ps1，顶层，会编 xpthunk / servicepack）：0 警告，D9025 没了；servicepack 的两个入口测试程序照旧过。
3. Linux：单独编 0 警告、ctest 全过；Vital 84 全套照旧。

### 实际测过的（Linux，2026-12-11）
3. 单独编（所有层）0 警告，ctest 7/7 过。Vital 1.0.6.84 全套 21 项 rc 全 0，render MD5 照旧，和 83 去噪后比只有时间戳和帧率（59 / 58）。这两处改动都只在 MSVC 下起作用，Linux 上确认的是没碰坏别的；规则本身用一个小 CMake 项目验证过（按目标属性加、不加开关）。
1、2：等 Windows。

## 0.37.0（两支合并）

### 要测的
1. Linux 单独编（所有层）：0 警告；ctest 全过（7 个：juce、juce_qt、originals、motif、posix、deploy_linux 等）。
2. motif 的 FixedFontsTest：offscreen、xcb 都全过（关掉 hinting 以后）；单独编 Consed 原来的 0.23.10 对照。
3. deploy_linux_test：全过（表里补了 libresolv、webp 两个）。
4. 放进 Vital 1.0.6.82 编（`third_party/cowkit_0.37.0`）：0 警告；全套检查和 82 去噪后比一样；windows_check 过（NOMINMAX）。
5. xpthunk 的 check_without_msvc.sh（i686、x86_64 MinGW）全过。
6. **Windows（Forrest）**：Consed 那边原来的整套（tools/cowkit_test_windows.ps1、xpthunk 的 build_msvc.bat x64 / x86）——改动只有 NOMINMAX 和 FixedFonts 的 hinting，所以重点看 FixedFontsTest 在 Windows 上过不过、xpthunk 六次全过。Vital 那边：82 换上 0.37.0 以后 cowkit_juce_qt 全过。

### 实际测过的（Linux，2026-12-10）
1. 0 警告；ctest 7/7 过（合并后第一次跑：motif 挂 111 项、deploy_linux 挂 3 项——见 2、3）。
2. 改前 offscreen 289 过 111 挂（À–ÿ、¡、ª、º，hinting 把它们挪了一行）；单独编 Consed 的 0.23.10 在这台机器上一样 289 / 111，所以不是合并造成的。改后 offscreen、xcb 各 450 项全过。
3. 改前 53 过 3 挂（libresolv.so.2 不在表里；Recommends 少 libwebpdemux2、libwebpmux3）；改后 56 项全过。
4. Vital 1.0.6.82 + 0.37.0：编译 0 警告，全套 21 项除 windows_check 外全 rc=0，render MD5 照旧 76c6df1b…；windows_check 第一次挂 11 个 Consed 文件（没 NOMINMAX），加上以后全过。和 82 去噪后比：多了 Consed 那支的测试类（cowkit_originals_tests 87 项全过），其余是路径和已知噪声（ALSA、jackd XRun、进度帧数）。
5. 14 项 ok，0 失败（i686 的 MinGW 是这次新装的）。
6. 等 Forrest。

## 0.36.7

### 要测的
1. Windows（Vital 1.0.6.82 里，Release）：ZipFileTest 的 inflateAsZlib、everySingleByteFixed 都过；挂的话 `inflate: trace` / `inflate: byte` 那几行（会写出进了哪一支）。
2. Windows 单独编 Release、Debug 各一次：同上。
3. Linux：单独编 0 警告，ctest 全过；手写四段的 trace 写出分支。

### 实际测过的（Linux，2026-12-09）
1–2. 等 Forrest。0.36.6 单独编（12-09）：Debug 过、Release 挂——这版要修的。
3. 单独编（Release）0 警告；ctest 4 / 4；ZipFileTest 9 项全过（everySingleByteFixed 2,560 种）；trace 写出分支，如 "0300"：`block: header 3, last 1, type 1; fixed; [s256] ended finished`。
- 0.36.6 上：GCC -O2 + UBSan + ASan，手写四段 + 3,000 轮随机往返 / 改坏 / 截断：没有未定义行为，往返 0 处错（算法 0.36.7 没变）。

## 0.36.6

### 要测的
1. Windows（Vital 1.0.6.79 里）：ZipFileTest::inflateAsZlib 还挂的话，`inflate: trace` 三行抄给我。
2. Linux：单独编 0 警告，ctest 全过；四段手写数据的 trace 和上面的一样。

### 实际测过的（Linux，2026-12-09）
1. 等 Forrest。
2. 单独编（Release）0 警告；ctest 4 / 4；"0300" → 结束码、0 字节，"4b0400" → "a"，"4b0200" → "b"，stored "010100feff62" → "b"，trace 如 CHANGES。

## 0.36.5

### 要测的
1. Windows（Vital 1.0.6.76 里）：ZipFileTest::inflateAsZlib 还挂的话，`inflate: fixed codes:` 那行抄给我；再照 Vital README 1.0.6.76 的说明单独编一次 CowKit（Release 不带 Vital 的 /fp:fast、和 Debug 各一次）跑这项。
2. Linux：单独编 0 警告，ctest 全过（offscreen、xcb）；describeFixedCodes 的一行如上。

### 实际测过的（Linux，2026-12-07）
1. 等 Forrest。
2. Linux 单独编（Release）0 警告；ctest 4 / 4 过（offscreen、xcb 各一次）；describeFixedCodes 打出的和上面那行一字不差。

## 0.36.4

### 要测的
1. Windows（Forrest，Vital 1.0.6.75 里）：cowkit_juce_qt_tests 25 个类全过；还挂的话 `inflate:` 五行抄给我。
2. Linux：单独编 0 警告，ctest 全过（offscreen、xcb）；JUCE 对照（/tmp/d57）inflate 20 万条、zip 2,000 个场景重跑 0 不同。

### 实际测过的（Linux，2026-12-07）
1. 等 Forrest。
2. 单独编（/tmp/ck364）0 警告；ctest 4 个全过（10 / 25 / 7、xcb）。JUCE 对照（/tmp/d57）用 0.36.4 重编：inflate 20 万条、zip 2,000 个场景（6,051 个条目）0 不同。

## 0.36.3

### 要测的
1. Windows（Forrest，Vital 1.0.6.74 里）：cowkit_juce_qt_tests 25 个类全过（ZipFileTest::inflateAsZlib）；还挂的话 `inflate:` 开头的五行抄给我。cowkit_originals_tests 7 全过（WidgetTreeInputTest 的控件树加了无外框）。
2. Linux：单独编 0 警告，ctest 全过（offscreen、xcb）；inflate 码表现建前后，0.30.0 的对照（9,000 个 zip、260 万条 inflate）重跑 0 不同。

### 实际测过的（Linux，2026-12-06）
1. 等 Forrest。
2. 单独编（/tmp/ck363）0 警告；ctest 4 个全过（10 / 25 / 7、xcb）。0.30.0 的 JUCE 对照（/tmp/d57）用 0.36.3 重编：inflate 20 万条、zip 2,000 个场景（6,051 个条目）0 不同。无外框在 Linux 上看不出区别（原来就没有外框）。

## 0.36.2

### 要测的
1. Windows（Forrest，Vital 1.0.6.73 里）：cowkit_juce_qt_tests 25 个类，FileFunctionsTest、WidgetsTest 过；ZipFileTest::inflateAsZlib 如果还挂，那一行 `inflate: round …` 抄给我。
2. Linux：单独编 0 警告，10 / 25 / 7 全过。

### 实际测过的（Linux，2026-12-06）
1. 等 Forrest。
2. 单独编（/tmp/ck362）0 警告；ctest 4 个全过（10 / 25 / 7 和 xcb）。改的三处在 Linux 上本来就过，Windows 上的结果等 Forrest。

## 0.36.1

### 要测的
1. Windows（Forrest，Vital 1.0.6.72 里）：cowkit_juce_tests 编过；RtAudio.cpp 没有 C4996；三个测试程序 10 / 25 / 7 全过（SystemStatsTest::crashHandlerThenKilled 在 Windows 上是 SKIP）。
2. Windows：Vial.exe 的 About 页里设备名字（含中文或特殊字符的声卡名）照常显示——RtAudio 改的那个函数就是转设备名的。
3. Linux：单独编 0 警告、10 / 25 / 7 全过。

### 实际测过的（Linux，2026-12-06）
1. 等 Forrest。
2. 等 Forrest。
3. 单独编（/tmp/ck361）0 警告；ctest 4 个全过（10 / 25 / 7 和 originals 的 xcb）。

## 0.36.0

### 要测的
1. 单独编 0 警告；cowkit_juce_tests 10、cowkit_juce_qt_tests 25（多 WidgetsTest、AudioDeviceSelectorTest）、cowkit_originals_tests 7 全过。
2. 和 JUCE 对照：sel_diff 0 不同；pix_diff 差 > 8 的不超过 0.2%；两个都有负对照。
3. 负对照（代码改坏，各自报出）：见实际测过的。
4. Windows（Forrest）：Vital 1.0.6.71 里编过、两个测试程序全过；Vial.exe 的 About 页里能选声卡。
5. macOS 的 setPeerConstrainer：harness（GNUstep）2,000 个场景全过；负对照 6 个都报出；.mm 用 clang -Wall -Wextra -Wconversion -Wsign-conversion -Wshadow -Wold-style-cast -Wzero-as-null-pointer-constant 0 警告。真 Mac 上（Forrest，做 Mac 版时）：Vial 拉窗口的边和角，宽高比不变、不小于最小大小；松手后存窗口大小。

### 实际测过的（Linux，2026-12-05）
1. 单独编 0 警告；10 / 25 / 7 全过。第一次挂三项，都是测试自己的：测试里的假设备的类型名和它所属的类型对不上（"Made Up"）；勾的外框量的时候没给浮点误差；Label 没设 look-and-feel 时边框是默认 look-and-feel 的不透明黑（CowKit 的规矩），测试改成给它 V4。勾的形状改成放进正好一格的方框（原来斜接的角会出框）。
2. sel_diff 2,000 个场景 0 不同；pix_diff 0.13%、最大 35；负对照（点击右移 30、颜色暗 10%）都报出。
3. 负对照 9 个（neg71/negck.py）全报出：Label 挂在左边时不算边（295 个场景不同）、setText 不选同名的项（184）、表变短时照 Qt 挪选中（300 个场景没碰到，2,000 个里 4 个不同）、面板里采样率前的空隙减半（279）、Test 按钮总是能按（213）、声道能少于最少的（10）、按钮背景不改饱和度（像素 9.3%）、框的箭头 1 像素粗（0.36%、最大 131）、棋盘格从 0 数格（单元测试）。原来想的"MIDI 表的高度少减一个空隙"看不出来：两边都没有 MIDI 输入，表永远是空的两行高，换成了面板的空隙那条；棋盘格那条第一次没报出，测试取的点都在格子中间，加了格子边上的两个点。
4. 等 Forrest。
5. harness 2,000 个场景 0 失败（Qt 自己的方法先调、边、限制、大小都对）；负对照 6 / 6：下边算错（大小 1502×939 应为 1565×978）、左上角没保持、Qt 自己的方法不调、不调 resizeStart、关窗口后还挂着、限制为空。第一次编：头文件只在 __APPLE__ 下声明，harness 加了 COWKIT_MAC_CONSTRAINER_HARNESS；严格警告第一次 20 条旧式转换（__bridge 和 (NSWindow*)，没开 ARC 用不着 __bridge），改成 static_cast / reinterpret_cast、nil → nullptr。真 Mac 没测。

## 0.35.0

### 要测的
1. 单独编：0 警告（RtAudio、RtMidi 也加 -Wall -Wextra）；cowkit_juce_tests 10 个类、cowkit_juce_qt_tests 23 个类、cowkit_originals_tests 7 个，全过。
2. AudioDeviceManager / AudioSourcePlayer / AudioAppComponent / ChangeBroadcaster：假设备类型下默认设备、错误信息、采样率、回调相加、测试音、变化消息、设备从列表消失、MIDI 分发、增益渐变。
3. 真的 RtAudio 驱动：Windows 是 Windows Audio、DirectSound；Linux 第一个是 ALSA；有声卡时开一次、收到几块、开始 / 停止各一次（没有声卡时跳过）。
4. MidiMessageCollector、BigInteger、Time、SystemStats（Linux / macOS：崩溃处理函数拿到信号、进程被 SIGKILL）、KeyPress（Windows 以外：记下的键）、getIntValue / getFloatValue。
5. 和 JUCE 6.0.5 对照：adm_diff（设备管理器 + 源播放器）、collector_diff、strings_diff。
6. 负对照：对照程序的 --negative；代码里改坏几处（见实际测过的）。
7. Windows（Forrest）：Vital 1.0.6.70 里编过、0 警告、两个测试程序全过；AudioDeviceManagerTest::rtAudioTypes 在有声卡的机器上不是 SKIP。

### 实际测过的（Linux，2026-12-05）
1. 单独编 0 警告；10 / 23 / 7 全过。
2. 都过。第一次两项是测试写错了：名字 " one " 在列表里找得到（去空白、不分大小写），但设备类型照原名建、建不出来——JUCE 也这样，报的是 "Can't open the audio device!"；设备从列表消失后 JUCE 拿"还写着那个设备"的设置重开，失败，最后没有设备——期望改成这样。
3. 这里没有声卡：ALSA 没设备，跳过；起一个 JACK 的假声卡（jackd -d dummy）后，JACK 类型开得起来、收到块、开始 / 停止各一次。
4. 都过。
5. adm_diff 2,000 + 2,000 个场景 0 不同；collector_diff 20,000 个场景 0 不同（时间戳在上一块之前的，JUCE 自己 MidiBuffer::clear 的 bug 造成 15,575 个不同，单独报）；strings_diff 200 万 0 不同（第一次 70,687 个不同：JUCE 的 getIntValue 是 atoi，收 '+'、长数字的截法也不同；getDoubleValue 前面的空白 CowKit 多认了 Unicode 的——都改了）。
6. 对照程序的 --negative 全报出。
7. 等 Forrest。

## 0.34.0

### 要测的
1. 单独编：0 警告；测试程序全过（8 / 21 / 7）。
2. downloadToFile：先删再建目标；连不上不给任务、不调监听者；每块 32 KB 或剩下的；读前报进度；没读够算出错、404 不算；finished 在任务线程上；删掉任务时不调 finished。
3. create / loadFileAsString / readLines / addLines 照 JUCE。
4. 和 JUCE 6.0.5 对照（下载、文件函数）。
5. 负对照：块改 16 KB；没读够不算出错。
6. Windows（Forrest）：Vital 1.0.6.69 里编过、0 警告、测试全过。

### 实际测过的（Linux，2026-12-05）
1. 单独编 0 警告；8 / 21 / 7 全过。
2–3. URLTest::downloads、FileFunctionsTest::createAndReadLinesAsJuce、StringFunctionsTest::addLinesAsJuce 过。
4. 下载 906 种情形 0 不同（负对照 18）；文件函数 612,000（root）+ 102,000（nobody）0 不同（负对照 22,406）。
5. 两个都报出，还原后全过。
6. 等 Forrest。

## 0.33.0

### 要测的
1. 单独编：0 警告；四个测试程序全过（8 / 21 / 7 / 5）。
2. TextButton：构造的字和提示、颜色号、画的时候先背景（开 / 关的颜色）后字、没有 TextButton::LookAndFeelMethods 的 look-and-feel 什么都不画、宽度问 look-and-feel。
3. 负对照：开 / 关颜色对调；名字不当按钮的字。
4. Windows（Forrest）：Vital 1.0.6.66 里编过、0 警告、测试全过。

### 实际测过的（Linux，2026-12-05）
1. 单独编 0 警告；8 / 21 / 7 全过（motif 的没跑，Vital 不用）。
2. textButtonAsJuce 过。
3. 两个都报出（ButtonTest::textButtonAsJuce FAIL），还原后全过。
4. 等 Forrest。

## 0.32.1

### 要测的
1. 单独编：0 警告；四个测试程序全过（8 / 21 / 7 / 5）。
2. 版本文件改名 VERSION.txt 以后，CMake 读到的版本是 0.32.1；include 路径里没有和标准头文件同名的文件（Vital 的 tools/windows_check.py）。
3. 四个 include windows.h 的文件前面都有 NOMINMAX（同上）。
4. MinGW 只查语法：ModifierKeys_qt.cpp、FileFunctions_qt.cpp、ZipFile_qt.cpp、file_functions_test.cpp。
5. Windows（Forrest）：Vital 1.0.6.64 里编过、0 警告。

### 实际测过的（Linux，2026-12-04）
1. 在 Vital 1.0.6.64 的检查里编、跑：0 警告；8 / 21 / 7 / 5 全过。
2、3. windows_check：0.32.1 上 0 处；0.32.0 上报出 VERSION 和四个 windows.h。
4. 0 错误。
5. 等 Forrest。

## 0.32.0

### 要测的
1. 单独编：0 警告；四个测试程序全过（8 / 21 / 7 / 5）。
2. ComponentBoundsConstrainerTest：checkBounds 的几种拉法（右下、左边受最大宽限制、留在屏幕上的量、宽高比）；拖角的遮罩（三角里点得中、外面点不中，改大小后跟着变；藏着的控件用 setBounds 也变）；拖角拖动（resizeStart / resizeEnd 各一次、新大小经过约束）。
3. 和 JUCE 6.0.5 对照（/tmp/d61，不进包）：随机 checkBounds、拖角每个像素的点中；反面对照要报出。
4. qt_namespace_check（含负对照）。
5. 在 Vital 1.0.6.61 里编、跑它的检查（SynthEditor 用它）。

### 实际测过的（Linux，2026-12-04）
1. 单独编（Ninja、Release）0 警告；8 / 21 / 7 / 5 全过（cowkit_juce_qt_tests 225 项）。
2. 同上，三项全过。写测试时查出的是测试自己：拖角拖到 300 × 225 是 JUCE 的对的结果（期望值写错了）；藏着的控件不收 resizeEvent，遮罩没跟着变——测试改用 setBounds（CowKit 的 setBounds 当场发 resized，同 JUCE）。
3. constrainer_diff：1,072,400 项 0 不同；反面对照 830,835 项不同。
4. qt_namespace_check、Vital 1.0.6.61：见 Vital 的 TESTS.md 1.0.6.61。

## 0.31.0

### 要测的
1. 单独编：0 警告；四个测试程序全过（8 / 20 / 7 / 5）。
2. ComponentHierarchyTest::localPointAsJuce：同一个控件、上下级、兄弟、表亲、空的源 / 目标（屏幕）、不同窗口；框只换左上角。clicksOnChildrenOnly 套两层：里面那层的子控件出现、移动、藏起来，最外面的 childAt 跟着变。
3. 和 JUCE 6.0.5 对照（/tmp/d59，不进包）：随机控件树里任两个控件之间的 getLocalPoint / getLocalArea；反面对照（CowKit 那边多加 1）要全报出。
4. qt_namespace_check（含负对照）。
5. 在 Vital 1.0.6.59 里编、跑它的检查（ModulationManager 用它）。

### 实际测过的（Linux，2026-12-03）
1. 单独编（Ninja、Release）0 警告；8 / 20 / 7 / 5 全过（cowkit_juce_qt_tests 220 项）。
2. local_point_diff：3,000 棵树、120,000 对，0 不同；反面对照 12,000 / 12,000 不同。
3. 套两层的遮罩：没修前 Vital 1.0.6.59 的 ModulationManager 测试拖不到目标上（拖放目标那层的遮罩变了、ModulationManager 的没变）；修了以后过。反面对照：去掉"让外面的重算"，clicksOnChildrenOnly 挂（指针不同）。
4. qt_namespace_check、Vital 1.0.6.59：见 Vital 的 TESTS.md 1.0.6.59。

## 0.30.0

### 要测的
1. 单独编：0 警告；四个测试程序全过（8 / 20 / 7 / 5）。root 和普通用户都跑。
2. ZipFileTest 新三项：inflateAsZlib（Qt 的 zlib 各级压的 300 段、截一半的；存的块；长度对不上、块类型 3、距离超出是错）；readsWhatTheBuilderWrote（Builder 写的读回来：条目、大小、时间、链接；解出来的字节和时间；盖 / 不盖；不是 zip 的没有条目）；zipSlipRefused（"../"、绝对路径、"..\"、经过链接）。FileFunctionsTest::childParentAndCreateDirectoryAsJuce；modifierKeys 的 getCurrentModifiersRealtime（offscreen 下按住 Alt）。
3. 和 JUCE 6.0.5 对照（/tmp/d57，不进包）：
   - zip_read_diff：随机做的 zip（原样存、各级 deflate、别的方法；数据改坏、截断；写明的大小不对；怪日期；扩展和注释字段；坏的本地头；偏移差 4；前面有垃圾、后面有注释；整个文件截断；故意让出错落在 JUCE 读块的边上的条目），名字带文件夹、'\'、".."、绝对路径、"~"、链接（条目里的和目标文件夹里已有的），JUCE（6.0.5 前面加 6.1.6 的两个检查，照 6.1.6 的顺序）和 CowKit 各解到自己的文件夹，比条目、信息、整棵树（种类、链接目标、字节、权限、修改和访问时间）。几个时区；nobody。
   - inflate_diff：随机流（乱的、当动态 / 固定块的乱的、好流翻几位——多翻块头、截断、存的块后面跟一个随机的动态块头——字段常在边上、码长常全 0），JUCE 的 GZIPDecompressorInputStream 每次读 1 字节和 CowKit 比。
   - file_diff：随机名字（"a" ".." "." "" "~" "ü" "//" "~root" "~nosuch"、只读文件夹……），比 getChildFile、getParentDirectory、isAChildOf、createDirectory 的信息；两边各一个一样的文件夹；root 和 nobody。
   - 反面对照：三个程序的 --negative；neg57.py 把读 zip 的 12 条规矩一条一条改坏，每条都要报出。
4. qt_namespace_check（含负对照）。
5. 在 Vital 1.0.6.57 里编、跑它的检查。

### 实际测过的（Linux，2026-12-03）
1. 单独编（Ninja、Release）0 警告；8 / 20 / 7 / 5 全过（cowkit_juce_qt_tests 219 项）；nobody 跑 cowkit_juce_qt_tests 也全过。
2. 第一次挂三处，都是我写的测试想错了：JUCE 的 getChildFile 会去掉 ".."（"./sub/../b" 是 b；"sub/../../escape" 不在下面）；在文件上面建文件夹，JUCE 先建上一级、报的是 "File exists"；qCompress 对空数据不给 deflate 流（从 1 字节起测）。改了测试，实现没改。
3. 最终的库：
   - zip_read_diff：UTC、纽约、上海、豪勋爵岛各 2,000 个 zip（共 24,119 个条目，6,195 个坏的、7,670 个 Zip Slip 名字、3,058 个链接），nobody 1,000 个：0 不同，除了下面说的一个。反面对照（CowKit 那边改一个字节）600 个里 144 个不同。
   - 豪勋爵岛那一个：2014-04-06 01:30–02:00 这半小时过了两遍（夏令时结束、往回拨半小时），JUCE 和 CowKit 一样调 mktime（tm_isdst = −1），glibc 的 mktime 遇到这样的时间看它上一次被调时的结果来选——同一个时间前面调过一月的就选早的、调过七月的就选晚的（单独写了个小程序验过）。所以两边差半小时是 C 库的事，同样的调用；不改。
   - inflate_diff：最终的 inflate 260 万条 0 不同；反面对照 10 万条里 22,944 条不同。
   - file_diff：100 万个名字（53,611 个"没有这个用户"的只比 isAChildOf），nobody 30 万个，0 不同；反面对照 5 万个全不同。
   - neg57.py：12 条规矩改坏，12 条都报出（出错的块 121、Zip Slip 849、链接上级 61、链接目标长度 5、不完整的码 267、秒乘 2 1,415、偏移差 4 105、块大小 40、距离超出 13,197、读的边上 24、全 0 的码长码 3,260、符号太多 2,885）。
   - 对照查出、改了的（都在第一次跑时）：链接目标要照 JUCE 限在写明的大小以内（4 个 zip 不同）；出错刚好在读的边上也算那次读出错（inflate 41,734 条差 1 字节、反面对照起先查不出）；"~" 要在去 ".." 之后展开、去完不是绝对路径的从工作文件夹算、"~用户" 查 getpwnam（名字 14,016 个不同）。反面对照起先有三条查不出（读的边上、全 0 的码长码、符号太多：随机数据碰不到），加了专门的条目和流以后都报出；全 0 的码长码那条一开始改的地方根本改不出差别（完整的码长码不会给出无效符号），换成"不当错、当数据完了"这一处。
4. 95 个文件全过；负对照照样报出。
5. 见 Vital 1.0.6.57 的 TESTS。

## 0.29.0

### 要测的
1. 单独编：0 警告；四个测试程序全过（8 / 20 / 7 / 5）。
2. ZipFileTest：entriesAsJuce（三个条目：deflate、原样存、空文件；UTF-8 名字；时间日期的打包；偏移从开始写的地方算；解回来一样）；crcAsZlib；linksAndFailures（链接存目标路径；断链接、不存在的文件让写停下；没有条目的 zip）。root 和普通用户都跑。
3. 和 JUCE 6.0.5 对照（/tmp/d56，不进包）：几个时区；反面对照报出。
4. qt_namespace_check（含负对照）。
5. 在 Vital 1.0.6.56 里编、跑它的检查。

### 实际测过的（Linux，2026-12-03）
1. 单独编（Ninja、Release）0 警告；8 / 20 / 7 / 5 全过。
2. 三项第一次就过（root）；nobody 跑整个 cowkit_juce_qt_tests 也全过（20 个类）。
3. 2,000 个 zip 0 不同；UTC、上海、洛杉矶、纽约各 400 个 0 不同；反面对照 400 个里 332 个不同。第一次 27 个不同（级别 12，见 CHANGES）。
4. 95 个文件全过（0.28.0 是 93，多了 ZipFile_qt.cpp 和 zip_file_test.cpp）；负对照照样报出。
5. 见 Vital 1.0.6.56 的 TESTS。

## 0.28.0

### 要测的
1. 单独编：0 警告；四个测试程序全过（8 / 19 / 7 / 5）。
2. FileFunctionsTest 新四项：moveFileToAsJuce（改名、盖掉已有的、同一路径、源不存在、目标是有东西的文件夹、文件夹本身移动）；creationTimeAsJuce（有时间、Linux 整秒、不存在和空路径是 0）；legalFileNameAsJuce（去字符、截长、保留扩展名、长扩展名不保留、BMP 以外的字算一个）；textFilesAsJuce（换行、替换、追加、空文本、不留临时文件、文件夹不存在 false）。root 和普通用户都跑。0.27.0 的两项照样过（copyFileTo 拆了 copyInternal）。
3. 和 JUCE 6.0.5 对照（/tmp/d54，不进包）：root 和普通用户各一遍；反面对照每一节都报出。
4. qt_namespace_check（含负对照）。
5. ComponentHierarchyTest::setBoundsAtOnce；和 JUCE 对照（/tmp/d54b）；反面对照。
6. 0.27.0 的对照（/tmp/d53）用 0.28.0 重跑（copyFileTo 拆了 copyInternal）。
7. 在 Vital 1.0.6.54 里编、跑它的检查。

### 实际测过的（Linux，2026-12-03）
1. 单独编（Ninja、Release）0 警告；8 / 19 / 7 / 5 全过。
2. 新四项第一次就过（root）；nobody 跑整个 cowkit_juce_qt_tests 也全过。
3. root、普通用户各 320,760 项 0 不同；反面对照 149,526 / 149,478 项不同，四节都报出。
4. 93 个文件全过；负对照照样报出。
5. setBoundsAtOnce 第一次挂两处（都是我写的 setBounds 的毛病）：Qt 还没建出来的控件只改大小时也被标上"待挪"，显示时多一个 Move——改成这次没变的标记去掉；负的宽 Qt 没当 0——改成先夹到 0。对照：18,300 项 0 不同（第一次 5,097 项是显示着的控件宽变 0 时 Qt 自己多发的、位置没变的 Move，见 CHANGES），反面对照 17,025 项不同。
6. root、普通用户各 12,950 项，0 不同。
7. 见 Vital 1.0.6.54 的 TESTS。

## 0.27.0

### 要测的
1. 单独编：0 警告；四个测试程序全过（8 / 19 / 7 / 5）。
2. FileFunctionsTest 新两项：copyFileToAsJuce（新复制、盖掉更长的、同一个文件、源不存在不动目标、空文件、目标是有东西 / 空的文件夹、目标的文件夹不存在、源是文件夹、新文件 0644）；hasWriteAccessAsJuce（存在的文件 / 文件夹、不存在的问文件夹、两级不存在、只读文件、空路径）。root 和普通用户都跑。
3. 和 JUCE 6.0.5 对照（/tmp/d53，不进包）：root 和普通用户各一遍；反面对照报出。
4. qt_namespace_check（含负对照）。
5. 在 Vital 1.0.6.53 里编、跑它的检查。

### 实际测过的（Linux，2026-12-03）
1. 单独编（Ninja、Release）0 警告；8 / 19 / 7 / 5 全过。
2. 两项都过（root）；用 nobody 跑整个 cowkit_juce_qt_tests 也全过（只读文件那项 root 是 true、nobody 是 false，照 JUCE）。第一次用 nobody 跑 FileFunctionsTest 的临时文件夹建不了——是我前面一条命令把 /tmp 的权限改成了 755，改回 1777 以后过。
3. root 12,950 项、普通用户 12,950 项，0 不同；反面对照 root 2,757 项、普通用户 2,568 项不同。
4. 93 个文件全过；负对照照样报出。
5. 见 Vital 1.0.6.53 的 TESTS。

## 0.26.0

### 要测的
1. 单独编：0 警告；四个测试程序全过（8 / 19 / 7 / 5；ComponentHierarchyTest 多一项）。
2. ComponentHierarchyTest::emptyBoundsWhenMade（见 CHANGES 0.26.0）；反面对照：Button 不调 startWithEmptyBounds 时这项挂；把 WA_Resized 去掉时（有子控件的那个被 Qt 调成子控件大小）这项挂。
3. 和 JUCE 6.0.5 对照（/tmp/d51，不进包，要 xvfb）：62,400 项 0 不同；反面对照报出。
4. 在 Vital 1.0.6.51 里编、跑它的检查。

### 实际测过的（Linux，2026-12-02）
1. 单独编（Ninja、Release）0 警告；8 / 19 / 7 / 5 全过。第一次跑新测试挂在滚动条：它的范围放得下时自己藏起来，藏着时 Qt 不发改大小事件；测试改成藏着时期望 0（边界照样比）。
2. 反面对照：Button 的构造里不调，这项挂（640 × 480 对 0 × 0）；去掉 WA_Resized，这项挂（40 × 30 对 0 × 0）；放回去全过。
3. 62,400 项 0 不同；反面对照 31,200 项不同。第一版对照连滚动条的 resized 次数一起比，9,900 项不同，全是藏着的滚动条（同上），改成滚动条只比边界。第一版的 startWithEmptyBounds 把 WA_Resized 也去掉，单元测试和对照都没查出（都没有带子控件的情形）；Vital 1.0.6.51 的 IncrementerButtons 测试挂了才知道（Qt 显示时按 sizeHint 调大小），改了，两边都加了带子控件的情形。
4. 见 Vital 1.0.6.51 的 TESTS。

## 0.25.0

### 要测的
1. 单独编：0 警告；四个测试程序全过（8 / 19 / 7 / 5）。
2. MemoryBlockFunctionsTest：普通十六进制、跳过不是数字的、最后半个字节丢掉、g-z 也算数字、NUL 停；反面对照：Qt 的 fromHex 在后两项不同。
3. StringFunctionsTest 新两项：一个字节、BOM（UTF-8、UTF-16 两种字节序、单出的字节）、Windows-1252（含 U+0007）、超长形式、0 单元；fromUTF8 不检查、0 字节停；反面对照：QString::fromUtf8 不同。
4. URLTest：参数拆开再拼（"+" 变 %20）、JUCE 丢参数的毛病、两种转义、scheme 和 sub path；读：200、404 的内容、参数照 toString (true) 发出去；跳转 5 次（"/" 开头的接上原参数）、第 6 次读 3xx 自己的内容、Location 和原网址一样不跟、相对的接在后面；读不到：关着的端口、没 scheme、file:。
5. 和 JUCE 6.0.5 对照（/tmp/d49，不进包）：
   - D12 纯函数：随机文字 / 字节，loadFromHexString、createStringFromData、fromUTF8、URL（toString 两种、参数、getScheme、withNewSubPath）、addEscapeChars（参数与否、圆括号与否）、removeEscapeChars，按 UTF-16 单元比。反面对照：换成 Qt 自己的（fromHex、fromUtf8、QUrl、toPercentEncoding、fromPercentEncoding）。
   - D13 网络：同一个程序里的小 HTTP 服务器（无状态：第几跳从网址里读），随机的场景：1–8 跳，状态 200/201/301/302/303/307/308/404/500，Location 绝对 / "/" 开头 / 相对 / 带参数 / 没有，内容随机字节（BOM、坏 UTF-8）或 JSON，Content-Length / chunked / 读到关；起点网址带不同参数；JUCE 的 URL::readEntireTextStream (false)（Linux 自己的 socket）对 CowKit。另外关着的端口、没 scheme。--with-204-304 另算（写明了的不同）。反面对照：Qt 默认的跳转和 fromUtf8。
6. qt_namespace_check（含负对照）。
7. Windows：README 的步骤，数字是 0、0、1、1、0、8、19、7、5。

### 结果（2026-12-02，Linux，Qt 6.12.0）
| # | 测试 | 结果 |
|---|---|---|
| 1 | 单独编 | 0 警告；8 个类、19 个类、7 个类、5 个类全过 |
| 2–4 | 新测试 | MemoryBlockFunctionsTest 5 项、URLTest 7 项、StringFunctionsTest 新 2 项全过。createStringFromDataAsJuce 里"超长形式的 0 到那为止"那条期望是照我原来的理解写的，D12 查出 JUCE 不是这样（0 是一个字符、后面接着读），实现改了以后这条期望也跟着改了，又加了一条"0 字节到那为止" |
| 5 | D12 | 第一次 200 万项里 76,184 项不同：一是 JUCE 的 String 从 UTF-8 来时原样存字节，超长形式读出的 0 是个字符、后面接着读（我原来到那为止）；二是 U+10FFFF 以上的值（JUCE 不检查时读得出）；三是 getScheme 里 é、中 JUCE 算字母（C 库的 iswalnum）。改了以后 3 个种子各 100 万轮（每轮 10 项）共 3000 万项 **0 不同**；反面对照 90 万项里 536,692 项不同（每一类都有） |
| 5 | D13 | 第一次 204、304 带内容的那些全不同（Qt 不读，HTTP 说它们没内容）——写明了、另算；然后有几次不同是测试服务器有状态、Qt 偶尔把 GET 再发一次拿到了下一跳的回答，服务器改成无状态以后 10 个种子 × 502 个场景共 5,020 个 **0 不同**（Qt 再发的请求 25 次，回答一样，记作"信息"）；--with-204-304：502 个里 133 个不同（就是写明的那条）；反面对照 302 个里 190 个不同 |
| 6 | qt_namespace_check | 见 Vital 1.0.6.49 的检查（cowkit 的文件一起查） |
| 7 | Windows | 待测 |

## 0.24.0

### 要测的
1. 单独编：0 警告；四个测试程序全过（8 / 17 / 7 / 5）。
2. FileDragAndDropTargetTest：取文件（本地的、系统写法；网址、文字不算）；要的：进入 + 同位置移动、移动、离开，整数坐标；不要的（两个文件、不是 .wav、只有文字）：不接、什么都不调、之后的移动也不接；放下：先移动、之后才 filesDropped、没有离开；控件在异步调之前删了：不调。
3. CallOutBoxTest::dropWhileModal：模态时拖进来、移动照给；别处放下：箱子收、放下交出去；总是吃掉：放下不交出去、箱子之后收。
4. 和 JUCE 6.0.5 对照（/tmp/d48，不进包）：JUCE 的 ComponentPeer::handleDragMove / Exit / Drop（自己的假 peer，拖放的处理全是 JUCE 的）对 CowKit 的 FileDragAndDropTarget 放在 WidgetTreeInputQt 转发的控件树里（Vital 的 RhiWindow 就是这样）。随机的树（目标、目标里接不接鼠标的子控件、盖在上面不收文件的兄弟）、随机的拖放（一两个文件，.wav / .txt / .WAV，1–12 次移动，放下或离开），两边每个回调都记下来比。反面对照：CowKit 那边丢掉一些移动。
5. 负对照（分开编）：进入后不紧跟移动；放下同步调；CallOutBox 不管放下——各自让那一项挂。
6. qt_namespace_check（含负对照）。
7. Windows：README 的步骤，数字是 0、0、1、1、0、8、17、7、5。真拖：从资源管理器拖一个 .wav 进来。

### 结果（2026-12-02，Linux，Qt 6.12.0）
| # | 测试 | 结果 |
|---|---|---|
| 1 | 单独编 | 0 警告；8 个类、17 个类、7 个类、5 个类全过 |
| 2 | 新测试 | 4 项全过 |
| 3 | dropWhileModal | 第一次写挂在"总是吃掉"那段：我没先发 DragEnter，Qt 不把放下交给没拖进过的控件，事件过滤器根本没看到；改成先进入。又查出 Qt 把交给控件的放下的"接了没有"自己重算（过滤器设的 accept 不留），这项改成看复制动作。之后过 |
| 4 | JUCE 对照 | 第一次 300 次里 8 次不同，查下来全是上面说的 JUCE 自己的毛病（没人要的放下以后不忘鼠标下面的控件）；对照程序里放下后补一个 JUCE 的 handleDragExit（不会多出回调，只让它忘掉）以后 2 万次拖放、374,675 步、99,655 个回调 0 不同；--juce-as-is 403 次不同；反面对照 4,460 次不同 |
| 5 | 负对照 | 三个都让那一项挂（CallOutBox 那个还连带 blockedAndEscape 挂：上一项的箱子没收） |
| 6 | qt_namespace_check | 89 个文件全过；负对照报错 |
| 7 | Windows | 待测 |
## 0.23.10

### 要测的
1. check_without_msvc.sh：0 failed；145 个都不被测试程序直接导入。
2. MinGW 形式（Makefile）i686 / x86_64：0 警告；测试程序不导入 pdh.dll。
3. Windows（Forrest）：x86、x64 的 build_msvc.bat 六次全过；tests.log 里两遍各多出 PdhAddEnglishCounterW 那几行。
4. 真的 Consed XP 版（29.2.5.73，带 RHI）：`dumpbin /imports` 对 XP SP3 一个不缺。

### 结果
| # | 测试 | 结果 |
|---|---|---|
| 1 | check_without_msvc.sh | 0 failed（145 个），C++（MSVC 形式）i686 / x86_64 都 0 警告 |
| 2 | MinGW 两种 + 测试程序 -Wall -Wextra | 0 警告；q6 测试程序的 objdump 里没有 pdh.dll |
| — | 在 Windows 上跑 | 这里没有 Windows（也没有 Wine），没跑过 |
| 3 | build_msvc.bat x86 / x64 | 待测 |
| 4 | Consed 73 XP 版的导入 | 待测 |

## 0.23.9

### 要测的
1. check_without_msvc.sh：0 failed（144 个，和 0.23.8 一样）。
2. 改过的入口测试用 MinGW i686 / x86_64 `-Wall -Wextra -Wpedantic -Wcast-function-type -Wconversion` 编：0 警告。
3. Windows（Forrest）：x86 的 build_msvc.bat 六次全过，build.log 里没有 C4996（没有任何 warning）；Win10 上 tests.log 里 xx-NOPE 那行变成打印（"informational"），后备那遍还是 ok。x64 同样。
4. Consed 不用重编：src/ 没变，编进 exe 的东西和 0.23.8 一样。

### 结果
| # | 测试 | 结果 |
|---|---|---|
| 1 | check_without_msvc.sh | 0 failed（144 个），C++（MSVC 形式）i686 / x86_64 都 0 警告 |
| 2 | MinGW 编入口测试 | i686 / x86_64 都 0 警告 |
| — | 在 Windows 上跑 | 这里没有 Windows，没跑过 |
| 3 | build_msvc.bat x86 / x64 | 待测 |

## 0.23.8

### 要测的
1. check_without_msvc.sh：0 failed；144 个都不被测试程序直接导入；i686 对 XP、x86_64 对 Vista x64 每个导入都有。
2. MinGW 形式（Makefile）i686 / x86_64：0 警告；xpthunk_qt6_test 不导入 bcrypt / ncrypt / GetLocaleInfoEx / CreateSymbolicLinkW。
3. Windows（Forrest）：x86、x64 的 build_msvc.bat 六次全过（xpthunk_qt6_test 两遍各多出 GetLocaleInfoEx / CNG / CreateSymbolicLinkW 那几行）。
4. 真的 Consed XP 版（29.2.5.72 带 0.23.8）：`dumpbin /imports` 对 XP SP3 一个不缺，没有 bcrypt.dll / ncrypt.dll。Vista 版对 Vista x64 也还是一个不缺。

### 结果
| # | 测试 | 结果 |
|---|---|---|
| — | 起因：Consed 29.2.5.71 XP 版的 imports.txt（Forrest，2026-12-05 18:49） | 27 个 DLL、597 个导入，对 5.1.2600 缺 16 个：bcrypt 9、ncrypt 5、GetLocaleInfoEx、CreateSymbolicLinkW |
| — | 0.23.7 build_msvc.bat x86（Forrest，2026-12-05） | 六次全过 |
| 1 | check_without_msvc.sh | 0 failed（144 个） |
| 2 | MinGW 两种 | 0 警告；q6 测试程序的 objdump 里没有那 16 个 |
| — | 在 Windows 上跑新测试 | 这里没有 Windows，没跑过 |
| 3 | build_msvc.bat x86（Forrest，2026-12-05 19:23） | 五次过；xpthunk_qt6_test 系统自己那遍 1 FAILED：Win10 的 GetLocaleInfoEx 认 xx-NOPE（测试写错，0.23.9 改）；后备那遍全过，新加的 CNG / GetLocaleInfoEx / CreateSymbolicLinkW 都对。build.log 1 个警告 C4996（0.23.9 改） |
| 3 | build_msvc.bat x64 | 待测 |
| 4 | Consed 72 XP 版的导入（Forrest，2026-12-05 19:23） | 25 个 DLL、581 个导入，对 XP SP3（5.1.2600）**0 缺**；没有 bcrypt.dll / ncrypt.dll。Consed 的 build.log 0 警告 |
| 4 | Consed 72 Vista 版的导入 | 待测 |

## 0.23.7

### 要测的
1. check_without_msvc.sh（MinGW 头文件下的 MSVC 形式、llvm-ml、lld 链接、YY-Thunks 表）：0 failed；两个测试程序都不再导入那 128 个函数；i686 对 XP、x86_64 对 Vista x64 每个导入都有。
2. MinGW 形式（Makefile）i686 / x86_64：0 警告；xpthunk_qt6_test（两个文件）链出来不导入 CreateFile2 / CopyFile2 / d3d12。
3. Windows（Forrest）：x64、x86 的 build_msvc.bat 六次全过（xpthunk_qt6_test 两遍各多 6 / 8 行）。
4. 真的 Consed Vista 版（Consed 29.2.5.71 带 0.23.7）：`dumpbin /imports` 对 Vista x64 RTM 一个不缺；没有 d3d12.dll。

### 结果
| # | 测试 | 结果 |
|---|---|---|
| — | 起因：Consed 29.2.5.70 Vista 版的 imports.txt（Forrest 02:38） | 28 个 DLL、605 个导入，对 6.0.6000 缺 4 个：d3d12 序号 101 / 102、CopyFile2、CreateFile2（这里用 mingw objdump 读他传来的 exe 也确认了） |
| — | 0.23.6 build_msvc.bat x64（Forrest 02:24） | 六次全过 |
| 1 | check_without_msvc.sh | 0 failed（128 个，103 个 Qt 要的全有） |
| 2 | MinGW 两种 | 0 警告；q6 测试程序 objdump 里没有 CreateFile2 / CopyFile2 / d3d12 |
| — | 在 Windows 上跑新测试 | 这里没有 Windows，没跑过 |
| 3 | build_msvc.bat x64 / x86 | 待测 |
| 4 | Consed 71 的导入 | 待测 |

## 0.23.6

### 要测的
1. Linux（Qt 6.4.2，gcc）：整个 CowKit 0 警告；ctest 全过，多了 versionhelpers_sp_rule_test。
2. 规则测试的变异检查：把规则改错，测试要失败。
3. MinGW i686 / x86_64 交叉编译（CMake，只开 COWKIT_WIN32_SERVICEPACK，不要 Qt）：库和两个入口测试程序 0 警告；exe 的入口点（PE 头的 AddressOfEntryPoint）就是 cowkitServicePackMainEntry / WinMainEntry。
4. Windows（Forrest）：x86、x64 的 build_msvc.bat，六次都过（四次 xpthunk 和以前一样；sp_entry_test_console 印 all ok，sp_entry_test_gui 退出码 0）。
5. 以后真机：Vista RTM / SP1、XP SP2 上跑 sp_entry_test_console 要弹框、退出码 1、不印东西；Vista SP2、XP SP3 上 all ok。

### 结果
| # | 测试 | 结果 |
|---|---|---|
| 1 | Linux 全部 | 0 警告；ctest 7/7 过（versionhelpers_sp_rule_test 10 种版本全 ok） |
| 2 | 变异检查 | 9 个变异（XP 3→2、5.2 2→3、6.0 2→0、7 0→2、2000 -1→3、2000 漏判、6.x 都要 SP2、两个名字改错）：9 个都被抓到 |
| 3 | MinGW 两种 | 0 警告；x86_64 入口 0x1be0 / 0x1ad0 = cowkitServicePackMainEntry / WinMainEntry；i686 0x1b6c / 0x1a74 = _cowkitServicePackMainEntry / _WinMainEntry |
| — | 在 Windows 上跑 | 这里没有 Windows / wine，没跑过 |
| 4 | build_msvc.bat x86 / x64 | 待测 |
| 5 | 真机 | 以后 |

## 0.23.5

### 要测的
1. MinGW i686 / x86_64：xpthunk.o、两个测试程序 0 警告；check_without_msvc.sh（含"qt612_needs 全有 thunk"）；gen_slots.py --check。
2. Windows（Forrest）：x86、x64 的 build_msvc.bat，各四次 all ok；后备那遍多一行 D3D12SerializeVersionedRootSignature。

### 结果
| # | 测试 | 结果 |
|---|---|---|
| 1 | MinGW 两种 | 0 警告；xpthunk.o 里有 D3D12SerializeVersionedRootSignature |
| 1 | check_without_msvc.sh | 0 failed；"every function Qt 6.12.1 needs (99) is thunked" |
| 1 | gen_slots.py --check | 124 functions (checked) |
| — | 0.23.4 x86（Forrest 2026-12-02 23:59） | 四次 all ok；imports 对 XP SP3 一个不缺 |
| 2 | 0.23.5 x86 / x64 | 待测 |

## 0.23.4

### 要测的
1. MinGW i686 / x86_64：两个测试程序 0 警告；check_without_msvc.sh。
2. Windows（Forrest）：x86 和 x64 的 build_msvc.bat，各四次 all ok。

### 结果
| # | 测试 | 结果 |
|---|---|---|
| 1 | MinGW 两种 / check_without_msvc.sh | 0 警告；0 failed |
| — | 0.23.3 x86（Forrest 23:42） | 编过、链接过；xpthunk_test 两次 all ok；xpthunk_qt6_test 每行 ok、结尾 "1 FAILED"（CHECK 算两遍，这一版修的）；0.23.3 修的三处在 x86 上都过了 |
| — | x86 imports.txt 对 XP SP3（5.1.2600）表 | 一个不缺 |
| 2 | 0.23.4 x86 / x64 | 待测 |

## 0.23.3

### 要测的
1. MinGW i686 / x86_64：xpthunk_qt6_test 编译 0 警告；check_without_msvc.sh。
2. Windows（Forrest）：x64 的 build_msvc.bat，四次都 all ok；x86 的也跑一次（XP 用的那份）。

### 结果
| # | 测试 | 结果 |
|---|---|---|
| 1 | MinGW 两种 / check_without_msvc.sh | 0 警告；0 failed |
| — | 0.23.2 在 Windows 10 x64 上（Forrest 23:36） | 编过、链接过（build.log 没给，屏幕上没有 warning）；xpthunk_test 两次 all ok；xpthunk_qt6_test 两次挂 4 / 3 项——都是这一版改的测试写错 |
| — | imports.txt 对 Vista x64 RTM、XP x64 / 2003 的导出表 | 一个不缺 |
| 2 | 0.23.3 在 Windows 上 | 待测 |

## 0.23.2

### 要测的
1. xpthunk：MinGW i686 / x86_64 的 xpthunk.o 和两个测试程序；check_without_msvc.sh。
2. Windows（Forrest）：x86 和 x64 两个 Native Tools 命令行各跑一次 build_msvc.bat：build.log 没有 warning / error，tests.log 四次都 "all ok"，发回 imports.txt。

### 结果（2026-12-02，Linux，consed part 6）
| # | 测试 | 结果 |
|---|---|---|
| 1 | MinGW g++ 13（i686、x86_64）：make（-Wall -Wextra） | 0 警告 |
| 1 | 两个测试程序用 MinGW 编 | 0 警告 |
| 1 | check_without_msvc.sh（含 clang / lld / llvm-ml） | 全过，0 failed |
| 2 | 真的 MSVC | 待测（0.23.1 时 Forrest 第一次跑，停在这一版修的两处） |

这里查不了的：MSVC 用 Windows SDK 的头文件编 xpthunk_qt6_test.cpp（这台没有 SDK）——修法是照报错的那三个声明去掉，SDK 自己的声明 MSVC 已经认了（报错指的就是 synchapi.h 的那几行）。

## 0.23.1

### 要测的
1. 单独编 Release（Linux）：0 警告；带 COWKIT_CONSED_DIR（Consed 树）再编一遍：0 警告。
2. ctest 全部（带 Consed 树：五个测试程序、consed_diff、motif / posix / wsl / app / deploy 对照和它们的负对照、deploy_linux_test）。
3. 每个测试程序的测试类数：Linux 上 juce 8、juce_qt 16、originals 10（Linux 上没有 Windows 的那几个；Qt 6.4 不编 WidgetTreeInput）、motif 11、posix 2。
4. 合并对不对：每个文件和两边比（除了合并时两边都改的和这一版自己改的，都要和一边逐字节相同）；两边的文件一个不少。
5. deploy_linux.sh 的修复：deploy_linux_test 新的两项；负对照（把修复拿掉）这两项和"cross"那一项挂。
6. qt_namespace_check（不带 COWKIT_CONSED_DIR 的编译；含负对照）。
7. Windows：README 的步骤 / cowkit_test_windows.ps1，数字 0、0、1、1、1、1、0、8、16、12、11、3（还有 cowkit_win32_tests 1、deploy_msvc_test）。build_msvc.bat（xpthunk 的 MSVC 版，0.16.16 起一直没在真的 MSVC 上编过）。

### 结果（2026-12-02，Linux x86_64，Qt 6.4.2，GCC 13.3；consed part 6）
| # | 测试 | 结果 |
|---|---|---|
| 1 | Release | 0 警告（不带 Consed 树 / 带 Consed 29.2.5.67 树都是） |
| 2 | ctest（带 Consed 29.2.5.67） | 18 个里 17 个过；deploy_linux_test 挂 2 项（54 项里），两个都是这台电脑的事，查下去一个是真毛病：①".deb /usr/bin link"：这台电脑的 tar 把指向包外的链接存成普通文件，测试改成看 `dpkg-deb -c`；②"cross: Depends from the table = Depends from dpkg -S"：libfreetype.so.6 在这台电脑上被 dpkg-divert 挪过，dpkg -S 先打 diversion 行，Depends 里多了 "local"、"diversion"、"from"、少了 libfreetype6——deploy_linux.sh 的真毛病，修了（0.16.12 起就有，Consed 的也有）。修完：deploy_linux_test 56 项全过 |
| 3 | 测试类 | juce 8（92 项）、juce_qt 16（177 项）、originals 10（75 过、3 跳过）、motif 11（450 项）、posix 2（13 过、2 跳过），全是 0 失败 |
| 4 | 合并 | 274 个文件，除了 8 个（CHANGES、TESTS、README、CMakeLists、VERSION、cowkit_test_windows.ps1、deploy_linux.sh、deploy_linux_test.sh）都和一边逐字节相同；0.23.0、0.16.16 的文件一个不少 |
| 5 | 修复的负对照 | 把修复拿掉：挂 3 项（两项新的、cross 那一项） |
| 6 | qt_namespace_check | 109 个文件全过（0.23.0 是 87）；负对照报错。（带 COWKIT_CONSED_DIR 时 consed_diff 编的是 Consed 自己的文件，它们本来就不按 QT_NAMESPACE 写，那样跑会报 Consed 的文件，不算） |
| 7 | Windows | 待测 |
| 8 | deploy_consed_diff（Consed 29.2.5.68，两边都修了） | 45 项 0 处不同；负对照五种都报出（2、2、2、1、1） |

没在这台电脑上跑的：xpthunk 的 MinGW / MSVC 检查（check_without_msvc.sh 要 MinGW 和 llvm 工具，这个新容器里没装；xpthunk 的文件和 0.16.16 逐字节相同，0.16.16 的结果见下面）；cowkit_originals 的 slots（这台没装 Qt Multimedia）。

## 0.23.0

### 要测的
1. 单独编 Release：0 警告；四个测试程序全过（8 / 16 / 7 / 5）。
2. CallOutBoxTest（11 项）：照 JUCE 放（下面 / 靠底时上面，具体位置）、跟内容大小、look-and-feel 的边和角、点别处（马上收、这一下交出去、launch 的箱子和内容之后删掉）、点箭头指的区域（不交出去；200 ms 内不收，之后过一会儿收）、总是吃掉、按钮按下时点开箱子：松开照样给到按钮（不一直按着），模态时按下的松开挡住、模态时别的事件给不到、Esc、不在前台、气泡外面、addBubble。
3. 和 JUCE 6.0.5 对照（/tmp/d47，不进包）：JUCE 自己的 CallOutBox（带父控件；LookAndFeel_V4 子类给随机的边和角，画的时候把轮廓抓出来）和 CowKit 的，随机的内容大小、指的区域、放得下的区域、箭头大小、中途改内容大小，每步比箱子的位置大小、内容的位置、轮廓的点；addBubble 单独 20 万例（尖在各处，也在四边外面）。反面对照（边多 1；尖挪 0.25）要报出。
4. 负对照（分开编）：点别处总是吃掉；模态时不挡移动；去掉 200 ms；松开一律挡（0.23.0 里先写的样子）——各自让那一项挂。
5. qt_namespace_check（含负对照）。
6. Windows：README 的步骤，数字是 0、0、1、1、0、8、16、7、5。真窗口里看：箱子透明的角、总在最上、焦点、点到别的程序时收起（Process::isForegroundProcess）。

### 结果（2026-12-02，Linux，Qt 6.12.0）
| # | 测试 | 结果 |
|---|---|---|
| 1 | Release | 0 警告；8 个类、16 个类、7 个类、5 个类全过 |
| 2 | 新测试 | 第一次挂 2 项，都是测试写错：位置的期望我用 QRect::center 估的（它取整和 JUCE 不同），改成照 JUCE 算出的具体位置；目标控件没开 mouseTracking，Qt 根本不给它没按键的移动，"挡住移动"那项等于没测，开了。之后 10 项全过。接到 Vital 时发现：点开箱子的那一下松开被挡了，Qt 按钮会一直按着、RhiWindow 的控件树以为还按着（JUCE 只挡模态时按下的那一下的松开）；改了，加第 11 项（经窗口系统真点，QTest::mousePress / mouseRelease），11 项全过。offscreen 平台会打 "This plugin does not support raise()"（QWARN，不算错） |
| 3 | JUCE 对照 | 第一次 24,926 / 80,000 步不同，全在"改内容大小"那步：Qt 对没显示的控件不发改大小事件（JUCE 马上告诉），对照程序里的 Qt 父控件没显示；显示（不上屏）以后 8 万步 0 不同（77,508 步带箭头）；addBubble 20 万例 0 不同。反面对照 48,720 步、13,239 例不同 |
| 4 | 负对照 | 四个都让那一项挂（"松开一律挡"那个还连带 blockedAndEscape 挂：上一项的箱子没收，正常） |
| 5 | qt_namespace_check | 87 个文件全过（0.22.0 是 83）；负对照报错 |
| 6 | Windows | 待测 |

## 0.22.0

### 要测的
1. 单独编 Release（cowkit_motif 开）：0 警告；四个测试程序全过（8 / 15 / 7 / 5）。
2. 两支都有的文件：去掉 ORCID 那行以前和以后，和 Consed 那一支逐字节比（应该只剩主线 0.17.0–0.21.0 改过的文件）。
3. qt_namespace_check（含负对照），算上 cowkit_motif。
4. 在 Vital 1.0.6.46 里编（cowkit_motif 不开）：见 Vital TESTS 46。
（Consed 那一支的对照程序 consed_diff、motif_consed_diff 不算这一版要测的：Forrest 2026-12-02："consed那边东西你不用管 不用测"。）

### 结果（2026-12-02，Linux，Qt 6.12.0）
| # | 测试 | 结果 |
|---|---|---|
| 1 | Release | 0 警告；8 个类 92 项、15 个类 164 项、7 个类 51 项、5 个类 27 项，全过 |
| 2 | 和 Consed 那一支比 | 加 ORCID 以后，只剩主线改过的 22 个文件和 move.py 的一行注释不同，其余逐字节相同；两个 .qsb 逐字节相同 |
| 3 | qt_namespace_check | 83 个文件全过（0.21.0 是 71，多了 cowkit_motif 的 12 个）；负对照报错 |
| 4 | Vital 1.0.6.46 | 见 Vital TESTS 46 |
（在 Forrest 说不用测之前，两个 Consed 对照程序对 29.2.5.66 跑过一次：consed_diff 71,903 项、motif_consed_diff 75,817 项 0 处不同，反面对照都报出。只记一笔。）

### Consed 那一支（并进来以前的记录，原样）

### 0.16.16

#### 要测的
| # | 测什么 | 通过标准 |
|---|---|---|
| 1 | MinGW-w64 i686 / x86_64：xpthunk 的 Makefile 和 CowKit 的 CMake（只开 COWKIT_WIN32_XPTHUNK） | 0 警告 0 错误；两个测试编出来 |
| 2 | 上面编出来的测试程序的导入：i686 对照 XP（5.1.2600），x86_64 对照 Vista x64（6.0.6000） | 一个不缺 |
| 3 | `msvc/check_without_msvc.sh`（MSVC 写法的 C++ 用 gcc 编、.asm 用 llvm-ml、lld 链接、XP / Vista 对照、Qt 6.12 的清单） | 0 failed |
| 4 | 故意改坏一份拷贝：参数字节数写错、.asm 没重新生成、删掉一个函数 | 每一种都查出来 |
| 5 | gcc 加 `-Wconversion -Wsign-conversion`（MSVC /W4 在 64 位上会报的那类） | 0 警告 |
| 6 | Windows 10：`msvc\build_msvc.bat`，x86 和 x64 的 Native Tools 命令行各一次 | 0 警告 0 错误；四次运行都是 "all ok"；把 `imports.txt` 发回来（MSVC 静态运行库的导入，查 XP 缺不缺） |
| 7 | Windows XP（32 位）：x86 的两个测试；Vista x64：x64 的两个测试 | 都是 "all ok" |
| 8 | Windows：tools/cowkit_test_windows.ps1（MSVC + Qt 6） | 和 0.16.15 一样：0、0、1、1、1、1、0、8、13、12、11、3、1、1 |
| 9 | 以后：静态的 Qt 6.12（x86 给 XP、x64 给 Vista），每个模块链上它，再查 Qt 的导入 | XP / Vista 一个不缺 |

#### 结果（2026-12-02，Linux x86_64，MinGW-w64 gcc 13、clang / lld / llvm-ml 18；consed part 6）
| # | 结果 |
|---|---|
| 1 | Makefile：i686、x86_64 都 0 行日志（0 警告 0 错误）。CMake（MinGW 交叉编译，只开 xpthunk）：两边 0 警告，`cowkit_win32_xpthunk_test.exe` 和 `cowkit_win32_xpthunk_qt6_test.exe` 都编出来 |
| 2 | i686 两个测试对照 XP：缺 0 个；x86_64 两个对照 Vista x64：缺 0 个 |
| 3 | 18 项 18 过：gen_slots --check（123 个函数）；Qt 6.12.1 要的 98 个全有；i686 / x86_64 各自：C++ 0 警告、.asm 汇编无任何信息、两个测试链接成功、补过的 123 个一个都没再导入、导入对照 XP / Vista x64 一个不缺（xpthunk_test 用 MinGW 运行库的 `_wgetenv_s` / `swprintf_s` 除外：只有 MinGW 的 C 库要，MSVC 自带） |
| 4 | 参数字节数写错：编译时就报（static_assert），链接也失败，3 项失败；.asm 没重新生成：--check 和链接报，4 项失败；删掉 WakeAllConditionVariable：Qt 6.12 清单和测试的 XP 对照报，2 项失败。（第一次删的时候没查出来：测试没调它、也还没有 Qt 6.12 的清单；加了这两样以后才查出来） |
| 5 | src 全部和 xpthunk_qt6_test.cpp，i686 / x86_64：0 警告（改之前 8 处：`~0x...` 的符号、一处 size_t 到 DWORD） |
| 6–9 | 待测：这里没有 MSVC，Wine 起不来 |

### 0.16.15

#### 要测的
| # | 测什么 | 通过标准 |
|---|---|---|
| 1 | Linux，Qt 6：全部编，全部测试；和 Consed 29.2.5.65 对照（COWKIT_CONSED_DIR） | 0 警告；测试和 consed_diff 都过（deploy_linux_test 和 part 6 的 0.16.13 在同一台机器上一样） |
| 2 | Linux，Qt 5（`-DCOWKIT_QT_MAJOR=5`）：编，测试 | 0 警告；juce、originals、posix、motif 都过；Qt 6 才有的部分不编、CMake 说了 |
| 3 | MinGW-w64 i686 交叉编译，Qt 5.15.2（XP 用的那个）：全部能编的（含 win7_qt、shlobj_qt、xpthunk） | 0 警告 0 错误 |
| 4 | 只编 xpthunk（不要 Qt）；测试程序的导入对照 XP 的导出表（tools/xpcheck.py + YY-Thunks 的 5.1.2600.txt） | XP 不缺任何函数 |
| 5 | Windows 10：`cowkit_win32_xpthunk_test.exe` 直接跑、`COWKIT_XPTHUNK_FALLBACK=1` 再跑 | 两次都是 "all ok" |
| 6 | Windows XP（虚拟机）：同 5 | 两次都是 "all ok" |
| 7 | Windows + Qt 5（VS2019 或 MinGW）：cowkit_originals_tests 里的 Win7Test；Windows 7 上主窗口毛玻璃、任务栏进度、跳转列表 | 测试过；三样都在 |
| 8 | 32 位 Windows：文件夹选择框从给的文件夹开始、选了能回来（shlobj_qt 的回调改成 CALLBACK） | 正常；以前 MinGW i686 编的会出错 |
| 9 | Windows：tools/cowkit_test_windows.ps1（MSVC + Qt 6） | 和 0.16.13 一样：0、0、1、1、1、1、0、8、13、12、11、3、1、1 |

#### 结果（2026-12-02，Linux x86_64，系统的 Qt 6.4.2 / Qt 5.15.13，MinGW-w64 gcc 13；consed part 4）
| # | 结果 |
|---|---|
| 1 | 0 警告 0 错误（有 Qt 6 Multimedia，slots 编了；WidgetTreeInputQt 照 0.16.13 的做法关掉，Qt 6.4 的私有 API 不对）。ctest 20 项 19 过：juce、juce_qt、originals、posix、motif，consed_diff 和反面（slots / motif / posix / deploy / wsl / app）全过（对照 29.2.5.65）。deploy_linux_test（打 cowkit_motif_tests）54 项 52 过 2 失败：".deb /usr/bin link"（这台机器解 tar 时把符号链接存成文件）和 "cross: Depends from the table = Depends from dpkg -S"。part 6 的 0.16.13 的同一个脚本、同一个程序在这台机器上也是这 2 项失败，是机器的问题，不是这次的改动 |
| 2 | 0 警告 0 错误；juce、originals、posix、motif 4 项全过；CMake 说了 cowkit_juce_qt、rhiCornerSwitch_qt / rhiPerfOverlay_qt / NativeWindowVisibility_qt、deploy_linux_test 不编 |
| 3 | 0 警告 0 错误，95 步全编出来：cowkit_juce、cowkit_motif、cowkit_originals（含 win7_qt）、cowkit_posix、cowkit_win32_qt、cowkit_win32_xpthunk 和测试程序（没跑：这里没有能用的 Windows） |
| 4 | 测试程序只导入 kernel32、msvcrt、ole32，XP 一个不缺。另：用它编的 Consed 29.1.0.11 XP 包里每个 .exe / .dll 的系统导入也都对过，XP 一个不缺 |
| 5–8 | 待测（这里的 Wine 起不来） |
| 9 | 待测 |

### 0.16.13

#### 要测的
| # | 测什么 | 通过标准 |
|---|---|---|
| 1 | 单独编 Release，机器上有 Qt 6 Multimedia（slots 编进 cowkit_originals_tests） | 0 警告 0 错误 |
| 2 | ctest 全部，带 COWKIT_CONSED_DIR（Consed 29.2.5.65）；deploy 那三项打的是 cowkit_motif_tests | 全过 |
| 3 | Windows：tools/cowkit_test_windows.ps1 | 和 0.16.10 一样：0、0、1、1、1、1、0、8、13、12、11、3、1、1 |

#### 结果（2026-12-02，Linux，Qt 6.4.2，有 Qt 6 Multimedia；WidgetTreeInputQt 在测试副本里关掉）
| # | 结果 |
|---|---|
| 1 | 0 警告 0 错误；MusicSlotWidget_qt.cpp 编了（slots 在） |
| 2 | 21 项全过（deploy_linux_test、deploy_consed_diff、它的反面、deploy_msvc_test 都在内）。CTestTestfile 里 deploy_linux_test 打的是 b/cowkit_motif_tests。0.16.12 在同一台机器上用 cowkit_originals_tests 打：deploy_linux_test 54 项里 3 项失败（cross: Depends from the table = Depends from dpkg -S；cross: nothing missing, no hint；cross, unknown library: named, with the hint），缺的就是 libpulse.so.0；用 cowkit_motif_tests 打 54 项全过 |
| 3 | 待测 |

### 0.16.12

#### 要测的
| # | 测什么 | 通过标准 |
|---|---|---|
| 1 | deploy_linux_test（cross 那几项重写，54 项） | 0 失败 |
| 2 | 测试真能抓到错：deploy_linux.sh 不查表 | 只用表的那几项失败 |
| 3 | 表本身：每个库名在 Ubuntu 24.04 x86_64 上用 dpkg -S 查 | 都和表一致 |
| 4 | deploy_consed_diff 和反面（Consed 29.2.5.65）；再在替身 ldconfig 下跑一次（两边都只用表） | 0 处不同；反面五种情形都报出 |
| 5 | 真的 arm64：WSL 里交叉编译的 arm64 程序 `-d`，打印的 Depends 不只 libc6、没有 "nor in the table" 那一行；以后在 arm64 的 Ubuntu 上 `sudo apt install ./xxx.deb` | apt 把依赖装上，程序能开 |
| 6 | Windows：tools/cowkit_test_windows.ps1 | 和 0.16.10 一样 |

#### 结果（2026-12-02，Linux x86_64，系统的 Qt 6.4.2；consed part 7）
| # | 结果 |
|---|---|
| 1 | 54 项全过（打包的程序还是 cowkit_motif_tests，理由见 0.16.11） |
| 2 | 6 项失败（只用表的 Depends、Recommends、多于 libc6、"a \| b"、没有提示、表里没有的库那一项），其余 48 项过 |
| 3 | 81 个库名都和 dpkg -S 一致（"a \| b" 比第一个） |
| 4 | 本机 45 项 0 处不同；替身 ldconfig 下 45 项 0 处不同；反面 2、2、2、1、1 处 |
| 5 | 这里能做的：之前在这里交叉编出的 arm64 consed_qt6（29.2.5.60）和 arm64 的 Qt 6.12，用 Consed 65 的 deploy_linux.sh（表和猫包的一样）打 .deb：Depends libc6 (>= 2.38) 加 33 个，Recommends 8 个，没有剩下的库，45 个包名 apt-cache 都认识（64 的脚本：Depends 只有 libc6）。没测：真的 arm64 机器上 apt install |
| 6 | 待测（Windows 的代码没动） |

### 0.16.11

#### 要测的
| # | 测什么 | 通过标准 |
|---|---|---|
| 1 | deploy_linux_test（加了 11 项） | 50 项 0 失败 |
| 2 | 测试真能抓到错：deploy_linux.sh 不把 DEB_DEPENDS_EXTRA 加进 Depends、提示里不提 DEB_DEPENDS_EXTRA | 新加的项失败 |
| 3 | deploy_consed_diff 和反面（Consed 29.2.5.64 的 deploy_linux.sh） | 0 处不同；反面都报出 |
| 4 | 真的 arm64：在 x86_64 的 WSL 里交叉编译的 arm64 程序，`-d` 打 .deb，DEB_DEPENDS_EXTRA 写 deploy.conf.example 里那串；到 arm64 的 Ubuntu 上 `sudo apt install ./xxx.deb` | apt 把依赖装上，程序能开 |
| 5 | Windows：tools/cowkit_test_windows.ps1 | 和 0.16.10 一样 |

#### 结果（2026-12-02，Linux x86_64，系统的 Qt 6.4.2；consed part 7）
| # | 结果 |
|---|---|
| 1 | 50 项全过（0.16.10 的脚本在同样的机器上 39 项全过）。打包的程序用 cowkit_motif_tests（Qt 6.4 上 cowkit_originals_tests 编不过：WidgetTreeInputQt 用的私有 API 不一样，0.16.9 的记录里也是在测试副本里关掉；这次没有关掉重编，只编了 motif 的测试程序，0 警告） |
| 2 | 3 项失败（DEB_DEPENDS_EXTRA in Depends、cross 的提示、cross 写了以后的 Depends），其余 47 项过 |
| 3 | 45 项 0 处不同，退出码 0；反面退出码 0，五种情形都报出（2、2、2、1、1 处） |
| 4 | 没测：这里没有真的 arm64 机器，也没有 arm64 的 Ubuntu 去 apt install。"在别的 CPU 的电脑上打包"只用替身 ldconfig / dpkg 演过 |
| 5 | 待测（Windows 的代码没动） |
| — | ctest 全部、五个测试程序没有重跑（C++ 没改） |

### 0.16.10

#### 要测的
| # | 测什么 | 通过标准 |
|---|---|---|
| 1 | 单独编 Release；ctest | 0 警告；全过 |
| 2 | deploy_consed_diff（说明从 Consed 的脚本读）和反面 | 0 处不同；反面五种情形都报出 |
| 3 | 交给 part 4 前的检查：私人邮箱；文档里 slots 只有类名；不是 Forrest 做的东西都带着自己的许可；包里没有 Consed 的代码和文字 | 都没有问题 |
| 4 | Windows：tools/cowkit_test_windows.ps1 | 0、0、1、1、1、1、0、8、13、12、11、3、1、1 |

#### 结果（2026-12-01，Linux，Qt 6.4.2）
| # | 结果 |
|---|---|
| 1 | 0 警告；ctest 19 项全过（deploy_consed_diff 两项另外跑，见 2） |
| 2 | 45 项 0 处不同；反面五种情形都报出（2、2、2、1、1 处） |
| 3 | 邮箱：0 处。slots：README 只有类名和开关，CHANGES / TESTS 里是测了什么，没有说用途。许可：rgb.txt 的颜色表（X11 许可）、misc-fixed 字形（公有领域）在 LICENSE 和各自的说明里。Consed：搜 "University of Washington"、"academic non-commercial"、"Gordon" 0 处；对照程序在编译时从 COWKIT_CONSED_DIR 拷 Consed 的文件，不在包里。**给 part 0 的**：README 的 Windows 步骤和 tools/cowkit_test_windows.ps1 里有 Forrest 自己电脑的路径（%USERPROFILE%\Documents\Downloads、C:\dev），上 GitHub 前换掉 |
| 4 | 待测 |

### 0.16.9

#### 要测的
| # | 测什么 | 通过标准 |
|---|---|---|
| 1 | 单独编 Release | 0 警告 0 错误 |
| 2 | 五个测试程序 | 和 0.16.8 一样（C++ 没改） |
| 3 | deploy_linux_test（新） | 0 失败 |
| 4 | deploy_consed_diff（新）、它的反面 | 0 处不同；反面五种情形都报出 |
| 5 | deploy_msvc_test（新，pwsh） | 0 失败 |
| 6 | 测试真能抓到错：deploy_linux.sh 不写文件变量；deploy_msvc.ps1 的 .bat 不写文件变量 | 各自的测试必须失败 |
| 7 | 原来的对照程序、ctest 全部 | 全过 |
| 8 | tools/cowkit_test_windows.ps1 在 Linux 的 pwsh 上整个跑一遍 | 走得通；只有 Linux 上本来就不同的项（MSVC、Qt 6.4、不在 Windows）报出来 |
| 9 | Windows：README 的步骤 / cowkit_test_windows.ps1；deploy_msvc_consed_compare.ps1；两边 -s 编安装包 | 0、0、1、1、1、1、0、8、13、12、11、3、1、1；SAME；app.iss 编得过 |

#### 结果（2026-12-01，Linux，Qt 6.4.2；WidgetTreeInputQt 在测试副本里关掉）
| # | 结果 |
|---|---|
| 1 | 0 警告 0 错误 |
| 2 | juce 92、juce_qt 124、motif 450、originals 97 过 3 跳过、posix 13 过 2 跳过 |
| 3 | 39 项全过 |
| 4 | 45 项 0 处不同；反面：带 .deb 的三种情形各 2 处（启动脚本、.deb 的 Section），不带 .deb 的两种各 1 处（启动脚本） |
| 5 | 14 项全过（带 Consed 树） |
| 6 | deploy_linux_test 1 项失败（启动脚本的文件变量）；deploy_msvc_test 2 项失败（.bat 每一行、和 Consed 的 .bat） |
| 7 | ctest 21 项全过 |
| 8 | 32 项里 9 项不同，都是 Linux 上本来就不同的（没有 MSVC 的警告格式、Qt 6.4 没有 HDR / win11、没有 cowkit_win32、测试副本里关了 WidgetTreeInputQt、MsvcHeadersTest 只在 MSVC）；deploy_msvc_test 两项 ok |
| 9 | 待测。app.iss 这里编不了：装了 wine 想跑 Inno Setup 的 ISCC，wine 在这个容器里一启动就段错误 |

### 0.16.8

#### 要测的
| # | 测什么 | 通过标准 |
|---|---|---|
| 1 | 单独编 Release（全部库、测试程序、对照程序） | 0 警告 0 错误 |
| 2 | cowkit_originals_tests（加了 WslRunnerTest；offscreen、xcb） | 每个类 0 失败 |
| 3 | 别的四个测试程序（motif 的颜色名测试改了名字） | 和 0.16.7 一样 |
| 4 | 六个对照程序（新的 wsl_consed_diff；motif_consed_diff 的 colors 部分换了名字） | 0 处不同；`--negative` 每部分都报出 |
| 5 | 测试真能抓到错：临时把 WslRunner 的单引号转义去掉、DISPLAY 默认值改成 :1 | WslRunnerTest 和 wsl_consed_diff 必须失败 |
| 6 | move_win32.py、move_wsl.py 重跑；rename_motif_0.16.8.py 从 0.16.7 跑、再跑一次 | 逐字节相同；第二次 0 个文件 |
| 7 | qt_namespace_check；新文件和改名的文件在 Windows 头文件上（MinGW + Qt 6.12 Windows 头文件，加不加 QT_NAMESPACE）；clang 严格 | 全过；0 错误 0 警告 |
| 8 | Windows：README 的步骤（cowkit_win32_tests 真开文件夹选择框；WslRunnerTest 在真的 WSL 里跑） | 0、0、1、1、1、1、0、8、13、12、11、3、1 |

#### 结果（2026-12-01，Linux，Qt 6.4.2；WidgetTreeInputQt 在测试副本里关掉）
| # | 结果 |
|---|---|
| 1 | 0 警告 0 错误；ctest 17 项全过（多了 wsl_consed_diff 和它的反面） |
| 2 | 11 个类（没有 WidgetTreeInputQt）97 过、3 跳过、0 失败；WslRunnerTest 23 项全过；xcb 98 过、2 跳过 |
| 3 | juce 92、juce_qt 124、motif 450、posix 13 过 2 跳过，和 0.16.7 一样 |
| 4 | consed_diff 71,903、motif_consed_diff 88,934、slots_consed_diff 2,985、posix_consed_diff 3000 个文件、app_consed_diff 841、wsl_consed_diff 3,237（路径 2000、命令 1200、tools 8、检查 9、启动 20）：都是 0 处不同；反面每部分都报出 |
| 5 | WslRunnerTest 2 项失败（argumentsArrive、display），wsl_consed_diff 315 处不同；改回来后 0 处 |
| 6 | 逐字节相同；第二次 0 个文件。第一次写的 rename 脚本第二次跑会把说明里的旧名字也改掉，改成 `::bLookUpX11ColorName` 的写法（"::" 后面的不改）后好了 |
| 7 | 105 个文件全过；shlobj_qt.cpp、两个 win32 测试文件、WslRunner_qt.cpp、wsl_runner_test.cpp、x11ColorNames_qt.cpp、DrawingA_qt.cpp 14 次编译 0 错误 0 警告（第一次 shlobj_test 报 qWaitForWindowExposed 没有：我的检查命令没加 QT_WIDGETS_LIB，CMake 编时会加；加上后过）；clang 严格：WslRunner 的 int 那处改成 qsizetype 后 0 警告 |
| 8 | 待测 |

### 0.16.7

#### 要测的
| # | 测什么 | 通过标准 |
|---|---|---|
| 1 | 单独编 Release（全部库、测试程序、对照程序） | 0 警告 0 错误 |
| 2 | 五个测试程序（offscreen；motif、originals 也用 xcb） | 和 0.16.6 一样 |
| 3 | ctest | 全过 |
| 4 | 四个对照程序（motif、slots、posix、app） | 0 处不同；`--negative` 每部分都报出 |
| 5 | rename_motif_0.16.7.py 从 0.16.6 重跑（加 move_fonts.py）、再跑一次 | 和 0.16.7 逐字节相同；第二次 0 个文件 |
| 6 | 旧名字的残留 | cowkit 自己的代码里没有；只剩 Consed 那边的 `::` 名字、stubs、讲历史的注释 |
| 7 | qt_namespace_check（没有 COWKIT_CONSED_DIR 的编译） | 全过 |
| 8 | 改过的 .cpp 在 Windows 头文件上（MinGW + Qt 6.12 Windows 头文件，加不加 QT_NAMESPACE） | 0 错误 0 警告 |
| 9 | Windows：README 的步骤 | 0、0、1、1、1、0、8、13、11、11、3（文件名没变，和 0.16.6 一样） |

#### 结果（2026-12-01，Linux，Qt 6.4.2；WidgetTreeInputQt 在测试副本里关掉）
| # | 结果 |
|---|---|
| 1 | 0 警告 0 错误。第一次编译失败：脚本没改到类外定义的构造函数 `FitToFontOnChange::FitToFontOnChangeQt(`（前面有 `::`，被"Consed 的名字"规则跳过了），脚本加了一条规则后过 |
| 2 | juce 92、juce_qt 124、motif 450、originals 74 过 3 跳过、posix 13 过 2 跳过；xcb：motif 450、originals 75 过 2 跳过 |
| 3 | 15 项全过 |
| 4 | motif_consed_diff 88,934 项 0 处不同（xcb 也是），反面 11 部分都报出；slots_consed_diff 2,985 项 0 处，反面 3 部分都报出；posix_consed_diff 3000 个文件 0 处，反面 1094 处；app_consed_diff 841 项 0 处，反面 2 部分都报出 |
| 5 | 逐字节相同；第二次 0 个文件 |
| 6 | 符合 |
| 7 | 103 个文件全过 |
| 8 | Xm / Xt / Xlib 的 11 个 .cpp 和 UiFontPreference_qt.cpp，24 次编译 0 错误 0 警告 |
| 9 | 待测 |

### 0.16.6

#### 要测的
| # | 测什么 | 通过标准 |
|---|---|---|
| 1 | 单独编 Release（五个库、五个测试程序、五个对照程序） | 0 警告 |
| 2 | cowkit_posix_tests（新） | 每个类 0 失败（Linux 上两个 Windows 的测试跳过） |
| 3 | cowkit_originals_tests（加了 3 个类，offscreen、xcb） | 每个类 0 失败 |
| 4 | 别的三个测试程序 | 和 0.16.5 一样 |
| 5 | posix_consed_diff、app_consed_diff（新），原来三个对照程序 | 0 处不同；`--negative` 每部分都报出 |
| 6 | app_consed_diff 的情形覆盖 | 拷贝成功、拷贝失败、用 profile 里的、用户自己的、什么都不做、带不带文件变量都出现 |
| 7 | move_posix.py 重跑 | 文件逐字节相同 |
| 8 | qt_namespace_check；新文件在 Windows 头文件上（MinGW + Qt 6.12 Windows 头文件，也加 QT_NAMESPACE、COWKIT_ORIGINALS_WIN11）、clang 严格 | 全过；0 错误 0 警告 |
| 9 | Windows：README 的步骤（真结束进程树、MSVC 头文件的测试只在那里跑） | 0、0、1、1、1、0、8、13、11、11、3 |

#### 结果（2026-12-01，Linux，Qt 6.4.2；WidgetTreeInputQt 在测试副本里关掉）
| # | 结果 |
|---|---|
| 1 | 0 警告；ctest 15 项全过 |
| 2 | 13 过、2 跳过（KillProcessTest 的两项，Windows 才跑）；xcb 一样 |
| 3 | 10 个类（没有 WidgetTreeInputQt）74 过、3 跳过、0 失败；xcb 75 过、2 跳过 |
| 4 | 92 / 124 / 450 过，和 0.16.5 一样 |
| 5 | posix_consed_diff 3000 个文件 0 处不同，反面 1094 处；app_consed_diff 841 项 0 处不同，反面 149 处（home 129、字体 20）；consed_diff、slots_consed_diff、motif_consed_diff 同 0.16.5 |
| 6 | 600 种情形里：拷贝成功 171、拷贝失败 25、用 profile 里的 100、用户自己的 209、什么都不做 95；其中设了文件变量的 129 |
| 7 | 逐字节相同 |
| 8 | 103 个文件全过、负对照报错；4 个新 .cpp 和 Windows 上才编的 kill_process_test、text_line_test、posix_main 在 Windows 头文件上 0 错误 0 警告（第一次查出 kill_process_test 里我起的函数名 children() 被 QObject::children() 挡住，改名 childPids）；clang 严格 0 警告。MsvcHeadersTest 这里没法编（没有 MSVC 的头文件） |
| 9 | 待测 |

### 0.16.5

#### 要测的
| # | 测什么 | 通过标准 |
|---|---|---|
| 1 | 单独编 Release | 0 警告 |
| 2 | cowkit_motif_tests（offscreen、xcb），FixedFontsTest 改过（自带字体 + 测试字体） | 11 个类 0 失败 |
| 3 | 别的三个测试程序 | 和 0.16.4 一样 |
| 4 | 三个对照程序（motif_consed_diff 加了 fonts 部分） | 0 处不同；`--negative` 每部分都报出 |
| 5 | 负对照：用 Consed 原来的 bdf2ttf.py 转测试字体 | FixedFontsTest 必须失败 |
| 6 | move_fonts.py、make_test_font.py 重跑 | 文件逐字节相同 |
| 7 | qt_namespace_check；fixedFonts_qt.cpp、x11ColorNames_qt.cpp 在 Windows 头文件上 | 全过；0 错误 0 警告 |
| 8 | Windows：README 的步骤 | 0、0、1、1、1、0、8、13、8、11 |

#### 结果（2026-12-01，Linux，Qt 6.4.2；WidgetTreeInputQt 在测试副本里关掉）
| # | 结果 |
|---|---|
| 1 | 0 警告 |
| 2 | 450 过、0 失败（offscreen、xcb 都是）；两个自带字体 382 个字逐像素和 X 的位图一样，两行字也对 |
| 3 | 92 / 124 / 61 过（3 跳过），和 0.16.4 一样 |
| 4 | consed_diff 71,903 项 0 处不同；slots_consed_diff 2,985 项 0 处；motif_consed_diff 88,934 项 0 处（xcb 上也是），反面 52,802 处，11 部分都报出（fonts 2 处） |
| 5 | 失败 4 项（. i | 和一行字），如预期 |
| 6 | 逐字节相同 |
| 7 | 91 个文件全过、负对照报错；MinGW + Qt 6.12 Windows 头文件 0 错误 0 警告（加 -DQT_NAMESPACE 也过） |
| 8 | 待测 |

途中出过的：先试"每像素整数个单位"（1001 / em），7x13B 的一行字还错一个像素，改成每像素 64 个单位才对（见 CHANGES）。我做负对照时往测试副本里放了旧字体，换回来后 cp -a 保留了旧时间戳，ninja 没重新编资源，跑出 4 项假失败；清掉编译目录重编以后全过（以后换数据文件后要 touch 或重新配置）。

### 0.16.4

#### 要测的
| # | 测什么 | 通过标准 |
|---|---|---|
| 1 | 单独编 Release（四个库、四个测试程序、三个对照程序） | 0 警告 |
| 2 | cowkit_originals_tests（offscreen、xcb），新的 SlotsTest | 每个类 0 失败 |
| 3 | cowkit_motif_tests（offscreen、xcb），新的 6 个类 | 11 个类 0 失败 |
| 4 | cowkit_juce_tests、cowkit_juce_qt_tests | 和 0.16.3 一样 |
| 5 | consed_diff、slots_consed_diff（新）、motif_consed_diff（加了 5 部分），Consed 29.2.5.64 | 0 处不同；`--negative` 每部分都报出 |
| 6 | qt_namespace_check（含负对照） | 全过 |
| 7 | 新的 .cpp 在 Windows 头文件上（MinGW + Qt 6.12 Windows 头文件，也加 -DQT_NAMESPACE）；clang 严格（-Wshorten-64-to-32 -Wfloat-conversion） | 0 错误 0 警告 |
| 8 | 三个搬家脚本在 0.16.3 上重跑 | 生成的文件和这一版逐字节相同 |
| 9 | Windows：README 的步骤 | 0、0、1、1、1、0、8、13、8、11 |

#### 结果（2026-12-01，Linux，Ubuntu 的 Qt 6.4.2 + Qt Multimedia（FFmpeg / GStreamer 后端，没有声卡）；WidgetTreeInputQt 在测试副本里关掉，同 0.16.1）
| # | 结果 |
|---|---|
| 1 | 0 警告（Release，Ninja；带 COWKIT_CONSED_DIR 的编译也 0 警告） |
| 2 | offscreen：7 个类（没有 WidgetTreeInputQt）61 过、3 跳过、0 失败；SlotsTest 22 个结果全过，其中 1 个是标着的 XFAIL（见 CHANGES "查出来、没改的"）。xcb（Xvfb）：62 过、2 跳过、0 失败 |
| 3 | 438 过、0 失败（offscreen、xcb 都是）；FixedFontsTest 388 项：两个字体 382 个字逐像素和 X 的位图一样 |
| 4 | 92 / 124 过，和 0.16.3 一样 |
| 5 | consed_diff 71,903 项 0 处不同、反面 743 处；slots_consed_diff 2,985 项 0 处不同，反面 1,689 处（AdSlotWidget 390、MusicSlotWidget 749、adAndMusic_qt 550）；motif_consed_diff 88,925 项 0 处不同，反面 52,800 处（原来五部分同 0.16.3，新的：列等宽 793、前景背景色 4,940、关窗回调 100、Help 菜单 120、GC 200）。xcb 上两个新的 / 改了的对照程序结果一样 |
| 6 | 91 个文件全过，负对照报错 |
| 7 | MinGW + Qt 6.12 Windows 头文件：9 个新的 .cpp 0 错误 0 警告（加 -DQT_NAMESPACE 也过）；MusicSlotWidget_qt.cpp 没查（这里的 Windows 头文件没有 Qt Multimedia，同 Consed 的检查）。clang 严格：10 个新的 .cpp 0 警告 |
| 8 | win11_qt.h / .cpp、UiSettings_qt.h、slots 的 7 个文件、两个字体、fixed_fonts_bitmaps.h、bdf2ttf.py：全部逐字节相同 |
| 9 | 待测。FixedFontsTest 在 Windows 上第一次跑：Windows 的字体渲染和 Linux 的 FreeType 不同，逐像素对不对这里查不了；不过的话把日志给我 |

第一次跑查出来的，都先弄清楚是谁的错：
- 我测试写错的：样式表的边框以为会画（QWidget 子类只画样式表的背景，不画边框）；以为 `QApplication::setPalette` 会通知有自己样式表的控件（不会，改用 UiTheme 真正的切换，于是查出了切回 Classic 的那个毛病）；程序字体变了以后控件收到的事件是 post 的，要多跑一轮事件循环（改用 QTRY_COMPARE）；`drawText` 不画单独的软连字符 U+00AD（那个字改用 QGlyphRun 直接画字形比）。
- 我对照程序写错的：`n2( sendEvent(…) ) + n2( e.isAccepted() )` 两边求值顺序不定，先读了 isAccepted（拆成两句）；不经过进入、直接给控件发放下事件不是真实的顺序，两边先后发结果会不一样（改成真实的拖：进入、移动、放下或离开）。
- 真的毛病：字体的左边距（CowKit 里改了）；切回 Classic 时 AdSlotWidget 还是深色（Consed 一样，没改）。

### 0.16.3

### 要测的
| # | 测什么 | 通过标准 |
|---|---|---|
| 1 | 单独编 Release（四个库、四个测试程序） | 0 警告 |
| 2 | cowkit_motif_tests（offscreen、xcb） | 5 个类 0 失败 |
| 3 | motif_consed_diff（Consed 29.2.5.63） | 0 处不同；`--negative` 五部分都报出 |
| 4 | 原有三个测试程序、consed_diff | 和 0.16.1 一样 |
| 5 | qt_namespace_check（含负对照） | 全过 |
| 6 | cowkit_motif 在 Windows 头文件上（MinGW + Qt 6.12 Windows 头文件）、clang 严格（-Wshorten-64-to-32 -Wfloat-conversion） | 0 错误 0 警告 |
| 7 | Windows：README 的步骤 | 0、0、1、1、0、8、13、7、5 |

### 结果（2026-12-01，Linux，Ubuntu 的 Qt 6.4.2；WidgetTreeInputQt 在测试副本里关掉，同 0.16.1）
| # | 结果 |
|---|---|
| 1 | 0 警告 |
| 2 | 27 项全过（offscreen；xcb 上 Xvfb 也全过）。第一次跑查出的都是我测试写错的期望值：表是 658 个不是 752；没显示过的控件 Qt 不发改大小事件（测试里先 show）；XmFormQt 问的是子控件的 minimumSizeHint 不是 minimumSize（测试用自己的子控件类）；145 − 3 × 45 = 10 不是 0 |
| 3 | 75,817 项 0 处不同（offscreen、xcb 都是）；`--negative` 46,647 处：颜色 17,712、滚动条 17,761、Form 2,740、绘图区 8,384、滚动窗口 50 |
| 4 | 92 / 124 / 39 过（3 跳过）；consed_diff（这次用 Consed 29.2.5.63 的文件）71,903 项 0 处不同、反面 743 处 |
| 5 | 72 个文件全过（Qt 6.4；Consed 的拷贝和两个对照程序不算——它们是 Consed 的代码，不照 CowKit 的命名空间规矩），负对照报错 |
| 6 | 5 个 .cpp：MinGW + Qt 6.12 Windows 头文件 0 错误 0 警告（加 -DQT_NAMESPACE 也过）；clang 严格 0 警告 |
| 7 | 待测 |

### 0.16.1

### 要测的
只改名和注释，要证明"除了名字什么都没变"：
1. 单独编 Release：0 警告；三个库、三个测试程序（`cowkit_originals_tests` 新名字）。
2. 三个测试程序的 PASS / FAIL / SKIP 名单和 0.16.0 逐行比较（名字统一以后）。
3. 每个目标文件的机器码和 0.16.0 比较（`cowkit::originals::` / `cowkit::original::` 统一以后）。
4. 加了 ORCID 行以后再编再跑：0 警告、名单不变；qt_namespace_check（含负对照）。
5. Windows：README 里的步骤（`COWKIT_ORIGINALS_WIN11`、`cowkit_originals_tests`），数字是 0、0、1、1、0、8、13、7。

### 结果（2026-12-01，Linux，Ubuntu 的 Qt 6.4.2；这台机器的 Qt 6.4 装了私有头文件，WidgetTreeInputQt 在两版的测试副本里都关掉了，见 CHANGES "查出来、没改的"）
| # | 测试 | 结果 |
|---|---|---|
| 1 | Release | 0 警告，全部编出（Qt 6.4：没有 HDR 窗口、win11、WidgetTreeInputQt） |
| 2 | 测试名单 | cowkit_juce_tests 92 过、cowkit_juce_qt_tests 124 过、cowkit_originals_tests 39 过 3 跳过（offscreen）；三份名单和 0.16.0 逐行相同 |
| 3 | 机器码 | 27 个目标文件反汇编（命名空间名统一、去掉段名）逐字相同 |
| 4 | 加 ORCID 后 | 0 警告；92 / 124 / 39 过，0 失败；qt_namespace_check 60 个文件全过（Qt 6.4 少 5 个），负对照报错 |
| 5 | Windows | 待测 |

## 0.21.0

### 要测的
1. 单独编 Release：0 警告；三个测试程序全过（8 / 15 / 7）。
2. 新类的测试：MouseInputSourceTest（6 项：没开无边界时位置照旧；过了屏幕边以后的偏移、光标、松开后光标回去；关掉时光标限在控件里；只在拖动时能开；保持可见直到出屏；hideCursor 到下次移动、第二个键不算）。
3. 和 JUCE 6.0.5 对照（对照程序 /tmp/d45，不随包发）：JUCE 的 MouseInputSourceInternal 里 setButtons、setScreenPos、enableUnboundedMouseMovement、handleUnboundedDrag、showMouseCursor、hideCursor、revealCursor 原文抄出来（用 JUCE 自己的 Point / Rectangle；窗口、显示器、系统光标换成假的），和 CowKit 走一样的随机场景：显示器位置和大小、控件位置（有的贴边、跨出屏幕）、按下 / 拖动 / 松开 / 开关无边界（保持可见与否）/ 藏光标 / 显示普通光标，位置在半像素上，下一次移动常常就在刚放光标的地方（像系统那样）；控件有时像 Vital 的放大镜那样在 mouseDown / mouseUp 里开关。每步比给控件的事件和位置、放光标的位置、光标、无边界开没开、偏移。反面对照（显示器换成大到出不去：偏移永远不加）要报出不同。
4. qt_namespace_check（含负对照）。
5. Windows：README 的步骤，数字是 0、0、1、1、0、8、15、7。
6. Vital 1.0.6.45 用它以后的检查（见 Vital 的 TESTS 45）；真鼠标拖到屏幕边（手动，等界面能开）。

### 结果（2026-12-02，Linux，Qt 6.12.0）
| # | 测试 | 结果 |
|---|---|---|
| 1 | Release | 0 警告；8 个类、15 个类、7 个类全过（originals 3 项跳过，同以前） |
| 2 | 新测试 | 第一次挂 1 项：顶层窗口 unsetCursor 后 Qt 还留着 WA_SetCursor（测试的写法问题，改成看光标形状）；之后 6 项全过 |
| 3 | JUCE 对照 | 第一次 94,019 / 100,000 个场景不同：JUCE 在新位置按下前先给控件一个 mouseMove，CowKit 没给；补上以后 100,000 个场景、2,120,650 步（229,003 步是移动到刚放光标的地方）0 个不同。（对照程序自己第一次把按下时的屏幕位置取整写错了：JUCE 的 getScreenPosition 是本地位置取整再加控件位置，改了。）反面对照 52,704 个场景不同 |
| 4 | qt_namespace_check | 71 个文件全过（0.20.0 是 69）；负对照报错 |
| 5 | Windows | 待测 |
| 6 | Vital 1.0.6.45 | 见 Vital TESTS 45 |

## 0.20.0

### 要测的
1. 单独编 Release：0 警告；三个测试程序全过（8 / 14 / 7，cowkit_juce_qt_tests 156 项）。
2. 新函数的测试：FileFunctionsTest::withExtension。
3. 和 JUCE 6.0.5 对照（对照程序 /tmp/d40，链 JUCE 的 juce_core，不随包发）：withFileExtension，随机的绝对文件夹（带 "."、".."、"//"）、名字（带点、空格、中文）、扩展名（空的、带点、"./"、"../"、"/"），比完整路径；反面对照（Vital 1.0.6.39 以前 modulation_matrix 里的写法）要报出不同。
4. qt_namespace_check（含负对照）。
5. Windows：README 的步骤，数字是 0、0、1、1、0、8、14、7。
6. Vital 1.0.6.40 换用以后的检查（见 Vital 的 TESTS 40）。

### 结果（2026-12-02，Linux，Qt 6.12.0）
| # | 测试 | 结果 |
|---|---|---|
| 1 | Release | 0 警告；8 个类、14 个类 156 项、7 个类全过（originals 3 项跳过，同以前） |
| 2 | 新测试 | withExtension 过 |
| 3 | JUCE 对照 | 200,000 项 0 处不同。第一次的文件夹里有相对路径，差 1181 处，全是相对路径结尾的 "." / ".."（见 CHANGES 0.20.0 "已知"），换成只用绝对路径后 0 处。反面对照 159,621 处不同 |
| 4 | qt_namespace_check | 69 个文件全过；负对照报错 |
| 5 | Windows | 待测 |
| 6 | Vital 1.0.6.40 | 见 Vital TESTS 40 |

## 0.19.0

### 要测的
1. 单独编 Release：0 警告；三个测试程序全过（8 / 14 / 7，cowkit_juce_qt_tests 155 项）。
2. 新函数的测试（见 CHANGES 0.19.0）。
3. 和 JUCE 6.0.5 对照（对照程序 /tmp/d37，链 JUCE 的 juce_core、juce_events、juce_graphics、juce_data_structures、juce_gui_basics，不随包发）：trim（所有 BMP 字符放在两头和中间）、单独的点算进大小、Vital 的 incrementer 箭头的大小、fillAll（随机的裁剪区和原点）；反面对照每一节都要报出不同。
4. WidgetTreeInputQt 的 Qt 版本下限：Qt 6.12 照样编；把下限临时改成 6.13 时要被略过、CMake 说出来（反面对照）。
5. qt_namespace_check（含负对照）。
6. Windows：README 的步骤，数字是 0、0、1、1、0、8、14、7。装着 Qt 6.4 私有头文件的机器上：配置日志里有 "needs Qt 6.5 or later"，编得过。
7. Vital 1.0.6.37 换用以后的检查（见 Vital 的 TESTS 37）。

### 结果（2026-12-01，Linux，Qt 6.12.0）
| # | 测试 | 结果 |
|---|---|---|
| 1 | Release | 0 警告；8 个类、14 个类 155 项、7 个类全过（originals 3 项跳过，同以前） |
| 2 | 新测试 | trimAsJuce、lonePointCountsInBounds、fillAllFillsTheClip 过 |
| 3 | JUCE 对照 | 366,489 项 0 处不同：trim 263,487；单独的点 100,000；incrementer 箭头 2（JUCE 2×1 = CowKit 2×1）；fillAll 3000 例逐像素。第一次 trim 报出 U+FEFF 不同，是对照程序的问题（QString::fromUtf8 / fromUcs4 会吃掉开头的 BOM），改成逐个字符建字符串后 0 处。反面对照 110,134 处，每一节都报出 |
| 4 | Qt 版本下限 | 6.12：WidgetTreeInput_qt.cpp 在 build.ninja 里（编了）；下限改 6.13：被略过，CMake 说 "needs Qt 6.13 or later, this is 6.12.0" |
| 5 | qt_namespace_check | 69 个文件全过；负对照报错 |
| 6 | Windows | 待测（Qt 6.4 那台也待测：这里没有 Qt 6.4） |
| 7 | Vital 1.0.6.37 | 见 Vital TESTS 37 |

## 0.18.0

### 要测的
1. 单独编 Release：0 警告；三个测试程序全过（8 / 14 / 7，cowkit_juce_qt_tests 152 项）。
2. 新函数的测试（见 CHANGES 0.18.0）。
3. 和 JUCE 6.0.5 对照（对照程序 /tmp/d36，链 JUCE 的 juce_core、juce_events、juce_graphics、juce_data_structures、juce_gui_basics，不随包发）：HSB 和 contrasting、ShapeButton（大小和像素）、HyperlinkButton 的网址规则、deleteRecursively（同一棵随机树两份）、Rectangle<int>、奇偶填充的 fillPath；反面对照每一节都要报出不同。
4. qt_namespace_check（含负对照）。
5. Windows：README 的步骤，数字是 0、0、1、1、0、8、14、7。
6. Vital 1.0.6.36 换用以后的检查（见 Vital 的 TESTS 36）。

### 结果（2026-12-01，Linux，Qt 6.12.0）
| # | 测试 | 结果 |
|---|---|---|
| 1 | Release | 0 警告；8 个类 92 项、14 个类 152 项、7 个类 51 项过 3 项跳过 |
| 2 | 新测试 | 全过 |
| 3 | JUCE 对照 | 1,846,300 项 0 处不同：HSB / contrasting 160 万（第一次 getPerceivedBrightness 差 53,619 处：乘法的先后，改了）；ShapeButton 4000 例大小一样，像素 2235 万个差 > 8 的 0.35%（方框 0.10%、三角 0.95%、带轮廓 0.46%：边上的像素，第一次比去预乘的值是 3.5%，改成比预乘的值）；网址 4 万项；删除 300 棵树；Rectangle<int> 20 万组；奇偶填充 2000 个形状洞全对，像素差 > 8 的 0.009%。反面对照共 467,889 处，每一节都报出 |
| 4 | qt_namespace_check | 69 个文件全过；负对照报错 |
| 5 | Windows | 待测 |
| 6 | Vital 1.0.6.36 | 见 Vital TESTS 36 |

## 0.17.0

### 要测的
1. 单独编 Release、Debug：0 警告；三个测试程序全过。
2. 新函数的测试（见 CHANGES 0.17.0）和反面对照（改坏的版本要被抓到）。
3. 和 JUCE 6.0.5 对照（Linux 上把 JUCE 的 juce_core、juce_graphics 编进同一个对照程序）：darker / brighter、大小写、matchesWildcard、完整路径、findChildFiles；反面对照每一类都要报出不同。
4. qt_namespace_check（含负对照）。
5. cowkit_originals_tests 在 xcb 上。
6. consed_diff 正反两种。
7. 改名：除了 CHANGES / TESTS 的历史段落，没有旧名字 `cowkit_original`、`cowkit::original`、`COWKIT_ORIGINAL`（不带 S 的）。
8. MinGW 交叉编译 FileFunctions_qt.cpp（Windows 的 SHOpenFolderAndSelectItems 那段）：编得过、连得上。
9. Windows：README 里的步骤，数字是 0、0、1、1、0、8、14、7。
10. Vital 1.0.6.35 换用以后的检查（见 Vital 的 TESTS 35）。

### 结果（2026-12-01，Linux，Qt 6.12.0）
| # | 测试 | 结果 |
|---|---|---|
| 1 | Release、Debug | 0 警告；cowkit_juce_tests 8 个类 92 项、cowkit_juce_qt_tests 14 个类 144 项、cowkit_originals_tests 7 个类 51 项过 3 项跳过（offscreen 上没有窗口系统的那 3 项），全过 |
| 2 | 反面对照 | clicksOnChildrenOnly 换成什么都不做的版本就挂；其余新函数的反面对照在第 3 项（JUCE 对照里改坏的版本每一类都报出不同） |
| 3 | JUCE 对照 | 2,617,998 项 0 处不同：darker / brighter 771,584；大小写 126,974；matchesWildcard 800,000；完整路径 900,000；findChildFiles 19,440。反面对照每一类都报出不同（共 78,053 处）。对照程序不随包发 |
| 4 | qt_namespace_check | 67 个文件全过；负对照报错 |
| 5 | xcb | 52 过、2 跳过 |
| 6 | consed_diff | 71,903 项 0 处不同；反面对照 743 处 |
| 7 | 改名 | 没有旧名字了（正则也查了前面紧挨字母的） |
| 8 | MinGW | 编得过、连得上（只多连 shell32） |
| 9 | Windows | 待测 |
| 10 | Vital 1.0.6.35 | 见 Vital TESTS 35 |

## 0.16.0

### 要测的
这一版只搬家改名，要证明的是"除了名字什么都没变"：
1. 单独编 Release、Debug：0 警告；编得出三个库（cowkit_juce、cowkit_juce_qt、cowkit_original）和三个测试程序。
2. 三个测试程序（新名字）的 PASS / SKIP 名单和 0.15.2 的（旧名字）逐行比较。
3. 每个目标文件的机器码和 0.15.2 比较（名字统一以后）。
4. qt_namespace_check（含负对照）。
5. cowkit_original_tests 在 xcb 上，新旧两版比较。
6. consed_diff 正反两种，新旧两版比较。
7. Windows：README 里的步骤（新的测试程序名、`COWKIT_ORIGINAL_WIN11`），数字是 0、0、1、1、0、8、13、7。
8. Vital 1.0.6.34 换用以后全部检查和 1.0.6.33 一样（见 Vital 的 TESTS）。

### 结果（2026-12-01，Linux，Qt 6.12.0）
| # | 测试 | 结果 |
|---|---|---|
| 1 | Release、Debug | 0 警告，全部编出 |
| 2 | 测试名单 | cowkit_juce_tests 92 项 = 0.15.2 的 cowkit_tests；cowkit_juce_qt_tests 124 项 = cowkit_gui_tests；cowkit_original_tests 54 项（3 项在 offscreen 上跳过）= cowkit_ui_tests；Release、Debug 都逐行相同 |
| 3 | 机器码 | 30 个目标文件反汇编（`cowkit::juce::` / `cowkit::original::` 换回 `cowkit::`，去掉段名：段名里模板参数的修饰名多了 `4juce`）逐字相同；着色器资源 qt_resource_data、qt_resource_name 逐字节相同 |
| 4 | qt_namespace_check | 65 个文件全过；负对照报错 |
| 5 | xcb | 新旧都是 52 过、2 跳过，名单相同 |
| 6 | consed_diff | 新旧都是 71,903 项 0 处不同；反面对照都是 743 处 |
| 7 | Windows | 待测 |
| 8 | Vital 1.0.6.34 | 见 Vital TESTS 34 |

## 0.15.2

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| T1 | cowkit_tests（单独编的、Vital 里编的）：6 个新测试函数 | 8 个类 0 failed |
| N1 | 反面对照：新测试用 0.15.1 的源文件跑 | 每项都挂（崩、ASan、UBSan 或结果不对） |
| F1 | 随机存档（ASan + UBSan）：合法的新旧一样；改坏的新代码不报错 | 摘要相同；0 报错 |
| J1 | 和 JUCE 6.0.5 的 MIDI 对照（3.23 亿项、66 万项）重跑 | 0 处不同 |
| 其余 | 同 0.15.1 | 同 0.15.1 |

### 结果（2026-11-29，Linux）
- T1：单独编 8 / 13 / 7 全过，0 警告；Vital 1.0.6.33 里编的见 Vital 的 TESTS 33。
- N1：都挂了（见 CHANGES 0.15.2）。
- F1：合法 3 × 20 万次摘要相同；改坏的 3 × 20 万次 0 报错（旧代码第一个种子就 heap-buffer-overflow）。
- J1：0 处不同。

## 0.15.1

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| T1 | cowkit_tests（单独编的、Vital 里编的）：AudioBufferTest 新两项、MidiBufferTest 改的一项和新的一项 | 8 个类 "0 failed" |
| A1 | 音频线程不分配（Linux，小程序不进包，数 operator new）：2 个声道引用别人建 10 万次；40 个声道 | 0 次；1 次 |
| 其余 | 同 0.15.0（gui 13、ui 7） | 同 0.15.0 |

### 结果（2026-11-29，Linux）
- A1：10 万次 0 次分配；40 个声道 1 次。
- 第一次编：GCC 13 对空数组的 std::copy 报 -Wnonnull（0 个声道根本不复制，是假警告），改成循环；之后 0 警告。
- 单独编、在 Vital 1.0.6.31 里编（Release、Debug）：8、13、7 全过。

## 0.15.0

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| D7 | 和 JUCE 6.0.5 对照（Linux，对照程序带 JUCE、不进包）：Viewport 随机操作序列（内容大小、位置、视图大小、滚动条显不显示、滚轮），每步比可见区域、内容位置、滚动条范围；ScrollBar 随机的 setRangeLimits / setCurrentRange / 步进 / 翻页 / 滚轮，每步比范围和通知；换种子；反面对照 | 0 处不同；反面对照报错 |
| T3 | cowkit_gui_tests（单独编的、Vital 里编的）：新的 ViewportTest | 两份都是 13 个 "0 failed" |
| 其余 | 同 0.14.3 | 同 0.14.3 |

### 结果（2026-11-29，Linux）
- D7：Viewport 3 个种子 × 3000 个序列，每个种子约 105 万项，0 处不同；ScrollBar 每个种子约 60 万项，0 处不同；两个反面对照都报错。中间改过的（都在对照里查出来的）：JUCE 的 userVisibilityFlag 默认是 false；JUCE 的 setCurrentRange(double, double) 返回 void；QRect::contains 对空矩形不认；没显示的控件收不到挪动事件；double 末位不同先照 JUCE 的 Range 算法改了，剩下的是对照程序两边 -ffast-math 的末位差别，对照程序里 CowKit 的源文件改成不带 fast-math 编，0 处不同。
- 单独编：8、13、7 全过。Vital 1.0.6.30 里编（-ffast-math）：8、13、7 全过（Release、Debug）。

## 0.14.3

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| T3 | cowkit_gui_tests（单独编的、Vital 里编的）：新的 setVisibleOverrideAsJuce；原来的 parentHierarchyChanged 几项重测（addChildComponent / removeChildComponent 改了） | 两份都是 12 个 "0 failed" |
| 其余 | 同 0.14.2 | 同 0.14.2 |

### 结果（2026-11-28，Linux）
- 第一次跑新测试挂了一项：挪到别的父控件时又调了一次 setVisible(false)，是 Qt 的 setParent 通过 hide() 调的（见 CHANGES）；改了 removeChildComponent。测试自己也有个错（父控件在子控件之后声明，先析构了栈上的子控件），改了。
- 单独编：8、12、7 全过。Vital 1.0.6.27 里编：见 Vital 的 TESTS。

## 0.14.2

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| T3 | cowkit_gui_tests **在 Vital 里编的那份**（Linux -ffast-math、Windows /fp:fast）和单独编的那份 | 两份都是 12 个 "0 failed" |

以后每版：CowKit 的三个测试程序在单独编的和 Vital 里编的两份上都跑。

### 结果（2026-11-28，Linux）
- 单独编：8、12、7 全过。Vital 1.0.6.25 里编（-ffast-math）：8、12、7 全过（0.14.1 那份是 11 过 1 挂："inf" 读成最大有限数）。D6（和 JUCE 对照数字字符串）重跑：1200 万项 0 处不同。

## 0.14.1

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| U1 | cowkit_ui_tests 在 Windows 上：NativeWindowVisibilityTest 的两个 Windows 测试真的跑了（窗口建出来；藏、最小化、被盖、分层、出屏幕） | 7 个 "0 failed" |
| T3 | cowkit_gui_tests 在 Windows 上：GraphicsFunctionsTest 不再挂 | 12 个 "0 failed" |
| 其余 | T1、Linux 上三个测试程序 | 同 0.14.0 |

### 0.14.0 在 Windows 上的结果（Vital 1.0.6.22 的日志，2026-11-28，MSVC，Qt 6.12.0）
- cowkit_tests 8 个类全过（Release、Debug）。
- cowkit_gui_tests：11 个类过，GraphicsFunctionsTest 挂 2 项（roundedRectanglePath、ellipses：float 舍入，测试写得太严，见 CHANGES 0.14.1）。新的 StringFunctionsTest、ComponentHierarchyTest、SliderTest 在 Windows 上全过（_strtod_l 好用）。
- cowkit_ui_tests：6 个类过，NativeWindowVisibilityTest 挂 2 项（窗口建不出来：测试的 initTestCase 没被调用，见 CHANGES 0.14.1）。
- 编译：0 警告 0 错误。

### 结果（2026-11-28，Linux）
- cowkit_tests 8、cowkit_gui_tests 12、cowkit_ui_tests 7 全过；MinGW 只查语法改了的两个测试文件 0 错误 0 警告。Windows：待测。

## 0.14.0

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| T3 | `cowkit_gui_tests` 12 个测试类（新 StringFunctionsTest、ComponentHierarchyTest；SliderTest 新 2 项、改 1 项；GraphicsFunctionsTest 新 1 项） | 12 个 "0 failed" |
| D2 | Slider 和 JUCE 6.0.5 对照重跑（鼠标改成 JUCE 的回调、双击在松开之后、getValueFromText 改用 getDoubleValue；对照程序里双击照 JUCE 按下、松开、双击的顺序） | 0 处不同 |
| D5 | Slider::paint 调 look-and-feel 的参数和 JUCE 的对照：10 万次随机样式、范围、值、大小、旋转角 | 0 处不同 |
| D6 | String(double)、String(double, n)、String(float)、getDoubleValue 和 JUCE 对照：300 万组随机数（各种大小、整数、float、随机位）和随机文字（数字、空格、单位、% 、nan / inf、超长数字） | 0 处不同 |
| D7 | fillEllipse、drawEllipse 和 JUCE 的软件渲染器对照：2 万个随机椭圆 / 正圆、线宽，64 × 64 | 记录最大差和比例 |
| B1 | Windows 编译（新文件） | 0 错误 0 警告 |
| 其余 | T1、T2、U1 重测；qt_namespace_check | 8 / 7；全过 |

### 结果（2026-11-28，Linux，Qt 6.12.0）
- cowkit_tests 8、cowkit_gui_tests 12、cowkit_ui_tests 7 全过；0 警告；qt_namespace_check 62 个文件全过（反面对照报出）；MinGW 只查语法（Windows 头文件）新文件和改了的文件 0 错误 0 警告。
- D2：659,984 项 0 处不同。D5：10 万次 0 处不同。`--negative` 都报出。
- D6：1200 万项 0 处不同。第一次 23 万处不同，都是超过 48 个字符的定点数——JUCE 截在 48 个字符，照做以后 0 处；`--negative` 报出。
- D7：8192 万个像素，差 > 8 的 0.31%，最大 255；正圆描边和别的椭圆描边多（一个椭圆十几到二十几个像素），填充少（一个约 6 个）。看过单个：差都在边缘上一像素、10 左右，是两边光栅化不同（JUCE 的边表和 Qt 的扫描），点是 JUCE 的。最大差在线宽比半径还大、内圈自己折过去的时候（同 0.13.0 的 drawRoundedRectangle）。Vital 的旋钮阴影里用它：换成 JUCE 的椭圆以后，Vital 那边的差 > 8 从 0.15% 降到 0.04%（Vital TESTS 1.0.6.22 D1）。
- Windows：待测。

## 0.13.0

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| T3 | `cowkit_gui_tests` 10 个测试类（新 GraphicsFunctionsTest：addRoundedRectangle 的点、填和描、1 像素宽的 drawRect 只填一次、边框里面是空的、浮点矩形半个像素、withAlpha、"总在最上"的顺序和 addChildComponent 的显示） | 10 个 "0 failed" |
| D1 | 和 JUCE 6.0.5 的软件渲染器对照（不随包发）：fillRoundedRectangle、drawRoundedRectangle、drawRect、fillRect(float)、线性 / 径向渐变（Qt 的 QLinearGradient / QRadialGradient，看 JUCE 的 ColourGradient 能不能直接换）、withAlpha、DropShadow；各 3000 种随机位置、大小、圆角、线宽、颜色，96 × 64 的图逐像素比 | 平滑边缘处的小差可以接受（两边光栅化算法不同），记录最大差和比例；withAlpha 0 处不同 |
| B1 | Windows 编译（新文件） | 0 错误 0 警告 |
| 其余 | T1、T2、U1 重测 | 8 / 7 |

### 结果（2026-11-28，Linux，Qt 6.12.0）
- cowkit_tests 8、cowkit_gui_tests 10、cowkit_ui_tests 7 全过；0 警告；qt_namespace_check 全过；MinGW 只查语法新文件 0 错误 0 警告。
- D1（每种 1843 万个像素，差是 0–255 一个通道里最大的那个）：

| 函数 | 最大差 | 平均差 | 差 > 2 | 差 > 8 |
|---|---|---|---|---|
| fillRoundedRectangle | 33 | 0.070 | 0.25% | 0.018% |
| drawRoundedRectangle | 254 | 0.138 | 0.76% | 0.23% |
| drawRect | 7 | 0.041 | 0.21% | 0 |
| fillRect(float) | 4 | 0.058 | 0 | 0 |
| 线性渐变 | 149 | 0.96 | 1.98% | 0.065% |
| 径向渐变 | 124 | 0.82 | 0.24% | 0.001% |
| withAlpha | 0 | 0 | 0 | 0 |
| DropShadow::drawForPath | 12 | 0.20 | 0.15% | 0 |

  - 对照查出来、改了的：drawRect 两条边相接处差到 75（分开填叠了两次）→ 一次填，降到 7；圆角差到 57（Qt 拆曲线比 JUCE 细）→ 照 JUCE 拆，降到 33，差 > 8 的从 0.149% 降到 0.018%；QPainter 填负大小的矩形（Vital 的 SynthSection 对照时查出，见 Vital TESTS 1.0.6.21）→ fillRect 不画。
  - 剩下的：drawRoundedRectangle 的 254 都在线比圆角还粗、内圈自己折过去的时候（JUCE 的描边在里面留缺口，Qt 填实）或者宽 / 高是 0 的时候；线宽 1 时最大 178 也是这种。Vital 描边几乎都是 1 像素、框比圆角大。渐变的大差在两点挨得很近、颜色一像素就变完的地方；没换成 Qt 的 ComponentInterpolation——试过，平均差从 0.96 变成 4.4，Qt 默认的插值和 JUCE 的近。
  - `--negative` 报出（fillRoundedRectangle 最大差 33 → 64）。
- Windows：待测。

## 0.12.0

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| T3 | `cowkit_gui_tests` 9 个测试类（新的 ButtonTest：松开时点并切换、拖出去取消再拖回来、按下就触发和右键、第二个鼠标键不算、setToggleState 的消息顺序、单选组、回调里删按钮、triggerClick 和回车键、禁用、自动连发、两个颜色函数；ListenerListTest：顺序、调的时候增删、bail-out、ModifierKeys、findParentComponentOfClass 和 BailOutChecker；SliderTest 重测：监听者的顺序改了） | 9 个 "0 failed" |
| D1 | 和 JUCE 6.0.5 对照（不随包发，链接 JUCE）：Button（3 个 ToggleButton 放在一个父组件里，随机的进入、离开、左右键按下、拖、松开、setToggleState、setClickingTogglesState、setTriggeredOnMouseDown、单选组、禁用、隐藏、点击消息、setState；每一步比所有的消息和每个按钮的开关、状态、isOver、isDown；三分之一的序列里监听者在回调里删掉另一个监听者）；ListenerList（随机名单，监听者在回调里删别的、加别的、删自己）；interpolatedWith、withMultipliedAlpha（随机颜色和比例）；Slider 重跑 | 0 处不同；`--negative` 时各有不同 |
| B1 | Windows 编译（新文件） | 0 错误 0 警告 |
| 其余 | T1、T2、U1（重测） | 8 / 7 |

### 结果（2026-11-28，Linux，Qt 6.12.0）
- cowkit_tests 8 个、cowkit_gui_tests 9 个、cowkit_ui_tests 7 个全过（xcb 平台下的 cowkit_ui_tests 也过）；0 警告；qt_namespace_check 55 个文件全过；MinGW 只查语法（Windows 的头文件）新文件 0 错误 0 警告。
- D1：Button 20,000 个序列、480 万项 0 处不同；ListenerList 20 万个名单 0 处不同；颜色 200 万对、400 万项 0 处不同；Slider 重跑 66 万项 0 处不同。`--negative`（故意改一处）三部分都报出不同。
  - 对照时查出来、照 JUCE 改了的：监听者的顺序（Slider 也改了，见 CHANGES）；JUCE 迭代器在回调里删了前面的监听者时会再调一次当前这个（ListenerList 照抄）；三参数 setToggleState 在 JUCE 里是 private（改成 private）。
  - 对照程序本身要注意的两处（不是两边不同）：JUCE 的 isMouseOver 问的是真的鼠标，对照程序直接调 mouseEnter，鼠标其实不在按钮上，所以 Qt 那边送完进入事件把 underMouse 去掉，两边在 setVisible、setEnabled 之后的更新里才一致；禁用或隐藏的按钮 Qt 不会把鼠标事件交给它（JUCE 也不会），对照程序不往它们身上送鼠标事件。
- Windows：待测。

## 0.11.0

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| U1 | Windows：cowkit_ui_tests 7 个测试类（新的 NativeWindowVisibilityTest：Win32 自己建的窗口，测的时候屏幕上会闪几个小窗口） | 7 个 "0 failed" |
| U2 | Linux：xcb 平台下跑 cowkit_ui_tests（`QT_QPA_PLATFORM=xcb`，x11HiddenParent） | 7 个 "0 failed" |
| B1 | Windows 编译（新文件、链接 dwmapi） | 0 错误 0 警告 |
| 其余 | T1、T2、T3（重测） | 8 / 7 |

### 实际测过的（Linux，2026-11-28，GCC 13.3，Qt 6.12.0（conda-forge））
- U2：offscreen 下 7 个类全过（Windows / X11 那几项跳过）；xcb（Xvfb）下 7 个类全过，x11HiddenParent 过（外层藏了就否，显示回来就是）。
- B1（代替）：Windows 那段用 MinGW-w64 13.2 加 Qt 的头文件只查语法（-Wall -Wextra）：库文件和测试文件都 0 错误 0 警告。第一次查出测试里的变量名 `far`——windows.h 里是宏，MSVC 上也会编不过——改成 off_screen_x。想在 Wine 里真跑 Win32 那几项，这台机器的 Wine 9.0 连 hello world 都起不来，没跑成：Windows 那几项要 Forrest 的 Windows 测。
- T1–T3：8 / 7 / 7 全过（ui 多了一个类）。Release 0 警告。

---

## 0.10.2

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| T3 | Windows：`cowkit_gui_tests` 7 个测试类（GlyphArrangementTest 这次有字体） | 7 个 "0 failed"；没有 "Cannot find font directory" |
| T1、T2 | 另两个测试程序（重测） | 8 / 6 |

### 实际测过的（Linux，2026-11-27）
- Linux 上这段不编（只在 Windows 上）；用一小段同样写法的程序在 Linux 上编过、跑过（WINDIR 设成 C:\Windows 时 QT_QPA_FONTDIR 是 C:\Windows\Fonts）。三个测试程序 8 / 7 / 6 全过。

### Windows 上 0.10.1 的结果（Vital 1.0.6.17，Forrest，2026-11-27 20:02）
- cowkit_tests 8 个、cowkit_ui_tests 6 个全过；cowkit_gui_tests 6 个过，GlyphArrangementTest 挂 7 项（没有字体，见 0.10.2）。

---

## 0.10.1

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| B1 | Windows 编译（只改了 GlyphArrangement_qt.h 一行） | 0 错误，0 警告 |
| N1 | 新：`qt_namespace_check.py`（Linux） | 全过；`--negative` 抓到；拿 0.10.0 跑要挂 |
| B3 | 在 Vital 的 build-vst3 里（静态 Qt，命名空间 VitalQt）编得过 | Vital 1.0.6.16 第 4 步 0 错误 |
| T1–T3 | 三个测试程序（重测） | 8 / 6 / 7 都 "0 failed" |

### 实际测过的（Linux，2026-11-27，GCC 13.3，Qt 6.12.0（conda-forge））
- B1（Linux）：Release 0 警告 0 错误。T1–T3：8 / 6 / 7 全过。
- N1：0.10.1 49 个文件全过，`--negative` 抓到；0.10.0 挂 2 个（GlyphArrangement_qt.cpp、glyph_arrangement_test.cpp），错误和 Windows 上的一样。
- B3（Linux 上的代替）：Vital 1.0.6.16 的 qt_namespace_check 206 个文件全过。Windows 待测。

---

## 0.10.0

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| B1 | Windows 编译（新文件 Slider_qt.cpp；用了 std::from_chars 读浮点数，VS 2019 16.4 起有） | 0 错误，0 警告 |
| T1 | `cowkit_tests` 8 个、`cowkit_ui_tests` 6 个（重测，没改） | 都 "0 failed" |
| T3 | `cowkit_gui_tests` 7 个测试类（多了 SliderTest：默认值、范围和对齐、skew、通知（同步、稍后合成一次、监听者、on 函数）、回调里删监听者和删滑块、拖动和拖动开始 / 结束、没显示时也按大小排布局、双击和 Alt 点击、滚轮、文字、roundToInt） | 7 个 "0 failed" |
| D1 | 和 JUCE 6.0.5 的 Slider 对照：随机样式（8 种）、文字框位置和大小、控件大小、范围、步长、skew、旋转角度、灵敏度、吸附、速度模式和参数、双击值和单击修饰键、滚轮开关；随机的按下 / 拖动 / 松开（带修饰键、半像素、拖到控件外）、双击、滚轮（横竖、反向、同一时刻重复）；每一步比值（完全相同）、valueChanged 和拖动开始 / 结束的次数；再比文字和值互转（包括乱写的文字、很长的数字）、比例换算、位置 | 只在 Linux：0 处不同；反面对照报出 |

### 实际测过的（Linux，2026-11-27，GCC 13.3 / Clang 18，Qt 6.12.0（conda-forge）和 Ubuntu 的 Qt 6.4.2）
- B1（Linux）：Qt 6.12 Release、Debug，Qt 6.4 单独编都 0 警告；clang 严格（`-Wall -Wextra -Wshorten-64-to-32 -Wfloat-conversion -Wimplicit-int-float-conversion -Wsign-compare -Wshadow`）看 Slider_qt.cpp、slider_test.cpp（和 0.9.0 的 LookAndFeel 两个文件）：0 条。
- T1：8 / 6 全过。T3：7 个测试类全过（Qt 6.12 Release、Debug，Qt 6.4）。
- D1（对照程序要 JUCE，不进包）：20,000 个随机滑块，167,623 次拖动、24,035 次双击、48,342 次滚轮、40 万轮文字和比例：**3,291,927 项，0 处不同**。反面对照（每次拖动第一步的值加 1e-9）：16,832 次拖动全部报出。
  - 一路查出来、改了的（第一次 144,934 处不同）：没显示的控件收不到 resize 事件，布局是旧的（改成用到时按大小重排）；JUCE 新建滑块时按 0 × 0 排过一次，旋转样式的滑块区一直是长 0（影响速度模式）；带可编辑文字框的 bar 推子，点击不算拖动；拖动的算术 JUCE 用 float；JUCE 的 jlimit 让 NaN 过去（JUCE 自己在高度不够的竖推子上会算出 NaN，这里也一样）；Rectangle::reduce 限大小不限位置。
- 写测试时自己想错的：一项用了正好在中间的 3.25（四舍五入到 1 位小数时，各家 C 库对正中间的数可以不一样；JUCE 在同一平台上用同一个库，所以行为还是一致），换成 3.26。

## 0.9.0

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| B1 | Windows 编译（新文件 LookAndFeel_qt.cpp；改了 ComponentColours_qt.cpp） | 0 错误，0 警告 |
| T1 | `cowkit_tests` 8 个、`cowkit_ui_tests` 6 个（重测，没改） | 都 "0 failed" |
| T3 | `cowkit_gui_tests` 6 个测试类（多了 LookAndFeelTest：颜色表、哪个适用、删掉的不跟、默认的、改变时的事件、findColour 遇到 look-and-feel；ComponentColoursTest 重测） | 6 个 "0 failed" |
| D1 | 和 JUCE 6.0.5 对照：随机控件树上随机设颜色、删颜色、设 look-and-feel（或去掉）、给 look-and-feel 和默认 look-and-feel 设颜色，每步比 findColour（继承 / 不继承）、getLookAndFeel、每个控件收到 lookAndFeelChanged 的次数 | 只在 Linux：0 处不同；反面对照报出 |

### 实际测过的（Linux，2026-11-27，GCC 13.3，Qt 6.12.0（conda-forge）；对照程序用 Ubuntu 的 Qt 6.4.2）
- B1（Linux）：单独编 0 警告；在 Vital 1.0.6.14 里 0 警告。
- T1：8 / 6 个全过。T3：6 个测试类全过（LookAndFeel 6 个测试函数，QtTest 计数 8；ComponentColours 照旧全过）。
- D1（对照程序要 JUCE，不进包）：300 轮，每轮 12 个控件的随机树、3 个 look-and-feel、400 步：**1,680,000 项，0 处不同**。反面对照（设 look-and-feel 那步的结果改一位）：19,618 处报出。

## 0.8.0

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| B1 | Windows 编译（新文件 VST3WrapperState.cpp、WidgetTreeInput_qt.cpp；后者要 Qt 的私有头文件，Qt 安装器装的有） | 0 错误，0 警告；CMake 输出里**没有** "WidgetTreeInputQt left out" |
| T1 | `cowkit_tests` 8 个测试类（多了 VST3WrapperStateTest：哈希、参数 ID、最高位、类 ID、MIDI 小函数、存档的布局、存了再读、私有数据、.vstpreset、不是 VST 2 的数据） | 8 个 "0 failed" |
| T2 | `cowkit_ui_tests` 6 个测试类（多了 WidgetTreeInputTest：控件树不上屏、按下的控件收拖动、进入离开的顺序和 mouseTracking、往父控件传和禁用、滚轮、点击焦点和按键、提示文字、光标、拖放、拖动中删控件） | 6 个 "0 failed" |
| T3 | `cowkit_gui_tests` 5 个测试类（重测，没改） | 5 个 "0 failed" |
| D1 | VST3WrapperState 和 Vital 1.0.6.12 synth_plugin.cpp 里原来的代码对照（随机状态、损坏的数据、随机字节、.vstpreset） | 只在 Linux：0 处不同；反面对照报出 |
| Q1 | 没有私有头文件的 Qt：cowkit_ui 照样编，少 WidgetTreeInputQt | 只在 Linux（Ubuntu 的 Qt 6.4） |
| N1 | 反面对照：WidgetTreeInputQt 拖动时不交给按下的控件；存档里私有数据标识放到前面；参数 ID 不清最高位 | 对应的测试报 FAIL |

### 实际测过的（Linux，2026-11-27，GCC 13.3 / Clang 18；Qt 6.12.0（conda-forge）和 Ubuntu 的 Qt 6.4.2）
- B1（Linux）：Qt 6.12 Release、Debug，Qt 6.4 Release，单独编都 0 警告；在 Vital 1.0.6.13 里 0 警告。clang 加 `-Wall -Wextra -Wshorten-64-to-32 -Wfloat-conversion -Wimplicit-int-float-conversion -Wsign-compare -Wshadow` 看四个新文件（两个实现、两个测试）：0 条。
- T1：8 个全过（VST3WrapperState 10 个测试函数，QtTest 计数 12）。T2：Qt 6.12 上 6 个全过（offscreen 跑三遍，在 Xvfb 上用 xcb 再跑两遍）。T3：5 个全过。
- D1（对照程序不进包）：参数 ID 20 万个序号、MIDI 小函数 36 万次、类 ID、2 万个随机状态存档逐字节比、每个再做 6 种读法（原样、截短、改坏几个字节、随机字节、改坏 bank 的大小、改坏 VstW 的大小）、2 万个随机 .vstpreset：**720,006 种情况，0 处不同**。反面对照（bank 的大小不和数据长度取小）：10,446 处报出。
- Q1：Ubuntu 的 Qt 6.4.2 有 Qt6::WidgetsPrivate 这个目标、但没有头文件。第一次直接 find_package 就配置失败（会连累所有用 cowkit_ui 的项目），改成按 Qt 装头文件的地方找头文件（CHANGES 0.8.0）；之后 cowkit_ui 照样编、少这个类，cowkit_ui_tests 5 个全过（没有 WidgetTreeInputTest）。
- N1：拖动那项报 FAIL（pressedWidgetGetsTheDrag）；存档那项 stateLayout、roundTrip、vstPresetFile 报 FAIL；参数 ID 的最高位起初查不出来（序号 0–2999 的哈希到不了最高位），加了 parameterIdsTopBit（长名字、大序号）以后报出。
- 写测试时自己想错、查出来的：一处用两个临时字符串的迭代器建字符串（测试崩溃）；提示文字那项在 offscreen 平台上没过——平台在窗口显示后补发一个 Enter，在测试的鼠标移动之后才处理，把"鼠标下的控件"改回了控件树本身。测试里先把显示窗口带来的事件处理完（等 50 毫秒）再开始。

## 0.7.0

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| B1 | Windows 编译（新文件 GlyphArrangement_qt.cpp） | 0 错误，0 警告 |
| T1 | `cowkit_tests` 7 个测试类（重测，没改） | 7 个 "0 failed" |
| T2 | `cowkit_ui_tests` 5 个测试类（重测，没改） | 5 个 "0 failed" |
| T3 | `cowkit_gui_tests` 5 个测试类（多了 GlyphArrangementTest，11 个测试函数：字号来回、一行字、切掉加省略号、压缩、压不下加省略号、拆行、对齐、换行符、缺字的后备、画在框里、空的不画） | 5 个 "0 failed" |
| T4 | Windows 上 GlyphArrangementTest 的"缺字的后备"那项：Segoe UI 没有中文，应该找到微软雅黑之类 | PASS（不是 SKIP） |
| D1 | 和 JUCE 6.0.5 的 GlyphArrangement 对照：同一个字体文件、同样的字号（JUCE 的 height = Qt 这边的 ascent + descent）、同样的文字和框，比每个字形的字、左右、基线 | 只在 Linux：0 处不同（差 ≤ 0.02 像素）；反面对照报出 |

### 实际测过的（Linux，2026-11-27，GCC 13.3 / Clang 18，Qt 6.4.2）
- B1（Linux）：单独编 0 警告；在 Vital 1.0.6.10 里（`-ffast-math`、Release、Debug）0 警告；clang 加 `-Wextra -Wshorten-64-to-32 -Wfloat-conversion -Wimplicit-int-float-conversion` 0 条。
- T1：7 个全过。T2：5 个全过。T3：5 个测试类全过（GlyphArrangement 11 个测试函数，QtTest 计数 13；缺字后备那项在这台机器上找到了别的字体，没有 SKIP）。
- D1（对照程序要 JUCE，不进包）：Lato Regular、Montserrat Regular（Vital 原来的字体）、DejaVu Sans 三个字体，每个 4000 轮随机：字号 7–40、1–9 个词（有双空格、连字符、首尾空格、换行符、超长的词）、框宽是文字宽的 0.1–1.6 倍、框高是字高的 0.8–6 倍、12 种对齐、最多 0–6 行、最小横向缩放 0 / 0.5 / 0.85 / 1；每轮比 addFittedText、drawText（切掉，有没有省略号）、addJustifiedText 三种。**36,000 种情况、853,414 个字形，0 处不同，位置最大差 0.0011 像素**（float 的舍入）。
  - 第一次 30,227 处不同（字形顺序都对，位置差 0.02–0.8 像素，越长越多）：QRawFont 的字宽是 1/64 像素一格的。改成在一像素一个字体单位的大小上量（CHANGES 0.7.0），之后 0 处不同。
  - 反面对照（第一个字形挪 0.05 像素）：35,821 种报出（剩下的是没有字形的空文字）。

## 0.6.0

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| B1 | Windows 编译（新文件 ColourFunctions_qt.cpp） | 0 错误，0 警告 |
| T1 | `cowkit_tests` 7 个测试类（重测，没改） | 7 个 "0 failed" |
| T2 | `cowkit_ui_tests` 5 个测试类（重测，没改） | 5 个 "0 failed" |
| T3 | `cowkit_gui_tests` 4 个测试类（多了 ColourFunctionsTest） | 4 个 "0 failed" |
| D1 | overlaidWith 和 JUCE 6.0.5 的 Colour::overlaidWith 对照 | 只在 Linux：0 处不同；反面对照报出 |

### 实际测过的（Linux，2026-11-27，GCC 13.3，Qt 6.4.2）
- B1（Linux）：单独编 0 警告；在 Vital 1.0.6.08 里（`-ffast-math`、Release、Debug）0 警告。
- T1：7 个全过。T2：5 个全过。T3：4 个测试类全过（ColourFunctions 4 个测试函数，QtTest 计数 6）。
- D1：和 JUCE 6.0.5 的 Colour 对照：dest、src 的 alpha 各取 0–255 全部 256 × 256 种，颜色各取随机值，再加 100 万对完全随机的颜色，共 **2,048,576 项，0 处不同**（ARGB 每一位都一样）。反面对照（把 `>> 8` 换成 / 255）：每一项都报出。
- 写测试时自己想错的：一个预期值写成了 0xbf，JUCE 算出来是 192（0xc0），改测试不改实现。


## 0.5.0

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| B1 | Windows 编译（cowkit_gui 第一次在 MSVC 上编） | 0 错误，0 警告 |
| T1 | `cowkit_tests` 7 个测试类（重测，核心没改） | 7 个 "0 failed" |
| T2 | `cowkit_ui_tests` 5 个测试类（重测，没改） | 5 个 "0 failed" |
| T3 | `cowkit_gui_tests` 3 个测试类 | 3 个 "0 failed" |
| D1 | cowkit_gui 和 JUCE 6.0.5 对照（路径函数逐点、箭头描边和 Vital 的 19 个 SVG 图标的边界和栅格、颜色查找） | 只在 Linux：0 处不同；反面对照每一类都报出 |
| W1 | Windows 上字体、图标、颜色在 Vital 的界面里看 | 等 Vital 有界面；**还没测** |

### 实际测过的（Linux，2026-11-27，GCC 13.3 / Clang 18，Qt 6.4.2）
- B1（Linux）：单独编、在 Vital 里（`-ffast-math`、Release、Debug）都 0 警告；clang 加 `-Wextra -Wshorten-64-to-32 -Wfloat-conversion` 也是 0（为了 MSVC 的 C4244：字符串里的位置一律用 qsizetype；NaN / 无穷的判断在 fast-math 下靠不住，改成范围判断）。
- T1：7 个全过。T2：5 个全过。T3：3 个测试类、27 个测试函数全过（QtTest 计数 PathFunctions 13、Drawable 13、ComponentColours 7）。
- D1：和 JUCE 6.0.5（juce_core、juce_events、juce_data_structures、juce_graphics、juce_gui_basics，在 Linux 上不开窗口编、跑）对照，**552,992 项，0 处不同**：
  - addLineSegment 7 万次（含零长度和零宽度）、addCentredArc 8 万次（正反两个方向、旋转、接在已有路径后面）、addPieSegment 8 万次（整圈、带内圈）、addStar 8 万次：每一个点和 JUCE 一样（最大差 0），边界在 JUCE 自己的 float 舍入以内（JUCE 存 x 和宽，右边、下边是再算一次的）。零长度线段：边界一样（差 1e-6 以内）。
  - getTransformToScaleToFit 4 万次（9 种对齐、保持和不保持比例、空区域）。
  - createStrokeWithArrowheads 3000 条随机折线（4 种端头 / 拐角组合、两头的箭头随机），两边各画进 256×256 比较：JUCE 填了的像素没有一个缺（边缘抗锯齿以外），边缘不同最多 1.63%。另外分开记：57 条箭头比所在线段长（JUCE 折回、裂缝，不比），6 条 JUCE 的描边有小洞而 Qt 的没有。
  - Vital 的 19 个 SVG 图标：边界一样（描边的图标在 0.05% 以内：JUCE 的描边是折线），512×512 栅格每个都在边缘差 0.9% 以内；vital_ring / vital_v 有 33 个像素差得多，都是沿曲线描边的单个边缘像素（看过图，形状一样）。
  - 控件颜色：200 轮随机的 12 个控件的树，每轮 500 次随机设、删、找（继承和不继承），20 万项。
  - 反面对照（每类各故意改错一点：点挪 0.001、边界加 0.01、变换平移 0.01、填充规则改奇偶、颜色翻一位）：525,892 处不同，每一类都报出。
- 测试中查出、改了实现的：①箭头用 QPainterPath::united 合并时圆角变成几段折线、箭头底边和线头重合时整条线丢失——改成不做布尔运算；②vital_word.svg 用孤立的 M 标方框，Qt 丢了，边界差一截（896 对 935.96）——加了孤立点的细条。
- 写测试时自己想错的（改测试不改实现）：两个边界预期没考虑圆弧是折线；一个箭头测试点其实在三角外；JUCE 边界的右边、下边自己有 float 舍入。

## 0.4.0

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| B1 | Windows 编译（默认 + `COWKIT_WIN11=ON`，重测 0.3.0 的 B1） | 0 错误，0 警告 |
| T1 | `cowkit_tests` 7 个测试类（MidiMessage 多 2 个） | 7 个 "0 failed" |
| T2 | `cowkit_ui_tests` 5 个测试类（重测，头文件改了前置声明） | 5 个 "0 failed" |
| D1 | 新函数和通道号和 JUCE 6.0.5 对照 | 只在 Linux：0 处不同 |
| D2 | consed_diff（重测） | 只在 Linux：0 处不同 |
| N1 | Qt 编在命名空间里时 cowkit_ui 编得过 | 等 Vital 的静态 Qt（VitalQt）用到 cowkit_ui 时；**还没测**（Vital 现在不编 cowkit_ui） |

### 实际测过的（Linux，2026-11-27，GCC 13.3 / Clang 18，Qt 6.4.2）
- B1（Linux）：Release、Debug、clang 都 0 警告。
- T1：7 个测试类全过（MidiMessage 14 = 12 + 新加 2 个）。T2：5 个全过。
- D1：和 JUCE 6.0.5 对照 **662,352 项，0 处不同**：通道 -3 到 20 × 数值 -2 到 300 × 12 种第二个值的 controllerEvent、aftertouchChange；同样范围的 channelPressureChange、noteOn / noteOff（5 种力度）、两参数的 noteOff；pitchWheel 位置 -5 到 16683。反面对照：把通道号改回 0.3.0 的 `& 0x0f`，报 220,784 处不同。
- D2：71,903 项 0 处不同（和 0.3.0 一样）。
- 每个 cowkit_ui 头文件单独 include 编译：除 rhiHdr_qt.h 外都过。rhiHdr_qt.h 单独 include 时在 Qt 6.4 上报 `QPointer<QWidget>` 赋值的错（QWidget 只有前置声明）——这是 Consed 原来就有的写法（改前改后一样），.cpp 里先 include 了 QWidget；它只在 Qt 6.7 以上编，Consed 用 Qt 6.12 编过。

## 0.3.0

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| B1 | Windows 编译（默认 + `COWKIT_WIN11=ON`），包括只在 Windows 编得了的 rhiHdr_qt.cpp（Qt 6.7 以上的 QRhi）和 win11_qt.cpp | 0 错误，0 警告；日志里两个文件都编了 |
| T1 | `cowkit_tests` 7 个测试类（重测核心，0.3.0 没改它） | 7 个 "0 failed" |
| T2 | `cowkit_ui_tests` 5 个测试类 | 5 个 "0 failed" |
| T3 | 测试没写注册表（Windows）：`reg query HKCU\Software\CowKitTest`、`ThemeTest`、`CornerTest`、`CowcatBlueTest`、`A`、`B` 都找不到 | 全部找不到 |
| D1 | 和 Consed 原文件对照（consed_diff + 反面对照） | 只在 Linux：0 处不同；反面对照每一类都报出不同 |
| C1 | 核心单独编（`-DCOWKIT_UI=OFF`），Vital 1.0.6.04 用 0.3.0 的核心重编 | 编得过，不要 Qt Widgets |
| L1 | 换用猫包的程序里实际看：Glass 切换、菜单圆角、HDR 角、性能显示、Windows 11 边框 | 等 Consed 或 Nestopia 换用 cowkit_ui 时做，**还没测** |

### 实际测过的（Linux，2026-11-27，GCC 13.3 / Clang 18，Qt 6.4.2）
- B1（Linux）：Release、Debug、clang 三种 `-Wall -Wextra` 都 0 警告。rhiHdr_qt.cpp 和 win11_qt.cpp 在这台机器上编不了（Qt 6.4 没有 `rhi/qrhi.h` 和 `Qt::ColorScheme`，也没有 MinGW），**只在 Windows 编得了，还没编过**；这两个文件的改动逐行对过 diff（只有第 3–10 条里的改动）。
- T1：7 个测试类全过。
- T2：5 个测试类、26 个测试函数全过（QtTest 计数 UiSettings 6、UiTheme 7、CowcatBlue 5、CornerSwitch 11、PerfOverlay 7）。三种编译都过。
- D1：**71,903 项对照，0 处不同**。Consed 的 UiTheme_qt、rhiCornerSwitch_qt、rhiPerfOverlay_qt 原文件和 CowKit 的编进同一个程序，CowKit 设成 Consed 的配置：
  - 主题：Glass 菜单样式表；启动的日志行；Glass 和 Classic 时整个程序的样式表、调色板（每组每个颜色）、样式、存下来的值、字体钩子调用次数；一边写的设置另一边读出来一样；`CONSED_UI_THEME` 6 种值。
  - 三角：cornerImage 7,680 张图逐像素（8 种腿长 × 两个角 × 5 种颜色 × 4 种悬停 × 6 种扫光 × 有无阴影，Classic 和 Glass 各一遍）；nShadowPad、dEase、mix、bInCorner（两个角各 4,761 个点）；阴影、图形 API、垂直同步的设置互相读；`CONSED_RHI_AA` 7 种值、`CONSED_RHI_VSYNC`。
  - 性能显示：`CONSED_RHI_OVERLAY`；nCornerAreaHeight 5 种字号 × 3 种行数；3 种区域大小 × HDR 开关的第一张图和浮窗图逐像素，三角和显示区域的点击判断。
  - 反面对照（CowKit 给别的组织名、变量前缀、日志前缀，再把一种腿长的悬停加 0.01）：743 处不同，每一类都报出来（环境变量 5 类 10 处、设置 6 类、日志 1、cornerImage 720、性能显示的图 6）。
- C1：`-DCOWKIT_UI=OFF` 只编核心和 cowkit_tests，不找 Qt Widgets。Vital 重编放到 Vital 下一版。
- 测完 `~/.config` 里没有多出任何东西（测试的设置都在临时文件夹）。
- 写测试时自己想错、改的是测试不是实现：①设了样式表以后 `QApplication::style()` 是 Qt 包的一层 QStyleSheetStyle，名字是空的，不能用名字查 Fusion；②bInCorner 有 1 像素的余量，(1, 99) 对右上角的判断也算在里面。
- 测试时发现、改了实现的两件事：①include guard 原样搬过来会和 Consed 自己的那份撞，改名了；②Windows 上 `QSettings( 组织, 程序 )` 一定写注册表，测试会写进注册表、对照程序会改掉你真正的 Consed 设置——给 UiSettings 加了 `format`，测试全用临时文件夹的 ini；consed_diff 只在 Linux 编。

## 0.2.0

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| B1 | Windows 编译 | 0 错误，0 警告 |
| T1 | 7 个测试类（重测 0.1.0 的 5 个） | 7 个 "0 failed" |
| D1 | compareNatural 和 JUCE 逐项对照；0.1.0 的 MIDI 对照重跑 | 只在 Linux：0 处不同 |

### 实际测过的（Linux，2026-11-27）
- B1（Linux）：`-Wall -Wextra` 0 警告；GCC `-Wconversion -Wsign-conversion`、clang `-Wshorten-64-to-32` 0 警告；在 Vital 里（`-ffast-math`、Debug）也是 0 警告。
- T1：7 个测试类、55 个测试函数全过（QtTest 计数 MidiMessage 12、MidiBuffer 9、MidiKeyboardState 10、MidiRPNDetector 10、MPEZoneLayout 11、AudioBuffer 8、NaturalStringCompare 9）。Release、Debug 都过。
- D1：compareNatural 600 万次比较（字母、数字、空格、制表符、标点、é、中文，区分和不区分大小写）0 处不同；反面对照（把"字母数字排在标点后"写反）报出 204 万处不同。MIDI 对照重跑 3 亿 2339 万次 0 处不同。
- 写测试时有两条预期是我自己想错了（"v0.10" 对 "v0.9"、"a b" 对 "ab"），拿 JUCE 本身跑了一遍才改对：以 0 开头的一串数字才逐位比；有空格的一边排在前面。实现本身没改。

## 0.1.0

### 要测的
| 编号 | 测什么 | 通过标准 |
|---|---|---|
| B1 | Windows（MSVC `/W3`）编译 | 0 错误，0 警告 |
| T1 | `cowkit_tests` 5 个测试类 | 5 个 "Totals: N passed, 0 failed" |
| D1 | 和 JUCE 6.0.5 逐项对照 | 只在 Linux 做（要编 JUCE，JUCE 是 GPL，对照程序不放进这个 MIT 包）：0 处不同 |

### 实际测过的（Linux，2026-11-27，GCC 13.3 / Clang 18，Qt 6.4.2）
- B1（Linux）：`-Wall -Wextra` 0 警告；另外 GCC `-Wconversion -Wsign-conversion -Wshadow`、clang `-Wconversion -Wshorten-64-to-32`（模拟 MSVC C4244 / C4267）0 警告。
- T1：5 个测试类、42 个测试函数全过（QtTest 计数 MidiMessage 12、MidiBuffer 9、MidiKeyboardState 10、MidiRPNDetector 10、MPEZoneLayout 11，共 52，每个类含 QtTest 自带的 2 个）。Debug 版也全过、0 警告。解包到空目录重编一样。
- D1：编了 Vital 自带的 JUCE 6.0.5（juce_core + juce_audio_basics），同样的输入喂给两边，比较每个结果，**3 亿 2339 万次比较，0 处不同**：
  - MidiMessage：全部 112 个通道消息状态字节 × 128 × 128 种数据字节，每种比较 20 项。
  - 力度换算：2000 万个随机浮点数，加上每个"正好一半"附近上下各 64 个相邻浮点数；16 通道 × 128 个音的 noteOn / noteOff 四种写法。
  - MidiBuffer：3000 轮随机加入和 `clear(0, n)`，每步比较事件数、首尾时间、每个事件的位置和字节。
  - RPN：2000 轮随机 CC 流（6、38、98、99、100、101 和无关的 CC，3 个通道），中间随机 reset。
  - MPEZoneLayout：2000 轮随机 setLowerZone / setUpperZone（含超出范围的参数）/ clearAllZones / CC 消息，每步比较两个区的 10 项。
  - MidiKeyboardState：300 轮随机 noteOn / noteOff / allNotesOff / 处理收到的消息 / 取出排队的音符，每步比较 16 通道 × 130 个音（含越界的 -1 和 128）的按键状态，以及排队消息的字节和顺序（采样位置取决于时钟，不比）。
  - 反面对照：故意把 MPE 两区重叠时的 `14 -` 改成 `13 -`，对照程序报出 103,896 处不同；改回来又是 0。
- 对照时发现、在对照程序里排除的 3 件事（都写进了 README 的"不一样的地方"）：
  1. **JUCE 6.0.5 的 `MidiBuffer::clear(start, n)` 有 bug**：把结束位置当成要删除的字节数传给 `removeRange`，start 不在第一个事件时会删错，接着遍历时崩溃。Vital 只调用 `clear(0, n)`（这时两个数相等，结果正确）。CowKit 按说明实现；对照只比 `clear(0, n)`。
  2. JUCE 2 字节消息的第 3 个字节没有初始化（读出来是 127 之类的残留值）。CowKit 是 0。对照不比这个字节；Vital 不读它。
  3. `MPEZoneLayout` 收到 RPN 0（弯音范围）：JUCE 改弯音范围（单独测：主通道发 24、成员通道发 60，JUCE 变成 24 / 60），CowKit 不改（还是 2 / 48）。区的划分两边一样。Vital 不读弯音范围（源码里没有地方用）。以后哪个项目要用再加。
