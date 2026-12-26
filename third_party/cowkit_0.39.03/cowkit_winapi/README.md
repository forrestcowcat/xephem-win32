# YOURS · 把一个 Windows 程序的源码编到 Linux 上（CowKit 0.39.03）

    set(YOURS_PLATFORM xcb CACHE STRING "")                  # 不走 Qt；qt 也行
    include(third_party/cowkit_0.39.03/cowkit_winapi/cowkit_winapi.cmake)
    add_executable(app ...)
    target_compile_definitions(app PRIVATE UNICODE _UNICODE)
    target_link_libraries(app PRIVATE CowKit::WinApiMain CowKit::WinApi)   # WinMain 或 wWinMain
    cowkit_winapi_rc(app app.rc)            # 有 .rc 才要；windres 在 binutils-mingw-w64-x86-64 里
    cowkit_winapi_spellings(app)            # 源码写 <CommCtrl.h> 这种大小写才要
    cowkit_winapi_first(app)                # main 之前就调 Windows 的才要
    target_link_libraries(app PRIVATE CowKit::WinApiDrives)              # 要 C:\、Z:\ 这种路径的才要
    target_compile_options(app PRIVATE "SHELL:-include msvcrt.h")        # 用了 _itow、不带长度的 swprintf 才要

编好了打包给别人：deploy/deploy_yours.sh（0.39.03），出文件夹、.tar.gz、.deb；样板是两个项目里的 deploy/deploy_linux.conf。

样板：XEphem 的 GUI/win32/win32.cmake，Nestopia 的 cmake/nestopia_win32_linux.cmake。64 位 Linux 的 `long` 是 8 字节，Windows 是 4：源码里拿 long 当 LONG、DWORD 用的地方要改。
没做的函数会在终端打一行 `NOT PORTED YET: 名字`。环境变量：YOURS_RHI=off 不走显卡，YOURS_RHI=software 准用 CPU 的 Vulkan。

desk/ 是给没有窗口管理器的系统（安卓）用的桌面，不要 Qt：0.39.02 起只有五个头文件，里面 NOT PORTED YET，没有东西用它，也不参加编译。Forrest 说先放一放。

---

# YOURS W8 前半 · 小函数、走网络接 X server

> **主线，CowKit 0.38.06**：底是 0.38.05（W7）。改了什么、测了什么见 CHANGES.md。

连 X server（Linux 或 WSL 里，不走 Qt）：

    cmake -S cowkit_winapi -B build-x -DYOURS_PLATFORM=xcb -DYOURS_TESTS=ON
    cmake --build build-x
    DISPLAY=主机:0 build-x/hellowin

WSL 自带的窗口（WSLg）不用设 DISPLAY。YOURS_RHI=off 可以强制不走显卡。

Windows 对照，里面有全部七组测试，以前各档的脚本都不用再跑：

    python "D:\BaiduNetdiskDownload\YOURS-W8.py"

---

# YOURS W7 · 列表视图、提示框、进度条、子类化

> **主线，CowKit 0.38.05**：底是 0.38.04（W6）。改了什么、测了什么见 CHANGES.md。下一档 W8：打开文件、ShellExecuteW、WSAAsyncSelect、剩下的小函数。

- 新文件都在 comctl32/：subclass.cpp、listview.cpp（带表头）、tooltip.cpp、progress.cpp。头文件是 include/commctrl.h。
- 所有消息经过 core/state.h 的 callWindow，先走子类再到窗口自己的过程。
- 后端多一个函数 workArea（屏幕可用的地方），和 pointerAway（鼠标离开了程序的窗口）。Window::tip 的窗口后端要当提示框开：不抢键盘、不接鼠标。
- controls.cpp 的 serve 按种类分派，新控件加一行。

Windows 对照，里面有全部六组测试，以前各档的脚本都不用再跑：

    python "D:\BaiduNetdiskDownload\YOURS-W7.py"

---

# YOURS W6 · 输入框、下拉框、剪贴板

> **主线，CowKit 0.38.04**：W6 在主线做的，底是 0.38.03（W5）。下一档 W7（子类化、ListView、提示框、进度条）从这一版开始。改了什么、测了什么见 CHANGES.md。

- user32/edit.cpp 是 EDIT，user32/combo.cpp 是 COMBOBOX（只有 CBS_DROPDOWNLIST），user32/clipboard.cpp 是剪贴板和 GlobalAlloc 一族。都用 YOURS 自己的 GDI 画。
- 后端多两个函数（core/backend.h）：copyText、pasteText，文本用 \n 换行；\r\n 的转换在公共部分。
- core/state.h 多两个：wantsText（键盘该不该出来）、caretBox（光标在哪里）。
- xcb 等剪贴板回答时，别的事件先存着（xcb/window.cpp 的 waitFor），不丢。
- 新控件要在 controls.cpp 登记四处：proc、registerControls、pointerMessage（双击）、acceptsPointerFocus（点了给焦点）。

Windows 对照：下载 YOURS-W6.py 后在黑猫 PowerShell 运行一行。里面有全部五组测试，W5 的脚本不用再跑。

    python "D:\BaiduNetdiskDownload\YOURS-W6.py"

它在 G:\dev 下新建文件夹，交回 yours-w6-win.zip。跑的时候会用一下剪贴板，原来的文字会放回去。

---

# YOURS W5 · XEphem 菜单与对话框导航

> **主线，CowKit 0.38.03**：W5 已合入，另改两处（菜单的勾改成画的；失去焦点时放开所有按键），见 CHANGES.md。XCB 在主线跑过 14/14。下一步从这一版开始。下面是 W5 原来的说明。

