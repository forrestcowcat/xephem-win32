# XEphem 4.3.0，C++17 复刻版 74

（英文说明在 README.md。）

原版 C 代码翻成 C++17，界面仍是原版 Motif，外观和数值与原版一致。requested by Forrest Cowcat。
原作者 Elwood Charles Downey，MIT 许可（LICENSE）；原版说明在 README.original.md。

**闭环了。** XEphem 本来是 Motif / X11 程序，这个仓库又给它做了一套原生 Win32 界面；现在这套 Win32 界面用猫包的 `cowkit_winapi` 重新编译，又跑回了 Linux。Motif 进 Windows，Win32 出 Windows：一家给老 GUI 程序双向搬家的公司。

![XEphem 的原生 Win32 界面在 Linux 上：Sky View](docs/linux_yours_skyview.png)

*原生 Win32 界面，编成普通的 Linux 程序（WSLg 里的 Ubuntu 24.04）。没有 Wine，也没有 `kernel32.dll`：Win32 函数编进了程序里。*

## 猫包和菲猫包

移植老程序时攒下来的、别的程序也用得上的代码，收在同一个作者的两个包里。

**猫包是怎么来的。** 作者在移植一款叫 Consed 的生物信息软件（做 DNA 序列收尾的），它也用 Motif，本来打算移植到 Qt 6 就收手。后来想到：能不能用微软的编译器（MSVC）直接编 Motif，连 X server 都不要？缺什么就补什么，一路补下来就成了猫包。Consed 是学术授权，不能公开展示；XEphem 是开源的，也用 Motif，所以选它来展示猫包能做什么。

作者还把 Vital 合成器搬到了 Qt 6。Vital 是用 JUCE 写的，JUCE 有而 Qt 没有的东西，就让 Claude 用 C++17 实现出来，这就是 `cowkit_juce`。然后就一发不可收拾了：下一步反过来，把纯 Win32 程序直接搬到 Linux，不用 Wine。这就是 `cowkit_winapi`，已经能用了：XEphem 的 Win32 版用同一份源码在 Linux 上跑，不要 Qt、Wine、Motif。安卓以后再说。