CowKit 0.38.01 加 W4b 为基线。完整包包含此前各档。增量 diff 在 cowkit_winapi_w4b 根目录用 patch -p1 应用。仅修改 cowkit_winapi，未动版本号、应用源码或原有安卓桌面。Windows 对照暂缓，本包用于评审。

## 公共实现

Linux Qt 构建的全局函数按 nm -C 去掉内部命名空间和 main 后共 151 个。W5 新增 30 个入口，各自覆盖本阶段用到的子集。

- user32/menu.cpp 管理菜单树、子菜单、命令 ID 和位置，支持插入到末尾、解绑、递归释放、禁用、勾选和单选。支持 MENUITEMINFOW 基本字段。CreateWindowExW 的顶层菜单与子控件 ID 分开存放。
- 菜单栏占用顶部 23 个逻辑像素。公共 GDI 保留客户区和视口的相对坐标，Qt 与 XCB 同时调整点击和滚轮坐标。菜单和弹出层用 YOURS GDI 绘制。TrackPopupMenu 支持鼠标、方向键、助记键、回车、Esc、TPM_RETURNCMD、TPM_NONOTIFY 和基础子菜单。通过 WM_INITMENUPOPUP、WM_MENUSELECT、WM_EXITMENULOOP 通知宿主。普通选择在退出菜单循环后投递 WM_COMMAND。
- user32/dialog.cpp 实现加速键表、队列按键状态、IsDialogMessageW 的 Tab 和 Shift+Tab、组内方向键、默认按钮、回车和 Esc。MessageBoxW 复用现有窗口、STATIC、BUTTON 和消息泵，支持 MB_OK、MB_OKCANCEL、MB_YESNO。光标支持箭头、等待、十字、移动、手形和帮助。Qt 和 XCB 分别映射到宿主光标。
- 两端 smoke.cpp 都增加菜单栏点击和客户区子窗口命中测试。tests/menu_test.cpp 使用同一份 Win32 测试源码。Windows 比对通用菜单状态、加速键和对话框导航。仅 YOURS 自动注入嵌套菜单、取消、返回 ID、普通命令、组合键与模态框操作。Windows 参考截图截取客户区，Linux 额外展示自绘菜单，不能逐像素直接比较。

## 当前限制

NOT PORTED YET 包括超出宿主窗口边界的独立弹出层、长菜单滚屏、完整鼠标悬停级联、多列布局、菜单自绘和位图、资源模板、完整系统菜单和输入法。弹出层在宿主表面内绘制，超长条目可能被裁剪。消息框固定尺寸，长文本布局、图标和提示音未对齐。GetKeyState 仅跟踪队列中取出的按键按下状态。XCB 的空光标恢复继承，尚未实现不可见光标。未核对真实 Windows 消息顺序、DPI、系统级抓取和 XEphem 整体兼容性。

## 验证

Linux 直接 GCC 编译，-Wall -Wextra -Werror，ASan 关闭泄漏检测，UBSan 遇错停止。原始记录在 tests/linux-w5.log。

- Qt 6.8.2 offscreen 普通和 ASan+UBSan 各 15/15，含原 7 项与四组控件的显示和隐藏模式。离屏平台会提示不支持系统鼠标捕获。
- Linux 上复用现有安卓桌面，ASan+UBSan 下 1、1.25、2 倍缩放加四组控件共 7/7 通过。
- XCB 部分构建普通和 ASan+UBSan 各通过 4 个隐藏测试。缺少 FreeType 与 Fontconfig 开发头文件，隔离测试文字入口触发即终止，临时桩未打包。没有可用 X Server，off 与 software 窗口测试返回 77 跳过。完整 XCB 需要主线复测。
- menu_test 对象与 YOURS 匹配 59 个符号，链接后这些符号未解析数为 0。未检查 XEphem 目标文件。
- 采集脚本 Linux 自检四组 MATCH，ZIP 校验通过。未运行 CMake、原生 Windows、WSL、Android 真机或 XEphem，未生成 APK。

## 以后采集

独立脚本 YOURS-W5.py 内含从 W4 到 W5 的四组测试和参考输出。下载后在黑猫 PowerShell 运行一行即可。

    python "D:\BaiduNetdiskDownload\YOURS-W5.py"

脚本使用 G:\dev 下独立目录和 VS 2026 Community x64，输出 yours-w5-win.zip。启动失败保留 launcher.log。脚本不上传数据。完整源码中另有 cowkit_winapi/tests/collect_w5.py。

## 主线复测

在完整包根目录执行。XCB 需要完整依赖和可用 X Server。

    cmake -S cowkit_winapi -B build-w5-qt -DYOURS_PLATFORM=qt -DYOURS_TESTS=ON
    cmake --build build-w5-qt -j
    QT_QPA_PLATFORM=offscreen ctest --test-dir build-w5-qt --output-on-failure
    cmake -S cowkit_winapi -B build-w5-xcb -DYOURS_PLATFORM=xcb -DYOURS_TESTS=ON
    cmake --build build-w5-xcb -j
    ctest --test-dir build-w5-xcb --output-on-failure
# YOURS W4b · XEphem 列表框

从 CowKit 0.38.01 的 W4a 交付版继续。完整包包含 W4、W4a 和本次 W4b。增量 diff 对上次的 cowkit_winapi_w4a 根目录执行 patch -p1。只修改 cowkit_winapi。主线版本、现有安卓桌面、两个 window.cpp 和应用源码保持原样。

## 本轮范围

公共层 user32/listbox.cpp 通过 YOURS GDI 绘制 LISTBOX，复用 W4a 的窗口滚动条。注册、焦点和双击识别都在公共层。Qt 和 XCB 的 smoke 各增加一次实际宿主事件注入用例。Win32 公开函数仍为 121 个，新增的 21 条消息由窗口过程处理。

- 内容与检索包括 LB_INITSTORAGE、LB_ADDSTRING、LB_GETCOUNT、LB_GETTEXT、LB_GETTEXTLEN、LB_RESETCONTENT、LB_FINDSTRINGEXACT。精确查找从指定项的下一行开始，末尾回绕，忽略大小写。
- 选择与焦点包括 LB_GETSEL、LB_SETSEL、LB_GETSELCOUNT、LB_GETSELITEMS、LB_SETCURSEL、LB_GETCURSEL、LB_SETCARETINDEX、LB_GETCARETINDEX。
- 视图包括 LB_GETTOPINDEX、LB_SETTOPINDEX、LB_GETITEMHEIGHT、LB_GETHORIZONTALEXTENT、LB_SETHORIZONTALEXTENT、LB_ITEMFROMPOINT。
- 支持单选、LBS_MULTIPLESEL、基础 Ctrl 和 Shift 扩展选择、LBS_NOSEL、LBS_NOTIFY。方向键、翻页、空格、滚轮、滚动条、WM_SETFONT 和窗口缩放均接入。通知用 WM_COMMAND 传 LBN_SELCHANGE 和 LBN_DBLCLK。程序设置选择时不发选择通知。
- NOT PORTED YET 包括拖动框选、按字符逐键搜索、排序、变高与自绘列表、完整区域设置比对。当前大小写折叠取决于 C 运行库的 towlower。固定初始行高 18，显式设置字体后由 GDI 度量。保留请求高度并显示部分行，未实现缺省的整行高度取整。边框绘制在客户区内。双击沿用 500 ms 和 4 像素阈值。

## 本地验证

Linux 直接使用 GCC -Wall -Wextra -Werror。详细输出见 tests/linux-w4b.log。ASan 关闭泄漏检查，UBSan 遇错停止。

- Qt 6.8.2 offscreen 普通、ASan+UBSan 各 13/13。包含 7 项原有回归，以及 W4、W4a、W4b 各自的显示与隐藏两种模式。离屏插件不能做真正的系统鼠标捕获。
- 通过 Linux 上已有安卓桌面跑 ASan+UBSan，三个缩放档 1、1.25、2 和三组控件测试共 6/6。未构建 APK。
- XCB 部分构建，普通、ASan+UBSan 各通过三个隐藏测试。缺 FreeType 和 Fontconfig 开发头文件，文字调用在隔离测试中会立即终止，临时桩未打包。缺 X Server，两种呈现方式都跳过（77），完整 XCB 待主线复测。
- 列表框隐藏模式测试含 70,001 行实际滑块拖动跨过 65,535，检查松手后索引、回调里销毁控件、调整高度后滚动条显隐。Qt 窗口测试额外检查点击、双击和焦点。tests/listbox_test.cpp 只在 YOURS 注入部分输入事件，Windows 仅对照共用步骤。
- listbox_test 匹配 30 个 YOURS 符号，已匹配项链接后未解析数为 0。尚未审计 XEphem 目标文件。未跑 CMake、Windows、WSL、安卓真机或 XEphem。Windows 禁选行为和消息顺序待对照。

## 延后采集

独立脚本 YOURS-W4b.py 自带三组源码及 Linux 参考记录。本地自检三项 MATCH。Windows 有空时用黑猫 PowerShell 执行一行即可。

    python "D:\BaiduNetdiskDownload\YOURS-W4b.py"

脚本在 G:\dev 下新建目录并加载 VS 2026 Community x64，返回 yours-w4b-win.zip。启动失败保留 launcher.log。不会上传数据。完整包中另有 tests/collect_w4b.py，可在已加载 Visual Studio 环境时直接运行。

## 主线复测

从完整包根目录运行。XCB 需要完整依赖和可用 X Server。

    cmake -S cowkit_winapi -B build-w4b-qt -DYOURS_PLATFORM=qt -DYOURS_TESTS=ON
    cmake --build build-w4b-qt -j
    QT_QPA_PLATFORM=offscreen ctest --test-dir build-w4b-qt --output-on-failure
    cmake -S cowkit_winapi -B build-w4b-xcb -DYOURS_PLATFORM=xcb -DYOURS_TESTS=ON
    cmake --build build-w4b-xcb -j
    ctest --test-dir build-w4b-xcb --output-on-failure
# YOURS W4a · XEphem 滚动条

基线为 CowKit 0.38.01 加 W4。完整包包含 W4。增量 diff 从上一次交付的 cowkit_winapi_w4 根目录用 patch -p1 应用。只改 cowkit_winapi，保留主线版本和安卓桌面。Windows 原生对照按 Forrest 要求延后，本包供集成评审。

## 改动