**猫包 CowKit**（MIT）收的是别的界面库和系统有、而你手上这套没有的东西。0.39.03 就在这个仓库里：[`third_party/cowkit_0.39.03`](third_party/cowkit_0.39.03/README.zh-CN.md)，它自己的仓库是 [forrestcowcat/cowkit](https://github.com/forrestcowcat/cowkit)。

| 部分 | 能干什么 | XEphem 用在哪 |
|---|---|---|
| `cowkit_x11` | 不要 X server 的 libX11：Motif / X11 程序重新编译，就成了普通的桌面程序 | Motif 版；纯 Win32 版也用它的画图规则 |
| `cowkit_motif` | 给原生 Win32 程序的 Motif 画图区、刻度条、滚动窗口、FIFO，X 资源文件，主题；另一半给 Qt 程序用 | 纯 Win32 版 |
| `win32rhi` | 不要 Qt，用 Direct3D 11 / 12 / 9、OpenGL、Vulkan 或 OpenGL ES 把画面送上窗口 | Windows 上两版都用得到 |
| `cowkit_posix` | Windows 缺的 Unix 头文件和函数：文件、进程、信号、线程 | Windows 上两版都用 |
| `cowkit_winapi`（YOURS：Your Old USER32, Recompiled from Source） | Linux 上的 Win32 API 库：Win32 程序重新编译，就是普通的 Linux 程序。窗口、消息、GDI、控件、菜单、对话框、资源都有；选文件、开链接用系统自己的。靠它跑起来的有两个：XEphem 和 Nestopia 1.40 原版。还没有：打印、中日文输入法、安卓 | Linux 上的纯 Win32 版 |
| `cowkit_juce` | 给 Qt 6 用的 JUCE 控件、排字、MIDI、音频类 | 没用 |
| `cowkit_originals` | 主题、性能显示、HDR、打包脚本，还有 Qt 程序上安卓要的桌面和触摸 | 没用 |
| `cowkit_win32` | Windows XP 缺的函数，让新编的程序能在 XP 上启动 | 没用 |

**菲猫包 not_cowkit** 收的是从 Qt 或别的 LGPL / GPL 程序改来的代码，不能用 MIT，所以单独放。**它不在这个仓库里，XEphem 也不用它。** 里面有：
- 给 Windows XP 上的 Qt 6.12 打的补丁：Direct3D 9 后端，和走 waveOut 的声音；
- Qt 6.12 的 xcb 插件的 Windows 版，能把程序的窗口开到 X server 上；
- 给 Qt 5.15.2 打的补丁：公开 QRhi，加上 Direct3D 9 和 HDR；
- 显卡画线，和 QPainter 一个像素都不差；
- 来自 Nestopia 模拟器的零件（这个文件夹是 GPL）。

## 编译（Ubuntu / WSL）
    apt install -y build-essential cmake libmotif-dev libxmu-dev libxext-dev libxt-dev libssl-dev
    cmake -S . -B build 2>&1 | tee configure.log
    cmake --build build -j 2>&1 | tee build.log
    cd build && ctest --output-on-failure && cd ..
    ./run.sh

## 在 Linux 上编 Win32 界面（不要 Qt、Wine、Motif）
编法、打包、测过什么见 [YOURS_ON_LINUX.md](YOURS_ON_LINUX.md)。

## 自动界面测试
    apt install -y xvfb xdotool x11-utils imagemagick
    python3 tests/gui_test.py

在虚拟屏幕上跑，不占你的鼠标，不动 ~/.xephem。约 7 分钟，结果表和截图在 gui_test_out/，有 FAIL 就把 report.txt 和对应的图发来。
只跑一部分：`--only 月面`；机器慢：`--delay 2`；测别的版本：`--bin 路径`。

run.sh 用 TELHOME 环境变量把数据目录指到本目录的 GUI/xephem（13 起），不写 ~/.xephem/XEphem，换版本也不会用到旧目录的数据。
Windows 见下面的"在 Windows 上编"（10 起，走猫包）。

## 在猫包上编（Qt 6，不要 X server）
界面还是原版 Motif，代码一行不改；底下的 libX11 换成猫包的 cowkit_x11（Qt 6 画），Xt、Xmu、Motif 从源码编在它上面，跟 Consed 的 Motif 线一个做法。源码都在 third_party/：cowkit_0.39.03（猫包，48 起：Forrest 给的 0.37.35.00 加上这边的修复，见它的 CHANGES；39 到 47 是 0.37.30），x11/ 和 motif/（取自 Consed qt3b_m7_01）。做法在 cowkit/cowkit.cmake。

    apt install -y build-essential cmake ninja-build qt6-base-dev libssl-dev
    cmake -S . -B build_ck -G Ninja -DXEPHEM_COWKIT=ON 2>&1 | tee configure_ck.log
    cmake --build build_ck 2>&1 | tee build_ck.log
    (cd build_ck && ctest --output-on-failure)
    cd build_ck && ./xephem

- ctest 17 项（17，系统 Qt 6.4、Xvfb 上）：xephem 自己的 8 项（09 起多了 net_without_gui，14 起多了 views_without_gui，16 起多了 dss_without_gui、dss_https，17 起多了 indi_without_gui）、xt_input_on_cowkit、cowkit_posix_text_compat、猫包 cowkit_x11 的 7 项（cowkit_x11_xephemtest 测补上的函数）。用 Qt 6.6 以上编（`-DCMAKE_PREFIX_PATH=/opt/Qt/6.12.1/gcc_64`）会开 QRhi，多 3 项 xpresenttest。
- WSL 里窗口走 WSLg。07 起（猫包 0.37.23.02）有 DISPLAY 时 Qt 自己走 X（xcb），不用再加 QT_QPA_PLATFORM=xcb；走 Wayland 的话菜单会出现在屏幕上随便哪里、抓不住鼠标。自己设了 QT_QPA_PLATFORM 的照旧听你的，比如只跑测试不开窗口：`QT_QPA_PLATFORM=offscreen`。
- 08（猫包 0.37.23.03）：WSLg 上 cowkit_x11_xpresenttest 两项以前报 FAIL（截屏全黑，768 块都是 000000），是 WSLg 截不到屏，不是画错；现在报 SKIP，ctest 应该 11/11。
- 09（猫包 0.37.23.04）：字体和原版一样了。猫包加了 xephem 用的 lucidatypewriter 10 / 12、helvetica 10 和 bold 10、times 10 和 italic 14、symbol 10（X.Org 的 75dpi / 100dpi 位图，跟真 X server 上的同一份；许可见 third_party/cowkit_0.38.00/cowkit_x11/fonts/NOTICE.txt）。主窗口截图和系统 Motif + 装了这些字体的真 X server 逐像素相同。
- 编 Motif、Xt 时加了 -fno-strict-aliasing：GCC -O2 不加的话 Motif 一启动就崩在 XmString.c。
- 06 修：Xt 的 NextEvent.c 把显示的连接号放进 fd_set，cowkit_x11 没有连接（-1）。Windows 上没事，Linux 上 glibc 直接停掉程序（"bit out of range 0 - FD_SETSIZE on fd_set"），Forrest 在 WSL 上一启动就遇到（有 XtAppAddInput 的时候，比如开场的 splash 窗口）。现在 -1 不放进去；tests/xt_input_test.c 测这个。这个文件是 Consed 的 third_party/x11 里的，Consed 的 Linux 编法也要同样改。
- 08 以前启动时那几行 "Cannot convert string *-lucidatypewriter*..." 是猫包没有这个字体，09 起没有了。
- 10（猫包 0.37.23.05）：加了 Windows（MSVC）编法，见下一节。11（猫包 0.37.23.06）：改掉 Forrest 第一次用 MSVC 编出来的错。12（猫包 0.37.23.07）：猫包的 prelude 回到 C++17（Forrest 定的：xephem 和猫包都是 C++17，同 Consed 自己的代码）。Forrest 2026-12-18 23:57（纽约）在 Windows 上跑起来了：MSVC 编、QRhi Direct3D 11，主窗口和星空都对（docs/windows_msvc_d3d11.png）。13：英文 README，run.sh / run.cmd 改用 TELHOME。14：拆行星与卫星视图（见下面"Motif 剥离进度"），ctest 多一项 views_without_gui。15：拆火星视图。16：DSS 下载不再 fork（data/dss.cpp），ctest 多 dss_without_gui、dss_https。17：INDI 不再 fdopen 套接字（data/indilink.cpp），ctest 多 indi_without_gui。18：拆太阳系视图（data/solsysview.cpp），全套大测。19：拆数据表（data/datatable.cpp），ctest 多 datatable_without_gui。20：拆作图（data/plotview.cpp），ctest 多 plot_without_gui。21：拆主窗口的计算（data/mainview.cpp），ctest 多 mainview_without_gui。22：19 到 21 的大测，对比 18，代码没改。23：拆月面视图的图像和地物库（data/lunarview.cpp），ctest 多 lunar_without_gui。24：月面视图叠在图上的笔画（本影、网格、标注等）改成绘图清单。25：拆地球视图的几何（data/earthview.cpp），海岸线表挪到 data/，ctest 多 earth_without_gui。26：23 到 25 的大测，对比 22，代码没改。27：地球视图的底图笔画（日照区、网格、海岸线、站点、可视圈、十字）改成绘图清单。28：地球视图的天体（足迹、轨迹、卫星轨道、主站点、日食）改成绘图清单。29：拆存设置文件（data/resfile.cpp）和主窗口的输入解析（chg_fld 进 data/mainview.cpp），ctest 多 settings_without_gui；BUGFIXES 27（存设置会丢掉旧文件的行）。30：27 到 29 的大测，对比 26，代码没改。31：拆星空视图的几何（data/skyview.cpp），ctest 多 sky_without_gui。32：星空视图的背景笔画（黄道、赤道、银道、银河、本影、星座边界、连线和名字）改成绘图清单（data/skydraw.cpp）。33：星空视图其余的底图笔画（坐标网格和网格标注、地平线轮廓和填黑、罗盘、目镜）也改成绘图清单。34：31 到 33 的大测，对比 30，代码没改。35：星空视图画天体符号（sv_draw_obj，各卫星视图和图例也用它）改成绘图清单；BUGFIXES 28（主窗口暂停时间读不出数字时用了没赋值的变量，Forrest 发现）。36：星空视图的天体名字标注（名字、星等、希腊字母和上标）改成绘图清单。37：星空视图画全部天体的主循环（按距离排序、分类标注最亮的几个、标注避开已有的标注）搬进 data/。38：35 到 37 的大测，对比 34，代码没改。39（猫包换成 0.37.30）：星空视图剩下的逻辑搬进 data/：天体筛选（类型、类别表和星等上限，AutoMag 表，data/skyfilter.cpp）、数据库天体在不在屏上（sv_precheck、sv_dbobjloc、地平线遮挡）、轨迹天体的画法、两种临时标记；view_shots 多一张星空轨迹（SkyViewUp_trail）。40：工具窗口的计算搬进 data/：求解（data/solver.cpp，二分、找极大极小和零点）、近距对（data/closepairs.cpp）、轨迹的时间刻度和设置字符串（data/trailtimes.cpp）、站点文件的读写和查找（data/sitesfile.cpp）、图库索引（data/gallery.cpp），ctest 多 tools_without_gui。41：图像工具的计算搬进 data/imtools.cpp：直方图、八个对比度按钮和灰度表、整图统计、缩放倍率，两星配准的变换（像素和 WCS），从 FITS 头读观测时间；主窗口换站点（位置和时区）、外部文件逐行读进 data/mainview.cpp；ctest 多 imtools_without_gui；BUGFIXES 29（FITS 里有 65535 的像素时直方图写出界）；view_shots 多两张载入 FITS 的星空和图像工具（SkyViewUp_fits、_fits_tools）。42：39 到 41 的大测，对比 38，代码没改。43：Preferences 菜单最后加 Use Cowcat Blue（Forrest 要的深蓝配色，取自 Consed 29.3.0.28 安卓版的 Glass 主题，同 Chronos-28）：默认关，还是原来的绿；勾上立刻换成深蓝，存进 XEphem.CowcatBlue，下次启动保持；只换 Motif 的界面颜色，各视图的画面颜色不动；BUGFIXES 30（换色后日历的“今天”标记丢了）。44：MSVC 警告预清第一批：libastro、libip、liblilxml、data/、tests/ 里 MSVC /W3 会报的类型转换（double 转 float、64 位转 32 位、浮点转整数）全部写成显式转换，结果一点不变（Linux 上编出来的机器码逐字节相同）；新加 tests/win_conv_check.py，不用 MSVC 也能列出这些地方（clang 按 64 位 Windows 的类型宽度只做语法检查）。45：第二批，GUI/xephem 的 179 处（多是 strlen 给 int、Xt 回调里 client 转 int）也写成显式转换，自有代码清到 0，机器码同样不变。46：第三批，MSVC 的 C4312（32 位整数或枚举直接转成指针，几乎都是 Xt 回调的 (XtPointer)MONTH 这种）119 处先转 (intptr_t)，tests/win_conv_check.py 也会用 clang-query 查这一类。47：43 到 46 的大测，对比 42，代码没改。48（猫包换成 0.37.35.01）：开始做 Windows 原生界面（XEPHEM_GUI=WIN32，见下面"Windows 原生界面"），ctest 多 win32_resdb_vs_xrm。49（猫包换成 0.37.35.02）：Windows 界面画视图的底子 XCanvas 和绘图清单回放器，在 Linux 上和真 X 逐像素对过，ctest 多 win32_xcanvas_vs_x、win32_drawlist_vs_x、win32_xcanvas_selftest。50（猫包换成 0.37.35.03）：Windows 界面的主窗口能用了（数字、日历、单步、Update、站点）；画法用 XEPHEM_DRAW 选；BUGFIXES 31（Windows 上站点的夏令时算错），ctest 多 tz_rules、win32_mainwin_vs_motif。51：48 到 50 的大测，对比 47，代码没改。52（猫包换成 0.37.35.04）：Windows 界面的木星、土星、天王星、火星卫星视图；视图的五种画法都能选。53（猫包换成 0.37.35.05）：Windows 界面的火星、月球视图。54（猫包换成 0.37.35.06）：Windows 界面的地球、太阳系视图，Glass 主题（Cowcat Blue）和现代字体，两个都默认开。55：52 到 54 的大测，对比 51，代码没改。56（猫包换成 0.37.35.09）：Windows 界面的星空视图（画面、三个比例尺、菜单、Options 窗口）。62：Windows 界面的星空图像（见下面）；没有 OpenSSL 的 Windows 版用 WinHTTP 走 https。63（猫包换成 0.37.35.11）：Windows 界面的工具窗口：数据表、夜间图、太阳、画图、列表、求解、近距对、坐标换算；BUGFIXES 38 到 40。64（猫包换成 0.37.35.12）：Windows 界面的数据窗口、图库、系统日志、外部文件；ctest 多 asteroids_vs_perl；BUGFIXES 41 到 49。65（猫包换成 0.37.35.13）：62 到 64 的大测，对比 61；猫包改了一处随机崩溃（Qt 画的 X 程序，性能显示浮在外面时关掉窗口）。66（猫包换成 0.37.35.16）：Windows 界面的保存、字体、颜色（含夜间模式）、网络设置和帮助；BUGFIXES 50。

## 在 Windows 上编（MSVC，10 起）
跟 Consed 的 Motif 线一样：猫包的 cowkit_x11 + 从源码编的 Xt / Xmu / Motif，再加猫包的 POSIX 补丁（cowkit_posix/prelude，用 /FI 强制 include 进 xephem 的每个文件），xephem 的 Unix 写法大多不用改。这一节说的是 Motif 版（XEPHEM_COWKIT 自动打开）；不要 Qt、不要 Motif 的原生界面见下面“Windows 原生界面”，加 `-DXEPHEM_GUI=WIN32` 就行。
在 "x64 Native Tools Command Prompt for VS"（2022 或 2026）里（QT 换成你装的 Qt 的 msvc2022_64 文件夹）：

    set DL=D:\BaiduNetdiskDownload
    set QT=C:\Qt\6.12.0\msvc2022_64
    G:
    cd \dev
    tar -xzf "%DL%\xephem-cpp17_4.3.0.74.tar.gz"
    cd xephem-cpp17_4.3.0.74
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=%QT% > configure.log 2>&1
    cmake --build build -- -k 0 > build.log 2>&1
    findstr /c:"error C" /c:"error LNK" /c:"FAILED:" build.log
    find /c "warning C" build.log
    set PATH=%QT%\bin;%PATH%
    cd build
    ctest --output-on-failure > ..\ctest.log 2>&1
    type ..\ctest.log
    cd ..
    run.cmd

- 11 改的（Forrest 第一次 MSVC 编的 build.log，279 个错，其实是下面几样）：winsock2.h 把整个 windows.h 带进有 net.h 的每个文件，wingdi.h 的 FIXED、wtypes.h 的 CY 跟 XEphem 的枚举同名——现在 xephem 自己的文件定义 WIN32_LEAN_AND_MEAN、NOGDI；objmenu 的 POINT（windef.h 的类型）改叫 SKYPOINT；MSVC 编 C++ 不定义 __STDC__，moon.cpp、homeio.cpp、ps.cpp 那几处老写法按 C++ 也走标准分支；net.cpp 的 wsa_start 先声明；ucac.cpp 的 uint64_t 用 %llu（Windows 的 long 是 32 位）；PATH 上有 Strawberry Perl 时 CMake 会找到它的 MinGW OpenSSL（链不上 MSVC），现在不用 Strawberry、MSYS2、Cygwin 里的库。猫包 0.37.23.06：prelude 自己用 C++20 编（atomic_ref），加了 sigprocmask、S_IFIFO。
- run.cmd 同 run.sh：13 起用 TELHOME 指数据目录（12 以前第一次运行时往 %USERPROFILE%\.xephem\XEphem 写 ShareDir，换了版本还指着旧目录，Forrest 在 12 上就因此找不到 classicfigs.csf 退出了），再开 build\xephem.exe。Qt 的 bin 要在 PATH 上（或者对 build\xephem.exe 跑一次 windeployqt）。
- 不要 Qt：`-DXEPHEM_DRAW=GDI` 或 `-DXEPHEM_DRAW=WIN32RHI`（见下面"界面和画法分开选"），不用给 CMAKE_PREFIX_PATH。默认是 Qt（QRhi 走 Direct3D 11）。以前的 `-DXEPHEM_COWKIT_BACKEND=WIN32` 照样认。
- https（下载星表、图）：62 起走 Windows 自己的 WinHTTP，不用装 OpenSSL。想用 OpenSSL 的话加 `-DOPENSSL_ROOT_DIR=...`（要 MSVC 版的），它的 bin 也放 PATH。http 和代理、SOCKS 走 Winsock。
- ctest：layers_have_no_gui、data_without_gui、views_without_gui（14 起）、dss_without_gui（16 起）、astro_regression 和猫包的那几项；net_without_gui、dss_https、indi_without_gui、xt_input_on_cowkit 只在 Linux（它们的小服务器、管道是 POSIX 的）。
- **Windows 上还不能用的**（要 fork / 管道 / FIFO，以后拆界面时一起换）：Motif 版的 FIFO 遥控（Win32 版 68 起走命名管道）；Motif 版开场的 splash 窗口（fork 出来的子进程）在 Windows 上不开；用到时多半报错或没反应，没在 Windows 上试过。帮助页、Endless Sun 改用 Windows 自己的程序打开（ShellExecute）。DSS 下载 16 起不用 fork 和 gunzip 了，https 62 起走 WinHTTP。INDI 17 起不再 fdopen 套接字，Windows 上应该能连（没试过）。
- 改的地方都标了 `[patched] 10`：data/net.cpp（Winsock：WSAStartup、recv / send / closesocket、非阻塞 connect 的超时）、GUI/xephem/winopen.cpp（新）、xephem.cpp（没有 SIGPIPE / SIGCHLD；HOME 没设时用 USERPROFILE）、saveres.cpp（Windows 的 rename 不覆盖，存第二次时 .bak 已在）、splash.cpp（不开 splash）、各处关套接字改 net_close。猫包 0.37.23.05 的 prelude 补了 fnmatch、strptime、pipe、O_NONBLOCK，sscanf 不换成 sscanf_s（COWKIT_POSIX_PLAIN_SCANF），见它的 CHANGES。

### 打包给别人用
编好 `build_win32`、`build_motif`、`build_motif_rhi` 以后运行 `deploy\deploy_win.cmd`（别的文件夹用 `-Build <文件夹>`），`dist` 里就有 `xephem-<版本>-win32-x64`、`xephem-<版本>-motif-x64` 和 `xephem-<版本>-motif-noqt-x64`（Motif 配 `XEPHEM_DRAW=WIN32RHI`），各带一个 zip：程序、数据、VC++ 运行库、许可证，`-motif-x64` 还有 Qt。不带 pdb。

## 界面和画法分开选（50 起）
Forrest 2026-12-22 定的：用哪种界面、画面怎么送到屏幕，在 CMake 里各选各的。XEPHEM_GUI 选界面（MOTIF、WIN32、OFF），XEPHEM_DRAW 选画法：

| XEPHEM_DRAW | Motif 界面 | Win32 界面 |
|---|---|---|
| AUTO（默认） | 以前的默认：Linux 用系统 Motif 和真 X；猫包版用 Qt，有 QRhi 就用 | 同 WIN32RHI |
| X11 | 系统 Motif + 真 X server（只在 Linux） | 视图用 Xlib 画（猫包的 cowkit_x11，不要 X server），GDI 显示 |
| QRHI | 猫包 + Qt 6.6 以上的 QRhi；Qt 旧的话提醒一句，退回 QPainter | 视图用 Qt 6.6 以上的 QRhi 显示；Qt 旧的话退回 QPainter |
| QPAINTER | 猫包 + Qt 的 QPainter | 视图用 Qt 的 QPainter 显示 |
| WIN32RHI | 猫包 + Win32RHI（Direct3D），不要 Qt（只在 Windows） | 视图用 Direct3D 显示，开不了就退回 GDI |
| GDI | 猫包 + 直接 GDI，不要 Qt（只在 Windows） | 视图用 GDI 显示 |

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DXEPHEM_GUI=MOTIF -DXEPHEM_DRAW=GDI

Win32 界面的控件都是 Windows 自己的，XEPHEM_DRAW 只管视图的画面；五种选法画出来的像素一样（52 起都能用）。选 QPAINTER、QRHI 要给 CMAKE_PREFIX_PATH。

选了这台机器上做不到的（比如 Linux 上选 GDI）配置时就停下来说清楚。

## Windows 原生界面（48 起，68 起全部窗口都有了）
Forrest 2026-12-22 定的：照着 GUI/xephem（Motif）一个窗口一个窗口翻成 Windows 自己的界面，放在 GUI/win32/：USER32 / GDI / 通用控件，视图以后用猫包的 Win32RHI 出图；不要 X、不要 Motif、不要 Qt。底下还是同一份 data/，Motif 版照旧。编的时候选：

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DXEPHEM_GUI=WIN32

- XEPHEM_GUI：MOTIF（默认，原来那个）、WIN32（新的，只在 Windows）、OFF（只编库和测试）。以前的 ON / OFF 照样认（ON = MOTIF）。以后加 QT6，给安卓铺路。
- WIN32 不用 Qt、不用给 CMAKE_PREFIX_PATH；只用猫包的 POSIX prelude（xephem 的 Unix 写法照旧）和 Win32RHI。
- 设置和 Motif 版是同一份：Windows 是 `%USERPROFILE%\.xephem\XEphem`，Linux 是 `~/.xephem/XEphem`（还有 TELHOME 下的 archive/config/XEphem、fallbacks[] 的默认值）。读法照 X 的资源库：猫包的 cowkit_motif/Xlib/Xrm 自己实现了 Xrm 的匹配和先后规则，ctest win32_resdb_vs_xrm 在 Linux 上拿 libX11 的 Xrm 对照（4 万次查询全同）。
- 48 有的：主窗口、完整的菜单（File、View、Tools、Data、Preferences、Help，名字、快捷字母、Ctrl+F/B/U/D、提示都照 Motif；提示显示在状态栏）、Preferences 的各项按设置文件勾好、Quit、About。视图从 49 的绘图清单回放器开始。
- 50 有的：主窗口的四块（本地、时间、夜晚、日历）和 Update、-1、+1、RT、单步、循环。点数字就改（同 Motif 的提示框，填好现在的值），点月份、年份出菜单，点日历选日子，点站点名选站点（能按名字查找，能设成主站点；新建站点以后做）。算法和顺序在 GUI/win32/mainmodel.cpp，不碰 Windows，所以 Linux 上也能编；ctest win32_mainwin_vs_motif 用同样的点击去点真的 Motif 版，每一步主窗口每个标签的字都要相同。
- 52 有的：木星、土星、天王星、火星卫星四个视图（上一次开着的，下次启动自动打开），菜单、两边的刻度条、俯视图、数据表、右键菜单、动画演示都能用。画面由 GUI/win32/moonsview_w.cpp 算（不碰 Windows，Linux 上也能编），窗口在 moonswin_w.cpp。tests/view_w_compare.py 拿 tests/view_shots.py 给 Motif 版拍的截图逐像素比。打印、标注、星表设置、电影循环点了会说哪一版做。
- 52 改掉 48 到 51 的两个毛病（都是这边移植时带进来的，不是原版的）：Windows 版没读用户自己的设置文件（Windows 没有 HOME，现在同 Motif 版一样用 USERPROFILE）；MinGW 编的程序（Win32 版和 51 的 Motif 压缩包）按文本方式打开数据文件，卫星位置会错（cowkit/mingw_binmode.c）。MSVC 编的不受第二条影响。
- 53 有的：火星视图（地形图、地名、极轴、放大、右键菜单）和月球视图（四种放大、网格、着陆点、地名表、本影半影、地照、信息窗），带 XmScrolledWindow 那样的滚动条。画面由 marsscene_w.cpp、moonscene_w.cpp 算。
- 54 有的：地球视图（平面和球面、线图和图像四种画法，昼夜、站点、网格、量距离、Objects 窗口）和太阳系视图（轨迹、立体对、标签），轨迹设置对话框。画面由 earthscene_w.cpp、solsysscene_w.cpp 算。气象图、收藏窗口留到 60。
- 54 的样子（Forrest 2026-12-22 定的）：**Glass 主题（Cowcat Blue）和现代字体默认都开**，在 Preferences 菜单最下面两项开关，马上生效，马上存进设置文件：`XEphem.Win32Glass`、`XEphem.Win32ModernFonts`（没写就是 True）。和 Motif 版的 `XEphem.CowcatBlue`（默认关）是分开的，因为两个程序共用一个设置文件。关掉主题就是 Windows 自己的控件；关掉现代字体，视图里的字就是 X 的点阵字，画面和 Motif 版逐像素一样。现代字体用 Windows 的界面字体（一般是 Segoe UI），带抗锯齿，图形不变只换字。消息框、打印这类 Windows 自己的窗口保持 Windows 的样子。
- 56 有的：**星空视图**。画面由 GUI/win32/skyscene_w.cpp 算（同样不碰 Windows，和 Motif 版 8 组截图逐像素比过，含日食、目镜、月亮轨迹、深蓝配色），窗口在 skywin_w.cpp：视场、高度 / 赤纬、方位 / 赤经三个比例尺，Options 窗口的全部开关（坐标、投影、网格、星座线文件、标注……），收藏菜单，角上的实时坐标，中键拖、滚轮、方向键。
- 57 有的：星空视图三条工具条的 48 个按钮（图案就是原版的 .xbm）、右键菜单（居中、放大、常驻标签、目镜、收藏、轨迹、跟踪、升落、详细资料，太阳上还有 Endless Sun）、框选放大、过滤窗口、地平线窗口（能用鼠标画）、目镜窗口、历史窗口、双星轨道窗口。对象列表（Control > List...）的列要跟数据表设置走，留到 60 以后；图像那一组见 62。
- 58 有的：**图形设置**，同 Forrest 的 Consed Qt 版的 Graphics Settings，见下面一节。
- 59 有的：视图里按住左键就能拖，见“按住就能拖”一节。
- 62 有的：星空视图的图像：Images 菜单和工具条的装载、保存（带文件头和目录浏览）、DSS 下载（走 Windows 自己的 https，不用 OpenSSL）、对比度和直方图、放大镜、切片、快照、框选统计、高斯拟合、测光、WCS 求解、两张图配准。画面在 skyimage_w.cpp，窗口在 skyimg_w.cpp。
- 63 有的：数据表（Data Table，列可选，点标题之外的字段能交给工具）、夜间图（Night at a Glance，带右键菜单）、太阳（Sun，SOHO 图像下载和本地文件）、画图（Plot fields，画出来的图能放大、翻转、读坐标）、列表（List fields）、求解（Solve equation）、近距对（Find close pairs）、坐标换算（Coordinates converter）、进度窗口。工具打开时，主窗口、数据表和行星月球各视图里的数值都能点选，和原版一样。画面在 toolscene_w.cpp，逻辑在 tools_w.cpp，这两个文件不碰 Windows，Linux 上也编。收藏和星表文件在 64。
- 64 有的：Data 菜单的五个窗口都有了：星表文件（装、删、看文件头）、天体索引（按类型列、用 * ? 查找、看字段、指到星空）、收藏（勾选、上下移、加、存、读）、网上下载（.edb、TLE；小行星大表不再要 perl、curl、gunzip，程序自己下、自己解、自己换格式）、场星目录设置；File 菜单里的系统日志、图库（中间的分隔条能拖）、外部文件；用网络时有 Stop 小窗口。木星等行星视图也能画场星。星空右键菜单多 Show in gallery。
- 66 有的：Preferences > Save（列出改过的设置，写进和 Motif 版同一个设置文件（见上面“设置和 Motif 版是同一份”那条）；退出时没存会问）、Fonts、Colors（和原版一样先选动作再选目标，还有 Night mode 夜间模式、吸管 Grab color）、File > Network setup、各窗口的 Help（用浏览器打开说明书里对应的一节）。Glass 主题下用户自己改过的颜色和字体优先。滚动条也是主题的颜色了（猫包自己画，Windows 没有深蓝的滚动条）。
- 67 有的：各个窗口的 Print（写成 PostScript 文件，和 Motif 版逐行相同；或者直接印到 Windows 打印机，弹 Windows 自己的打印对话框，不用 lpr）、星空的 List（目标列表，32 种排序、顺序号、右键标记和删除、存成文本或 .edb）、Tools > Observers log（记观测日志、列出来，星空右键菜单也能加）、地球的 Weather map（气象图）。AAVSO 窗口在原版 4.3.0 里就是关着的，没有翻。这几样的逻辑都搬到 data/ 了（psout、pscap、objlist、obslog、wxmap），两个界面用同一份。
- 68 有的：**菜单里再没有“还没做”的了**。用户注释（各视图 Control > User annotation：放文字、拉线、隐藏、存取 .ano 文件）、影片循环（Tools > Movie loop，各视图 Ctrl+M 加一帧，播放、删帧、存成 PNG）、星空 Telescope 菜单（INDI 控制面板、望远镜设置、GoTo 历史、星空上的望远镜标记）、右键和各视图菜单里的 Telescope GoTo。注释、INDI 协议、望远镜坐标换算都搬到 data/ 了（annot、indiprops、telescope），两个界面用同一份。
- 68 的管道：Motif 版的 fifos/xephem_in_fifo 和 fifos/xephem_loc_fifo，在 Windows 上是命名管道 `\\.\pipe\xephem_in_fifo` 和 `\\.\pipe\xephem_loc_fifo`。给前一个写一行就能在星空上标出位置，比如命令行里 `echo RA:1.0 Dec:0.3 > \\.\pipe\xephem_in_fifo`（弧度）；后一个由要收 GoTo 的程序来建，建好了 GoTo 就会往里写一行 .edb。
- 没有望远镜也能试 INDI：`python tests/fake_indi.py --full`，然后 Telescope > INDI panel 里点 Connect。
- 70 有的：“Drawn by the GPU”和 Anti-aliasing（MSAA）在 QRhi 上也能开了：Motif + QRHI 版、Win32 + QRHI 版，Direct3D 11、12、Vulkan、OpenGL 都行。默认还是关。猫包 0.37.35.17。
- 71 改的（Forrest 用 MSVC 编 70 的 build.log）：两处 lambda 里用外面的 const int（C3493，连带 C2064），view_w_shot 的 binmode.obj（LNK1181）；自己代码和猫包的 C4244、C4267、C4996、C4819 清掉；测试程序在 Windows 上按二进制方式开文件，和 Linux 的结果比时容许 C 库 sin、atan2 最后一位的差别（tests/expected_win.h）。猫包 0.37.35.18。
- 72 改的（Forrest 在真 Windows 上试 71 发现的）：站点没写时区规则时不再用电脑自己的时区（BUGFIXES 65）；About、提示、确认、出错框改用自己的窗口，跟着 Glass、夜间主题走（dlg::tell、dlg::ask），只剩“主窗口建不起来”那一个还是系统的；性能显示的颜色取自星空里的资源：sunColor（API、HDR、箭头、收起时的三角）、otherObjColor（帧率）、SkyMWColor（GPU），Motif 版一样；程序图标 GUI/win32/xephem.ico（48 像素及以下只留猫耳）；退回 GDI 时 Graphics API 菜单写出原因。开过火星窗口后状态栏不再停在“Working... 99%”。猫包 0.37.35.19。
- 73 改的（Forrest 编通、试过 72 的 Motif + QRhi 版以后）：Motif 版的窗口图标也是 COWCAT（Qt 只认名叫 IDI_ICON1 的图标，xephem.rc 里加了这个名字）；Motif 版在 Windows 上的标题栏跟着 Cowcat Blue 和夜间模式变深色，和 Win32 版一样，原来的绿色配色不动。猫包 0.37.35.20。
- 74 改的（Forrest 双击 73 的 xephem.exe，它去找 12 版的文件夹）：Windows 上没给 TELHOME 时，先从 xephem.exe 的位置找数据（GUI/xephem/finddata.cpp）：旁边或上一层的 xephem\、GUI\xephem\，上两层的 GUI\xephem\；都没有才用设置文件里的 ShareDir。所以 build\ 里的程序双击就能开。48 像素及以下的小图标重画：眼睛大、耳朵小、线细，眼睛里有竖的瞳孔。猫包换成 Consed 主干的 0.38.00（0.37.35.20 并进去以后的）。
- 视图怎么画（49 起）：data/ 给出的绘图清单在 GUI/win32/drawlist_w.cpp 回放到 XCanvas（50 起在猫包里：cowkit_motif/Xlib/XCanvas.h）上。XCanvas 是一块 32 位像素的内存，调用和 Xlib 的画图调用一样，画法是猫包 cowkit_x11/core 里 X server 的光栅化（细线、mi 宽线和弧、多边形、X 位图字体），所以不用 X 也和 X 上一个像素都不差：ctest win32_xcanvas_vs_x、win32_drawlist_vs_x 在 Linux 上拿 Xvfb 对照。画好的内存直接是 Windows 32 位 DIB 的排法，交给 Win32RHI 或 GDI 显示。xcanvas_selftest 不用 X，Windows 上跑它说 PASS 就是画得一样。
- Motif 有、Win32 没有的东西，做出来放猫包（Forrest 2026-12-21 定的）：cowkit_motif 里不要 Qt 的一半，别的程序也能用。50 先搬了 X 资源库和 XCanvas；以后视图要的刻度条、分栏、提示框这类也放那里。GUI/win32 只留 XEphem 自己的窗口。
- 不用 Windows 也能编：tests/mingw64-toolchain.cmake（Linux 上的 MinGW-w64，win32 线程模型，静态链接成一个 xephem.exe）。我这边每版都这样编一遍（0 错 0 警告）；50 起也在 Wine 9.0 里开真窗口看（`env -i` 只留 PATH、HOME、DISPLAY、WINEPREFIX 就不崩了）。Motif 版的 GDI、Win32RHI 也能这样编：加 `-DXEPHEM_GUI=MOTIF -DXEPHEM_DRAW=GDI`。

## 按住就能拖（59 起，原版没有）
在视图里任何地方按住左键，鼠标变成小手，拖着走，刻度条和滚动条跟着动（Forrest 2026-12-22 要的，Motif 和 Win32 两种界面都有）：
- **星空、地球**：抓住的那一点一直在鼠标下面。拖到天顶或两极就到头了，和刻度条一样。
- **火星、月球**：画面比窗口大时，移动滚动条。画面整个看得见时没有可拖的，左键还是原版的放大镜。
- **太阳系**：转动视角。
- 木星、土星、天王星、火星卫星的画面总在正中，没有可拖的。

原版左键的功能改成 **Shift 加左键**：星空量距离、地球画大圆、火星和月球的放大镜。只点一下不拖的话和原版一样。打开框选按钮时，左键还是画框。中键拖动照旧。代码：data/viewgrab.cpp（不碰界面），ctest view_grab。

## 图形设置：图形 API、性能显示、HDR（58 起，原版没有）
Preferences 菜单最下面的 Graphics Settings，两种界面都有（Forrest 2026-12-22 要的，照他的 Consed Qt 版）：
- **Graphics API**：Automatic、Direct3D 11 / 12 / 9、OpenGL、Vulkan、Off，只列这次编进去的，下次启动生效。
- **Performance display**：每个视图右上角一块（星空视图在上边正中），写着图形 API、HDR、FPS、1% low、GPU 占用。点小三角收起和打开，双击小三角变成一个能拖走的小窗口，鼠标放到左边出现箭头，点了收成一列（59），右键出菜单。画面不动的时候写着 idle：XEphem 只在要画的时候画，HUD 也不会为了数字好看去催它（59，58 会催，窗口就变卡）。
- **HDR**：每个视图角上一个开关，绿的是开着。只有 Windows 的 Direct3D 11 / 12（或 Qt 6.6 以上的 QRhi）加上打开了 HDR 的显示器才能开；开不了，点一下会说为什么。变亮的是鲜艳的颜色和白色的亮点，菜单文字不变。
- **Drawn by the GPU**（60，默认关）：线、圆弧、圆点、多边形由显卡画，边缘平滑，不再和原版一个像素一个像素地对。文字、图片、矩形还是整像素，不糊。下面的 **Anti-aliasing** 选 Off、MSAA 2x、4x（默认）、8x。Win32RHI 只有 Direct3D 11 能这样画（别的图形 API 下是灰的）；70 起 QRhi 也行，Direct3D 11、12、Vulkan、OpenGL 都能，所以 Motif + QRHI 版也有。存图和打印不受影响，还是原版的像素。
- **Shadows**、**Vertical sync**。58 有过 FXAA，59 去掉了：CPU 画的画面开了只会变糊。

| | 性能显示、HDR 开关默认 | 设置存在 |
|---|---|---|
| Win32 界面 | 开（同 Consed） | `XEphem.Win32GraphicsAPI`、`Win32PerformanceDisplay`、`Win32HDR`、`Win32Shadows`、`Win32DrawnBy`（cpu / gpu）、`Win32MSAA`、`Win32VerticalSync` |
| Motif 界面 | 关（画面和原版一样） | `XEphem.GraphicsAPI`、`PerformanceDisplay`、`HDR`、`GraphicsShadows`、`DrawnBy`、`MSAA`、`VerticalSync` |

- 改了马上存。截图、打印、存图都是原来的画，不带这些东西。
- 用系统自带 Motif 编的那版（真的 X server）没有这个菜单：窗口归 X server 显示，程序插不进手。猫包编的（`-DXEPHEM_COWKIT=ON` 和 Windows）才有。
- 共用的代码在猫包 0.37.35.10 的 cowkit_x11/graphics。

## 彩蛋：Endless Sun（原版没有）
星空（Sky View）里右键点太阳，菜单多一行 `Play Endless Sun - Forrest Cowcat`，点了就放 Forrest Cowcat 的《Endless Sun》。只有太阳有这一行，别的天体不变。代码全在 GUI/xephem/easteregg.cpp。

放什么：
1. 有本地文件就放本地：`~/.xephem/endless_sun.mp3`（Windows 是 `%USERPROFILE%\.xephem\endless_sun.mp3`）或 `GUI/xephem/auxil/endless_sun.mp3`。WSL 下交给 Windows 默认播放器；Linux 下依次找 mpv、ffplay、mpg123、cvlc、xdg-open。
2. 没有就开 Spotify 专辑：装了 Spotify 客户端就在客户端里打开，没装就用浏览器里的网页播放器。WSL 下走 Windows 那边（powershell.exe）。

Spotify 只能跳过去播，没法在 Motif 窗口里内嵌：它的嵌入播放器是网页组件，音频流加密，必须在浏览器或客户端里放。

换链接或关掉：在设置文件（Linux 是 `~/.xephem/XEphem`，Windows 是 `%USERPROFILE%\.xephem\XEphem`）里写
    XEphem.EndlessSunURL: https://open.spotify.com/album/...
留空（`XEphem.EndlessSunURL:`）并且没有 mp3 时，这一行不出现，右键菜单与原版完全一样。

## 目录
| 目录 | 内容 | 能碰 GUI 吗 |
|---|---|---|
| libastro | 天文计算 | 不能 |
| libip、liblilxml | FITS / 图像、XML | 不能 |
| data | 星表、天体数据库、表达式、时间、文件路径；host.h 是对界面的全部要求 | 不能 |
| GUI/xephem | Motif 界面；host_motif.cpp 是唯一两边都认识的文件 | 能 |
| libjpegd、libpng、libz | 第三方 C，原样 | - |
| third_party | 猫包 cowkit_0.39.03、libX11 / Xt / Xmu 源码（x11）、Motif 2.3.8（motif），只在 XEPHEM_COWKIT=ON 时编 | - |
| cowkit | 猫包那条编法（cowkit.cmake、Linux 用的 config.h、Xlib 的 locale 和 XKeysymDB） | - |

"不能"由 ctest 的 layers_have_no_gui 检查（禁 Xm、X11、Qt、windows.h、xephem.h）。

## 翻译时做了什么
- 144 个 .c 改为 .cpp（GUI 75、库 69）；撞 C++ 关键字的变量名后加下划线（new_、class_）。
- skyviewmenu 拆成 5 个、earthmenu 拆成 3 个 .cpp，共享声明在 *_p.h，原来的 static 变量成了命名空间里的 inline 变量。
- 五百多处 char * 改成 const char *。Motif 旧接口只读不写却要 char * 的 1688 处用 motif_str() 标出来。
- 指针和整数互转改用 intptr_t（64 位 Windows 的 long 只有 32 位）。
- 117 处 sin/cos/sqrt 等的 float 参数强制按双精度算：C++ 会悄悄选单精度重载，结果会变。
- 源文件全部是 ASCII 或 UTF-8，°、重音字母写成转义，中文代码页的 MSVC 不会读乱。

没做的：没有改写成类、std::string、std::vector，代码结构和原版一一对应，方便对照。

## Motif 剥离进度（NOT PORTED YET 的部分）
按函数算：原来 2298 个函数里 590 个不直接碰 Motif/X11；其中约 110 个已搬进 data/，剩 479 个纯函数还散在界面文件里。
GUI/xephem 里直接碰 Motif/X11 的函数约 1700 个，一个窗口一个窗口地拆（计算 / 绘图描述 / 控件）。
顺序：netmenu（网络）→ 行星与卫星视图 → 月面、地球 → saveres（设置）→ 星空。拆完的逻辑层接口定下来、测试锁住以后冻结。

| 窗口 | 版本 | 拆成 |
|---|---|---|
| netmenu（网络） | 09 | data/net.cpp：HTTP、HTTPS、代理、SOCKS 4、超时，20 个函数，加上对话框存下的设置（net_state）；GUI/xephem/netmenu.cpp 只剩对话框。Host 少了 httpGet / recvLine，多了 cancelled（Stop 按钮）。data/ 里的 gscnet 直接用 httpGET。tests/net_test.cpp：不链界面，对本机的假代理、假 SOCKS 服务器测请求逐字节对 |
| 木星、土星、天王星、火卫视图 | 14 | data/moonview.h：jup_describe / sat_describe / uranus_describe / marsm_describe 把原来 *_draw_map 的每一笔 X 调用按原顺序记成绘图清单（data/drawlist.h：矩形、线、点、星点、字、弧、贴图的颜色序号、点选表、交给界面做的三步：PostScript 底图、背景星空、用户标注）；贴图形变（木星正面、顶视，土星正面）也在这里，算出的是 gif 颜色序号。天王星和火卫原来是同一份代码，合成一个，差别（火卫的卫星名和比例尺只画屏幕不进打印）照旧。GUI 剩 Motif 控件、读 gif、GUI/xephem/drawlist_x.cpp 按清单画。tests/view_test.cpp 不链界面测；tests/view_shots.py 冻结时间截图和打印逐像素、逐字节对 13 |
| 火星视图 | 15 | data/marsview.h：MarsView（原来散在 marsmenu.cpp 的十几个 static），经纬度和图上坐标互换，算中央经线、地心纬度和极轴方位角，盘面（地图形变、阴影、视宁度模糊，结果是灰度，GUI 换成红色色阶），地物表（读 mars_db、点选最小的那个），mars_describe 记下网格、地物名和圈、方位字母、大小标尺。GUI 剩控件、读 marsmap.jpg、放大镜、m_xim |
| DSS 图像下载（skyfits） | 16 | data/dss.h：dss_command 拼 ESO / STScI 的请求（同原版），DssFetch 在本进程里发请求、读 HTTP 头、边收边用 zlib 解压、从 FITS 头算总大小、收齐后 readFITSmem。原来 fork 一个子进程解 https、再 fork/exec gunzip，用管道接。GUI 剩对话框、20 毫秒定时器收数据、进度条、Stop、给图命名。tests/dss_test.cpp 不链界面测，tests/fake_dss.py 在本机当假 DSS 服务器测 https |
| INDI 面板（indimenu） | 17 | data/indilink.h：IndiLink 连 INDI 服务器、把面板的 XML 格式化后发出去（原来 fdopen 套接字再 fprintf）、每次最多收 32 字节交给 liblilxml、按元素回调；连不上时照旧打到标准输出。GUI 剩面板控件、XtAppAddInput、launchCmd。tests/indi_test.cpp 不链界面测（发出的字节和原来 fdopen + fprintf 逐字节比），tests/fake_indi.py 是试面板用的小 INDI 服务器 |
| 太阳系视图 | 18 | data/solsysview.h：眼睛位置（三个滑块和立体视差）、投影 ss_loc、收藏天体某一时刻的日心坐标（地球从太阳的数据来、记成 MOON）、主视图和立体视图的绘图清单（黄道圈：主视图用椭圆、立体视图用 31 段折线；小行星彗星每 50 个一批画点或圆点加竖线；收藏天体的点、竖线、太阳的圈、名字；轨迹交给界面的 tr_draw）。绘图清单多了三种批量画法（DL_POINTS、DL_SEGMENTS、DL_ARCS）。GUI 剩控件、收藏天体的点表、轨迹对话框、画笔、点选弹窗 |
| 数据表（datamenu） | 19 | data/datatable.h：DMCol（41 列的编号，原在 dm.h）、dt_format 算一格并格式化，交回文字和原来 field_log 记给作图、搜索、列表的数值（原来 dm_format 用一串 f_xxx 直接写控件，别的窗口要文字还得借一个隐藏的标签控件转一道）；升落时间、在天上的小时数、星座、两天体角距也在这里。fs_ra、fs_pangle 等字符串格式化从 GUI/xephem/formats.cpp 挪到 data/fsformat.cpp。GUI 剩表格控件、列选择对话框、收藏列表、存文件 |
| 作图（plot_aux） | 20 | data/plotview.h：plot_describe 读 .plt 文件、找出各条曲线和范围、定刻度（数字，或把儒略日 / 年份当日期：跨度超过 40 天按月、否则按天）、按字体量出边距、记下坐标轴、刻度、标签、标题、每条曲线（一种颜色一个编号）成绘图清单，交回图框和数据范围（鼠标坐标要用）；原版的三种报错（空文件、没有跨度、超过 40 条）照旧，文字交给界面打。GUI 剩取色、字体、按清单画、鼠标坐标、作图控制对话框（plotmenu.cpp） |
| 主窗口（mainmenu） | 21 | data/mainview.h：StepCode（原在 mainmenu.cpp）、mv_step 走一步（固定步长，或找下一个黎明、黄昏、日出日落、月出月落、满月新月，两天内找不到就交回原版那句话）、mv_twilight（夜间框：黎明、黄昏、夜长、晨昏蒙影角、午夜恒星时）、mv_now（时间和地点各字段）、mv_magdecl（磁偏角）、mv_tminc（步长那一格），都交回文字和记录的数值；格子格式化（dc_xxx）挪到 data/fsformat.cpp 和数据表共用。GUI 剩控件、输入提示和解析（chg_fld）、运行循环、外部文件控制、图标 |
| 月面视图（moonmenu），图像和地物 | 23 | data/lunarview.h：LunarView（原来 moonmenu.cpp 的图像、边距、半径、地物表等 static）、读 moon.fts 并按比例缩小、黑白抖动、上下左右翻转、图上坐标和月面经纬度互换、More info 里的日出经度、天平动、月龄、地照边界和每个像素的灰度（原来 image_setup 直接 XPutPixel）、读 lo/lodb.xml、地物在图上的位置、点选最近的地物。GUI 剩控件、X 图像、取色、放大镜、Lunar Orbiter 图片 |
| 月面视图（moonmenu），笔画 | 24 | data/lunarview.h：lv_umbra（月食时的本影实线圈、半影虚线圈）、lv_sub（地下点 ×、日下点空心圈、反日下点实心圈）、lv_mark_libr（天平动标记）、lv_grid（15 度网格）、lv_labels（地物名、着陆点小圈）、lv_orientation（四边的 N/S/E/W）各自记成绘图清单，按原来的 X 调用顺序；换字体、虚线实线交给界面（hook）。开关某个选项时界面照旧只补画那一部分。GUI 剩背景星空（m_sky，用星空视图的画法）、用户标注 |
| 地球视图（earthmenu），几何 | 25 | data/earthview.h：EVView（投影和视点，原来 earthmenu 的 projection、elat、elng、selat、celat）、ev_coord / ev_uncoord（柱面、球面、天气图的 Mollweide，两个方向）、某天体的星下点、某经纬度头顶的赤经赤纬和反过来、卫星的可视圈半径、某处有没有日照、到主站点的大圆距离和方位、距离变化率；海岸线表 earthmap.cpp（来自 xearth）和 map.h 从 GUI 挪到 data/。GUI 剩控件、画图（日照区、海岸线、轨迹、足迹圈，下一步拆）、天气图和地表图片 |
| 地球视图（earthmenu），底图笔画 | 27 | data/earthview.h：ev_sunlit（柱面、球面线条图的日照区，填多边形）、ev_drawgrid（15 度网格）、ev_drawcontinents（海岸线，图像投影时只画夜里那半）、ev_drawsites（站点小方块）、ev_drawcircle（卫星可视圈、大圆）、ev_drawcross（十字、加号）、ev_add_to_polyline（折线过图边时断开、接到另一边）。这个视图的两支笔（e_gc、e_olgc）画着画着换线宽和颜色，记成 hook 交给界面；颜色号同 ecolors[]，比这大的是界面自己的笔（天体的颜色）。绘图清单加了填多边形（DL_FILLPOLY） |
| 地球视图（earthmenu），天体 | 28 | data/earthview.h：ev_drawfootprint（卫星 0、30、60 度仰角圈和十字）、ev_drawobject（天体当前位置）、ev_drawtrail（轨迹，每段的刻度和时间标签交给界面的 tr_draw，hook EVH_TRDRAW）、ev_draworbit（卫星一圈轨道，按恒星时转、球面上绕到背后时在边缘断开；名字交给界面，hook EVH_ORBNAME）、ev_mainmenuloc（主站点加号）、ev_soleclipse（日食中心十字）。GUI 剩控件、天体名字（字体）、天气图和地表图片、取色 |
| 存设置（saveres）的文件读写 | 29 | data/resfile.h：rf_crackNam / rf_crackVal（从“XEphem.名字: 值”取名字和值、去掉两头空白）、rf_fmtRes（名字对齐到 45 列）、rf_fgetres / rf_fputres（续行、\\n 转换）、rf_save（旧文件改名 .bak、按原顺序抄过去，勾了的就地替换，剩下的接在末尾；出错交回原版那句话）。GUI 剩“存设置”窗口、资源登记表（sr_reg）、取控件现值、字体和颜色选择器 |
| 主窗口（mainmenu），输入 | 29 | data/mainview.h：字段编号（MVFid，原 FID）、步长选项表（mv_step_options）、mv_chg_fld（原 chg_fld：儒略日、UTC 和本地日期时间、恒星时、ΔT、时区、经纬度、海拔、晨昏蒙影角、步数、暂停、气温、气压、历元、步长，按单位和日期格式解析，改 Now；超常的气温气压照旧提示）、mv_set_step_code、mv_setll（按经度猜时区）。GUI 剩站点（站点表）、输入对话框、改完后的重画 |
| 星空视图（skyviewmenu），几何 | 31 | data/skyview.h：SVView（原来 skyviewmenu 的 aa_mode、cyl_proj、视场中心、三个视场角、窗口大小、翻转，加上 FITS 图在窗口里的位置 fmag、偏移、北上东左）、svv_loc / svv_unloc（球面、柱面、FITS 图的 WCS，两个方向）、svv_ano、svv_other / svv_fullwhere（地平和赤道坐标互换）、svv_segisvis（线段裁剪）、svv_onscrn（不算位置先粗判在不在屏上）、svv_objdiam（符号大小）、svv_x_angle（位置角在屏上的方向）、FITS 图和窗口坐标互换。GUI 剩同名的一行包装和 sv_view()，画图下两版拆 |
| 星空视图（skyviewmenu），背景笔画 | 32 | data/skydraw.h：svd_ecliptic（黄道点线、黄极、二分二至点）、svd_umbra（反日点、本影实线圈、半影虚线圈）、svd_equator（天赤道、天极）、svd_galactic（银道、银极、银心）、svd_milkyway（银河两条边）、svd_cnsbounds（星座边界）、svd_cns（星座连线、名字或缩写，名字放在连线框中间）、柱面投影过图边时折开的 split_*，都按原来的 X 调用顺序记成绘图清单；换字体、换颜色、换线型是 hook，文字用界面的字体量宽（SVDraw.extents）。GUI 剩 sv_render 和这几个函数的同名包装 |
| 星空视图（skyviewmenu），网格、地平线、罗盘、目镜 | 33 | data/skydraw.h：svd_grid（自动或按输入的步长画地平或赤道网格，跟显示坐标系不同时换算，网格标注是转过角度的字，交给界面用网格字体画，hook SVH_ROTSTR；用了的步长交回界面填进两个输入框）、svd_hznmap / svd_hznProfile（地平线轮廓，地平柱面和赤道柱面时把地平下填黑；轮廓数据由界面的 hznmenu 给，回调）、svd_compass（Z/R 和 N/E 两个十字）、svd_eyep（目镜：圆的、方的，实心或空心，带转角；目镜表由界面的 skyeyep 给，最大那个交回去给打印标签用）。椭圆是 hook SVH_ELLIPSE（XPSDrawEllipse 带转角，绘图清单没有这种）。EyePiece 结构挪到 data/（SVEyePiece）。GUI 剩 sv_hznOpOk、取输入框的字、各函数的同名包装 |
| 星空视图（skyviewmenu），天体符号 | 35 | data/skydraw.h：svd_draw_obj（原 sv_draw_obj 和它的 sv_drawBin、sv_drawComet、sv_draw_pl：每类天体的符号——星的实心圆、双星的横线、星系的斜椭圆、疏散星团的点圈、行星的位相、彗星的尾巴、卫星的鸟形等，按大小和"只画点"选画法）。原版把要画的点、圆弧、线段、方框攒在静态缓存里，换 GC、攒满或叫它冲掉时一次画出，缓存要跨调用、跨窗口留着，现在是 SVObjCache，界面留一个。GC 在绘图清单里是编号（sv_gcnum：0 到 2 是 sv_gc、sv_strgc、sv_cnsgc，其余按出现先后编）。绘图清单加了 DL_FILLARCS、DL_RECTS、DL_FILLRECTS。GUI 剩 sv_draw_obj / sv_draw_obj_x 的同名包装（卫星视图换视场参数时不再改全局变量，改传 SVView） |
| 星空视图（skyviewmenu），名字标注 | 36 | data/skydraw.h：svd_label（原 draw_label：名字和 / 或星等写在符号左边或右边，"Ori Alpha"、"Cyg Omicron2-31" 这种名字有希腊字体时画成希腊字母加上标数字，卫星在地影里加方括号）、svd_greeklabel（原 chk_greeklabel）。希腊字的颜色跟着天体的 GC 走（hook SVH_GCFG：界面 XGetGCValues 再 XSetForeground）。OBJF_* 标注标志从 GUI 的 skylist.h 挪到 data/skydraw.h。GUI 剩 draw_label 的同名包装 |
| 星空视图（skyviewmenu），画全部天体 | 37 | data/skydraw.h：svd_allobjs（原 draw_allobjs：扫数据库和视场星，分成视场星、深空、恒星、太阳系四类，太阳系天体由远到近画，然后每类按星等给常驻的和最亮的几个标注）、labelSide（标注放左边还是右边：首选那边跟已画的标注重叠、另一边不重叠就换边）。界面要回答的经 SVAllObjs：某天体在不在屏上和位置大小（sv_dbobjloc，它还看过滤和地平线设置）、天体的 GC（objGC）、X 的 Region（标注占的地方，XRectInRegion 等，照旧用 X 算）。各类"标注最亮几个"的滑块值、标注选项、只画点、视场星都作为输入。GUI 剩 draw_allobjs 的同名包装；轨迹天体（tobj_display_all，画轨迹靠界面的 tr_draw）还在界面 |
| 星空视图（skyviewmenu），筛选、在屏判断、轨迹、标记 | 39 | data/skyfilter.h：SVFilter（原 skyfiltmenu.cpp 的 type_table、fclass_table 和三个星等上限、星等步长），svf_filter_ok_d / svf_bright_ok_d（类型、类别开着并且可能够亮），svf_initautomag_d（读 AutoMag 资源、按视场排序，消息同原版）、svf_automag_pick（按视场挑一行）；data/skydraw.h：svd_hznOpOk（地平线遮挡）、svd_precheck（不用 s_* 字段的粗筛：日期范围、筛选、粗算在不在屏上）、svd_dbobjloc（原 sv_dbobjloc：更新位置、星等上限、常驻标注不受星等限制、算位置和直径、符号部分露出也算）、svd_trailobjloc、svd_trail（tobj_display_all 里一条轨迹：常驻标注、可见的线段，跨柱面接缝拆两段；画线和时间刻度仍是界面的 tr_draw，经 SVH_TRDRAW 钩子）、svd_drawtm / svd_drawm（两种指针标记）；TSky 挪进 data/skydraw.h。界面剩筛选对话框、轨迹对话框、trail 链表、警告消息。tests/sky_test.cpp 加测，view_shots 加 SkyViewUp_trail |
| 求解（srchmenu） | 40 | data/solver.h：SolverState（原 srch_max/min/solve0/binary 的函数内静态量和 tmscalled、tmlimit），slv_max / slv_min / slv_solve0 / slv_binary 函数体照搬；界面留表达式编译和对话框。tests/tools_test.cpp |
| 近距对（closemenu） | 40 | data/closepairs.h：CPBand、CPPair，cp_init_bands / cp_find_close / cp_free_band（按赤纬分带、排序、找对），cp_lines（列表每行的文字）、cp_count_msg；进度条经回调。界面留对话框和列表控件 |
| 轨迹（trailmenu），时间刻度和设置 | 40 | data/trts.h 加 TrState 等，data/trailtimes.cpp：trt_stamps（do_trails 中间按步长排时间和标注）、trt_step（原 tStep）、trt_fmtres / trt_crackres（tr_setres、tr_getres 的格式化和解析）。界面留对话框 |
| 站点（sites） | 40 | data/sitesfile.h：Site 挪进来，sf_read_file / sf_more / sf_cmpf / sf_abbrev / sf_search（glob 查找）/ sf_writeline。界面留站点对话框 |
| 图库（gallerymenu），索引 | 40 | data/gallery.h：GalIndex，gl_readCatalogs / gl_read1Catalog（读 .gly）、gl_sort、gl_opfind、gl_trimws。界面留图片和列表 |
| 星空图像工具（skyip），对比度和缩放 | 41 | data/imtools.h：SIContrast（原 skyip.cpp 的 lopix、hipix、histo、h_mini/maxi/peaki、colormap、ngray、want_inv、wims；gamma 滑块和 Reverse 开关的值由界面拷进拷出），sic_build_histo / sic_build_colormap / sic_defContrast（读 XELOGLUT、XEHIGLUT、XEGAMMA）/ sic_mcontrast、sharper、duller、narrow、wide、full、brighter、darker / sic_wholeStats；sic_setMag / sic_chooseMag（缩放栈，写进 SVImage）；ZM_Undo 挪进来。界面剩对话框、画直方图、放大镜、切片、测光、WCS 求解。BUGFIXES 29 |
| 图像配准（imregmenu） | 41 | data/imtools.h：StarPair、XForm，imr_find2dXform / imr_imXform / imr_wcsXform。界面留点星的步骤和对话框 |
| FITS 观测时间（skyfits） | 41 | imt_fitsObs（JD、EPOCH、DATE-OBS 几种写法）。界面留文件对话框和 FITS Watch |
| 主窗口换站点、外部文件 | 41 | data/mainview.h：mv_setsite_ll / mv_setsite_tz（mm_setsite 的位置和 TZ 两步）、mv_ext_scan（ext_readnext 读一行时间经纬度）。界面留站点名标签、刷新、文件对话框 |

## 接 cowkit_x11 时缺的函数（05 已补）
拿 CowKit 0.37.22 核对时缺 4 个：XQueryTextExtents（13 处）、XCopyGC（2）、XDrawPoints（1）、XDrawRectangles（1）；真链上以后又缺 XGContextFromGC、XGetSubImage。6 个都补进了猫包 0.37.23.01（third_party/cowkit_0.38.00/CHANGES.md），每个都和真 X server 对过。