- 新增 SetScrollInfo、GetScrollInfo、GetScrollPos、SetScrollPos、ShowScrollBar 和 ScrollWindowEx。Linux Qt 对象里共 121 个公开 Win32 函数名。数量不代表相应 API 全部参数和边界行为已经兼容。
- 公共 user32/scroll.cpp 用 YOURS GDI 绘制 WS_HSCROLL、WS_VSCROLL 和独立 SCROLLBAR。窗口保留外部尺寸，客户区和 WM_SIZE 扣除每条 17 像素。滑块提供 32 位 SIF_TRACKPOS。收到 WM_HSCROLL 或 WM_VSCROLL 的应用负责确认新位置。窗口条 lParam 为零，独立控件传 HWND。
- ScrollWindowEx 使用重叠安全的 BitBlt。支持裁剪、暴露矩形、斜向滚动的 L 形输出区域、SW_INVALIDATE、SW_ERASE 和基本子窗口移动。内部重绘沿用合并包围盒，可能多画。
- 两个后端的 window.cpp 均未改。共用窗口树、客户区、消息和绘制，分别补了 qt/smoke.cpp 和 xcb/smoke.cpp 的宿主点击用例。未接入 W4b。

## 本轮验证

- Linux GCC 直接构建，-Wall -Wextra -Werror。Qt 6.8.2 offscreen 普通、ASan+UBSan 各 11/11。含原 7 项、W4 和 W4a 各两种模式。鼠标抓取由 offscreen 模拟，不能证明系统级捕获。ASan 未开泄漏检测。
- Linux 复用已有 Android 桌面，ASan+UBSan 下 1、1.25、2 倍缩放及两个控件测试共 5/5。
- XCB 部分构建，普通和 ASan+UBSan 各通过 controls_test --hidden、scroll_test --hidden。缺 FreeType 和 Fontconfig 开发头文件，隔离测试在文字入口用触发即终止的临时桩，不随包交付。没有可用 X Server，off、software 真窗口测试都跳过（77）。主线仍需跑完整 XCB。
- tests/linux-w4a.log 附运行记录。scroll_test 对象匹配 25 个 YOURS 符号，链接后其中 0 个未解析。未核对 XEphem 自身目标文件。采集脚本只做了 Linux 自检，两项 MATCH。
- 未跑 CMake、Windows、WSL、安卓真机或 XEphem。NOT PORTED YET 包括按住箭头自动重复、完整非客户区消息、平滑滚动、插入符联动、按系统 DPI 取条宽、GetScrollBarInfo。部分遮挡、极小窗口、裁剪边界和同步回调仍需原生对照。

## 以后再跑 Windows

下载独立脚本，在黑猫 PowerShell 只运行下面一行。它自带两轮测试源，使用 G:\dev 下的新目录和 VS 2026 x64。

    python "D:\BaiduNetdiskDownload\YOURS-W4a.py"

返回 yours-w4a-win.zip。启动失败时保留 launcher.log。已有开发环境的用户也可从完整包运行 python cowkit_winapi\tests\collect_w4a.py。脚本不上传数据。Windows 只对照公共测试，非客户区鼠标拖动需另行人工检查。Linux 的模拟拖动不在 Windows 上注入。

## 主线复测

从完整包根目录执行。XCB 需安装开发头文件并连接 X Server。

    cmake -S cowkit_winapi -B build-w4a-qt -DYOURS_PLATFORM=qt -DYOURS_TESTS=ON
    cmake --build build-w4a-qt -j
    QT_QPA_PLATFORM=offscreen ctest --test-dir build-w4a-qt --output-on-failure
    cmake -S cowkit_winapi -B build-w4a-xcb -DYOURS_PLATFORM=xcb -DYOURS_TESTS=ON
    cmake --build build-w4a-xcb -j
    ctest --test-dir build-w4a-xcb --output-on-failure
# YOURS W4 · XEphem 的 BUTTON 和 STATIC

起点为 CowKit 0.38.01。W3g 已在主线中。本包保持 VERSION.txt 不变，只改 cowkit_winapi/。完整包直接解压。只用增量时，在原版 cowkit_0.38.01 根目录执行以下命令。

    patch -p1 < ../cowkit_winapi_w4.diff

## Forrest 在 Windows 采集一次

单独下载 YOURS-W4.py。在黑猫 PowerShell 中运行一行，无需先解压完整包。

    python "D:\BaiduNetdiskDownload\YOURS-W4.py"

使用现有 x64 cl.exe 或 VS 2026 Community 的 Launch-VsDevShell.ps1。在 G:\dev 下创建独立目录，编译原生 Windows 测试并短暂显示测试窗口。请勿遮挡窗口或抢焦点。回传 yours-w4-win.zip。若没生成 ZIP，请保留 launcher.log。脚本不上传文件。

也可在原生 x64 VS Developer PowerShell 进入完整包根目录运行 python .\cowkit_winapi\tests\collect_w4.py。用系统 SDK 构建，子控件关闭主题。结果包含编译日志、客户区 controls.png、WM_COMMAND 顺序、WM_DRAWITEM 与 WM_CTLCOLORSTATIC 诊断及差分。0 表示测试及命令记录匹配，1 表示命令记录不同，2 表示编译、运行或采集不完整。绘制次数和像素另外对比，不计入 MATCH。

## W4 验收清单

| 验收项 | 已验证 | 主线或真机待核 |
|---|---|---|
| 公共层 | user32/controls.cpp 用 YOURS GDI 绘制，状态随 HWND 释放，不占 GWLP_USERDATA | 两端 CMake 全量构建 |
| BUTTON | 普通、默认、手动/自动复选、自动单选互斥和 WS_GROUP 隔离、空格、点击、拖出取消、禁用与丢失捕获 | Windows 顺序与按下反馈 |
| BS_GROUPBOX、BS_MULTILINE | 经典灰、分组框、显式换行，分组框空白处穿透 | 字体尺寸和布局 |
| BS_OWNERDRAW、SS_OWNERDRAW | 父窗口 WM_DRAWITEM，验证控件 ID、类型、HDC、按钮 ODS_SELECTED，支持通知里销毁控件 | 对比原生 action、state、焦点 |
| STATIC | SS_NOTIFY、SS_CENTER、SS_CENTERIMAGE、SS_ENDELLIPSIS、SS_ETCHEDHORZ、位图、WM_CTLCOLORSTATIC、WM_SETFONT/GETFONT | 真机颜色、文字测量与图片位置 |
| 双后端输入 | 共用命中测试、静态通知不抢焦点，Qt 和 XCB 都调用公共函数。两端 smoke 都增加了注入测试 | XCB 真实窗口、XPutImage 和 Vulkan |
| 主线接口 | 增加 MoveWindow、GetDlgCtrlID、DrawFocusRect。测试目标实际依赖的 41 个提供方符号全部解析 | XEphem 全量目标链接后再审 |

## 实测与限制

- Linux GCC、Qt 6.8.2 offscreen。直接按源文件列表编译，-Wall -Wextra -Werror。普通、ASan+UBSan 各 9/9，含 7 个旧用例及 controls_test 的可见和隐藏模式。Qt smoke 包含真实 QMouseEvent 注入。offscreen 平台不支持系统鼠标抓取，程序内部捕获状态另有断言。关闭了泄漏检测。
- 复用主线安卓桌面，Linux 下 ASan+UBSan 的 1、1.25、2 倍缩放 smoke 和 W4 控件测试均通过。复用相同源码的已有桌面对象和资源，重编了主线修正过的 androidDesktop_qt.cpp。没有改桌面。没有在手机上运行。
- XCB 仅局部验证。已编译 xcb/window.cpp、spans、shapes、screen、mi 和 Win32RHI。缺少 FreeType、fontconfig 开发头，临时测试链接中不可调用的字体入口一旦触发便中止，未放入交付包。隐藏模式普通及 ASan+UBSan 都通过，覆盖消息、捕获、状态、位图、父窗口自绘及像素读回。环境禁止 Xvfb 建立 Unix 套接字，两个 xcb_smoke 均返回 SKIP 77。完整 XCB、字体、上屏及外部事件仍待主线实测。
- 未在当前环境配置 CMake，未跑 Windows、Android、WSL，未编译 XEphem，未验证实际 APK。测试依据 yours_w4_w8_xephem.md 的接口清单。当前交付只含 W4。NOT PORTED YET 包括 HICON 像素绘制（只能存取句柄）、完整助记键、主题与无障碍行为、对话框默认键导航。分组框与多行文字采用基础布局。静态通知双击使用 500 ms、4 像素阈值。自绘重绘使用 ODA_DRAWENTIRE，未细分全部原生动作。
- tests/linux-w4.log 保存实测结果。Qt 输出的 controls.png 是测试客户区。截图不包含桌面边框。tests/controls-w4-linux.txt 为同一程序产生的命令基线。

## 主线双端复测

在完整包根目录执行。需要 Qt 6 Widgets、CMake、C/C++ 编译器、X11 协议头、libxcb、FreeType、fontconfig 开发包，XCB 测试需要可用 X server。建议使用不带窗口管理器的 Xvfb。检查输出，SKIP 不算通过。

    cmake -S cowkit_winapi -B build-w4-qt -DYOURS_PLATFORM=qt -DYOURS_TESTS=ON
    cmake --build build-w4-qt -j4
    QT_QPA_PLATFORM=offscreen ctest --test-dir build-w4-qt --output-on-failure
    cmake -S cowkit_winapi -B build-w4-xcb -DYOURS_PLATFORM=xcb -DYOURS_TESTS=ON
    cmake --build build-w4-xcb -j4
    xvfb-run -a ctest --test-dir build-w4-xcb -V

要查实际缺口，在非 LTO 构建上用下面脚本对目标文件和静态库做精确符号核对。脚本先按未修饰的原始符号名做集合运算，再显示可读的 C++ 名字。Other dependencies 包括运行库和第三方库，需结合真实链接错误逐项判断。当前脚本面向 Linux ELF 的 nm 和 c++filt，不能代替最后的链接。

    python3 cowkit_winapi/tests/audit_symbols.py --objects build-w4-qt/CMakeFiles/controls_test.dir/tests/controls_test.cpp.o --providers build-w4-qt/libcowkit_winapi.a --linked build-w4-qt/controls_test

XEphem 接线后，把 --objects 换成实际 GUI/win32 和 cowkit_motif 对象，把 --providers 换成相应库。链接失败时省略 --linked，再与链接器未解析符号表核对。不要靠名字扫描结果增加空实现。

## 下一步按 XEphem 排期

- W4a 处理窗口自带滚动条、GetScrollInfo、SetScrollInfo、GetScrollPos 和 ScrollWindowEx。W4b 处理列表框、LBS_NOSEL 和 LB_FINDSTRINGEXACT。每档另取 Windows 记录。
- W5 菜单、对话框导航、光标。W6 EDIT、下拉列表式 COMBOBOX、剪贴板。W7 子类化、ListView 报表与虚拟数据、提示框和进度条。W8 原生文件选择、ShellExecuteW、WSAAsyncSelect 及其余入口。
- XEphem 优先使用 XEPHEM_DRAW=GDI。主线负责平台开关、接入应用及 APK。打印与 FIFO 遥控为 NOT PORTED YET。Consed 和 RichEdit 后排。

---

# YOURS W3g · Your Old USER32, Recompiled from Source

> **主线，CowKit 0.38.01**：W3g 已合入。W4 从这一版开始。控件写在公共部分（user32/、comctl32/），用 YOURS 自己的 GDI 画，不要写进 qt/：
> 不走 Qt 的后端 xcb/ 用的是同一份。改了 qt/window.cpp 的行为，xcb/window.cpp 也要改；两边都要跑（xcb 用 `-DYOURS_PLATFORM=xcb`，要有 X server）。
> 第 465 行那处主线已修。下面是 W3g 原来的说明。

基于 CowKit 0.37.44.00，版本不变。增量仅涉及 cowkit_winapi/。完整包可直接解压，也可在 W3f 根目录执行 patch -p1 < ../cowkit_winapi_w3g.diff。

## W3f Windows 原生记录

4 个程序编译成功，5 项运行均返回 0。重绘区域为 (1,2,40,41)。先收到编号 96 和 32805 的消息，再收到退出码 17，marker=ok。两份消息记录均完整，和 Linux 基线仍有差异，因此采集器返回 1。W3g 没改 Windows 测试源码，不必重新采集。

## W3g 变更与验证

窗口定位时，在 WM_WINDOWPOSCHANGED 前用限定了脏区的 DC 向可见顶层或子窗口的父窗口发送 WM_ERASEBKGND。更新区域仍留给 WM_PAINT。若处理函数返回零，BeginPaint 通过 fErase 通知调用方，避免在没有新失效请求时重复发送擦除。子窗口移动时合并原位置和新位置，销毁时避免二次失效。qt_smoke 增加了通知次数和 fErase 检查。

用同一个 W3f Windows 回包逐行对照。msgtrace 在 57 条 Windows 记录中按序完全匹配的从 47 条升到 50 条，W3g Linux 共 58 条。transitions 在 56 条中从 43 条升到 47 条，Linux 共 55 条。计数用 SequenceMatcher，不计 PASS 行。完整比较要求所有记录和参数一致。差异包括顶层激活嵌套、客户区坐标及大小、定位标志、共享位图上子窗口额外的一次绘制和擦除。GDI 两端断言通过，400×200 图片仍有 2031 个 RGB 像素不同。见 tests/linux-w3g.log。

在解压后的根目录可以直接比较旧回包。下例假设把 ZIP 放在 G:\dev，实际使用时可换成回包所在路径。

    python .\cowkit_winapi\tests\compare_trace.py "G:\dev\yours-w3f-win.zip"

该命令只读两份消息记录，不解压到磁盘，也不执行包内文件。退出码 0 表示逐行一致，1 表示有差异，2 表示记录不完整或无法读取。已验证 W3e 截断包返回 2，W3f 返回 1。

Linux Qt 6.8.2 offscreen，复用已有 CMake 构建规则重编。普通和 ASan+UBSan 各 7/7。复用现有安卓桌面的普通和 ASan 各 10/10。严格 ASan+UBSan 仍有 9 项停在原桌面 androidDesktop_qt.cpp 第 465 行，未修改该文件。Linux 采集自检返回 0。未在 Windows、WSL 或 Android 真机运行 W3g，未生成 APK。尚未实现 W4。

## 手动采集

在 Windows 的 x64 VS Developer PowerShell 进入完整包根目录，需要 Python 3.9+、MSVC 和 Windows SDK。运行以下一条命令，不依赖 Qt 或 CMake。

    python .\cowkit_winapi\tests\collect_reference.py

使用 cl.exe 从纯 Win32 源码编译，运行 emptywin、msgtrace、 msgtrace --transitions、gditest、hellowin --verify。会短暂显示测试窗口，请勿抢焦点。每项运行限时 30 秒，编译限时 180 秒。每次新建独立目录，打印本地 yours-w3g-win.zip 路径。不会上传文件。压缩包只收日志、差异和绘图 PNG，日志可能含本机路径。即使失败也请保留 ZIP。退出码 0 表示各项完成且两个记录一致，1 表示完整但有差异，2 表示编译、运行或记录不完整。启动环境缺失会直接提示，无法生成 ZIP。

Linux 自检命令如下。输出明确标为 linux-check，不能当 Windows 对照。

    QT_QPA_PLATFORM=offscreen python3 cowkit_winapi/tests/collect_reference.py --linux-build build

## W4 计划（暂估，未实现）

首版完成 BUTTON 与 STATIC 基础行为。W4a 补滚动条与滚动通知。W4b 补列表框、多选和键盘导航。W4c 做组合回归并根据原生记录修正。首版加三个修订版，必要时按对照结果调整。

## W3c 增量

本轮仅改 cowkit_winapi。若主线已有 W3b，请只合入增量，保留主线桌面和版本号。

- hellowin 两窗共用的计数器同步重绘。修复截图中 A 左键 15、B 仍显示 14 的原因。关闭任意一窗后只刷新存活窗口。键盘文本只更新 A。
- 新增 hellowin --verify。向两个窗口发送固定消息，通过 WM_PAINT 实际使用的两行文字检查计数，先 14/9/720，再 15/9/720。验证窗口间坐标往返，再关 A，B 滚轮减为 600。只验证消息、绘制字符串与存活状态，不做字体像素比对。
- 新增 MapWindowPoints、SetLastError 和 HWND_DESKTOP。覆盖多个点、负坐标、零偏移、无效句柄和屏幕端点。未支持镜像窗口，返回 0 并标记错误 120。语义参考 https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-mapwindowpoints
- 修复两个不相邻脏矩形合并后，中间子窗口被背景覆盖的问题。qt_smoke 检查对应像素。
- 测试平台为 Linux Qt 6.8.2 offscreen。复用 CMake 已生成的编译和链接规则，直接跑程序。普通 Qt 和 ASan+UBSan 各 6/6，复用原桌面常规和 ASan 各 9/9。原桌面严格 ASan+UBSan 1/9，其余八项停在原 androidDesktop_qt.cpp 第 465 行。详见 tests/linux-w3c.log。未重新配置 CMake，未实测 Windows、WSL、Android 或新版主线。W4 未开始。

### 消息对照

在包根目录跑下方 Windows 命令后，用 Python 3 比对。W3c 历史基线 tests/msgtrace-w3c-linux.txt 共 42 条事件。可传第二个参数替换基线。输入为纯 msgtrace 输出，支持 UTF-8 和带 BOM 的 UTF-16。退出码 0 表示记录一致，1 输出差异，2 说明输入无效或未完成。已用 Linux 记录制作测试样本，覆盖两种编码、单行差异、截断、空文件。未取得 Windows 标准答案。

    python cowkit_winapi/tests/compare_trace.py msgtrace-win.txt

## W3b 增量

本轮只动 cowkit_winapi。基线是 0.37.44.00 上的 W3a，已有新版猫包请只合入差分，不要覆盖主线桌面。

- 新增 GetCursorPos 的应用内实现。返回最近一次客户区指针或滚轮事件的屏幕坐标，首次事件前返回 FALSE。不能跟踪应用外的系统指针。队列为各条消息分别保存 MSG.pt，捕获窗口收到的移动坐标仍是有符号客户区坐标。
- 滚轮优先投递给有焦点的窗口。捕获转移、Qt UngrabMouse、禁用父窗口时处理捕获丢失。禁用时发送 WM_CANCELMODE，回调返回后检查句柄。测试覆盖回调中销毁窗口、焦点释放和重新启用。微软文档 https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-enablewindow
- Linux 复用 W3a 的 CMake 生成文件，按原编译和链接参数增量构建，直接运行各测试。当前环境没有重新配置 CMake。普通和 ASan+UBSan 各 5/5，桌面常规和单独 ASan 各 8/8。原桌面严格 ASan+UBSan 1/8，7 项停在同一个第 465 行。见 tests/linux-w3b.log。鼠标抓取测试使用模拟事件，只验证应用内的捕获路由。未在真机或新版主线验证。

## Linux 不带 Qt（CowKit 0.37.46.00）

xcb/ 是第二个平台层，跟 qt/ 实现同样的 15 个函数。窗口和输入走 xcb，画图用 X.Org 的 mi，字用 FreeType + fontconfig，上屏走 Win32RHI 的 Vulkan，不行就 XPutImage。中文输入先不做。控件（W4）用 YOURS 自己的 GDI32 和 USER32 画，写在公共部分，不进 qt/，两个平台层共用。

    sudo apt install -y build-essential cmake ninja-build libxcb1-dev libfreetype-dev libfontconfig-dev libvulkan1
    cmake -S cowkit_winapi -B build_yours -G Ninja -DYOURS_PLATFORM=xcb
    cmake --build build_yours
    ./build_yours/hellowin

YOURS_RHI=off 只用 XPutImage；YOURS_RHI=software 允许软件 Vulkan（测试用）。

## W3a 增量

- 修复共享表面的子窗口重绘。父窗口失效区域与可见子窗口相交时，将交集换算到子窗口继续失效。新增蓝色子窗口像素断言，检查整窗重画、隐藏恢复、调整大小和拖动后的内容。
- 桌面接管后通过 QWidget::mapToGlobal 获取当前客户区原点。ClientToScreen、ScreenToClient、GetWindowRect 与 GDI 裁剪共用该坐标。GetWindowRect 目前只表示客户区。未补完整非客户区、WM_MOVE 通知或任意程序设定 MDI 框的位置。
- 桌面测试现在用 Qt Test 在 QWindow 上注入触点，经过原 androidInput_qt，再查 Win32 消息。Direct Touch 下验证标题栏拖动、单击、650 ms 长按右击且不多发左击。Touchpad 模式验证双指平移产生滚轮。另查从原 MDI 框关闭客户区。测试使用独立临时配置。Android APK 不链接 Qt Test。

## 累计范围

- W0 类型和头文件，W1 单 UI 线程窗口和消息，W2 32 位内存 GDI，W3 接通 Qt 6 Widgets。core/ 无 Qt。顶层每个 HWND 使用一个 QWidget，子窗口在同一位图内裁剪、命中和绘制。BeginPaint/EndPaint 后更新，重新曝光能使用内存表面。
- hellowin 纯 Win32 源码，经典灰 A、B 两窗。A 用 YOURS.WantsText 属性申请输入，B 只接指针。接入键盘、已提交的输入法文本、鼠标和滚轮。程序自己调用 GetMessageW。qt/entry.cpp 用构建期入口改名包住 int main(int,char**)，在 main 返回前释放自建 QApplication，避免静态析构晚于 Qt 线程存储。
- Android 强制直接编入原来的 androidDesktop_qt、Input、Zoom、MiddleButton、UiScale、Wallpaper 和两个 3dr 桥等。调用 androidDesktopStart_qt()，让原事件过滤器收两个普通 QWidget。移动、切换、触摸、后台暂停和恢复由原桌面处理。使用原壁纸，单独的 YOURS 设置。无第二套桌面，无文件选择器，无全盘权限请求。
- 还缺 W4 及以后控件。NOT PORTED YET 只覆盖已接入的部分不支持分支，附录其余入口很多尚未声明或实现，不能直接编完整业务界面。只支持单线程、部分键值与样式、按矩形合并失效、有限的文字排版与裁剪组合、32 位 BI_RGB。尚未验证复杂焦点/输入法预编辑、完整非客户区坐标以及安卓真机上的多屏坐标。外部字体加载未做对照。

## W3a Linux 实测与复现命令

x64 GCC，Qt 6.8.2 offscreen，-Wall -Wextra -Werror。普通 Qt 5/5，ASan+UBSan 5/5。复用手机桌面的 Linux 构建常规 8/8，单独 ASan 8/8。测试包括 emptywin、msgtrace、gditest、qt_smoke、hellowin。qt_smoke 注入 Qt 事件，检查两个顶层和逻辑子窗口、左右键、滚轮、键入及中文提交、隐藏恢复、大小和关闭。桌面模式另查两个 MDI 框的重叠和切换。hellowin 离屏自测会激活桌面，确认两窗允许刷新并读取经典灰像素。offscreen 不支持系统级 raise 和鼠标抓取，不能替代物理输入。新增 touch_1、touch_1.25、touch_2，对应 100%、125%、200%。日志摘录见 tests/linux-w3a.log。

**留给主线**　复用原桌面的 Linux ASan+UBSan 严格模式仅 1/8。其余七项都在 cowkit_originals/android/androidDesktop_qt.cpp 第 465 行停止。Resize 过滤器把 QMainWindow 等直接 static_cast 成 QMdiSubWindow* 再查 frames_。建议用 qobject_cast<QMdiSubWindow*> 判空后再查。原文件未改。允许 UBSan 继续时 8 项都跑到结束，仍报上述问题。沙箱关闭了泄漏检测。无 Android NDK、Windows 或手机实测，未制作 APK。

从完整包根目录运行，需 CMake 和 Qt6 Widgets 开发文件，桌面复现还需要匹配的 Qt GuiPrivate 和 Qt Test 开发文件。

    cmake -S cowkit_winapi -B build
    cmake --build build -j4
    QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
    ./build/hellowin

    cmake -S cowkit_winapi -B desk -DYOURS_DESKTOP_TEST=ON
    cmake --build desk -j4
    QT_QPA_PLATFORM=offscreen ctest --test-dir desk --output-on-failure
    QT_QPA_PLATFORM=offscreen QT_SCALE_FACTOR=1.25 YOURS_SMOKE=1 YOURS_SCREENSHOT="$PWD/hellowin-linux.png" ./desk/hellowin

    cmake -S cowkit_winapi -B dsan -DYOURS_DESKTOP_TEST=ON -DCMAKE_CXX_FLAGS="-Werror -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie"
    cmake --build dsan -j4
    QT_QPA_PLATFORM=offscreen ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir dsan --output-on-failure

根项目默认关，单独测试 CowKit::WinApi 的组合已编过。默认全项目在本机缺 ALSA 开发包及其他模块要求的 Qt6GuiPrivate 独立配置。

    cmake -S . -B yours-only -DCOWKIT_WINAPI=ON -DCOWKIT_JUCE=OFF -DCOWKIT_ORIGINALS=OFF -DCOWKIT_MOTIF=OFF -DCOWKIT_BUILD_TESTS=OFF -DCOWKIT_QT=OFF
    cmake --build yours-only --target cowkit_winapi -j4

## Forrest 先跑 Windows 对照

在 W3g 解压根目录打开 VS Developer PowerShell，原生 SDK，无 v6 控件清单，窗口调用 SetWindowTheme。请回传 msgtrace-win.txt、退出码、gditest.png 和两窗客户区截图。失败也保留输出。tests/msgtrace-linux.txt 是 W1 无界面基线。对过消息顺序前不进 W4。

    cmake -S cowkit_winapi -B trace-win -A x64
    cmake --build trace-win --config Debug --target msgtrace gditest hellowin
    .\trace-win\Debug\msgtrace.exe 2>msgtrace-stderr.txt | Tee-Object msgtrace-win.txt
    $LASTEXITCODE
    .\trace-win\Debug\gditest.exe
    .\trace-win\Debug\hellowin.exe --verify
    $LASTEXITCODE
    .\trace-win\Debug\hellowin.exe

## WSL Ubuntu 24.04 和 S23+

仅检查了脚本 bash -n。默认 ~/Qt/6.12.0/android_arm64_v8a 和 gcc_64、~/Android/Sdk、NDK 27.2.12479018。需要 Qt 私有头、Ninja、JDK、SDK Build Tools 支持 zipalign -P 16。脚本用 Release 构建，找到唯一未签名 APK，zipalign，再用 apksigner sign 和 verify。首次 keytool 提示创建个人测试密钥密码，保存 ~/.android/yours-test.jks，更新要用同一把钥匙。勿发密钥或密码。

    bash cowkit_winapi/tests/run_android.sh
    ~/Android/Sdk/platform-tools/adb install -r build-android-yours/hellowin.apk

在手机打开 hellowin。拖标题栏让 A、B 叠放，从 Windows 菜单切换。Touch 选 Direct Touch，单击看 Left，长按看 Right，切到 Touchpad 模式再双指平行拖看 Wheel。点 A 输入中文和退格，点 B 键盘应收起。切后台、回来、旋转、缩放，检查文字和计数。分别关窗，最后一个关闭后退出。请回传截图、异常步骤与 build-android-yours 下 configure.log、build.log。

另试 Xvfb/xcb 时沙箱无法建立 X server 监听套接字，未能验证 xcb。Linux 上述结果均为 offscreen。
