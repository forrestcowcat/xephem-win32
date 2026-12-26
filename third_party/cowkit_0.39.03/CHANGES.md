# CowKit 改动记录

## 0.39.03（2026-12-25）：不带 Qt 的 Linux 程序的打包脚本

Requested by Forrest Cowcat（2026-12-25 23:06 "现在 是不可以 deploy一下了"）。

- **新增 cowkit_winapi/deploy/deploy_yours.sh**：用 YOURS（xcb）编好的程序，出文件夹、.tar.gz、.deb。程序自己的东西都从一个设置文件来（名字跟 deploy_linux.sh 的一样）；.deb 的依赖由 dpkg-shlibdeps 查。
- KEEPS_BESIDE=yes：把设置写在程序旁边的老程序（Nestopia），装进 /opt 后没有写的权限，所以每个用户在 ~/.local/share 里有自己的一份，升级时换程序、留设置。
- **README 换成 XEphem 那边写的英文、中文两份**（README.md、README.zh-CN.md），cowkit_winapi 整节按现状重写；原来那份长的在 docs/DETAILS.md。

## 0.39.02（2026-12-25）：安卓桌面的接口收进来；修 Windows 测试脚本

Requested by Forrest Cowcat（2026-12-25 22:54 "你先收进猫包 安卓端的 先放一放"）。

- **新增 cowkit_winapi/desk/**：Picture.h、Desk.h、Touch.h、Host.h、DeskTouch3dr.h。不要 Qt 的桌面，给没有窗口管理器的系统用。只有接口，里面 NOT PORTED YET；没有东西引用它，编出来的库跟 0.39.01 一样。
- **修 tools/cowkit_test_windows.ps1**：0.39.01 那一段抄漏了后半（少一个括号），整个脚本在 PowerShell 里读不进去。补全，加上 0.39.02。
- README 里 cowkit_winapi 那几行还停在 0.37.45，改成现在的样子。
- **WSLg 的声音不再查**（22:52）：Linux 的声音以后在真 Ubuntu 上测，绕过 WSLg 的 Windows 小程序不做。

## 0.39.01（2026-12-25）：主线 0.38.16 和 Vital 的 0.39.00 合到一起；猫包正式带上 Win32 API

Requested by Forrest Cowcat（2026-12-25 22:02 "那边抢先你出39 了 你之后就 39.01 吧"；17:55 "这样猫包也把win32api带上了"）。

- **怎么合的**：三方，底是 0.38.00，一边是 Vital 的 0.39.00，一边是主线 0.38.16。Vital 改了 26 个文件，代码 21 个主线都没动过，原样收进来；打架的只有版本号和文档。
- **主线这边 0.38.01 到 0.38.16** 都在里面：cowkit_winapi（YOURS），Win32 程序的源码在 Linux 上编成本地程序，不用 Qt、Wine。第一批用它的：Nestopia 1.40 原版界面、XEphem 的 Win32 界面，Forrest 12-25 都在 WSLg 上跑起来了。
- 名字还是老样子：文件夹 cowkit_winapi，`YOURS_PLATFORM=xcb|qt`。

## 0.39.00（2026-12-24）：Qt 编在命名空间里时也编得过（Vital 这边出的号）

Requested by Forrest Cowcat: "如果 再 推进新版本 则 用上新猫包"；"到时候你这边 38 涨到39"。底是主线的 0.38.00，换进 Vital 1.0.6.91。

- **Qt 类的前置声明放进 `QT_BEGIN_NAMESPACE` / `QT_END_NAMESPACE`**（17 个头文件：cowkit_originals 的 ColorDialog、DialogUnits、KeyMessages、WindowDrops、rhiShaderCache、rhiWidget_qt5 和 android 的 7 个，cowkit_x11/qt 的 4 个）。Vital 的 VST3 用的 Qt 是 `-qtnamespace` 编的（插件和宿主各有各的 Qt，名字不能撞）：直接写 `class QWidget;` 声明的是全局命名空间里另一个类，`reference to 'QWidget' is ambiguous`。前四个是 cowkit_originals 平时就编的，0.38.00 换进 Vital 编 VST3 会直接编译出错。普通的 Qt 上这两个宏是空的，什么都不变。前面没有 Qt 头文件的加了 `<QtGlobal>`。
- `wasapi_smoke.cpp`、`dxbcForQsb_qt5.cpp`：`windows.h` 前面加 `NOMINMAX`（项目规矩，两个都是单独的小程序）。
- `ComponentFunctions_qt.cpp`：`children.size()` 转成 int 写明 `static_cast`（以前是隐式的）。
- **以后加新文件**：头文件里前置声明 Qt 的类都要这样包；`tools/qt_namespace_check.py` 在 Linux 上就查得出来。

## 0.38.16（2026-12-25）：WSL 里打开链接用 Windows 的浏览器

Requested by Forrest Cowcat（2026-12-25 21:47 "wsl是不 要开 那个Linux里面的浏览器 但是没有就啥也没发生？"，XEphem 的 Play Endless Sun）。

- ShellExecuteW 在 WSL 里：http、https、mailto、spotify 的链接直接交给 Windows（rundll32.exe url.dll）；设了 `BROWSER` 就听它的。
- 本机文件和 file:// 先用 xdg-open，没人开再转成 Windows 路径（wslpath）交过去。
- 等 xdg-open 的时间从 1 秒加到 3 秒：没有浏览器时它要一会才认输，以前没等到就当成功了，所以什么也不说。
- 都打不开时返回失败，终端写一行 "nothing here opens …"。

## 0.38.15（2026-12-25）：WSL 里直接跟 PulseAudio 说话

Requested by Forrest Cowcat（2026-12-25 21:31 "这个还是没声 我切出去 再回来就卡了"，21:32 "卡了一会还是能恢复"；同一台机器 paplay 正常）。

- 新文件 cowkit_originals/audio/PulseStream.h / .cpp：运行时找 libpulse.so.0，不经 ALSA 的 pulse 插件，编的时候不要它的头文件。打开以后，开声、停声、写声音都只发出去，不等回话。
- AlsaSink 在 WSL 里（有 /mnt/wslg）先用它，不行再走 ALSA。`COWKIT_SOUND=pulse|alsa` 在哪都能指定。
- WSL 里缓冲要 200 毫秒（服务器自己拿走一部分，HUD 上会显示 120 左右）；`COWKIT_SOUND_MS=n` 可以改。
- WSL 刚开机，第一次最多等 5 秒。
- 声音服务器中途死了：游戏照跑，没有声音，要重开程序才接得上。

## 0.38.14（2026-12-25）：声音退回 0.38.10 的写法，退出不卡

Requested by Forrest Cowcat（2026-12-25 21:09 "还是 偶尔 响 一下下"，21:12 "想退出 感觉卡好久"，同时 paplay 在同一台 WSLg 上连着响）。

- **AlsaSink 退回 0.38.10**：没有自己的线程，不再每 3 毫秒问一次 snd_pcm_delay，开始播放的门槛改回原样。到底是哪一样在 WSLg 上弄没了声音，没有查清。
- **close()**：snd_pcm_drop、snd_pcm_close 交给一个小线程，最多等 0.2 秒。
- **stop()**：不再 snd_pcm_drop（要等声音服务器），剩下不到一个缓冲的声音放完为止。
- **open()**：WSL 刚开机、声音服务器还没起来（Connection refused）时，最多等 4 秒。
- delay() 不再报"多久后听到"。

## 0.38.13（2026-12-25）：WSLg 没声的真正原因

Requested by Forrest Cowcat（2026-12-25 20:17 的截图，HUD 上 `sound 0 ms, heard in 687 ms, ran dry 0x`；20:18 `sound 15 ms, ran dry 1x`）。

- **拿掉 keepShort()**（0.38.11 加的自动收短）：WSLg 的声音服务器一次要一大块，剩下没要的零头看着像"还有声音在排队"，它就一直收，收到 0，程序再也写不进去。现在一直存满整个缓冲，跟 0.38.10 一样。声音自己的线程留着。
- 0.38.12 说的"切块太小"**猜错了**。21 毫秒一块照旧。
- HUD 第一次报出整条路的延迟：WSLg 自己说 687 毫秒后才听到，我们的缓冲只占 84。

## 0.38.12（2026-12-25）：WSLg 上 OpenGL 黑屏、没声；HUD

Requested by Forrest Cowcat（2026-12-25 16:54 "修"，16:55 全黑的窗口，17:01 "大部分时候没声 但是声音 偶尔能响一下下"，17:04 "你还是把hud带上吧 容易看"）。

- **OpenGL 黑屏**：WSLg 的 X server 收不了显卡直接交的画面（没有 DRI3），Mesa 自己转交的老式共享内存又过不了容器。现在先问 X server 收不收：不收就默认走我们自己的共享内存；写了 `YOURS_RHI=opengl` 的，显卡画完取回来，也从这条路送。`COWKIT_GL_SHOW=card|fetch` 指定一种。
- **win32rhi/x11/x_picture.h**：共享内存上屏那段从 cowkit_winapi 搬出来，两边共用。
- **没声**：0.38.11 把声音切成 10 毫秒以内一块；WSLg 的 module-rdp-sink 只提前一块往 Windows 送。改回四分之一缓冲一块（84 毫秒的是 21）。`COWKIT_SOUND_PIECE_MS=n` 可以试别的。**这条是按源码推断的，等 WSLg 上的结果。**
- 代价：块大了，keepShort 在 PulseAudio 上基本收不短，延迟跟 0.38.10 差不多。以后要短，得直接用 libpulse（NOT PORTED YET）。
- **gfxhud：View::setNotes()**，HUD 下面加程序自己的几行。
- **SoundSink::delay()**、**yours.h 的 yoursReport()**：给 HUD 用的数字。WasapiSink、AaudioSink 和 Qt 后端的消息时间是 NOT PORTED YET。

## 0.38.11（2026-12-25）：Linux 上的 OpenGL，声音不再拖慢界面

Requested by Forrest Cowcat（2026-12-25 15:41 "你顺便 把opengl 支持也加上呗"；15:49 "声音的延迟 挺高的 能修吗"；15:51 "点 菜单 都感觉反应迟钝"）。

- **Win32RHI 的 OpenGL 上 X11**（win32rhi/opengl/rhi_opengl_x11.cpp）：先 EGL 后 GLX，运行时才找 libEGL、libGL，不用多装开发包。次序：Vulkan → OpenGL → XPutImage。软件做的 OpenGL（llvmpipe）不要，除非 `YOURS_RHI=opengl,software`。`COWKIT_GL_ON=egl|glx` 只用其中一个。
- **OpenGL 或 Vulkan 连着 40 张都超过 9 毫秒**，这个窗口就改走 XPutImage 并说一声。写了 YOURS_RHI 就不改。
- **XPutImage 走共享内存**（MIT-SHM 1.2，传文件描述符），X server 没画完上一张就不塞下一张，攒着一起画。`YOURS_SHM=off` 关掉。
- **菜单、提示条**这些小窗不走显卡：每个都新建一套显卡环境不值得。
- **AlsaSink 有自己的线程**：停、开、断了再续都要等声音服务器答话，以前界面跟着等。
- **AlsaSink::keepShort(true)**：给"有空就填满"的程序（游戏）用。只留够用的声音，不再一直填满整个缓冲；真断了就自动多留一点。WasapiSink、AaudioSink 上是空的（NOT PORTED YET），跟以前一样。
- 缓冲按 10 毫秒以内一块分，而且是整数块。
- **看数字**：`YOURS_REPORT=1` 每两秒报一次每秒几张、每张几毫秒、消息最久等了多久；`COWKIT_SOUND_REPORT=1` 报声音排了多少毫秒。

## 0.38.10（2026-12-25）：WSL 里出声，打开文件的窗口停对地方

Forrest Cowcat 在 WSLg 上第一次跑 Nestopia 报的（15:30 "弹了 那个对话"，15:32 打开窗口的截图）。

- **AlsaSink**：没指定设备时先开 "default"，不行再试 "pulse"、"pipewire"。WSL 没有声卡，只有 PulseAudio，Ubuntu 又没把它设成默认。都开不了才把 ALSA 的话打出来。
- **打开、保存文件**（xcb/programs.cpp，zenity）：zenity 4 只给文件夹时会停在上一层，过滤器是 "(None)"；现在进到那个文件夹，过滤器也选上。大写的扩展名（.NES）也列出来。没给标题时写 Open / Save As。

## 0.38.09（2026-12-25）：YOURS 能带整个 Windows 程序了，原版 Nestopia 1.40 在 Linux 上跑起来

Requested by Forrest Cowcat（2026-12-25 10:58 "那你nestopia那边你不看看 nestopia那边你弄完 两个软件就用同一份 猫包了"；09:59 "先得按能复用 设计 之后再用"）。下面都是通用件，不是给 Nestopia 单写的。

- **资源**（kernel32/resources.cpp、programs.cmake）：`cowkit_winapi_rc(程序 x.rc)` 用 GNU windres 编 .rc，放进程序里；图标、光标、位图、菜单、加速键、字符串、对话框模板、版本信息、自定义资源。`cowkit_winapi_res` 编成单独的 .res，LoadLibraryW 能开（资源 DLL 的替身），也能开真的 PE 文件拿资源。
- **对话框模板**（user32/template.cpp）：DialogBoxParamW、CreateDialogParamW、DIALOG 和 DIALOGEX、DefDlgProc、GetNextDlgTabItem。
- **新控件**（comctl32/）：滑块 trackbar.cpp，树 treeview.cpp，图标列表。列表视图加 LPSTR_TEXTCALLBACK、排序、LVS_LIST、LVN_KEYDOWN、LVN_ITEMACTIVATE。列表框能插、删、带数据。
- **文件**（kernel32/files.cpp）：CreateFileW 一族、FindFirstFileW、临时文件、时间。要盘符的程序连上 CowKit::WinApiDrives，就看到 `Z:\home\…`。
- **注册表**（advapi32/）：存在 `~/.config/yours/registry`，一个文本文件。
- **DirectInput 8**（dinput8/）：键盘；手柄走 /dev/input/event*。
- **其他**：mmio（WAV）、GUID、COM 的壳、WIC 写 PNG 和 JPEG（自己的编码，不用外面的库）、颜色对话框、查找对话框、挑文件夹、AVI 是空壳、`msvcrt.h`（swprintf 不带长度那种、_itow、_wfopen）。
- **自己画的打开、保存窗口**（comdlg32/chooser.cpp）：只在 zenity、kdialog 都没有时出来。以后没有 Qt 的安卓桌面也用它。
- **MessageBoxW**：六种按钮、图标、按文字定大小、在屏幕中间。
- **菜单条**放不下就折行。**没有拉伸边框的窗口**告诉窗口管理器大小固定，最大化按钮由它收起来。**全屏**：去掉标题、盖满屏幕的窗口走 _NET_WM_STATE_FULLSCREEN。
- **跟 Windows 对上的**：SetTimer 的编号 0；左右 Shift、Ctrl、Alt 分开；子窗口在禁用的窗口里自己仍报启用；lstrcmpW 按词典次序；对话框的第一个焦点；CP_OEMCP。
- `cowkit_winapi_first(程序)`：main 之前就调 Windows 的程序（全局对象的构造函数）要它，保证 YOURS 的全局先好。
- AlsaSink 不再把 ALSA 自己的转换器列成输出。
- 编 .rc 要 `sudo apt install binutils-mingw-w64-x86-64`。没有 .rc 的程序不用装。

**NOT PORTED YET**：打印；AVI；拖文件进窗口；WASAPI/DirectSound/Direct3D 的头（用 SoundSink、Win32RHI）；PNG 图标；CreateMutexW 不跨程序；屏幕刷新率写死 60；列表视图的大、小图标样式；YOURS 窗口里单独一块的 Vulkan 画面。

## 0.38.08（2026-12-25）：YOURS W8 补完，XEphem 的 Win32 界面在 Linux 上跑起来

Requested by Forrest Cowcat（2026-12-25 10:01 "继续 你觉的就剩我要测的时候 我再实机编译测试"）。

- **线程、事件、等待**（kernel32/objects.cpp）：别的线程 PostMessageW，消息转回窗口那个线程，次序不变。
- **WSAAsyncSelect**（ws2_32/sockets.cpp）：读、来人、断开。FD_CONNECT、FD_WRITE 是 NOT PORTED YET。
- **打开、保存对话框**（comdlg32/）：xcb 用 zenity 或 kdialog，Qt 用系统的。ShellExecuteW "open"：xdg-open 或 QDesktopServices。
- **GDI**：SetDIBitsToDevice、StretchDIBits、路径（gdi32/dib.cpp、path.cpp）。
- **菜单、下拉列表**：都是单独的小窗口，可以伸出主窗口；自绘菜单、菜单底色；空菜单条不占高度，跟 Windows 一样。
- **新控件**：状态条（comctl32/status.cpp）。三态框；列表、表格、进度条、提示条的颜色消息；WM_CTLCOLORLISTBOX。
- **边上的滚动条走 WM_NC 消息**：WM_NCHITTEST、WM_NCMOUSEMOVE、WM_NCLBUTTONDOWN、WM_NCPAINT、WM_NCMOUSELEAVE、GetScrollBarInfo。
- **修了**：新建的子窗口原来放在最上面，Windows 是放在最下面（带 WS_CLIPSIBLINGS 的分组框把里面的东西都盖住了）。
- **滚轮**归鼠标底下的窗口，它不要就给父窗口（Win10 的规矩；以前归焦点窗口）。
- 另有：WM_GETMINMAXINFO、WM_EXITSIZEMOVE、WM_STYLECHANGED、WM_CONTEXTMENU、DM_GETDEFID、WH_CALLWNDPROCRET、CreateCursor。
- **CowKit::WinApiMain**（core/winmain.cpp）：入口是 wWinMain 的程序连它。
- **cowkit_motif 的 *_win32 文件不只 Windows 能编了**：先有 CowKit::WinApi，再 include cowkit_motif_core.cmake。Fifo 在 Linux 用真的 FIFO（Xm/Fifo_posix.cpp，新）。gfxwin_win32.cpp 在那边没有 DXGI，所以没有 HDR。Windows 上的编法不变。
- **NOT PORTED YET**：打印、命名管道、资源里的图标、自绘状态条、XEphem 走 Vulkan（现在是 GDI）。

## 0.38.07（2026-12-25）：Linux 和安卓的声音

Requested by Forrest Cowcat（2026-12-25 09:46："那也得做啊"、"两个都做"）。给 Nestopia 1.40 原版上 Linux 和手机用。

- **AlsaSink**（cowkit_originals/audio，新）：WasapiSink 在 Linux 上的兄弟，方法一个不差。走 ALSA 的 default。放空了自己接着放。设备不收 8 位就转成 16 位。
- **AaudioSink**（新）：安卓上的。先要低延迟通道；给的缓冲比程序要的短，就退回普通通道。手机不收程序的采样率就自己转（直线插值）。插拔耳机后 lost() 为真，关了再开。
- **SoundSink.h**（新）：编哪个系统就是哪个。
- **CMake**：新目标 cowkit_sound（CowKit::Sound），不用 Qt，-DCOWKIT_SOUND=ON 可以单独编；cowkit_originals 改成连它，WasapiSink 也搬到它里面编（文件没挪，内容没改）。
- **NOT PORTED YET**：安卓的音频焦点（来电话、别的播放器）和设备列表，这两样只有 Java 能问。
- **知道的**：PipeWire 装了但会话管家没在跑的机器，ALSA 的 PipeWire 插件会在 open() 里一直等，这是插件自己的，别的 ALSA 程序也一样。

## 0.38.06（2026-12-25）：YOURS W8 前半：小函数；走网络接 X server

Requested by Forrest Cowcat（2026-12-25 09:17 "你能推进的先推进"；09:30 "把这个win32 的这套弄成可以接x11 server"）。只动了 cowkit_winapi/。

- **走网络接 X server**（xcb/）：DISPLAY=主机:0（WSL 里连 Windows 上的 VcXsrv、Xming，或者另一台机器）。
  - 远程不走显卡，直接传图；只传变了的那块，不再每次整窗重发（本机走 XPutImage 时也一样）。
  - 远程时一个请求最大 64 KB：Xming 收到大请求会断线（Consed 29.4.0.101 的 qxcb 遇到过）。
- **小函数**（user32/system.cpp、kernel32/kernel.cpp，新；gdi32/gdi.cpp）：屏幕尺寸和显示器、AdjustWindowRect、一次移好几个窗口（DeferWindowPos）、EnumThreadWindows、SetForegroundWindow、IsIconic、IsZoomed、窗口类的查询、矩形运算、DrawEdge、系统图标（画的）、TrackMouseEvent、GetDC(NULL)、ExtTextOutW、CreateDIBitmap、GetDeviceCaps；UTF-8 转换、路径、临界区、高精度计时。
- **跟 Wine 对照过**：tests/system_test.cpp 编成 exe 在 Wine 9 上全过。
- **跑过**：Linux，xcb（Xvfb）19/19，加 ASan+UBSan 19/19；经 TCP 连 X server：五个测试加 xcb_smoke 都过，最大请求 63 984 字节；Qt 6.8.3 offscreen 接手机桌面、加 ASan+UBSan 22/22。
- **没跑过**：真的 Windows、VcXsrv、Xming、WSL、安卓、XEphem。
- **还缺**（XEphem 要的）：GetOpenFileNameW、ShellExecuteW、WSAAsyncSelect 和 winsock；cowkit_motif 里那批 *_win32 文件还要：自绘菜单和菜单钩子、路径填充、StretchDIBits、打印、命名管道、线程和事件。合起来按名字数差 57 个（以前报的数只数了 GUI/win32，没数 cowkit_motif 的，少算了）。

## 0.38.05（2026-12-25）：YOURS W7：列表视图、提示框、进度条、子类化

Requested by Forrest Cowcat（2026-12-25 09:17："你能推进的先推进"）。只动了 cowkit_winapi/；新文件在 comctl32/。

- **列表视图**（SysListView32，只有报表样式）：表头（能拖宽、点了通知）、对齐、列的顺序、网格线、勾选框、单选和多选、键盘、滚动条自己出来；LVS_OWNERDATA（行留在程序里，看得见的才去问，十万行也不卡）。
- **提示框**（tooltips_class32）：自己是一个顶层窗口，能伸到程序窗口外面，不抢键盘和鼠标。停半秒出来，移开、点一下、打字就收。
- **进度条**（msctls_progress32）。
- **子类化**：SetWindowSubclass、GetWindowSubclass、RemoveWindowSubclass、DefSubclassProc。
- **WM_SETREDRAW**：以前只有常量，现在关掉就真的不画，打开时整个重画。
- **DrawTextW** 重写：多行、按词折行、制表符、省略号、& 的下划线。以前没有 DT_NOPREFIX 时 & 是照原样画的。
- 另加 WindowFromPoint、ChildWindowFromPointEx、RedrawWindow、左右拖动的鼠标形状。
- **改掉的毛病**：两个窗口叠着时，WindowFromPoint 按创建先后猜谁在上面，会猜错；改成先认刚刚来过鼠标事件的那个（Qt 的 smoke 测出来的）。
- **跟 Wine 对照过**：tests/common_test.cpp 在 Wine 9 上逐行一样，只差一处：往带勾选框的列表里加行，我们多发一次 LVN_ITEMCHANGED（状态从 0 到"没勾"）。XEphem 的代码专门防着这一次，先这样，等 Windows 的记录定。
- **跑过**：Linux，xcb（Xvfb）18/18，加 ASan+UBSan 18/18；Qt 6.8.3 offscreen 接手机桌面、加 ASan+UBSan 21/21。
- **没跑过**：真的 Windows、WSL、安卓、XEphem。
- **还缺**：图标样式、排序、单格的文字回调、自绘；提示框的文字回调；进度条的来回滚动样式。

## 0.38.04（2026-12-25）：YOURS W6：输入框、下拉框、剪贴板

Requested by Forrest Cowcat（2026-12-25 08:57："你这周促销给正常的两倍额度 那就在你这继续吧"）。这一档在主线做，只动了 cowkit_winapi/。

- **EDIT**（user32/edit.cpp，新）：单行和多行；按窗口宽度折行；滚动条；选字（鼠标、Shift 加方向键、双击选词）；撤销一步；只读、密码、只收数字、居中、字数上限；右键菜单；Ctrl+A/C/X/V/Z。改一处只重排那一段，长日志不卡。
- **COMBOBOX**（user32/combo.cpp，新）：只有 CBS_DROPDOWNLIST（XEphem 只用这个）。打开时跟菜单一样画在窗口里面，自己转消息循环。
- **剪贴板**（user32/clipboard.cpp、xcb/clipboard.cpp，新）：Unicode 文本，和 GlobalAlloc 一族。Qt 用 QClipboard；xcb 用 X 的 CLIPBOARD，长文本分段收（INCR）也认。
- **手机键盘**：点进能写的输入框，键盘自己出来；只读的不出来。不用程序再设 YOURS.WantsText。
- **顺带**：标准控件有了自己的鼠标形状（输入框是 I 形）；GetSysColor 多认几个颜色；对话框里 Tab 进输入框会全选。
- **跟 Wine 对照过**：同一个 tests/edit_test.cpp 编成 exe 在 Wine 9 上跑，通知的先后一样，只有两处不同：打字超过上限时 Wine 在 EN_MAXTEXT 后面还发一次 EN_UPDATE、EN_CHANGE；密码框 Wine 让复制。这两处照微软文档写，等 Windows 的记录定。
- **跑过**：Linux，xcb（Xvfb）16/16，加 ASan+UBSan 16/16；Qt 6.8.3 offscreen 接手机桌面、加 ASan+UBSan 19/19。
- **没跑过**：真的 Windows、WSL、安卓、XEphem。
- **还缺**：下拉框和菜单一样出不了窗口；能打字的下拉框（CBS_DROPDOWN、CBS_SIMPLE）；剪贴板只有文本，xcb 往外给的文本不能超过一个 X 请求（一般 256 KB 或 16 MB）；中文输入法的拼字过程（先不管）；WM_SETREDRAW。

## 0.38.03（2026-12-25）：YOURS W5：菜单、加速键、对话框导航、消息框、光标

Requested by Forrest Cowcat（2026-12-25 11:52）。来的是 cowkit_winapi_w5（ChatGPT，底是 0.38.01 加 W4b，等于 0.38.02），只动了 cowkit_winapi/；内容见 cowkit_winapi/README.md。

主线改的两处：

- **菜单的勾**（user32/menu.cpp）：原来用文字 ✓ 写，字体里没有这个字就不显示（xcb 那边就没有）。改成画的，圆点也是。
- **Alt、Ctrl 粘住**（user32/dialog.cpp 的 releaseKeys，qt/ 和 xcb/ 的失去焦点处调用）：按着 Alt 切到别的程序，松开时这边收不到，回来以后打字母会当成 Alt+字母去开菜单。两个 smoke 各加一项测试。

- **跑过**：Linux，Qt 6.8.3 offscreen 14/14；xcb（Xvfb）14/14，加 ASan+UBSan 14/14；接手机桌面、严格 ASan+UBSan 17/17。
- **没跑过**：Windows 上的对照、WSL、安卓、XEphem。
- **还缺**：菜单只能画在窗口里面，窗口矮、菜单长就看不全；WM_SETREDRAW。

## 0.38.02（2026-12-25）：YOURS W4、W4a、W4b：按钮、静态文本、滚动条、列表框

Requested by Forrest Cowcat（2026-12-25 05:04）。来的是 cowkit_winapi_w4b（ChatGPT，底就是 0.38.01），只动了 cowkit_winapi/，原样收下；内容见 cowkit_winapi/README.md。

- **跑过**：Linux，Qt 6.8.3 offscreen 12/12；xcb（Xvfb）12/12，加 ASan+UBSan 12/12（W4b 自己没能跑全的那一边）；接手机桌面、严格 ASan+UBSan 15/15。按钮和列表框的图，两个后端看着一样。
- **没跑过**：Windows 上的对照、WSL、安卓、XEphem。
- **还缺**：WM_SETREDRAW 只有常量，没有实现，也没报 NOT PORTED YET。XEphem 用到它。

## 0.38.01（2026-12-24）：YOURS W3b–W3g 合进主线；不走 Qt 的那边补齐

Requested by Forrest Cowcat（2026-12-24 18:39）。来的是 cowkit_winapi_w3g（ChatGPT，底是 0.37.44.00 上的 W3a）。

- **怎么合的**：三方，底是 W3a，没有冲突。W3b–W3g 只动了 cowkit_winapi/，里面的内容见 cowkit_winapi/README.md。
- **xcb/（Linux 上不走 Qt）跟着补**：W3b 改了 qt/window.cpp，xcb/window.cpp 要有同样的：GetCursorPos 和 MSG.pt 的位置；滚轮给有焦点的窗口；禁用的窗口不收鼠标和键盘；别的窗口激活时放掉鼠标捕获。xcb_smoke 查前三样和禁用时丢捕获；另加 msgtrace_transitions、hello_compare 两项测试。
- **W3g README 里留给主线的**（androidDesktop_qt.cpp 第 465 行）：0.37.45.00 已经改了。
- **跑过**：Linux，Qt 6.8.3 offscreen 7/7；xcb（Xvfb）7/7；xcb 加 ASan+UBSan 7/7；接手机桌面、Qt、严格 ASan+UBSan 10/10。两个后端的 msgtrace（两种）逐行一样，msgtrace 跟 W3g 的 Linux 记录也一样。
- **没跑过**：Windows、WSL、安卓；别的窗口激活时放捕获没有单独的测试。
## 0.38.00（2026-12-24）：Vital 那支合进主线

Requested by Forrest Cowcat: "vital 那边 有能合进来的新东西了吗？"；"直接就算 0.38.00 之后我给回 vital那边"。

- **怎么合的**：三方。底是 0.37.1（Vital 1.0.6.84 里那份），一边是 Vital 的 0.37.5，一边是主线 0.37.46.00。Vital 那支的 0.37.2–0.37.5 跟主线的 0.37.2–0.37.5 同号，**不是同一个东西**。Vital 改过的代码和测试文件 17 个（算上 CMakeLists.txt），新文件 3 个；主线也改过的只有 CMakeLists.txt、cowkit_originals/tests/ui_main.cpp 和几份文档。cowkit_juce 整个跟 Vital 的 0.37.5 一样（除了文件头那一行）。
- **没收的一样**：Vital 那支把所有文件头第一行改成 "Cowcat SDK (CowKit) Copyright"，主线的还是 "CowKit Copyright"。只是一行字，等 Forrest 定。
- **顺着改的**：
  - `COWKIT_ORIGINALS_RHI` 在 Qt 6.7–6.9 上配置不过去：GuiPrivate 从 Qt 6.10 起才单独成包。先看有没有这个目标，没有才去找。
  - cowkit_originals_tests 在 `COWKIT_ORIGINALS_RHI` 开着、WidgetTreeInputQt 没编时找不到 rhi/qrhi.h：测试也连上 GuiPrivate。
  - Consed 自己的 WslRunner（Qt 5、Qt 6）和 checkExternalTools（Motif、Win32）有同一个 `--exec` 的毛病，在 Consed 29.4.0.101 里改。
- **看过、没改的**：rhiHdr_qt 和 rhi_qt5 按下鼠标时也是每次都要一次焦点（Vital 0.37.2 改的就是 WidgetTreeInputQt 的这个）。它们的窗口嵌在别的窗口里，键盘在哪个窗口跟 Vital 的不一样，没人报过毛病，没有 Windows 不敢动。

### Vital 那支的 0.37.5（2026-12-23）：WSL 的参数原样送到；文件变量的分隔符
0.37.4 在 Windows 上（Vital 1.0.6.88，Forrest 12-23）cowkit_originals_tests 挂的两项，都是猫包自己的代码：
- **WslRunner**（bRunCommand、bLaunchGuiApp）：`wsl.exe bash -c …` 改成 `wsl.exe --exec bash -c …`。没有 `--exec` 时，wsl.exe 把整行先交给账号的默认 shell，它按自己的规矩读我们外面那层双引号，参数里的 `$HOME`、`` `date` `` 在 bash 看到单引号之前就被换掉了——带 `$` 或反引号的文件名到不了命令手里，反引号里的东西还会真的被执行。有 `--exec` 时 wsl.exe 自己按 Windows 的规矩拆参数（CommandLineToArgvW，和 QProcess 写的一致）、直接启动 bash。从 Consed 移植版搬来时就有，**Consed 那边合并时一起改**。
- **appHomeAppDataStartup**：文件变量（Consed 的 PHRED_PARAMETER_FILE）的路径统一用系统的分隔符，不再是 `…\consed_home\lib/phredpar.dat`（能用，只是混着）。
- 测试：WslRunnerTest 的替身 wsl.exe 照真的做：没有 `--exec` 就先过一遍默认 shell（以前直接跑，所以 Linux 上一直没查出来）。对照程序 wsl_consed_diff 的替身认 `--exec`。

### Vital 那支的 0.37.4（2026-12-23）：画字照 JUCE；画一个控件不再排整个窗口；标签不再闪小窗口；两个测试
都来自 Vital 1.0.6.87 在 Windows 上的诊断日志和截图（Forrest 12-23）。
- **GlyphArrangement::draw 照 JUCE 的软件渲染器画字**（GlyphArrangement_qt.cpp）。以前交给 Qt 的 drawGlyphRun，三处和 JUCE 不一样，小字因此发虚，Windows 上还有 ClearType 的彩边：
  - **竖直对齐**（JUCE `Typeface::HintingParams`）：字高 3–25 像素时，把大写字母的顶、小写字母的顶、基线对到整像素行。JUCE 只在 Windows 的字体类上做（Linux、macOS 的不做），这里也一样；`setVerticalHinting(bool)` / `hasVerticalHinting()` 可以改，测试用它。
  - **亮字加浓**（JUCE `EdgeTable::multiplyLevels`）：比中灰亮的颜色，每一像素竖直方向的覆盖率最多乘 1.8（白色），水平方向不变。
  - **基线落在整像素上、左右按小数位置**，灰度，没有彩边。
  - 做法是自己写的（不是搬 JUCE 的 EdgeTable）：轮廓横向放大 16 倍画一次留着，按字的小数位置和颜色取平均；彩色字体、点阵字体（没有轮廓的）照旧交给 Qt。
- **新文件 cowkit_originals/input/WidgetPainting_qt.h/.cpp**：`paintWidget`、`sendPendingGeometry`（见 README）。
- **Label::attachToComponent**（Label_qt.cpp）：先放进主人的父控件、再显示。以前照 JUCE 的顺序先显示，JUCE 里那只是个标志，Qt 里没有父控件的 QWidget 一显示就真开一个窗口（Vial 启动时闪的小窗口）。主人还没有父控件时先不显示，等有了再显示。
- `rawFontFor` 的缓存直接拿 QFont 当键，不再每行字都把字体写成一串文字（`QFont::key()`）。
- 测试：AppHomeTest 给的文件夹用系统自己的分隔符、AppLogTest 按文本方式读（Windows 的行尾是 \r\n）——0.37.3 在 Windows 上挂的 4 项，都是测试写错。新加 WidgetPaintingTest（一个类）、GlyphArrangementTest 三项（smallLettersOnWholeRows、lightTextStronger、baselineOnWholePixels）、WidgetsTest 一项（labelAttachedOpensNoWindow）。

### Vital 那支的 0.37.3（2026-12-22）：字体缓存；setComponentPaintingEnabled；改名 Cowcat SDK
Vital 1.0.6.86 在 Windows 上的诊断日志（Vial.exe 和 FL 里各一份）：界面线程几乎每次卡顿（150 ms 到 5 秒）都停在 `QRawFont::setPixelSize` → `QWindowsFontEngineDirectWrite` 的构造（建 DirectWrite 工厂、枚举显示器、读注册表、加载字距对）。
- **GlyphArrangement_qt.cpp**：`designFont`（一个字体单位一像素的那份，`getAscent` / `getDescent` / 量字宽都用）原来每次都 `setPixelSize` 复制一份；现在和 `rawFontFor` 一样留着（按 QRawFont 记，256 个以上清空）。`fallbackGlyph`（字体缺的字）也按「字体 + 大小 + 字」留着（1024 个以上清空）。量出来的字形、位置和以前是同一个字体的同一套数，结果不变。Linux 上 FreeType 复制很便宜，看不出来；Windows 上每次几十到几百毫秒，FL 的 QuickFontCache 挂在 DirectWrite 上更慢。
- **WidgetTreeInputQt::setComponentPaintingEnabled(bool)**（JUCE OpenGLContext 的同名函数）：关掉时，树的窗口收到的 `UpdateRequest` / `UpdateLater` 不交给 Qt，Qt 不再在屏幕外把整棵树画一遍；`QWidget::render` 照样画。默认开（和以前一样）。关了再开时补发一个 UpdateRequest（关着时吃掉的请求让 Qt 以为还有一个在路上，不再发），关着时改过的地方画上。Vital 86 的日志里 `QWidgetRepaintManager::paintAndFlush → 每个控件的 paintEvent` 一直在跑，原版 Vital 是 `setComponentPaintingEnabled(false)`，这些本来就不该画。
- **名字**（Forrest 2026-12-19 定）：全名 **Cowcat SDK**，简称 CowKit，外号猫包。README 标题、CMake 的 `project(... DESCRIPTION ...)`、所有文件头第一行（"Cowcat SDK (CowKit) Copyright (c) 2026 Forrest Cowcat."，289 个文件 + 模板）。文件夹 `cowkit_*`、开关 `COWKIT_*`、目标名、命名空间都不改。历史记录里的旧名字照留。
- 测试：WidgetTreeInputTest 加 `componentPaintingOff`。tools/cowkit_test_windows.ps1 加 0.37.3（数同 0.37.2）。

### Vital 那支的 0.37.2（2026-12-11）：WidgetTreeInputQt 按下鼠标时，窗口已经有键盘就不再要
- `forwardMouse`：按下时原来每次都 `window_->requestActivate()`，现在只在 `QGuiApplication::focusWindow() != window_` 时才要。Vital 1.0.6.84 在 Windows 上：FL 里 ≡ 菜单每按一次都显示（诊断日志 "menu … shown"），可是 Forrest 一次也没看见——菜单在按下时拿到焦点，又因为这次 requestActivate 在 Windows 上把焦点拿走再还回来，收到 focus-out 就关了；Vial.exe 一按就卡死（另一个原因见 Vital 1.0.6.85）。窗口第一次被点时照旧要，之后不再一来一回。
- tools/cowkit_test_windows.ps1 加 0.37.2（数同 0.37.1）。

## 0.37.46.00 (2026-12-24)

Requested by Forrest Cowcat: "我不想 走qt 想走win32rhi那套 然后跑在Linux上"; "先不管中文的事".

- **cowkit_winapi/xcb/ (new): YOURS on Linux without Qt.** `-DYOURS_PLATFORM=xcb` (`qt`, as before, is the default). The same 15 functions of core/ as qt/. window.cpp: X windows, mouse, keyboard, focus (xcb). spans.cpp, shapes.cpp: GDI's drawing; wide lines and ellipses from X.Org's mi (cowkit_x11/core/mi, unchanged). text.cpp: fontconfig + FreeType. screen.cpp: Win32RHI, else XPutImage. smoke.cpp: the test. core/, user32/, gdi32/ and qt/ are not changed.
- **win32rhi: Vulkan on Linux** (VK_KHR_xcb_surface; `NativeXcb` is the window for createPresenter()). Windows' code is the same, inside #ifdef _WIN32. headers/vulkan_xcb.h: Khronos, Apache-2.0.
- **cowkit_winapi/include/constants.h: WS_BORDER was 0x80000000 (that is WS_POPUP); now 0x00800000.** All 404 plain number constants compared with MinGW's Windows headers: the only wrong one.
- NOT PORTED YET in xcb/: input methods (Chinese), another font for a character the font has not got, Alt + key (WM_SYSKEYDOWN), high-DPI scaling, minimise / maximise from the program, window icons, clipboard, file choosers.

## 0.37.45.00（2026-12-24）· 新的一层 cowkit_winapi（YOURS）；手机桌面一处不合规矩的转换

- **`cowkit_winapi/`（新）**：YOURS = Your Old USER32, Recompiled from Source。W0–W3a，ChatGPT 按交接文档写的（Forrest 2026-12-24
  09:48 “你写个交接文档 我让 chatgpt先做起来”），原样收进来：类型和头文件、窗口和消息、GDI（画进 32 位内存位图）、Qt 后端
  （接现成的手机桌面 `androidDesktop_qt`）。控件（W4 起）还没有。`COWKIT_WINAPI`（默认 OFF）。它的 README 写了测过什么。
  主线这边用 Qt 6.8.3 重跑：5/5，接手机桌面 8/8，0 警告；真 Windows 和手机还没跑过。
- `cowkit_originals/android/androidDesktop_qt.cpp`：大小变化时先问是不是 QMdiSubWindow 再查表（以前直接 static_cast；W3 的测试用
  UBSan 抓到的）。
- `win32rhi`：Direct3D 11 两处 getenv、OpenGL 一处 sscanf 换掉（MSVC 的 C4996，Consed 29.4.0.99 在 Windows 上编出来的 3 条）。

## 0.37.44.00（2026-12-24）· cowkit_x11：点文字框，安卓的键盘自己弹出来

- `CowkitX11SetWantsText()`（新）：X 自己不知道什么是文字框，由程序告诉它“现在焦点在不在文字框里”。QWidget 窗口用它回答 Qt 的
  `ImReadOnly`，`cowkit_originals/android` 的触摸板据此弹键盘。程序不设：和以前一样，只能从 Keyboard 菜单叫出来。
- `CowkitX11SetGraphicsFont()`（新）：性能显示用程序指定的 X 字体（Forrest 23:38：Consed 里跟碱基同款）。不设：7x13 粗体，和以前一样。
- 清 cowkit_x11 在 Clang 下的警告：见 Consed 29.4.0.98 的说明（都在它编的 libX11 原文件里，不在猫包自己的代码里）。

## 0.37.43.00（2026-12-24）· cowkit_x11：QWidget 窗口上也有性能显示；性能显示可以放进程序留的位置

Forrest 2026-12-23 22:43：“motif的hud写了吗？”；23:23：“contig（aligned reads）窗口里的hud qt6版放的位置 motif版不能放吗？”

- `COWKIT_X11_QT_WINDOWS=WIDGET`（安卓用的那种窗口）：性能显示、阴影、三角、右键菜单消息、浮动小窗都有了（`qt/backend_widget_qt.cpp`、
  `qt/graphics_qt.*`）。窗口在桌面的边框里时，浮动小窗也有边框（点 X 是收回去）。`xgraphicstest` 在这种窗口上也跑。
  **NOT PORTED YET**（只有 QWINDOW 有）：HDR、显卡直接画（MSAA）、垂直同步开关——画面走的是 Qt 自己的 backing store。
- `CowkitX11GraphicsSpot()`（新）：两行、不带底板，放在程序指定的一块地方（Consed 的 Aligned Reads：read 名字上面、碱基左边）。
  三列放不下时按能放下的显示。`COWKIT_X11_GRAPHICS_BOTTOM`（新）：右下角。
- `CowkitX11GraphicsOption("canvsync")`、`COWKIT_X11_GRAPHICS_HDR_POSSIBLE`（新）：给菜单判断哪些项该是灰的。
- `xgraphicstest`：等待按时钟算（以前按次数，事件多的时候等得太短）；加了“程序留的位置”四项。

## 0.37.42.00（2026-12-24）· cowkit_x11：X 窗口也可以是 QWidget（X 程序上安卓）

Forrest 2026-12-23 17:50：“安卓端 motif 我想要 两种 一种是真x11 server 另一种就是 qt6rhi”。这是第二种：Motif 程序不改，窗口交给
`cowkit_originals/android` 的桌面。那个桌面只认 QWidget，所以 cowkit_x11 的 Qt 后端多了一种窗口。

- **新选项 `COWKIT_X11_QT_WINDOWS`**（QT 后端）：`QWINDOW`（默认，和以前一样）或 `WIDGET`。
  - `qt/backend_widget_qt.cpp`（新）：一个 X 顶层窗口是一个 QWidget。被桌面收进边框以后，位置按屏幕上的实际位置报给 X；边框被拖走时
    补一个 ConfigureNotify；`XMoveWindow` 移的是边框；菜单（override-redirect）不进桌面；X 的指针抓取用应用级事件过滤器做，点在桌面、
    边框、菜单栏上也能关掉 Motif 菜单；屏幕键盘的文字（输入法提交）变成 X 的按键。
  - 送屏：Qt Widgets 自己的 backing store，经 Qt 的 QRhi（`QT_WIDGETS_RHI`）；API 仍由 `COWKIT_X11_RHI` / 菜单里存的选择决定，安卓默认 Vulkan。
  - `CowkitX11BeforeWidgets()`（新）：程序在开 display 之前自己先开了 Qt 窗口时（安卓的桌面）先调它。
  - **NOT PORTED YET**（只有 QWINDOW 有）：盖在窗口上的性能显示 / HDR / 显卡直接画；点文字框自动弹出屏幕键盘。
- `qt/backend_common_qt.cpp / .h`（新）：两种窗口共用的部分（时间、等待、剪贴板、按键、光标、截屏），从 `backend_qt.cpp` 原样搬出来。
- 补三个一直没有的 Xlib 函数：`XResizeWindow`、`XCheckTypedEvent`、`XCheckTypedWindowEvent`（各一个文件，照 libX11 的分法）。
- Linux / 安卓上编 cowkit_x11 不用再手工排除、手工补文件：VcXsrv 那份 `imTrans.c`、`xim_trans.c`（X 输入法服务器的连接）换成 `unix/imTrans_none.c`。
- `KeyMessages_qt.h`：两个只在 Windows 上用的成员加 `[[maybe_unused]]`（Clang 的警告）。
- `docs/logo/`：猫包的 logo（Forrest 2026-11-27 设计），README 开头用上了。

## 0.37.41.00（2026-12-23）· 安卓那条线自己写的东西收进猫包：`cowkit_originals/android`

Forrest 2026-12-23 14:10：“安卓的那条线 有没有可以进猫包的？”；14:13：前两项（androidStartup、androidWallpaper）也进，
phredPhrap / addReads2Consed / aceTools / BAM 入口“给那三老单独归类 但不进猫包菲猫包”；14:16：“安卓那边清警告 清得最严的 可以比对一下那边的写法”。

**从哪来**：Consed Qt 6 界面的安卓版（原 part 8，29.2.5.53 – 29.3.0.28，“Consed to go”）。那条线的包里没有猫包，所以这次不是三方合并，
是把 Consed 树里 `gui/qt6/android*_qt` 这 11 对文件收进来。核对过：安卓线 29.3.0.28 的这 22 个文件和主干 29.4.0.92 的 `gui/qt6` 里的逐字节相同；
它们没有一个 include Consed 的头文件，只用 Qt 和彼此。29.3.0.28 和桌面线 29.2.5.60 比，只差 3 个构建文件——安卓那边清过警告的写法，
主干早就继承了，这次收进来的就是那份写法。

**新目录 `cowkit_originals/android/`**（命名空间 `cowkit::originals`；函数名、文件名照原样，没改名）：

| 文件 | 是什么 |
|---|---|
| `androidDesktop_qt` | 安卓没有窗口管理器：一个全屏窗口里放 QMdiArea，程序的每个窗口自动得到带标题栏的边框（拖、缩、最小化、关），Windows 菜单平铺 / 层叠。靠全局事件过滤器，程序自己的文件不用改 |
| `androidInput_qt` | 触屏当鼠标：触摸板模式（屏上画指针、单指移动、轻点左键、重按、双指右键 / 滚轮）和直接触摸模式；指针速度；安卓自己的键盘；震动 |
| `androidMiddleButton_qt` | 左下角 90° 扇形：一根手指按住就是“中键待命”，另一根手指当鼠标 |
| `androidZoom_qt` | 整个桌面 100% – 400% 缩放（捏合、菜单），放大后右下角摇杆和滚动条移动视野；重画而不是拉伸，所以清晰 |
| `androidUiScale_qt` | UI Size 菜单（100% – 200%），就是 QT_SCALE_FACTOR，存在 `$HOME/.<短名>_ui_scale_qt`，下次启动生效 |
| `androidConsole_qt` | stdout / stderr 接成管道，进一个默认最小化的控制台窗口和共享文件夹里的日志；程序起的子进程的输出也在里面 |
| `androidSwapchain_qt` | 切到别的 app 再回来黑屏（Vulkan 的 VK_ERROR_NATIVE_WINDOW_IN_USE_KHR，Qt 报 “Failed to create swapchain: -1000000001”）：让每个窗口放掉旧交换链重建 |
| `androidExitInfo_qt` | 上次进程为什么没了（Android 11 起的 getHistoricalProcessExitReasons：内存不足、崩溃、ANR、被系统杀……），写进共享文件夹，附 logcat 和 Android 的 trace |
| `androidTools_qt` | 命令行程序以 `lib<名字>.so` 放进 APK，安装时解到原生库目录；启动时在 `$HOME/bin` 建链接、放到 PATH 最前，程序照旧用 system() / popen() / QProcess 按名字调用 |
| `androidStartup_qt` | 启动：main() 最开头换到 `$HOME`、接控制台、设 UI 大小；QApplication 之后要“所有文件访问权限”、进上次的文件夹、把上面各件依次启动；文件选择器的 content:// 换成真实路径 |
| `androidWallpaper_qt` | 桌面的壁纸：居中、等比例，随缩放。默认是 Forrest Cowcat 的 DJ logo（`res/wallpaper_qt.png`，资源 `:/cowkit/android/wallpaper_qt.png`） |
| `androidConfig_qt`（新写） | 这些件要向程序问的东西：`AndroidConfig`（共享文件夹、起始文件夹的设置键、要不要所有文件权限和理由、工具清单、工具要读的文件、壁纸）和四个取名字的函数 |
| `androidInputAndroidZoom3dr_qt`、`androidInputAndroidMiddleButton3dr_qt`（新写） | 两个 3dr：Input ↔ Zoom、Input ↔ MiddleButton 原来互相 include 对方的头文件，现在都只 include 3dr，调用从 3dr 过 |
| `tools/make_android_manifest_qt.py` | 从 Qt 安卓套件自己的模板生成 AndroidManifest.xml 和 build.gradle；程序名、包名、图标、方向、权限、要不要解压原生库都是参数 |

**和 Consed 里那份的差别**（只有这些；JNI 调用的每一行都没动）：
1. 写死的 “Consed” 换成向程序要：产品名、短名、版本、设置从 `UiSettings` 来（和 cowkit_originals 其他件一样），安卓专有的从 `AndroidConfig` 来。
   涉及的地方：窗口标题和对话框文字、`/storage/emulated/0/Consed`、`QSettings("Consed","QtPort")`、日志和报告的文件名
   （`consed_console_qt.txt` → `<短名>_console_qt.txt` 等 8 个）、`$HOME/.consed_ui_scale_qt`、`$HOME/consed_tools/`、logcat 的标签。
   **用 Consed 的值（产品名 Consed、短名 consed、设置 Consed / QtPort、键 lastAceDir）配出来，每个名字都和原来一样**——测试里按这组值核对了。
2. 工具清单（phred、phd2fasta、phrap、cross_match、swat）和 phredpar.dat / PHRED_PARAMETER_FILE 不再写在 `androidTools_qt.cpp` 里：
   `AndroidConfig::aToolNames`、`aToolFiles`（可以有任意多个文件；`aAndroidToolsSetUp_qt` 的第三个参数从一个路径变成这个列表）。
3. “所有文件访问权限”可以关（`bAllFilesAccess = false`，只用自己目录的程序）；提示的第一句话由程序给（`soAllFilesReason`）。
4. 对象名 `consedXxx_qt` → `cowkitAndroidXxx_qt`（12 个）。
5. 两个 3dr（上表）。
6. UI Size 的提示里 “File > Quit Consed, then open Consed” 改成 “quit <产品名>, then open it again”（别的程序菜单不一定叫这个）。

**顺序要求**：`UiSettings::setConfig()` 和 `setAndroidConfig_qt()` 要在 main() 最开头、`androidEarlyStartup_qt()` 之前调——那一步已经要用短名
（UI 大小的文件、控制台）。写在 `androidConfig_qt.h` 开头了。

**绑 Qt 版本的地方**：`androidInput_qt`、`androidZoom_qt` 用 `QtGui/private/qhighdpiscaling_p.h`，`androidInput_qt`、`androidSwapchain_qt` 用
`qpa/qwindowsysteminterface.h`——Qt 的私有头，是在 Qt 6.12 上写、在 S23+ 上跑过的；换 Qt 版本要重新看。授权上：这是调用 Qt 的私有接口，
不是抄 Qt 的代码。这次看了 11 个 .cpp 的 include，读了 `androidSwapchain_qt.cpp`、`androidTools_qt.cpp`、`androidStartup_qt.cpp` 的正文，
在全部 11 个里搜了说“照 Qt 的某个 .cpp 写”的注释（只有两处，都是说 Qt 的行为，不是搬代码）；其余 8 个的正文没有逐行读。
按这些看是自己写的，所以进猫包（MIT）而不是菲猫包；以后要是发现哪段是照 Qt 源码抄的，那段挪去菲猫包。

**`cowkit_posix/bionic/include/sys/timeb.h`（新子目录）**：安卓的 C 库（Bionic）没有 `<sys/timeb.h>`。结构体照 glibc，`ftime()` 用 clock_gettime() 实现。
只在安卓构建时放进 include 路径。来自 Consed 的 `android_qt/include/sys/timeb.h`（29.2.5.53）。

**CMake**：新开关 `COWKIT_ORIGINALS_ANDROID`（安卓上默认开，别处默认关；Qt 6，要 Qt 的私有 Gui 头）。在安卓以外打开时只编不需要安卓的 11 个文件
（没有 Console、ExitInfo、Startup——它们直接调 JNI），给测试用。壁纸走 `cowkit_add_resources`。安卓上多链一个 `log`。
`find_package(... GuiPrivate)` 这里用的是 QUIET 加 `if(TARGET ...)`：Qt 6.10 起它是单独的包，之前跟着 Gui 来，两种都认。

**没收进来的**：
- `build_android_tools_qt.sh`：编的是 phred / phrap / cross_match 等原作者的程序，是 Consed 的构建步骤，留在 Consed。怎么把命令行程序放进 APK 的做法写在 `android/README.md`。
- Consed 的 `gui/qt6/android*_qt` 文件原样留着（和性能显示一样：Consed 用自己那份，猫包里是通用版）。等合并后的树第一次编安卓版时再决定要不要改成用猫包的。
- phredPhrap_qt、addReads2Consed_qt、aceTools_qt、BAM 入口：Consed 的业务，Forrest 定了不进猫包也不进菲猫包（Consed 那边单独归类）。

**主干自己的**：没有别的改动。`VERSION.txt`、`CMakeLists.txt` 的版本号 0.37.41.00。

## 0.37.40.00（2026-12-23）· Nestopia 那条线的猫包（0.37.35.55.07）并进主干

Forrest 2026-12-23 16:25：“这个猫包和菲猫包 来自 nestopia 那一支 得把 改动同步给你这边主干 毕竟 nestopia是真正的游戏 修复也是实打实的
所以修复以nestopia这边为准 或者主要参考对象”。按主干规则（2026-12-22 10:39）。

**送来的是什么**：`cowkit_0.37.35.55.07`，里面是两层——Qt Multimedia 上 XP 那个对话给 xpthunk 加的函数（它自己编号 0.37.35.01、.52 – .55，
Forrest 12-22 18:44 定的路线：先给 Nestopia，再由 Nestopia 交主干），加上 Nestopia 自己的 0.37.35.55.01 – .07。核对过：包的 sha256 和交接单一致；
把交接单带的 diff 反着打回去，得到的 0.37.35.55 和主干的 0.37.35.00 比，只差 xpthunk 和版本号那几个文件。所以三方比较的基线是 0.37.35.00。

**三方比较**（0.37.35.00 / Nestopia 的 0.37.35.55.07 / 主干 0.37.39.00）：
- 只有 Nestopia 那边有的新文件 45 个、只有那边改过的 33 个：原样拿进来。cowkit_originals 的 audio / dialog / dj / input / midi / process /
  rhi / settings / win32res、tools/rc2ui、xpthunk 的 avrt / propsys / mf、Win32RHI 的 d3d9 / opengl（OpenGL 2.1）/ gles / qt 适配层 / rhi_smoke。
  每一版做了什么见下面“Nestopia 那条线”各条，一字没改。
- 只有主干动过的 127 个（Qt 5 的 rhi_qt5、MinGW 的 prelude、XEphem 那条线的 cowkit_x11 / cowkit_motif、Win32RHI 的 Look）：不变。
- 两边都动过的 12 个：6 个是版本号和说明文件；6 个在 Win32RHI——`win32rhi.h`、`win32rhi.cpp`、`d3d11/rhi_d3d11.cpp`、`d3d12/rhi_d3d12.cpp`、
  `CMakeLists.txt`、`tests/run_rhi.cmd`。Nestopia 在这 6 个里加的只有 `setVsync()` / `vsync()`、两处 `Present(vsync() ? 1 : 0, 0)` 和一行
  `:check opengl 2.1`，和主干、XEphem 加的东西不碰同一行，两边的都在。

**“修复以 Nestopia 为准”：同一段代码主干里还有别的副本，按 Nestopia 的修法改了的**
Nestopia 修的那几份零件原本出自 Consed，主干里另有从同一份设计写出来的副本（XEphem 那条线的 cowkit_x11/graphics，不要 Qt 的那套）。
逐条对过，下面两处有 Nestopia 修掉的同一个毛病，这一版照它改：
1. **FPS 显示 61**（Nestopia 1.540.67，`PerfOverlayQt::nFramesPerSecond`）：数“最近一秒里有几帧”，稳定 60.1 帧时一秒里正好落 61 帧。
   `cowkit_x11/graphics/gfxhud.cpp` 是同一种数法，改成 Nestopia 的算法：最近一秒那些帧的间隔数 ÷ 首尾时间。
   和 Nestopia 不同的一点：一秒里只有一帧时这里仍然算 1（Qt 那份算 0）——这份显示在 0 的时候写 “idle”，一秒画一次的程序不该显示成 idle。
2. **HDR 亮处过曝**（Nestopia 1.540.81，`RhiHdrQt::fPicturePeak`）：真电视报 1499 尼特时，鲜艳颜色亮到白色的六倍；Nestopia 定的是
   画面最亮不超过 SDR 白的 2 倍。`cowkit_x11/graphics/gfxwin_win32.cpp` 以前把显示器的峰值原样交给 `setHdr()`，现在过一遍
   `picturePeak()`（新加在 gfxwin_win32.h，`kMaxHdrBoost = 2`）。测试用的 `COWKIT_GRAPHICS_TEST_HDR` 两个数照旧原样用。
   `cowkit_originals/rhi/rhiHdr_qt.cpp` 的 `RhiHdrWindowQt`（Qt 6 的 HDR 画图窗口，跟 `fPicturePeak` 在同一个头文件里）也还是
   把显示器的峰值原样交给着色器：Nestopia 的包里只有测试调 `fPicturePeak`（是 Nestopia 自己的代码在调），这个窗口没跟上。
   现在也过一遍 `fPicturePeak`。这个文件这里只做了语法检查（Qt 6.8.3 的头文件，0 条信息），没编进程序、没跑。
   主干的 Look（0.37.38）默认 1.5 倍、Qt 5 的 rhi_qt5 默认 1.5 倍，本来就在 2 倍以内，没动。
3. **根目录不能有和标准头同名的文件**（Nestopia 1.540.104 在 Windows 上撞到的，见菲猫包 0.3.1）：猫包根目录现在没有这样的文件；
   `CMakeLists.txt` 加了一道检查，以后再出现就在 configure 时停下。

**对过、没有改的**
- 三角画两遍那个 bug（`bSetTriangleHover`）：gfxhud 每次整张重画，没有这个毛病。rhi_qt5 里没有这份显示。
- 垂直同步：现在主干里有两种，是给两种程序的，不要叠着用。`win32rhi::setVsync()`（Nestopia，真机试过）让每次 present 等一次屏幕刷新，
  适合只有一个画面的程序。cowkit_x11/graphics 和 Consed 的 Win32 界面是一个窗口里很多块画面一起刷，用的是 DwmFlush 打拍子、
  一拍里把所有画面送出去；再开 `setVsync()` 的话每个交换链各等一帧，画面越多越慢。`setVsync()` 是全局的，这两处都不调它。

**顺手改掉的（主干自己的毛病）**
- MinGW 的两个警告：`cowkit_x11/win32/draw_gdi.cpp`（g++ 13 -O3 的 -Warray-bounds，表头改成先填在变量里再拷进去，字节一样）；
  `cowkit_x11/tests/x3btest.c`（`_putenv_s` 没有声明）。0.37.39.00 记的“猫包自己的文件 1 个警告”少数了 draw_gdi 这一个：那次编了两遍
  （第一遍半路断了），数的是第二遍的日志，应该是这个原因。现在猫包自己的文件 0 个。
- `cowkit_win32/xpthunk/test/xpthunk_qt6_test.cpp` 开头写的 MinGW 编译命令少 `-lole32`（0.37.35.01 起测试里用了 CoTaskMemFree），照着敲链接不过，补上了。
- `win32rhi/tests/rhi_look.cpp` 加第 7 段：`setVsync()` 开着画面不变。

**用猫包的程序要知道的**（Nestopia 交接单里的，原话见 TESTS.md 前面那段）
- xpthunk 多了三个源文件（avrt、propsys、mf），MASM 的槽位表引用每一个解析函数：自己列源文件的程序（Consed 的 skeleton.pro）要补上，不然链接不过。
- `RhiHdrQt` 的代码搬到了 `rhi/rhiHdrDecide_qt.cpp`：自己列源文件的要加上它，别把同一份代码列两遍。
- `win32rhi.h` 的注释里有中文：自己的 target 没有 `/utf-8` 的程序，中文 Windows 上 MSVC 按 GBK 读，第 10 行末尾那个字会吃掉换行（Nestopia 1.540.106：248 个错误）。
- 会改变原有行为的新东西都是开关，默认关：`bWin11VistaStyle`、`bImageInScreenPixels`、`fnSettings`、`fnLog`、`setNoHdr`、
  `win32rhi::setVsync`、`Window::setPresentAtOnce`。只有一行日志的字变了（win11_qt：“Windows 11 look, style …”）。
- 版本号重了的地方：历史里 “0.37.35.01” 出现过三次（XEphem 那条线的、xpthunk 的、Nestopia 自己早先的 .01 – .03），下面分成两段写，各看各的。

没试过的见 TESTS.md。

## 0.37.39.00（2026-12-23）· XEphem 那条线的猫包（0.37.35.01 – .20）并进主干

Forrest 2026-12-23 07:20：“把 xephem 的猫包加进主线”。按主干规则（2026-12-22 10:39）：XEphem 那边从 0.37.35.00 分出去改了 20 版，
主干同时从 0.37.35.00 走到 0.37.38.00，这一版是两边合起来。三方比较（0.37.35.00 / 0.37.35.20 / 0.37.38.00）：

- **只有 XEphem 那边动过的，原样拿进来**：新文件 68 个（cowkit_motif 不要 Qt 的一半：Xlib/、Xm/ 的 *_win32；cowkit_x11/graphics/、
  core/scenetap、qt/rhidraw_qt 和着色器；测试），改过的 23 个（cowkit_x11 的 core、qt、win32、cowkit_x11.cmake、check_headers.cmake、
  include/cowkit_x11.h，win32rhi/d3d12/rhi_d3d12.cpp）。每一版做了什么见下面 0.37.35.20 – .01 各条，一字没改。
- **只有主干动过的，不变**：39 个（cowkit_originals/rhi_qt5、POSIX prelude 的 MinGW 支持、Win32RHI 的 Look 和它的测试）。
- **两边都动过的 9 个，手工合**：
  - `win32rhi/win32rhi.h`：两边加的都留着。XEphem 那边的 `Hdr`、`setHdr()`、`Vertex` … `Drawn`、`canDraw()`、`maxSamples()`、
    `presentDrawn()`；主干的 `Look`、`setLook()`、`MarkUi` / `MarkSharp`、`hdrState()`、`refreshHdr()`、`lastFrame()`。
  - `win32rhi/d3d11/rhi_d3d11.cpp`：以 XEphem 那边的文件为底（它的行只改了 4 行：一个 include、常量缓冲多一个 `opt`、
    一个 `const`、选像素着色器那一行），把主干的 Look 加进去。Look 原来写在 `psMain` 里，现在是单独的 `psLook`；
    `psMain`、`psHdr` 和画图形的着色器是 XEphem 那边的原样。
  - `cowkit_posix/prelude/include/sys/types.h`：用主干 0.37.37 的（MinGW-w64 先用它自己的 `<sys/types.h>`）；XEphem 0.37.35.01
    在这里加的 `_mingw_off_t.h` 那几行不需要了，没有拿。
  - `CMakeLists.txt`、`win32rhi/CMakeLists.txt`、`README.md`、`win32rhi/README.md`、`VERSION.txt`、本文件：两边的都在，版本号 0.37.39.00。
- **合的时候发现、在这一版改掉的三处**：
  1. **主干 0.37.37 / 0.37.38 的 prelude 在 MSVC 下编 X 的库会断**。XEphem 0.37.35.01 的说明里写着“X 的库在 MSVC 下也定义
     `__MINGW32__`”（VcXsrv 的那串定义）。主干 0.37.37 给 MinGW 加的分支只看 `__MINGW32__`，于是 MSVC 编 libX11、Xt、Motif 的文件时
     也走进去，碰到 `#include_next`（MSVC 不认）。现在 9 个头文件、prelude.h 和 3 个源文件都看 `__MINGW32__` 加 `__GNUC__`。
     查过：带不带 `-D__MINGW32__`，MSVC 这一侧 29 个头文件和 0.37.36.00 逐行相同（0.37.38.00 带上它差 95 行、9 处 `#include_next`）。
     MinGW 一侧不变。
  2. **cowkit_x11.cmake、cowkit_motif_core.cmake 的 MinGW 那串定义去掉 `mode_t=int`**。0.37.35.03 留着它没事，是因为那时 prelude 的
     `sys/types.h` 走的是 MSVC 那一半；主干的 prelude 让 MinGW 先用自己的头文件，里面的 `typedef _mode_t mode_t;` 遇上它编不过。
     MSVC 的定义没动。
  3. **`COWKIT_WIN32RHI_HDR=0`（只给 XP / Vista / 7 的构建）现在两种 HDR 都不编**：`setHdr()` 在这种构建里只回答“不能”。
- **Win32RHI 里现在有两种开 HDR 的办法，这一版都留着，没有硬合成一种**（合了就得改 XEphem 或 Consed 其中一边的程序）：
  - `Presenter::setHdr(Hdr)`（0.37.35.08，XEphem）：显示器开没开、多亮由调用的程序自己问，每个窗口说一次。图的最高字节 255 = 越鲜艳越亮，
    0 = 和屏幕其他地方一样。Direct3D 11、12。cowkit_x11/graphics、cowkit_motif 的 XPresenter 用它。
  - `Look`（0.37.38，Consed 的 Win32 界面）：全局设一次，每个 Presenter 自己问显示器、自己跟着变。最高字节是两个标记位：
    `MarkUi`（不提亮）、`MarkSharp`（FXAA 不碰）；没标的像素都提亮。只有 Direct3D 11。
  - 规矩：调用方开了 `setHdr()` 的 Presenter 不理 Look；`presentDrawn()`（显卡直画）不套 Look。
  - **要 Forrest 定的**：以后留哪一种。XEphem 那边的设置、性能显示、HDR 提示（cowkit_x11/graphics，不要 Qt、不要 X）和 Consed
    gui/win32 自己写的那套是同一件事做了两遍；另外 XEphem 0.37.35.09 因为“CPU 画的画面开了只会变糊”去掉了 FXAA，Consed 29.4.0.90
    刚加了 FXAA（文字做了标记不抹）。
- `win32rhi/tests/rhi_look.cpp`：加第 6 段，`setHdr()` 和 Look 放在一起（Wine 的交换链不收 scRGB，这段在 Wine 里只查“什么都没变”）。
- 测试见 TESTS.md。没试过的：MSVC、真 Windows、QT 后端（这台机器的 Qt 6.8.3 链接不了，缺 ICU）、真 HDR 显示器。

## 0.37.38.00 · Win32RHI: the Look -- HDR and FXAA in the Direct3D 11 presenter (trunk, 2026-12-23; for Consed's Win32 GUI)

Requested by Forrest Cowcat (2026-12-22 20:51, Consed's Win32 GUI: "HDR、MSAA 4x、FXAA"; the rule of 07:56 "win32的hdr
完全就是 系统支持hdr就编进hdr 不支持就不编" and 08:01 "如果 win7要跑 win10 也要跑 那就得先编进去了"). From 0.37.37.00.
With the Look left as it starts (everything off) nothing changes: the same swap chain, the same pixels, the top byte
of a pixel not looked at.

Win32RHI stays what it is, a presenter of a picture drawn on the CPU. New is what it may do with the picture on the way
to the screen -- "the last step":

- `win32rhi.h`: `struct Look { hdr, fxaa, boost, testWhite, testPeak, keepFrame }`, `setLook()` / `look()` (for every
  presenter, from its next present); `enum class Feature { Hdr, Fxaa }`, `compiledWith()`, `supports()` (this build
  has it and the started API can -- in this version Direct3D 11; the other APIs say no and present as before); the
  marks `MarkUi` and `MarkSharp` in a pixel's top byte (only looked at while the Look has hdr or fxaa);
  `struct HdrState { on, white, peak, why }`; three new virtual functions of `Presenter` with defaults:
  `hdrState()`, `refreshHdr()`, `lastFrame()`.  **A program that has Presenter classes of its own, or objects compiled
  against 0.37.37's header, must be compiled again (the class got three virtual functions).**
- `d3d11/rhi_d3d11.cpp`
  - FXAA: the pixel shader smooths edges (the short form of FXAA -- four diagonal neighbours find an edge and its
    direction, four taps along it; a linear sampler was added for the taps).  Pixels marked `MarkSharp` and the eight
    around them stay as drawn: a caller marks its text, which FXAA would make grainy.
  - HDR: with the Look's `hdr` and a display whose HDR is on, the flip-model swap chain's buffers become
    `DXGI_FORMAT_R16G16B16A16_FLOAT` with the colour space scRGB (`ResizeBuffers` + `IDXGISwapChain3::SetColorSpace1(
    DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709)`), and the shader writes linear light: sRGB decoded, times the display's
    SDR white (in units of 80 nits) for neutral colours, up to `boost` (1.5) times that for saturated ones, never above
    the display's peak; `MarkUi` pixels at SDR white whatever their colour.  The display is asked at a presenter's
    first present, after `setLook()`, and whenever the caller calls `refreshHdr()` (every few seconds is meant):
    `IDXGIOutput6::GetDesc1` of the window's monitor through a new DXGI factory (HDR on: its colour space is
    `RGB_FULL_G2084_NONE_P2020`; the peak: `MaxLuminance`), the SDR white from `DisplayConfigGetDeviceInfo` type 11
    (`DISPLAYCONFIG_SDR_WHITE_LEVEL`; 200 nits when Windows does not say).  Refused anywhere -- no flip model, no
    `IDXGISwapChain3`, the colour space not supported -- the buffers go back to B8G8R8A8 and `hdrState().why` says
    which.  HDR off (the Look's, or the display's): the swap chain and every pixel are 0.37.37's.
  - One exe for Windows 7 and Windows 10: nothing new is imported.  `IDXGIOutput6` and `IDXGISwapChain3` come from
    `QueryInterface`; `CreateDXGIFactory1`, `GetDisplayConfigBufferSizes`, `QueryDisplayConfig` and
    `DisplayConfigGetDeviceInfo` are looked up by name.
  - `COWKIT_WIN32RHI_HDR` (CMake option, ON by default; the compile definition `COWKIT_WIN32RHI_HDR=0` otherwise): OFF
    compiles no line of HDR, for a build that is only for Windows XP / Vista / 7.  `compiledWith( Feature::Hdr )` tells.
  - Tests: `Look::testWhite` / `testPeak` take the display to have HDR on with these values (the system is not asked, a
    refused colour space does not stop it); `Look::keepFrame` keeps what each present drew, `lastFrame()` hands it out
    as floats.  So the look can be checked without an HDR display and without reading the screen.
  - Written anew for CowKit (MIT): no line comes from Qt.
- `tests/rhi_look.cpp` (new; `rhi_look` in the standalone CMake build): 35 checks on a 64 x 48 picture.
- `CMakeLists.txt` (win32rhi): the option above, the test; the standalone project's version is 0.37.38.00.
- MSAA is not here and cannot be: it works while triangles and lines are rasterized on the GPU, and Win32RHI is handed
  a finished picture.  It belongs to drawing on the GPU (tier 3d), which this version does not start.
- Not in this version, as before: the xpthunk changes that come through Nestopia; the assert in Win32RHI's stop(), the
  "Direct3D 9 later" comments, the Win32 GUI's pieces.  HDR and FXAA in the other backends (Direct3D 12 would be next).

## 0.37.37.00 · the POSIX prelude for MinGW-w64 (trunk, 2026-12-22; found building the Consed Qt 5 GUI's MinGW builds)

Requested by Forrest Cowcat (2026-12-22 20:49 "给qt5 的posix 也换成你这个主干的", 20:51 "你知道我说的 要补的是 mingw支持吧").
From 0.37.36.00. With MSVC nothing changes: every MSVC line is where it was, behind `#else /* MSVC */` or `_MSC_VER`.

Why: Consed's merged tree has one POSIX layer on Windows, this prelude, and it was MSVC-only. The Qt 5 GUI's two MinGW
builds (Windows x64 with MSYS2's Qt 5.15; Windows XP, i686, with xpthunk) stopped at six files: `cowkit_socket_read`,
`cowkit_socket_close`, `flock` / `LOCK_EX` / `LOCK_UN`, `<sys/utsname.h>`, `<sys/socket.h>`, `mkdir( path, mode )`.

- `cowkit_posix/prelude/include`: a header MinGW-w64 has too -- unistd.h, dirent.h, pthread.h, strings.h, libgen.h,
  sys/types.h, sys/time.h, sys/param.h, sys/file.h -- includes MinGW-w64's own first (`#include_next`) and then declares
  only what that lacks: getuid / geteuid / getgid / getegid, getppid, sbrk, fork, cowkit_socket_read / _close (unistd.h);
  uid_t, gid_t, caddr_t (sys/types.h); flock and LOCK_* (sys/file.h); MAXPATHLEN (sys/param.h). The other headers
  (sys/socket.h, sys/utsname.h, sys/wait.h, pwd.h, regex.h, fnmatch.h, netdb.h ...) are the same for both compilers.
- `cowkit_posix_prelude.h` (forced in with gcc's `-include`): the MSVC-only renamings stay under `_MSC_VER` (MinGW-w64
  keeps the C runtime's POSIX names; off_t / fseeko are 64-bit there with `-D_FILE_OFFSET_BITS=64`); popen / pclose only
  if not there; `NULL` -> `nullptr` for MSVC only; localtime_r / ctime_r for MinGW-w64 from localtime() / ctime(), so
  Windows XP's msvcrt.dll is enough (as msvc/msvcPosix.h's MinGW section, which a program on the prelude no longer needs).
- `fork` with MinGW-w64 is `cowkit_fork()` behind a function-like macro: gcc knows fork as a built-in that returns int,
  and MinGW-w64's pid_t is 64 bits wide on 64-bit Windows (a warning otherwise). It still returns -1, errno ENOSYS.
- `prelude/src`: with MinGW-w64 the code leaves out what MinGW-w64 has itself -- opendir / readdir / closedir /
  rewinddir, sleep, basename / dirname (posix_files_compat.cpp) and the pthread functions (posix_win32_compat.cpp, all
  of pthread_compat.cpp: winpthreads). The file list of a build stays the same for both compilers.
- CMakeLists.txt: with MinGW the prelude gets `_FILE_OFFSET_BITS=64`, ws2_32 and advapi32, and the new test
  `cowkit_posix_mingw_prelude_test` (cowkit_posix/tests/mingw_prelude_test.cpp).
- Not in this version, as before: the xpthunk changes that come through Nestopia; the assert in Win32RHI's stop(), the
  "Direct3D 9 later" comments, the Win32 GUI's pieces.

## 0.37.36.00 · rhi_qt5 (trunk, 2026-12-22; from the Consed Qt port 29.1.0.19, the Qt 5 line)

Requested by Forrest Cowcat (2026-12-22 22:55 "先把 qt5 那条线的东西合并进来 gui 猫包 菲猫包 都加进来"). Synced into the trunk
in the Consed chat (part 0) from part 4's package qt5_rhi_for_trunk_2026-12-22.tar.gz (sha256 b1a79439...f5cfe274). From
0.37.35.00; nothing that was there changes.

- New `cowkit_originals/rhi_qt5/`: RhiWidgetQt5 (a QRhiWidget for Qt 5.15), the HDR switch (RhiHdrQt5 / RhiHdrSwitchQt5),
  dxbcForQsb_qt5 (Direct3D bytecode into Qt 5's .qsb files), tests/windowPixels_win (a window's pixels, for comparing
  pictures), tests/rhiWidget_qt5_test, shaders, README.md, CMakeLists.txt, rhi_qt5.pri. Written for the port: no Consed
  and no Qt code in it. Namespace cowkit::originals.
- CMakeLists.txt: with COWKIT_QT_MAJOR=5, `add_subdirectory(cowkit_originals/rhi_qt5)`. It needs a Qt 5.15.2 patched
  with not_cowkit's not_cowkit_qtbase/5.15.2 (public QRhi; not_cowkit 0.3.0); with another Qt 5 it leaves itself out.
- Not in this version (they come to the trunk through Nestopia, Forrest 2026-12-22 18:44): the xpthunk changes the
  Qt-Multimedia-on-XP chat numbered 0.37.35.01 - 0.37.35.55. Still waiting from the trunk's own list: the assert in
  Win32RHI's stop(), the "Direct3D 9 later" comments, the Win32 GUI's pieces.

---

# XEphem 那条线自己的记录（0.37.35.01 – .20，从 0.37.35.00 分出去；0.37.39.00 并进主干）

## 0.37.35.20（2026-12-23）· 深色标题栏（移植 XEphem 时发现）

X 程序换成深色配色时，Windows 的标题栏还是白的。
- 新加 `CowkitX11SetTitleColors(dark, caption, text)`（include/cowkit_x11.h）：dark 不是 0 时，所有 X 窗口的标题栏变深色，Windows 11 上还用给的底色和文字色（0xRRGGBB），以后开的窗口也跟着；dark 是 0 时还给 Windows 自己的颜色。Windows 以外什么都不做。不调用的程序（如 Consed）和以前一样。
- **graphics/gfxwin_win32.h/.cpp**：`setTitleColors`、`titleBar`（DwmSetWindowAttribute 的 20、35、36，运行时才找这个函数，旧 Windows 没有就不变），两种窗口后端共用。做法和 cowkit_motif/Xm/Theme_win32.cpp 的一样。
- **core/backend.h、core/graphics.cpp**：后端多一个函数 `titleColors`。自己写后端的，要补上它。
- **win32/backend_win32.cpp、qt/backend_qt.cpp**：实现它。菜单、提示这类没有标题栏的窗口不动。Qt 那边在每次建好系统窗口时再设一次。
- 没试过：真 Windows 上的样子；Qt 后端这次的改动只用 Qt 6.8.4 的 Windows 头文件检查过语法，没有编成 Windows 程序。

### 合并到主干（Consed 的 part0）：从 0.37.35.17 起动过的文件

只有下面这些，没有新文件，没有删文件；libX11、Motif 的文件没动。每个版本改了什么见下面各条。

| 文件 | 哪个版本动的 |
|---|---|
| cowkit_motif/cowkit_motif_core.cmake、cowkit_x11/cowkit_x11.cmake | 18 |
| cowkit_motif/tests/scene_test.cpp | 18 |
| cowkit_motif/Xlib/XPresenter.h、.cpp，cowkit_motif/Xm/DrawingA_win32.cpp、GraphicsMenu_win32.cpp | 19 |
| cowkit_x11/graphics/gfxhud.cpp | 18、19 |
| cowkit_x11/graphics/gfxhud.h | 19 |
| cowkit_x11/graphics/gfxwin_win32.h、.cpp | 20 |
| cowkit_x11/core/graphics.cpp | 18、19、20 |
| cowkit_x11/core/backend.h | 20 |
| cowkit_x11/include/cowkit_x11.h | 19、20 |
| cowkit_x11/win32/backend_win32.cpp | 19、20 |
| cowkit_x11/qt/backend_qt.cpp | 20 |
| 只改版本号：README.md、VERSION.txt、CMakeLists.txt、win32rhi/CMakeLists.txt；还有本文件 | 18、19、20 |

## 0.37.35.19（2026-12-23）· 性能显示的颜色、程序图标（移植 XEphem 时发现）

Forrest 试 XEphem 71 时提的。不调用新函数的程序（如 Consed）颜色不变。
- **cowkit_x11/graphics/gfxhud**：新加 `setTextColors(api, rates, gpu)`；X 程序用 `CowkitX11SetGraphicsColors`。第一个颜色也用在箭头和收起时的三角上。原来的颜色是默认值，只有收起时的三角原来是另写的常数，值相同。
- **cowkit_x11/win32/backend_win32.cpp**：窗口图标先找程序自己资源里的 1 号图标，没有才用 Windows 的默认图标。
- **cowkit_motif/Xlib/XPresenter、Xm/GraphicsMenu_win32.cpp**：图形 API 都用不了、退回 GDI 时，Graphics API 菜单底下写出原因（`XPresenter::trouble()`）。

## 0.37.35.18（2026-12-23）· MSVC 的警告（移植 XEphem 时发现）

Forrest 用 MSVC（中文 Windows，代码页 936）编 XEphem 70 的 build.log。行为不变。
- **cowkit_motif_core.cmake**：cowkit_motif_xcanvas 里从 cowkit_x11/core、graphics 拿来的文件没带 `/utf-8`，每个都报 C4819；现在整个库都带。
- cowkit_motif、cowkit_x11 自己的文件加 `_CRT_SECURE_NO_WARNINGS`（C4996：getenv、fopen、strcpy、sscanf）。libX11 的文件照旧用 cowkit_c_names.h。
- **cowkit_x11/graphics/gfxhud.cpp**：`write` 的参数 bold 和字模表同名（C4459），改叫 heavy。
- cowkit_motif/tests/scene_test.cpp、cowkit_x11/core/graphics.cpp：补 `#include <algorithm>`（用了 std::max，较旧的 MSVC 编不过）。
- 和以前一样，交给 Consed 那边时合并。

## 0.37.35.17（2026-12-23）· “Drawn by the GPU”和 MSAA，QRhi 也有（移植 XEphem 时发现）

Forrest：“那你 补上吧”。0.37.35.10 的显卡直画原来只有 Win32RHI 的 Direct3D 11 会，现在 QRhi 也会：Direct3D 11、12、Vulkan、OpenGL、Metal 用同一份代码。所以 Motif 程序在 QT 后端上也能开。

- **cowkit_x11/qt/rhidraw_qt.h/.cpp**（新）：每个视图的图形按三角形画，带 MSAA（最多 8x，看显卡），再贴到窗口的画面上，上面放 HUD。规则和 win32rhi/d3d11 那份一样：默认关；矩形、文字、图片还是整像素；GXxor 也行；存图读的还是 X 自己画的像素。着色器在 qt/rhi/shape.vert、shape.frag、sprite.frag（.qsb 已经编好放在树里）。
- rhipresent_qt：`present` 多一个参数，`canDraw()`、`maxSamples()`；显卡画不了就退回像素。backend_qt、graphics_qt 接上；拼一帧的 `gpuFrame()` 从 gfxwin_win32.cpp 搬到 gfxhud.cpp，两边共用。
- **修 0.37.35.10 起的毛病**：WIN32 后端配 GDI_QPAINTER 或 QPAINTER 画图时，菜单里能开“Drawn by the GPU”，可画图的那一半不把矩形、文字、复制记进图形清单，开了画面会不对（读代码发现的，这两种配法没有单独试过）。draw_qt.cpp、draw_bridge_qt.cpp 现在也记。
- cowkit_motif：`XPresenter` 的 QRhi 那种也有 `canDraw`、`presentDrawn`，原生 Win32 界面配 QRhi 时一样能开。菜单里的提示改成 “Needs Direct3D 11, or QRhi”。
- 测试：xgpudrawtest（新，两个 ctest：平常一次，设备丢失一次）：从屏幕上读回来，矩形、文字、图片一个像素不差，斜线和圆在原位、边缘有过渡色，GXxor 画两次什么都不剩，关掉以后和 X 的画面相同。OpenGL 和 Vulkan 都试过（Mesa llvmpipe）。API 不会画的地方它说 SKIP。
- 没试过：真显卡、Direct3D 12、Metal。
- 和以前一样，交给 Consed 那边时合并。

## 0.37.35.16（2026-12-23）· 管道、在画面上面临时画东西（移植 XEphem 时发现）

- **cowkit_motif/Xm/Fifo_win32.h/.cpp**（库 cowkit_motif_xm）：`FifoIn`、`FifoOut`，Motif 程序用 FIFO 加 XtAppAddInput 做的事，Windows 上用命名管道做：别的程序往 `\\.\pipe\名字` 写一行，程序就在自己的消息循环里收到一行；往外写的那个和 O_WRONLY|O_NONBLOCK 一样，有人在读才打得开。只收本机的。
- **cowkit_motif/Xm/DrawingA_win32**：`drawingAreaOver`，在画面上面再画一层，不动画面本身，代替 GXxor 画了再擦（比如跟着鼠标走的文字和线）。
- **cowkit_motif/Xm/Scale_win32**：`scaleSetRange`，等于改 XmNminimum、XmNmaximum。
- 和以前一样，交给 Consed 那边时合并。

## 0.37.35.15（2026-12-23）· 把 PostScript 画到 Windows 打印机（移植 XEphem 时发现）

XEphem 打印是写 PostScript 再交给 lpr，Windows 没有 lpr，普通打印机也不认 PostScript。
- **cowkit_motif/Xm/PSPage_win32.h/.cpp**（库 cowkit_motif_xm，多链一个 comdlg32）：`psPrint`，弹出 Windows 的打印对话框，选好就印；`psPage`，把一页 PostScript 画到任何 HDC 上（打印机、预览）。是个只够用的小解释器：路径、线宽、虚线、填充、裁剪、灰度和彩色图像、几种常用字体的字，过程定义和 for/if/repeat；不认的运算符报出名字。
- **cowkit_x11/Xlib/DrLines.cpp、cowkit_motif/Xlib/XCanvas.cpp**：只有一个点的 XDrawLines 什么都不画，和 X 服务器一样（ProcPolyLine）。原来会画一个点，XEphem 的气象图海岸线因此多出 179 个点。
- 和以前一样，交给 Consed 那边时合并。

## 0.37.35.14（2026-12-23）· 主题能按控件种类配颜色和字体（移植 XEphem 时发现）

Motif 的颜色和字体是按控件种类给的（`XmLabel.foreground`、`XmTextField.background`、`XmList.fontList`……），XEphem 的 Colors 和 Fonts 窗口改的就是这些。Windows 的控件和我们的主题原来只有一种文字色、一种底色。
- **cowkit_motif/Xm/Theme_win32**：`Theme` 最后加了 labelText、buttonText、toggleText、menuText、fieldText、boxText、listText、tipText 和 field、box、list 几种底色，不给就还是 text 和 base，原来的主题不用改。`themeSetFonts` 给每种控件一种字体，后来才建的控件也跟着走。
- **cowkit_motif/Xm/ThemeBars_win32**：窗口的滚动条（WS_VSCROLL、WS_HSCROLL）按主题的颜色画，鼠标在上面的点和拖也自己管（Windows 只有白的和灰的两种，拖的时候还老是画自己的）。Forrest 看截图发现滚动条颜色没变过来。自己滚动的窗口在 WM_VSCROLL 里用 `themeTrackPos` 代替 nTrackPos，在消息之外 SetScrollInfo 后调一下 `themeBars`。
- **cowkit_motif/Xlib/XText_win32**：`windowsFont`，一个 X 字体名（XLFD）对应的 Windows 字体，给控件用。
- **cowkit_motif/Xlib/XCanvas**：`fontNames`，等于 XListFonts。
- 和以前一样，交给 Consed 那边时合并。

## 0.37.35.13（2026-12-22）· 性能显示浮在外面时关窗口，不再读写已经释放的内存（移植 XEphem 时发现）

- **cowkit_x11/qt/graphics_qt.cpp**：性能显示拖出来成了小窗口以后，把它所在的 X 窗口销毁掉，小窗口要等下一轮事件才真的删，中间如果来一次重画，就去画已经释放的那份显示，写坏堆，程序随后随机崩。XEphem 65 大测时 xgraphicstest 崩了一次，valgrind 指到这里；08 起就有。现在一关就和显示断开，之后来的重画和鼠标都不理。只有 Qt 画的 X 程序有这个问题，Win32 那份是当场删的。
- 和以前一样，交给 Consed 那边时合并。

## 0.37.35.12（2026-12-22）· 上下两块之间能拖的分隔条（移植 XEphem 时发现）

XEphem 的 Gallery 窗口上面是图、下面是说明，Motif 用 XmPanedWindow 让人拖中间的分隔条，Windows 没有现成的。
- **cowkit_motif/Xm/PanedW_win32.h/.cpp**（库 cowkit_motif_xm）：`createSash`，横的分隔条，拖的时候告诉程序挪了多少，两块多大由程序自己定；键盘上下键也行。颜色跟主题走。
- 和以前一样，交给 Consed 那边时合并。

## 0.37.35.11（2026-12-22）· 主题也管表格、下拉框和进度条（移植 XEphem 时发现）

XEphem 63 的 Data Table 是 Windows 的列表视图，Glass 主题下还是白的。
- **cowkit_motif/Xm/Theme_win32**：列表视图（SysListView32）和它的表头、下拉框（只能选的那种）、进度条现在也按主题的颜色。深色下表格线太亮，开着主题时不画，换回 Windows 自己的样子时恢复。
- **cowkit_motif/Xm/ScrolledW_win32**：画面比窗口小时，空出来的地方用调色板的槽色，不再是 Windows 的灰。
- 和以前一样，交给 Consed 那边时合并。

## 0.37.35.10（2026-12-22）· 显卡直接画，带 MSAA（移植 XEphem 时发现）

Forrest：“加个选项，就是 gpu 直画模式，那个就不严格像素对齐，这样也就能加 mxaa 了”。
- **cowkit_x11/graphics/gfxscene**：画过的东西记成图形（线、圆弧、多边形是三角形，文字是遮罩，图片照旧），不是像素。画面被整个盖掉时清空；同一处反复画的数字、橡皮筋不会越积越多；图形太多就回到像素。X 的像素中心在整数，显卡在一半，图形挪半格；矩形、文字、图片还是整像素，不糊。
- **cowkit_x11/core/scenetap**：每个画图调用同时记进 Scene，xraster.cpp、midraw.cpp、draw_gdi_only.cpp 和 XCanvas_paint.cpp 各加一行。没有对应图形的（平铺、点画、别的 GC function）把画出来的像素当图片放进去。关着时只多一个判断。像素照样画，XGetImage、存图、打印不变。
- **Win32RHI**：`Presenter::presentDrawn`、`canDraw`、`maxSamples`，加 `Drawing`、`Sprite`、`Atlas` 等。**只有 Direct3D 11 能画**；别的 API、GDI、QPainter、QRhi 还是 CPU 画，菜单里这一项是灰的。着色器不用 SV_ClipDistance（Wine 9 的编译器不认），裁剪在像素着色器里做。
- 选项 `draw`（cpu / gpu）、`msaa`（off、2、4、8），环境变量 COWKIT_GRAPHICS_DRAW、_MSAA；菜单 Drawn by the GPU 和 Anti-aliasing。默认 CPU 画。X 程序换了以后要自己重画一次。
- **XCanvas**：`copyArea`（图形也一起过去，putImage 只有像素）、`scene`。
- 测试：cowkit_motif/tests/scene_test.cpp，随机画，图形和 X 的像素比：矩形、文字、图片、复制、橡皮筋一个像素不差，线和圆弧只在边上差一点。

## 0.37.35.09（2026-12-22）· 性能显示收成一列、开着不再变卡；拖动用的小手（移植 XEphem 时发现）

Forrest 试了 XEphem 58 之后提的。
- **性能显示能收成一列**：鼠标放到它左边出现右箭头，点一下左边一列收起来，再点展开，动画和 Consed 的一样；小窗口、右键菜单（One column）也能。`cowkit_x11.h`：`CowkitX11GraphicsDo` 的 "column"，`COWKIT_X11_GRAPHICS_NARROW`。
- **开着性能显示，窗口变卡，改掉**：08 照 Consed 的做法，显示器每刷新一次就把窗口重新送一遍；几个窗口一起开时，程序自己的消息排在后面。现在它不主动要画面，只数程序画了几次，每秒更新两次数字，程序一秒没画就写 idle；只有收起、展开这类小动画还按刷新率走。1% low 不算超过四分之一秒的空档。
- 问显示器是不是 HDR 改到别的线程里（一次几十毫秒，以前每 3 秒卡一下）。
- **去掉 FXAA**：Forrest 试了，CPU 画的画面开了只会变糊。
- **cowkit_motif/Xm/DrawingA_win32**：`handCursor()`，抓着画面拖的小手（Windows 只有指着的那种）。**ScrolledW_win32**：`scrolledWindowRoom`。
- 和以前一样，交给 Consed 那边时合并。

## 0.37.35.08（2026-12-22）· 图形设置、性能显示（HUD）、HDR，不要 Qt 也能用；Motif 程序和 Win32 程序都有（移植 XEphem 时发现）

Forrest 要 Consed 的 Graphics Settings、HUD、HDR 在 XEphem 的 Motif 和 Win32 两边都有。以前这套只有 Qt 版（cowkit_originals/rhi），现在有一份不要 Qt、不要 X 的，两边共用。
- **cowkit_x11/graphics/**（新，不要 Qt、不要 X）：`gfxhud.h/.cpp` 是全部设置（图形 API、性能显示、HDR、阴影、抗锯齿、垂直同步）、性能显示的样子和鼠标操作（三角收起 / 打开、拖出去变小窗口、HDR 角）、FXAA、HDR 提亮；`gfxload.cpp` 读 GPU 占用；`hudfont.inc` 是没有系统字体时用的字；`gfxwin_win32` 是 Windows 的小窗口、“HDR Unavailable” 提示、菜单文字。东西只在送上屏幕的路上盖，程序画的图（XGetImage、XCanvas）不变；**全关时走原来的路，像素一点不变**。
- **win32rhi/**：Direct3D 11、12 可以开 HDR（FP16 交换链，scRGB）；显示器没开 HDR 就说明原因。Direct3D 9、OpenGL、Vulkan 不开。
- **cowkit_x11**：`cowkit_x11.h` 加 `CowkitX11GraphicsView`、`…GraphicsOption`、`…SetGraphicsOption`、`…ChangeGraphicsOption`、`…GraphicsState`、`…GraphicsDo` 等：X 程序给自己的画图窗口开这些。Qt 和 Win32 两种后端都有。
- **cowkit_motif/Xm/GraphicsMenu_win32**、**Xm/DrawingA_win32**、**Xlib/XPresenter**：Win32 程序的 Graphics Settings 菜单和画图区。
- 环境变量（测试或强制）：`COWKIT_GRAPHICS_HUD`、`_HDRSWITCH`、`_HDR`、`_SHADOWS`、`_VSYNC`、`_AA`。
- 和 Consed 不同：没有 MSAA（画面是 CPU 画好的，MSAA 不起作用），抗锯齿只有 Off 和 FXAA。
- 测试：`gfxhudtest`（不开窗口）、`xgraphicstest`（X 窗口）。HDR 在真的 HDR 显示器上还没试过。
- 和以前一样，交给 Consed 那边时合并。

## 0.37.35.07（2026-12-22）· 给原生 Win32 程序的位图按钮；比例尺可以随时换方向（移植 XEphem 时发现）

XEphem 56 到 59 做星空视图的 Windows 界面，三条工具条上全是 X 位图的按钮，Win32 的按钮画不了 .xbm，也没有按下去就停住、跟着主题换色的样子。
- **cowkit_motif/Xm/PushB_win32.h/.cpp**（库 cowkit_motif_xm）：`createPixmapButton`，XmPushButton / XmToggleButton 的 XmPIXMAP 样子：直接收 .xbm 的数组，按调色板的前景、背景画；不能按时换另一张图（XmNlabelInsensitivePixmap），没有就隔点画。开关按钮没有小方块，按下去停住。点了发 WM_COMMAND / BN_CLICKED，同 Windows 自己的按钮。`Label` 只显示图。
- **cowkit_motif/Xm/Scale_win32**：`scaleSetMaxOnLeft`，用着的时候换 XmNprocessingDirection（星空视图在 Alt/Az 和 RA/Dec 之间切换时，横的比例尺左右对调）。
- **cowkit_motif/Xm/Theme_win32**：菜单右边一栏（"\t" 后面的字）最后一个字会被切掉一点，修好。
- 别的文件没动。和以前一样，交给 Consed 那边时合并。

## 0.37.35.06（2026-12-22）· 原生 Win32 程序的主题层和 XCanvas 的现代字体（移植 XEphem 时发现）

Forrest 要 XEphem 的 Windows 界面默认就是 Glass 主题、现代字体。Win32 的老控件没有整套换颜色的办法，所以在猫包里做一层，别的程序也能用。
- **cowkit_motif/Xm/Theme_win32.h/.cpp**（库 cowkit_motif_xm）：`glassTheme()` 是 Chronos-28 的 Theme.cpp applyGlass 那套颜色。`themeStart` 之后，这个线程开的窗口都自动换样子：菜单（自己画，带快捷字母、勾、圆点、子菜单）、按钮、勾选框、单选钮、分组框、文本框和列表、状态栏、提示、深色标题栏。`setTheme` 随时换，NULL 是 Windows 原来的样子。程序的控件代码不用改。系统对话框（#32770）和 Qt 的窗口不碰。
- **cowkit_motif/Xlib/XCanvas.h**：`XTextEngine`，`XCanvas::setTextEngine` 给 XCanvas 换一个画字的（量字和画字一起换），`drawTextTurned` 画转过角度的字。不设就是 X 的点阵字，像素一点没变。**XText_win32** 的 `windowsText()` 用 Windows 的界面字体，抗锯齿；大小、粗细、斜体从 X 的字体名来，符号字体还归 X。
- **Xm/DrawingA_win32**：新的交换链第一帧过一会儿再显示一次（Wine 里同时开几个窗口时会丢）。
- **Xm/Scale_win32**：`maxOnLeft`（XmMAX_ON_LEFT）；禁用时数字变灰。**Palette_win32**：滑块可以有自己的颜色。
- 别的文件没动。和以前一样，交给 Consed 那边时合并。

## 0.37.35.05（2026-12-22）· 给原生 Win32 程序的 XmScrolledWindow（移植 XEphem 时发现）

XEphem 53 的火星、月球视图比窗口大，要能滚。
- **cowkit_motif/Xm/ScrolledW_win32.h/.cpp**（库 cowkit_motif_xm）：`createScrolledWindow`，照 XmScrolledWindow 的自动滚动：里面放一个 XmDrawingArea，大过窗口时出滚动条，窗口变大时收起来。只用 Windows 自己的滚动条。
- 别的文件没动。和以前一样，交给 Consed 那边时合并。

## 0.37.35.04（2026-12-22）· 给原生 Win32 程序的 XmDrawingArea、XmScale；XCanvas 的五种显示方式（移植 XEphem 时发现）

XEphem 52 的 Windows 界面开始画视图。Forrest 要界面和画法在 CMake 里随便搭，所以 XCanvas 和窗口之间加一层。
- **cowkit_motif/Xlib/XPresenter.h**：把 XCanvas 显示到一个 Win32 窗口。一种做法一个文件：`_win32`（GDI）、`_win32rhi`（Win32RHI，开不了退回 GDI）、`_qt`（QPainter；Qt 6.6 以上可用 QRhi，用 cowkit_x11 的 RhiPresenter，程序不用跑 Qt 的消息循环）。CMake：`COWKIT_MOTIF_PRESENT` = GDI、WIN32RHI、QPAINTER、QRHI。静态编的 Qt 自动带上 windows 平台插件。
- **cowkit_motif/Xlib/XCanvas_xlib.cpp**：同一个 XCanvas 类，用真的 Xlib 调用画在 pixmap 上（`COWKIT_MOTIF_XCANVAS=XLIB`，比如链 cowkit_x11）。XCanvas 加了 `parseColor`（同 XAllocNamedColor）。
- **cowkit_motif/Xm/DrawingA_win32、Scale_win32、Palette_win32**（库 cowkit_motif_xm）：XmDrawingArea（resize、input 两个回调）、XmScale（数字在滑块旁边、点槽按 scaleMultiple 走、按住连走）、它们的颜色。只链 user32、gdi32、comctl32。
- **cowkit_x11/qt/rhipresent_qt.cpp**：Qt 不带 OpenGL 编时有一个没用到的变量，标上 maybe_unused。
- 测试 cowkit_motif/tests/xpresenter_qt_test.cpp（Linux：QPainter 显示出来的像素和 XCanvas 一样）。
- 别的文件没动。和以前一样，交给 Consed 那边时合并。

## 0.37.35.03（2026-12-22）· cowkit_x11 的 WIN32 后端能用 MinGW-w64 编（移植 XEphem 时发现）

Forrest 要 XEphem 的画图后端在 CMake 里随便选。Motif + 直连 GDI、Motif + Win32RHI 不用 Qt，就在 Linux 上用 MinGW-w64（GCC 13）交叉编译来查，原来编不过。
- **cowkit_x11/cowkit_x11.cmake**：libX11 那一串定义是照 MSVC / VcXsrv 列的，里面的 `__i386__`、`_WIN32_WINNT=0x0501` 会让 MinGW 自己的 winnt.h 在 x64 上认不出 CONTEXT，`_TIMEVAL_DEFINED` 又拿掉了 winsock 的 timeval。现在 MINGW 用自己的一串（去掉编译器自己会定义的那些）。MSVC 和 Linux 的定义一个没动。
- 查过：XEphem 50 的 Motif 版用 WIN32 后端编成 .exe（只链 Windows 自带的库，没有 Qt），在 Wine 9.0 里打开主窗口，GDI 画出来的和 Linux 版一样。
- **cowkit_motif 多了不要 Qt 的一半**（Forrest 2026-12-21 定的：Motif 有、Win32 没有的东西，移植时做出来就放猫包）。照猫包的规矩，名字不带 _qt 的不用 Qt：
  - `cowkit_motif/Xlib/Xrm.h`：`cowkit::motif::XrmDatabase`，X 的资源库（读资源文件、按 Xrm 的先后规则查），原来是 XEphem 48 的 GUI/win32/resdb。
  - `cowkit_motif/Xlib/XCanvas.h`：`XCanvas`、`XPen`，在一块 32 位像素的内存上照 X 的规则画（调用同 Xlib 的画图调用，像素同真 X server），原来是 XEphem 49 的 GUI/win32/xcanvas。画法就是 cowkit_x11/core 的那些文件，只读 X 的头文件，不链 libX11。
  - 编法：`-DCOWKIT_MOTIF_CORE=ON`（默认关），或者单独 include `cowkit_motif/cowkit_motif_core.cmake`；库 cowkit_motif_core（Xrm）、cowkit_motif_xcanvas（要 COWKIT_X11_LIBX11_DIR）。
  - 测试 cowkit_motif/tests/xcanvas_test.cpp（和真 X server 逐像素比）；Xrm 的对照测试在 XEphem 的 tests/resdb_test.cpp。
- 别的文件没动。和以前一样，交给 Consed 那边时合并。

## 0.37.35.02（2026-12-22）· 细线、圆和斜体字的四处像素对上真 X server（移植 XEphem 时发现）

XEphem 的 Windows 原生界面不用 X 也要画出和 X 一样的视图：它把 cowkit_x11/core 的光栅化（xraster.cpp、midraw.cpp + mi/、text.cpp、fonts.cpp）原样编进去，底下换成一块内存（XEphem 的 GUI/win32/xpaint_be.cpp，规则照 qt/draw_qt.cpp）。XEphem 的 tests/xcanvas_test.cpp 把随机的画图调用（17 种：矩形、线、折线、线段、点、弧、填弧、多边形、字、图像；16 种 GC 函数、平面掩码、线宽、虚线、端点、拐角、填充规则、弧模式、裁剪矩形、XEphem 的 11 种字体）同时画到 Xvfb 21.1 的 pixmap 和这块内存上，逐像素比。第一次 3000 次里 51 次不同；剔掉测试自己的毛病（非凸多边形用了 Convex，X 里结果未定义）后剩下四类，都只在 GC 函数不是 GXcopy 或用双色虚线时看得出来。XEphem 的橡皮筋框、缩放框用 GXxor，所以要对。
- **core/xraster.cpp**（1）LineDoubleDash 的细线：服务器（fbBresDash）一段一段画，每段边走边画前景和背景点，段和段相交处留下的是后画那段的颜色。原来先画全部前景再画全部背景。现在双色虚线每段画完就交出去。
- **core/xraster.cpp**（2）闭合细折线（XDrawRectangle 也是）：fbbits.h 的 POLYLINE 只有在最后一段两端都在合成裁剪区（裁剪矩形和画布的交集）范围内时才不重画起点；有一端出界时这段交给 fbSegment，起点照画。原来一律不重画，GXxor 的矩形伸出窗口边时左上角那一点和服务器不同。
- **core/midraw.cpp + core/mi/mibridge.c/.h**（3）细的实线弧：服务器（fb/fbarc.c fbPolyArc）一个一个画，整个落在裁剪区里的由 fbbits.h 的 ARC 画，不是 mizerarc.c。两者只差一处：偶数直径的整圆，mizerarc.c 去掉对角线上重复的四个点，ARC 画两次。GXxor 下这四点在服务器上不变。现在这样的弧补画这四点（mibridge.c fbArcRepeats，用 mizerarc.h 的同一套步进）。mi/ 里服务器的文件没动。
- **core/text.cpp**（4）XDrawString：服务器一个字形一个字形画（fbPolyGlyphBlt / miPolyGlyphBlt），斜体字（Times Italic 14）相邻字形的墨迹重叠处，GC 函数作用两次。原来所有字形合成一个掩码只画一次。现在字形墨迹有重叠、又不是 GXcopy 时逐个字形画。XDrawImageString 不变（服务器先填底再用 GXcopy 画字形，一次就对）。
- 查过：xcanvas_test 10 组种子共 62000 次（其中 30000 次强制 GXxor、GXequiv、GXinvert、GXandReverse、GXandInverted、GXnand），0 个像素不同；字体度量和 XTextExtents 也全对。GXcopy 下只有（1）看得出来（双色虚线相交处的颜色）；（2）（3）在 GXcopy 下是同一点画两次，（4）只在非 GXcopy 时走新路，画面不变。
- 别的文件没动。和以前一样，交给 Consed 那边时合并。

## 0.37.35.01（2026-12-22）· 头文件检查放过 Qt 适配层；prelude 能用 MinGW-w64 编（移植 XEphem 时发现）

Forrest 21:29（纽约时间）把 0.37.35.00 交给 XEphem，"照着 motif 翻译 win32"。XEphem 47 换上 0.37.35.00，CowKit 编法一编就停在 cowkit_x11_header_check：cowkit_x11/check_headers.cmake 把 win32rhi/ 下所有一层子目录都当 Win32 那一边查"不许有 Qt"，0.37.35.00 新加的 win32rhi/qt/（可选的 Qt 适配层，COWKIT_WIN32RHI_QT）和 win32rhi/tests/qt_contract.cpp、qt_smoke.cpp 本来就用 Qt，于是每次编都报错。
- **cowkit_x11/check_headers.cmake**：收集 win32rhi 文件以后加一行 `list(FILTER w32rhi EXCLUDE REGEX "/win32rhi/(qt/|tests/qt_)")`。这几个文件不编进 cowkit_x11，规矩本来就不管它们；Win32RHI 其余文件照旧查。
- 查过（Linux，Qt 6.4.2，XEphem 的 CowKit 编法）：ctest 26/26，警告还是第三方的那 10 个。
- **cowkit_posix/prelude/include/sys/types.h**：XEphem 的 Windows 原生界面在 Linux 上用 MinGW-w64（GCC 13，win32 线程模型）交叉编译检查，prelude 自己的 posix_files_compat.cpp 编不过：MinGW 的 io.h、stdio.h 要 sys/types.h 给 `_off64_t`，prelude 这份替掉了它。现在遇到 MinGW-w64 自己的头文件时（看 `__MINGW64_VERSION_MAJOR`，不看 `__MINGW32__`：X 的库在 MSVC 下也定义它）先 include 它的 `_mingw_off_t.h`，下面的 off_t 那段就跳过。MSVC 不受影响。修好后 XEphem 的库、测试程序和 Windows 界面用 MinGW 全部编过、链上，0 警告。
- 别的文件没动。和以前一样，交给 Consed 那边时合并。
---

# Nestopia 那条线自己的记录（xpthunk 的 0.37.35.01、.52 – .55，Nestopia 的 0.37.35.55.01 – .07，从 0.37.35.00 分出去；0.37.40.00 并进主干）

## 0.37.35.55.07 · WasapiSink（2026-12-23，从 Nestopia Qt 1.540.109）

Forrest：原版 Nestopia 1.40 的 DirectSound 在今天的 Windows 上声音跳（官方 2008 年的 32 位版也跳；Latency、Memory Pool、VSync 都试过，没用），"DirectSound 给 Windows XP 专属"，现代版走 WASAPI。问到来历："这个既然放菲猫包 属于 它的原型是啥？"——没有原型：只照微软公开的 WASAPI 接口从头写，不看、不抄 Qt 的 WASAPI 后端，也没有 Nestopia 的代码，所以进猫包（MIT），不进菲猫包。从 0.37.35.55.06 来，下面以外一个字没动。
- **cowkit_originals/audio/WasapiSink.h / .cpp**（新）：`WasapiSink` —— devices()、open(设备 id, 采样率, 位数, 声道, 缓冲字节, 原因)、close、bOpen、start、stop、bPlaying、lost、nBufferBytes、nBytesFree、write。
  - 共享模式，`AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | SRC_DEFAULT_QUALITY`（Windows 7 起）：程序给什么格式，系统转成设备的。8 位被拒绝时改要 16 位，write 里自己加宽。
  - 流自己的缓冲可能比要的大；"还能写多少"按程序要的那个大小算（nTargetFrames），所以延迟就是程序给的。
  - start 先放一整个缓冲的静音再开始，之后每次写"播掉的那么多"，缓冲一直是满的。
  - 设备没了（AUDCLNT_E_DEVICE_INVALIDATED 等）：lost() 为真，程序 close 再 open。
  - 这个线程没有 COM 就自己初始化，析构时还回去。接口的 GUID 写在 .cpp 里，不靠 __uuidof / uuid.lib。
- CMakeLists.txt：WasapiSink.cpp 进 cowkit_originals（Windows 以外是空的）；Windows 上链 ole32；测试 `cowkit_wasapi_smoke`。
- 测试：tests/wasapi_smoke.cpp（新，不带 Qt）：44100 / 16 位 / 单声道、48000 / 16 位 / 立体声、22050 / 8 位 / 单声道各放半秒很轻的 440 Hz，像模拟器那样每 16 ms 写一次；看半秒里收了大约半秒的声音、一次不超过缓冲、开始以后没断过。

## 0.37.35.55.06 · Win32RHI 的垂直同步、Qt 适配层马上画（2026-12-23，从 Nestopia Qt 1.540.107）

Forrest：Nestopia 的 Qt + Win32RHI（第 2 种）"能玩但是感觉有一丝卡顿"，Auto 时"画面有一丝丝不跟手"。原因在这边：Win32RHI 的
三个 Direct3D 后端都不等垂直同步就出（D3D11 / D3D12 `Present(0, 0)`、D3D9 `D3DPRESENT_INTERVAL_IMMEDIATE`），Qt 适配层的
setFrame 又不马上画，等窗口下一次 update request。从 0.37.35.55.05 来，下面以外一个字没动；默认和以前一样（Consed 不受影响）。
- **win32rhi.h / win32rhi.cpp**：`setVsync(bool)`、`vsync()`。
- **d3d11 / d3d12**：`Present(vsync() ? 1 : 0, 0)`。**d3d9**：PresentationInterval 跟着 vsync()，变了重建窗口的交换链。
  **opengl**：`wglSwapIntervalEXT`（有才用），每个窗口变了才设。**gles**：EGL 的 `eglSwapInterval`（egl.h 的函数表加了它），
  不走 EGL 时同 opengl。Vulkan 本来就是 FIFO，没动。
- **qt/rhi_qt**：`Window::setPresentAtOnce / presentAtOnce`：setFrame 马上 render()。
- 测试：tests/rhi_smoke.cpp 加 vsyncFrames（默认关；开着 60 帧 ≥ 200 ms 且画对；再关）。

## 0.37.35.55.05 · Nestopia 的又四样（2026-12-22，从 Nestopia Qt 1.540.104）

Forrest："做"（还能搬的）。都是 Nestopia 移植自己写的，没有 Nestopia 原版的代码，所以进猫包（MIT）；声音换算是从 1.40 core 来的，进了菲猫包 0.2.16.03，不在这里。从 0.37.35.55.04 来，下面以外一个字没动。
- **cowkit_originals/settings/PortableSettings_qt.h / .cpp**（新）：`PortableSettingsQt` —— Config { soFileName, abFolderEnv, soRegistryKey }、bFolderMoved、soFolder、soFile、settings()。从 Nestopia 的 Settings（1.540.49 程序旁边的文件，1.540.62 环境变量换文件夹，1.540.77 Windows 进注册表、第一次导入 ini）。Qt Core。
- **cowkit_originals/dj/CdjTempoPanel_qt.h / .cpp**（新）：`CdjTempoPanelQt` —— CDJ 速度区的窗口（TempoRange 四档、refresh、follow，十几个回调）。从 Nestopia 的 BpmAdjust::Panel（1.540.48，样子 1.540.54），代码一样，调主人的地方换成回调；对象名的开头由程序给（Nestopia："NstBpm"，它的测试照旧找得到）。Qt Widgets。
- **cowkit_originals/rhi/rhiSwitchReveal_qt.h / .cpp**（新）：`RhiSwitchRevealQt` —— dShown、bSetNear、bFading、bNear（四条腿内，至少 48 像素）。从 Nestopia HUD 的 Reveal（1.540.54）。
- **cowkit_originals/rhi/rhiSpriteLayer_qt.h / .cpp**（新）：`RhiSpriteLayerQt`、`Sprite` —— create、release、setUniforms、setSprite、beginDraw、drawSprite、fillQuad。从 Nestopia HUD 的 MakePipeline / SetSprite / DrawSprite（1.540.49）。QRhi：在 COWKIT_ORIGINALS_RHI 里编。
- CMakeLists.txt：PortableSettings 在通用的那组，SwitchReveal、CdjTempoPanel 在 Qt 6 那组，SpriteLayer 在 COWKIT_ORIGINALS_RHI 里。测试：nestopia_parts_test.cpp 加 3 条（portableSettings、switchReveal、cdjTempoPanel）。

## 0.37.35.55.04 · Nestopia 那几份 Consed 零件的改动回流（2026-12-22，从 Nestopia Qt 1.540.103）

Forrest："这几个也是我当时要求修正 回流至猫包 但是留着猫包里的名"。Nestopia 1.540.49 从 Consed 抄了一份 rhiCornerSwitch_qt、rhiPerfOverlay_qt、UiTheme_qt、win11_qt、rhiHdr_qt 的决定部分，后来在 Nestopia 里按 Forrest 的要求改过；这一版把那些改动回流进猫包，名字一律用猫包的。Nestopia 删掉自己那几份，改用猫包的。凡是会改变 Consed 现有行为的，都做成开关，默认和以前一样。
- **UiSettings**：Config 加 `fnSettings`（程序自己的 QSettings）、`fnLog`（日志行交给程序，不设就照旧 qInfo）、`bWin11VistaStyle`；新函数 `UiSettings::log`。UiTheme、win11_qt、RhiHdrQt 的 qInfo 都改走它（不设 fnLog 时输出和以前一样，只是 win11 那行字改成 "Windows 11 look, style …"）。
- **UiTheme**：`apply` 改成 public（测试要不存就切）；`setGlassEnabled` 存完马上 sync。
- **win11_qt**：`bWin11VistaStyle` 开着时，Windows 11 外观下经典主题用 windowsvista 风格（Nestopia 1.540.85：windows11 风格的菜单在透明菜单窗口上是黑的、空的）；边框照旧。
- **rhiCornerSwitch_qt**：
  - 抗锯齿加 SSAA：`aaSsaa4_qt / aaSsaa9_qt / aaSsaa16_qt`，存成 "ssaa4/9/16"；环境变量和设置也认 2 / 3 / 4、4x / 9x / 16x、ssaa、1（关）；`nSsaaGrid`、`eSsaa` 互换（Nestopia 1.540.52）。
  - `paintGlass`、`colorGlassText`：玻璃小面板的样子单独拿出来，HdrNoticeQt 自己也用它（1.540.54）。
  - `bSwitchesAlways / setSwitchesAlways`："rhiSwitches"：hover / always（1.540.54）。
  - `HdrNoticeQt::current / soTitle / soText`，`PerfFloatWindowQt::pointTriangle`（测试用）。
  - setShadows、setAntiAliasing 存完 sync。
- **rhiPerfOverlay_qt**：
  - `nFramesPerSecond`：FPS 按最后一秒里帧的间隔算，60.1 帧不再显示 61（1.540.67）。
  - `setNoHdr`：没编 HDR 的程序，API 后面不写 HDR（1.540.101）。
  - `bSetTriangleReveal`、`pointTriangleCorner`：三角显示多少（鼠标靠近才出来，1.540.54）。
  - `setModeNow`、`pointTriangle`、`bNarrow`、`soText`。
  - setCornerFont 换了字马上重画。
  - **修了一个 bug**：bSetTriangleHover 以前在已经带三角的图上再画一次三角（imageContent_ 也跟着带上了），现在从不带三角的图重画。
- **rhiHdr_qt**：RhiHdrQt 的代码挪到新文件 `rhiHdrDecide_qt.cpp`（不要 QRhi，Qt 6 都编；rhiHdr_qt.cpp 只剩 RhiHdrWindowQt）。decide 只决定一次（`reset` 给测试），`soDecision`，`fMaxBoost` = 2、`fPicturePeak`（1.540.81：电视说 1499 尼特时亮处过曝）。日志行改走 UiSettings::log，文字不变（"HDR: …"）。
- 测试：nestopia_parts_test.cpp 加 6 条；它挪到 ui_main 的后面跑（它会设抗锯齿，RhiUiQt 记住以后，CornerSwitchTest 那条环境变量的测试就过不了）。

## 0.37.35.55.03 · Nestopia 的四样进猫包，浮动 HUD 修 300 %（2026-12-22，从 Nestopia Qt 1.540.102）

Forrest："做"（Nestopia 那边早上计划里的猫包 A、B 两组）。都是 Nestopia 移植自己写的，没有 Nestopia 原版的代码，所以进猫包（MIT）。从 0.37.35.55.02 来，下面以外一个字没动。
- **rhiCornerSwitch_qt**：PerfFloatWindowQt 加 `bImageInScreenPixels`（默认 false，和以前一样）。开着时 fnImage 给的图当屏幕像素：`setDevicePixelRatio(devicePixelRatioF())`，窗口大小按 deviceIndependentSize 算，fnArrowSpot 收到的点换成图的像素。Nestopia 1.540.83 在自己那份上修过的同一处（300 % 下浮动以后 3 倍大）。
- **cowkit_originals/rhi/rhiHdrBrightness_qt.h / .cpp**（新）：`RhiHdrBrightnessQt` —— setStore(load, save, log)、attach(owner, get, set)、detach、changed(bool)、bHdr、nForConfiguration、reset。纯 C++17 + `<functional>`，不要 Qt。从 Nestopia 的 QtPort::HdrBrightness。
- **cowkit_originals/rhi/rhiShaderCache_qt.h / .cpp**（新）：`RhiShaderCacheQt` —— path(rhi, folder, api)、load、save（Saved::nothing / written / failed）、warmUp(steps, 标题, 字, 完成的字, objectName)。QRhi + Widgets，跟 rhiHdr_qt 一起编（COWKIT_ORIGINALS_RHI）。从 Nestopia 的 QtPort::ShaderCache 的通用部分。
- **cowkit_originals/audio/OnsetBeatDetector.h / .cpp**（新）：`OnsetBeatDetector` —— Params（nHistory 720、nMinLag 20、nMaxLag 46、nEvery 30、nMinData 360）、reset、add、framesPerBeat。纯 C++11。从 Nestopia 的 BpmAdjust::Detector，算法一样。
- **cowkit_originals/midi/DjDeckMidi.h / .cpp**（新）：`DjDeckMidi`（Deck、Kind、Action、Translator）。纯 C++11。从 Nestopia 的 MidiDeck::Translator，代码一样（成员名按猫包的写法）。程序的类可以从它派生，名字当自己的用。
- CMakeLists.txt：OnsetBeatDetector、DjDeckMidi、rhiHdrBrightness_qt 进 cowkit_originals；rhiShaderCache_qt 在 COWKIT_ORIGINALS_RHI 里；测试 cowkit_originals/tests/nestopia_parts_test.cpp（新）。

## 0.37.35.55.02 · QrhiPresenter_qt：不是 Qt 程序的窗口，用 Qt 的 QRhi 显示（2026-12-22，从 Nestopia Qt 1.540.98）

Forrest："Win32 + QRHI"、"先不测 你继续推进"。原版 Nestopia 1.40 的 Win32 界面（不是 Qt 程序、C++14）要用 Qt 的 QRhi 出画面。这件事和 Win32RHI 的 Presenter 一样，只是反过来：Win32RHI 是不用 Qt 自己画，这个是借 Qt 画。是 Nestopia 移植自己照 Qt 文档写的，没有 Nestopia 的代码，所以进猫包（MIT）。从 0.37.35.55.01 来，别的一个字没动。
- cowkit_originals/rhi/QrhiPresenter_qt.h（新）：纯 C++11，不含 Qt、不含 windows.h（窗口是 void* HWND），C++14 的程序直接 include。形状照 win32rhi.h：Api（D3D11、D3D12、D3D9、OpenGL）、key / displayName / apiOfKey、built、Image（0x00RRGGBB，自上而下，stride 按像素）、Result（Ok、DeviceLost、Failed）、start / stop / started / info、Presenter::present、createPresenter(hwnd, why)。命名空间 cowkit::originals::qrhi。
- QrhiPresenter_qt.cpp（新，C++17 + Qt）：
  - 没有 QGuiApplication 就建一个，参数 `-platform windows:dpiawareness=0`（程序原来的 DPI 设置不动），建了就留到程序结束。程序自己的消息循环照旧，Qt 给自己发的消息也由它分发。
  - 程序一个 QRhi：D3D11、D3D12（Qt 6.6 起）、OpenGL（带 fallback surface）；D3D9 要 Qt 打过菲猫包的 QRhi D3D9 补丁、着色器有 SM3 字节码（COWKIT_QRHI_D3D9 + COWKIT_QRHI_SM3）。
  - 每个 Presenter：在程序窗口的客户区左上角**自己开一个子窗口**，大小 = 图的大小。不直接用程序窗口，是因为 Qt 从 Windows 读外来窗口的大小时，会按它自己算的边框去掉一块，带菜单栏的窗口算出来就不对，交换链的大小就错了。子窗口 WM_NCHITTEST 回 HTTRANSPARENT，鼠标消息照样到程序窗口；父窗口加 WS_CLIPCHILDREN。这个子窗口用 QWindow::fromWinId 包起来建交换链，NoVSync（原版 D3DPRESENT_INTERVAL_IMMEDIATE）。
  - present：图传成纹理（BGRA8；没有 BGRA8 就用 RGBA8，上传时换字节；`COWKIT_QRHI_RGBA8=1` 强制走这条，测试用），铺满一个四边形，最近邻，不透明。交换链过期就重建；设备丢了回 DeviceLost。
  - 静态 Qt：定义 COWKIT_QRHI_IMPORT_WINDOWS_PLUGIN 时在这个文件里 Q_IMPORT_PLUGIN(QWindowsIntegrationPlugin)，程序自己不用有 Qt 源文件。
- QrhiPresenter_qt.vert / .frag（新）：GLSL 440，一个 mvp（clipSpaceCorrMatrix × 0..1 正交），一张纹理。SPIRV-Cross 给 HLSL 30 生成的代码带 gl_HalfPixel，D3D9 后端按视口填。
- QrhiPresenter_qt.cmake（新）：`cowkit_qrhi_presenter(<库名>)` 建静态库。qsb 先找 Qt 套件自己的，再找 `C:/Qt/<版本>/msvc2022_64/bin`（没编 qtshadertools 的 x86 静态 Qt 没有 qsb），或者用 COWKIT_QSB 指定。fxc 先找 PATH 再找 Windows Kits：有 fxc 就 `qsb -c`（D3D9 要 HLSL 30 的 DXBC），没有就只给 HLSL 50 源码（D3D11 / 12 启动时自己编），没有 D3D9。Qt 的 rhi/qrhi_platform.h 里有 QRhiD3D9InitParams，才算这个 Qt 有 D3D9 后端。
- QrhiPresenter_qt_embed.cmake（新）：把两个 .qsb 写成 C 数组（QrhiPresenter_qt_shaders.inc）。不走 Qt 资源系统，这样静态程序不用 Q_INIT_RESOURCE。
- CMakeLists.txt：选项 COWKIT_QRHI_PRESENTER（默认关），开了就有 cowkit_qrhi_presenter 这个库。

## 0.37.35.55.01（2026-12-22，Nestopia Qt 1.540.97 合并，requested by Forrest Cowcat）

两条线合在一起，再加一个小号（Forrest："如果你这边有就在后边加成 16.01"，猫包同理）：
- **Consed 那边"不 cowkit / QRhi D3D9 / XP 上的 Qt Multimedia"对话的 0.37.35.55**（从 0.37.35.00 来，只改 cowkit_win32/xpthunk/：145 → 161 个函数——avrt、propsys、InitOnce、BCryptGenRandom、Media Foundation 4 个、线程池 work 4 个；新文件 xpthunk_avrt.cpp、xpthunk_propsys.cpp、xpthunk_mf.cpp，根 CMakeLists 的 xpthunk 列表）。下面 0.37.35.55 到那边的 0.37.35.01 是那边原样的记录。合并用的是那边给的整段 diff（cowkit_0.37.35.00_to_0.37.35.55.diff），xpthunk 的文件和 0.37.35.55 包里的逐字节一样。
- **Nestopia 支线的 0.37.35.01–.03**（也从 0.37.35.00 来：win32rhi 的 OpenGL 2.1、cowkit_originals 的五样 + ResourceDll、tools/rc2ui）。编号和那边撞了（两边都有 0.37.35.01），所以下面这三条改叫"Nestopia 支线 0.37.35.0x"，内容不变。
- 两条线改的文件不重叠，只有根 CMakeLists.txt 两边都改（不同的地方）、README / VERSION / CHANGES / TESTS。
- CMake 的 project() 最多四段，写 0.37.35.55；完整版本号在 VERSION.txt 和 README。
- 主干（Consed 的合并对话）同步以后给主干自己的号。

## 0.37.35.55（2026-12-22）：xpthunk 补 4 个线程池 work 函数——MSVC 的 std::async 要用，Qt 的 FFmpeg 插件靠它列编解码器

从 0.37.35.54 来，只改 xpthunk 的一个文件和测试。来源是**真量出来的导入表**：Forrest 2026-12-22 编的 mm4test XP 版
（静态 Qt 6.12.0 x86 + FFmpeg 插件 + 静态 FFmpeg 9.0.1 + xpthunk 0.37.35.54），对 XP SP3 还缺 kernel32 的 4 个：
CreateThreadpoolWork、SubmitThreadpoolWork、CloseThreadpoolWork、FreeLibraryWhenCallbackReturns（都是 Vista 的）。
谁用的：MSVC 的 C++ 库把 `std::async(std::launch::async, …)` 跑在这几个函数上；Qt 的 FFmpeg 插件用 std::async 在另一个线程里
列 FFmpeg 的编解码器（qffmpegcodecstorage.cpp，Windows 上专门这么做，为了避开 COM）。所以这不是"摆着不调用"的导入——播放时真会走到。
（同一次量：mm2test XP 版 553 个导入 0 个缺，ff3test XP 版 112 个导入 0 个缺；0.37.35.54 加的 4 个 MF 函数起作用了，导入表里没有 mf*.dll。）
- **`src/xpthunk_threadpool.cpp`**：加这 4 个。XP 上用 `QueueUserWorkItem`（带 WT_EXECUTELONGFUNCTION：std::async 里的活可能很久，
  这样线程池会另开线程，不让后面的排队）；线程池不收（内存不够）就自己 CreateThread，再不行就当场执行——Windows 的 SubmitThreadpoolWork
  不会失败，回调要是永远不跑，等结果的那边（std::future::get）就永远卡住。work 对象用引用计数：Close 之后、最后一个已提交的回调返回时才释放
  （跟 Windows 一样，可以在回调还在跑的时候 Close）。回调拿到的 PTP_CALLBACK_INSTANCE 是 cowkit 自己的小结构，只给
  FreeLibraryWhenCallbackReturns 用（回调返回后 FreeLibrary）；别的 instance（wait 对象的回调给的是 NULL）传进来就什么都不做。
  跟 Windows 不一样的：environment（指定线程池、优先级、cleanup group）不管，XP 只有一个池。
- MSVC 形式 **161 个函数**；`msvc/qt612_needs.txt` 130 个。README 函数表加一行。
- 测试（`test/xpthunk_qt6_test.cpp`，Windows 自己的和后备的两遍都要过）：一个 work 提交 3 次→跑 3 次、都在别的线程上；
  回调里调 FreeLibraryWhenCallbackReturns；回调还卡着的时候 Close，放行以后照样跑完。
- 这边查过：gen_slots.py --check；check_without_msvc.sh 0 failed（161）；MinGW Makefile 两种架构 0 警告；新代码
  -Wall -Wextra -Wpedantic -Wconversion 两种形式 0 警告。**没在 Windows 上跑过**（这边没有 Wine）。
- 顺带记一下 0.37.35.01–.54 第一次被 MSVC 编译的结果（通过 not_cowkit 的测试 CMake，/W4）：全部编过，没有代码警告；
  有的只是没加 /utf-8 的 C4819 和 /EHsc 被覆盖的 D9025，都是那边 CMake 文件的事（not_cowkit 0.2.14 修）。

## 0.37.35.54（2026-12-22）：xpthunk 补 4 个 Media Foundation 函数——给带 FFmpeg 插件的 Qt Multimedia

从 0.37.35.53 来，只加 xpthunk 的一个文件和测试。M4（Qt 的 FFmpeg 播放器上 XP）提前补：读 qtmultimedia 6.12.0 的 FFmpeg 插件源码，
它在 Windows 上直接导入 4 个 Media Foundation 函数，都是摄像头用的（qwindowscamera.cpp）；mf.dll / mfplat.dll / mfreadwrite.dll XP 一个都没有，
所以带这个插件的静态 Qt 程序在 XP 上起不来。还没从导入表量过（M4 量）。
- **新文件 `src/xpthunk_mf.cpp`**：MFCreateAttributes、MFGetStrideForBitmapInfoHeader（mfplat）、MFCreateDeviceSource（mf）、
  MFCreateSourceReaderFromMediaSource（mfreadwrite）。XP 上一律 E_NOTIMPL、输出指针清零；Qt 的摄像头会报"打不开"（XP 上本来就没有 MF 摄像头），
  FFmpeg 播放器不受影响。参数用 void* / DWORD / LONG 写，不需要 MF 的头文件。
  （Qt 自己通过运行时查找用的其余 MF 函数，DLL 不在时本来就处理了；Qt 原生的 Windows 媒体插件还导入 30 个 MF 函数，XP 版不带它。）
- MSVC 形式 **157 个函数**。CMake 列表加 `xpthunk_mf.cpp`。README 函数表加一行。
- 测试（两遍）：后备那遍 4 个都要 0x80004001、指针清零；Windows 自己那遍只调用、打印。
- 这边查过：check_without_msvc.sh 0 failed（157）；MinGW Makefile 两种架构 0 警告。没在 Windows 上跑过。

## 0.37.35.53（2026-12-22）：xpthunk 补 BCryptGenRandom——给 XP 上的 FFmpeg

从 0.37.35.52 来，只加 xpthunk 的一个函数和它的测试。为 M3（XP 上用 FFmpeg 9.0.1 做 Qt Multimedia 的播放器）提前补：
FFmpeg 9.0.1 的源码里，比 XP 新的 Win32 函数除了 xpthunk 已经有的（SRW、条件变量、InitOnce 两步、SetThreadDescription、CancelIoEx），
只剩 libavutil/random_seed.c 的 **BCryptGenRandom**（bcrypt.dll，XP 没有这个 DLL，所以就算从不调用它，导入它就起不来）。
这是看 FFmpeg 源码查到的，还没从 FFmpeg 的导入表量过（M3 量）。
- **`src/xpthunk_cng.cpp`**：BCryptGenRandom 后备——没有句柄、带 BCRYPT_USE_SYSTEM_PREFERRED_RNG（2）时，用 XP 自己的随机数生成器
  advapi32 的 RtlGenRandom（SystemFunction036，按名字找；Qt 的 QRandomGenerator 用的也是它）给真随机字节，STATUS_SUCCESS；
  给了算法句柄（XP 上不可能有：BCryptOpenAlgorithmProvider 后备说"不支持"，FFmpeg 就走它别的种子）→ STATUS_INVALID_HANDLE。
- MSVC 形式 **153 个函数**（gen_slots.py 重新生成）。qt612_needs.txt 不变（这是 FFmpeg 要的，不是 Qt 的）。
- 测试（`test/xpthunk_qt6_test_win8.cpp`，两遍）：SYSTEM_PREFERRED_RNG 两次 32 字节都成功、两次不一样、0 字节少于 8 个；后备那遍带句柄要 0xc0000008。
- 这边查过：check_without_msvc.sh 0 failed（153）；MinGW Makefile 两种架构 0 警告。没在 Windows 上跑过。

## 0.37.35.52（2026-12-22）：xpthunk 两处后备跟 Windows 对齐（mmxptest 后备那遍的两条警告）

从 0.37.35.01 来，只改 xpthunk 的两个后备和测试。版本号从这版起这个对话用 .52 开头（Forrest 2026-12-22 09:26："下次你这边出cowkit 版本号 52 而不是02"）。
Forrest 在 Win10 上跑 mmxp 0.2 的 XP 版（2026-12-22 09:49）：两遍都 PASS，imports_xp.txt 对 XP SP3 0 个缺；但 COWKIT_XPTHUNK_FALLBACK=1 那遍比 Windows 自己那遍多了两种 Qt 警告（AvSetMmThreadCharacteristics 那两行是预料中的，不算）：
- **`PropertyStoreHelper::getUInt32: PropVariantToUInt32 failed ... Type mismatch`**：Windows 自己那遍没有。设备的属性里有空的（VT_EMPTY，比如 PKEY_AudioEndpoint_PhysicalSpeakers 没设），Windows 的 PropVariantToUInt32 答 S_OK + 0，我的后备答了 TYPE_E_TYPEMISMATCH。**改**：VT_EMPTY → S_OK、0（`src/xpthunk_propsys.cpp`）。测试里这一行从"只打印"改成检查（两遍都要 S_OK、0）。
- **`Failed to set thread power throttling state (The parameter is incorrect.)`**：Qt 的 QThread::setServiceLevel（Qt Multimedia 的音频线程设 High）调 SetThreadInformation(ThreadPowerThrottling)。xpthunk 的后备一律 FALSE + 87。Windows 10 以前根本没有功耗节流，"别节流我"本来就成立。**改**：ThreadPowerThrottling（3）、Version 1、要的不是节流（ControlMask & StateMask == 0，即 Qt 的 High / Auto）→ TRUE；要节流（Eco）和别的类照旧 FALSE + 87（`src/xpthunk_kernel32.cpp`）。测试加三行（High、Auto 两遍都要 TRUE；Eco 后备要 FALSE + 87，Windows 自己那遍只打印）。
- 函数个数不变（152）。这边查过：check_without_msvc.sh 0 failed；MinGW Makefile 两种架构 0 警告；改动的两个文件 MinGW 两种形式、两种架构 `-Wall -Wextra -Wpedantic -Wconversion` 0 警告。没在 Windows 上跑过。

## 0.37.35.01（2026-12-22）：xpthunk 补 Qt Multimedia 要的 7 个函数

从 0.37.35.00 分支（Consed 29.4.0.55 的 third_party 里那份），只改 cowkit_win32/xpthunk，其他一个字没动（Win32RHI、POSIX、cowkit_x11、Nestopia 都不变）。起因：Qt Multimedia 要在 XP 上用（Forrest："把xp的qmultimedia加上"）。用 x86 静态 Qt 6.12.0 编了一个测试程序 mmxptest（Qt Multimedia + 它自带的 windowsmediaplugin），拿 dumpbin /imports 对照 YY-Thunks 的 XP SP3 表和 xpthunk 的 145 个：缺 40 个。33 个是 windowsmediaplugin 的 Media Foundation（mf / mfplat / mfreadwrite / evr / dxva2，外加 Direct3DCreate9Ex、SHGetPropertyStoreFromParsingName、PSCoerceToCanonicalValue、InitPropVariantFromFileTime），XP 版不带这个插件，不补；剩下 7 个是 Qt6Multimedia 本身和 VS 2026 的静态 C++ 库要的，这次补上：
- **avrt.dll（2 个，新文件 `src/xpthunk_avrt.cpp`）**：AvSetMmThreadCharacteristicsA、AvSetMmThreadPriority。Qt 的 WASAPI 音频线程向 MMCSS 要 "Pro Audio" 优先级。XP 没有 avrt.dll 也没有 MMCSS：后备返回 NULL + ERROR_NOT_SUPPORTED / FALSE + ERROR_INVALID_HANDLE，Qt 打一行警告后照常跑（普通优先级）。XP 上本来也走不到 WASAPI（没有），XP 上的声音由菲猫包的 waveOut 后端出（M2）。
- **propsys.dll（3 个，新文件 `src/xpthunk_propsys.cpp`）**：PropVariantToStringAlloc、PropVariantToUInt32、PropVariantToGUID。Qt 读音频设备属性（名字、形态、容器 GUID）用。后备是真做转换：字符串（LPWSTR / BSTR / LPSTR）、各种整数、VT_BOOL、VT_CLSID；转不了的给 TYPE_E_TYPEMISMATCH，输出清零。CoTaskMemAlloc、IIDFromString 按名字找 ole32，xpthunk 仍只导入 kernel32。不需要 propvarutil.h。
- **kernel32（2 个，`src/xpthunk_sync.cpp`）**：InitOnceBeginInitialize、InitOnceComplete——InitOnceExecuteOnce 的两步写法，用同一个字（0 没做 / 1 正在做 / 2 做完）。MSVC 的 std::call_once 用它们。INIT_ONCE_CHECK_ONLY 支持，INIT_ONCE_ASYNC 不支持（Qt 和 MSVC 运行库都不用）；context 值不保存，跟 InitOnceExecuteOnce 后备一样。
- MSVC 形式 **152 个函数**（gen_slots.py 重新生成 .asm 和 functions.txt）。qt612_needs.txt 加这 7 个（126 个）。CMake 列表加两个新文件（Makefile、build_msvc.bat、check_without_msvc.sh 都用 src/*.cpp，自动带上）。README 的函数表加三行。
- **测试**（`test/xpthunk_qt6_test_win8.cpp`，两遍都要过）：InitOnce 的检查（CHECK_ONLY 前后、INIT_FAILED 后能重来、4 个线程同时 Begin 只跑一次）；avrt 系统那遍要拿到 MMCSS 句柄，后备那遍要 NULL + 50；propsys 两遍答案一样（LPWSTR、VT_EMPTY → 空串、UI4 42 → "42"、I4 -7 → "-7"、CLSID → "{...}"、UInt32 越界和负数要失败、"1234" → 1234、GUID 从 CLSID 和字符串）。VT_BOOL 转字符串、VT_EMPTY 转 UInt32 只打印（Windows 自己怎么答没把握，先看实测）。
- 这边查过：check_without_msvc.sh 0 failed（152；i686 的两个测试程序对 XP SP3 每个导入都有，x86_64 对 Vista x64 也是）；MinGW Makefile 两种架构 0 警告。新文件 MinGW 两种形式、两种架构 `-Wall -Wextra -Wpedantic -Wconversion` 0 警告。没在 Windows 上跑过。

## Nestopia 支线 0.37.35.03 · 读纯资源 DLL、rc2ui（2026-12-22，从 Nestopia Qt 1.540.94 收进来）

接着 0.37.35.02（Forrest："原版 win32 有 qt 没有的东西 你也要收进猫包"）。从 0.37.35.02 来，别的一个字没动。
- cowkit_originals/win32res/ResourceDll.h/.cpp（新，从 Nestopia 的 NstQtLanguagePack 拆出来的那一半，1.540.14 起）：Windows 的资源加载（LoadLibrary + FindResource）读纯资源 DLL 的那部分，自己读文件（PE 格式）：对话框（DIALOGEX）、菜单（MENU）、字符串表、版本资源（VS_FIXEDFILEINFO）。64 位程序能读 32 位的 DLL，反过来也行；不跑文件里的任何代码；每次读都查边界，坏文件报错（Error()）。只要 Qt Core。cowkit::originals::ResourceDll。留在 Nestopia 的（它的 LanguagePack 继承 ResourceDll）：往 .ui 对话框上放文字和布局（ApplyDialog）、Nestopia 自己对文字的改动（AVI → MP4）。
- tools/rc2ui/rc2ui_core.py（新，从 Nestopia 的 tools/rc2ui.py 拆出来的那一半，1.540.06 起）：.rc 的 DIALOGEX → Qt Designer .ui，运行时由 DialogUnits_qt 照 Windows 对话框管理器的规矩摆（DLU、系统字体、组框、单选按钮分组、Tab 顺序、nstId / nstIndex）。程序自己的加法留在程序自己的脚本里（import 这个），MODEL_LISTS 选哪些列表做成 QTreeView。Nestopia 用它生成的 41 个 .ui 和以前逐字节一样。
- 没收：Nestopia 的 rc2menu.py、rc2strings.py——生成的是 Nestopia 自己的 C++ 表（QtPort::Menus、内置英文字符串、PORT_TEXT），不通用，留在 Nestopia。
- CMakeLists.txt：ResourceDll.cpp 进 cowkit_originals。

## Nestopia 支线 0.37.35.02 · 原版 Win32 有、Qt 没有的（2026-12-22，从 Nestopia Qt 1.540.93 收进来）

Forrest 12-21 20:55："原版 win32 有 qt 没有的东西 你也要收进猫包"；20:56："基于 win32 改过的东西 要收进菲猫包"。这一版是 CowKit 那一半：Nestopia Qt 移植自己照微软文档写的（Nestopia 没有这些），MIT。从原版 Nestopia（GPL）翻过来的以后进菲猫包。从 0.37.35.01 来；win32rhi、其他层一个字没动。
- cowkit_originals/dialog/DialogUnits_qt.h/.cpp（是 NstQtDialogUnits，1.540.07）：Windows 对话框管理器的对话框单位（DLU）——基准量法照 GdiGetCharDimensions（"A".."Z" "a".."z" 的平均宽、字高），MapDialogRect、MulDiv；按 rc2ui 的 .ui 摆对话框（字体、窗口标志、每个控件的矩形、ES_NUMBER / ES_UPPERCASE），字放不下的控件只往空地方加宽。命名空间 cowkit::originals::DialogUnits。.ui 的动态属性名（nstDlu、nstFontKind ……）照 Nestopia 的 rc2ui.py 不改。
- cowkit_originals/dialog/ColorDialog_qt.h/.cpp（是 NstQtColorDialog，1.540.37）：cowkit::originals::ChooseColor——Windows 上就是 ChooseColorW（CC_FULLOPEN | CC_RGBINIT，16 个自定义颜色），别处 QColorDialog。颜色是 COLORREF。
- cowkit_originals/input/KeyMessages_qt.h/.cpp（是 NstQtKeyMessages，1.540.51 / 80）：原生事件过滤器，键盘从 raw input（WM_INPUT）读，注册不上就从 WM_KEYDOWN / UP（含 SYS）读，写成 DirectInput 的键码（扫描码，扩展键 +0x80：Qt 6.12 在 Windows 上把这个标志丢了，方向键读成小键盘 4 / 8 / 6 / 2）。新：KeyMessages::Observer（Line / Message / Raw），原来直接调 Nestopia 的 KeyLog，现在由程序给一个。
- cowkit_originals/input/KeyCodes.h（是 NstQtDikCodes.hpp，1.540.38）：不靠 <dinput.h> 的 DIK_xxx，放在 cowkit::originals::dik。
- cowkit_originals/process/CpuScheduling.h/.cpp（是 NstQtCpuScheduling，1.540.19）：进程不被降频（EcoQoS 关，后台也照 timeBeginPeriod(1)），线程在大小核 CPU 上偏向快核（CPU Sets，不锁亲和性），macOS 用 QoS user-interactive。
- CMakeLists.txt：这五个进 cowkit_originals；Windows 多链 comdlg32、user32。
- 还没收、下一批：读纯资源 DLL（PE 资源段：DIALOGEX、MENU、STRINGTABLE，NstQtLanguagePack 那一半）、tools/rc2ui.py、rc2menu.py、rc2strings.py。

## Nestopia 支线 0.37.35.01 · OpenGL 2.1（2026-12-21）

Forrest 21:27："GL 2.1 补上"；自动顺序"留这个"（D3D11 → D3D12 → OpenGL → D3D9 → Vulkan → ES → GDI，不改成 12-19 说的那个）。从 0.37.35.00 来，只改 OpenGL 后端。
- win32rhi/opengl/rhi_opengl.cpp：Core（4.6→3.3）都起不来、或者驱动没有 WGL_ARB_create_context 时，在 wglCreateContext 的普通上下文上走 OpenGL 2.1：GLSL 120 着色器（vs21 / fs21），三角形用客户端顶点属性（2.1 没有 VAO 和 gl_VertexID），图尺寸、纹理尺寸用 float uniform。函数表拆成三组：都要的、Core 才有的（GenVertexArrays、BindVertexArray）、2.1 才要的（BindAttribLocation、EnableVertexAttribArray、VertexAttribPointer）；加 Uniform1i、Uniform2f。2.1 要 GL_VERSION ≥ 2.1。COWKIT_GL_VERSION=2.1 只试 2.1；auto 在 3.3 之后试 2.1。启动信息写 "requested 2.1, actual …"。编译、链接程序的代码两条路共用（program()）。
- opengl/core_versions.h：错误信息里加上 2.1。
- tests/gl21_headless.cpp + run_gl21_headless.sh（新，Linux）：把 rhi_opengl.cpp 里的两段 GLSL 120 拿出来，在 Mesa（EGL surfaceless，兼容上下文）上画 7 种尺寸（含裁剪、非整数缩放、602×480→1280×960、缩小到 1×1），每个像素和 Core 路的整数公式 ((2p+1)·T)/(2B) 比。
- tests/run_rhi.cmd：多一遍 `opengl 2.1`。
- README.md / win32rhi/README.md 的 OpenGL 一段、版本号。其他后端、Qt 适配层、Metal、POSIX 一个字没动。
---

# 分叉以前（0.37.35.00 及更早）


## 0.37.35.00 · 可选 Qt 适配层

增加 CowKit::Win32RHIQt、独立 Window、嵌入式 Widget、后端选择演示与 Qt 5.15 / 6 测试。源图像直传或转换、透明合成、脏区合并、DPI、原生表面重建和 CPU 回退。核心、各后端、Metal、POSIX 与版本 0.37.34.01 一致。

## 0.37.34.01 · Windows 本轮修复

- 从 0.37.34.00 分支。Win32RHI 名称、公开接口、Metal、Nestopia 均未改动。
- POSIX prelude 的线程记录由原子状态决定唯一释放方。支持先退出、先 detach、创建时 detached、pthread_exit 和 join。调用方仍需保证线程 ID 有效，不能重复使用已回收的 ID。共享随机数引擎的设置种子、整次取样由同一把锁保护。getuid、geteuid、getpwuid 和 passwd 使用合成 UID 1000，GID 不变。未改 readdir、ANSI 或 UTF-8 manifest。
- D3D9 上传或绘制失败后下次全量刷新。D3D11 在帧末解绑 SRV 和输出目标，释放交换链后刷新延迟引用。D3D12 再次核实 fence 完成值，超时后禁止提前复用上传缓冲，提交后才记录纹理状态。
- GL/ES 出错后使缓存失效。Vulkan 遇到表面丢失时重建并最多重试一次。验证脚本要求日志确认实例和设备两级 Khronos 层。保持同步呈现。
- 合并到旧分支时可单独应用 POSIX 补丁，勿与完整增量补丁重复叠加。测试见 TESTS.md。

## 0.37.34.00 · OpenGL ES

新增 Api::OpenGLES 和 gles 键，保留已有枚举值和各后端实现。Windows 优先使用 WGL ES profile，备选使用 EXE 旁的 EGL 和 GLESv2 动态库。各自按 3.2、3.1、3.0 请求。桌面 GL 不能代替 ES 通过测试。加入统一冒烟测试、CowKit X11 的 Windows 分派与集成测试。没有改动 Nestopia、目录名或命名空间。

## 0.37.33.00 · Vulkan 和 macOS Metal

统一分派表保留原四个 API 枚举值并追加 Vulkan、Metal。Windows 新增 Vulkan，CowKit X11 的 WIN32 模式保留原优先级，最后一个 GPU 候选为 Vulkan。macOS 独立构建只启用 Metal。没有修改 Nestopia。原四个后端的渲染实现不变。

Windows 测试脚本和独立 CMake 项目优先使用本机 Vulkan SDK，缺省使用随包的 Khronos Vulkan-Headers 1.2.198，许可见 win32rhi/vulkan/headers/LICENSE.txt。运行时从系统目录加载 vulkan-1.dll。

## 0.37.32.00 · Win32RHI

- WGL 默认从 4.6 Core 逐级请求到 3.3，允许指定单一请求版本，日志区分请求和实际值。
- 四个后端统一检查行距和更新参数。D3D11/12 在尺寸变化或空帧恢复后全量上传，避免裁剪时整型溢出。
- 独立 CMake 目标和公共接口测试见 win32rhi/README.md。保留旧双后端测试。未修改应用层。
- Linux 已测版本协商和裁剪，Mesa EGL 4.5 和 3.3 验证 GLSL 像素。未测 MSVC、WGL、4.6、Windows 桌面及 D3D 实机。

## 0.37.31.03 · WGL child clipping

针对 Windows 实机 OpenGL 灰色像素：宿主增加 WS_CLIPCHILDREN，退出时恢复原有标志；显式选择 GL_BACK；测试增加宿主重绘。D3D9 不变。尚未在 Windows 编译或运行，根因待实机确认。

## 0.37.31.02（2026-12-21）· 原生 OpenGL 3.3 Core

增加 WGL、GLSL 330、独立窗口纹理、局部上传、动态加载、分派与菜单候选键。自动顺序 D3D11 → D3D12 → OpenGL → D3D9 → GDI。D3D9 自动测试同时拒绝 OpenGL。新增独立测试、双后端脚本和五项 OpenGL CTest。计划中 D3D9、OpenGL 已实现，Vulkan 待做，2.1 未启用。

实测：Clang 19 + MinGW-w64 Windows 10 目标，x86/x64，-Wall -Wextra -Werror，OpenGL、分派、Win32 窗口、D3D9、OpenGL 独立测试、xpresenttest 语法检查均零诊断。Linux 下临时用 EGL 代替窗口调用，Mesa llvmpipe 3.3 Core 实跑原后端的 GL 代码和 GLSL。7 帧各 128×96，86,016 个像素与 CPU 预期一致。覆盖缩放、裁剪、行距、填色、局部更新、两张纹理隔离和软件渲染器拒绝。该测试未验证 WGL 和 Windows 桌面。

待测：Win10 MSVC x64/x86、WGL 实机像素、窗口事件、丢失和回退、D3D9/11/12/GDI、Nestopia win_test.py。

## 0.37.31.01（2026-12-21）· Win32RHI D3D9

合并 0.37.31 和 Nestopia 0.37.30.01 的 CrashReport、WindowDrops_qt。增加原生 D3D9 呈现、动态加载、分派和菜单候选键。自动按 11 → 12 → 9 → GDI，强制时只尝试指定 GPU API。测试拒绝列表支持逗号。增加独立测试和五项 CTest。三个计划后端中完成第一项代码，OpenGL、Vulkan 待做。

已测：Clang 19 + MinGW-w64 头，x86 / x64，_WIN32_WINNT=0x0501，-Wall -Wextra -Werror 语法检查通过（D3D9、分派、Win32 窗口、独立测试、xpresenttest）。Linux 临时模拟设备测试通过（ASan/UBSan，容器不支持 LeakSanitizer，未检查泄漏）。尚未在 Windows 链接或运行。

待测：独立像素、设备恢复、自动及强制回退、11/12/GDI、Nestopia 和 XP 实机，详见 TESTS.md。

## 0.37.31（2026-12-20）：Win32RHI 的说法改准
Forrest 16:01 "那就更新一下"（Consed 29.4.0.12）。只改文字，没有代码改动。
- README.md 开头：Win32RHI 原来写 "(planned)"，其实 0.37.18 / 0.37.19 就做了 Direct3D 11 / 12，12-18 在真 Windows 上通过。改成：Qt-free presenting layer for Windows，Direct3D 11 和 12 现有、GDI 兜底，Vulkan / OpenGL / Direct3D 9 计划中；Win32 这边对应 Qt 的 QRhi。
- win32rhi/README.md 开头加这一句定位，并写清：它在 Windows SDK 的 Direct3D / DXGI 之上加一层（接口、同样的呈现约定、挑后端、设备丢失重建、退回 GDI），不替代 SDK；现在做的是呈现（3a），显卡直接画（3d）还没做。

## 0.37.30.01（2026-12-19）：Nestopia Qt 的两样收进 cowkit_originals（Nestopia 这一支）
Forrest 14:16："能收猫包里的 要收"。从 Consed 的 0.37.30 分出来，编号照 XEphem 那一支（0.37.23.0x）：Nestopia 这边是 0.37.30.0x，以后同步回 Consed 时合并。这一版收两样，都是 Nestopia Qt 移植自己写的（原版 Nestopia 没有），没用 Nestopia 的代码，所以是 MIT；文件头换成猫包的。
- **cowkit_originals/window/WindowDrops_qt.h / .cpp（新，原来是 Nestopia 1.540.83 的 NstQtWindowDrops）**：窗口里放着 QWindowContainer（QRhi 画面）时，拖进来的文件被容器吞掉、主窗口收不到。在应用程序上装一个事件过滤器，在窗口自己的 QWindow 上先接住拖放：带文件的拖动在整个窗口上都接受，放下时调回调。Consed、Ardour 这类 RHI 画面的窗口都用得上。命名空间 cowkit::originals，类名 WindowDrops，接口没变。
- **cowkit_originals/app/CrashReport.h / .cpp（新，原来是 Nestopia 1.540.57 的 NstQtCrashReport）**：Windows 上程序崩溃时把异常和调用栈（函数名、源文件行号，DbgHelp 读 .exe 旁边的 .pdb）写到 stdout 和一个文件；HeapCheckpoint：设了环境变量时每个检查点查一遍整个堆，第一个查出坏了的说出来，连同上一个还好的。不用 Qt；别的系统上什么都不做。改了一处：环境变量的名字原来写死 NST_HEAPCHECK，现在是 Install 的第二个参数（默认 COWKIT_HEAPCHECK；Nestopia 传 NST_HEAPCHECK，行为不变）。
- CMakeLists.txt：cowkit_originals 加这两个文件（WindowDrops_qt 只在 Qt 6），Windows 上多链 dbghelp。
- 查过：Linux（Qt 6.4.2）编进 Nestopia Qt 1.540.90，0 警告。CowKit 自己的 CMake / ctest 没跑。

## 0.37.30（2026-12-19）：XEphem 那边的 0.37.23.03 – .07 同步回来
Forrest 12:48 发来 xephem-cpp17_4.3.0.34（带猫包 0.37.23.07），"把猫包同步回去"。两边都从 0.37.23.02（= Consed 的 0.37.25）分出来：Consed 这边走到 0.37.29，XEphem 那边走到 0.37.23.07。这一版 = 0.37.29 + 0.37.23.03 – .07（下面原样附上那五条）。
- 合并方法：以 0.37.25 为共同祖先三方合并。两边都改了的只有 prelude/src/posix_win32_compat.cpp（Consed：cowkit_socket_read 遇到 WSAEWOULDBLOCK 用 select() 等；XEphem：sigprocmask），git merge-file 合并无冲突。其余文件都只有一边改过，直接取改过的那边。
- 合并以后的样子：prelude 照旧是 C++17 最低要求（cxx_std_17，0.37.23.07）；Consed 整个用 C++20 编，不受影响。Consed 没定义 COWKIT_POSIX_PLAIN_SCANF，sscanf / fscanf 照旧换成 _s 版。
- 新的 7 个 X 字体**不是公有领域**：Adobe 的许可、B&H 的声明在 cowkit_x11/fonts/NOTICE.txt，分发时要一起带上（允许自由使用、修改、分发）。
- 查过：见 Consed 的 README_29.4.0.10.txt。

## 0.37.23.07（2026-12-19）：prelude 回到 C++17
Forrest 23:33（纽约时间）："我记得猫包起始的时候告诉 Vital 那边说用 cpp 17 做"。猫包整个是 C++17（README 第一句；其余各库都是 cxx_std_17），只有 prelude 的 pthread_compat.cpp 用了 C++20 的 std::atomic_ref，0.37.23.06 就让 prelude 用 C++20 编——不对，改回来：
- **prelude/src/pthread_compat.cpp**：PTHREAD_*_INITIALIZER 背后的对象第一次用时才建，原来用 std::atomic_ref 对指针槽做读、比较交换、交换，现在用 Win32 的 InterlockedCompareExchangePointer / InterlockedExchangePointer（都是全屏障，x86、x64、XP 都有），行为一样：两个线程同时建，输的那个删掉自己的。
- **CMakeLists.txt**：cowkit_posix_prelude 的 cxx_std_20 改回 cxx_std_17。
- 查过：mingw-w64 x86_64 用 -std=c++17 -Wall -Wextra 编这两个函数 0 警告；Linux ctest 全过。MSVC 等 Forrest。

## 0.37.23.06（2026-12-19）：XEphem 第一次用 MSVC 编出来的问题
Forrest 23:16（纽约时间）发来 XEphem 10 的 build.log（VS 2026、MSVC 14.52、Windows SDK 10.0.28000）。猫包这边两处：
- **prelude 的 pthread_compat.cpp 用了 C++20 的 std::atomic_ref**：Consed 整个用 C++20 编没事，XEphem 设了 CMAKE_CXX_STANDARD 17，MSVC 报 "atomic_ref is not a member of std"。CMakeLists.txt 给 cowkit_posix_prelude 加 `target_compile_features(... PRIVATE cxx_std_20)`，程序自己用哪个标准都行。
- **cowkit_posix_prelude.h 加 sigprocmask 和 SIG_BLOCK / SIG_UNBLOCK / SIG_SETMASK**（值同 Linux；每个线程记一个屏蔽字、照实返回，Windows 本来就没有异步送来的信号要挡），**S_IFIFO / S_ISFIFO**（C 运行库的 _S_IFIFO）。XEphem 在 fork 前后挡 SIGCHLD、看文件是不是 FIFO。
- 查过（Linux，Qt 6.4.2）：ctest 全过。MSVC 等 Forrest 再编。

## 0.37.23.05（2026-12-19）：prelude 补上 XEphem 在 MSVC 上要的 POSIX
Forrest："这次我在 msvc 编？"，"现在用上 cowkit_posix"。XEphem 的 Windows 版用 cowkit_posix 的 prelude（同 Consed 的 Motif 线，/FI 强制 include），查下来缺这几样，和以前一样是移植 XEphem 时发现的：
- **prelude/include/fnmatch.h（新）、src/posix_text_compat.cpp（新）**：fnmatch（FNM_PATHNAME、FNM_NOESCAPE、FNM_PERIOD、FNM_CASEFOLD，数值和 glibc 一样；方括号里的 [:alpha:] 这类、[. .]、[= =]、! 和 ^ 取反、末尾单独的反斜杠不匹配）和 strptime（C locale：%Y %y %m %d %e %H %M %S %j %b %B %a %A %p %n %t %% 等，%j 同时填 tm_mon、tm_mday）。
- **cowkit_posix_prelude.h**：`pipe(fds)` → `_pipe(fds, 65536, _O_BINARY)`；没有 O_NONBLOCK 时定义成 0（Windows 的文件、管道没有非阻塞方式）；strptime 的声明和宏。程序定义 **COWKIT_POSIX_PLAIN_SCANF** 时不把 sscanf / fscanf 换成 _s 版：XEphem 的 %s、%[ 后面不带长度，换了会读错参数（Consed 不定义，照旧）。
- **tests/text_compat_test.cpp（新，选项 COWKIT_POSIX_TEXT_TEST，ctest cowkit_posix_text_compat）**：Linux 上同一个源文件编进去，和 glibc 的 fnmatch、strptime 逐个比：随机模式 × 随机串（四种标志组合）、XEphem 自己用到的模式、strptime 的各种格式。5 个种子各 200 万组全相同（ctest 里跑 30 万组）。POSIX 没说清的两种（没闭合的 [、FNM_PATHNAME 下转义的 /）不比。
- 查过（Linux，Qt 6.4.2）：ctest 全过。**MSVC 没编过，等 Forrest。**

## 0.37.23.04（2026-12-19）：XEphem 用的 X 字体
Forrest 21:30："关于字体 能把 x11 字体转成 ttf 就是 consed 那边的搞法"。猫包 0.37.17 起 X 字体已经不走 TTF，是 BDF 编进 cowkit_x11、由 core 自己按 X 的位图画（每个像素和真 X 对过），所以照这个办法加。以前 XEphem 要的 lucidatypewriter 找不到（"Cannot convert string ... to type FontStruct"），Motif 退回 fixed。
- **fonts/**：七个新 BDF——lutRS10、lutRS12（B&H LucidaTypewriter）、helvR10、helvB10、timR10、timI14（100 dpi 的 timI10）、symb10（Adobe）。从 Ubuntu 24.04 的 xfonts-75dpi / xfonts-100dpi 1:1.0.5 的 ISO 8859-1 PCF（X.Org 用 ucs2any 做的，和 misc 字体一样）用 pcf2bdf 1.07 转回 BDF。挑哪个：在装了 75dpi、100dpi 的 Xvfb（Ubuntu 默认字体路径）上用 XEphem 自己的模式 XLoadQueryFont，服务器选中的那个。**它们不是公有领域**：Adobe 的许可、B&H 的声明原文放进 fonts/NOTICE.txt，分发时要带上（允许自由使用、修改、分发，跟 MIT 不冲突）。
- **core/fontdata.inc** 用 bdf2glyphs.py 重新生成（先 6 个 misc，跟以前逐字节相同，再 7 个新的）；**core/fonts.cpp** 的字体表加 7 行，没有短名字。
- **core/fonts.cpp metricsOf**：X 服务器只对"可以当终端字体"的字体（每个字一样宽、都在格子里）给墨迹框（libXfont 的 bdfread.c：FontCouldBeTerminal → bdfPadToTerminal，度量都一样时才 bitmapAddInkMetrics）；等宽的 misc、lucidatypewriter 是这种。比例字体（helvetica、times、symbol）给每个字 BDF 自己的框，空白字也是（helvetica 的空格是 0 1 3 1 0）。以前一律给墨迹框，比例字体的 min_bounds 就跟真 X 差 1。
- **短名字为空**时不参加匹配、不列进 XListFonts（以前空名字会被 "*" 匹配到）。
- **tests/xfonttest.c**：多 7 个字体，名字直接用 XEphem 的模式（"*-lucidatypewriter*medium*-10-*-iso8859-1" 等），参考文件里同时记下真 X 服务器选了哪个。**tests/xfont_ref/** 多 7 个参考（xdiff_make_reference.sh 现在把 fonts/*.bdf 都放上字体路径；重新跑过，原有的 xdiff_ref、xfont_ref 逐字节没变）。
- 查过（Linux，Qt 6.4.2）：xfonttest 14 / 14 和真 X 相同；ctest 全过（offscreen 和 Xvfb + xcb）。XEphem 主窗口：猫包版和系统 Motif + 真 X 服务器（装了同样的字体）同一秒截图，**0 个像素不同**。
- 起因和最早的四个函数一样，是移植 XEphem 时发现的；交给 Consed 时字体许可的事要一起说。

## 0.37.23.03（2026-12-19）：xpresenttest 在 WSLg 上截不到屏时报 SKIP
Forrest 20:59–21:00（XEphem 07 在 WSLg 上，0.37.23.02 起走 xcb）：ctest 9/11，cowkit_x11_xpresenttest 和 _qpainter 失败，768 块全部 "screen 000000"。WSLg 的 XWayland 是 rootless 的，读根窗口只拿到黑的；以前走 Wayland 时 grabWindow 直接失败，报 SKIP。
- **tests/xpresenttest.c**：截到的整块全是 000000 而画的不是（768 块随机颜色），当成截不到屏，报 SKIP（同 offscreen）。只要有一个像素不是黑的，照旧逐块比，差了就 FAIL。cowkit_x11 本身不变。
- 查过（Linux，Qt 6.4.2）：Xvfb + xcb 两项都 PASS（0 / 768）；把截屏换成全黑的版本报 SKIP。

## 0.37.29（2026-12-19）：XIM 的 Xtrans 改走 getaddrinfo
Forrest 11:05「继续」（Consed 29.4.0.09：第三方警告第二批，顺带收掉 winsock 那 2 条 C4996）。
- **cowkit_x11/cowkit_x11.cmake**：Windows 上 libX11 的 XIM 文件（xim_trans.c 包含 Xtranssock.c）加 HAVE_GETADDRINFO，走 Xtrans 自己的 getaddrinfo() 分支——xcb 本来就这么编，现在的 Unix 构建也都走这条；不再用 winsock 里已弃用的 inet_addr / gethostbyname。Linux 不变。
- libX11 源码本身的类型转换（C4018 / C4267 / C4244）改在 Consed 的 third_party/x11 里，不在 CowKit。
- 查过（MinGW）：xim_trans.c 加这个定义编过，目标文件里只引用 getaddrinfo。没在 MSVC 编过。

## 0.37.28（2026-12-19）：第三方 C 库的 C4996 改掉，不再藏
Forrest 10:42「开始」（Consed 29.4.0.08：先清第三方的 C4996，879 条）。做法和 Consed 的 samtools 一样：一个强制包含（cl /FI）的头文件，把调用换成 MSVC 要的名字，库自己的源码一字不动，不加 _CRT_SECURE_NO_WARNINGS。
- **prelude/include/cowkit_c_names.h（新）**：只在 _MSC_VER 下起作用，全是带参数的宏（只换调用，不碰声明；每个名字先 #undef，UCRT 的 _ftime 本来就是宏）。
  - strcpy / strcat / strncpy / strncat、wcscpy / wcscat / wcsncat：照标准写出来（memcpy、循环），结果一样，不加长度检查（这些库本来就不传长度）。
  - sprintf / sscanf：直接调 UCRT 自己的 __stdio_common_vsprintf / __stdio_common_vsscanf，和 UCRT 里 sprintf / sscanf 的内联版走同一条路（同样的选项位）。
  - strtok：strtok_s，每个线程一个保存指针。
  - mbstowcs / wcstombs / wctomb：经 _s 版本，但返回值、"满了不写 0"、坏字符返回 -1 都和原函数一样。
  - fopen → _fsopen(…, _SH_DENYNO)（fopen_s 会锁文件，fopen 不锁）；_open → _sopen_s(…, _SH_DENYNO, mode)；_ftime → _ftime64_s。
  - getenv / strerror → prelude 里已有的 cowkit_getenv / cowkit_strerror（用的库要链 cowkit_posix_prelude）。
  - 定义 COWKIT_C_NAMES_POSIX_IO 时再加 open / read / write / close / _wopen（zlib 用）。
  - 没管：winsock 的 inet_addr / gethostbyname（Xtranssock.c 3 条，另说）。
- **cowkit_x11/cowkit_x11.cmake**：MSVC 编 libX11 的文件时 /FI 这个头文件（cowkit_x11 本来就链 prelude）。
- 查过（容器里只有 MinGW，没有 MSVC）：宽窄字符转换和字符串函数用模拟的 _s 函数跟 glibc 逐条比，0 处不同；把头文件（_MSC_VER 改成 1）强制塞进 Xt、Xmu、Xpm、Motif 333 个文件和 zlib 15 个文件，MinGW 编过 0 错 0 警告，libX11 132 个文件语法检查 0 错；用这些库链出 Consed，Wine 里 a / r / t / t2 / b / s 六步全过。

## 0.37.27（2026-12-19）：prelude 的 socket read 遇到非阻塞 socket 也照样阻塞
Forrest 09:29「如果是公共的 之后可以换其他UI 上游代码不变的话 那就改吧 不要搞qt 专属了」（Consed 29.4.0.06：Qt 6 界面的 MSVC 构建也用 prelude，两边一套 POSIX 层）。
- **prelude/src/posix_win32_compat.cpp cowkit_socket_read**：recv 返回 WSAEWOULDBLOCK 时用 select() 等到有数据再读，跟 POSIX 的 read() 在阻塞 socket 上一样。Qt 的 QSocketNotifier（WSAAsyncSelect）会把 socket 改成非阻塞，以前 Consed Qt 线为此在 nSystemReadALine.cpp 里自己写了一个 recv 循环；现在这件事归 prelude，两种界面用同一个文件。阻塞的 socket（Motif 线）不会出 WSAEWOULDBLOCK，行为不变。
- 没在这里用 MSVC 编过（容器里只有 MinGW）。

## 0.37.26（2026-12-19）：cowkit_posix/msvc 收回 Consed Qt 线后来加的两段
Forrest 09:20 "继续"（Consed 29.4.0.05：两套 MSVC POSIX 层先合第一步）。CowKit 0.16.6 从 Consed Qt 移植收进来的 cowkit_posix/msvc/msvcPosix.h，Consed 那边自己的那份（third_party/msvc_qt/msvcPosix_qt.h）后来又加了两段，这次收回来，Consed 的那份删掉、改用这里的：
- **_MSC_VER 段末尾**：localtime_r / ctime_r（经 localtime_s / ctime_s）、strtok_r（= strtok_s）——Linux、macOS、Android 都有，MSVC 只有带 _s 的名字。
- **MinGW 段（新）**：MinGW 有 strtok_r；localtime_r / ctime_r 只在定义了 _POSIX_THREAD_SAFE_FUNCTIONS 时才有，而且要走 localtime_s / ctime_s，XP 的 msvcrt.dll 没有这两个——所以没定义时用 localtime() / ctime() 做（MinGW 的 CRT 每个线程各有一份缓冲区）。整个文件强制塞进 MinGW 构建也行：其余部分都在 _MSC_VER 里。
- 代码和 Consed 那份一字不差（只有 include guard 的名字不同）；unistd.h、strings.h 本来就和 Consed 的一样（多出的 COWKIT_POSIX_NO_GETOPT 开关不定义时一样）。
- 查过：MinGW-w64 g++ -Wall -Wextra 强制塞进这个文件编一个调用三者的小程序，0 警告，Wine 里跑出正确结果。MSVC 段没在这里编过（代码没变）。
- prelude/ 不动：两层合一的第二步（Qt 线也用 prelude）另说，见 Consed 的 README_29.4.0.05.txt。

## 0.37.25（2026-12-18）：0.37.23.02 交给 Consed
Forrest 20:57 发来 cowkit_0.37.23.02。Consed 29 Motif merged_m1_03 里原样换成 0.37.25：代码、测试和 0.37.23.02 一字不差，只改了 VERSION.txt、README 里的版本号和这一条。0.37.24 = 0.37.23.01（merged_m1_02）。
- 这一版唯一的代码改动（draw_qt.cpp，Linux 上有 DISPLAY 时 Qt 走 xcb）只在 Linux（不含 Android）编进去：Windows 的 3a / 3b 和 tier 1 / 2 编出来的程序和 0.37.24 一样，merged_m1_02 在 Windows 上测的结果对 m1_03 照样成立。

## 0.37.23.02（2026-12-19）：Linux 上有 DISPLAY 时 Qt 走 X（xcb）
Forrest 20:46–20:49（XEphem 06 在 WSLg 上）：一大串 "This plugin supports grabbing the mouse only for popup windows"，点菜单，菜单出现在屏幕上随便哪里；加 QT_QPA_PLATFORM=xcb 就好了。
- **qt/draw_qt.cpp drawInit**：Linux（不含 Android）上，cowkit_x11 自己建 QGuiApplication 之前，有 DISPLAY、用户又没设 QT_QPA_PLATFORM 时，设成 xcb。原因：WSLg 和大多数桌面 Wayland、X 都有，Qt 6 默认选 Wayland；Wayland 不告诉程序窗口在屏幕上的位置（Motif 按"窗口位置 + 鼠标"摆菜单），也不让弹出窗口以外的窗口抓指针（Motif 的菜单、拖动靠 XGrabPointer）。用户自己设了 QT_QPA_PLATFORM（比如 offscreen、wayland）照旧听用户的。程序自己先建了 QGuiApplication 的不受影响。Windows、macOS 不变。
- 查过（Linux，Qt 6.4.2）：ctest 7/7（offscreen）；XEphem 在 Xvfb 上不设 QT_QPA_PLATFORM 跑，日志里是 xcb。

## 0.37.23.01（2026-12-19）：移植 XEphem 时发现缺的 Xlib 函数
Forrest 20:07："补的四个函数同步在猫包里，版本号后边直接加 .OO……header 上说这四个是在移植 xephem 时发现的"；以后交给 Consed，Consed 出 0.37.24。
起因：XEphem 4.3.0 的 C++17 移植（xephem-cpp17，Motif 界面原样）拿 cowkit_x11 0.37.22 核对，xephem 直接用到的 X 函数里缺这四个：XQueryTextExtents、XCopyGC、XDrawPoints、XDrawRectangles。真把 xephem 链上来以后又缺两个：XGContextFromGC（XQueryTextExtents 13 处里 11 处用它取 GC 的字体）、XGetSubImage（rotated.cpp 画竖排字）。六个一起补，每个文件头上都写了是移植 XEphem 时发现的。
- **Xlib/QuTextExt.cpp（新）XQueryTextExtents**：服务器的回答就是字体的方向、ascent、descent 加整串的总尺寸，和照原样编的 TextExt.c 的 XTextExtents 用同一张逐字表算。
- **Xlib/CopyGC.cpp（新）XCopyGC**：按 mask 从 src 拷到 dest（applyGCValues）；带 GCClipMask 时 XSetClipRectangles 的裁剪矩形一起拷（同 X 服务器的 CopyGC），GCDashList 带上 gc->dashes。
- **Xlib/DrPoints.cpp（新）XDrawPoints**：每点同 XDrawPoint（1 × 1 填充、不看 fill style），CoordModePrevious 逐点累加。
- **Xlib/DrRects.cpp（新）XDrawRectangles**：同 XDrawRectangle 的规矩（mipolyrect.c），一次画完。
- **XGContextFromGC**（Xlib/CrGC.cpp，同 libX11 的 CrGC.c）；core 的 State 加 gcsById（CrGC 记、FreeGC 删）。
- **XGetSubImage**（Xlib/GetImage.cpp，同 libX11 的 GetImage.c：XGetImage 再 _XSetImage）。ImUtil.h 没有自己的 extern "C"，include 时包一层。
- **core/fonts.cpp queryFontRec**：XQueryFont / XQueryTextExtents 收字体 id 或 GContext（X 允许）；GContext 用 GC 的字体，没设字体用服务器的默认字体（"fixed"，同 draw.cpp）。XQueryFont 以前遇到 GContext 返回 NULL（注释里说过 X 允许），现在给 GC 的字体；这时多加一次引用，XFreeFont 关掉的不是 GC 还在用的那个。
- **cowkit_x11.cmake**：非 MSVC 时照原样编的 libX11 文件加 -fno-strict-aliasing（X.Org 自己编 libX11 也加）。Motif 2.3.8 不加它，用 GCC -O2 编，多行的 XmStringCreateLtoR 一调就崩（-O0 不崩，ASan 也不报），xephem 一启动就死在这里；Motif、Xt 是用它的程序自己编的，这一条写在 README 的用法里。MSVC 不做严格别名优化，Windows 不受影响。
- **tests/xephemtest.c（新，ctest cowkit_x11_xephemtest）**：54 项，每项在真 X 上也成立——同一个文件链系统的 libX11、在 Xvfb（xfonts-base）上跑也是 54 ok、"XEPHEMTEST RESULT: PASS"。XQueryTextExtents（4 个字体 × 5 串，字体 id 和 XGContextFromGC 都 = XTextExtents；没设字体的 GC = "fixed"）、XQueryFont(GContext)、XCopyGC（拷的、没拷的、拷过去以后画出来的、裁剪矩形）、XDrawPoints（两种坐标模式 = 逐点 XDrawPoint）、XDrawRectangles（细线、5 宽、5 宽虚线 = 逐个 XDrawRectangle）、XGetSubImage（放的位置、其余不动）。
- 查过（Linux，Qt 6.4.2，QT 后端，QPainter 出图）：ctest 7/7（offscreen）；新文件 -Wall -Wextra 0 警告。XEphem（xephem-cpp17_4.3.0.05，XEPHEM_COWKIT=ON）链上、在 Xvfb 上用 Qt 的 xcb 跑起来：主窗口、星空、月面、菜单、第一次右键的弹出菜单都正常。
- Linux 上这样编：借 Consed qt3b_m7_01 的 third_party/x11，COWKIT_X11_EXTRA_INCLUDE_DIRS 换 config.h（去掉 Windows 的 socket 头）、去掉 imTrans.c（_XimTransConf 给个返回 False 的空壳）、链接加 -Wl,--exclude-libs,ALL（Ubuntu 的 Qt6Gui 带进系统的 libX11.so，不加的话两套 Xlib 符号互相顶替，一开就崩）；Xt、Motif 的 X 头文件用了 intptr_t 却不 include <stdint.h>（Windows 上 prelude 带进来），GCC 下要 -include stdint.h。XEphem 的 cowkit/cowkit.cmake 是现成的例子。
- **Windows（MSVC）没编过，等 Forrest / Consed。**

## 0.37.23（2026-12-18）：CMake 的 AUTOGEN 警告
- cowkit_x11.cmake：cowkit_x11_objects 的 AUTORCC 只在用 Qt 时打开——不带 Qt 的 GDI 构建（3a）配置时 CMake 报 "AUTOGEN: No valid Qt version found for target cowkit_x11_objects"（Forrest 3a_m8_03 configure_x64.log）。配置时那行 "Win32RHI comes later" 改成说明 WIN32 的 GPU 出图走 COWKIT_X11_WIN32RHI。程序本身不变。
- 实机记录：3a_m8_03（0.37.22）在 Forrest 的 Windows（AMD Radeon）上 ctest 22/22、run_consed_tests 9/9、警告 2164、CowKit 0——xfilltest 672 / 672、x3btest 全过（0.37.22 修的两项真机确认）；Direct3D 11、Direct3D 12、GDI、丢失重建、出错改回 GDI、自动往下试，全部真机通过。

## 0.37.22（2026-12-18）：Windows 实机第二轮——3a 的 GDI 两处
Forrest 17:46–18:07：3a_m8_02 在真 Windows（AMD Radeon）上 ctest 20/22——xfilltest 36 / 672 失败、x3btest 1 项失败；Win32RHI（Direct3D 11 / 12、丢失、出错、往下试）全过。3b（qt3b_m6_08）22/22。
- **win32/draw_gdi.cpp，贴图 / 双色点画 + 裁剪遮罩**：以前在目标的一份拷贝上用图案画刷做 GC 函数（BitBlt + 图案 ROP3），再按遮罩拷回去。真 Windows 的 GDI 在这里，凡是图案和目标混合的运算（and、andReverse、andInverted、or、nor、equiv、orReverse、orInverted、nand）图案都向右错一个像素（用 Forrest 的数据算过：(5,4) 用了贴图 (3,2) 而不是 (2,2)；双色点画用成了背景色）；PATCOPY / PATINVERT 不错，Wine 都不错。现在：图案只用 PATCOPY 铺到自己的一块位图上，再把它当源、按遮罩、用 GC 函数的源 ROP（kSrcRop）MaskBlt 到目标——同 XCopyArea 带遮罩那条路（真机全过）。不再用图案画刷做混合运算。
- **win32/backend_win32.cpp，COWKIT_X11_SETTINGS_INI 变成完整路径**（settingsIni()，GetFullPathNameA）：Get/WritePrivateProfileString 拿到不带路径的文件名时用的是 Windows 文件夹（C:\Windows），普通用户写不进——x3btest 的 "x3btest_settings.ini" 写不进，读回是空。Qt 后端的 QSettings 和 Wine（它的 C:\windows 可写）都没这个问题。
- 查过（Wine，GDI）：xfilltest 672、x3btest（读回 ok；ini 现在落在当前文件夹，不再进 Wine 的 C:\windows）、xdifftest 29/29、xfonttest、xpresenttest、Consed 整套序列全过；GDI_QPAINTER 比对 xfilltest 1349 次调用 0 不同；MinGW -Wall -Wextra -Wshadow 0。**3b 不受影响**（这两个文件只在 WIN32 后端编）。

## 0.37.21（2026-12-18）：Windows 实机第一轮——MSVC 警告清零、3a 窗口的标题栏
Forrest 16:29 / 16:42 发来 qt3b_m6_07、3a_m8_01 的 build_x64.log（MSVC，Windows）：两边都 0 错误；CowKit 新增的警告 3b 8 个、3a 7 个，这一版全修。16:43 截图：3a 的 Consed 主窗口没有标题栏。
- **MSVC 警告**：core/fonts.cpp、core/text.cpp 的局部变量 g 遮住全局状态 g（C4459）→ 改名 gi；core/mi/miarc.c 的 HAVE_CBRT 重复定义（C4005，shim/dix-config.h 已有）→ #ifndef；miarc.c 的 lastArc、iny，miwideline.c 的 saveRight、saveBottom（C4701，都是先赋值后用，MSVC 看不出）→ 声明时给初值；qt/rhipresent_qt.cpp 的 asked（C4701）→ 初值 QRhi::Null。
- **win32/backend_win32.cpp 标题栏**：X 给有边框顶层窗口的位置，现在是外框左上角（同 X 的窗口管理器，ICCCM win_gravity NorthWest），不再是客户区——Xt 的 shell 都报 PPosition 0,0，以前客户区放到屏幕 (0,0)，标题栏和边框被推到屏幕外。另外 X 那边只改尺寸、位置没变时用 SWP_NOMOVE，不再把 Windows 放好的窗口拉回去。菜单 / 提示（无边框）照旧按客户区。用 Forrest 的 MSVC consed.exe 在 Wine 虚拟桌面里重现，改后截图各窗口有标题栏；5 个 Motif 测试、xpresenttest、x3btest、xdifftest、Consed 整套序列全过。
- 查过：Linux（QT）ctest 9/9；Wine（GDI）上面那些；MinGW -Wall -Wextra -Wshadow 0。

## 0.37.20（2026-12-18）：QT 后端（3b）的出图规矩和 3a 对齐
Forrest 15:55："这三个 每一项两边要一致"——(1) 运行中出问题的退回，(2) 起不来时往下试的顺序，(3) API 的数量（3a 补齐：Win32RHI 以后也加 Vulkan、OpenGL；Vulkan、D3D9 留之后，15:54）。这一版做 (1)(2)。
- **qt/rhipresent_qt.cpp 选择顺序**（同 3a 的 Win32RHI）：COWKIT_X11_RHI=<api>（强制）只试那一个；菜单存下的：先它，再其余；自动：平台默认（Windows D3D11、macOS Metal、其余 OpenGL）再按 presenterKeys 的顺序试其余；做不出来、或只有软件渲染器（COWKIT_X11_RHI_SOFTWARE=1 才收）都算"not possible"，接着试下一个；都不行 QPainter。那一行列出每个没起来的和原因（以前：存下的不行只换默认的那一个，强制的不行直接 QPainter，不说中间的）。测试开关 COWKIT_X11_RHI_TEST_REFUSE=<键>。
- **运行中**（以前：设备丢了就重建，没有次数限制，重建不成窗口就停在那里；别的错误不管）：设备丢失（beginFrame / endFrame 报 DeviceLost）→ 丢掉所有窗口的资源，重建 QRhi，一次运行最多 3 次；重建不成、第 4 次、beginFrame / endFrame 报错、或交换链做不出来（窗口有尺寸时）→ QRhi 停掉，**所有窗口改用 QPainter**：窗口的 surface type 只能在本地窗口建出来时定，所以每个窗口在事件循环里（不在出错的那次 present 里）销毁本地窗口、改成 RasterSurface、按原来的位置和显示状态再建，X 那边只看到一次重画。"windows presented by" 那行重新打出：…(started again after: the device was lost) 或 QPainter (QRhi <API> stopped: <原因>)。测试开关 COWKIT_X11_RHI_TEST_LOSE / _FAIL=n（同 3a）。
- qt/backend_qt.cpp：所有顶层窗口的表；TopWindow::switchToQPainter()；setRhiStoppedHandler。
- 不带 QRhi 编（COWKIT_X11_RHI=OFF）时 rhipresent_qt.cpp 的两个"defined but not used"警告修掉。
- cmake：xpresenttest 的 _rhilost、_rhifail、_autonext（拒绝平台默认的那个），Windows 上加 _d3d12——WIN32 + Win32RHI 和 QT + QRhi 两种后端都有（以前只有 WIN32）。
- 查过（Linux，Qt 6.8.3，Xvfb，QRhi 走 llvmpipe，COWKIT_X11_RHI_SOFTWARE=1）：xpresenttest 自动（OpenGL）、TEST_LOSE（"started again"）、TEST_FAIL（"QRhi OpenGL stopped: a present failed" → 窗口重建成 QPainter）、TEST_REFUSE=opengl（→ Vulkan）、强制 vulkan、不收软件渲染器（OpenGL、Vulkan 都 "only a software renderer" → QPainter），全部 0 / 768 块不同；ctest 9/9（xcb 和 offscreen）。Consed 整套序列 xcb：平常、第 21 次 present 出错（中途改 QPainter）、第 21 次设备丢失（重建），都 a r t t2 b 全过；offscreen 全过。-Wall -Wextra -Wshadow：rhipresent_qt.cpp（带不带 QRhi）、backend_qt.cpp 0。WIN32 后端没动。

## 0.37.19（2026-12-18）：tier 3a-R3，Win32RHI 的 Direct3D 12 后端
Forrest 14:48 / 15:31 "还能推进吗"：Wine 的 Direct3D 12（vkd3d 跑在 lavapipe 的 Vulkan 上）在容器里能建设备，所以这一步不用等 Windows 实机也能验证。
- **新 win32rhi/d3d12/rhi_d3d12.{h,cpp}**：Direct3D 12 出图，做的事同 d3d11/。设备：DXGI 1.4 工厂（dxgi.dll 的 CreateDXGIFactory1，运行时找），按顺序第一个有 Direct3D 12 驱动的硬件适配器（feature level 11_0 起；软件适配器照旧要 COWKIT_X11_RHI_SOFTWARE=1）；一个 direct queue、一个 fence。root signature：8 个 root constants（b0）+ 一个 SRV 表（t0），D3D12SerializeRootSignature 从 d3d12.dll 拿；PSO 的着色器同 d3d11 那份（vs_5_0 / ps_5_0，D3DCompile）。每个窗口：flip 交换链（FLIP_DISCARD → FLIP_SEQUENTIAL）、RTV heap、一个 shader-visible SRV heap、一个 allocator + command list、DEFAULT 堆的 B8G8R8A8 纹理、UPLOAD 堆的 buffer（GetCopyableFootprints 的排法，一直 map 着）；改过的矩形逐行拷进 buffer，再 CopyTextureRegion；纹理在 COPY_DEST / PIXEL_SHADER_RESOURCE 之间转，back buffer 在 PRESENT / RENDER_TARGET 之间转；Present(0, 0)，然后等 fence（一帧一等：下次 present 可以直接写 buffer、reset allocator；设备被移除时 fence 直接完成，另有 5 秒保险）。DXGI_ERROR_DEVICE_REMOVED / RESET / HUNG 或 GetDeviceRemovedReason 失败 → DeviceLost（走 0.37.18 的重建 / 改回 GDI）。导入表不变。
- win32rhi.h / .cpp：Api::D3D12，键 "d3d12"，名字 "Direct3D 12"。
- **backend_win32.cpp**：presenterKeys = "d3d11 d3d12"（Consed 的 Graphics API 菜单多一项 Direct3D 12）；选择顺序改成一串——强制（COWKIT_X11_RHI）只试那一个，同 Qt 后端；存下的或自动：先试它，再试其余（自动 = Direct3D 11、Direct3D 12），都不行 GDI；presentInfo 那行列出没起来的和原因。测试开关 COWKIT_X11_RHI_TEST_REFUSE=<键>（当作那个 API 起不来）。
- cmake：WIN32 + COWKIT_X11_WIN32RHI 时编 d3d12/rhi_d3d12.cpp；ctest 多 cowkit_x11_xpresenttest_d3d12（COWKIT_X11_RHI=d3d12）、_autonext（TEST_REFUSE=d3d11）。header rule：Win32 侧 10 个文件。
- 查过（Wine，GDI 画，无 Qt）：xpresenttest——强制 d3d12 "Direct3D 12 on …"、自动（Direct3D 11）、d3d11、off、TEST_REFUSE=d3d11 → Direct3D 12、存下 d3d12 → Direct3D 12、存下 d3d12 + TEST_REFUSE=d3d12 → Direct3D 11、d3d12 + TEST_LOSE（"started again"）、d3d12 + TEST_FAIL（"Direct3D 12 stopped" → GDI），全部 0 / 768 块不同。强制 Direct3D 12 下：xfonttest 7/7、xdifftest 29/29、xfilltest 672、x3btest、5 个 Motif 测试、Consed 整套 a r t t2 b 全过（A11：菜单列出 Direct3D 11、Direct3D 12）。导入表仍是 KERNEL32、USER32、GDI32、ADVAPI32、COMDLG32、WS2_32、msvcrt。MinGW -Wall -Wextra -Wshadow -Wconversion：rhi_d3d12.cpp、win32rhi.cpp、backend_win32.cpp（带不带 WIN32RHI）0 警告。Linux（QT）ctest 6/6，header rule 156 / 6 / 10。Wine 的 Direct3D 12 是 vkd3d → Vulkan（lavapipe，CPU），**真 GPU 要看 Windows 实机**。

## 0.37.18（2026-12-18）：tier 3a-R1 / R2，Win32RHI——自己写的 Windows 图形层，Direct3D 11 出图
Forrest 13:39–13:46：先搜现成的（"你做之前搜一下 现有的存在不"）；先做 Win10，不先考虑 D3D9（"所有重新评估"）；重新评估后自己写（"那就自己写 开始"）。
- **新 win32rhi/**（猫包，MIT，不带 Qt / X；header rule 也查它）：
  - win32rhi.h：接口——Api（d3d11）、key / displayName / apiOfKey、start / stop / started / info（一个程序一个设备）、Image（32 位 DIB 排法）、Presenter::present(image, dstW, dstH, dirty, n, fill) → Ok / DeviceLost / Failed、createPresenter(hwnd)。
  - d3d11/rhi_d3d11.cpp：Direct3D 11。D3D11CreateDevice（11_1 起，11.0 运行库退到 11_0），BGRA；DXGI 1.2 工厂；软件适配器默认拒绝（COWKIT_X11_RHI_SOFTWARE=1 才用）；着色器启动时用 d3dcompiler_47.dll 的 D3DCompile 从源码编（vs_4_0 / ps_4_0）；每窗口一个交换链（FLIP_DISCARD → FLIP_SEQUENTIAL → DISCARD）、ResizeBuffers 跟客户区；图在同尺寸 B8G8R8A8 纹理里，只 UpdateSubresource 改过的矩形；一个三角形画满客户区：Texture2D.Load 取像素中心下的像素（最近邻，同 StretchDIBits COLORONCOLOR），图外是填充色；Present(0, 0)。d3d11.dll、d3dcompiler_47.dll 都是 LoadLibrary：程序导入表不变。
- **cowkit_x11/win32/backend_win32.cpp**（COWKIT_X11_WIN32RHI）：选择照 0.37.10 的规矩——环境变量 COWKIT_X11_RHI（off / d3d11，强制）→ 存下的（rhiBackend：""=自动 / off / d3d11；Qt 版存的别的键当自动）→ 自动 = Direct3D 11；起不来就 GDI，一行说原因。WM_PAINT 时窗口用 Presenter（第一次画时建），updateTop 记下改过的矩形（超过 64 个就整张）。运行中设备丢失：所有 Presenter 丢掉、重建设备（一次运行最多 3 次）、重画；present 出别的错或重建不成：所有窗口改回 GDI（StretchDIBits），presentInfo 那行说明。presenterKeys = "d3d11"（Consed 的 Graphics API 菜单列 Direct3D 11）。没变化、尺寸也没变的重画 100 ms 内最多 present 一次，跳过的用定时器补（Wine 下重叠窗口的 present 互相要重画，一秒 150 次，程序饿死——测出来的）。测试开关：COWKIT_X11_RHI_TEST_LOSE=n / COWKIT_X11_RHI_TEST_FAIL=n（第 n+1 次 present 当作丢失 / 出错），COWKIT_X11_RHI_TRACE=1（每次 present 一行）。
- cmake：COWKIT_X11_WIN32RHI（WIN32 后端，默认 ON）；ctest 多 cowkit_x11_xpresenttest_rhilost、_rhifail。
- 查过：Wine（GDI，无 Qt）：xpresenttest 五种（自动 = "Direct3D 11 on …"、off、d3d12 = "not in this build"、TEST_LOSE = "started again"、TEST_FAIL = "GDI … stopped"）全 PASS，屏幕像素 0 块不同；xfonttest、xdifftest、xfilltest、x3btest、5 个 Motif 测试、Consed 整套 a r t t2 b 全过（Consed A11：菜单列出 Direct3D 11）；导入表仍是 KERNEL32、USER32、GDI32、ADVAPI32、msvcrt。MinGW -Wall -Wextra -Wshadow -Wconversion 0 警告；带不带 COWKIT_X11_WIN32RHI 都编过。Linux（QT）ctest 6/6，header rule 156 / 6 / 8。Wine 的 Direct3D 11 走的是它自己的翻译（报的显卡是假的），**真 GPU 上的表现要看 Windows 实机**。

## 0.37.17（2026-12-18）：tier 3a-M6，文字用 X 字体自己的位图；COWKIT_X11_WIN32_DRAW=GDI 成真，不带 Qt
Forrest 13:05 "继续"。
- **字体归 core**：X.Org 的 misc-fixed 字体（6x13 = fixed、6x10、7x13、7x13B、8x13、9x15）用 X.Org 自己的 ucs2any 转成 ISO 8859-1 的 BDF（cowkit_x11/fonts/，公有领域），fonts/bdf2glyphs.py 生成 core/fontdata.inc 编进库里。core/fonts.cpp 的度量照 X 服务器：每个字的 lbearing / rbearing / ascent / descent 是**墨迹框**（置位像素的最小框；空白字全 0，宽度不变），0x7f–0x9f 不存在（全 0），all_chars_exist = False，default_char = 0（一个方框），min / max bounds 不算不存在的字，POINT_SIZE 取自字体名（120）。以前：TTF 拷贝，度量从 Qt 读回来，default_char 是空格。
- **文字归 core**（新 core/text.cpp）：XDrawString(16) / XDrawImageString(16) 把一次调用的字形放进一块 1 位 surface，交给后端 fillRects 经 **PaintState::textMask**（新，像第二个 clip mask）填充——GC 函数、填充方式、tile / stipple、平面掩码、剪裁矩形、clip mask 全照常。ImageText：先用背景色画框（x、y − 字体 ascent、各字宽之和、ascent + descent），再画字，都是 GXcopy、FillSolid（X 协议）。字体没有的字画默认字（方框）。
- **后端不再有字体和文字**：backend.h 去掉 FontMetrics、loadFont、freeFont、drawText、drawText16；qt/draw_qt.cpp 去掉 QFont 那套和字体资源；qt/draw_bridge_qt.cpp 去掉转发；fonts/*.ttf 和 cowkit_x11_fonts.qrc 删掉。后端的 fillRects 认 textMask：GDI 在 maskFor 里多合一层；QPainter 在 paint() 里多交一个区域（regionOfOnes 改成一次 setRects，可限定只看左上 W×H）。
- **COWKIT_X11_WIN32_DRAW=GDI 成真**（新 win32/draw_gdi_only.cpp）：Win32 窗口 + GDI 画图，**不找 Qt、不链接 Qt**。cmake：只有用到 Qt 时才 find_package(Qt6)，测试的 PATH 也只在那时加 Qt。GDI_QPAINTER（比对用）和 QPAINTER 照旧。
- XServerVendor 跟窗口那一半走："CowKit X11 (Win32)" / "CowKit X11 (Qt 6)"（backend.h 新 windowSystemName）。
- **新测试 tests/xfonttest.c**：7 个字体名（fixed + 6 个 XLFD）的 XQueryFont 全部数（ascent、descent、字符范围、default_char、all_chars_exist、min / max bounds、每个字的度量、XTextWidth）和 0–255 每个字的像素，加上 XDrawString16 byte1 = 1 的不存在字，跟真 X 服务器（Xvfb，字体路径上放这些 BDF 转的 PCF）逐行比。参考文件 tests/xfont_ref/*.txt。ctest：cowkit_x11_xfonttest（GDI_QPAINTER 时再加 _gdicheck）。
- **xdifftest 加两项**（29 项）：text_gc（7x13B：stipple / 不透明 stipple 文字、带不存在字的 ImageText、两个剪裁矩形、clip mask、平面掩码、GXxor 两次）、text_fonts（6x10、7x13、8x13、9x15 的 ImageText、XDrawString16 / XDrawImageString16，byte1 = 1）。xdiff_make_reference.sh 现在先把 fonts/ 的 BDF 转成 PCF 放到 Xvfb 的字体路径上（built-ins 在前，"fixed" 还是服务器自己的），再画 xdiff_ref 和 xfont_ref；原来 27 张参考图重画后一个像素都没变。
- 查过：Linux（QT）ctest 6/6、xfonttest 7/7、xdifftest 29/29、Consed 整套 offscreen + Xvfb 都 0；Wine **GDI（无 Qt）**：所有测试程序只依赖 KERNEL32、USER32、GDI32、ADVAPI32、msvcrt（Consed 再加 COMDLG32、WS2_32），Wine 路径上不放 Qt：xfonttest 7/7、xdifftest 29/29、xfilltest 672、x3btest、xpresenttest、5 个 Motif 测试、Consed 整套 a r t t2 b 全过；Wine GDI_QPAINTER + GDI 比对：xfonttest 3605 次、xdifftest 419、xfilltest 1349、x3btest 34、Consed 103726 次，全 0 不同。header rule 156 个 X 侧文件、4 个 Win32 侧文件。

## 0.37.16（2026-12-18）：tier 3a-M5，宽圆弧也按 X 服务器的代码画；后端不再自己画形状
Forrest 12:33 "3a 继续"。
- **core/mi/miarc.c（新）**：X 服务器的宽圆弧代码（VcXsrv 的 xorg-server/mi，MIT，声明原样保留，加进 core/mi/NOTICE.txt）。包括宽圆弧、端点（CapButt / Round / Projecting）、几段圆弧相接的拐角、虚线和双虚线宽圆弧、整圆的宽椭圆。改动只有显式转换（C4244）、服务器自己也不用的参数加 (void)、一处 `/* fallthrough */` 注释；cbrt 用 C 库的（shim/dix-config.h 里 HAVE_CBRT）。
  - 读目标像素的 GC 函数（GXxor 等）走服务器原来的路：先画进一块 1 位的临时位图，再用 PushPixels 每个像素只画一次。shim 里给它做了临时位图（一个像素一个字节）、临时 GC、ChangeGC 的其余几项、PushPixels（把位图里的 1 变成扫描线交给后端）。
  - XDrawArc(s) 不管多宽都走 miPolyArc（0 宽 → mizerarc.c，宽 → miarc.c）；mizerarc.c 处理不了的 0 宽圆弧也由 miarc.c 画（以前交回后端）。mibridge 的 otherArc 和 cowkitMiZeroArcs 去掉了，换成 cowkitMiArcs；参数多了 drawW / drawH（临时位图不超出 drawable）。
- **后端不再自己画形状**：core/backend.h 去掉 drawRects、drawPoints、drawLines、drawSegments、drawArcs、fillArcs、fillPolygon（core 早已不调用它们，最后一个调用者是宽圆弧）。qt/draw_qt.cpp 去掉这 7 个函数和只给它们用的 linePen / strokeLines；qt/draw_bridge_qt.cpp 的转发也去掉。现在后端画图只剩：fillRects、copyArea、copyPlane、get/putPixels、文字（drawText / drawText16 / loadFont / freeFont）。
- **0×0 的宽 XDrawRectangle（JoinMiter）**：xraster.cpp 以前直接跳过（NOT PORTED YET）；现在整次调用交给 mipolyrect.c，它按服务器的规则画成一条长度为 0 的宽线（CapProjecting 是个方块，CapButt 什么都没有）。
- **xdifftest 加两项**（参考图用真 X 服务器 Xvfb 画；原来 25 张参考图重画后一个像素都没变）：wide_arcs（宽度 1/3/6/5，三种端点，负角度，两段圆弧相接，0×0 宽矩形）和 wide_arcs_dash_xor（虚线 / 双虚线宽圆弧，彩色背景上 GXxor 的宽圆弧和宽整圆）。现在 27 项。
- 3a：GDI 只剩文字。drawInfo："GDI + QPainter (GDI: all fills, lines, polygons, arcs, copies, images; QPainter: text)"；COWKIT_X11_WIN32_DRAW=GDI 的 NOT PORTED YET 说明只剩文字。
- 查过：Linux（QT 后端）ctest 5/5、xdifftest 27/27、xfilltest 672/672、x3btest、Consed 整套 offscreen + Xvfb 都 0；Wine（WIN32 + GDI_QPAINTER）xdifftest 27/27（GDI 比对 341 次 0 不同）、xfilltest 672（1349 次 0 不同）、x3btest、xpresenttest、xmhello、xthello、xmmenutest、xseltest、xcliptest 全过、都 0 不同；Consed 整套 a r t t2 b 都 0，GDI 比对 21080 次 0 不同。core/mi/*.c 用 MinGW -Wall -Wextra -Wconversion -Wno-sign-conversion -Wshadow 0 警告（MSVC 默认不报符号转换）。header rule 155 个 X 侧文件。

## 0.37.15（2026-12-18）：tier 3a-M4，宽线和圆弧按 X 服务器自己的代码画
Forrest 12:02 "继续"。
- **新 cowkit_x11/core/mi/**：X.Org 服务器（VcXsrv 的 xorg-server/mi）的光栅化代码直接拿来编进 cowkit_x11：miwideline.c（宽线、虚线宽线、端点、拐角）、mipolyrect.c（宽矩形框）、mifillarc.c（XFillArc：PieSlice、Chord）、mizerarc.c（0 宽圆弧，含虚线）、midash.c。MIT 许可，各文件的声明原样保留，另收在 core/mi/NOTICE.txt。改动只有两种（每个文件开头写明）：消掉编译警告的显式转换（MSVC C4244），服务器自己也不用的参数加 (void)；算法一个字没动。
  - core/mi/shim/：这些文件要的服务器类型和函数（DrawablePtr、GC、FillSpans……）的最小替身。
  - core/mi/mibridge.h/.c：两边之间只用纯 C 类型（服务器的 GC 和 Xlib 的 GC 同名，不能见面）。
  - core/midraw.cpp：mi 交出来的每一段扫描线都交给后端的 fillRects——GC 函数、填充方式、平面掩码、剪裁都照常。双虚线（LineDoubleDash）的背景色段由 mi 自己换前景色。
- **Xlib/**：XDrawLine(s)、XDrawSegments、XDrawRectangle（宽线时）、XFillArc(s)、XDrawArc(s)（0 宽时）改走 mi；XDrawPoint 改成 1×1 填充（X 的点不用填充方式）。宽圆弧（miarc.c）还没移植：仍由后端画（NOT PORTED YET）。
- **结果：所有后端都和真 X 服务器一样了。** xdifftest 25 项全部"same as the real X server"，原来的 5 项已知差异（宽线、宽矩形拐角、剪裁下的宽线、stipple 宽线、圆弧）全没了；xdifftest 的已知差异表清空（以后再不一样就是 FAIL）。3b（QPainter）也一样受益。
- 3a：GDI 只剩文字和宽圆弧没接。
- 查过：Linux（QT 后端）ctest 全过、xdifftest 25/25、xfilltest 672/672、Consed 整套 offscreen + Xvfb；Wine（GDI_QPAINTER）xdifftest 25/25（GDI 307 次 0 不同）、xfilltest、x3btest、xpresenttest、5 个 Motif 测试全过、Consed 整套全过，GDI 比对 21080 次 0 不同。mi 文件用 MinGW -Wall -Wextra -Wconversion -Wshadow 0 警告。

## 0.37.14（2026-12-18）：tier 3a-M3，填充和复制全归 GDI；QPainter 的透明 stipple 修好
Forrest 11:44 "OK"（3a 接着推）。
- **win32/draw_gdi.cpp**：填充和复制能带的东西 GDI 全接了：
  - tile：图案画刷（CreateDIBPatternBrushPt），画刷原点 = GC 的 tile 原点；
  - 透明 stipple（FillStippled）：MaskBlt，stipple 当掩码，0 的地方用"D"（像素不动）；
  - 不透明 stipple：前景色 / 背景色做成图案画刷；
  - clip mask：MaskBlt（和透明 stipple 一起时两个掩码合成一个）；tile / 不透明 stipple 加 clip mask 时先在一块拷贝上画、再经掩码拷回（MaskBlt 直接带图案画刷时，Wine 下画刷原点丢了：xfilltest 发现的）；
  - 平面掩码：画之前把可能碰到的像素存一份，画完把掩码外的平面放回去（X 的定义）；
  - PutImage：任何 GC 函数、平面掩码、clip mask（像素先变成一块源 surface，再按复制处理）；
  - **CopyPlane**：平面位 → 前景 / 背景色，再按复制处理。
  GDI 还没接的：文字、圆弧、多边形、宽线（这些还是 QPainter）。
- **qt/draw_qt.cpp（3b 也受益）**：FillStippled 碰上 GXand、GXclear、GXset、GXinvert 等 11 种函数时，QPainter 把 stipple 的 0 位当成值为 0 的源像素照样做了光栅运算，改了 X 不该动的像素。改成：用 FillSolid 画，再把 stipple 为 0 的像素放回原样。copy、andInverted、noop、xor、or 对 0 源本来就不动像素，照旧。（Motif 的灰掉文字用 GXcopy，所以 Consed 上看不出来；X 的规则就是这样。）
- **新测试 tests/xfilltest.c**：16 种 GC 函数 × 4 种填充方式 × {全部平面, 平面掩码} × {不剪裁, 剪裁矩形, clip mask} 的 XFillRectangles，加上 XCopyArea、XCopyPlane、XPutImage × 16 函数 × 平面 × 剪裁，一共 672 种，每个像素和测试里按 X 协议的定义算出来的比。ctest：cowkit_x11_xfilltest，GDI 时再加 xfilltest_gdicheck。
  - 修之前：QPainter 66 种不对（全是上面那个 stipple 问题）；GDI 4 种不对（图案画刷 + clip mask）。修之后两边 672/672。
- **libx11_reused.cmake**：+ SetPMask.c（XSetPlaneMask）、SetTile.c（XSetTile）——xfilltest 链接时发现 cowkit_x11 没有这两个函数（Motif 和 Consed 用 XChangeGC，所以以前没碰到）。现在 132 个。
- 查过：Wine（GDI_QPAINTER）：xfilltest 672/672（GDI 比对 1349 次 0 不同）、x3btest、xdifftest、xmhello、xthello、xmmenutest、xseltest、xcliptest 全过、GDI 比对都是 0 不同；Consed 整套 a r t t2 b 都 0，GDI 比对 19854 次 0 不同。Linux QT 后端（3b）：ctest 全过，xfilltest 672/672，Consed 整套 offscreen 和 Xvfb 都过。

## 0.37.13（2026-12-18）：WIN32 画图开关改名，MINE
Forrest 11:14 转来另一个对话的交接（MINE 命名、3a-M2 方案）。和这边已经做的对上：
- **COWKIT_X11_WIN32_DRAW 的混合值改名 GDI_QPAINTER**（默认）。**GDI** 留给 3a 本身——只用 GDI、不带 Qt；在每一块都是 GDI 的之前，选 GDI 配置时停下，说 NOT PORTED YET（还差文字、圆弧、多边形、宽线、tile、stipple、clip mask、平面掩码、CopyPlane）。QPAINTER 不变。交接里的说法："GDI 这个值等全部做完才是真的"——现在字面上也是这样。
- 代码不变（只有 cmake 和注释里的名字）。
- 名字：Win32 这一列（cowkit_x11/win32/ + 以后的 win32rhi/）叫 **MINE**（MINE Is Not an Emulator / Motif Integration & Native Execution），在猫包里、版本号规则不变；cowkit_x11/core/ 和 Motif 本身不算 MINE。见 claude/consed_big_merge_layout.md。

## 0.37.12（2026-12-18）：tier 3a-M2，GDI 开始画图
Forrest 10:14 "继续"。按 3a 的路：画图一块块从 QPainter 换成 GDI，每块跟 QPainter 比。
- **新 win32/draw_gdi.h/.cpp**（只有 Windows 头）：surface = 32 位自上而下的 DIB section + 自己的内存 DC。第一批：
  - 实心填充 fillRects：X 的 16 种 GC 函数直接对应 GDI 的三元光栅操作（BitBlt 不带源，PATCOPY、PATINVERT、DSTINVERT……），剪裁矩形逐块；0 宽的线也走这里（xraster.cpp 按 X 服务器的规则挑好像素，交来的就是一串串矩形）。
  - CopyArea：BitBlt 带源（SRCCOPY、SRCINVERT……），同一块 surface 上滚动时由 BitBlt 自己处理重叠。
  - PutImage（GXcopy）/ GetImage：直接读写像素。
  - 有平面掩码、tile、stipple、clip mask 的调用先不接（返回 false）。
- **新 qt/draw_bridge_qt.cpp**（COWKIT_X11_WIN32_DRAW=GDI 时的画图那一半）：每个 surface 是一个 DIB section，同时有个 QImage 直接看着同一块像素（不复制）；GDI 能画的用 GDI，不能的交给 QPainter（draw_qt.cpp 编进 be::qtdraw）。QImage 要是自己复制了一份（brush 共享后被画），画完拷回来。GDI 写的最高字节是 0，QImage::Format_RGB32 要 0xff：GDI 画过的地方补回去（最后一个 QPainter 调用走了就不用了）。
- **COWKIT_X11_GDI_CHECK=1**：每次 GDI 画完，在之前的拷贝上再用 QPainter 画一遍，逐像素比（低 24 位；深度 1 看最低位），不一样就打印（前 20 条），退出时打印 "cowkit_x11 GDI check: N calls, M differed"。任何程序都能用（Consed 也行）。
- core/backend_draw.h 加 `drawInfo()`，信息行变成 "GDI (Win32 windows, StretchDIBits; drawing: GDI + QPainter (…))"。
- cowkit_x11.cmake：`COWKIT_X11_WIN32_DRAW` = GDI（默认）| QPAINTER；GDI 时 x3btest、xdifftest 多跑一次带 GDI 比对的（x3btest_gdicheck、xdifftest_gdicheck，"[1-9] differed" 就算失败）。
- **测试方式升级：这边能在 Wine 里跑 Windows 程序了**（MinGW-w64 交叉编译 + MSYS2 的 Qt 6.12.1 + Wine 9.0 + Xvfb；Consed 树 tools/wine_harness/）。结果：x3btest、xdifftest、xpresenttest、xmhello、xthello、xmmenutest、xseltest、xcliptest 都 PASS；Consed 的 consed_autotest A1–A12、reopen、trace scf、trace ab1、button（Windows 的打开对话框由 consed_autotest_win32.cpp 填）全过；GDI 比对：xdifftest 247 次、xmmenutest 304 次、Consed 一整趟 19592 次，**0 处不同**。Linux 的 QT 后端：ctest 4/4。Wine 不是 Windows，以 Forrest 的 Windows 结果为准。

## 0.37.11（2026-12-18）：cowkit_x11 的 Win32 窗口那一半（tier 3a-M1，3a 的垫脚石）
Forrest 2026-12-18 09:05 "先开3a吧"。按 12-17 定的路（claude/consed_big_merge_layout.md，23:00 "ok 就这样定"）：先做 Win32 这一半（窗口、输入、焦点、光标、剪贴板），画图先借 3b 的 QPainter，Motif / Consed 马上就能在纯 Win32 窗口里跑；然后画图一块块换成 GDI，每块用 xdifftest 跟 QPainter 比；3a 做完不带 Qt。
- **后端分两半**（3b 计划里预想过的分法）：新共享头 **core/backend_draw.h**（纯 C++，不带 X 也不带 Qt）：窗口那一半问画图那一半要的东西——`surfaceBits(Surface)`（像素、宽高、行距；0x00RRGGBB，正好是 Windows 32 位 BI_RGB DIB 和 QImage::Format_RGB32 的排法）、`drawInit()`、`drawShutdown()`、`drawIdle()`。
- **qt/backend_qt.cpp 拆开**，代码不改，只搬：画图那一半（surface、X 画图、字体、getPixels / putPixels、QGuiApplication 的创建和退出清理）→ **qt/draw_qt.cpp**；X 的常量和 Surf → **qt/surf_qt.h**；backend_qt.cpp 留下 Qt 窗口那一半。init() / shutdown() 改调 drawInit() / drawShutdown()。
- **新 win32/backend_win32.cpp**（Win32 窗口那一半，backend.h 逐个函数对应 Qt 那一半）：
  - 每个顶层 X 窗口一个 HWND（自己的窗口类；override-redirect = WS_POPUP + WS_EX_TOOLWINDOW|TOPMOST|NOACTIVATE，点它不抢焦点）。
  - WM_PAINT 用 StretchDIBits 把 surface 画上去（最近邻，X 像素清楚）；updateTop = InvalidateRect。
  - 坐标：X 看到的是逻辑像素；按系统 DPI 缩放（一个系数，跟 QRhi 出图一样最近邻）。NOT PORTED YET：不同显示器 DPI 不同。
  - 鼠标：按下 SetCapture（X 的隐式抓取）；没有 CS_DBLCLKS（X 没有双击事件）；滚轮 = 按钮 4/5，发给指针下的窗口；TrackMouseEvent → PointerIn/Out。
  - 键盘：WM_KEYDOWN / WM_SYSKEYDOWN → keysym（keypad、F 键、方向键等查表；能打字的键用 ToUnicode，去掉 Ctrl/Alt，flag 4 不动死键状态）；自动重复 = 先 release 再 press（跟 Qt 在 Windows 上一样）；AltGr 打出的字去掉 Control|Mod1；**Caps Lock 开着算 X 的 Lock**（跟 Qt 后端不同：那边不算）。Alt+F4 照样关窗。
  - 光标：X 光标字体号 → Windows 标准光标（跟 Qt 后端的对照表一样）。
  - XGrabPointer = SetCapture；XSetInputFocus 到别的顶层 = SetForegroundWindow + SetFocus。
  - 剪贴板：CF_UNICODETEXT，"\n" ↔ "\r\n"（跟 Qt 在 Windows 上一样）；一个 message-only 窗口当 owner，AddClipboardFormatListener 收别的程序的改动（自己的改动不算）。Windows 没有选择剪贴板（X 的 PRIMARY）。
  - 等待：MsgWaitForMultipleObjectsEx + PeekMessage / DispatchMessage（也替画图那一半的 QGuiApplication 的隐藏窗口分发消息），wake() = SetEvent。
  - 存的出图方式：自己读写注册表 HKCU\Software\<organization>\<application>\rhiBackend（REG_SZ，QSettings 在 Windows 上就存这里，两个后端读写同一个值）；COWKIT_X11_SETTINGS_INI 时写 ini 的 [General]。PresenterKeys() = ""（还没有 GPU 路），信息行 "GDI (Win32 windows, StretchDIBits; drawing: QPainter)"，存的是 off 时 "GDI (off: chosen in the menu; …)"。
  - XP 以后才有的 API（GetDpiForSystem、AddClipboardFormatListener）运行时找；时间用 GetTickCount；注册表用 RegOpenKeyEx / RegQueryValueEx：以后上 XP 不用改。环境变量用 GetEnvironmentVariableA（getenv 在 MSVC 下是 C4996）。
- **cowkit_x11.cmake**：`COWKIT_X11_BACKEND` = QT | WIN32（WIN32 只在 Windows；COWKIT_X11_RHI 对 WIN32 自动关）；`COWKIT_X11_WIN32_DRAW` = QPAINTER（GDI：NOT PORTED YET）；WIN32 多链 user32 gdi32 advapi32。
- **check_headers.cmake**：win32/ 既不许 Qt 头也不许 X 头；共享头多了 backend_draw.h。
- 查过：Linux（Qt 6.8.3）QT 后端拆开后 ctest 4/4，xpresenttest 两种出图都过；Consed（3a_m1_01 树按 QT 后端在 Linux 链）整套 autotest / reopen / trace scf / trace ab1 / button 在 offscreen 和 Xvfb 上都过。win32/backend_win32.cpp：MinGW-w64 -Wall -Wextra -Wshadow -Wconversion 0 警告，和一个假的画图那一半链成 exe 也链得上。**Win32 那一半还没在 Windows 上跑过**（这里的 Wine 起不来）：等 Forrest。

## 0.37.10（2026-12-18）：cowkit_x11 记住用户选的出图方式（Consed Motif 线的 Options > Graphics Settings > Graphics API）
Forrest 2026-12-18 08:32 "那就继续推进 存设置的地方qt6 那边放哪 你也同步过来"。规矩（12-17 定）：出图方式在程序里选、存起来、下次启动生效，环境变量优先，选的用不了自动退回——跟 Consed Qt6 线一样。
- **include/cowkit_x11.h、core/api.cpp、core/backend.h、qt/rhipresent_qt.h/.cpp**：
  - `CowkitX11SetSettings(organization, application)`：程序说设置存哪（Qt 后端：QSettings(organization, application)，Windows 注册表 HKCU\Software\<organization>\<application>，Linux ~/.config/<organization>/<application>.conf）。键 `rhiBackend`，值和 Consed Qt6 线一样："" 自动、off、d3d11、d3d12、vulkan、opengl、metal。
  - `CowkitX11SavedPresenter()` / `CowkitX11SetSavedPresenter(key)`：读、存（下次启动生效）。
  - `CowkitX11PresenterKeys()`：这次编出来能用的 API（空格分开；没编 RHI 时 ""），菜单只列这些。
  - 启动时的顺序：环境变量 COWKIT_X11_RHI（强制）→ 存的选择（不强制：用不了或只是软件渲染，就退回平台默认 API，再不行 QPainter；信息行里写明"(<API>, chosen in the menu, is not usable here)"）→ 自动。存的是 off 时信息行写 "QPainter (off: chosen in the menu)"。
  - `COWKIT_X11_SETTINGS_INI=<文件>`：存进这个 ini 文件（测试用，不碰用户自己的设置）。
- **tests/x3btest.c**：多 3 项（共 60）：新 ini 里什么也没存 = ""；存 off 读回 off；存 "" 读回 ""；PresenterKeys 不为 NULL。
- README 标题：CowKit — the Cowcat SDK（Forrest 12-18 08:39 定的名字），产品家族一行。
- tools/cowkit_test_windows.ps1 加 0.37.10（数同 0.37.9）。
- 查过（Linux，Qt 6.8.3）：ctest 4/4（x3btest 60 项）；Xvfb 上 xpresenttest：存 off → QPainter (off: chosen in the menu)；存 d3d11（这里没有）→ OpenGL + 说明；存 vulkan（lavapipe 是软件）→ 允许软件时 Vulkan、不允许时退回 OpenGL 再退回 QPainter、都带说明；COWKIT_X11_RHI 设了 → 用环境变量。Consed m6_05 的 consed_autotest A11 / R2（菜单里选、下次启动生效、再改回自动）。

## 0.37.9（2026-12-18）：prelude 的 stat 也是 64 位（2 GB 以上的文件）
Forrest 2026-12-18 08:08 "开"：做 Consed m6_04 的"2 GB 以上的文件"测试时查出来的。
- **cowkit_posix/prelude/include/cowkit_posix_prelude.h**：MSVC 上 `#define stat _stat64`、`#define fstat _fstat64`（函数和结构同名，`struct stat buf; stat(name, &buf)` 两处一起变成 64 位）。MSVC 默认的 stat 是 _stat64i32，st_size 是 32 位 long：文件超过 2 GB 时 stat 失败（EOVERFLOW），Consed 把 stat 失败当成"没有这个文件"（FileName::bFileByThisNameExists、打开对话框的路径判断、tracefile.cpp）。m45_05 那句"st_size 不动"作废。fseeko / ftello / off_t / lseek 早就是 64 位了，这次补齐。
- 只影响 forced include 这个 prelude 的文件（Consed 自己的文件）；库不受影响。
- tools/cowkit_test_windows.ps1 加 0.37.9（数同 0.37.8）。
- 查过：Linux 上不涉及（long 本来 64 位）；MinGW 头文件语法检查过。Windows：Consed m6_04 的 tests/bigfiletest.cpp（C0 = 原始 _stat64i32，C1 = prelude 下的 stat）和 consed_autotest 的 bigace 模式。

## 0.37.8（2026-12-18）：rhipresent_qt.cpp 在 MSVC 上带出的 2 条 Qt 头文件警告
Consed m6_01 在 Windows 上（Forrest 06:27 发来 build_x64.log）：1118 步、0 错误，consed.exe、consed_autotest.exe 都链接了；警告 2166，比预期多 2 条，都在编 cowkit_x11/qt/rhipresent_qt.cpp 时：
`C:\Qt\6.12.0\msvc2022_64\include\QtCore\qnumeric.h(115)` 和 `(395)`：C4702 unreachable code。是 Qt 自己的内联小函数（编译期那一支优化掉了），经 rhi/qrhi.h 带进来；这个文件自己的代码没有。gcc 不报这种，所以 0.37.7 在这里没查出来。
- **qt/rhipresent_qt.cpp**：只在 MSVC 上、只对 C4702、只在 Qt 头文件那一段关掉（push / disable / pop）：第一个 Qt 头文件之前关，最后一个之后开回来。C4702 是生成代码时报的，按函数**定义**处的开关算，所以要包住所有带进 qnumeric.h 的头文件。别的警告、这个文件自己的代码都照常报。
- tools/cowkit_test_windows.ps1 加 0.37.8（数同 0.37.7）。

## 0.37.7（2026-12-18）：cowkit_x11 经 QRhi 出图（Consed Motif 线 3b-M6）
Forrest 2026-12-18 01:22 "你先继续做m6 接qrhi"。规矩是 12-17 定的：CPU 画图必有，RHI 是编译选项，编进去就优先用、不行退回 CPU，运行时可选（像 Qt6 的 Graphics API 选项 / 环境变量）。
- **qt/rhipresent_qt.h/.cpp（新）**：`RhiPresenter`。xraster 画好的那张 QImage 只把变了的矩形传进一张纹理（BGRA8；不支持时转成 RGBA8），再用一个四顶点的三角形带、最近点采样画到窗口上（像素对像素，不插值）。四个顶点的缓冲大家共用一个，按 isYUpInNDC 翻。设备丢了（显卡驱动重置等）就把所有 presenter 放掉、重建 QRhi。
  - 选哪个：环境变量 `COWKIT_X11_RHI` = auto（默认）| off | d3d11 | d3d12 | vulkan | opengl | metal。auto：Windows D3D11，mac Metal，别处 OpenGL。offscreen / minimal 平台一律 QPainter。软件渲染（CpuDevice，或名字里有 llvmpipe / softpipe / swiftshader / Basic Render / WARP / software）默认也走 QPainter，`COWKIT_X11_RHI_SOFTWARE=1` 才用。Vulkan 要 API 1.0。
  - 起来以后在 stderr 写一行 `cowkit_x11: windows presented by …`（QRhi: Direct3D 11 on <显卡>，或 QPainter 和原因）。
  - 没定义 COWKIT_X11_RHI 时编一个空的实现（总说 QPainter）。
- **qt/rhi/（新）**：present.vert / present.frag（GLSL 440）、烤好的 .qsb（PySide6 的 qsb，`--qsbversion 65 --qt6`，含 HLSL 50、SPIR-V、GLSL、MSL）、make_shaders.sh；**cowkit_x11_rhi.qrc**（前缀 /cowkit_x11/rhi）。
- **qt/backend_qt.cpp**：顶层窗口改成 QWindow（以前 QRasterWindow）。非 bypassWm 的窗口在 RHI 能用时由 RhiPresenter 出图，否则 QBackingStore + QPainter（Source 模式）。updateRegion 攒下脏区、requestUpdate；UpdateRequest 时出脏区，expose 时出整窗。新 be::grabScreen（QScreen::grabWindow，取像素中心）。像素本身一个不变：xraster 照旧画，出图只是把同一张图送上屏。
- **core/backend.h、include/cowkit_x11.h、core/api.cpp**：`CowkitX11PresentInfo()`（上面那行字）、`CowkitX11TestGrabScreen()`（测试用，截屏）。
- **cowkit_x11/tests/xpresenttest.c（新）**：32×24 个 8×8 的色块，截屏比每块中心；再改每第 7 块、只出脏区，再比。PASS / FAIL / SKIP（平台截不了屏）。ctest 两项：`cowkit_x11_xpresenttest`（默认，RHI）、`cowkit_x11_xpresenttest_qpainter`（COWKIT_X11_RHI=off）。
- **cowkit_x11.cmake**：`COWKIT_X11_RHI` 默认 ON；要 Qt 6.6+ 和 Qt6::GuiPrivate（Qt 6.9 起是单独的包，`find_package(Qt6 COMPONENTS GuiPrivate)`），没有就强制 OFF、说一声。配置时写 `cowkit_x11: QRhi presenter ON|OFF`。头文件规矩现在报 141 / 3 / 2（qt/ 多了两个文件）。
- tools/cowkit_test_windows.ps1 加 0.37.7（数同 0.37.6：默认编译没变）。
- 查过（Linux，Qt 6.8.3，Xvfb + xcb）：xpresenttest QPainter PASS、QRhi OpenGL（llvmpipe）PASS、QRhi Vulkan（lavapipe）PASS；故意弄反 Y 翻转 → FAIL 768/768（测试抓得住）；RGBA8 那条路 PASS；offscreen ctest 4/4。Consed m6_01 的 consed_autotest（Linux 测试版）在 QRhi、QPainter 下各连跑 40 次全过。Windows（D3D11）等 Forrest。

## 0.37.6（2026-12-18）：x3btest 里 0.37.5 带进来的 1 条 MSVC 警告
Consed m5_07 在 Windows 上：编译 0 错误，ctest 5/5（consed_autotest A1–A8 也过了），但警告 2165 条，比预期多 1 条——cowkit_x11/tests/x3btest.c(473) C4456：0.37.5 给测试钩子那段加的局部变量 `before` 和 main 前面的 `XImage *before` 同名。改名 `callsBefore`，别的一行没动。（gcc -Wall -Wextra 不报这个；-Wshadow 才报。）
- tools/cowkit_test_windows.ps1 加 0.37.6（数同 0.37.5）。

## 0.37.5（2026-12-18）：cowkit_x11 的测试钩子（Consed 的自动界面测试用）
Forrest 2026-12-17 22:37 "这个能跑自动测试吗"、23:57 "你先做"：Windows 上让程序自己点 Consed 的界面。Linux 上以前靠链接器的 --wrap 截 XtAppNextEvent（只在容器里），MSVC 没有这个。
- **include/cowkit_x11.h、core/api.cpp：`CowkitX11SetTestHook(hook, closure, interval_ms)`**。设了以后，CowkitX11WaitForEvents（Xt 等输入时叫它）最多等到下一次轮到钩子，然后叫 `hook(display, closure)`，大约每 interval_ms 一次；钩子正在跑时不再叫它（不重入）。钩子是在程序自己的事件循环里、不在任何 X 调用里面被叫的，所以里面可以照常用 Xlib / Xt / Motif 和 CowkitX11Test* 输入。没设钩子时这个函数和以前一模一样。
  - 用法：测试版的程序多一个文件，它的静态初始化在 main() 之前设钩子；程序自己的代码一行不动（Consed 的 Motif 树：consed_autotest，m5_07）。
- **cowkit_x11/tests/x3btest.c**：多 2 项（共 57）——钩子从等待里被叫到、拿到的是那个 display；拿掉钩子以后不再被叫。等待可能提前返回（有东西进来），所以像 Xt 一样接着等，最多 3 秒。
- tools/cowkit_test_windows.ps1 加 0.37.5（数同 0.37.4：默认编译没变）。
- 查过（Linux，Qt 6.8.3 offscreen）：COWKIT_X11 单独编，ctest 2/2（x3btest 57 项）；Consed m5_07 的 consed_autotest（Linux 测试版）A1–A8 全过、退出码 0。

## 0.37.4（2026-12-17）：猫包自己的 CMake 编 cowkit_x11 和 cowkit_posix/prelude；x3btest、xdifftest 搬进来
Forrest 2026-12-17 22:07 "503测完再做 求稳"：Consed qt3b_m5_04 在 Windows 上链接通过、测试全过（22:31–22:45）以后做；22:43 "要我现在就做吗 下一版 这个没做的 做了"。
- **CMakeLists.txt**：新选项 `COWKIT_X11`（默认 OFF）、`COWKIT_POSIX_PRELUDE`（默认 OFF，Windows 上 COWKIT_X11 自己带上）。project 加 C 语言（libX11 的 .c 文件），版本 0.37.4。默认编译（不开这两个）和 0.37.3 一样。
- **cowkit_posix/prelude**：目标 `cowkit_posix_prelude`（STATIC，三个实现文件，/W4 /utf-8），`cowkit_posix_prelude_forced`（INTERFACE，再加 /FI cowkit_posix_prelude.h）。以前 Consed 的 Motif 树自己编，叫 cowkit_posix_compat。
- **cowkit_x11/cowkit_x11.cmake**（新）：选项 `COWKIT_X11_LIBX11_DIR`（必须给：libX11 源码树）、`COWKIT_X11_BACKEND`（QT；WIN32 配置时停下说 NOT PORTED YET）、`COWKIT_X11_RHI`、`COWKIT_X11_TESTS`、`COWKIT_X11_DATA_DIR`。目标 `cowkit_x11`（130 个照原样编的 libX11 文件 + cowkit_x11 自己的 core/ Xlib/ qt/ 字体资源）、`cowkit_x11_xext`、`cowkit_x11_header_check`。文件、宏（X 那一半 WIN32;XKB;mode_t=int;X11_STATIC_LIB，libX11 文件用 VcXsrv 那串，X11_t / XIM_t;TRANS_CLIENT 按文件给）、编译选项（自己的 /W4，libX11 的 /W3）都是 Consed m5_04 的 CMakeLists.txt 里那份，挪过来，没改。
- **cowkit_x11/libx11_reused.cmake**（新）：那 130 个 libX11 文件的单子（以前在 Consed 的 CMakeLists.txt，X11_REUSED_SOURCES），分 CORE 65、XIM 26、OTHER 39，路径相对 COWKIT_X11_LIBX11_DIR。
- **cowkit_x11/tests/**（新，从 Consed 的 Motif 树搬来）：x3btest.c、xdifftest.c、xdiff_ref/（25 张参考图）、xdiff_make_reference.sh（路径改成猫包里的）。ctest 名字 cowkit_x11_x3btest、cowkit_x11_xdifftest，看输出里的 "RESULT: PASS"；程序输出到顶层编译文件夹（在 Consed 里还是 build_x64\x3btest.exe）；Windows 上 ctest 自己把 Qt 的 bin 加进 PATH（CMake 3.22 起）。
  - x3btest.c：355 行 strncpy 换成 snprintf（MSVC C4996，Consed m5_04 编译日志里 tests\ 那 1 条）；许可那两行改成指向猫包。
  - xdifftest.c：参考图文件夹的完整路径由 CMake 给（XDIFF_REF_DIR），从哪个文件夹运行都找得到；没给时还是 tests/xdiff_ref。
- 只在 libX11 树缺东西的地方试编用的四个变量（默认空，Windows 上都不用）：`COWKIT_X11_EXTRA_INCLUDE_DIRS`（排在最前，可以换掉 config.h）、`_EXTRA_SOURCES`、`_EXCLUDE_SOURCES`、`_TEST_LINK_OPTIONS`。Linux 上试编时 X11_t / XIM_t 那两个按文件的宏不给（它们让 Xtrans 选 Windows 的 socket 代码）。
- 查过（Linux，Qt 6.8.3 offscreen，借 Consed m5_04 的 third_party/x11）：猫包单独开 COWKIT_X11 配置、编译 0 错误，ctest 2/2 过（x3btest 55 项、xdifftest 20 同 + 5 已知）；要换掉那棵 Windows 配置的 libX11 树里的 config.h、去掉 imTrans.c、链接时把符号收成局部的（系统的 libX11.so 会被 Qt 带进来）。Consed m5_05 的树在 Linux 上（去掉 MSVC 检查）配置、生成通过：consed、Xt、Motif 链的是 cowkit/libcowkit_x11.a、libcowkit_x11_xext.a，ctest 列出两项。Windows 等 Forrest。
- README：目录、Win32 的画图（GDI ∥ Win32RHI，22:24 / 22:30 定）、选项表、单独编的命令、Consed 的用法；tools/cowkit_test_windows.ps1 加 0.37.4（数同 0.37.3：默认编译没变）。

## 0.37.3（2026-12-17）：0.37.2 的 cowkit_posix/prelude 在 Windows 上链接不过（Consed qt3b_m5_03 查出来的）
Forrest 2026-12-17 22:09 发来 consed29_motif_qt3b_m5_03 的 build_x64.log：Consed 自己 0 警告（C4996、C4244 全清掉了），但 consed.exe 链接失败——`LNK2001: unresolved external symbol cowkit_getenv`（8 个文件）、`cowkit_strerror`（autoEdit.cpp），另有猫包里 1 条 C4005。
- **cowkit_getenv / cowkit_strerror**（src/posix_files_compat.cpp）：Consed qt3b_m5_02 加它们的时候放进了文件里那个匿名命名空间（cowkit_env_get 那一段），所以只在这个文件里看得见，别的文件链不到——是写错了位置。挪到匿名命名空间外面，写成 `extern "C"`（和 prelude 里的声明一样）。函数本身一行没改。查过：MinGW 按 _MSC_VER 编出来的 .o 里 cowkit_getenv、cowkit_strerror 是普通的 C 名字、对外可见。
- **C4005 'strdup': macro redefinition**（include/cowkit_posix_prelude.h 第 92 行）：include/unistd.h 也把 strdup 映射成 _strdup（它自己有 `#ifndef strdup`），先 include 它、再 include prelude 的文件（就是 posix_files_compat.cpp）拿到两个不同的定义。prelude 这一行也加 `#ifndef strdup`。
- tools/cowkit_test_windows.ps1 加 0.37.3（数同 0.37.2）。
- 其余一个字没动。

## 0.37.2（2026-12-17）：Consed 的 Motif 线的两块搬进来——cowkit_x11、cowkit_posix/prelude
Forrest 2026-12-17 21:42："qt6 那个树已经有cowkit 你搬一下 现在可以搬了 vital的juce 也可以合并进来了 就是把cowkit 0.xx.xx这条线整理好"。
- **底是 Vital 1.0.6.84 的 0.37.1**：0.37.0 已经把 Consed 那一支（0.23.1–0.23.10，Consed 29.2.5.79 的 third_party/cowkit_0.23.10）三方合并进来了。这次又逐个文件对过：0.23.10 里有、0.37.1 里没有的东西没有（不一样的文件都是 0.37.0 记录里说过的 NOMINMAX、fixedFonts 的 hinting、deploy_linux.sh 的系统库表）。Consed 这边只涨 MM（版本规矩），所以是 0.37.2。
- **新层 cowkit_x11/**（Consed 29 Motif 线 tier 3b，consed29_motif_qt3b_m5_02 的那份，一个字没改）：libX11，不要 X server。core/（X 的语义、xraster 像素规则、backend.h）、Xlib/ 和 Xext/（替换 libX11 里跟 server 说话的文件，一个对一个）、qt/（Qt 6 后端）、include/cowkit_x11.h、fonts/、check_headers.cmake。它自己那份 LICENSE 拿掉了（和猫包的一样），颜色表、字体的说明并进猫包的 LICENSE。
  - 计划（Forrest 2026-12-17 21:43 接受）：以后只加一个 cowkit_x11/win32/ 管 Win32 的窗口一半，画图全走 Win32RHI（新库，不要 Qt；GDI 后端 = tier 3a，D3D9 后端 = 3d）。
  - 要和 libX11 里不跟 server 说话的那些原文件（MIT/X11；打过补丁的放菲猫包）一起编，还要 Xt / Motif 才有东西跑，所以**猫包自己的 CMake 还不编它**（NOT PORTED YET），现在由 Consed 的 Motif 树编，直接引用 third_party/cowkit_0.37.2/cowkit_x11。测试（x3btest、xmmenutest、xdifftest 等）也在那棵树里。
- **cowkit_posix/prelude/**（Motif 线的 cowkit_posix_compat，m5_02 的那份，一个字没改）：MSVC 下强制 include 的 cowkit_posix_prelude.h、MSVC 缺的 POSIX 头文件、三个实现文件。MSVC 的 C4996 在这里换成安全的名字（strtok_s、localtime_s、_fsopen、sscanf_s……），不用 _CRT_SECURE_NO_WARNINGS。和 cowkit_posix/msvc/（Qt 线的 msvcPosix.h）是两套，内容有重叠，大合并时合成一套。也是 Consed 的 Motif 树在编（目标名照旧 cowkit_posix_compat）。
- tools/cowkit_test_windows.ps1 加 0.37.2（数同 0.37.1：猫包自己编的东西没变）。
- 其余一个字没动。

## 0.37.1（2026-12-11）：合并留下的两处 Windows 编译问题
Vital 1.0.6.83 在 Windows 上编：0.37.0 的 inflate 过了（ZipFileTest 9 项全过），但编译日志多了 6 条 `cl : Command line warning D9025 : overriding '/EHs' with '/EHs-'`（和 '/EHc'）。82（0.36.7）没有，是合并带进来的：
- **cowkit_win32_servicepack 默认只在编 cowkit_win32 时才开**（和 xpthunk 的默认一样）。0.37.0 里它在 Windows 上只要是 MSVC / MinGW 就默认开，所以 Vital 这种只用 juce 层的项目也编了它（三个文件就是那 6 条警告）。Consed 作顶层项目时 COWKIT_WIN32 默认开，所以不变；要单独用还是 `-DCOWKIT_WIN32_SERVICEPACK=ON`。
- **MSVC 的异常开关按目标给**：CMake 默认的 CMAKE_CXX_FLAGS 带 /EHsc，xpthunk 和 servicepack 又加 /EHs-c-，MSVC 就说 D9025（Consed 自己编的时候也一样）。现在在 CowKit 的文件夹里把 /EHsc 从 CMAKE_CXX_FLAGS 拿掉，再给没设 COWKIT_NO_EXCEPTIONS 的每个目标加回去；那两个目标设它。每个文件拿到的开关和以前一样，只是不再覆盖。外层项目（Vital、Consed）的设置不动。
- tools/cowkit_test_windows.ps1 加 0.37.1（数同 0.37.0）。

## 0.37.0（2026-12-10）：两支合并——Vital 那支（0.24.0–0.36.7）+ Consed 那支（0.23.1–0.23.10）
Forrest 2026-12-09 23:32："consed 那边的猫包 也合并到你这边一波  合并完的我再反向喂给consed那边"。两支从 0.23.0 分开（两边 0.23.0 的记录、文件一模一样），之后各改各的：
- **三方合并**（底：0.23.0；一边 0.36.7，一边 0.23.10）。Vital 那支新加、改、删了 108 个文件，Consed 那支 158 个，**同一个文件两边都改的只有 4 个**：CMakeLists.txt、README.md、CHANGES.md、TESTS.md。其余照搬，逐字节和各自那一支一样。
- **CMakeLists.txt**：Consed 那支的 Qt 5 / Qt 6 二选一（`COWKIT_QT_MAJOR`、`${_ckQt}`）、cowkit_posix、cowkit_win32 等全留；Vital 那支后加的地方（Network、声卡和 MIDI 的 cowkit_juce_audio_devices、测试）改写成 `${_ckQt}::`。cowkit_juce_audio_devices 的条件从 `COWKIT_QT` 改成 `TARGET cowkit_juce_qt`（它要 cowkit_juce_qt，而 cowkit_juce_qt 只有 Qt 6 才编；不改的话 Qt 5 下会配置失败）。macOS 的 Objective-C++（0.36.0）留着。
- **版本号文件**：留 `VERSION.txt`（0.32.1 起；`VERSION` 会被 MSVC 的 `#include <version>` 当成标准头文件——Consed 那支还是 `VERSION`，没出事只是因为 Consed 没把 CowKit 根目录放进 include 路径），`VERSION` 删掉。
- **README / CHANGES / TESTS**：两支的记录都留，先 Vital 那支（0.36.7…0.24.0），再 Consed 那支（0.23.10…0.23.1），再共同的 0.23.0 及以前。README 的层表、选项表、Windows 测试步骤用 Consed 那支的（它更全：posix、win32、slots、servicepack），COWKIT_QT 那行补上 Network。
- **合并后在 Linux 上跑出来的两处，两支各自本来就有，不是合并造成的**（单独编 Consed 的 0.23.10 一样挂）：
  - **cowkit_motif/Xlib/fixedFonts_qt.cpp：自带的像素字体关掉 hinting**（`setHintingPreference( QFont::PreferNoHinting )`）。这台 Linux 上 FixedFontsTest 111 项挂：带重音的字母（À–ÿ）、¡、ª、º 被 FreeType 的 hinting 挪了一行，和 X 的位图不一样；Consed 那边记录里是全过，差别在系统的 fontconfig 设置。字体的轮廓本来就在像素格上，不需要 hinting；关掉以后 offscreen、xcb 都 450 项全过，结果也不再看系统设置。**Consed 要注意**：程序里用 XLoadQueryFont 拿的 9x15 / 7x13B 字体从此不 hint（Windows 上应该看不出差别，不过 Windows 上这个测试还没跑过）。
  - **cowkit_originals/deploy/deploy_linux.sh 的系统库表补三类**：libresolv.so.2（还有同属 libc6 的 libanl、libutil）→ libc6；libwebpdemux.so.2 → libwebpdemux2；libwebpmux.so.3 → libwebpmux3。合并后的测试程序带上了 Qt Network（Vital 那支的 URL），Qt 的 webp 插件在 Ubuntu 24.04 上也要后两个；表里没有时，交叉打包会写"not found"，Recommends 也和本机 dpkg -S 的不一样（deploy_linux_test 挂 3 项）。
- **windows.h 之前加 NOMINMAX**（`#ifndef NOMINMAX` / `#define NOMINMAX` / `#endif`，11 个文件：cowkit_originals/window/win7_qt.cpp；cowkit_win32 的 versionhelpers_sp.cpp、_main、_winmain、shlobj_qt.cpp、xpthunk/src/xpthunk.h，和五个测试）。这是 0.32.1 起 CowKit 的规矩（Vital 的 windows_check 查 CowKit 里每一个 windows.h），Consed 那支的文件没有。这些文件都不用 min / max；32、64 位 MinGW 的 check_without_msvc.sh 全过，versionhelpers_sp 几个文件 MinGW 编 0 警告。
- tools/cowkit_test_windows.ps1 加 0.37.0：juce 两个测试程序换成 Vital 那支的数（10、25 个类），其余同 0.23.10。
- 代码别的一行没动。

## 0.36.7（2026-12-09）：inflate 每种块一个函数、switch 分支（Forrest 的修法，Vital 1.0.6.82）
- 查到的：Vital 1.0.6.81 的 trace 在 Windows 上是 `block: header 3, last 1, type 1; ended end of data`——块头读对了，固定码表那一支却一个符号都没读，正好在动态块那 5 + 5 + 4 位读完的地方按"数据读完"结束（像是进了动态块那一支）。CowKit 单独编（不带 Vital 的编译选项）：**Debug 过、Release（/O2）挂**；Linux 上 GCC -O2 加 UBSan、ASan 跑 3,000 轮往返、改坏、截断的数据，没有未定义行为，全部解对——MSVC 19.52 优化器的问题。
- 改（Forrest 12-09 22:50 发来的 cowkit_zipfix_0.36.7，requested by Forrest Cowcat）：不压缩的块、动态码表的块各搬进自己的函数（storedBlock、dynamicBlock），inflateRawTraced 里按块类型 `switch` 分支；trace 里多写进了哪一支（" stored;" / " fixed;" / " dynamic;"）。算法一个字没变。
- 新测试 ZipFileTest::everySingleByteFixed：0–255 每个字节单独、0–9 每个级别压了再解（zlib 给一个字节出的是固定码表的块，正是 0.36.6 在 Windows Release 读空的那种），不对时把 trace 打出来。
- 修没修好要看 Windows：要是还挂，trace 会写出进了哪一支。备用的改法（只在 MSVC 上对这一段 `#pragma optimize("", off)`，Debug 已经证明不优化就对）我留着，没放进这一版。

## 0.36.6（2026-12-09）：inflate 逐步记录（Vital 1.0.6.79）
- Vital 1.0.6.78 在 Windows 上：describeFixedCodes 打出来和 Linux 一字不差（码表、七个 0 位读出 256 都对），固定块照样读不出。坏的只能在 inflateRaw 把它们串起来的那几步。
- 加 ZipFile::inflateRawTraced(data, finished, error, trace)（诊断用，JUCE 没有）：inflateRaw 本身就是它（trace 为空），所以跑的是同一段代码；trace 记下：数据几个字节、固定码表建没建成和最长码、每个块的头三位 / 是不是最后一块 / 类型、每个读出的符号（每块前 24 个）、怎么结束、出来几个字节。测试挂的时候把 "0300"、"4b0400"、"4b0200" 三段的 trace 打出来。
- Linux 上 "0300" 的 trace：`2 bytes; fixed codes built 1/1, longest 9/5; block: header 3, last 1, type 1; [s256] ended finished, last 1, 0 bytes out`。
- 库里 inflate 的算法没变（只多了 trace 不为空时写字的几行）。

## 0.36.5（2026-12-07）：inflate 的固定码表加一个诊断（Vital 1.0.6.75 在 Windows 上：0.36.4 没修好）
- 0.36.4 改了固定码表的建法，Windows 上还是一样（固定块全读不出，"0300" 也是）。这版不再猜：加 ZipFile::describeFixedCodes()（诊断用，JUCE 没有）——照 inflateRaw 建一遍固定码表，报：建成没有、最长码、长度 1..15 各有几个码、前 4 个符号、七个 0 位读出来是什么（应该是结束码 256）。测试在不对时把这一行也打出来。Linux 上是：built 1, longest 9, lengths 256..279 7/7, counts 0 0 0 0 0 0 24 152 112 0 0 0 0 0 0, symbols 256 257 258 259, seven 0 bits: symbol 256。
- 库里 inflate 的算法没变。

## 0.36.4（2026-12-07）：inflate 的固定码表换一种建法（Vital 1.0.6.74 在 Windows 上的诊断）
- 0.36.3 的诊断在 Windows 上打出来：stored 块 "010100feff62" → "b"（对）；固定块只有结束码 "0300" → 没结束；"4b0400"（"a"）、"4b0200"（"b"）→ 空、没结束、没报错。Linux 上这四段全对。也就是 Windows 上**所有固定块**都读到数据尽头也没找到符号——固定码表在那里不对；动态码表（真 .vitalbank）一直对，stored 块也对。固定和动态只差一步：固定的 288 个长度是一个循环里套三层条件算出来的。改成分四段用 std::fill 填（0–143 是 8、144–255 是 9、256–279 是 7、280–287 是 8）。还没在 Windows 上证实，测试照旧在不对时打那四段。
- 测试照旧：ZipFileTest::inflateAsZlib。

## 0.36.3（2026-12-06）：inflate 的固定码表每次现建；WidgetTreeInputQt 的控件树没有外框（Vital 1.0.6.73 在 Windows 上跑出来的）
- ZipFile::inflateRaw：0.36.2 的诊断打出来了——Windows 上 Qt 的 zlib 给 "b" 的数据是 4b0200（和 Linux 一样），qUncompress 读得了，我们解出来是空的、没结束、没报错。真 .vitalbank（动态 Huffman 块）在 Windows 上一直读得对，只有固定 Huffman 块不对，而固定码表是 0.30.0 起放在函数里的 static 里、建一次一直用的。改成每次调用现建（288 + 32 个长度，很便宜），是普通局部变量。没在 Windows 上证实是这个原因：测试在不对时再拿四段手写的数据（stored 块、只有结束码的固定块、"a"、"b"）各解一遍打出来。
- WidgetTreeInputQt：控件树（顶层、不上屏）加 Qt::FramelessWindowHint。Windows 上 Qt 给这个从不显示的顶层也算了标题栏和边框，mapToGlobal 算出的里面和画它的窗口差了那么多（Vital 1.0.6.72、73 的 rhi_window_check）；没有外框时它的位置就是它的里面。只在它是顶层时设。Linux 上原来就没有外框，没变化。

## 0.36.2（2026-12-06）：只改测试——Windows 上挂的三项（Vital 1.0.6.72 在 Windows 上跑出来的）
Forrest 12-06 18:23 发来 1.0.6.72 第 5 步的日志：cowkit_juce_qt_tests 25 个类挂 3 个（0.30.0、0.36.0 的测试第一次在 Windows 上跑）。库的代码一行没改。
- FileFunctionsTest::childParentAndCreateDirectoryAsJuce：期望值写的是 '/'，JUCE 的完整路径在 Windows 上是 '\\'（getFullPathName 是对的）。期望值改用系统的分隔符（QDir::toNativeSeparators）。
- WidgetsTest::lookAndFeelV4：勾选框的宽 = 字宽 + 15 × 1.1 四舍五入 + 14。15 × 1.1 是 16.5 或者多一丝，JUCE 的 roundToInt 是"一半取偶"：MSVC /fp:fast 下 16、GCC 下 17，都是 JUCE 的算法。改成差 1 以内。（Vital 1.0.6.65 定过的规矩：测试里别写死"常量 × float"再取整、别要求浮点完全相等——这条是我漏的。）
- ZipFileTest::inflateAsZlib：Windows 上第一轮（输入 "b"）解出来是空的。Linux 上用 Python 的 zlib 造了 1,250 种压缩法（每个级别、五种策略、三种内存、同步 / 完全刷新）喂给 inflateRaw，全对，所以还没找到原因。这版只让测试在不对时打出 Qt 的 zlib 在 Windows 上给的数据（级别、前 64 字节、qUncompress 读不读得了），下一版照它改。读 zip 的另一项（readsWhatTheBuilderWrote，真的 .vitalbank 那种）在 Windows 上是过的。

## 0.36.1（2026-12-06）：Windows 上编不过的一处、警告三条（Vital 1.0.6.71 在 Windows 上查出来的）
Forrest 12-06 00:18 发来 1.0.6.71 的 Windows 日志（0.35.0、0.36.0 第一次在 Windows 上编）。
- 测试 cowkit_juce/tests/system_stats_test.cpp：`write`（POSIX 的）在 Windows 上没有，MSVC C3861，cowkit_juce_tests 编不过。用它的 writeSignal 和 crash_pipe 只给 Linux / macOS 的崩溃测试用（Windows 上那项本来就 QSKIP），整段放进 `#if !defined(_WIN32)`。
- third_party/rtaudio-6.0.1/RtAudio.cpp 第 77 行：std::wstring_convert / codecvt_utf8_utf16 在 C++17 里过时，MSVC 每个目录报 3 条 C4996（STL4017）。**改了 RtAudio 的这一个函数**（requested by Forrest Cowcat：警告不留，不用宏藏）：Windows 上用 MSVC 建议的 WideCharToMultiByte(CP_UTF8)，wchar_t 在 Windows 上是 UTF-16，结果同原来的 UTF-8；别的系统照 RtAudio 原来那行（GCC / Clang 不报）。函数里注明是 CowKit 改的。RtAudio 的别处没动。
- 查过：MinGW（-Wall -Wextra）只查语法，RtAudio.cpp 0 条。Linux 上单独编 0 警告、10 / 25 / 7 全过。

## 0.36.0（2026-12-05）：声卡设置界面 AudioDeviceSelectorComponent；ComboBox、Label、LookAndFeel_V4；fillCheckerBoard；macOS 窗口拖大小时的约束
Vital 1.0.6.71：独立程序 About 页里选声卡那块（原版 JUCE 的 AudioDeviceSelectorComponent）、皮肤设计器的按钮和棋盘格背景。Forrest 12-05 21:30："1 和2 也搬完"（requested by Forrest Cowcat）。
- **AudioDeviceSelectorComponent**（juce_audio_utils/gui/，在 cowkit_juce_audio_devices 里）：JUCE 6.0.5 的布局和更新规则逐条照写——设备类型框（多于一种时）、类型的设置面板（Output: / Device:、Test、Input:、输出 / 输入声道表、Sample rate:、Audio buffer size:（"N samples (x.x ms)"）、Show / Hide advanced settings...、Control Panel、Reset Device）、MIDI 输入表；选了马上 setAudioDeviceSetup（当成选定的设备）；出错弹框（JUCE 的 AlertWindow → Qt 的 QMessageBox，警告图标，不模态）；跟着管理器的变化消息、每秒一次的 QTimer（JUCE 自己的 TODO：MIDI 设备变了不发消息）；高度跟着内容（JUCE 在 resized 里 setSize）。两个表是 Qt 的 QListWidget，行照 JUCE 画（look-and-feel 的 drawTickBox、行高 0.6 的字、没有项时的灰字），点击照 JUCE 的 ListBox（没选中的行按下时、选中的行松开时；打钩区左边才翻；双击、回车也翻；表变短时不在了的行不再选中、其余照旧——Qt 会把选中挪到旁边，对照查出来的）。
  - 移植专用（requested by Forrest Cowcat，四档字号）：setListTextHeightLimit——两个表自己画的字最高到这个高度（0 是照 JUCE）。
  - NOT PORTED YET：输入电平表（管理器没有电平）、MIDI 输出选择（没有 MIDI 输出）、蓝牙 MIDI 按钮（JUCE 只在 iOS / Android 有）、拖着滚表。
- **ComboBox**（juce_gui_basics/widgets/，Qt 的 QComboBox 上）：JUCE 的项（非零 id、非空字、分隔线）、setSelectedId / setText / getSelectedId / getText / clear 的语义、onChange（异步合并一次、Sync 马上）、上下键挪一项；滚轮不要（JUCE 默认不收，Qt 的会换项）；框照 look-and-feel 画，字在子 Label 里（positionComboBoxText、getComboBoxFont）；框的颜色或 look-and-feel 变了把 ComboBox::textColourId 抄给 Label（JUCE 的 colourChanged）。弹出的是 Qt 的列表，用 look-and-feel 的 PopupMenu 颜色。NOT PORTED YET：可编辑、没选时的提示字、子菜单、禁用 / 打钩的项、Listener、Value。
- **Label**（juce_gui_basics/widgets/）：look-and-feel 画（drawLabel、getLabelFont、getLabelBorderSize；默认 15 高、边 1, 5, 1, 5）；attachToComponent（放进主人的父控件、跟着主人自己的显示与否、在左边时宽 = 字宽 + 边、最多到主人的 x，在上面时高 = 边 + 6 + 字高，主人挪动 / 改大小 / 换父控件 / 字变时跟着）；setText 要通知时马上调 onTextChange。NOT PORTED YET：编辑、Listener、Value、提示。
- **LookAndFeel_V4**（juce_gui_basics/lookandfeel/）：JUCE V4 画 TextButton（背景：饱和度 ×1.3 / 0.9、按下 / 悬停的 contrasting、6 的圆角、ComboBox::outlineColourId 的边；字：V2 的缩进和 drawFittedText）、ToggleButton（框 + 勾 + 字）、ComboBox（3 的圆角、30 宽的箭头区、2 粗的折线箭头）、Label；字体 V4 的（按钮 min(16, 0.6 高)、框 min(16, 0.85 高)、开关 min(15, 0.75 高)）；颜色是 V4 深色方案（这些控件和 ListBox、PopupMenu、TextEditor、BubbleComponent、窗口背景的 ID）。**不当默认 look-and-feel**（CowKit 的默认还是只有颜色的 LookAndFeel，改了会动所有程序的颜色）；Label、ComboBox 在用的 look-and-feel 不画它们时用 forDrawing() 那个 V4（JUCE 的每个 look-and-feel 都画），TextButton、ToggleButton 照旧什么都不画。和 JUCE 不同：勾是 CowKit 自己的形状（JUCE 的 getTickShape 是它自己的路径数据，不抄）；按钮没有"相连的边"。
- 也新：PopupMenu、ListBox、TextEditor 的颜色 ID（misc/ColourIds_qt.h，只有 ID）；ToggleButton 的颜色 ID；**fillCheckerBoard**（JUCE：从区域的角数格子、只画裁剪碰到的、两色相同时一次填）；withMultipliedSaturation；isColourChangeEvent（setColour 改的是控件的动态属性，Qt 发 DynamicPropertyChange，用它认出来 = JUCE 的 colourChanged）；sendLookAndFeelChange 公开；BigInteger::findNextSetBit。
- **setPeerConstrainer**（juce_gui_basics/native/NativeWindowConstrainer_qt.h + _mac.mm，只在 macOS 编；Forrest 23:08："macOS 拉窗口保持宽高比 这版就做出来"，requested by Forrest Cowcat）：JUCE 的 ComponentPeer::setConstrainer 在 macOS 上做的事——拖窗口边时每个大小都交给约束器的 checkBounds（限制是所有屏幕的可用区，哪几条边在动照 JUCE 的算法：窗口左上角不动、跟原来的比），把它说的大小还给系统；拖之前 resizeStart、拖完 resizeEnd，开始时设全屏的最小宽度。Qt 在 macOS 上没有"拖动中的大小"这个口子，所以挂在 Qt 自己的 NSWindow 的 delegate 上：运行时给 Qt 的 delegate 的类做一个子类，加 windowWillResize:toSize:（Qt 自己要是有，先调它），delegate 本身还是 Qt 的、归 Qt 管；拖动的开始 / 结束、窗口关掉用通知收。传 nullptr 或窗口关掉时类换回去。和 JUCE 不同：JUCE 自己的 zoom 不查（这里要是系统在 zoom 时也问 delegate 就也查）；没有 sendModalInputAttemptIfBlocked。Windows 照旧在 Vital 的窗口里接 WM_SIZING，Linux 照旧只给最小大小（同 JUCE）。CMake：苹果上 enable_language(OBJCXX)、链接 AppKit。
  - 这里没有 Mac：tools/mac_constrainer_harness（不进编译）在 Linux 上用 GNUstep 跑同一个 .mm（gnustep_compat.h 只补 GNUstep 0.30 没有的两个通知名、两个 NSWindow 方法）：假的"Qt delegate"（有 / 没有自己的 windowWillResize 两种）× 1,000 个随机窗口和建议的大小，每个比约束器收到的大小、原来的位置、限制、四条边，和还回去的大小（按 JUCE 6.0.5 的 constrainRect 另写一遍算）；开始 / 结束；别的窗口的通知不算；nullptr 和关窗口把类换回去。负对照 6 个（negatives.sh）。
- 测试：cowkit_juce_qt_tests 加 WidgetsTest（Label 挂靠、ComboBox 项和字和通知和键、框的字色、V4 的颜色和字体和宽度、棋盘格、withMultipliedSaturation、isColourChangeEvent）、AudioDeviceSelectorTest（假设备类型：显示什么、选了打开、声道表的打钩、<< none >> 关掉、打不开的设备弹框、类型框、高级设置藏起来）——25 个类；cowkit_juce_tests 的 bigIntegerAsJuce 加 findNextSetBit。
- 和 JUCE 6.0.5 对照（/tmp/d71，不进包）：
  - sel_diff：两边接 adm_diff 那套假设备类型（同一份），随机参数（三分之一是 Vital 的 0, 0, 2, 2、MIDI 输入）和随机操作（选类型 / 输出 / 输入 / 采样率 / 缓冲、点声道表的行（单击、双击、回车）、高级设置、变化消息、设备列表变化、改大小、改行高、外面换类型 / 关 / 重开），每步比所有子控件的种类、位置大小、显示与否、字、项、选中、管理器的设置、错误框：**2,000 个场景 33,952 步 0 不同**（选择 4,220 次、其中类型 1,590；表的点击 767；错误框 149；高级设置 656）。第一次差的是：字宽差 1 像素（JUCE 按名字找 DejaVu 找到别的字形，对照改成两边同一个字体文件）、JUCE 的输入电平表（不移植，不比）、对照程序自己双击的事件次序、表变短时的选中（改了，见上）。
  - pix_diff：V4 画的按钮背景、框和箭头、Label 背景和边、开关的框（不含字和勾）4,000 种，1,655 万像素差 > 8 的 0.13%，最大 35（同以前的圆角矩形）；负对照（颜色暗 10%）44%。
## 0.35.0（2026-12-05）：声卡和 MIDI 输入（AudioDeviceManager 一套，底下用 RtAudio / RtMidi）；KeyPress；SystemStats；getIntValue
Vital 1.0.6.70 的独立程序（standalone）要开声卡、收 MIDI 键盘、用电脑键盘弹音，命令行要读数字，崩溃时要写日志——都是 JUCE 的 juce_audio_devices、juce_audio_utils、KeyPress、SystemStats、String::getIntValue。Qt 没有：Qt Multimedia 不管 MIDI，出声要经过 QIODevice（Qt 的机制进音频线程，和 Vital 的规矩冲突）。Forrest 12-05 选了 RtAudio + RtMidi 做底（requested by Forrest Cowcat），上面照 JUCE 的名字和行为写，照规矩收进来。
- **third_party/rtaudio-6.0.1、rtmidi-6.0.0**（Gary P. Scavone，MIT 式许可：可以随便用、改、发，只"请"把改动寄给作者、不强制）：只放 RtAudio.h/.cpp、RtMidi.h/.cpp、LICENSE、README.md，CowKit 自己的 CMake 编（不用它们的）。驱动照原版独立程序用的：Windows WASAPI 和 DirectSound（原版没开 ASIO）、Windows MIDI；Linux ALSA（找得到 JACK 的头文件就加 JACK）；macOS CoreAudio、CoreMIDI。-Wall -Wextra 下两个文件 0 警告；Windows 上编它们时定义 NOMINMAX（同 CowKit 其余的代码，它们不用 windows.h 的 min / max）。
- **新库 cowkit_juce_audio_devices**（开关 COWKIT_JUCE_AUDIO_DEVICES，单独编时默认开；要 COWKIT_QT）：
  - `AudioIODevice`、`AudioIODeviceCallback`、`AudioIODeviceType`（juce_audio_devices/audio_io/）。`AudioIODeviceType::createRtAudioDeviceTypes()`：这台机器编进去的 RtAudio 驱动，照 JUCE 的顺序和名字（Windows Audio、DirectSound、CoreAudio、ALSA、JACK；JUCE 的三种 WASAPI 这里是一种）。设备照 JUCE 的 ALSA 设备：输出、输入分开列；开了就跑，没交回调时出静音；回调只拿到开着的声道；缓冲大小那 50 档、默认 512；声道名 "channel 1"…；没给采样率时取第一个 ≥ 44100 的。
  - `AudioDeviceManager`：JUCE 6.0.5 的逻辑一步一步照写——设备类型第一次用时扫描；initialise / initialiseWithDefaultDevices / setAudioDeviceSetup / setCurrentAudioDeviceType / closeAudioDevice / restartLastAudioDevice（默认名字、"No such device: "、"Can't open the audio device!…" 原文、默认声道、最佳采样率和缓冲、每种类型上次的设置、换类型时歇 1.5 秒）；"明确选过的设置"（JUCE 存成 XML，这里是同样几个值的结构）在当前设备从列表里消失时拿来重开；音频回调（第一个直接写输出、其余写备用缓冲再加上去、没有回调时静音、测试音最后加）；MIDI 输入按标识开关、按名字的旧函数、给某一个或全部（""）的回调、active sensing 不往下传；照 JUCE 的地方发变化消息。没做（Vital 不用）：XML 读写、MIDI 输出、CPU 负载和 xrun 测量、电平表。
  - `MidiInput`、`MidiDeviceInfo`、`MidiInputCallback`（juce_audio_devices/midi_io/）：RtMidi 的端口；名字和标识都是 RtMidi 的端口名（JUCE 的标识是系统的 id，RtMidi 没有）；消息在 RtMidi 的线程上来、来时打时间戳（Time::getMillisecondCounterHiRes × 0.001，同 JUCE 的 ALSA 输入）；系统独占消息不收（CowKit 的 MidiMessage 放不下）。测试用：环境变量 COWKIT_RTMIDI_API=jack 改读 JACK 的 MIDI 端口（CowKit 自己的）。
  - `AudioSourcePlayer`、`AudioSource`、`AudioSourceChannelInfo`、`AudioAppComponent`（juce_audio_devices/sources/、juce_audio_basics/sources/、juce_audio_utils/gui/）：JUCE 的；AudioAppComponent 的设备管理器是公开成员 `deviceManager`（JUCE 的名字）。
  - `ChangeBroadcaster`、`ChangeListener`（juce_events/broadcasters/）：sendChangeMessage 从哪个线程都行、有监听者才发、之后在 Qt 主线程上调一轮（之前发多少次都只一轮），sendSynchronousChangeMessage、dispatchPendingMessages 照 JUCE；监听者用 0.12.0 的 ListenerList。
- **核心（不要 Qt）**：`Time::getMillisecondCounterHiRes`（juce_core/time/；标准库的 steady clock，就是 JUCE 在各系统上用的那个钟）；`MidiMessageCollector`（juce_audio_devices/midi_io/；JUCE 的：按时间戳放进块里、多于一块时按定点压进去、超过一秒的丢掉）；`MidiMessage` 加时间戳（getTimeStamp / setTimeStamp）和 isActiveSense；`MidiBuffer::findNextSamplePosition`；`AudioBuffer` 加 applyGain、applyGainRamp、getArrayOfWritePointers、不重新分配的 setSize（新大小放得下就不分配——音频线程上用）；`BigInteger`（juce_core/maths/，当一组位用的那几个函数）；`SystemStats`（juce_core/system/：getStackBacktrace、setApplicationCrashHandler，照 JUCE：Windows 用 DbgHelp 和未处理异常，别处 backtrace_symbols 和那六个信号、调完处理函数再 SIGKILL 自己）。
- **cowkit_juce_qt**：`KeyPress`、`KeyListener`（juce_gui_basics/keyboard/KeyPress_qt）——isKeyCurrentlyDown 在 Windows 上照 JUCE 问 GetAsyncKeyState（a-z 换成 A-Z、几个标点换成 OEM 键，其余照数字问——所以 '\'' 问的是虚拟键 0x27，JUCE 就这样）；别处照 JUCE 自己记按下、松开的键（这里从 Qt 程序收到的每个键盘事件记，按 Qt 的键；程序不在前台时全部忘掉）。StringFunctions 加 `getIntValue`、`getFloatValue`：**JUCE 6.0.5 的 getIntValue 其实是 C 库的 atoi**（读 UTF-8 字节：空白、正负号、数字；超过 long 时停在 long 的头上，再截成 int 的低 32 位——所以 Windows 和 Linux 对特别长的数字结果不同）。
- **修了 0.14.0 起的一个不同**：getDoubleValue 前面的空白原来用 Qt 的（也跳过不换行空格等 Unicode 空白），JUCE 只认空格和 9–13；现在照 JUCE（"\u00A05" 读成 0）。是这次和 JUCE 对照 getFloatValue 查出来的。
- 测试：cowkit_juce_tests 加 MidiMessageCollectorTest（含 BigInteger、Time）、SystemStatsTest，AudioBufferTest、MidiBufferTest、MidiMessageTest 加项——10 个类；cowkit_juce_qt_tests 加 KeyPressTest 和（编了这个库时）AudioDeviceManagerTest（假的设备类型：默认设备、错误信息、采样率、回调相加、测试音、变化消息、设备从列表消失、MIDI 分发、AudioSourcePlayer 的增益渐变、AudioAppComponent；再加这台机器上真的 RtAudio 驱动：有声卡就开一次、收几块）——23 个类；StringFunctionsTest 加 getIntValue / getFloatValue。
- 和 JUCE 6.0.5 对照（/tmp/d70，不进包）：
  - adm_diff：两边各接同样的假设备类型（三种以内、各种设备：打不开的、建不出的、开了报错的、采样率表不同的），2,000 个场景随机操作（initialise、setAudioDeviceSetup、换类型、关、重开、加减回调、跑块、测试音、initialiseWithDefaultDevices、设备列表变化），比每一步的返回、设置、当前设备、类型、变化消息次数、设备被调用的顺序、输出的每个采样：0 不同（约 4,700 块、7,900 次打开、13,000 个错误、4,400 次列表变化）。AudioSourcePlayer 2,000 个场景（声源、增益、准备、停止、各种输入输出声道数和空指针）每个输出采样按位比：0 不同。负对照全报出。
  - collector_diff：MidiMessageCollector 两边用同一个假钟（两份源码的时钟调用替换掉），20,000 个场景 396,241 个事件 0 不同；负对照 19,998 不同。**查出 JUCE 6.0.5 的 MidiBuffer::clear(start, n) 的 bug 在这里碰得到**：时间戳比上一块还早的消息位置是负的，收集器丢旧消息时 JUCE 把区间的结束下标当成个数传，删错（CowKit 0.1.0 就照 JUCE 写的说明实现、不照这个 bug）；带这种时间戳的场景 15,575 个不同，全是这个原因。RtMidi 的消息在收到时打时间戳，碰到这种情况要差一个线程切换的时间，很少见。
  - strings_diff：getIntValue / getFloatValue 200 万个随机字符串（空白、正负号、数字、小数点、e、不换行空格、全角数字、0、很长的数字）0 不同；负对照全报出。
- 没做的：MIDI 输出、ASIO、macOS 上 isKeyCurrentlyDown 用的还是"记下来的键"（JUCE 的 mac 版也是记的，没对照过）。

## 0.34.0（2026-12-05）：URL::downloadToFile / DownloadTask；File 的 create、loadFileAsString、readLines；addLines
Vital 1.0.6.69 的检查更新、下载出厂内容用 JUCE 的 URL::downloadToFile（在线程上把网址下到文件里，读的过程中报进度、读完调 finished），读回来的版本文件用 File::readLines。Qt 的 QNetworkReply 是另一套（事件循环、信号、不建文件、状态码另说），照规矩收进来（requested by Forrest Cowcat：JUCE 有、Qt 没有的进 CowKit）。
- **URL_qt.h / .cpp 加 `URL::DownloadTask`**（Listener：finished、progress；getTotalLength、getLengthDownloaded、getTargetLocation、statusCode、isFinished、hadError；删掉时叫线程停、等它结束）**和 `URL::downloadToFile(目标, 附加的请求头, 监听者)`**，照 JUCE 6.0.5 的 FallbackDownloadTask：
  - 先删掉目标、再建一个空的；连（等着连上，跳转照 0.25.0 最多 5 次）；连不上就不给任务，监听者也不调。
  - 读的循环照 JUCE：每次读 32 KB，长度知道时读剩下的那么多；每次读之前报进度；长度知道而没读够算出错，HTTP 的状态码不算出错。
  - finished 在任务的线程上调；任务正在停（被删）的时候不调。
  - 一个任务一个 QThread，线程里自己的 QNetworkAccessManager。
- **FileFunctions_qt 加 `create`**（JUCE 的 File::create：存在算成，先建上一级，建不了带系统的错误信息）、**`loadFileAsString`**（读整个文件，内容照 createStringFromData）、**`readLines`**（按 JUCE 的 addLines 切行）。
- **StringFunctions_qt 加 `addLines`**（JUCE 的 StringArray::addLines：\r\n、\n、\r 都算换行，结尾的换行后面再有一个空行，返回加了几行）。
- 测试：URLTest::downloads（本机的服务器：长度知道 / 不知道、没读够、404、跳转、连不上、中途删掉任务）；FileFunctionsTest::createAndReadLinesAsJuce；StringFunctionsTest::addLinesAsJuce。21 个类照旧。
- 和 JUCE 6.0.5 对照（/tmp/d69，不进包）：下载 906 种情形 0 不同（负对照 18 处不同）；文件函数 612,000 项（root）+ 102,000 项（普通用户）0 不同（负对照 22,406 处不同）。CowKit 自己的负对照：块改成 16 KB、没读够不算出错，都报出。

## 0.33.0（2026-12-05）：TextButton
Vital 1.0.6.66 的 FileSourceOverlay 有一个 JUCE 的 TextButton（"LOAD"）。Qt 的 QPushButton 不是 JUCE 的 Button（状态、点击规矩、听众、look-and-feel 画法都不同），CowKit 的 Button 底下只有 ToggleButton，照规矩收进来（requested by Forrest Cowcat：JUCE 有、Qt 没有的进 CowKit）。
- **Button_qt.h / .cpp 加 `cowkit::juce::TextButton`**，照 JUCE 6.0.5 的 juce_TextButton.cpp：三个构造（无名；名字 = 按钮的字；名字 + 提示）；ColourIds（buttonColourId 0x1000100、buttonOnColourId、textColourOffId、textColourOnId，同 JUCE 的数）；paintButton 先 drawButtonBackground（切换开着用 buttonOnColourId、关着用 buttonColourId 找颜色），再 drawButtonText；changeWidthToFitText（两种）、getBestWidthForHeight 问 look-and-feel 的 getTextButtonWidthToFitText。
- JUCE 把这几个画法放在 Button::LookAndFeelMethods；这里照 ToggleButton 的做法（0.12.0）放在 `TextButton::LookAndFeelMethods`：画文字按钮的 look-and-feel 另外派生它；look-and-feel 不是它时什么都不画、宽度不变（JUCE 的默认画法是 V4 的，不做，同 ToggleButton）。JUCE 的 colourChanged（重画）：CowKit 的 setColour 本来就重画。
- 测试：cowkit_juce_qt_tests 的 ButtonTest 多一项 textButtonAsJuce（构造、字、提示、颜色号、画的顺序和颜色、宽度），21 个类照旧（ButtonTest 15 项）。负对照两个（开 / 关颜色对调、名字不当字）都报出。没有和 JUCE 编在一起的对照：只是照 JUCE 的四个函数一行行写，测试按 JUCE 的源码写期望。

## 0.32.1（2026-12-04）：Windows 上编不过的两处（Vital 1.0.6.63 在 Windows 上查出来的）
0.28 以后的 CowKit 一直没在 Windows 上编过，Forrest 12-04 第一次编（Vital 1.0.6.63，MSVC 19.52）：
- **根目录的 `VERSION` 改名 `VERSION.txt`**：Windows 的文件名不分大小写，CowKit 的根目录在 include 路径里（`#include <cowkit_juce/…>` 要它），MSVC 的标准库 `#include <version>` 找到的是这个文件，每个文件都 `version(1): error C2059`。
- **`windows.h` 前面定义 `NOMINMAX`**（ModifierKeys_qt.cpp、FileFunctions_qt.cpp、ZipFile_qt.cpp、tests/qt/file_functions_test.cpp）：windows.h 的 min / max 宏把 `std::max`、`numeric_limits<>::max()` 弄坏了（ZipFile、FileFunctions 的 C2589、C4003）。Process_qt.cpp、rhiHdr_qt.cpp 原来就有。
- 以后防这两类：Vital 1.0.6.64 的 tools/windows_check.py 在 Linux 上查（include 路径里有没有和标准头文件同名的文件、每个 windows.h 前面有没有 NOMINMAX）。
- 别的没改；测试 8 / 21 / 7 / 5 照旧。

## 0.32.0（2026-12-04）：ComponentBoundsConstrainer、ResizableCornerComponent
Vital 1.0.6.61 的插件窗口（SynthEditor）：大小有最小值、宽高比固定，右下角有个拖着改大小的角；用的是 JUCE 的 ComponentBoundsConstrainer（Vital 自己的 BorderBoundsConstrainer 是它的子类）和 ResizableCornerComponent。Qt 没有"按规矩改边界"的类，也没有能挂约束的拖角（QSizeGrip 只改窗口、不问约束），照规矩收进来（requested by Forrest Cowcat：JUCE 有、Qt 没有的进 CowKit）。
- **新 juce_gui_basics/layout/ComponentBoundsConstrainer_qt.h / .cpp**：`cowkit::juce::ComponentBoundsConstrainer`，JUCE 6.0.5 的全部公开函数：最小 / 最大宽高（setSizeLimits、setMinimumSize 等）、留在屏幕上的量（setMinimumOnscreenAmounts）、宽高比（setFixedAspectRatio）；`checkBounds`（照 JUCE 的 Rectangle 语义算：拉哪条边、哪条不动；宽高比按旧形状决定保宽还是保高；最后按留在屏幕上的量挪）；`setBoundsForComponent`（有父控件按父控件的大小，是窗口时按它所在屏幕的可用区——CowKit 的 getDisplayUserAreaForRect，拿控件中心的 1 × 1；窗口的边框量也算上）；虚函数 `resizeStart`、`resizeEnd`、`applyBoundsToComponent`（默认调 setBounds）。
- **新 juce_gui_basics/layout/ResizableCornerComponent_qt.h / .cpp**：`cowkit::juce::ResizableCornerComponent(要改的控件, 约束)`。点得中的地方照 JUCE 的 hitTest（右下的三角）做成遮罩，大小一变就重算；拖的时候按鼠标在屏幕上移的量算新边界，经过约束；按下调 resizeStart、松开调 resizeEnd；鼠标是斜着的双箭头（Qt::SizeFDiagCursor）。画那几条斜线（LookAndFeel::drawCornerResizer）NOT PORTED YET：Vital 在它上面没有画东西，原版就是 LookAndFeel 的默认样子，以后补。
- 测试：新 ComponentBoundsConstrainerTest（checkBoundsAsJuce、cornerHitTestAsJuce、cornerDragsAsJuce）；四个程序 8 / 21 / 7 / 5，cowkit_juce_qt_tests 225 项。
- 和 JUCE 6.0.5 对照（/tmp/d61，不进包）：随机约束（各种限制、宽高比、留在屏幕上的量）和随机边界、拉哪几条边 400,000 次 checkBounds；拖角的点中测试许多大小的每个像素；合 1,072,400 项，0 不同；反面对照（CowKit 那边多加 1）830,835 项不同。

## 0.31.0（2026-12-03）：getLocalPoint、getLocalArea；套着的"只有子控件点得中"
Vital 1.0.6.59 的 ModulationManager 盖在整个界面上，要把各个滑块、调制按钮（不是它的子控件，在别的分区里）的点和框换算到自己身上：JUCE 的 Component::getLocalPoint(源, 点)、getLocalArea(源, 框)。Qt 的 QWidget::mapFrom 只认自己的上级（不是上级时报警告、给错的结果），照规矩收进来（requested by Forrest Cowcat：JUCE 有、Qt 没有的进 CowKit）。
- `ComponentFunctions_qt.h` 加 `getLocalPoint(目标, 源, 点)`、`getLocalArea(目标, 源, 框)`：同一个控件原样；源是空的当屏幕上的点（目标的 mapFromGlobal），目标是空的换到屏幕上；同一个窗口里经过窗口换算（mapTo 再 mapFrom，整数，不经过屏幕——不在屏幕上的控件树也对）；不同窗口经过屏幕。框只换左上角，大小不变（JUCE 的 getLocalArea 对整数框就是这样：没有缩放、变换时）。
- **修了 0.17.0 起的一个毛病**：setInterceptsMouseClicks(false, true) 的控件套在另一个这样的控件里时，里面那个的子控件移动、显示、藏起来，外面那个的遮罩不跟着变（遮罩只看直接的子控件，子控件自己的遮罩变了不知道）——点得中的地方还是旧的。JUCE 的 hitTest 每次都往下问子控件，不会这样。现在里面的遮罩一变，就让外面的也重算一次，套几层都对。Vital 的 ModulationManager 就是这样套的（它自己和它放拖放目标的那层），1.0.6.59 的测试查出来的。
- 测试：ComponentHierarchyTest 加 localPointAsJuce，clicksOnChildrenOnly 加套两层的；cowkit_juce_qt_tests 220 项，四个程序 8 / 20 / 7 / 5。
- 和 JUCE 6.0.5 对照（/tmp/d59，不进包）：3,000 棵随机控件树（深到 6 层、负坐标、藏着的、Qt 那边一样搭），任两个控件之间的点和框 120,000 对，0 不同；反面对照（CowKit 那边多加 1）12,000 / 12,000 不同。

## 0.30.0（2026-12-03）：读 zip（ZipFile）、Result、File 的四个函数、getCurrentModifiersRealtime
Vital 1.0.6.57 的 SynthPresetSelector（预设栏的菜单）：Import Bank 把 .vitalbank（zip）解到数据文件夹，用的是 JUCE 的 ZipFile（uncompressTo）和 Result、File::createDirectory；按住 Alt 点菜单开另一个菜单，用 ModifierKeys::getCurrentModifiersRealtime（Vital 的电脑键盘 synth_computer_keyboard 也用，两个文件）。Qt 公开的 API 里不读 zip，照规矩收进来（requested by Forrest Cowcat：JUCE 有、Qt 没有的进 CowKit；两个文件以上用的放 CowKit）。
- **ZipFile 能读了**（`ZipFile_qt.h / .cpp`，0.29.0 的 Builder 不变）：`ZipFile(QIODevice&)`、`getNumEntries`、`getEntry`（`ZipEntry`：名字、大小、时间、是不是链接、外部属性）、`uncompressTo`、`uncompressEntry`。照 JUCE 6.0.5：
  - 找结尾记录：从后往前每次 22 字节（每块带着后一块的头 4 个字节）、最多找最后 1 MB；中央目录的偏移差 4 字节的（有的 zip 这样）照 JUCE 拿回来。条目：名字照 JUCE 的 String::fromUTF8；方法不是 0 的都当 deflate；外部属性高 4 位是 0xA 的是链接；时间是 zip 的 DOS 时间按本地时间（JUCE 的 Time 用 mktime，日期不对的照 mktime 进位）。
  - 数据从本地头之后开始（用本地头自己的名字、扩展字段长度）；本地头不对就没有数据；原样存的照抄，deflate 的解开（**inflate 自己写的**：RFC 1951，加上 zlib 1.2.3 拒收的规矩——JUCE 带的是 1.2.3：码长的码要完整、字面 / 长度和距离的码只有最长 1 位时才能不完整、一个码都没有时读 1 位、没有"缺块结尾"的检查；286、287 和距离 30、31 是错；块类型 3、存的块长度对不上、符号太多、重复没有前一个、距离超出已有的都是错）。目录里的大小不限制写出来的：文件解到流结束为止。
  - 坏的 deflate 数据：JUCE 的 GZIPDecompressorInputStream 在 zlib 报错的那次读里什么都不给，JUCE 外面又套着 BufferedInputStream（32 KB；条目写明的大小更小时是那个大小，至少 32 字节），写文件每次读 8192——这里算出 JUCE 这一串读法最后得到多少字节，照截。zlib 填满一次读之后还会接着解下一个符号，所以读刚好到出错的地方也是那次出错（对照查出来的，见 TESTS）。数据截断不是错，解出多少给多少。
  - 链接条目的目标照 JUCE 的 readEntireStreamAsString 读：MemoryOutputStream 的 writeFromInputStream 不超过流写明的长度，deflate 的就是条目写明的大小（写明 0 时不限）——文件用 FileOutputStream，没有这个限制（对照查出来的）。
  - uncompressTo：一个一个解，第一个失败就停。名字空的跳过；Linux / macOS 上名字里的 '\' 换成 '/'；目标是文件夹的 getChildFile(名字)；名字以分隔符结尾的是文件夹，建它。已有的先删（不盖时跳过）；建上一级文件夹；链接条目做成符号链接（createSymbolicLink：已有的不是链接时不成），别的写成新文件（Linux / macOS 0644，再受 umask）；然后设时间（Windows 建立时间，修改、访问时间；Linux / macOS 用 utime，经过链接设到目标上，同 JUCE）。错误信息照 JUCE："Failed to write to target file: …"、"Failed to create target folder: …"、"Failed to create symbolic link: …"，建文件夹失败的照 createDirectory 的。
  - **一处不同，安全修正**：JUCE 6.0.5 名字指到哪里就写到哪里——"../../x"、"/etc/x" 会写到目标文件夹外面（CVE-2021-23520，"Zip Slip"）。JUCE 6.1.6 自己加了两个检查，这里也做了：条目的文件不在目标文件夹里面——"Entry <名字> is outside the target directory"；它的上级文件夹在目标文件夹里经过符号链接——"Parent directory leads through symlink for target file: <路径>"。顺序照 6.1.6。这算 JUCE 的毛病，不进 Vital 给 Matt 的清单（同清单里不算数的 #24）。
  - 内部：`ZipFile::inflateRaw(data, finished, error)` 公开了（测试和对照用）。
- **新 juce_core/misc/Result_qt.h**：`cowkit::juce::Result`——ok、fail（信息空时是 "Unknown Error"）、wasOk、failed、getErrorMessage、==、!=。
- `FileFunctions_qt.h` 加：
  - `getChildFile(folder, name)`：withFileExtension 里 0.20.0 起就有的那个公开出来，加上 JUCE 对绝对名字的处理（parseAbsolutePath）：先去 ".."、合并分隔符，再展开 "~"（家目录）和 "~用户"（getpwnam）；去完不是绝对路径的（".." 把整个都去掉了）从工作文件夹算。一处不同：没有这个用户时，JUCE 留着 "~用户/…" 这个不成路径的名字，QFileInfo 放不下，这里从工作文件夹算（对 isAChildOf 都是"不在下面"）。
  - `getParentDirectory`（到最后一个分隔符；根的上一级是它自己）、`isAChildOf`（往上一级一级比完整路径，Windows、macOS 不分大小写）、`createDirectory`（已经是文件夹就成；先建上一级，在自己就是上一级的路径上失败——"Cannot create parent directory"；Linux / macOS mkdir 0777 再受 umask，Windows CreateDirectory；失败带系统的信息 strerror / FormatMessage）。
- `ModifierKeys_qt.h` 加 `getCurrentModifiersRealtime()`：键问系统（QGuiApplication::queryKeyboardModifiers；JUCE 是 X11 的 XQueryPointer、Windows 的 GetKeyState）；鼠标键 Windows 照 JUCE 用 GetAsyncKeyState，别处是最后一个事件留下的（QGuiApplication::mouseButtons——Qt 问不了 X11、Wayland；JUCE 问 X11）。
- 测试：ZipFileTest 加 inflateAsZlib、readsWhatTheBuilderWrote、zipSlipRefused；FileFunctionsTest 加 childParentAndCreateDirectoryAsJuce；ListenerListTest 的 modifierKeys 加 getCurrentModifiersRealtime。类数不变，四个程序 8 / 20 / 7 / 5。
- 和 JUCE 6.0.5 对照（/tmp/d57，不进包）：读 zip、inflate、File 四个函数三个程序，见 TESTS。对照查出、改了的：链接目标的长度限制；出错刚好在读的边上；"~" 要在去 ".." 之后展开；整个被 ".." 去掉的绝对名字从工作文件夹算；"~用户" 要查 getpwnam。

## 0.29.0（2026-12-03）：ZipFile::Builder
Vital 1.0.6.56 的 BankExporter 把选的预设、波表、LFO、采样打成一个 .vitalbank（zip），用的是 JUCE 的 ZipFile::Builder。Qt 公开的 API 里不写 zip（QZipWriter 是私有的），照规矩收进来（requested by Forrest Cowcat：JUCE 有、Qt 没有的进 CowKit）。
- **新 juce_core/zip/ZipFile_qt.h / .cpp**：`cowkit::juce::ZipFile::Builder`，只做 Vital 用的 addFile、writeToStream（写进任何打开的 QIODevice）；读 zip（JUCE 的 ZipFile 本身）NOT PORTED YET。照 JUCE 6.0.5，逐字节一样：
  - 每个条目：本地头（签名、版本 10、标志 0x0800 = 名字是 UTF-8、方法 8 或 0、时间日期、CRC-32、两个大小、名字的 UTF-8 长度、没有扩展字段）、名字、数据；然后中央目录（版本 0x0014，链接 0x0314；外部属性 0，链接 0xA1ED0000；本地头离开始写的地方的偏移）和结尾记录。小端。
  - 数据：级别 > 0 是 zlib 的 raw deflate（Qt 的 qCompress 去掉 zlib 的头和 Adler-32；没有数据时是空的最后一块 03 00），级别 > 9 是 zlib 的默认（6，JUCE 的 GZIPCompressorOutputStream 这样）；≤ 0 原样存。
  - 时间日期：文件的修改时间、本地时间，照 JUCE 的打包法——秒 + 分 << 5 + 时 << 11（JUCE 没把秒除以 2，zip 格式本来要除；秒数过 31 会进到分的位里——照留，字节才和 JUCE 的一样），日 + 月 << 5 + (年 − 1980) << 9，各截成 16 位。
  - 符号链接（目标存在的）：存链接自己写的目标路径（QFileInfo::readSymLink，分隔符换成 '/'），不压缩；JUCE 的大小和 CRC-32 按字符数算、不按 UTF-8 字节（ASCII 路径一样）——照留。断了的链接照 JUCE 当文件读，打不开，写到这里停。
  - 条目整个先在内存里做好再写（JUCE 的 MemoryOutputStream）；打不开的文件让 writeToStream 停下、返回 false，之前写的留在目标里。写目标不查结果（JUCE 也不查）。
- `ZipFile::crc32(crc, data, size)`：zlib 的 CRC-32（zip 用的）。
- 测试：新 ZipFileTest（entriesAsJuce、crcAsZlib、linksAndFailures）：用自己的读法解开中央目录、和本地头比，deflate 的数据套上 zlib 头和 Adler-32 用 qUncompress 解回来比；cowkit_juce_qt_tests 20 个类，四个程序 8 / 20 / 7 / 5。
- 和 JUCE 6.0.5 对照（/tmp/d56，不进包）：随机场景（0–6 个条目；文件 0 字节到 300 KB、随机 / 好压 / 有规律的内容；1985–2099 年的任意秒；中文、带变音符的名字；相对 / 绝对的链接；级别 9、0、1、5、−1、12；偶尔最后一个文件不存在），JUCE 和 CowKit 各写一个 zip、比字节：2,000 个 zip（5,080 个条目、508 个链接、373 MB 数据）0 不同；另外 400 个在 UTC、上海、洛杉矶、纽约四个时区各跑一遍，0 不同。反面对照（CowKit 那边第一个条目用级别 6、时间晚一秒）400 个里 332 个不同。第一次跑 27 个不同：级别 12 我照 9 算了，JUCE 是 zlib 的默认 6——改了。JUCE 带的 zlib 是 1.2.3，这台机器 Qt 用的是 1.3，压出来的字节一样。
- 对照顺带查出 JUCE 的 FileOutputStream 遇到已有的文件是接在后面写（JUCE 的文档也这么说）：同一个名字导出两次，文件是两个 zip 接起来，JUCE 自己的 ZipFile 读它只认出一个没名字的条目、解出来什么都没有。这是用的人（Vital）的事，Builder 不管；Vital 1.0.6.56 修了（它的清单 27）。

## 0.28.0（2026-12-03）：File::moveFileTo、getCreationTime、createLegalFileName、appendText、replaceWithText；Component::setBounds
Vital 1.0.6.54（SaveSection）和 1.0.6.55（预设浏览器）要的 JUCE File 函数。Qt 的 QFile::rename 不盖已有的文件；QFileInfo::birthTime 在 Linux 上要文件系统支持，JUCE 的"建立时间"在 Linux 上其实是 st_ctime（整秒）；Qt 没有 createLegalFileName；写文本 Vital 的 load_save.cpp 自己写了一份（QSaveFile），SaveSection 也要用，照规矩收进来（requested by Forrest Cowcat：JUCE 有、Qt 没有的进 CowKit；两个文件以上用的放 CowKit）。
- `moveFileTo(source, target)`：照 JUCE 6.0.5——两个完整路径一样直接 true；源要存在；先删目标（deleteFile；Windows、macOS 上两个只差大小写时不删，这样只改大小写的改名才行）；然后 Windows MoveFile，Linux / macOS rename，rename 不成（不同的盘）且源能写时照 copyFileTo 的办法复制、删源（源删不掉就把复制的删掉）。
- `getCreationTime(file)`：毫秒（JUCE 的 Time），读不到是 0。Windows：GetFileTime 的建立时间；macOS：出生时间；Linux：st_ctime（最后一次状态改变），整秒——JUCE 就是这样取的。
- `createLegalFileName(name)`：去掉 " # @ , ; : < > * ^ | ? \ /；超过 128 个字符时截断，最后一个点在倒数 12 个字符以内就保留扩展名。长度照 JUCE 按整字符数（UTF-32），不按 QString 的 UTF-16 单元。
- `appendText(file, text)`、`replaceWithText(file, text)`：JUCE 的默认（UTF-8、不写 BOM、"\n" 写成 "\r\n"，已有的 "\r\n" 不变）。appendText 加在后面（新文件 Linux / macOS 0644）。replaceWithText 先写同文件夹里的隐藏临时文件（".名字_temp<随机十六进制>.扩展名"），再换到目标的位置（Linux / macOS rename，目标的权限变成新文件的；Windows ReplaceFile，留着目标的属性），最多试五次、隔 100 毫秒；文件夹不存在等写不成时 false，临时文件不留。和 JUCE 不同的一处：JUCE 带缓冲的流写失败不报，这里报 false。
- copyFileTo 里的复制部分拆成内部的 copyInternal（JUCE 的结构），moveFileTo 也用；行为不变（0.27.0 的对照重跑见 TESTS）。
- **`ComponentFunctions_qt.h` 加 `setBounds(QWidget*, QRect)`**——JUCE 的 Component::setBounds：setGeometry，变了的位置 / 大小当场发 Move / Resize 事件（先挪后改大小，同 JUCE 的 moved、resized），**藏着的控件也当场发**——Qt 给藏着的控件把这两个事件留到显示时才发，JUCE 是马上调。Vital 1.0.6.54 的 SaveSection 在自己还藏着时给文字框定位置、然后设字体，文字框的 resized 要设它自己的字体（一半高）：JUCE 里 resized 在前、SaveSection 的字体在后；Qt 留到显示时，resized 的字体就盖在后面了。负的宽高当 0（JUCE 这样；Qt 的 setGeometry 对已经建好的控件不管）。Qt 还没建出来的控件 setGeometry 时把两个"待发"都标上，这次没变的那个标记去掉（之前就待发的留着）。
- 测试：FileFunctionsTest 加 moveFileToAsJuce、creationTimeAsJuce、legalFileNameAsJuce、textFilesAsJuce；ComponentHierarchyTest 加 setBoundsAtOnce（类数不变，四个程序 8 / 19 / 7 / 5）；root 和 nobody 都跑过。
- 和 JUCE 6.0.5 对照（/tmp/d54，不进包）：移动 6,000 个随机场景（18 种源 / 目标，含只差大小写的、链接、断链接、只读文件夹、不存在的文件夹、文件夹本身）比回答和磁盘上每个条目；建立时间 19 种路径 × 40 遍（中间改几次状态，隔 1.1 秒）；合法文件名 30 万个随机名字（含要去掉的字符、点、超长、中文、BMP 以外的字）；写文本 4,000 个场景（新的、已有的、只读、文件夹、不存在的文件夹、链接、断链接，"\n" "\r\n" "\r" 和多字节字混着）。root、普通用户各 320,760 项，0 不同。反面对照（Qt 的 rename、metadataChangeTime、只截不去字符、QFile 直接写）：root 149,526 项、普通用户 149,478 项不同，每一节都报出。
- setBounds 和 JUCE 6.0.5 对照（/tmp/d54b，在 /tmp/d51 那个上改的，不进包，要 xvfb）：300 个种子 × 61 步——父控件、自己随机藏 / 显示，随机 setBounds（含负宽、0 宽高、位置或大小不变），每步比边界、resized 次数、moved 次数：18,300 项 0 不同；反面对照（直接 setGeometry）17,025 项不同。第一次跑 5,097 项不同：显示着的控件宽变成 0 时 Qt 自己多发一个位置没变的 Move（直接 setGeometry 也这样，0.26.0 的对照只数 resized 没看到）；JUCE 只在位置变了才调 moved，对照改成只数位置真变了的 Move。Vital 里没有控件用 Move 事件。

## 0.27.0（2026-12-03）：File::copyFileTo、File::hasWriteAccess
Vital 1.0.6.53 搬 MasterControlsInterface：DisplaySettings 换皮肤时把选的 .vitalskin 复制成默认皮肤（copyFileTo，旧的要盖掉）、选 Default 时先看默认皮肤能不能写再删（hasWriteAccess）。Qt 的 QFile::copy 不盖已经有的文件、也不删目标；QFileInfo::isWritable 对不存在的文件说 false（JUCE 问它的文件夹），照规矩收进来。
- `FileFunctions_qt.h` 加 `copyFileTo(source, target)`：
  - 照 JUCE 6.0.5：两个是同一个文件（isSameFile）直接 true；不然源要存在（Linux access F_OK，Windows GetFileAttributes），先 deleteFile(目标)（不存在算删了，文件夹只删空的），然后复制。
  - Windows：CopyFileW（属性、时间跟着复制）。Linux：照 JUCE 的 copyInternal——打开源（打不开就当读到 0 字节），再删一次目标，新建目标 O_RDWR | O_CREAT 0644（再受 umask），每次读 8192 字节写进去，读到的字节和 stat 的大小一样才算成，不然把新文件删掉、false。源是文件夹时：目标被删、什么都没复制、false（和 JUCE 一样）。
  - 和 JUCE 不同的一处（写明了）：JUCE 不看写的结果（磁盘满时复制出短文件还说成功）；这里写失败就算失败，短文件删掉。
  - macOS：JUCE 用 NSFileManager（文件夹也整个复制），NOT PORTED YET，照 Linux 做。
- 加 `hasWriteAccess(file)`：照 JUCE。Windows：路径空 true；不存在、是文件夹、没有只读属性都 true。Linux / macOS：存在的看 access W_OK（Linux 上 root 一律 true，JUCE 的 hasEffectiveRootFilePermissions）；不存在的问它的上一级文件夹（一直往上问到存在的）；路径空 false。
- 测试：FileFunctionsTest 加 copyFileToAsJuce、hasWriteAccessAsJuce（类数不变，cowkit_juce_qt_tests 还是 19 个类）。
- CMakeLists.txt 的 `project(cowkit VERSION …)` 从 0.25.0 起一直写着 0.24.0（我改版本号时漏了），改成 0.27.0。没有地方读它（VERSION 文件是对的），编出来不受影响。
- 和 JUCE 6.0.5 对照（/tmp/d53，不进包）：同一个随机场景做两份，JUCE 在一份里、CowKit 在另一份里，比回答和磁盘上剩下的（每个条目的种类、权限、字节）；复制 6,000 个场景（源 / 目标从 18 种里挑：普通文件、大文件、空文件、不存在、空文件夹、有东西的文件夹、指向文件 / 文件夹的链接、断链接、只读文件、只读文件夹里的、不存在的文件夹里的、"src/../dst" 这样的写法、读不了的文件），能不能写 19 种路径 × 50 遍。root 和普通用户各跑一遍：25,900 项 0 不同。反面对照（换成 QFile::copy、QFileInfo::isWritable）：root 2,757 项、普通用户 2,568 项不同。

## 0.26.0（2026-12-02）：控件刚建出来时边界是空的（startWithEmptyBounds）
Vital 1.0.6.51 搬 OscillatorAdvancedSection 时查出来：原版 OscillatorUnison 的 SPECTRAL UNISON 按钮建了、放进分区，却从来没给它边界（原版的怪处）。JUCE 的 Component 一开始边界是 (0, 0, 0, 0)，所以原版里它看不见、点不到；Qt 的控件没有父控件时一开始是 640 × 480（有父控件时 100 × 30），放进父控件以后还是那么大，移植版里这个按钮就盖在整个齐奏分区上、把点击都拿走了。Vital 1.0.6.35 只给 OpenGlComponent 改过一次，这次照规矩收进 CowKit，所有代表 JUCE Component 的控件都用（requested by Forrest Cowcat：JUCE 有、Qt 没有的进 CowKit）。
- `ComponentFunctions_qt.h` 加 `startWithEmptyBounds(QWidget*)`：边界设成 (0, 0, 0, 0)，再去掉 Qt 因此挂着的改大小 / 移动事件（不然控件第一次显示时 Qt 会补发一个，JUCE 不会调 resized）。WA_Resized 留着（setGeometry 设上的）：没有它的子控件第一次显示时 Qt 会按 sizeHint 调大小（adjustSize，有子控件的就变成子控件那么大），JUCE 从来不会——第一版把它也去掉了，Vital 的 IncrementerButtons 测试挂了才查出来。之后 setGeometry 照常：大小变了才有改大小事件，和 JUCE 的 resized 一样。
- Button、Slider、ScrollBar、Viewport（和它的内容框）建出来就调它。CallOutBox 自己在构造里定位置，不变。
- 测试：ComponentHierarchyTest 加 emptyBoundsWhenMade（六种控件——普通控件、有子控件的普通控件、Button、Slider、Viewport、ScrollBar——建出来是空的、放进显示着的父控件再画一遍没有改大小事件、之后给边界各一次、只挪不算；普通 QWidget 当反面：640 × 480、显示时有一次）。
- 和 JUCE 6.0.5 对照（/tmp/d51，不进包）：Component / 有一个子控件的 Component / TextButton / Slider / ScrollBar / Viewport 对 CowKit 的普通控件（调 startWithEmptyBounds）/ 有子控件的普通控件 / Button / Slider / ScrollBar / Viewport，200 个随机种子 × 每种 52 步（建出来、放进父控件显示再画、50 次随机 setBounds，含 0 宽 0 高、只挪），比边界和 resized 次数：62,400 项 0 不同。滚动条只比边界：它的范围放得下时自己藏起来（照 JUCE），藏着的控件 Qt 要等显示才发改大小事件，JUCE 马上调——这是 Qt 一向的不同，和这次无关，写在测试里。反面对照（普通控件不调、按钮建出来设成 100 × 30）：31,200 项不同。

## 0.25.0（2026-12-02）：URL、loadFromHexString、createStringFromData、fromUTF8
Vital 1.0.6.49 的 OscillatorSection 有"文字变波表"（TTWT）：把输入的文字拼进一个网址、用 JUCE 的 URL::readEntireTextStream 去读、读回来的 JSON 里有一段十六进制的音频，用 MemoryBlock::loadFromHexString 变成字节。Qt 有 QUrl、QNetworkAccessManager、QByteArray::fromHex，但做法都和 JUCE 不一样（下面每条写了哪里不一样），照规矩收进来。

- **新 juce_core/network/URL_qt.h / .cpp**：`cowkit::juce::URL`。照 JUCE 6.0.5 的 juce_URL.cpp：
  - 构造：文字原样留着，"?" 后面的参数拆成名字和值（removeEscapeChars 解开）；JUCE 的毛病照留：没有 "=" 的参数后面跟着有 "=" 的（"?a&b=c"）时，前一个丢掉。
  - toString（带不带参数：参数用 addEscapeChars (…, true) 重新拼）、getScheme、isLocalFile、withNewSubPath、getParameterNames / Values。
  - addEscapeChars（UTF-8 字节，ASCII 字母数字和合法字符以外的写成大写 %XX；参数、带圆括号时就是 QUrl::toPercentEncoding (text, "()")）、removeEscapeChars（"+" 变空格，%XX 变字节，按 JUCE 的读法读回 UTF-8）。
  - **readEntireTextStream()**：GET toString (true)，等它读完（JUCE 是卡住调用的线程；这里请求在自己的线程、自己的事件循环里跑，调用的线程等着，期间调用方什么都不跑——不是 QEventLoop 那种期间还处理别的事件）；不管状态码，内容照 createStringFromData 变成文字；读不到（连不上、没这个主机、30 秒没回音、Qt 读不了的网址）是空字符串。跳转照 JUCE（Linux 那份）：最多 5 次；不是绝对网址的 Location，"/" 开头的用 withNewSubPath（原网址的参数接在后面——JUCE 的做法），别的接在原网址 + "/" 后面；和原网址一样的不跟；第 6 次的 3xx 就读它自己的内容。
  - 和 JUCE 不同、写明了的：JUCE 的 Linux 代码只读 http（https 什么都读不到），这里 https 也读（同 JUCE 在 Windows / Mac）；网址里不该有的字符（空格、"{"、非 ASCII）这里 %-编码了发出去，JUCE 原样发；请求头是 Qt 的（User-Agent 不同）；代理用 Qt 的（JUCE Linux 看 http_proxy）；file: 网址不读（JUCE 读那个文件），给空字符串；POST（readEntireTextStream (true)）没做；204、304 的回答 Qt 不读内容（HTTP 说它们没有），JUCE Linux 服务器硬发了就读；服务器回答完马上关连接时 Qt 偶尔把 GET 再发一次（JUCE 不会），读到的一样。
  - getScheme 判断字母数字：JUCE 问 C 库（iswalnum），ASCII 以外的字算不算字母看系统；这里用 Qt 的。
- **新 juce_core/memory/MemoryBlockFunctions_qt.h / .cpp**：`loadFromHexString`——JUCE MemoryBlock::loadFromHexString：从头一个字一个字读，两个"数字"一个字节；0-9、**所有字母** a-z / A-Z 都算（g = 16 … z = 35，值会冲进高半个字节，字节留低 8 位）；别的跳过；最后剩半个字节丢掉；遇到 NUL 停。Qt 的 fromHex 从后往前读（剩下的半个字节变成第一个字节的低半）、只认 a-f。
- **StringFunctions**：
  - `createStringFromData`——JUCE String::createStringFromData（readEntireStreamAsString 用的）：一个字节就是那个字符（0-255）；UTF-16 的 BOM（两种字节序）→ 后面的 16 位单元（单出来的最后一个字节丢掉）；UTF-8 的 BOM 跳过；JUCE 认为是 UTF-8 的照 JUCE 的读法读（超长形式、编码的代理项它也收）；别的按 Windows-1252（JUCE 的表：五个没用的字节变 U+0007）。NUL 字节（或 0 单元）到那为止。
  - `fromUTF8`——JUCE String::fromUTF8：不先检查，照 JUCE 的读法读（缺了后续字节的就是现有的值）；0 字节为止。
  - JUCE 的 String 从 UTF-8 来时是原样存字节的，所以超长形式读出来的 0 是一个字符，后面接着读（不像我一开始以为的到那为止——对照程序第一次跑出来的，改了）；JUCE 读得出 U+10FFFF 以上的值（不检查的字节），QString 装不下，给 U+FFFD。
  - 写明了的不同：JUCE 把它读到的单元当字符留着，所以 UTF-16 来的一对代理项（或 UTF-8 来的两个代理项）在 JUCE 里是两个字符；QString 里是一样的两个单元，Qt 读成一个字符。文字一样，写出去时不同（toUtf8 写一个字符，JUCE 写两个代理项）。
- CMake：cowkit_juce_qt 要 Qt 6 Network（私有链接）；cowkit_juce_qt_tests 也链 Network（测试里的小服务器）。
- 测试：新 MemoryBlockFunctionsTest（5 项）、URLTest（7 项，自己线程里的小 HTTP 服务器）；StringFunctionsTest 加 createStringFromDataAsJuce、fromUTF8AsJuce。cowkit_juce_qt_tests 19 个类。

## 0.24.0（2026-12-02）：FileDragAndDropTarget；CallOutBox 模态时的拖放
Vital 1.0.6.48 的 Wavetable3d（以后还有 SampleViewer、波表编辑器的两个）收从外面拖进来的音频文件，用的是 JUCE 的 FileDragAndDropTarget。Qt 只有拖放事件，JUCE 的那套叫法和顺序（进入时紧跟一次移动、放下前再一次移动、放下是异步的、放下后没有离开）要每个控件各写一遍，照规矩收进来。

- **新 juce_gui_basics/mouse/FileDragAndDropTarget_qt.h / .cpp**：`cowkit::juce::FileDragAndDropTarget`。JUCE 的五个函数（isInterestedInFileDrag、fileDragEnter / Move / Exit 默认什么都不做、filesDropped），加 `handleFileDragEvent(控件, 事件)`：控件派生它、setAcceptDrops(true)，在 event() 里先交给它。
  - DragEnter：从 mime 数据取本地文件（系统写法的完整路径，QDir::toNativeSeparators；不是本地文件的网址不算；一个本地文件都没有就不是文件拖放，不接——JUCE 交给 TextDragAndDropTarget，CowKit 没有）；isInterestedInFileDrag 说不要就 ignore，之后的移动也不接；要就 accept（复制动作，JUCE 的窗口这样回），然后 fileDragEnter、紧跟着同一位置的 fileDragMove（JUCE 的 handleDragMove 在同一个窗口事件里两个都调）。
  - DragMove：fileDragMove。DragLeave：fileDragExit（文件是进入时记下的；Qt 的离开事件不带数据）。
  - Drop：先 fileDragMove（JUCE 的 handleDragDrop 先走一遍 handleDragMove），然后排队调 filesDropped（JUCE 用 MessageManager::callAsync），控件到那时删了就不调；放下后没有 fileDragExit。
  - 位置是控件自己的整数坐标（QPointF::toPoint）。
- **CallOutBox 模态时的拖放**（照 JUCE 的 ComponentPeer）：0.23.0 把拖放事件在模态时一律挡掉；JUCE 的 handleDragMove 不看模态，进入、移动、离开照给；只有 handleDragDrop 看：箱子后面的东西上放下算一次输入尝试（inputAttemptWhenModal，同按下），箱子还模态就吃掉（不交出去），不然交给原来的目标。现在照这样。（Qt 只把放下交给拖进过的控件；交给控件时 Qt 自己决定拖放源看到的"接了没有"。）
- 已知、没跟：JUCE 6.0.5 的 handleDragDrop 只在有目标时才忘掉"鼠标下面的控件"，所以一次没人要的放下以后，下一次拖放从同一个控件上开始时 JUCE 认不出，要等鼠标挪到别的控件上（JUCE 自己的毛病）。Qt 的窗口不留这个，CowKit 也就不照它。对照程序里 --juce-as-is 能看到这些情况（2 万次里 403 次）。
- 已知、没改：嵌套的目标（目标里面还有目标）时 Qt 和 JUCE 找目标的办法有一点不同（JUCE 先要外层已经是目标的，Qt 先问里层）。Vital 的四个目标都不嵌套。
- 测试：新 FileDragAndDropTargetTest（4 项），CallOutBoxTest 加 dropWhileModal（12 项）。cowkit_juce_qt_tests 17 个类。
## 0.23.10（2026-12-09）：xpthunk 补 PdhAddEnglishCounterW——Consed 的 XP 版开了 RHI 以后会导入它
not_cowkit 0.2.8 把 QRhi 的 Direct3D 9 后端做完了（Win10 上 D1–D7 全过），Consed 29.2.5.73 的 XP 版不再强制关 RHI。RHI 那部分代码一编进来，多了一个 XP 没有的导入：性能显示读 GPU 占用用的 **pdh.dll 的 PdhAddEnglishCounterW**（Vista 才有；XP 的 pdh.dll 只有 PdhAddCounterW）。72 的 XP 版没编 RHI，所以之前没查出来。这是看 Consed 源码查到的，**不是**从 73 的 imports.txt 量出来的（73 还没在 Windows 上编过）。
- **新文件 `src/xpthunk_pdh.cpp`**：后备是用同一个路径调 XP 的 PdhAddCounterW（按名字找，不加导入）。英文 XP 上完全对；别的语言的 XP 上英文名字找不到，失败得跟 Windows 遇到不存在的计数器一样，`*phCounter` 清零。Consed 要的是 "GPU Engine" 计数器，Win10 1709 才有，XP 上怎么都是"没有"，性能显示不显示 GPU 占用，程序照常。参数用 void* / LONG 写，不需要 pdh.h。
- MSVC 形式 145 个函数（gen_slots.py 重新生成）。CMake 列表加 `xpthunk_pdh.cpp`（Makefile、build_msvc.bat、check_without_msvc.sh 都用 src/*.cpp）。qt612_needs.txt 不变（这个是 Consed 自己的代码要的，不是 Qt 的）。
- **测试**（`test/xpthunk_qt6_test_win8.cpp`，两遍）：PdhOpenQueryW 等按名字找（测试程序不导入 pdh.dll，不需要 pdh.lib）。系统自己那遍：英文路径 `\Processor(_Total)\% Processor Time` 要成功；本机语言的路径只打印；不存在的对象要报错。后备那遍：用 PdhLookupPerfNameByIndexW（238 Processor、6 % Processor Time）拼出本机语言的路径，要成功（证明转给 PdhAddCounterW 是通的，中文 Windows 上也测得了）；英文路径只打印（只有英文 Windows 才成功）；不存在的对象要报错且计数器为 NULL；不给计数器指针要得 PDH_INVALID_ARGUMENT。
- tools/cowkit_test_windows.ps1 加 0.23.10（和 0.23.9 一样）。

## 0.23.9（2026-12-05）：只改两个测试——Win10 自己的 GetLocaleInfoEx 认 xx-NOPE；入口测试里藏着的 C4996 警告
Forrest 2026-12-05 19:23 发来 0.23.8 x86 的 build_msvc.bat 结果：五次过，**xpthunk_qt6_test（Windows 自己的函数那遍）1 FAILED**；build.log 里 1 个警告。xpthunk 本身（src/）一行没改，编进 Consed 的东西和 0.23.8 完全一样。
- **`test/xpthunk_qt6_test_win8.cpp`**：失败的是 `GetLocaleInfoEx xx-NOPE -> 8, error 0 (want 0, 87)`。Windows 10 自己的 GetLocaleInfoEx 接受任何格式合法的 BCP-47 标签（NOPE 四个字母，当成文字代码），返回成功；我写测试时按 Vista / 7 的行为预期了"0 + 87"，错的是测试。现在只在后备那遍要求"0 + 87"（XP / Vista 不认识的名字就是这样，cowkit 的后备那遍本来就过了），Windows 自己那遍只打印。
- **`cowkit_win32/tests/versionhelpers_sp_entry_test.cpp`**：build.log 里的 `warning C4996: 'GetVersionExW': was declared deprecated`。0.23.6 用 `#pragma warning( suppress : 4996 )` 想压掉它——这本身就违反"不藏警告"，而且没压住（suppress 管下一行，中间隔了一行 `#endif`）。现在去掉 pragma，按名字从 kernel32 找 GetVersionExW 再调用（同一个函数，只是不用 SDK 标了弃用的那个声明）。这里本来就是故意要看"可能被兼容模式骗过的"版本号，只打印、不参与检查；真正的检查一直用 RtlGetVersion。
- tools/cowkit_test_windows.ps1 加 0.23.9（和 0.23.8 一样）。

## 0.23.8（2026-12-05）：xpthunk 补 16 个——真的静态 XP 版导入了它们（bcrypt / ncrypt 14 个、GetLocaleInfoEx、CreateSymbolicLinkW）
Forrest 2026-12-05 编出了 x86 静态 Qt 6.12.0（G:\Qt\6.12.0\msvc_x86_static，0 失败）和 Consed 29.2.5.71 的 XP 版（CONFIG+=winxp：子系统 5.01，入口 _cowkitServicePackMainEntry，1 个警告），x86 的 build_msvc.bat 六次全过（0.23.7 的 CreateFile2 / CopyFile2 测试第一次在 32 位上跑，两遍都过）。XP 版的 `dumpbin /imports`：27 个 DLL、597 个导入，对 YY-Thunks 的 XP SP3（5.1.2600）表，缺 16 个，**这样的 exe 在 XP 上起不来**：
- **bcrypt.dll（9 个）和 ncrypt.dll（5 个）**：CNG，Vista 才有，XP 上**整个 DLL 都没有**。是 QtNetwork 的 Schannel TLS 后端（密钥、证书、对称加密）。Vista x64 有它们，所以 Vista 版查不出来。后备（新文件 `src/xpthunk_cng.cpp`）：一律"不支持"——BCrypt* 返回 STATUS_NOT_SUPPORTED，NCrypt* 返回 NTE_NOT_SUPPORTED，输出的句柄 / 指针清零；BCryptFreeBuffer 什么都不做，NCryptFreeObject 返回 NTE_INVALID_HANDLE。所以 XP 上带客户端密钥的 TLS、Qt 自己的密钥加密用不了；普通网络和程序其他部分照常（XP 的 Schannel 本身在 secur32.dll 里，XP 有）。参数用 void* / ULONG 写，不需要 bcrypt.h / ncrypt.h。
- **GetLocaleInfoEx**（Vista）：后备是 GetLocaleInfoW 加上名字对应的 LCID（和 LocaleNameToLCID 共用一个查找函数）；LOCALE_SNAME 用 ISO 语言 + 国家拼出来，和 GetUserDefaultLocaleName 一样；XP 不认识的名字返回 ERROR_INVALID_PARAMETER，跟 Windows 一样。
- **CreateSymbolicLinkW**（Vista）：XP 的 NTFS 没有符号链接（只有给文件夹用的 junction，另一套做法），后备返回 FALSE + ERROR_NOT_SUPPORTED。
- MSVC 形式现在 144 个函数（gen_slots.py 重新生成）；qt612_needs.txt 加这 16 个（119 个）。CMake 加 `xpthunk_cng.cpp`（Makefile、build_msvc.bat、check_without_msvc.sh 都用 src/*.cpp，自动带上）。
- **测试**（`test/xpthunk_qt6_test_win8.cpp`）：两遍都测——GetLocaleInfoEx：en-US 的 LOCALE_SNAME 是 "en-US"，英文语言名是 "English"，de-DE 的长度查询是 6，用户默认的有值，xx-NOPE 得 0 + 错误 87。系统自己的那遍：AES 算法提供者、软件密钥存储提供者都能打开；BCryptEnumContextFunctions 只打印。后备那遍：BCryptOpenAlgorithmProvider / NCryptOpenStorageProvider / BCryptEnumContextFunctions / BCryptGenerateSymmetricKey / BCryptEncrypt 都得"不支持"，输出清零；NCryptFreeObject 得 NTE_INVALID_HANDLE；CreateSymbolicLinkW 得 FALSE + 50，什么都没建（系统自己的那个要特权，只打印）。

## 0.23.7（2026-12-03）：xpthunk 补四个——真的静态 Consed 导入了它们（CreateFile2、CopyFile2、D3D12CreateDevice、D3D12GetDebugInterface）
Forrest 2026-12-03 02:38 编出了 Consed 29.2.5.70 的 Vista 版（静态 Qt 6.12.0 x64 + VS 2026 /MT，0 警告），在 Win10 上读完了 454 项目，发来 `dumpbin /imports`。28 个 DLL、605 个导入，对 YY-Thunks 的 Vista x64 RTM（6.0.6000）表，缺 4 个，**这样的 exe 在 Vista 上根本起不来**（加载器在入口点之前就拒绝，SP 检查的框也出不来）：
- **d3d12.dll 的 D3D12CreateDevice、D3D12GetDebugInterface，按序号导入（101 / 102）**。0.23.5 量 Qt 6.12 的 DLL 时只看了按名字导入的，漏了这两个按序号的——PySide6 的 Qt6Gui.dll 里其实也有（`8000000000000065` / `…66`）。是我量漏了，不是 Qt 变了。xpthunk 的槽是按符号（`__imp_D3D12CreateDevice`）顶替的，导入库按名字还是按序号都一样被顶掉；解析时按名字找（d3d12.dll 名字也导出）。后备：输出指针置 NULL，返回 DXGI_ERROR_UNSUPPORTED / E_NOINTERFACE。
- **kernel32 的 CreateFile2、CopyFile2**（Windows 8）。Qt 的 DLL 不导入它们；静态链接时导入（静态的 Qt 或 VS 2026 的静态 C++ 库，没有逐个查是哪一个）。后备：CreateFile2 → CreateFileW（属性、标志、QoS 标志合成一个参数，安全属性、模板句柄照传）；CopyFile2 → CopyFileExW（复制标志、取消标志照传，结果转成 HRESULT；进度回调签名不同，不调用；XP 上不认 COPY_SYMLINK / NO_BUFFERING 时去掉再试一次）。
- xpthunk 现在 MSVC 形式 128 个函数。gen_slots.py 重新生成 .asm 和 functions.txt；qt612_needs.txt 加这 4 个（103 个），表头写明 0.23.5 漏了按序号的。
- **测试**：新文件 `test/xpthunk_qt6_test_win8.cpp`（用 Windows 8 头文件编，所以用 SDK / MinGW 自己的 CreateFile2 / CopyFile2 声明，和 Qt、C++ 库一样经导入槽调用），链进 xpthunk_qt6_test。两种跑法都测：CreateFile2 建文件写 6 字节、不带参数再打开读回、打开不存在的文件得 ERROR_FILE_NOT_FOUND；CopyFile2 复制、FAIL_IF_EXISTS 再复制要得 HRESULT_FROM_WIN32(ERROR_FILE_EXISTS)、覆盖、不带参数、从不存在的文件复制得 0x80070002。只在后备那遍测：CreateFile2 参数 dwSize 不对要得 ERROR_INVALID_PARAMETER；两个 D3D12 函数要失败、指针为 NULL。
- build_msvc.bat 编 `..\test\%%t*.cpp`（xpthunk_qt6_test 两个文件）；CMake 给 xpthunk_qt6_test 加上这个文件；check_without_msvc.sh 也编、链它。
- xpthunk/README.md：表里加这两行；删掉"d3d12.dll 不 thunk"那句（0.23.5 起就不对了）。

## 0.23.6（2026-12-03）：cowkit_win32/versionhelpers_sp——最低 Service Pack 检查，做程序的入口点
Forrest 2026-12-02 定下 Consed 的 Qt 6 Vista / XP 版最低要求："vista 需要 sp2 ……不是 sp2 的就弹个框 说需要 sp2 才能运行"；XP "卡到 sp3"；Server 2003 "卡在 sp2"。Server 2008 和 Vista 同一个内核，也是 SP2。
- **新文件** `cowkit_win32/versionhelpers_sp.h / .cpp`、`versionhelpers_sp_winmain.cpp`、`versionhelpers_sp_main.cpp`（名字照 SDK 的 versionhelpers.h，IsWindowsXPSP3OrGreater 那些）：
  - 规则 `cowkitRequiredServicePack( major, minor )`：5.1 → 3，5.2 → 2，6.0 → 2，6.1 及以后 → 0（不管），5.0 及更老 → -1（不行）。纯函数，别的系统上也编、也测。
  - `cowkitServicePackOk( 程序名 )`：用 ntdll 的 RtlGetVersion 读版本（GetVersionEx 会被兼容模式骗），不够时弹框（MessageBoxW，按名字从 user32 找）——"<程序> needs Windows Vista / Windows Server 2008 Service Pack 2. Please install Service Pack 2 and start <程序> again."——返回 0。
  - 入口点 `cowkitServicePackWinMainEntry`（GUI）/ `cowkitServicePackMainEntry`（控制台）：先查，不够就 ExitProcess( 1 )，够了交给运行库自己的 WinMainCRTStartup / mainCRTStartup。在运行库和 Qt 启动之前查，因为它们自己就可能调用老 SP 没有的函数。
  - 不用 C 运行库、不用静态数据，编译时不要栈保护（MSVC `/GS-`：运行库在这之后才设 cookie）。
- **CMake**：新开关 `COWKIT_WIN32_SERVICEPACK`（Windows 的 MinGW / MSVC 上默认开，不要 Qt），静态库 `cowkit_win32_servicepack`；单独编 CowKit 时还编两个入口测试程序 `cowkit_win32_versionhelpers_sp_entry_test_console` / `_gui`。`COWKIT_BUILD_TESTS` 时各系统都编规则测试 `cowkit_win32_versionhelpers_sp_rule_test`。
- **入口测试**（`cowkit_win32/tests/versionhelpers_sp_entry_test.cpp`）检查三件事：exe 的 PE 头里的入口点确实是 versionhelpers_sp 的（检查真的先跑了）；运行库在它之后正常启动（静态对象构造了，参数传下来了）；这台 Windows 够新（检查通过）。
- **build_msvc.bat**（xpthunk 的）顺带编 `versionhelpers_sp.lib` 和两个入口测试程序，并跑它们：共六次，结尾 `all six test runs: all ok`。
- tools/cowkit_test_windows.ps1 加 0.23.6（build log 里 versionhelpers_sp.cpp 1 次）。
- 别的没动。

## 0.23.5（2026-12-03）：xpthunk 补 D3D12SerializeVersionedRootSignature（Qt 6.12 的 QtGui 必导入）
为 Consed 的 Qt 6 Vista / XP 版做准备时重新量了一遍 Qt 6.12 要什么（PySide6-Essentials 6.12.0 的官方 MSVC x64 DLL：Core、Gui、Widgets、Network、qwindows、qmodernwindowsstyle、qgif / qico / qjpeg，对 YY-Thunks 的 XP x86（SP3）和 Vista x64 RTM 表）：
- 122 个函数 XP 或 Vista x64 没有；xpthunk 缺 25 个，其中 20 个是 icuuc.dll（Qt 用 `-no-feature-winsdkicu` 配掉）、4 个是只有 64 位才导入的（RtlLookupFunctionEntry、RtlVirtualUnwind、Get/SetWindowLongPtrW，Vista x64 有，32 位用不到）——**真缺的一个：d3d12.dll 的 D3D12SerializeVersionedRootSignature**。
- 0.16.16 的 qt612_needs.txt 写"d3d12.dll 配置掉"是错的：Qt 6.12 的 src/gui/CMakeLists.txt 在 Windows 上无条件编 qrhid3d12.cpp、无条件链接 d3d12，没有开关。QtGui 只直接导入这一个，其余的运行时再找。Vista、XP 都没有 d3d12.dll，不补的话静态链接的程序在那里根本起不来。
- 补了：后备返回 E_NOTIMPL、两个 blob 置 NULL（只有建 D3D12 的 QRhi 才会用到它，Vista / XP 版不会建）。xpthunk 124 个函数（MSVC 形式；MinGW 再加 msvcrt 的两个）。gen_slots.py 重新生成了 .asm 和 functions.txt；qt612_needs.txt 99 个，表头改正。
- xpthunk_qt6_test 加一项：后备模式下调用它，要失败、两个 blob 为 NULL；用 Windows 自己的那遍不调用（不给真的 D3D12 传 NULL）。

## 0.23.4（2026-12-02）：xpthunk 测试的 CHECK 把条件算了两遍
Forrest 2026-12-02 23:42 用 0.23.3 在 x86 上跑 build_msvc.bat（VS 2026，Windows 10 64 位上的 32 位）：编过、链接过（32 位的 MASM `ml /safeseh`、stdcall 参数字节检查都过）；xpthunk_test 两次 all ok；xpthunk_qt6_test 每一行都是 ok，结尾却是 "1 FAILED"。
- **原因**：两个测试程序的 CHECK 宏把条件写了两遍（一遍印 ok / FAIL，一遍算失败数）。"FlsAlloc / Set / Get / Free" 的条件里有 `FlsFree( dwFls )`：第一遍释放成功、印 ok，第二遍释放已经释放的槽失败、算一个失败。0.23.2 时 x64 的"4 FAILED 只有 3 行 FAIL"、"3 FAILED 只有 2 行"也是它。
- **改法**：条件只算一遍（`const bool bCheckOk = ( cond );`），两个测试程序都改。
- **x86 的 imports.txt**：两个测试程序（VS 2026 32 位静态运行库）导入 kernel32 96 个、user32 2 个、ole32 1 个，对 YY-Thunks 的 XP（x86 5.1.2600，SP3）表：一个不缺。
- xpthunk 的代码没改。

## 0.23.3（2026-12-02）：xpthunk 的 MSVC 版在真 Windows 上第一次跑完——三处测试写错了，xpthunk 本身没错
Forrest 2026-12-02 23:36 用 0.23.2 跑 build_msvc.bat（VS 2026，x64，Windows 10）：编过、链接过，xpthunk_test 两种跑法都 all ok；xpthunk_qt6_test 两种跑法都挂了几项。查下来三处都是测试自己写错（xpthunk 0.16.16 起只在 Linux 上编过，测试程序从没在真 Windows 上跑过），Windows 自己的函数和 cowkit 的后备结果一致：
- **thread-pool wait timeout**（两种都挂，结果 0）：前一段在没设等待时 SetEvent 了一次，自动复位的事件一直亮着，下一个等待一设就以 WAIT_OBJECT_0 触发。现在设超时等待前先 ResetEvent。
- **LocaleNameToLCID 不认识的名字**（只有 Windows 自己的挂）：Windows 10 给 LOCALE_CUSTOM_UNSPECIFIED（0x1000），Vista / 7 给 0；cowkit 的后备给 0。现在两个都算对。
- **SetFileInformationByHandle**（两种都挂，改名、删除都成功）：测试在设了"关闭时删除"之后才按新名字查文件；等着删的文件按名字查不到了。现在先查（新名字在、旧名字不在），再设删除；失败信息里加上"新名字在不在"。
- **imports.txt 的结果**：两个测试程序（VS 2026 静态 C 运行库 /MT）导入的 kernel32 98 个、user32 2 个、ole32 1 个函数，对 YY-Thunks 的 Vista x64 RTM（6.0.6000）和 XP x64 / 2003（5.2.3790）表：一个不缺。也就是说运行库自己的较新的函数（FLS、InitOnce、GetSystemTimePreciseAsFileTime……）是运行时按名字找的，不是直接导入。
- xpthunk 的代码没改。

## 0.23.2（2026-12-02）：xpthunk 的 MSVC 版第一次真编（Forrest），修它报的两处
Forrest 2026-12-02 23:22 在 VS 2026 的 x64 命令行里跑了 cowkit_win32\xpthunk\msvc\build_msvc.bat（0.16.16 写的 MSVC 版第一次碰到真的 cl / ml）：gen_slots.py 检查过、C++ 和 MASM 都编过、lib 做出来了，xpthunk_test 也编过；停在两处：
- **C4996**：src/xpthunk_shell32.cpp 第 102 行的 `wcsncat`（FOLDERID_Downloads 在 XP 上拼路径）。改成新宏 `XPTHUNK_WCSCAT( destination, count, source )`：MSVC 用 `wcsncat_s( …, _TRUNCATE )`，MinGW 照旧 `wcsncat`（XP 的 msvcrt 没有 `_s`）；放得下多少拼多少，和原来一样。
- **C2375 "different linkage"**：test/xpthunk_qt6_test.cpp 自己声明了 WaitOnAddress / WakeByAddressSingle / WakeByAddressAll（带 dllimport）。Windows SDK（10.0.28000）不管 _WIN32_WINNT 都声明这三个，而且不带 dllimport（它们在 synchronization.lib 里），两边对不上。现在这三行只给 MinGW（它的头文件 Windows 8 以下不声明）。xpthunk 的槽里本来就有它们的普通符号（经槽跳转），所以 MSVC 照 SDK 的声明调用也走 xpthunk。
- 漏掉的原因：check_without_msvc.sh 用的是 MinGW 的头文件，碰不到 Windows SDK 的声明方式。
- 其余没动。

## 0.23.1（2026-12-02）：Consed 那一支 0.16.4–0.16.16 并进主线；deploy_linux.sh 跳过 dpkg 的 diversion 行
Forrest 2026-12-02（consed part 6）："cowkit用这个 之后再 在这边改cowkit 就是0.23.1"；问他 0.16.4–0.16.16 要不要一起并进来，回"合并"。0.22.0 只并了 Consed 那一支的 0.16.3（Vital 那边当时拿到的 Consed 树里是 0.16.3），这一版把那一支后来的全部并进来，两支从此只有主线。

- **怎么并的**：三方合并，底是 0.16.3，一边主线 0.23.0，一边 Consed 那一支 0.16.16（git merge）。274 个文件里，除了下面 8 个，每个文件都和两边之一逐字节相同（主线 0.17.0–0.23.0 改过、那一支没改过的照主线；那一支 0.16.4–0.16.16 改过 / 新加、主线没碰的照那一支）：CHANGES.md、TESTS.md、README.md、CMakeLists.txt、VERSION（合并时两边都改了）、tools/cowkit_test_windows.ps1（加 0.23.1）、deploy_linux.sh 和它的测试（下面的修复）。
- **并进来的**（详细见下面"Consed 那一支"里 0.16.4–0.16.16 的原记录）：
  - cowkit_motif 补全（0.16.4–0.16.7）：Help 菜单、关窗回调、列等宽、前景 / 背景色、GC 异或、X 的 9x15 / 7x13B 字体和 bdf2ttf.py；名字照 Motif / X 原样（XmDrawingArea、XLoadQueryFont……）；XParseColor。
  - 新层 cowkit_posix（0.16.6）、cowkit_win32（0.16.8：shlobj_qt；0.16.15–0.16.16：xpthunk，MinGW 和 MSVC）。
  - cowkit_originals：slots（广告 / 音乐位）、UiFontPreference、appLog、appHomeAppData、WslRunner、deploy 打包模板（deploy_linux.sh、deploy_msvc.ps1 / .bat、app.iss）、win11_qt 运行时决定（Consed 29.2.5.61 的）、win7_qt（只用 Qt 5）。
  - CMake 的 `COWKIT_QT_MAJOR`（0.16.15：Qt 5.15 也能编能编的那些层）。
- **CMakeLists.txt 合并时手改的三处**：版本 0.23.1；cowkit_juce_qt 的链接写成 `${_ckQt}::…`（那一支的写法）加上主线 0.17.0 的 Windows `shell32`；WidgetTreeInputQt 两边的条件都要——只在 Qt 6（那一支）且 6.5 以上（主线 0.19.0）时编，不满足时各说各的原因。
- **修了一个毛病（两支都有）**：deploy_linux.sh 找系统库属于哪个包用 `dpkg -S` 的第一行。被 dpkg-divert 挪过的文件，dpkg -S 先打 "local diversion from: …" / "local diversion to: …" / "diversion by <包> from: …"，于是 .deb 的 Depends 里出现 "local"、"diversion"、"from" 这几个"包名"，真正的包（这台电脑上是 libfreetype6）丢了。现在跳过这些行；没有 diversion 的电脑上做出来的 .deb 和以前一样。Consed 29.2.5.68 的 deploy_linux.sh 同样改（deploy_consed_diff 两边要一致）。
- **deploy_linux_test**（54 → 56 项）：加两项——一个假 dpkg，-S 时先打 diversion 行：Depends 和不挪时一样、里面没有 diversion 行的词。".deb /usr/bin link" 改成看 .deb 自己的文件清单（`dpkg-deb -c`）：有的 tar（这台电脑上的）解包时把指向包外的链接存成普通文件，readlink 读不到。
- README：目录图、各层、开关表照那一支（更全的那份），版本 0.23.1；cowkit_motif 一节标题照主线；Windows 步骤的数字 `8`、`16`（主线的 cowkit_juce_qt 16 个类）、`12`、`11`、`3`；加一句 Consed 29.2.5.68 起用 0.23.1。
- 代码（.h / .cpp）一行没改。

## 0.23.0（2026-12-02）：CallOutBox；Path::addBubble；Displays、Process
Vital 1.0.6.47 的 TransposeQuantizeButton 点开的是 JUCE 的 CallOutBox（Vital 的皮肤编辑器的颜色选择也用它），Qt 没有，照规矩收进来。

- **新 juce_gui_basics/windows/CallOutBox_qt.h / .cpp**：`cowkit::juce::CallOutBox`（QWidget），照 JUCE 6.0.5 的 juce_CallOutBox.cpp 一个函数一个函数写（细节在文件开头）：构造（有父控件 / 自己一个窗口：Qt::Tool、无边框、无阴影、WA_TranslucentBackground，有总在最上的窗口时它也总在最上，100 ms 后拿到前面和键盘焦点）、updatePosition（JUCE 的 Line / Rectangle 浮点算法原样：findNearestPointTo、findIntersection、Rectangle::intersects (Line)、getConstrainedPoint；Rectangle<int> 的 getCentreX = x + w / 2 整数除）、轮廓（addBubble，内容往外 4.5，角是 look-and-feel 的，箭头 0.7 × setArrowSize（16））、getBorderSize（至少箭头大小）、内容改大小 / 挪动时 updatePosition（JUCE 的 childBoundsChanged；Qt 对没显示的控件不发改大小事件，所以要显示着才跟——和 JUCE 不同的唯一一处，箱子总是显示着用）、launchAsynchronously（JUCE 的 CallOutBoxCallback：拥有内容和箱子，模态结束后 deleteLater；每 200 ms 不在前台就 dismiss）、dismiss（之后：结束模态、藏起来）、Esc、在箱子窗口里点到气泡外面（JUCE 的 hitTest）算输入尝试。
- **模态**：JUCE 的 enterModalState / exitModalState 只为 CallOutBox 做（`enterModalState(take_focus, on_finished)`）：模态时装一个应用程序事件过滤器。点到箱子外面的任何控件 / 窗口先 inputAttemptWhenModal——箭头指的区域上（或 setDismissalMouseClicksAreAlwaysConsumed）：超过 200 ms 就之后 dismiss，这一下不交出去；别处：马上结束模态、藏起来，这一下照样交给点到的东西（JUCE 默认就是这样）。外面的移动、松开、滚轮、进出、悬停、按键、右键菜单、拖放在模态时都给不到（JUCE 被模态挡住的控件收不到）。焦点照 JUCE 的 grabKeyboardFocus：箱子自己不要，给里面第一个要的。没用 Qt::Popup：它抓住鼠标，点外面那一下不会交给点到的控件。
- **look-and-feel**：`CallOutBox::LookAndFeelMethods`（drawCallOutBoxBackground、getCallOutBoxBorderSize、getCallOutBoxCornerSize），控件的 look-and-feel 同时派生它就用它的（同 ToggleButton / Slider）；不然用 JUCE LookAndFeel_V4 的：边 20、角 9，深色方案的 widgetBackground（0xff263238）× 0.8 填、outline（0xff8e989b）× 0.8 描 2 宽。
- **PathFunctions**：`addBubble`——JUCE Path::addBubble：圆角矩形（角用 addArc 的折线）加一个三角箭头，箭头在尖所在的那一边（JUCE 的半开矩形判断）；从左上角的角后面开始顺时针，闭合。
- **新 juce_gui_basics/desktop/Displays_qt**：`getDisplayUserAreaForRect`（JUCE Displays::getDisplayForRect (rect)->userArea）。0.21.0 的 MouseInputSource 原来在自己的 .cpp 里有一份一样的，改成用它（行为不变）。
- **新 juce_core/threads/Process_qt**：`isForegroundProcess`——Windows 照 JUCE：前台窗口的进程是不是本进程（插件在宿主里时，用户在宿主自己的窗口里也算；Qt 的 applicationState 只认 Qt 的窗口，在宿主里不对）；别处用 Qt 的 applicationState。
- 模态时松开鼠标：JUCE 的 internalMouseUp 只在 mouseDown 被挡住时才挡 mouseUp，所以箱子模态前按下的那一下（点开箱子的按钮上那一下）松开时照样给到按下的东西——Qt 按钮不会一直按着；把鼠标转交给控件树的窗口（Vital 的 RhiWindow）也收得到松开。模态时按下的那一下，松开照样挡。
- 测试：新 CallOutBoxTest（11 项），cowkit_juce_qt_tests 现在 16 个类。

## 0.22.0（2026-12-02）：Consed 那一支并进主线——cowkit_motif、文件头的 ORCID
Forrest 2026-12-02："把consed的新猫包的东西 同步进这个主线猫包"；"把orcid 也加到这边"。Consed 的移植里带的是另一支 CowKit（从 0.16.1 分出去，0.16.3），这一版把它有、主线没有的东西并进来；主线 0.17.0–0.21.0 的东西不变。

- **新层 cowkit_motif**（Consed 那一支的 0.16.3，见下面"Consed 那一支"）：`cowkit_motif/` 整个目录（Xm/DrawingA_qt、Form_qt、ScrollBar_qt、ScrolledW_qt，Xt/xtTypes_qt，Xlib/x11ColorNames_qt，测试和 consed_diff/motif_consed_diff）、`tools/cowkit_motif_header.txt`、`tools/move_from_consed/move_motif.py`，逐字节照搬。CMake 加开关 `COWKIT_MOTIF`（单独编默认开，作为子目录默认关）、库 `cowkit_motif`、测试程序 `cowkit_motif_tests`、motif_consed_diff（给了 `COWKIT_CONSED_DIR` 才编）——这几段也是照那一支原样放进主线的 CMakeLists.txt，注释写明是 0.16.3 的、主线 0.22.0 起。
- **文件头加 ORCID**（那一支 0.16.1 加的）：每个文件头 "CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE)." 下面一行 `兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720`（注释符号照那个文件）。脚本加了 119 个文件（主线 0.17.0 以后新加的也加了），cowkit_motif 和三个模板本来就有；两个 move_from_consed 脚本两支都没有文件头，没加。
- 加完以后，两支都有的文件里，除了主线 0.17.0–0.21.0 改过的那些（StringFunctions、PathFunctions、GraphicsFunctions、ColourFunctions、GlyphArrangement、ComponentFunctions、ScrollBar 和它们的测试——主线的新）和 move.py 的一行注释（主线写法），**和 Consed 那一支逐字节相同**。
- README：目录图、cowkit_motif 一节（照那一支的）、用法、开关表、Windows 步骤（四个测试程序，数字 `8`、`15`、`7`、`5`）；开头加一段菲猫包（not_cowkit）：从 Qt 源码改出来的代码只能 LGPL / GPL，放那边，不放猫包（Forrest 2026-12-02："遇到 qt派生的东西你就也往菲猫包里加"）。
- 代码一行没改（除了加注释行）。Vital 1.0.6.46 换用（cowkit_motif 不开，Vital 用不着）。

### Consed 那一支（并进来以前的记录，原样）

### 0.16.16（2026-12-02）：xpthunk 也能用 MSVC 编；加了 Qt 6.12 要的 80 个函数
Forrest 2026-12-02（consed part 6）："给 xp 的 qt6 rhi 用 msvc 编 需要另做一套 在你这边做 然后收进猫包"。Qt 6 那边的 Windows 版只用 MSVC 编（part 4 那边 08:50 定的），Qt 6 的 XP 版（32 位）和 Vista 版（64 位，Vista / 7 都能跑）都要它。在 part 4 的 0.16.15 上做（从 Consed 29.1.0.13 的 third_party 里拿的）；放在 `cowkit_win32/xpthunk/msvc/`，和 MinGW 那套共用同一份函数和替代实现。

- **MSVC 的导入槽用 MASM 写**（`msvc/xpthunk_slots_x86.asm`、`xpthunk_slots_x64.asm`）：C++ 写不出 `__imp__GetTickCount64@0` 这种名字。每个函数一个槽（一开始指向 C++ 的 `xpthunkResolver_<名字>`）、一个 C++ 能写的"槽的地址"（`xpthunkSlotAddress_<名字>`）、一个普通符号（通过槽跳过去）。`msvc/gen_slots.py` 从 `XPTHUNK(...)` 那些行生成它们和 `msvc/functions.txt`；`--check` 查是不是最新的。
- **`src/xpthunk.h`**：MSVC 时（`_MSC_VER`，或者测试用的 `-DXPTHUNK_MSVC_SLOTS`）`XPTHUNK` 宏改成 MSVC 的写法，MinGW 的写法不变；i686 上编译时查每个 `XPTHUNK` 写的参数字节数（stdcall 的 @N）对不对（`XPTHUNK_CHECK_ARGBYTES`；引用按指针算）；`XPTHUNK_CAS64`（MSVC 用 `_InterlockedCompareExchange64`，MinGW 照旧 `__sync`）；`XPTHUNK_SNWPRINTF` / `XPTHUNK_WCSCPY`（MSVC 用 `_s` 的，不然 C4996 警告；MinGW 照旧，XP 的 msvcrt 没有 `_s`）。`xpthunk_msvcrt.cpp` 只给 MinGW。
- **加的 80 个函数**（替代都只用 XP 有的东西；按名字查 user32 / gdi32 / ntdll / psapi，xpthunk 自己还是只导入 kernel32）：
  - 新文件 `xpthunk_sync.cpp`：SRW 锁（含 Windows 7 的 TryAcquire；在 Vista 上锁是 Windows 自己的，try 照 Windows 7 的做法只试独占）、条件变量（SRW / 临界区）、InitOnceExecuteOnce、WaitOnAddress / WakeByAddress*（Windows 8）、InitializeCriticalSectionEx、FLS 四个。状态都存在原结构那一个指针大小的字里；要等时先空转、再让出、再每次睡 1 毫秒（对，但比 Windows 自己的慢：XP 上争抢时一次要等一个时钟周期 10–16 毫秒）。
  - 新文件 `xpthunk_threadpool.cpp`：CreateThreadpoolWait 等四个（Qt 6 的 QWinEventNotifier 用），用 RegisterWaitForSingleObject 做；关闭时那一小块不释放（回调可能还在跑）。
  - `xpthunk_kernel32.cpp`：GetUserDefaultLocaleName、LocaleNameToLCID、LCMapStringEx、GetActiveProcessorCount、GetProcessGroupAffinity、CreateWaitableTimerExW、SetWaitableTimerEx、Set/GetThreadDescription、SetThreadInformation、GetCurrentPackageFullName、GetSystemTimePreciseAsFileTime、K32GetModuleFileNameExW、SetFileInformationByHandle（用 ntdll 的 NtSetInformationFile：基本信息、改名（目标路径改成 NT 路径）、关闭时删除、分配大小、文件尾）。`lcidFromLocaleName` 多一个参数：找不到时给用户的区域（CompareStringEx 原来的行为，默认）还是 0（LocaleNameToLCID）。
  - `xpthunk_user32.cpp`：DPI 那一组（XP 只有一个 DPI，"system aware"）、指针输入（FALSE）、剪贴板监听（FALSE：XP 上 Qt 没有 dataChanged 信号）、ChangeWindowMessageFilter、显示配置三个（ERROR_NOT_SUPPORTED）、SetCoalescableTimer（SetTimer）、SetDisplayAutoRotationPreferences。
  - `xpthunk_graphics.cpp`：CreateDXGIFactory2、DWriteCreateFactory（XP 上 Qt 6 要 `-platform windows:fontengine=gdi`）、shcore 的 GetDpiForMonitor、mscms 的 WcsCreateIccProfile。`xpthunk_iphlpapi.cpp`：dnsapi 的 DnsQueryEx。
  - 新文件 `xpthunk_winrt.cpp`（WinRT 三个）、`xpthunk_uiautomation.cpp`（UI Automation 六个）。
- **`msvc/qt612_needs.txt`**：Qt 6.12.1 官方 MSVC x64 的 Core / Gui / Widgets / Network 和 qwindows、qmodernwindowsstyle、三个图片插件导入、而 XP（x86）或 Vista x64 没有的 98 个函数（按 YY-Thunks 的导出表量的；PySide6-Essentials 6.12.1 里的 DLL）。全都有了。不补的：icuuc.dll、d3d12.dll（编 Qt 时关掉）。
- **`msvc/build_msvc.bat`**：不用 CMake，在 VS 的 x86 / x64 Native Tools 命令行里编 `xpthunk_msvc.lib` 和两个测试、每个跑两遍、存 `build.log`、`tests.log`、`imports.txt`。**`msvc/check_without_msvc.sh`**：没有 MSVC 时在 Linux 上能查的（见 TESTS）。
- **新测试 `test/xpthunk_qt6_test.cpp`**（ctest：`cowkit_win32_xpthunk_qt6_test` 和 `_fallback`）：锁（4 个线程各加 2000 次）、try、条件变量（生产者 / 消费者 200 个、超时）、临界区的条件变量、InitOnce、WaitOnAddress、FLS、线程池等待（触发、停了不再触发、超时）、区域名字、处理器数、定时器、精确时间、改名和关闭时删除、DPI。
- **CMakeLists.txt**：`COWKIT_WIN32_XPTHUNK` 在 MSVC 下也能开（默认关）：加 MASM 文件（x86 用 /safeseh）、`/Zl /GR- /EHs-c- /Zc:threadSafeInit-`；测试程序用静态运行库、子系统 5.01 / 5.02。新的源文件加进列表。
- 另外几处只为了少警告、行为不变：kernel32 / user32 里几个 `~0x...` 加了 `u`；part 4 的代码里没有别的改动。
- **README**：目录、cowkit_win32 的表、开关表、新的一节"XP / Vista：MSVC 编的 xpthunk"；xpthunk 自己的 README 加 "MSVC"、新函数表、状态。**tools/cowkit_test_windows.ps1**：加 0.16.16 的预期数字（和 0.16.15 一样：MSVC 下 xpthunk 默认不编）。

### 0.16.15（2026-12-02）：part 4 的东西进来：cowkit_win32/xpthunk、cowkit_originals 的 win7_qt；Qt 5 开关 COWKIT_QT_MAJOR
在 part 6 的 0.16.13 上做（part 4 先也编了一个 0.16.13，和那边撞了号：Forrest 定"直接出 .15"，没有 0.16.14；part 4 那个 0.16.13 不用了，里面的改动全在这一版）。
Forrest 2026-12-02（consed part 4）："往猫包里收东西"（part 4 管 Consed 29 的 Qt 5 线：VS2019 的 Windows 7 版、MinGW、Linux、XP 版）。part 6 已经把 29.2.5 线的都搬完了，这一版只收 part 4 独有的。

- **`cowkit_win32/xpthunk/`**（新，从 Consed 29.1.0.10 的 cowkit_xpthunk_2026.12.01）：Windows XP 没有的 45 个 Win32 函数，让 MinGW-w64 + Qt 5.15 编的程序在 XP 上能启动。对象库 `cowkit_win32_xpthunk`，开关 `COWKIT_WIN32_XPTHUNK`（MinGW 且 COWKIT_WIN32 开时默认开；不是 MinGW 时打开会报错：它靠 GNU ld 和模块自己的 `__imp_` 导入槽，MSVC 用 YY-Thunks）。不要 Qt：只要它时 `-DCOWKIT_WIN32=OFF -DCOWKIT_WIN32_XPTHUNK=ON`，CMake 不找 Qt。代码和 Consed 那边的一样，只换了文件头（cowkit_win32 的模板，带兽人 ID）；README.md 里的路径、build_qt515_xp.sh 里 LICENSE 的位置（猫包的根目录）跟着改。测试程序 `cowkit_win32_xpthunk_test`：不是 QtTest（XP 上要能单独跑），CowKit 单独编时就编；不是交叉编译时 ctest 跑两遍（真函数、`COWKIT_XPTHUNK_FALLBACK=1`）。
- **`cowkit_originals/window/win7_qt.h / .cpp`**（新，从 Consed 29.1.0.10 的 win7_qt）：Aero 毛玻璃（Vista / 7）、任务栏忙碌进度和跳转列表（7 以上），运行时按系统决定。**只用 Qt 5**（QtWinExtras），开关 `COWKIT_ORIGINALS_WIN7`（Windows + Qt 5 有 WinExtras 时默认开）。和 Consed 的不同：命名空间 cowkit::originals；最近文件的列表存在 UiSettings 的设置里（Consed 的配置下就是原来的 QSettings( "Consed", "QtPort" )，键名不变）；新函数 `win7SetJumpList_qt( 标题, 参数 )`，Consed 的 "Recent Assemblies" / "-ace" 由程序给，不给是 "Recent Files" / 只有文件名。函数名照 Consed 的不改。测试 `win7_test.cpp`（进 cowkit_originals_tests，只在 COWKIT_ORIGINALS_WIN7 时）。
- **Qt 5 开关 `COWKIT_QT_MAJOR`**（6 或 5，默认 6）：CMake 里的 Qt 名字都改成 `Qt${COWKIT_QT_MAJOR}`。用 Qt 5 时只能用 Qt 6 的部分自动不编、CMake 说一句：cowkit_juce_qt、cowkit_originals 的 rhiCornerSwitch_qt / rhiPerfOverlay_qt / NativeWindowVisibility_qt（还有原来就要 Qt 6 的 WidgetTreeInput、slots、HDR、win11），deploy_linux_test。资源：新函数 `cowkit_add_resources`（Qt 6 照旧用 qt_add_resources；Qt 5 写一个 .qrc 再用 qt5_add_resources）。用 Qt 6 时编出来的东西和 0.16.12 一样。
- **修的毛病：`cowkit_win32/shlobj_qt.cpp` 的回调在 32 位 Windows 上调用约定不对**：BFFCALLBACK 在 32 位 Windows 上是 stdcall，gcc（MinGW i686）不把 lambda 变成 stdcall 的函数指针——用 MinGW i686 编（Qt 5）时报错，Consed 那边是 -fpermissive 加 -w 才编过去，选文件夹的框一开就会按错的约定调（栈乱）。改成一个声明了 CALLBACK 的函数。MSVC（会把 lambda 转成任何调用约定）和 64 位 Windows（只有一种约定）上本来没事，行为不变。
- **测试里两处让 Qt 5 也能编、能过**：ui_theme_test 用 QStyle::name()（Qt 6.1 起）→ Qt 5 用 objectName()（和库里 UiTheme_qt.cpp 的一样）；fixed_fonts_test 的"字体加进来之前查不到"改在 8 像素问（Qt 5 的字体缓存会记住 7 像素"没有"，加进来以后还说没有；Qt 6 会忘掉），后面的测试还是 7 像素；ui_main.cpp 里只有 Qt 6 才编的三个测试用 `QT_VERSION` 包起来。
- **README**：目录、cowkit_win32 的表（xpthunk）、cowkit_originals 的表（win7_qt）、新的一节"Qt 5"、CMake 开关表、Linux 的步骤（Qt 5、xpthunk）。
- **tools/cowkit_test_windows.ps1**：加 0.16.15 的预期数字（MSVC + Qt 6，和 0.16.13 一样）。
### 0.16.13（2026-12-02）：Linux 打包测试打的是 cowkit_motif_tests
Forrest 2026-12-02（consed part 6）："要做"。

- **CMakeLists.txt**：ctest 的 deploy_linux_test、deploy_consed_diff（和它的反面）打包的程序从 cowkit_originals_tests 换成 cowkit_motif_tests。原因：机器上有 Qt 6 Multimedia 时 slots 会编进 cowkit_originals_tests，它就多用到 Multimedia 的 `libpulse.so.0`；0.16.12 的包名表里没有这个库，所以在这种机器上 deploy_linux_test 的 3 项交叉打包检查失败（只查表时少了 libpulse0、多了"没找到"的提示）。part 7 的机器上 cowkit_originals_tests 编不出来（Qt 6.4 加私有头文件），用的就是 cowkit_motif_tests，所以没碰到。
  - 没有 cowkit_motif_tests（COWKIT_MOTIF 关了）时，只在 cowkit_originals_tests 不带 slots 时打它；都不行就不跑这几个测试，CMake 说一句。
  - 表里没有加多媒体的库：Consed 的 Linux 版本来就不带音乐播放器、广告位和 Check External Tools（Forrest 2026-11-07 定的），它的 .deb 用不到。以后真有用 Qt Multimedia 的 Linux 程序要打包，再加 `libpulse.so.0 → libpulse0`、`libasound.so.2 → libasound2t64 | libasound2` 等，或者写进 `DEB_DEPENDS_EXTRA`。另外 deploy_linux.sh 也不拷 Qt 的 multimedia 插件文件夹（Consed 的脚本里就这样），也到那时一起做。
- **README**：手动跑 deploy_linux_test 的那一行改成 `build/cowkit_motif_tests`；版本号。
- **tools/cowkit_test_windows.ps1**：加 0.16.13 的预期数字（和 0.16.10 一样）。
- 别的没改（deploy_linux.sh 和 0.16.12 一样）。

### 0.16.12（2026-12-02）：deploy_linux.sh 自带"库名 → 包名"表，交叉打包的 .deb 依赖写全
Forrest 2026-12-02（consed part 7）：".deb 缺依赖要修吧"（之前 11-08 定的是只写进文档）。和 Consed 29.2.5.65 的 deploy_linux.sh 同一处改动。

- **`deploy_linux.sh`**：`dpkg -S` 在这台电脑上查不到的库，按脚本里的表 `pkg_of_soname` 查包名（81 个库名加 ld-linux-*：C 库、libstdc++、zlib / zstd / brotli、glib、dbus、OpenSSL、字体、OpenGL / EGL / Vulkan、X11 / xcb / xkbcommon、Wayland、GTK 3 那些）。在 x86_64 电脑上打 arm64 的 .deb 时 arm64 的库全都查不到，以前 Depends 只剩 libc6，现在是程序真正用到的那些包。
  - Ubuntu 24.04 / Debian 13 改了名的包（t64）写成 "新名 | 旧名"（例如 `libglib2.0-0t64 | libglib2.0-0`），新旧系统都能装。
  - 能查到的库照旧用 `dpkg -S` 的结果；在本机打包，做出来的包和 0.16.11 一样。
  - 表里也没有的库照旧列出来（"not found on this computer nor in the table"），程序的 CPU 和这台电脑不一样时提示写进 `DEB_DEPENDS_EXTRA`。
- **`deploy.conf.example`**：`DEB_DEPENDS_EXTRA` 的说明改成"表里也没有的库才要写"；0.16.11 注释里那一长串包名去掉（表里都有了）。
- **README**：deploy_linux.sh 那一行写上这张表。
- **表怎么核对的**：在 Ubuntu 24.04（x86_64）上，表里 81 个库名对应的 x86_64 库都装着，用 `dpkg -S` 查，81 个都和表一致（"a | b" 比第一个）；同一个 Qt 程序本机打包和只用表打包，Depends / Recommends 一样。
- **测试**：deploy_linux_test 50 → 54 项。替身 ldconfig（什么都查不到）+ 替身 dpkg（说自己是 arm64）：只用表时的 Depends / Recommends 和本机 `dpkg -S` 的一样（只比 "a | b" 的第一个）、多于 libc6、改了名的包带旧名、没有缺的就没有提示；替身 readelf 给程序加一个表里没有的库：列出它、有提示；写进 DEB_DEPENDS_EXTRA 后进 Depends、没有提示。
- **tools/cowkit_test_windows.ps1**：加 0.16.12 的预期数字（和 0.16.10 一样）。
- 别的没改。

### 0.16.11（2026-12-02）：deploy_linux.sh 的 DEB_DEPENDS_EXTRA；README 里 UTF-16 log 的提示
Forrest 2026-12-02（consed part 7）：问 part 7 有没有要往猫包里收的东西，回答"好 搞起"。都是 part 7 在 Consed 的 arm64 打包里碰到的。

- **`deploy_linux.sh` / `deploy.conf.example`**：新设置 `DEB_DEPENDS_EXTRA`（包名，空格隔开，不带版本），加进 .deb 的 Depends（重复的去掉，libc6 还是只有带版本的那一个；写进 Depends 的不再出现在 Recommends）。为什么要：在 x86_64 电脑上交叉编译或用 qemu 打 arm64 的 .deb 时，`ldconfig -p` 和 `dpkg -S` 在这台电脑上找不到 arm64 的系统库，Depends 只剩 `libc6`（0.16.10 和 Consed 的脚本都是这样，只打一行 "not found on this computer"）。
  - 有找不到的库、又没写 `DEB_DEPENDS_EXTRA` 时多一句提示；程序的 CPU 和 `dpkg --print-architecture` 不一样时说清楚是这个原因。
  - `deploy.conf.example` 里注释着 Qt 6 xcb 程序用的那串包名（Consed part 7 的文档里那行 apt；Ubuntu 24.04 / Debian 13 的名字，旧的系统 libglib2.0-0）。
  - 不写 `DEB_DEPENDS_EXTRA` 时做出来的包和 0.16.10 一样（deploy_consed_diff 0 处不同）。
- **README**：deploy_linux.sh 那一行写上 `DEB_DEPENDS_EXTRA`；Windows 步骤后面加一句：Windows PowerShell 5.1 的 Tee-Object 写的 log 是 UTF-16，findstr 读不出来，用 Select-String 或 `find /c`。
- **测试**：deploy_linux_test 39 → 50 项（DEB_DEPENDS_EXTRA 进 Depends、不重复、不进 Recommends；用替身 ldconfig（什么库都找不到）和替身 dpkg（说自己是 arm64）演一次"在别的 CPU 的电脑上打包"：Depends 只剩 libc6、有提示；写了 DEB_DEPENDS_EXTRA 后 Depends 是写的那些、没有提示；正常打包没有这个提示）。
- **tools/cowkit_test_windows.ps1**：加 0.16.11 的预期数字（和 0.16.10 一样）。
- 别的没改（C++ 代码没动；deploy_msvc.ps1 / .bat / app.iss 没动）。

### 0.16.10（2026-12-01）：Consed 的东西搬完了；GPU 那套留在 Consed
Forrest 2026-12-01（consed part 6）：GPU 那套查完后选"GPU 那套不搬"。

- **README**："没有搬的"写明 Consed 的 GPU 那套（ScenePainterQt、RhiSceneQt、RhiDrawingAreaQt、它们的着色器）不搬：里面混着 Consed 自己的碱基格子（cells）和色谱（traces），还用到不能进猫包的 Qt 派生代码（rhiCosmeticLines_qt 从 QCosmeticStroker 来、rhiTracesWide_qt 从 QRasterizer 来）。猫包里 GPU 相关的还是已经独立的性能显示、角上的开关、HDR 窗口（0.16.0 起）。（0.16.5 – 0.16.9 的 README 写的是"以后的版本搬"。）
- **deploy_consed_diff.sh**：Consed 的 .deb 说明也在跑的时候从 Consed 的 deploy_linux.sh 里读（和 Maintainer 一样），猫包里不再有 Consed 的说明文字。
- **tools/cowkit_test_windows.ps1**：加 0.16.10 的预期数字（和 0.16.9 一样）。
- 别的没改。**到这一版，Consed 里能复用、能 MIT 的都在猫包里了**；交给 part 4 前的检查见 TESTS.md 0.16.10。

### 0.16.9（2026-12-01）：打包脚本 cowkit_originals/deploy；Windows 一步测试脚本
Forrest 2026-12-01（consed part 6）："继续推进"；问"你能写测试脚本吗？"之后有了 tools/cowkit_test_windows.ps1（"先不测 继续推进"）。

- **`cowkit_originals/deploy/`**（新）：Consed 的 deploy_linux.sh、deploy_msvc.ps1 / .bat、consed.iss（29.2.5.64）重新写成通用的；Consed 的东西挪进设置文件 `deploy.conf`（`deploy.conf.example` 说明每一项：PROG、VERSION / PRO_FILE、APP_NAME、APP_COMMENT、APP_SHORT、README、ICON、HOME_FOLDER、HOME_VARIABLE、HOME_FILE_VARIABLES、VARIANT_MARKER / VARIANT_SUFFIX、DEB_*、WIN_*）。两个脚本读同一个文件（shell 的写法；PowerShell 照 shell 的规矩读：$名字、\$、\\、\"，多行的值跳过）。
  - `deploy_linux.sh`：和 Consed 的一样做文件夹、.tar.gz、.deb；多了 `-f 设置文件`。.deb 的 Maintainer 从设置来（Consed 的脚本里写着私人邮箱，猫包里没有）。
  - `deploy_msvc.ps1` / `deploy_msvc.bat` / `app.iss`：只管 Qt 6（Consed 脚本里 Qt 5 / Windows 7 的部分——-w7、VC142、UCRT、OpenSSL 1.1——不搬，Qt 5 是 part 4 的）。安装包的 AppId、名字、文件夹、发布者、home 文件夹、最多三个文件变量、旧文件都用 `/D` 传给 app.iss。exe 的 CPU 从 PE 头读，arm64 照 Consed 的办法（host-qmake.bat、host-qtpaths.bat）。
  - 不是逐行搬的（改动太多，没用搬家脚本）；用 Consed 的设置时和 Consed 自己的脚本做的东西一样，由下面的对照证明。
- **`tools/cowkit_test_windows.ps1`**（新，0.16.8 时单独给过）：Windows 上一次解压、编、跑全部测试，每个数字和这一版应该的比，最后一张表（`cowkit-<版本>-summary.log`）。0.16.9 起也跑 deploy_msvc_test.ps1。
- **测试**：
  - `deploy_linux_test`（ctest，Linux，要 dpkg-deb）：不是 Consed 的设置（程序 myapp），在真的 Qt 6 程序上：包的名字和文件、从包里启动用的是包里的 Qt、启动脚本设的变量（用一个替身程序看）、.deb 的字段、菜单项、/usr/bin 的链接、.pro 里的版本、变体后缀、缺设置时的错误、哪儿都没有 Consed 的字样。39 项。
  - `deploy_consed_diff`（ctest，Linux，要 COWKIT_CONSED_DIR）：Consed 的 deploy_linux.sh 和猫包的（Consed 的设置），同一个程序、同一个 home 文件夹、同样的选项，五种情形（-z -d 带 home；变体；不带 home；-o 绝对路径；只做文件夹）：每个文件（名字、权限、内容）、.tar.gz 的清单、.deb 的字段和清单、菜单项、退出码一样；启动脚本去掉两行注释比。`--negative` 每种情形都报出不同。
  - `deploy_msvc_test`（ctest，有 PowerShell 时；Windows 的步骤里也跑）：设置照 shell 的规矩读、.bat 每一行（带 / 不带 home）、错误、帮助、app.iss 的 #if 配对和每个 {#名字} 都有定义、注释以外没有 Consed；有 Consed 树时猫包的 .bat（Consed 的设置）和 Consed 自己的一样（rem 行除外）。
  - `tests/consed_diff/deploy_msvc_consed_compare.ps1`（Windows，你手动跑）：同一个编好的 Consed 上两边的 deploy_msvc.ps1 做的文件夹逐个文件比 SHA-256。
- 别的没改（C++ 代码没动）。

### 0.16.8（2026-12-01）：新层 cowkit_win32（经典文件夹选择框）；WslRunner 进 cowkit_originals；颜色名查询叫 XParseColor
Forrest 2026-12-01（consed part 6）："不改了 继续推进"（文件名不改）；对 part 4 问的颜色名查询："不另起"（用 X 原有的名字）。

- **新层 `cowkit_win32/`、命名空间 `cowkit::win32`、开关 `COWKIT_WIN32`**（单独编默认开，作为子目录默认关；只在 Windows 上编，别的系统上 CMake 说一句就过去）。带 `_qt` 的文件编成库 `cowkit_win32_qt`（Qt 6 Widgets，链接 shell32、ole32）。文件名照 API 所在的 Windows SDK 头文件。新文件头模板 `tools/cowkit_win32_header.txt`。part 4 的 xpthunk 以后放 `cowkit_win32/xpthunk/`（README 里写了，这一版没有建空文件夹）。
  - `cowkit_win32/shlobj_qt.h / .cpp`：`cowkit::win32::soClassicBrowseForFolder`，Consed 的 askUserForAceFile_qt.h / .cpp 搬来（`tools/move_from_consed/move_win32.py`），代码没改；`class QWidget;` 换成 `QT_FORWARD_DECLARE_CLASS(QWidget)`（Qt 编在命名空间里时也能用）。
- **`cowkit_originals/process/WslRunner_qt.h / .cpp`**：`cowkit::originals::WslRunner`，Consed 的 WslRunner.h / .cpp 搬来（`tools/move_from_consed/move_wsl.py`），类名、函数名不变。改的三处：
  - 每个命令 PATH 后面加的家目录下的文件夹原来写死 "/tools"，现在 `setToolsFolder()` / `soToolsFolder()`，默认还是 "/tools"（和 Consed 一样）。
  - `bLaunchGuiApp` 拼命令用一个 `.arg( 文件夹, DISPLAY )`（原来两次 `.arg`：文件夹现在是程序给的，里面要是有 "%2" 会被当成 DISPLAY 的位置）。正常的输入结果一样。
  - `indexOf` 的结果用 qsizetype（原来 int；clang -Wshorten-64-to-32 报的），值一样。
- **颜色名查询改名**：`cowkit::motif::bLookUpX11ColorName` → `cowkit::motif::XParseColor`（`tools/rename_motif_0.16.8.py`，7 个文件；参数还是猫包的 const char* 和 QColor&）。Consed 那边的名字（对照程序里的 `::bLookUpX11ColorName`、stubs）不变。
- **测试**：
  - `cowkit_originals_tests` 加 WslRunnerTest（23 项）：路径转换 12 种；Linux 上用一个替身 wsl.exe（shell 脚本，"wsl.exe bash -c 命令" 就在 bash 里跑命令，真的 wsl.exe 在发行版里也是这样）测参数引号（' " $ ` \ ; * 空字符串、中文）、退出码和 stderr、超时、没有 wsl.exe、tools 文件夹在 PATH 上和 setToolsFolder、DISPLAY 的默认值和给定值（文件夹带 "%2"）、xset。Windows 上：路径转换都跑；装了 WSL 时在真的 WSL 里跑参数、退出码、超时；要在 WSL 家目录里放文件的几项只在 Linux 跑。
  - `cowkit_win32_tests`（新，只在 Windows）：ShlobjTest，真的文件夹选择框，另一个线程等它出来、读标题和所有者窗口、按确定或取消：确定返回起始文件夹、取消返回空、标题行和所有者对、中文加空格的文件夹名。
  - **新的对照程序 `wsl_consed_diff`**（Linux）：Consed 的 WslRunner.cpp 和猫包的，同样的替身 wsl.exe、同样的输入：2000 个随机 Windows 路径、400 个随机命令（随机参数、随机退出码、stderr）、tools、几项检查（WSL 在不在、X11、超时、DISPLAY 设没设、没有 wsl.exe）、20 次启动 GUI 程序（启动的命令看到的 DISPLAY 和参数）。`--negative` 每部分都报出不同。
- 别的没改。

### 0.16.7（2026-12-01）：cowkit_motif 用 Motif / X 自己的名字，去掉移植版的 `Qt` 后缀
Forrest 2026-12-01（consed part 6）：先接受了 part 4 的建议 A（去掉 Xm / Xt / X 前缀），随后改主意："XmDrawingArea 这种挺好"，"我们这个目的就是 原版的名不变 拿纯C++ 实现 qt没有的东西"。所以只去掉 `Qt` 后缀，原来的前缀留着；A 那一版没有发出去。

- `tools/rename_motif_0.16.7.py` 在 0.16.6 上跑一次（之后再跑 `tools/move_from_consed/move_fonts.py`，bdf2ttf.py 的文件头从模板来），42 个文件，重跑结果逐字节相同：
  | 0.16.6 | 0.16.7 | 原版里是 |
  |---|---|---|
  | `XmDrawingAreaQt` | `XmDrawingArea` | Motif 的部件类 |
  | `XmScrolledWindowQt` | `XmScrolledWindow` | Motif 的部件类 |
  | `XmScrollBarQt` | `XmScrollBar` | Motif 的部件类 |
  | `XmFormQt` | `XmForm` | Motif 的部件类 |
  | `XmAddWMProtocolCallbackQt` | `XmAddWMProtocolCallback` | Motif 的函数（参数换成 QWidget） |
  | `XSetFunctionQt` | `XSetFunction` | Xlib 的函数（参数换成 QPainter） |
  | `XLoadQueryFontQt` | `XLoadQueryFont` | Xlib 的函数（返回 QFont） |
  | `XmMenuHelpWidgetQt` | `XmMenuHelpWidget` | 移植版起的（Motif 是资源 XmNmenuHelpWidget） |
  | `XtSetForegroundBackgroundQt` / `XtGetForegroundBackgroundQt` | `XtSetForegroundBackground` / `XtGetForegroundBackground` | 移植版起的（Xt 是 XtSetValues / XtGetValues） |
  | `FitToFontOnChangeQt` | `FitToFontOnChange` | 移植版起的 |
  | `sameWidthQt` | `sameWidth` | 移植版起的 |
  `bLookUpX11ColorName` 本来没有 `Qt`，不改。都在 `cowkit::motif` 里，和真的 Motif / X 不冲突（part 0 那边 Motif 的东西放着不编）。
- 没改：Xt/xtTypes_qt.h 里的类型名（本来就是 Motif 的）、GXcopy / GXxor、成员函数、文件名；CHANGES / TESTS（历史）、tools/move_from_consed/ 下的搬家脚本（记录当时的名字）；对照程序里 Consed 那边的名字（`::XmDrawingAreaQt` 等）；讲历史的两句注释（Consed 26 时这个类叫 XmDrawingAreaQt）。
- cowkit_motif 的文件头那句改成 "Names are Motif's / X's own (XmDrawingArea, XSetFunction ...), in namespace cowkit::motif"（模板、各文件、bdf2ttf.py、对照程序的 stubs）。
- README：命名规则写明"类名、函数名就用原框架的名字，不改"；cowkit_motif 那段和表格换成新名字；版本号和 Windows 步骤里的包名、日志名改成 0.16.7。
- 别的没改。用到 cowkit_motif 的程序要把上面的名字换掉（Consed 自己的类不受影响）。

### 0.16.6（2026-12-01）：新层 cowkit_posix；cowkit_originals 加 UiFontPreference、appLog、appHomeAppData
Forrest 2026-12-01（consed part 6）："还没给呢 彻底搬完再给"——接着把 Consed 里能复用的搬进来。

- **新层 `cowkit_posix/`、命名空间 `cowkit::posix`、库 `cowkit_posix`、开关 `COWKIT_POSIX`**（单独编默认开，作为子目录默认关）。不要 Qt（只有测试用 QtTest）。新文件头模板 `tools/cowkit_posix_header.txt`。`tools/move_from_consed/move_posix.py` 一次做完，每处改动都在脚本里：
  | Consed 29.2.5.64 | CowKit |
  |---|---|
  | third_party/msvc_qt/msvcPosix_qt.h | `cowkit_posix/msvc/msvcPosix.h`（不要 Qt，名字去掉 _qt；保护符改了） |
  | third_party/msvc_qt/unistd.h | `cowkit_posix/msvc/unistd.h`：getopt.h 是程序的（猫包没有 MinGW-w64 的那个），不要 getopt 的定义 `COWKIT_POSIX_NO_GETOPT`；没用 `__has_include`（MSVC 的 C 编译器不一定认） |
  | third_party/msvc_qt/strings.h | `cowkit_posix/msvc/strings.h` |
  | textLine_qt.h | `cowkit_posix/stdio/textLine.h`：`cowkit::posix::fgetsWithoutCarriageReturn`（原来 `fgetsWithoutCarriageReturn_qt`，不要 Qt） |
  | killListOfProcessesAndDescendants_qt.cpp | `cowkit_posix/process/killListOfProcessesAndDescendants.h` / `.cpp`：参数 `std::vector<int>`（Consed 是它的 Rogue Wave 容器 RWTValOrderedVector<int>），只在 Windows 上有 |
  msvc 的几个是宏和 C 头文件（C 文件也 include），没有命名空间。`COWKIT_POSIX_MSVC_HEADERS`（默认关）在 MSVC 下把 `cowkit_posix/msvc` 加进头文件路径并 `/FI msvcPosix.h`。没有搬：dirent.h（Toni Ronkko 的）、getopt.h / .c（MinGW-w64 的）——不是 Forrest 做的；regex.h（把 POSIX 名字对到 TRE，跟着 Consed 的 tre-0.9.0）。
- **cowkit_originals 新加**（重新写成没有 Consed 名字的，代码照 Consed 29.2.5.64 的）：
  - `theme/UiFontPreference_qt`（Consed 的 UiFontPreference_qt）：设置走 UiSettings（键还是 "useModernUiFont"）；"关"时的字体由程序给（`setOriginalFont`，不给就用 Consed 那个后备：系统等宽字体加粗 13 像素 `fallbackOriginalFont()`）；`CONSED_WIN11_QT` → `COWKIT_ORIGINALS_WIN11`；字体文件由程序加。
  - `app/appLog_qt`（Consed 的 consedLog_qt）：`setUpAppLog_qt( 路径 = 空 )`；文件名用日志前缀（Consed：consed.log），第一行用 UiSettings 的程序名和版本；给了路径时哪个系统都写（测试用）。
  - `app/appHomeAppData`（Consed 的 consedHomeAppData_qt）：`appHomeAppDataStartup( AppHomeConfig )`，文件夹名、home 变量、文件变量（Consed：PHRED_PARAMETER_FILE = lib/phredpar.dat）、日志前缀都在配置里；Consed 的测试开关（编译宏 + 两个环境变量）换成配置里的两个测试文件夹。只用 C++ 标准库。
  - UiSettings 里 soVersion 的注释改对（现在是 appLog 的第一行用；win11 的提示 0.16.4 起没了）。
- **测试**：
  - `cowkit_posix_tests`（新）：TextLineTest（LF、CRLF、空行、最后一行没换行或以 "\r" 结尾、行中的 "\r"、"\r\r\n"、空文件、缓冲区比行短）；KillProcessTest（Windows：cmd.exe 起 ping.exe，结束 cmd 的进程树，子进程也没了；不存在的 pid；别的系统跳过）；MsvcHeadersTest（只用 MSVC 编：off_t / ssize_t 8 字节、strcasecmp、5 GB 处的 fseeko / ftello / lseek、ftruncate、access 的几个模式、sleep / usleep、popen / pclose）。
  - `cowkit_originals_tests` 加 UiFontPreferenceTest、AppHomeTest、AppLogTest（最后跑：它装的消息处理函数要换回 QTest 的）。
  - **新的对照程序** `posix_consed_diff`：3000 个随机文件（碱基、"*"、空格、"\r"、"\n"，一半换成 "\r\n"）、随机缓冲区大小，Consed 的 textLine_qt.h 和猫包的读出的每一行一样。`app_consed_diff`：Consed 的 consedHomeAppData_qt.cpp（用它自己的测试开关编）、UiFontPreference_qt.cpp（带它的 UiTheme_qt.cpp）和猫包的，600 种随机情形（home 变量没设 / 设了在 / 设了不在、profile 里已有 / 没有、安装包的那份有没有 bin 和 phredpar.dat、文件变量已设、没有 LOCALAPPDATA、LOCALAPPDATA 是个文件所以拷贝失败）比较之后的环境变量、拷过去的文件和打印的话；字体选择 80 步（两边各自改设置、删掉设置，比较选择、字体、程序的字体），字体文件加进来之前和之后。`--negative` 每部分都要报出不同。Consed 的 consedLog_qt.cpp 是只在 Windows 编的代码，这里没法一起编，靠 AppLogTest。
- **查出来、没改的（Consed 一样）**：killListOfProcessesAndDescendants 递归找子进程，Windows 会重用 pid，快照里万一出现父子成环（一个进程记的父 pid 已经被它的子孙重用），会一直递归下去。Consed 原来在 Unix 上的写法也是这样。
- 顺手：0.16.5 的 README 标题是 0.16.5，Windows 步骤里的包名、日志名还写着 0.16.4（我漏改了），这一版改成 0.16.6。
- 别的没改。

### 0.16.5（2026-12-01）：命名规则；X 的颜色表和字体带着各自的许可留下；bdf2ttf.py 两处毛病
Forrest 2026-12-01（consed part 6）："对 这个命名规则这么写"；"不是猫做的肯定不能进猫包"；问了颜色表的授权后"我想留这个"；字体"那就放回猫包去吧 这样以后别人把 x11 搬到 qt 能直接用"。

- **README 加"命名规则"一节**：层按原程序的框架起名（`cowkit_<框架>`、`cowkit::<框架>`、`COWKIT_<框架>`；vb、mfc 等），看 exe 的依赖判断框架，子目录、类名、文件名照原框架，用到了才建层，包里的东西要全。
- **猫包里不是 Forrest 做的东西只有两处，都是他定的留着，带着各自的许可**（`LICENSE` 末尾写明）：
  - X11 颜色表（`cowkit_motif/Xlib/x11ColorNames_qt.cpp` 的 ax11NamedColors，0.16.3 起）：X.Org 的 rgb.txt。许可是 The Open Group 的 X11 许可（和 MIT 一样宽松：要保留版权和许可说明，不能用 The Open Group 的名字做宣传），原文（Debian / Ubuntu x11-xserver-utils 的 copyright 文件里 xorg "rgb" 那段，含 Oracle 的一段）放在表的上面和新文件 `cowkit_motif/Xlib/x11ColorNames_LICENSE.txt`。代码没改。
  - X 的位图字体 9x15、7x13B（`cowkit_motif/Xlib/fonts/`，0.16.4 起）和测试用的字形数据 `tests/fixed_fonts_bitmaps.h`：misc-fixed 字体，公有领域；`fonts/NOTICE.txt` 写明。
- **`tools/bdf2ttf.py` 改成每像素 64 个字体单位**（单位/em = 64 × 高度：9x15 960、7x13B 832）。原来每像素 1000/高度 个，字宽截成整数，7x13B 的字是 6.994 像素宽，Qt 排一行字时从第二个字起往左错一个像素。先试了"每像素整数个单位"（77 × 13 = 1001），7x13B 的一行字还是短一个像素：FreeType 的缩放比例 13 × 64 / 1001 在它的定点数里有舍入；64 个单位时，在字体自己的像素大小下一个单位正好是 FreeType 的 1/64 像素，没有任何舍入。两个字体用改好的脚本重新转了；和 Consed 的两个字体比：每个字形的像素、每个字宽（按像素）、字符表都一样（`move_fonts.py` 的核对改成按像素比，因为单位不同了）。
- **`XLoadQueryFontQt` 多一个用法**：`XLoadQueryFontQt( 字体名, 像素大小, font )`，给程序自己带的字体（加进来以后）做出画它的 QFont，没加进来返回 false（Consed guiapp.cpp / UiFontPreference_qt.cpp 的写法）。原来的 `XLoadQueryFontQt( "9x15", font )` 不变，内部也用它。
- **测试字体**：`cowkit_motif/tests/data/cowkit_test_5x7.bdf`（为猫包画的 8 个字：有从第一列开始的，也有不从第一列开始的；高 7，1000 不是 7 的倍数）和用新的 `tools/make_test_font.py` 转出来的 .ttf。FixedFontsTest：自带的两个字体每个字逐像素和 X 的位图比、两个字体各排一行字（新：7x13B 的一行在旧脚本的字体上错位）；测试字体当作"程序自己的字体"加进来，每个字逐像素和 BDF 比、一行字、没加之前返回 false。用 Consed 原来的脚本转同一个测试字体，错 4 项（. i | 和一行字）。
- **motif_consed_diff 加 "fonts" 部分**：Consed 自己的两个字体文件，Consed 的代码（guiapp.cpp、UiFontPreference_qt.cpp，extract_helpers.py 原样取出）和 `XLoadQueryFontQt( 字体名, 像素大小, … )` 各做一个 QFont：字体属性、32–255 每个字画出来都一样；字体加进来之前（两边都用后备字体）也比。
- 别的没改。

### 0.16.4（2026-12-01）：Consed 的 win11 同步、cowkit_originals/slots、cowkit_motif 补全
Forrest 2026-12-01（consed part 6）："那继续搬家"——Consed 这边的东西都搬进猫包（不能 MIT 的不挪；和 Consed 无关的部分不在这边管）。这一支从 0.16.3 来。

- **win11_qt 同步 Consed 29.2.5.61**（`tools/move_from_consed/sync_win11_29.2.5.61.py`）：Windows 11 效果改成运行时决定——Windows 11 上有，Windows 10 上什么都不做（build ≥ 22000，RtlGetVersion）；`win11LookActive_qt()` 代替 `win11CheckWindowsVersion_qt()`，环境变量 `<前缀>WIN11_LOOK=off/on` 优先（off 时在 Windows 11 上用 windowsvista 风格），日志前缀照 UiSettings；不再弹框退出（去掉 QMessageBox）。`COWKIT_ORIGINALS_WIN11` 在 Windows + Qt 6.7 以上**默认开**（0.16.3 以前默认关）。README 的 Windows 步骤不用再另外编 `build-win11`。
- **新目录 `cowkit_originals/slots/`**（`tools/move_from_consed/move_slots.py`，每处改动都在脚本里）：从 Consed 29.2.5.64 搬来 AdSlotWidget、MusicSlotWidget、adAndMusic_qt、AdFetcher（在 Consed 里是移植版自己写的）。命名空间 `cowkit::originals`，类名不改，文件名加 `_qt`，保护符 `COWKIT_ORIGINALS_SLOTS_…_H`，前置声明 QT_FORWARD_DECLARE_CLASS；样式表里的类型选择器带上命名空间（`cowkit--originals--AdSlotWidget`，不然样式表认不出这个类）。开关 `COWKIT_ORIGINALS_SLOTS`：要 Qt 6 Multimedia 和 Network，单独编且有这两个模块时默认开，作为子目录默认关。
- **cowkit_motif 补全**（在 Consed 里写在原版文件里的几行，这里重新写成单独的文件）：
  | 文件 | 做什么 | Consed 里在哪 |
  |---|---|---|
  | `Xm/MenuHelpWidget_qt` | `XmMenuHelpWidgetQt`：Help 菜单放菜单栏最右边 | 八个窗口里各三行（assemblyView.cpp 等） |
  | `Xm/Protocols_qt` | `XmAddWMProtocolCallbackQt`：窗口管理器关窗时窗口不关、调回调 | handleWindowManagerDelete2.cpp 的事件过滤器 |
  | `Xm/SameWidth_qt` | `sameWidthQt`、`FitToFontOnChangeQt`：一列控件一样宽，字体变了再算 | guiTopWindow.cpp |
  | `Xt/Resources_qt` | `XtSetForegroundBackgroundQt`、`XtGetForegroundBackgroundQt` | guiEditResources.cpp |
  | `Xlib/GC_qt` | `XSetFunctionQt`、`GXcopy`、`GXxor` | 各处 GXxor 那两行（assemblyView.cpp 等） |
  | `Xlib/fixedFonts_qt` + `Xlib/fonts/` | `XLoadQueryFontQt`：X 的 9x15、7x13B 位图字体（"CowKit 9x15"、"CowKit 7x13B"，编进库的资源） | fonts/、guiapp.cpp、UiFontPreference_qt.cpp |
- **字体**（`tools/move_from_consed/move_fonts.py`）：`tools/bdf2ttf.py` 是 Consed 的 fonts/bdf2ttf.py（移植版自己写的）加上：字体里写进 BDF 自己的版权说明（name ID 0："Public domain font.  Share and enjoy."）、固定的创建 / 修改日期（同一个 BDF 每次出一样的文件）、post.isFixedPitch 1（Consed 的两个字体文件有，它现在的脚本没设）、**每个字形的左边距（hmtx 的 lsb）等于轮廓的起点（xMin）**。最后一条是查出来的毛病：Consed 的脚本把 lsb 都写成 0，TrueType 要求它等于 xMin，FreeType 就把第一列不是黑点的字往左画了那么多（9x15 的 A 往左一个像素；9x15 有 185 个字形、7x13B 有 29 个受影响）。BDF 是从 Debian / Ubuntu 的 xfonts-base（1:1.0.5+nmu1，misc/9x15.pcf.gz、7x13B.pcf.gz）用 pcf2bdf 转回来的；脚本核对过：字形、字宽、字符表、行高和 Consed 的两个字体文件一模一样，所以就是 Consed 的字体改了名、改了 lsb。许可：misc-fixed 是公有领域（xfonts-base 的 copyright 文件和 BDF 的 COPYRIGHT 都这么写），`cowkit_motif/Xlib/fonts/NOTICE.txt` 写明。
- **测试**：
  - `cowkit_originals_tests` 加 SlotsTest（9 项，数据驱动的展开后 22 个结果）：AdSlotWidget 的大小、占位字、setAdInfo、横幅按比例缩放、样式表真的作用到控件上（#f5f5f5；Glass 主题 #10141c）、别的 QWidget 不受影响；MusicSlotWidget 的初值、音量滑块和滚轮、setTrackPath 去掉 ID3v2 标签（有 / 没有标签、带 footer、456 KB 的大标签、长度不对的标签、标签后面没东西、短文件）；adAndMusic_qt 建的控件都藏着、窗口收拖放、拖进来的本地 .mp3 不管落在哪个子控件上都收、别的不收、别的窗口不收。网络代理设成关着的本地端口，不出网；不出声；QMediaPlayer 可能弹的框由定时器关掉并计数。
  - `cowkit_motif_tests` 加 6 个测试类：GCTest、FixedFontsTest（**每个字的每个像素**和 X 的位图对照：`tests/fixed_fonts_bitmaps.h` 是脚本从 BDF 生成的，9x15、7x13B 各 191 个字；一行字里每个字在自己的格子里）、MenuHelpWidgetTest、ProtocolsTest、SameWidthTest、ResourcesTest。
  - **新的对照程序 `slots_consed_diff`**：Consed 29.2.5.64 的四个文件和 CowKit 的放在一个程序里，同样的随机输入——AdSlotWidget（40 组 × 6 步：setAdInfo、横幅、点击；每步比较控件状态和整张截图的像素；Glass 主题切过去切回来）、MusicSlotWidget（600 步：滑块、滚轮、随机构造的 mp3 文件，比较交给 QMediaPlayer 的那份文件的每个字节）、adAndMusic_qt 的拖放（400 次真实顺序的拖：进入、移动、放下或离开，落在窗口、文本框、标签上，或者别的窗口上）。`--negative` 三部分都必须报出不同。
  - **`motif_consed_diff` 加 5 部分**：列等宽（300 组，含字体变化和程序字体变化）、前景 / 背景色（3000 次，比较三种状态下的整个调色板）、关窗回调（100 组）、Help 菜单（30 组，比较结构、位置和截图）、GC（200 组，比较像素）。Consed 那一边是 `tests/consed_diff/extract_helpers.py` 编译时从 Consed 的文件里原样取出来的（文件名和行号写在生成的头文件里），不是我照抄的。字体不在这里比：CowKit 的字体改了 lsb，故意画得和 Consed 不一样。
- **查出来、没改的（Consed 里一样，留给 Consed 和猫包下一版一起改）**：Glass 主题切回 Classic 时，AdSlotWidget 还是深色，要等下一次风格变化才变回来——UiTheme 先换风格后换调色板，而有自己样式表的控件收不到调色板变化。slots_consed_diff 显示 Consed 29.2.5.64 完全一样；SlotsTest 里用 QEXPECT_FAIL 标着。
- 顺手：Consed 29.2.5.64 的 xtTypes_qt.h 已经补了文件头（0.16.3 记的那处漏）。CMakeLists 里 win11 那段注释过长的一行折开（同步脚本一起改）。两个对照程序也开 -Wall -Wextra（0 警告）。
- 别的层没改。

### 0.16.3（2026-12-01）：新层 cowkit_motif（Motif、Xt、Xlib 有、Qt 没有的）

### 0.16.3（2026-12-01）：新层 cowkit_motif（Motif、Xt、Xlib 有、Qt 没有的）
（先发的时候编号是 0.17.0；Forrest 定下一版用 0.16.3，内容一样，只改了编号。这一支从 0.16.1 来；和 Consed 无关的部分（别的移植的改动）不在这边管。）

Forrest 2026-12-01（consed part 6）："你研究一下 按功能分目录" → 我提的布局（顶层照来源、cowkit_motif 里照 Motif 自己的三个库 Xm / Xt / Xlib），他回"继续搞"。名字 cowkit_motif 是他和 Grok 一起定的。

- **新目录 `cowkit_motif/`、命名空间 `cowkit::motif`、库 `cowkit_motif`、开关 `COWKIT_MOTIF`**（单独编默认开，作为子目录默认关，和 cowkit_originals 一样）。所有文件都要 Qt，一个库。新文件头模板 `tools/cowkit_motif_header.txt`。
- 从 Consed Qt 移植版 29.2.5.63 搬来（在 Consed 里是移植版自己写的，Consed 原版的代码里没有；没有 Consed、Motif、X 的代码）：
  | Consed | CowKit |
  |---|---|
  | xtTypes_qt.h | `cowkit_motif/Xt/xtTypes_qt.h` |
  | x11ColorNames_qt.h | `cowkit_motif/Xlib/x11ColorNames_qt.h` + `.cpp` |
  | drawingArea_qt.h / .cpp | `cowkit_motif/Xm/DrawingA_qt.h` / `.cpp` |
  | form_qt.h / .cpp | `cowkit_motif/Xm/Form_qt.h` / `.cpp` |
  | scrollBar_qt.h / .cpp | `cowkit_motif/Xm/ScrollBar_qt.h` / `.cpp` |
  | scrolledWindow_qt.h / .cpp | `cowkit_motif/Xm/ScrolledW_qt.h` / `.cpp` |
  文件名照 Motif 自己的头文件（Xm/DrawingA.h、Xm/Form.h、Xm/ScrollBar.h、Xm/ScrolledW.h）；类名、类型名照 Consed 里的不改（XmDrawingAreaQt、XEvent……）。`tools/move_from_consed/move_motif.py` 一次做完，每处改动都在脚本里：
  - 文件头换成 cowkit_motif 的，加一段"从哪搬来"；包进 `namespace cowkit::motif`；保护符 `COWKIT_MOTIF_<目录>_<文件>_H`；Qt 的前置声明改成 `QT_FORWARD_DECLARE_CLASS`（form_qt.h、scrolledWindow_qt.h 写在参数里的 `class QResizeEvent*` 也改了）。
  - xtTypes_qt.h：Consed 里**没有**文件头（Consed 的漏处，告诉 part 6 补），这里加上；`class QWidget;` 改 QT_FORWARD_DECLARE_CLASS。事件类型、掩码在命名空间里是 enum；X11 的 `<X11/X.h>` 把它们定义成宏，同一个文件不能两个都 include（写进了文件和 README）。
  - x11ColorNames_qt：表从头文件（每个 .cpp 一份 static 拷贝）挪进 .cpp，头文件只声明 `ax11NamedColors` 和 `bLookUpX11ColorName`；查法一行没改。
  - drawingArea_qt：去掉 `#ifdef CONSED_RHI_QT` 的部分（GPU 子窗口）、性能显示的四个函数和只有 GPU 用的 moveEvent——这些是 Consed 的 RHI，留在 Consed；这里总是 paintEvent 显示那张图。`putBackgroundResource` 原来调 Consed 的 `ulGetXColorForColorName`（motifutils.cpp，名字不认识就 assert），改成直接用 `bLookUpX11ColorName`，**不认识的名字什么都不放**（和 Consed 唯一的行为不同，Consed 只给认识的名字）。
  - form、scroll bar、scrolled window：只改了上面那些（文件头、命名空间、前置声明、include）。
- **测试** `cowkit_motif_tests`（5 个测试类、27 项）：ColorNamesTest（表 658 个、小写无空格、排好序不重复；"Grey77"、"navy blue"、gray 是 190、#rrggbb；不认识的名字和空指针）、DrawingAreaTest（回调从事件循环里调、连续改大小只调一次、改大小后图清空成背景色、按键 / 鼠标 / 滚轮的 XEvent 字段和 state、Control+字母、Latin-1、key press 处理函数优先、背景资源）、FormTest（位置换算、藏起来的不摆、最小大小）、ScrollBarTest（Motif 的数、设值不发信号、翻页按 pageIncrement）、ScrolledWindowTest（裁剪窗口回调）。
- **和 Consed 原文件对照** `motif_consed_diff`（`-DCOWKIT_CONSED_DIR=` 给 Consed 树时编；Consed 的 drawingArea_qt.cpp 不带 CONSED_RHI_QT 编，`tests/consed_diff/stubs/motifutils.h` 给它 ulGetXColorForColorName）：同样的随机输入喂两边——颜色名（全表、2 万个随机大小写 / 空格变体、2 万个 #rrggbb、怪名字）、滚动条（300 组 × 60 步）、Form（200 组 × 30 步）、绘图区（100 组 × 80 个事件：按下 / 松开 / 移动 / 滚轮 / 按键 / 离开 / 改大小 / exposeLater，回调看到的每一行）、背景资源、滚动窗口（50 组）。`--negative` 给 CowKit 一边稍微不同的输入，五部分都必须报出不同。
- 还没收的（下一版）：sameWidth、Help 菜单放右边、窗口管理器关窗回调、前景 / 背景色资源（都写在 Consed 原文件里，要抽出来）、GC 异或画法的小帮手、X 位图字体（9x15、7x13B、bdf2ttf.py）。
- 别的层没改。

### 0.16.1（2026-12-01）：cowkit_original → cowkit_originals；文件头加 ORCID
Forrest 2026-12-01（consed part 6）："之后管 cowkit_original 叫 cowkit_originals"、"版本号 0.16.1"；"header 还加我兽人 ID"。**代码一行没改**，只改名字和注释：

- **改名**：目录 `cowkit_original/` → `cowkit_originals/`；命名空间 `cowkit::original` → `cowkit::originals`；库 `cowkit_original` → `cowkit_originals`；CMake 开关 `COWKIT_ORIGINAL` → `COWKIT_ORIGINALS`，`COWKIT_ORIGINAL_RHI / _WIN11 / _XCB / _WIDGET_TREE_INPUT` → `COWKIT_ORIGINALS_…`（选项、编译宏、CMake 变量都是）；头文件保护符 `COWKIT_ORIGINAL_…_H` → `COWKIT_ORIGINALS_…_H`；测试程序 `cowkit_original_tests` → `cowkit_originals_tests`（测试里设的程序名跟着改）；资源目标 `cowkit_original_shaders` → `cowkit_originals_shaders`；文件头模板 `tools/cowkit_original_header.txt` → `tools/cowkit_originals_header.txt`。include 写 `#include <cowkit_originals/theme/UiTheme_qt.h>`。运行时的环境变量（`COWKIT_UI_THEME` 等）不是层名，没改。
- **文件头**：每个文件头（108 个文件和三个模板）在 "CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE)." 下面加一行 `兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720`（注释符号照那个文件）。
- README（目录图、用法、开关表、Windows 步骤的日志名）、TESTS 的说明跟着改；这份 CHANGES 和 TESTS 里以前版本的记录保留当时的名字。`tools/move_from_consed/move.py` 只改了名字（它是"当时怎么搬的"的记录）。
- **用的项目要改的**：`#include <cowkit_original/…>` → `<cowkit_originals/…>`，`cowkit::original::` → `cowkit::originals::`，`COWKIT_ORIGINAL…` → `COWKIT_ORIGINALS…`，链接 `cowkit_original` → `cowkit_originals`，`third_party/cowkit_0.16.0` → `third_party/cowkit_0.16.1`。Vital 1.0.6.34 还用 0.16.0，换用时照这几条改。
- **查出来、没改的（以前就有）**：Linux 上 Qt 6.4 **装了私有头文件**（Ubuntu qt6-base-private-dev）时，CMake 认为有 WidgetsPrivate，WidgetTreeInput_qt.cpp 编不过（QApplicationPrivate::setActiveWindow 不是静态的；QDragEnterEvent / QDragMoveEvent 没有 QPointF 的五参数构造）。0.16.0 一样。没装私有头文件的 Ubuntu（README 说的情况）不受影响，Qt 6.12 不受影响。要修就在 CMake 里加 Qt 版本下限，留给下一版。

## 0.21.0（2026-12-02）：MouseInputSource 的无边界移动
- **新 juce_gui_basics/mouse/MouseInputSource_qt.h / .cpp**：`cowkit::juce::MouseInputSource`——JUCE 鼠标源（MouseInputSourceInternal）里无边界移动和光标的那部分。JUCE 的控件在 mouseDown 里叫 e.source 藏光标、开无边界移动，拖动就不会在屏幕边上停住（Vital 的包络放大镜、调制拖放）；Qt 没有这个。
  - 用法：控件自己留一个 MouseInputSource，在 mousePressEvent / mouseMoveEvent / mouseReleaseEvent 里把事件交给它（handleMousePress / Move / Release，带一个把事件交给控件自己处理的函数），它给控件一个位置照 JUCE 的 MouseEvent::position 的事件，然后做 JUCE 的鼠标源在那之后做的事。
  - 照 JUCE 一个函数一个函数写：按下前先挪到按下的位置（位置变了就先给控件一个没按键的移动，JUCE 的 mouseMove）；拖动给位置加偏移，开着无边界时出了显示器可用区（缩 2 像素，右、下边不算在内）就把偏移加上到控件中间的距离、光标放到中间；"保持可见直到出屏" 时回到区内就把光标放到无边界的位置、偏移清零；同一个屏幕位置的移动不算；松开最后一个键时先不算拖动，按键先改（控件的 mouseUp 里已经不在拖动），给松开的位置加偏移，然后关掉无边界；只有拖动时才能打开；关掉时光标回到控件的屏幕范围里（两端都算在内）。光标：开着无边界（没保持可见，或已经出过屏）时一律没有光标；hideCursor 到下一次移动为止（JUCE 每次移动 revealCursor）；showMouseCursor 显示给的光标；"控件自己的" 是第一次改它以前它的光标。JUCE 的光标是窗口的，这里设在控件上（拖动时控件抓着鼠标，窗口显示它的）。
  - 显示器可用区：照 JUCE 的 Displays::getDisplayForRect，和控件屏幕范围重叠最多的屏幕（一样多时取后面的），用 availableGeometry；挪光标用 QCursor::setPos（取最近的整数，JUCE 的 setRawMousePosition）。控件的屏幕位置从事件算（全局位置减本地位置），所以放在不上屏的窗口里也对（Vital 的控件树在自己的 RHI 窗口后面）。这两样测试时可以换掉。触摸不管（JUCE 对触摸 canDoUnboundedMovement 是 false）。
- 测试：新的 MouseInputSourceTest（6 项）。cowkit_juce_qt_tests 现在 15 个类。
- Qt 的一个细节（测试里查出来的）：对顶层窗口，QWidget::unsetCursor 不清 WA_SetCursor；所以测试看光标形状，不看这个属性。
- 顺手：VERSION 文件在 0.20.0 里还写着 0.19.0（CMake 的 project VERSION 是对的），这一版写 0.21.0。

## 0.20.0（2026-12-02）：File::withFileExtension
- **FileFunctions_qt**：`withFileExtension(file, new_extension)`——JUCE File::withFileExtension：文件名（JUCE 的 getFileName）最后一个点以后的换成新扩展名；新扩展名不是空的、又不以点开头时前面加一个点；名字里没有点就加上；以唯一的点开头的名字（".hidden"）只剩扩展名（这里 JUCE 按 getFileName 找点，和 getFileNameWithoutExtension 不一样）；放在同一个文件夹（getSiblingFile = 文件夹的 getChildFile：新名字开头的 "./"、"../" 照 JUCE 去掉）；空的 QFileInfo 还是空的。
- 起因：Vital 1.0.6.40 的 LfoSection 是第三处要它的（以前 modulation_matrix.cpp 和 synth_base.cpp 各自写了一个；modulation_matrix 的那个用 getFileNameWithoutExtension 去扩展名，".hidden" 会变成 ".hidden.vitallfo"，JUCE 是 ".vitallfo"；扩展名是空的时多一个点）。三处都换成这个。
- 测试：FileFunctionsTest 加 withExtension。cowkit_juce_qt_tests 还是 14 个类，156 项。
- 已知（不是这一版改的）：getFullPathName 给相对路径时用 Qt 的绝对路径，结尾的 "." 或 ".." 会被 Qt 去掉，JUCE 留着。JUCE 自己不许用相对路径建 File（会断言），Vital 也没有，所以没改；和 JUCE 对照只用绝对路径。

## 0.19.0（2026-12-01）：Vital 1.0.6.37 要的 JUCE 函数；WidgetTreeInputQt 要 Qt 6.5
- **StringFunctions_qt**：`trim(text)`——JUCE String::trim：两头只去掉空格和 9–13（JUCE 的 CharacterFunctions::isWhitespace）。QString::trimmed 还去掉不换行空格、0x85 等 Unicode 空白，所以宏名之类的结果会和 JUCE 不一样。Vital 1.0.6.36 以前在 modulation_matrix.cpp 里自己写了一个 juceTrim，现在两处（它和 macro_knob_section）都用这个。
- **PathFunctions_qt**：`addLonePoint(path, point)`——JUCE 的 `startNewSubPath (p); closeSubPath();`：只有一个点的子路径，不画东西，但算进路径的大小（JUCE 的 getBounds 算它，ShapeButton 用大小把形状缩放进按钮）。QPainterPath 把单独的 moveTo 丢掉，所以写成 moveTo、往旁边 1e-6 的 lineTo、回来的 lineTo、closeSubpath（坐标照 JUCE 用 float）。Vital 的 IncrementerButtons 用它把两个三角形撑成同样的大小。
- **GraphicsFunctions_qt**：`fillAll(g, brush)`——JUCE Graphics::fillAll：填裁剪区的外框（JUCE 的 getClipBounds，往外取整到整像素），没有裁剪时填整个画布，坐标是画家当前的坐标（JUCE 的 setOrigin 以后也对）。
- **CMake**：WidgetTreeInputQt 只在 Qt 6.5 以上编（它用的 QApplicationPrivate::setActiveWindow 是 6.5 和公开的 QApplication::setActiveWindow 被废弃时一起来的）。以前装了 Qt 6.4 的私有头文件时 WidgetTreeInput_qt.cpp 编不过（0.8.0 起就是这样，Forrest 2026-12-01 发现）；现在低于 6.5 时 CMake 说 "WidgetTreeInputQt left out (needs Qt 6.5 or later, this is …)"，`COWKIT_ORIGINALS_WIDGET_TREE_INPUT` 是 OFF。
- 测试：StringFunctionsTest 加 trimAsJuce；PathFunctionsTest 加 lonePointCountsInBounds；GraphicsFunctionsTest 加 fillAllFillsTheClip。cowkit_juce_qt_tests 还是 14 个类，155 项。

## 0.18.0（2026-12-01）：Vital 1.0.6.36 要的 JUCE 部件；修 fillPath 的填充规则
- **ColourFunctions_qt**：`withSaturation`、`getBrightness`（JUCE 的 HSB：先从 8 位 RGB 算色相、饱和度、亮度，再用 JUCE 自己的取整换回来；QColor 的 HSV 取整不一样）、`getPerceivedBrightness`（照 JUCE 先算平方再乘系数——写成 0.241f * r * r 末位会不一样，对照时查出来的）、`contrasting(amount)`。
- **GraphicsFunctions_qt**：`expanded` / `reduced` 加横竖分开的版本（JUCE Rectangle<float> 的）。**修 bug**：`fillPath` 从 0.13.0 起一律用非零填充，设成奇偶填充的路径（JUCE 的 setUsingNonZeroWinding (false)）会丢掉洞；现在照路径自己的填充规则。Vital 以前搬过的文件都用非零填充，没有画错过；1.0.6.36 的 BendSection 是第一个用奇偶填充的，interface_check 查出来的。
- **新 juce_graphics/geometry/RectangleFunctions_qt.h**（只有头文件）：JUCE Rectangle<int> 的 getRight、getBottom、getCentreX / Y、getCentre、withLeft / Right / Top / Bottom、withWidth / Height、removeFromTop / Bottom / Left / Right、expanded、reduced、translated、isEmpty、getUnion，用在 QRect 上。QRect 的 right() / bottom() 是最后一格（x + 宽 − 1），JUCE 的是 x + 宽；with... 的夹法也照 JUCE。Vital 剩下的界面文件里这些一共用了二十多处。
- **新 juce_gui_basics/buttons/ShapeButton_qt.h / .cpp**：JUCE 的 ShapeButton（setShape、setColours、setOnColours、shouldUseOnColours、setOutline、setBorderSize、paintButton）。JUCE 的 BorderSize<int> 用 QMargins；component effect 用 Qt 的 graphicsEffect。Vital 在 voice、lfo、oscillator、sample 分区和 incrementer_buttons 里把它当看不见的点击区（黑色、空形状）。
- **新 juce_gui_basics/buttons/HyperlinkButton_qt.h / .cpp**：JUCE 的 HyperlinkButton（textColourId、setFont、setURL、changeWidthToFitText、setJustificationType、clicked 开网址）。JUCE 的 URL 在这里是字符串：'?' 前那段不是空的才算 well formed，提示文字是那一段。NOT PORTED YET：打开时参数重新编码（照原样打开）；下划线（CowKit 的 drawText 不画下划线——Vital 唯一的 HyperlinkButton 设的字体不带下划线）。
- **FileFunctions_qt**：`deleteFile`、`deleteRecursively`（照 JUCE：不存在算删了；文件夹只在空的时候删；Linux / Mac 上链接本身删掉，Windows 上指向文件夹的链接当文件夹删；deleteRecursively 先删里面的、隐藏的也删，指向文件夹的链接不跟进去，除非 follow_symlinks）。
- 测试：ColourFunctionsTest 加 hsbAsJuce、contrastingAsJuce；ButtonTest 加 shapeButtonAsJuce、shapeButtonClicks、hyperlinkButtonAsJuce；GraphicsFunctionsTest 加 fillPathKeepsFillRule；PathFunctionsTest 加 rectangleFunctionsAsJuce；FileFunctionsTest 加 deleteRecursivelyAsJuce。cowkit_juce_qt_tests 还是 14 个类，152 项。

## 0.17.0（2026-12-01）：Vital 1.0.6.35 的 popup_browser 要的 JUCE 函数；cowkit_original 改名 cowkit_originals
- **改名**（Forrest 2026-12-01："之后 管 cowkit_original叫 cowkit_originals"）：文件夹 `cowkit_original/` → `cowkit_originals/`，命名空间 `cowkit::original` → `cowkit::originals`，库 `cowkit_original` → `cowkit_originals`，开关 `COWKIT_ORIGINAL` → `COWKIT_ORIGINALS`，宏和 CMake 选项 `COWKIT_ORIGINAL_RHI` / `_WIDGET_TREE_INPUT` / `_XCB` / `_WIN11` → `COWKIT_ORIGINALS_…`，头文件保护符跟着改，测试程序 `cowkit_original_tests` → `cowkit_originals_tests`，文件头模板 `tools/cowkit_original_header.txt` → `cowkit_originals_header.txt`。这份记录和 TESTS 里以前版本的段落保留当时的名字。用正则（包括前面紧挨着字母的，比如 `-DCOWKIT_ORIGINAL_WIN11`）查过，除了历史记录没有旧名字了。
- **ColourFunctions_qt**：`darker(colour, amount)`、`brighter(colour, amount)`——JUCE Colour::darker / brighter：系数 `1 / (1 + amount)`，结果截成 uint8（不四舍五入），alpha 不变。
- **StringFunctions_qt**：`toLowerCase`、`toUpperCase`——JUCE String::toLowerCase / toUpperCase 是 C 区域设置下的 towlower / towupper，只改 ASCII 字母（glibc 上从 1 到 0x2FFF 逐个核对过）；QString::toLower 会改所有字母，排序和过滤就和 JUCE 不一样。
- **新文件 juce_core/files/FileFunctions_qt.h / .cpp**（JUCE File、DirectoryIterator 的这些，用在 QFileInfo 上）：
  - `TypesOfFileToFind`（findDirectories 1、findFiles 2、findFilesAndDirectories 3、ignoreHiddenFiles 4）、`areFileNamesCaseSensitive()`（只有 Linux 是 true）。
  - `getFullPathName`：照 JUCE 的 parseAbsolutePath——removeEllipsis（JUCE 自己的规矩："/.." 连 "//" 中间的空段也去掉，最后一段是 "." 或 ".." 时留着）、normaliseSeparators（UNC 的 "\\" 保留）、去掉结尾的分隔符；变成相对路径的照 JUCE 接到当前文件夹后面。QDir::cleanPath 的结果和 JUCE 有好几处不一样，所以照 JUCE 重写。
  - `isSameFile`：JUCE File::operator== 比完整路径：Windows、Mac 不分大小写（ASCII），Linux 分。
  - `getFileNameWithoutExtension`：照 JUCE 在完整路径上算（最后一个点在最后一个分隔符后面才算扩展名）。
  - `findChildFiles`、`getNumberOfChildFiles`：JUCE 的 DirectoryIterator——通配符用 ';' 或 ',' 分开（引号里的不拆）；只有一个通配符又不往下找时交给系统（不分大小写，同 JUCE 用 fnmatch FNM_CASEFOLD / FindFirstFile），否则用 JUCE 的 matchesWildcard（Linux 分大小写）；隐藏文件也算，除非 ignoreHiddenFiles；只有点的名字跳过；文件夹遇到就进去（要文件夹的话先给出它）。
  - `matchesWildcard`：JUCE 的，只认 '*' 和 '?'（"**" 对 "" 是 false，照 JUCE）。
  - `revealToUser`：Windows SHOpenFolderAndSelectItems（选中它）；Linux 打开文件夹本身，文件则打开它所在的文件夹（JUCE 一样）；macOS NOT PORTED YET。Windows 上 cowkit_juce_qt 多连 shell32。
- **GlyphArrangement_qt**：`getStringWidth(font, text)`——JUCE Font::getStringWidth = ceil(getStringWidthFloat)。
- **ScrollBar_qt**：`cancelPendingUpdate()`——JUCE 的 AsyncUpdater::cancelPendingUpdate：还没送出去的异步通知不送了（Vital 的列表改了范围以后马上取消，免得滚动条回头把位置改回去）。
- **ComponentFunctions_qt**：`setInterceptsMouseClicks(component, allow_clicks, allow_clicks_on_children)`：
  - (false, false)：`WA_TransparentForMouseEvents`，它和它里面的都点不中（QWidget::childAt 跳过它）。
  - (false, true)：它自己点不中、子控件点得中。Qt 没有这个，做法是给它一个遮罩 = 点得中的子控件的并集：一个叫 "cowkit_clicks_on_children_only" 的 QObject 子对象看着它（加 / 删子控件、改大小、显示）和每个子控件（移动、改大小、显示 / 隐藏），有变化就重算。没有点得中的子控件时遮罩是 (-1, -1, 1, 1)（Qt 把空的 QRegion 当"不要遮罩"）。QWidget::childAt 和鼠标事件都照遮罩。
  - (true, false)：NOT PORTED YET，当 (true, true)（Vital 没用到）。
- **已知问题**（0.16.0 起就有，Forrest 发现）：装了 Qt 6.4 的私有头文件时 `WidgetTreeInput_qt.cpp` 编不过；没装私有头文件（不编它）、或者 Qt 6.12 都没事。下一版在 CMake 里给 WidgetTreeInputQt 加 Qt 版本下限。
- 测试：ColourFunctionsTest 加 darkerAsJuce、brighterAsJuce；StringFunctionsTest 加 caseAsciiOnly、caseAsThisCLibrary；新的 FileFunctionsTest（11 项）；GlyphArrangementTest 加 stringWidthRoundedUp；ViewportTest 加 scrollBarCancelPendingUpdate；ComponentHierarchyTest 加 clicksOnChildrenOnly。cowkit_juce_qt_tests 现在 14 个类。

## 0.16.0（2026-12-01）：按来源分层（Vital 1.0.6.34）
Forrest 2026-11-30 定的新结构（"按来源分层，各自能开关"；"cowkit_juce 里面再有 juce_gui juce_midi 这样的子目录"；原创的放 "cowkit_original"；放进别的项目时"跟 samtools 那样也带上版本号"），这一版只搬文件、改路径和名字，**代码一行没改**：

- **目录**：`include/cowkit/<midi、gui、ui……>/` 和 `src/` 拆成 `cowkit_juce/` 和 `cowkit_original/`，.h 和 .cpp 放在一起（JUCE 的模块也是这样）。cowkit_juce 的子目录照 JUCE 6.0.5 源码里这个类所在的模块和文件夹（`juce_audio_basics/midi/`、`juce_gui_basics/layout/`……，逐个在 Vital 带的 JUCE 源码里查过）；cowkit_original 按用途分 theme、settings、rhi、window、input。测试放进各层的 `tests/`。上周提议 ListenerList 放 juce_events，查 JUCE 源码它在 `juce_core/containers/`，照 JUCE 放。
- **include**：`#include <cowkit_juce/juce_audio_basics/midi/MidiMessage.h>`、`#include <cowkit_original/theme/UiTheme_qt.h>`（CMake 把 CowKit 的根目录加进头文件路径）。
- **命名空间**：`cowkit::` 分成 `cowkit::juce::` 和 `cowkit::original::`（C++17 的 `namespace cowkit::juce {`）。以后的层照这个：`cowkit::motif`、`cowkit::vcl`……，不同框架同名的类（Button、Path、Font）不会撞。两层没有同名的东西（搬家脚本查过）。
- **库和开关**：`cowkit` → `cowkit_juce`（只用标准库的），`cowkit_gui` → `cowkit_juce_qt`（带 `_qt` 的），`cowkit_ui` → `cowkit_original`。开关 `COWKIT_GUI` / `COWKIT_UI` 换成 `COWKIT_JUCE`（默认开）、`COWKIT_QT`、`COWKIT_ORIGINAL`。**`COWKIT_QT` 是我加的**（Forrest 定的是"每个来源一个开关、按 `_qt` 分库"）：一个总开关管所有层的 `_qt` 那半，以后 cowkit_gtk 之类也有只用标准库和要 Qt 的两半，不用每层再开一个；不用 Qt 的项目关掉它就只编标准库的部分。
- **宏**：`COWKIT_UI_RHI` → `COWKIT_ORIGINAL_RHI`，`COWKIT_UI_WIDGET_TREE_INPUT` → `COWKIT_ORIGINAL_WIDGET_TREE_INPUT`，`COWKIT_UI_XCB` → `COWKIT_ORIGINAL_XCB`，`COWKIT_WIN11` → `COWKIT_ORIGINAL_WIN11`（CMake 选项和编译宏都是）；从 Consed 搬来的几个头文件的保护符 `COWKIT_UI_…_H` → `COWKIT_ORIGINAL_…_H`。前缀还是 `COWKIT_`（不用 CK_，和 PKCS#11 撞）。运行时的环境变量（`COWKIT_UI_THEME` 等，UiSettings 的前缀加 `UI_THEME`）不是层名，没改。
- **测试程序**：`cowkit_tests` → `cowkit_juce_tests`，`cowkit_gui_tests` → `cowkit_juce_qt_tests`，`cowkit_ui_tests` → `cowkit_original_tests`（original 测试里设的程序名跟着改）。consed_diff 不变。
- **文件头**：`tools/cowkit_header.txt` / `cowkit_gui_header.txt` / `cowkit_ui_header.txt` → `cowkit_juce_header.txt`（"只用 C++ 标准库"）/ `cowkit_juce_qt_header.txt`（"_qt，要 Qt"）/ `cowkit_original_header.txt`；95 个文件的文件头整段换成新的，6 个带自己出处说明（来自 Vital 移植）的只把层名换掉。按文件名核对过：不带 `_qt` 的文件都是标准库那段，带 `_qt` 的都是 Qt 那段。
- **工具**：`tools/move_from_consed/move.py` 改成按新布局写（cowkit_original/<用途>/、cowkit::original、COWKIT_ORIGINAL_ 宏）；文件从 0.3.0 以后改过，所以它是"当时怎么搬的"的记录，不是重新生成的办法。`tools/qt_namespace_check.py` 只改了开头的说明。
- 顺手改的文档错：cowkit_ui 文件头写 "HDR window: Qt 6.6 or later"，CMake 一直要 6.7，改成 6.7；README 的 Windows 步骤说 gui 测试是 10 个类，0.15.0 起是 13 个；README 的 cowkit_ui 表没有 0.11.0 的 NativeWindowVisibility，补上。
- 留着的毛病（只搬不改）：`Basics_qt.h` 其实只用标准库，名字却带 `_qt`；里面的 `roundToInt` 在 JUCE 里属于 juce_core/maths，`NotificationType` 属于 juce_events/messages，放在后者。以后别的文件只要其中一个时再拆。

### 新旧路径
| 0.15.2 | 0.16.0 |
|---|---|
| `cowkit/audio/AudioBuffer.h` | `cowkit_juce/juce_audio_basics/buffers/AudioBuffer.h` |
| `cowkit/midi/MidiMessage.h` | `cowkit_juce/juce_audio_basics/midi/MidiMessage.h` |
| `cowkit/midi/MidiBuffer.h` | `cowkit_juce/juce_audio_basics/midi/MidiBuffer.h` |
| `cowkit/midi/MidiKeyboardState.h` | `cowkit_juce/juce_audio_basics/midi/MidiKeyboardState.h` |
| `cowkit/midi/MidiRPNDetector.h` | `cowkit_juce/juce_audio_basics/midi/MidiRPNDetector.h` |
| `cowkit/midi/MPEZoneLayout.h` | `cowkit_juce/juce_audio_basics/mpe/MPEZoneLayout.h` |
| `cowkit/plugin/VST3WrapperState.h` | `cowkit_juce/juce_audio_plugin_client/VST3/VST3WrapperState.h` |
| `cowkit/events/ListenerList.h` | `cowkit_juce/juce_core/containers/ListenerList.h` |
| `cowkit/text/NaturalStringCompare.h` | `cowkit_juce/juce_core/text/NaturalStringCompare.h` |
| `cowkit/gui/StringFunctions_qt.h` | `cowkit_juce/juce_core/text/StringFunctions_qt.h` |
| `cowkit/gui/Basics_qt.h` | `cowkit_juce/juce_events/messages/Basics_qt.h` |
| `cowkit/gui/ColourFunctions_qt.h` | `cowkit_juce/juce_graphics/colour/ColourFunctions_qt.h` |
| `cowkit/gui/GraphicsFunctions_qt.h` | `cowkit_juce/juce_graphics/contexts/GraphicsFunctions_qt.h` |
| `cowkit/gui/DropShadow_qt.h` | `cowkit_juce/juce_graphics/effects/DropShadow_qt.h` |
| `cowkit/gui/GlyphArrangement_qt.h` | `cowkit_juce/juce_graphics/fonts/GlyphArrangement_qt.h` |
| `cowkit/gui/PathFunctions_qt.h` | `cowkit_juce/juce_graphics/geometry/PathFunctions_qt.h` |
| `cowkit/gui/Button_qt.h` | `cowkit_juce/juce_gui_basics/buttons/Button_qt.h` |
| `cowkit/gui/ComponentColours_qt.h` | `cowkit_juce/juce_gui_basics/components/ComponentColours_qt.h` |
| `cowkit/gui/ComponentFunctions_qt.h` | `cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h` |
| `cowkit/gui/Drawable_qt.h` | `cowkit_juce/juce_gui_basics/drawables/Drawable_qt.h` |
| `cowkit/gui/ModifierKeys_qt.h` | `cowkit_juce/juce_gui_basics/keyboard/ModifierKeys_qt.h` |
| `cowkit/gui/ScrollBar_qt.h` | `cowkit_juce/juce_gui_basics/layout/ScrollBar_qt.h` |
| `cowkit/gui/Viewport_qt.h` | `cowkit_juce/juce_gui_basics/layout/Viewport_qt.h` |
| `cowkit/gui/LookAndFeel_qt.h` | `cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.h` |
| `cowkit/gui/BubbleComponent_qt.h` | `cowkit_juce/juce_gui_basics/misc/BubbleComponent_qt.h` |
| `cowkit/gui/MouseWheelDetails_qt.h` | `cowkit_juce/juce_gui_basics/mouse/MouseWheelDetails_qt.h` |
| `cowkit/gui/Slider_qt.h` | `cowkit_juce/juce_gui_basics/widgets/Slider_qt.h` |
| `cowkit/ui/WidgetTreeInput_qt.h` | `cowkit_original/input/WidgetTreeInput_qt.h` |
| `cowkit/ui/rhiCornerSwitch_qt.h` | `cowkit_original/rhi/rhiCornerSwitch_qt.h` |
| `cowkit/ui/rhiHdr_qt.h` | `cowkit_original/rhi/rhiHdr_qt.h` |
| `cowkit/ui/rhiPerfOverlay_qt.h` | `cowkit_original/rhi/rhiPerfOverlay_qt.h` |
| `cowkit/ui/UiSettings_qt.h` | `cowkit_original/settings/UiSettings_qt.h` |
| `cowkit/ui/CowcatBlue_qt.h` | `cowkit_original/theme/CowcatBlue_qt.h` |
| `cowkit/ui/UiTheme_qt.h` | `cowkit_original/theme/UiTheme_qt.h` |
| `cowkit/ui/NativeWindowVisibility_qt.h` | `cowkit_original/window/NativeWindowVisibility_qt.h` |
| `cowkit/ui/win11_qt.h` | `cowkit_original/window/win11_qt.h` |
| `src/ui/rhi_qt/` | `cowkit_original/rhi/rhi_qt/`（资源路径 `:/cowkit/rhi_qt/…` 不变） |
| `tests/*.cpp` | `cowkit_juce/tests/` |
| `tests/gui/` | `cowkit_juce/tests/qt/` |
| `tests/ui/`、`tests/consed_diff/` | `cowkit_original/tests/`、`cowkit_original/tests/consed_diff/` |

### 测试（全部和 0.15.2 一样）
- Linux Qt 6.12 Release、Debug：0 警告。三个测试程序 92 / 124 / 54 项，PASS / SKIP 的名单和 0.15.2 逐行相同。
- 机器码：30 个目标文件反汇编后（名字里的 `cowkit::juce::` / `cowkit::original::` 换回 `cowkit::`、去掉段名）和 0.15.2 逐字相同；HDR 着色器资源的数据和资源名逐字节相同。也就是说编出来的东西除了名字没有一点不同。
- qt_namespace_check：65 个文件全过，负对照照样报错。
- cowkit_original_tests 在 xcb 平台（xvfb）上：新旧两版结果相同（52 过、2 跳过）。
- consed_diff（Consed 29.2.5.60）：71,903 项 0 处不同；反面对照 743 处，和 0.15.2 一样。

## 0.15.2（2026-11-29）：Gemini 挑刺第一轮（核心 9 个文件）筛完改的（Vital 1.0.6.33）
Forrest 让 Gemini 把核心 9 个文件（midi 5、AudioBuffer、ListenerList、VST3WrapperState、NaturalStringCompare）挑了一遍刺，回复交给我筛（"以你的判断你看着改吧"）。每条都拿 CowKit 的代码和 JUCE 6.0.5 源码对过：Gemini 一共提了 40 来条，**真问题 1 个**（越界读，JUCE 也有），另有 5 处是只在错误输入下才碰到的未定义行为或边界，顺手堵上；其余照 JUCE（有意一致）或不成立，不改。

### 改了的
- **VST3WrapperState：.vstpreset 的块偏移加大小会绕回（真 bug，越界读）**。loadVST3PresetFile 查"偏移 + 大小 ≤ 文件大小"，两个都是从文件里读的 64 位数；偏移接近 2^64 时加起来绕回成小数，检查通过，块从数据**前面**读。ASan 证实（heap-buffer-overflow）。坏掉的或故意做的 .vstpreset 能让宿主崩掉。JUCE 6.0.5 的写法一样有这个洞（`chunkOffset + chunkSize` 再转 uint64）。改成偏移和大小分别和文件比，加法不会绕回。合法文件读法完全不变。
- VST3WrapperState：JUCE 私有数据的大小也是从数据里读的，"大小 + 31 > 总长"同样会绕回（Gemini 没提到，查这条时看到的）。算过不会越界（绕回以后剩下的长度还在数据里），但读进去的不是插件的状态；改成不做加法的比较，这种数据不加载。
- VST3WrapperState：五个读的函数在 data 是空指针时当没有数据（返回 false / 不调 set_state）；createVST2CompatibleState 给空指针时当空状态。原来 size > 0 时会解引用空指针（Gemini 提的）。
- MidiBuffer::clear(start, n)：结尾 start + n 用 64 位算（Gemini 提的）。原来两个数加起来超过 int 时是有符号溢出（未定义行为）；UBSan 证实，而且结果是一个事件都没删。和 JUCE 的结果在不溢出时完全一样。
- MidiMessage(data, n)：data 是空指针时是空消息（Gemini 提的；JUCE 也会崩）。
- MidiMessage::floatValueToMidiByte：先把值夹到 0..1 再乘 127（Gemini 提的）。原来特别大的数交给 lrint 会超出 long（Windows 上 long 是 32 位），结果是实现定义的。0..1 之间和 JUCE 一样，一直到约 1600 万也和原来一样；更大的数现在是 0 或 127。NaN 照 JUCE 是调用者的事（JUCE 是断言）。
- MidiKeyboardState：now - 500 用 32 位无符号算再转回 int（和 JUCE 的毫秒计数器一样绕回），避免计数器刚变负的那 500 毫秒里的有符号溢出。

### 没改的（和理由）
- MidiBuffer：SysEx 会被截成 3 字节——文档里本来就写了不支持；Vital 用不到。"getMessageLengthFromFirstByte 返回负数会越界"——不会，它只返回 1、2、3。中间插入会挪动元素——和 JUCE 一样，ensureSize 预留了不分配。ensureSize 传接近 SIZE_MAX 会绕回——这种数本来就没意义，修了反而会抛异常。迭代器 traits、后置 ++——Forrest 上次定了不改。
- MidiMessage：pitchWheel 负数右移、短消息读 data_[2]、getChannel 对空消息、isNoteOn / isNoteOff 默认参数不对称——全和 JUCE 一样（JUCE 的 API 就是这样，Vital 照这个用）。
- MidiKeyboardState：音频线程拿锁、GUI 拿同一把锁——JUCE 和原版 Vital 都这样（锁住的时间很短），改它是改架构，不在这一轮。毫秒计数器 24.8 天绕回——和 JUCE 一样。num_samples ≤ 0——Vital 的 processBlock 在 0 个采样时不调它（原版就有 `if (total_samples)`）。原子和锁混用——JUCE 那边连原子都不是，CowKit 的更安全。
- VST3WrapperState：4 GB 以上截断、多个 Comp 块各调一次、参数 ID 的临时字符串、hashCode 的转换、denormaliseToMidiValue 的 NaN——全和 JUCE 一样或本来就没问题（临时字符串活到整个表达式结束；NaN 本来就得 0）。
- MPEZoneLayout：另一个区成员数变成 -1、NRPN 6 也认、改区时弯音范围回默认——全和 JUCE 一样，JUCE 的单元测试也是这么测的。
- MidiRPNDetector：发完不清 value 的 LSB、半套参数号、CC 120 / 121 不清状态——和 JUCE 一字不差（JUCE 的 resetValue 只在参数号变时调）。
- NaturalStringCompare："数字比较后游标没前进、又读一遍"——JUCE 的 stringCompareLeft / Right 也是按值传指针，结果一样（当年对照 600 万次 0 处不同），Gemini 自己也说结果对。Windows 上 wint_t 16 位、区域设置——JUCE 一样，注释里本来就写了。
- AudioBuffer：超过 32 个声道会分配——和 JUCE 一样，注释写了。没有移动构造——Vital 用不到。
- ListenerList：回调里删监听者、悬空指针——和 JUCE 一样，由调用方负责（注释写了）。

### 测试
- 新：VST3WrapperStateTest 的 vstPresetFileOffsetWraps、privateDataSizeWraps、nullData；MidiMessageTest 的 fromNullData、floatVelocityFarOutside；MidiBufferTest 的 clearNearIntMax。
- 反面对照（0.15.1 的源文件）：空指针那项崩（SIGSEGV）；偏移绕回 ASan 报越界读；大小绕回、私有数据绕回、INT_MAX 附近的 clear 结果都不对，UBSan 报有符号溢出。
- 随机（ASan + UBSan）：合法存档 3 × 20 万次，新旧代码交给 set_state 的字节逐个一样（摘要相同）；被改坏的存档 3 × 20 万次，新代码 0 报错，旧代码第一个种子就越界。
- 和 JUCE 6.0.5 重跑当年的对照程序：MIDI 那组 3.23 亿项、0.4.0 那组 66 万项，0 处不同。

## 0.15.1（2026-11-29）：AudioBuffer、MidiBuffer、ListenerList 的几处（Vital 1.0.6.31）
Forrest 找人（Gemini）看了 AudioBuffer.h、ListenerList.h、MidiBuffer.h，改了前两个文件、列了 MidiBuffer 的三条（筛过）。这一版收进来，有的照他的改，有的在他的基础上再改了。
- **AudioBuffer**（Forrest 改的，收了）：
  - 引用别人声道的构造函数：空的指针数组算 0 个声道，负的声道数、采样数算 0（和 setSize 一样）。原来是未定义行为。
  - 注释写明 getReadPointer / getWritePointer 不查范围（JUCE 的 Release 版也不查，音频线程每块都调）。
  - 去掉没用的 `#include <cstring>`。
- **AudioBuffer**（我在他的基础上再改的）：
  - **32 个声道以内的声道指针放在对象里面**（JUCE 的 preallocatedChannelSpace），超过 32 才放 vector。原来每建一个 AudioBuffer 就在堆上分配一个放指针的 vector；Vital 的 VST3 process 每块都在音频线程上建一个包宿主声道的 AudioBuffer，**每块分配一次**（1.0.6.26 修 process 的分配时漏了这一个）。现在 2 个声道建 10 万次，0 次分配（数过）。
  - 因为指针现在是 `Type**`，Forrest 那版的 `static_cast<size_t>` 用不上了，去掉了，注释里那句一起去掉。
  - 构造函数里复制指针用循环，不用 std::copy：GCC 13 在空数组时报一个假的 -Wnonnull（0 个声道根本不复制）。
- **ListenerList**（Forrest 改的，收了）：getListeners() 的注释写明它是名单本身，调 listener 时名单可能变，要用 call()。代码没改。
- **MidiBuffer**（Forrest 列的三条）：
  1. MidiMessageMetadata 的三个成员有初始值（data = nullptr、numBytes = 0、samplePosition = 0），和 JUCE 一样。
  2. 注释写明：data 指着缓冲区里面，addEvent、clear、ensureSize 以后可能失效；getMessage() 是复制（MidiMessage 把字节存在自己里面，查过），之后照样能用。
  3. **ensureSize 改成照 JUCE 按字节数**（原来是事件数）。JUCE 一个事件存 4 字节时间 + 2 字节长度 + 消息本身，1 字节的消息最少 7 字节，所以预留 字节数 / 7（往上取整）个事件：JUCE 不用分配的，这边也不用。Vital 的 prepareToPlay 照原版传 2048（字节），预留 293 个事件（原来 2048 个，多占 14 KB）。
  4. 没改（Forrest 定的）：迭代器的 traits、后置 ++、getNumEvents() 返回 int。
- 测试：AudioBufferTest 加 referNullOrNegative、manyChannels（40 个声道：自己分配、引用别人、再缩回 2 个）；MidiBufferTest 的 ensureSizeAvoidsReallocation 改成按字节（3 字节的 9 字节一个、1 字节的 7 字节一个都不重新分配），加 metadataDefaultsAndCopy（初始值；getMessage 复制以后，缓冲区挪了、清了照样对）。

## 0.15.0（2026-11-29）：ScrollBar、Viewport（Vital 1.0.6.30）
Vital 的 ModulationMatrix 用 JUCE 的 Viewport 装 64 行调制、用自己的 OpenGlScrollBar（派生自 JUCE 的 ScrollBar）滚它。Vital 1.0.6.14 当时打算 "Viewport → QScrollArea"；做到这里看，原版直接改写 Viewport 的 mouseWheelMove、visibleAreaChanged，用 ScrollBar 的 double 范围和 Listener，QScrollArea / QScrollBar 的整数范围和信号都对不上，所以照 JUCE 做进 CowKit。
- 新文件 `cowkit/gui/ScrollBar_qt.h` / `.cpp`：`cowkit::ScrollBar : QScrollBar`（Qt 的那个画、拖，范围照 JUCE 记成 double，再同步成 Qt 的整数）。
  - `setRangeLimits(min, max, 通知)`、`setCurrentRange(start, size, 通知)`（JUCE 的返回 void）、`setCurrentRangeStart`、`getCurrentRangeStart / Size`、`getMinimumRangeLimit / getMaximumRangeLimit`、`setSingleStepSize`（默认 0.1）、`moveScrollbarInSteps / InPages`、`scrollToTop / Bottom`。范围的算法照 JUCE 的 Range（movedToStartAt、movedToEndAt、constrainRange 用 jlimit），double 的末位都一样。
  - 通知：`Listener::scrollBarMoved(ScrollBar*, double)`；默认 sendNotificationAsync（下一轮事件循环才送，几次合成一次），`handleUpdateNowIfNeeded()` 马上送，和 JUCE 的 AsyncUpdater 一样。
  - 显示：`setAutoHide`（默认开：范围放得下就藏）和用户的 `setVisible`（JUCE 的 userVisibilityFlag，**默认 false**，和 JUCE 一样）；没有父控件时不显示（Qt 里会变成一个窗口）。
  - 滚轮：虚的 `mouseWheelMove(QWheelEvent*, MouseWheelDetails)`，照 JUCE（10 × delta、至少 1 步、× singleStep）。
- 新文件 `cowkit/gui/Viewport_qt.h` / `.cpp`：`cowkit::Viewport : QWidget`。
  - `setViewedComponent(控件, deleteWhenNoLongerNeeded = true)`、`getViewedComponent`；`setViewPosition`、`setViewPositionProportionately`；`getViewPosition / X / Y / Width / Height`（照 JUCE 是上次算出的可见区域）、`getMaximumVisibleWidth / Height`、`canScrollVertically / Horizontally`。
  - `setScrollBarsShown(竖, 横, 允许竖滚, 允许横滚)`、`setScrollBarPosition`、`setScrollBarThickness`（≤ 0 是 LookAndFeel_V4 的 8）、`setSingleStepSizes`（默认 16）、`getVerticalScrollBar / getHorizontalScrollBar`。
  - 虚函数 `visibleAreaChanged(QRect)`、`viewedComponentChanged`、`mouseWheelMove`、`resized`；`useMouseWheelMoveIfNeeded`。
  - JUCE 的 updateVisibleArea、viewportPosToCompPos 一行一行照搬。看着的控件挪了、改了大小（事件过滤器）就重算；**没显示的控件 Qt 不给挪动事件**，所以 setViewPosition 自己也直接重算一次。JUCE 的 Rectangle::contains 对空矩形和 Qt 的 QRect::contains 不一样，用自己的。
  - 不做：键盘滚动（Viewport 不拿焦点）、拖着滚（JUCE 的 ScrollOnDragEnabled）。
- 新测试 `ViewportTest`（cowkit_gui_tests 第 13 个类）：夹住和报告可见区域、内容挪回视图处、滚轮照 JUCE（一格 52 像素、Ctrl 不滚、很小的 delta 也滚 1 像素）、ScrollBar 的范围照 JUCE、通知是异步的、交给它的内容随它删。

## 0.14.3（2026-11-28）：addChildComponent / removeChildComponent 不再调到子控件改写的 setVisible（Vital 1.0.6.27）
Vital 的 Overlay 改写了 setVisible（显示、隐藏时告诉它的 listener）。interface_check 查出：addAndMakeVisible 一次，它的 listener 听到"hidden、shown"两次，JUCE 只有"shown"一次。原因：
- addChildComponent 为了让没显示过的子控件照 JUCE 保持不可见，调了 `child->setVisible(shown)`，这是虚函数，走到了子类改写的那个。JUCE 的 addChildComponent 根本不调 setVisible。改成调 Qt 自己的 `child->QWidget::setVisible(shown)`（不经过改写）。
- removeChildComponent 里 Qt 的 setParent(nullptr) 会通过虚函数 hide() 把显示着的子控件藏起来，也走到改写的 setVisible；JUCE 的 removeChildComponent 也不调。改成先用 Qt 自己的 setVisible(false) 藏起来再 setParent（没有父控件的控件不能还显示着，那就成了一个窗口）。
- addAndMakeVisible 照旧调虚的 setVisible(true)，和 JUCE 一样。
- 新测试 ComponentHierarchyTest::setVisibleOverrideAsJuce：addChildComponent 不调、addAndMakeVisible 调一次 true、显示着挪到别的父控件不调、拿出来不调（藏起来、没有父控件）。
- 和 JUCE 还有一处不同，照旧（这一版没改）：JUCE 拿出来的子控件还记着"可见"，再 addChildComponent 时会显示；CowKit 拿出来就藏了，再放进去是不可见的，要 addAndMakeVisible。现在 Vital 里没有依赖这一点的地方。

## 0.14.2（2026-11-28）：-ffast-math 下的 NaN 和无穷大（Vital 1.0.6.25）
Vital 在 Linux 上用 -ffast-math 编（原版的设置），CowKit 作为它的子目录也这样编。在 Vital 里编的那份 cowkit_gui_tests 有一项挂了（1.0.6.22 起就挂；那一版我只在单独编的 CowKit 里跑了 12 个，没在 Vital 里跑，漏看了）。查下来是两件事：
- **getDoubleValue("inf") 返回最大的有限数，不是无穷大**（库的问题）：GCC 在 -ffast-math（-ffinite-math-only）下把 `numeric_limits<double>::infinity()` 编成最大有限数。先试了按位拼出无穷大，GCC 照样折成最大有限数；改成这一个文件用 `-fno-finite-math-only` 编（CMake 的文件属性，只对 GCC / Clang），代码照旧用 numeric_limits。单独编、在 Vital 里编都对了。
- 测试里的 `std::isnan` 在 -ffast-math 下被当成永远 false：改成按位判断 NaN 和无穷大。
- MSVC 的 /fp:fast 不这样做，Windows 上 1.0.6.22 这几项过了。

## 0.14.1（2026-11-28）：Windows 上第一次跑出来的两处测试错误（Vital 1.0.6.23）
只改测试，库的代码没动。
- `NativeWindowVisibilityTest`（0.11.0 起）：initTestCase / cleanupTestCase 原来整个包在 `#if defined(_WIN32)` 里。moc 拿不到编译器自己定义的 _WIN32（MSVC 不给 CMake 导出编译器的预定义宏），没把它们当成测试函数，QtTest 就没调，窗口类没注册，两个 Windows 测试建不出窗口（`top != nullptr` 挂）。现在两个函数总是声明，Windows 的部分放在函数里面；注册窗口类也查返回值。Windows 上这一类以前从没跑过。
- `GraphicsFunctionsTest`：roundedRectanglePath、ellipses 里两处按 float 算的期望值改成差在 1e-5 以内就算对——MSVC 和 GCC 对 `20 + 5 * 0.45f` 舍入不一样（22.25 / 22.2499999）。

## 0.14.0（2026-11-28）：Slider 的 JUCE 鼠标回调和画法、数字和字符串、parentHierarchyChanged、椭圆（Vital 1.0.6.22）
Vital 的 SynthSlider 派生自 JUCE 的 Slider，重写它的鼠标回调、让 look-and-feel 画它、用 JUCE 的数字转字符串；它找所在分区靠 JUCE 的 parentHierarchyChanged。
- **Slider 的鼠标改成 JUCE 的回调**（和 0.12.0 的 Button 一样）：`mouseDown` / `mouseDrag` / `mouseUp` / `mouseDoubleClick` / `mouseWheelMove` / `mouseEnter` / `mouseExit` / `mouseMove` 是同名的虚函数，参数是 Qt 的事件；Slider 的 Qt 事件函数照 JUCE 鼠标源的规矩调它们（按着一个键再按别的不算按下、还有键按着时松开不算松开、没按键的移动是 mouseMove）。**双击的时机改了**：Qt 的双击事件（代替第二次按下）当第二次 mouseDown，JUCE 的 mouseDoubleClick 在第二次松开之后才来（JUCE 的 Component::internalMouseUp 就是这样）——0.13.0 以前派生类重写 Qt 的事件函数、双击在第二次按下时就回默认值。（Vital 1.0.6.15 的计划写的是"重写 Qt 的事件函数"，这一版改掉了，原因：SynthSlider 的 mouseDown / mouseUp / mouseDoubleClick 都要先调 Slider 的再做自己的事，顺序要和 JUCE 一样。）新的 `isMouseButtonDown()`、`isMouseOverOrDragging()`。滚轮：wheelEvent 先 ignore（JUCE 的组件不用就交给父组件），用了才 accept。
- **Slider::resized 是虚函数**（JUCE 的就是）：resizeEvent 调它，派生类重写后照 JUCE 先调 Slider 的。
- Slider 加 JUCE 的 `ColourIds`（同样的数）、`Slider::LookAndFeelMethods`（drawLinearSlider、drawRotarySlider）、公开的 `paint(QPainter&)`（JUCE 的 Slider::paint：look-and-feel 是 LookAndFeelMethods 时照 JUCE 的位置调它；LinearBar 再在 textBoxOutlineColourId 画 1 像素的框）；paintEvent 开抗锯齿调它。
- 新文件 `cowkit/gui/StringFunctions_qt.h` / `.cpp`：`stringFromDouble(n)` = JUCE 的 String(double)（也给 float 用）、`stringFromDouble(n, d)` = String(double, d)；`getDoubleValue(text)` = String::getDoubleValue（JUCE 自己的读法：nan / inf、18 位有效数字、指数；用 C 区域设置，不跟程序的区域设置走）。**照 JUCE 的两个怪处**：String(double) 写进 48 个字符的缓冲区，超长的定点数被截断（1e60 保留两位小数写出 48 位）；"-inf" 读成正无穷。Slider 的 getValueFromText 改用它。
- 新文件 `cowkit/gui/BubbleComponent_qt.h`：只有 JUCE BubbleComponent 的名字——`BubblePlacement`（above 1、below 2、left 4、right 8）和两个 ColourIds。气泡本身不做（Vital 的数值气泡由 FullInterface 画，还没移植）。
- 新文件 `cowkit/gui/MouseWheelDetails_qt.h`：JUCE 的 MouseWheelDetails，从 QWheelEvent 照 JUCE 的 Windows 代码算 deltaX / deltaY（角度的一半、限在 ±1000、除以 256）；isSmooth 在 Windows、Linux 上是 false（和 JUCE 一样），Mac 上有像素增量（触控板）时是 true；isReversed、isInertial。
- `ComponentFunctions_qt.h`：**JUCE 的 parentHierarchyChanged**。Qt 只告诉控件自己的父控件变了（QEvent::ParentChange）；JUCE 在一个组件放进或拿出父组件时，告诉它和它里面所有的组件（internalHierarchyChanged），这样深处的组件才能找到它要找的外层。`addChildComponent`、`addAndMakeVisible` 和新的 `removeChildComponent` 发 `parentHierarchyChangedEvent()`（一个普通 QEvent，马上送到）：先给这个控件，再给它的子控件，从最上面的往下（JUCE 从列表末尾往前），每个再给自己的子控件；处理时控件被删了就停。`addChildComponent` 照 JUCE 先从旧的父控件拿出来（那也会告诉它一次）。普通的 setParent 不发。想要 JUCE 的 parentHierarchyChanged 的控件在 event() 里处理这个事件。ComponentListener 的 componentParentHierarchyChanged 不做。
- `PathFunctions_qt.h` 加 `addEllipse`（JUCE 的：从顶上开始顺时针四段曲线，控制点 0.55——QPainterPath::addEllipse 从右边开始、用 0.5523，照 JUCE 拆成直线以后边缘在别处）。`GraphicsFunctions_qt.h` 加 `fillEllipse`、`drawEllipse`（JUCE 的：正圆是外圈和内圈两个圆之间的环、奇偶填；别的椭圆描边）、`expanded` / `reduced`（JUCE 的 Rectangle<float>：角挪、大小最小到 0，QRectF::adjusted 会变成负的）、`strokePath(g, path, QPainterPathStroker, brush)`（JUCE 的 PathStrokeType(粗细, 连接, 端头)，先照 JUCE 拆曲线）。
- 测试：cowkit_gui_tests 12 个类（加 StringFunctionsTest 5 个函数、ComponentHierarchyTest 6 个函数；SliderTest 加 paint 和 look-and-feel、JUCE 鼠标回调的顺序和虚的 resized；GraphicsFunctionsTest 加椭圆；doubleClickAndAltClick 改成松开以后才回默认值）。

## 0.13.0（2026-11-28）：JUCE 的画法函数、DropShadow、子控件的"总在最上"（Vital 1.0.6.21）
Vital 的 SynthSection 是第一个真正用 JUCE Graphics 画东西的类（圆角矩形、描边、渐变、阴影），QPainter 有的照用 Qt，画法和 JUCE 不一样的进 cowkit_gui。
- 新文件 `cowkit/gui/GraphicsFunctions_qt.h` / `.cpp`：自由函数，第一个参数 QPainter，颜色或渐变作 QBrush 参数（JUCE 存在 Graphics 里；和 drawText 带字体一个道理）。都照 JUCE 一律平滑边缘（画的时候开抗锯齿、画完还原）。
  - `fillRoundedRectangle`、`drawRoundedRectangle`：JUCE 的 addRoundedRectangle 角（一段三次曲线，控制点在角长的 0.45 处），不是 QPainter::drawRoundedRect 的；描边照 PathStrokeType(thickness)：斜接、平头（QPen 默认是斜切、方头），斜接最多伸出 3 倍线宽。
  - `fillPath`、`strokePath`：**曲线照 JUCE 的 PathFlatteningIterator 拆成直线**（对半分到控制点离中点 0.6 设备像素以内，一段三条线），QPainter 自己拆得更细，大圆角上会差四分之一像素；描边也是先拆再描。WindingFill。
  - `drawRect`：四条边照 JUCE 切（先上下、再左右剩下的），合成一条路径一次填——JUCE 一次填整张矩形列表，两条边在同一个像素里相接时覆盖率相加；分开填会叠两次。
  - `fillRect`：浮点的平滑边缘；整数的落在整像素上。**宽或高 ≤ 0 时什么都不画**（JUCE 这样；QPainter::fillRect 会把负大小的矩形翻过来照样填——对照时查出来的）。
- `PathFunctions_qt.h` 加 `addRoundedRectangle`（三个重载，四个角可以各自不圆）。
- 新文件 `cowkit/gui/DropShadow_qt.h` / `.cpp`：JUCE 的 DropShadow::drawForPath——路径白色填进 8 位遮罩（四周大 radius + 1，只到画笔裁剪区再放宽 radius + 1），横竖各糊 2 × radius 次 JUCE 的三点平均（(左 + 自己 + 右 + 1) / 3，两头只跟一个邻居），再用颜色透过遮罩画。还有 `blurSingleChannelImage`。只做 drawForPath（Vital 只用这个）。
- `ColourFunctions_qt.h` 加 `withAlpha(colour, float)`（JUCE 的 floatToUInt8）。
- `ComponentFunctions_qt.h` 加 `setAlwaysOnTop` / `isAlwaysOnTop` / `toFront` / `addChildComponent` / `addAndMakeVisible`（父控件里的子控件）：JUCE 让标了"总在最上"的子控件留在没标的兄弟上面——标上时提到最前；没标的 toFront 停在标了的下面；新加的也放在标了的下面。Qt 的 raise、setParent 都直接放到最上，这几个照 JUCE 的顺序（Qt 的叠放顺序就是父控件 children 的顺序，最后的在最上）。addChildComponent 照 JUCE 保留子控件自己显不显示（QWidget::setParent 会把它藏起来；没被明说藏起来的子控件会跟着父控件显示，JUCE 的不会，所以照 JUCE 明确设成不显示），已经在这个父控件里就什么都不做。新文件 `src/gui/ComponentFunctions_qt.cpp`（以前全在头文件里）。
- 测试：cowkit_gui_tests 10 个类（加 GraphicsFunctionsTest 4 个函数）。

## 0.12.0（2026-11-28）：JUCE 的 Button / ToggleButton、ModifierKeys、ListenerList；两个颜色函数；findParentComponentOfClass（Vital 1.0.6.20）
Vital 的按钮（SynthButton 一家）派生自 JUCE 的 ToggleButton，处处靠它的规矩；Qt 的 QAbstractButton 规矩不一样（只在松开时点、没有"悬停"状态、没有按下就触发、切换和信号的顺序也不同），所以照 JUCE 的名字做进 cowkit_gui。Vital 1.0.6.14 的 CHANGES 14.2 原来定的是"ToggleButton → QAbstractButton"，这一版改掉了，原因就是上面这些。
- 新文件 `cowkit/gui/Button_qt.h` / `src/gui/Button_qt.cpp`：`cowkit::Button`、`cowkit::ToggleButton`（QWidget）。
  - 照 JUCE 做的：三种状态（normal、over、down）和它们什么时候变；松开时在按钮上才算点，`setTriggeredOnMouseDown` 按下就算；`setClickingTogglesState`（ToggleButton 默认开）；单选组（`setRadioGroupId`，同一个父控件里直接的子控件）；`setToggleState` 和它的两种通知；点击和状态的消息照 JUCE 的顺序——`clicked(modifiers)`、`Listener::buttonClicked`（后加的先调）、`onClick`；`buttonStateChanged`、`Listener::buttonStateChanged`、`onStateChange`——按钮在回调里被删了就停；`triggerClick`（稍后，按下的样子显示 100 毫秒）；回车键；自动连发（`setRepeatSpeed`）；画（JUCE 的 paint：`paintButton(g, isOver(), isDown())`，按下闪一下要画过一次才由计时器放开——Vital 的按钮不在屏幕上画，所以和 JUCE 一样会停在 down，直到鼠标再动）。
  - 鼠标：JUCE 的 mouseEnter / mouseExit / mouseDown / mouseUp / mouseDrag 是同名的虚函数，参数是 Qt 的事件；Button 的 Qt 事件函数照 JUCE 鼠标源的规矩调它们：一个键按着时再按别的键不算按下、还有键按着时松开不算松开、没按键的移动不是拖动。派生的按钮照 JUCE 那样重写同名函数、再调 Button 的。
  - 三参数的 `setToggleState(bool, NotificationType, NotificationType)` 和 JUCE 一样是 private（JUCE 6.0.5 里就是）。
  - **没有做的**（Vital 用不到）：ApplicationCommandManager 的命令（setCommandToTrigger）、快捷键（addShortcut）、把开关状态当 Value（getToggleStateValue）、相连的边（setConnectedEdges）、自动提示文字；ToggleButton 默认的画法（LookAndFeel_V4 的勾选框和字）：这里由同时派生自 `ToggleButton::LookAndFeelMethods` 的 look-and-feel 画，没有就不画。
- 新文件 `cowkit/gui/ModifierKeys_qt.h` / `src/gui/ModifierKeys_qt.cpp`：`cowkit::ModifierKeys`，JUCE 的标志位和函数名（isPopupMenu、isCommandDown、isShiftDown …）。Qt 把键和鼠标键分开（Qt::KeyboardModifiers、Qt::MouseButtons），`fromQt` 合成一个；`fromMouseEvent` 对松开的事件把松开的那个键也算上（JUCE 的 mouseUp 拿到的是松开之前的键）；`getCurrentModifiers` = JUCE 的 currentModifiers（上一个输入事件之后的键）。Mac 上 Qt 的 ControlModifier 是 Cmd、MetaModifier 是 Ctrl，照 JUCE 换过来；Windows、Linux 上 Qt 的 MetaModifier（Windows 键）不是 JUCE 的修饰键。Vital 里有 16 个文件用 `e.mods.isPopupMenu()`，以后都用它。
- 新文件 `cowkit/events/ListenerList.h`（核心库，只要标准库）：`cowkit::ListenerList`，JUCE 的调用顺序（后加的先调）和 JUCE 迭代器的做法：调的过程中名单可以变，有 bail-out checker 时它一说停就停。**照抄了 JUCE 的一个怪处**：回调里删掉了排在前面的监听者时，JUCE 从新的末尾接着调，可能跳过一个还没调的，也可能把刚调过的那个再调一次——对照程序查出来的，照 JUCE 做。
- 新文件 `cowkit/gui/ComponentFunctions_qt.h`：`findParentComponentOfClass<T>(widget)`（JUCE 的 Component::findParentComponentOfClass，往外找、到窗口为止：JUCE 里桌面上的组件没有父组件，Qt 的窗口（对话框、Vital 那棵不上屏的控件树）却可能还有父控件）；`BailOutChecker`（JUCE 的 Component::BailOutChecker，控件被删了没有）。
- 新文件 `cowkit/gui/Basics_qt.h`：`NotificationType`、`roundToInt` 从 Slider_qt.h 挪到这里（Slider_qt.h 还 include 它，原来用 Slider_qt.h 拿这两样的代码照样编）。
- `cowkit/gui/ColourFunctions_qt.h`：加 `interpolatedWith`（JUCE 的 Colour::interpolatedWith：两个颜色先预乘、按 1/256 一步混、再还原，所以不等于四个通道按比例混）、`withMultipliedAlpha`（alpha 乘上、JUCE 的 roundToInt、最多 255）。Vital 的按钮悬停渐变用它们。
- **Slider 改了一处行为**：监听者原来是先加的先调，JUCE 的 ListenerList 是后加的先调——0.10.0 没照 JUCE（对照程序当时没测监听者的顺序）。现在 Slider 用 ListenerList，顺序和回调里删监听者时的做法都和 JUCE 一样；SliderTest 里两项跟着改（先加的、后加的对调；回调里删排在前面的那个时，JUCE 会把正在调的这个再调一次，测试照 JUCE 写）。值、拖动这些没变（对照程序重跑 0 处不同）。
- 测试：cowkit_gui_tests 9 个测试类（加 ButtonTest 10 个函数、ListenerListTest 5 个函数）。

## 0.11.0（2026-11-28）：cowkit_ui 加 isNativeWindowVisibleQt（Vital 1.0.6.19）
- 新文件 `include/cowkit/ui/NativeWindowVisibility_qt.h`、`src/ui/NativeWindowVisibility_qt.cpp`：`cowkit::isNativeWindowVisibleQt(WId)`，用户能不能看见一个系统窗口的任何一部分。起因（Forrest：界面只在用户看得见时画，宿主把插件窗口藏起来、最小化、压在播放列表下面或被别的窗口挡住时都不画，只出声，省算力）：Qt 的窗口放进宿主的窗口以后，Qt 只管自己的窗口，宿主的窗口藏起来时它还算 exposed、照画（Vital 1.0.6.18 在 Linux 上：宿主窗口藏着，半秒画了 43–45 帧）；被挡住更是哪个系统都不通知。
  - Windows：窗口或它所在的哪一层隐藏（IsWindowVisible）、最外层最小化（IsIconic）或被隐身（另一个虚拟桌面，DWMWA_CLOAKED）时为否；否则从它往外一层层减掉叠在上面的兄弟窗口（宿主自己的窗口，比如播放列表）、用父窗口的客户区裁、到最外层再减掉别的程序叠在上面的窗口、再裁到屏幕——什么都不剩就是否。隐藏、最小化、隐身、分层或点穿的窗口（Discord、Game Bar 这类可能半透明的悬浮层）不算挡：看得见的窗口绝不能停。Windows 10 的窗口矩形含看不见的边框，窗口之间约 7 像素的缝算被挡。链接 dwmapi。
  - Linux X11：窗口不是 viewable（它或外层没映射）时为否；用 Qt 自己的 X11 连接，要 libxcb 的头文件和库（找不到时照编、回答看得见）。被别的窗口挡：NOT PORTED YET。
  - 其他（macOS、Wayland、没有 X11 连接）：回答看得见，交给 Qt 的 isExposed()。macOS：NOT PORTED YET（NSWindow 的 occlusionState）。
- 测试：cowkit_ui_tests 7 个测试类（加 NativeWindowVisibilityTest 5 个函数）。Windows 那几项用 Win32 API 自己建窗口（不管 Qt 用哪个平台）：藏、最小化、恢复、子窗口藏、窗口没了；另一个窗口全盖 / 盖一部分 / 挪开、分层窗口盖着不算、同一外层里的兄弟窗口全盖（宿主的播放列表）/ 插件窗口回到前面、外层挪出屏幕。X11 那项只在 xcb 平台跑（`QT_QPA_PLATFORM=xcb`）。

## 0.10.2（2026-11-27）：cowkit_gui_tests 在 Windows 上没有字体（Vital 1.0.6.18）
- `tests/gui/gui_main.cpp`：Windows 上 offscreen 平台只去 Qt 自己的 lib/fonts 找字体（Qt 已经不带字体了），一个字体都没有，GlyphArrangementTest 7 项挂（Vital 1.0.6.17 在 Windows 上："QFontDatabase: Cannot find font directory"）。没设 `QT_QPA_FONTDIR` 时让它读 Windows 的字体文件夹（%WINDIR%\Fonts）。平台还是 offscreen（画面不跟屏幕缩放走，和 Linux 一样）。Linux 上用 fontconfig，不受影响。
- 只改了测试程序，库本身没改。

## 0.10.1（2026-11-27）：Qt 编在命名空间里时 GlyphArrangement 编不过（Vital 1.0.6.16）
- `cowkit/gui/GlyphArrangement_qt.h`：全局的 `class QPainter;` 改成 `QT_FORWARD_DECLARE_CLASS(QPainter)`。Qt 编在命名空间里时（Vital 的 VST3 用的静态 Qt，`QT_NAMESPACE=VitalQt`），原来那行声明出命名空间外的另一个 QPainter，MSVC 报 C2872 ambiguous symbol（Vital 1.0.6.15 在 Windows 上编插件时挂在这里）。0.4.0 已经定了前置声明用这个宏，0.7.0 加 GlyphArrangement 时漏了。别的头文件没有这样的写法。
- 新文件 `tools/qt_namespace_check.py`：拿 `compile_commands.json`，每个 C++ 文件加 `-DQT_NAMESPACE=VitalQt` 只查语法再编一遍，不用专门编带命名空间的 Qt，Linux 上就能抓到这种错；`--negative` 编一个故意写错的文件，要它报错。拿 0.10.0 跑挂 GlyphArrangement_qt.cpp 和它的测试，0.10.1 全过。
- README：Windows 数警告时把 D 开头的命令行警告也算进去；Linux 那段加上这个检查。
- 别的没改。

## 0.10.0（2026-11-27）：Slider——JUCE Slider 的值、范围和鼠标行为（Vital 的 SynthSlider 要用）
Vital 的旋钮和推子（SynthSlider，界面上最多的控件）派生自 JUCE 的 Slider，处处靠它的行为。QSlider 没有这些（旋钮的几种拖法、拖动灵敏度、速度模式、双击或 Alt 点回默认值、滚轮按比例走、值按范围和步长对齐、文字和值互转），所以照 JUCE 的名字做进 cowkit_gui。
- 新文件 `cowkit/gui/Slider_qt.h` / `src/gui/Slider_qt.cpp`：`cowkit::Slider`（QWidget），还有 `cowkit::NotificationType`（JUCE 的 dontSendNotification / sendNotificationSync / sendNotificationAsync）、`cowkit::roundToInt`（JUCE 的，四舍六入五取偶）。
  - 样式：SliderStyle 全部的名字；行为做了 Rotary（跟着鼠标转）、RotaryHorizontalDrag、RotaryVerticalDrag、RotaryHorizontalVerticalDrag、LinearHorizontal、LinearVertical、LinearBar、LinearBarVertical。
  - 值和范围：setRange（步长、按步长定小数位数）、setValue（对齐到范围和步长；值没变不通知）、skew（setSkewFactor、setSkewFactorFromMidPoint，对称的也有）、proportionOfLengthToValue / valueToProportionOfLength、snapValue（虚函数）、getPositionOfValue。
  - 鼠标：mousePressEvent / MoveEvent / ReleaseEvent / DoubleClickEvent / wheelEvent 照 JUCE 的 mouseDown / Drag / Up / DoubleClick / WheelMove：拖动（每种样式的算法、setMouseDragSensitivity、setSliderSnapsToMousePosition）、速度模式（setVelocityBasedMode、setVelocityModeParameters，Ctrl / Alt / Cmd 换模式）、双击回默认值和 Alt 点击（setDoubleClickReturnValue）、滚轮（JUCE 在 Windows 上把滚轮量换成的那个数：半个 delta 限到 ±1000 再除以 256；同一时刻的重复事件只算一次；关掉时交给父控件）、拖动中的通知（setChangeNotificationOnlyOnRelease）。Qt 发的是双击事件而不是第二次按下：mouseDoubleClickEvent 先做 JUCE 第二次 mouseDown 的事，再做双击。
  - 通知：valueChanged、startedDragging、stoppedDragging（虚函数）、Listener（sliderValueChanged、sliderDragStarted、sliderDragEnded）、onValueChange / onDragStart / onDragEnd；sendNotificationAsync 时 valueChanged 马上调、监听者在事件循环里调一次（多次合成一次）；回调里删监听者、删滑块都安全（JUCE 的 callChecked、BailOutChecker）。
  - 文字：getTextFromValue（JUCE 的写法：ostream、fixed、经典 locale；0 位小数时用 roundToInt）、getValueFromText（去掉开头空白和后缀、去掉开头的 +、只取 "0123456789.,-" 开头那段，照 JUCE 的 readDoubleValue 读：最多 18 位有效数字、C locale）。
  - 布局：getSliderLayout / getSliderThumbRadius（虚函数）是 JUCE LookAndFeel_V2 / V4 的布局（文字框占的地方、线性推子两头留拇指半径、bar 留一像素边）。**Qt 不给没显示的控件发 resize 事件，JUCE 设了大小马上就排**：用到布局时发现大小变了就重排。新建时滑块区在 0、长 0（JUCE 在 0 × 0 时排的结果；旋转样式之后不改它，速度模式会用到）。
  - 照抄的 JUCE 细节（对照程序查出来的）：拖动的算术用 float（JUCE 的鼠标位置是 Point<float>）；JUCE 的 jlimit 让 NaN 原样过去（不能写成 min(max())）；Rectangle::reduce 把大小限在 0 以上；带可编辑文字框的 bar 推子，鼠标还是"点击"时不算拖动（这里没有框，规矩照留，值才一样）。
  - **没有做的**（Vital 用不到）：文字框本身（setTextBoxStyle 只记设置、用于布局，不显示框）、拖动时的数值气泡、右键菜单、IncDecButtons 样式、两值 / 三值推子、速度模式下 JUCE 让鼠标无边界移动（这里拖法一样，光标照常显示）、画：JUCE 让 look-and-feel 画，这里由派生类自己画。
- 测试：cowkit_gui_tests 7 个测试类（加 SliderTest，11 个测试函数）。
- 别的没改。

## 0.9.0（2026-11-27）：LookAndFeel——look-and-feel 对象、控件自己的 look-and-feel、findColour 照 JUCE 走完（Vital 1.0.6.14）
Vital 的界面接下来要搬的控件（SynthSlider、SynthButton、文字框、弹出菜单）都靠 JUCE 的 LookAndFeel 画：每个控件找"适用于自己的 look-and-feel"，调它的画法函数、找它的颜色。Qt 没有这一套（QStyle 是全局的、函数名和用法都不一样），所以照 JUCE 的名字做进 cowkit_gui。
- 新文件 `cowkit/gui/LookAndFeel_qt.h` / `src/gui/LookAndFeel_qt.cpp`：
  - `cowkit::LookAndFeel`：颜色表（`setColour`、`findColour`——没有时不透明黑，和 JUCE 一样、`isColourSpecified`；另加 JUCE 没有的 `removeColour`，给 removeDefaultLookAndFeelColour 用）；`getDefaultLookAndFeel` / `setDefaultLookAndFeel`（默认是 CowKit 自己的一个空 look-and-feel，nullptr 换回它）。
  - `setLookAndFeel(widget, lf)`、`getLookAndFeel(widget)`（自己的，没有就往外层找到窗口为止，再没有就默认的）、`getOwnLookAndFeel(widget)`。
  - JUCE 的 `lookAndFeelChanged`：look-and-feel 变了的控件和它里面所有控件收到一个 `lookAndFeelChangedEvent()` 类型的事件（Qt 的 QWidget 没有这个虚函数），顺序和 JUCE 一样（先自己、再逐个子控件往下）；设成同一个不发。
  - 控件记的是指针，look-and-feel 被删掉以后不再跟着它走、退到下一个（JUCE 记的是弱引用）。
  - **画法函数不放这里**：JUCE LookAndFeel_V4 的 drawRotarySlider、drawComboBox 等，由用它的程序在自己的 look-and-feel 类里按需要声明（参数用 Qt 的类型），这里只放"对象、找哪个、颜色"这一层。
- `ComponentColours_qt`：`findColour` 照 JUCE 的 Component::findColour 走完——继承时，控件自己的 look-and-feel 有这个颜色就不再往外找；最后用"适用于停下来那个控件的 look-and-feel"的颜色（0.8.0 及以前是默认 look-and-feel 的颜色，因为还没有控件自己的 look-and-feel）。`setDefaultLookAndFeelColour` 等三个函数照旧能用，现在作用在默认的 LookAndFeel 对象上。没设任何 look-and-feel 时结果和 0.8.0 一样。
- 测试：cowkit_gui_tests 6 个测试类（加 LookAndFeelTest，6 个测试函数）。
- 别的没改。

## 0.8.0（2026-11-27）：JUCE 的 VST3 外壳替插件做的事（核心）；WidgetTreeInputQt（cowkit_ui）——从 Vital 移植收进来（Vital 1.0.6.13）
Forrest 2026-11-27 定的规矩："你智能判断一下 能复用的东西要收猫包"。Vital 移植里有两样 Qt 没有、别的项目也用得上的东西，这一版收进来；只对 Vital 的画法有意义的（RhiRenderer、着色器、CPU 上的着色器算法、OpenGlPaintGuard）留在 Vital。两样原来都是 Vital 移植自己写的代码（没有原版 Vital、没有 JUCE 的代码），所以能用 MIT。
- **核心：`cowkit/plugin/VST3WrapperState.h` / `src/plugin/VST3WrapperState.cpp`**（原来在 Vital 的 synth_plugin.cpp 里，1.0.6.06 写的）。JUCE 6.0.5 的 VST3 外壳（juce_VST3_Wrapper.cpp、juce_VST3Common.h、juce_PluginUtilities.cpp）替插件做的事，函数名照 JUCE：
  - `hashCode`（JUCE String::hashCode）、`generateVSTParamIDForParam` / `generateVSTParamIDForIndex`（参数 ID：哈希清掉最高位；没有自己 ID 的参数用序号）、`getUUIDForVST2ID`（JUCE_VST3_CAN_REPLACE_VST2 时的类 ID，给出 Steinberg FUID 构造函数的四个 32 位数）。
  - `createSafeChannel`、`createSafeNote`、`denormaliseToMidiValue`（MidiEventList 的小函数）。
  - `createVST2CompatibleState`（存档：VstW 头 + VST 2 bank + 插件自己的数据 + JUCE 空的私有数据）、`loadVST2CompatibleState`（读 VstW、CcnK、.vstpreset）、`setStateWithoutJucePrivateData`，插件的数据通过回调交出去；还有三个分开的 `loadVST2VstWBlock`、`loadVST2CcnKBlock`、`loadVST3PresetFile`。
  - JUCE 用 int 传大小：数据里读出来的大小放不进 int 时，JUCE 那边是负数、什么都不读。这里用有符号 64 位算，结果一样。私有数据的大小不对时不读（JUCE 6.0.5 不查，会算出一个很大的数；1.0.6.06 起就是这样处理的）。
  - 不用 VST3 SDK 的类型，只用标准库。
- **cowkit_ui：`cowkit/ui/WidgetTreeInput_qt.h` / `src/ui/WidgetTreeInput_qt.cpp`，`cowkit::WidgetTreeInputQt`**（原来在 Vital 的 rhi_window.cpp 里，1.0.6.12 写的）。自己画界面的 QWindow 把输入转给一棵不上屏的 QWidget 控件树：鼠标（按下的控件收全部拖动和松开）、进入离开（Qt 的顺序、WA_UnderMouse）、mouseTracking、往父控件传、禁用的控件、滚轮、点击拿焦点和按键、提示文字、光标、拖放。窗口拿到焦点时把控件树设成 Qt 的活动窗口（`QApplicationPrivate::setActiveWindow`，Qt 的私有函数；公开的那个 6.5 起过时）。用法：窗口的 event() 先交给 `handleEvent`，它说拿了就返回 true；窗口的 focusObject() 返回它的 `focusObject()`。
  - 要 Qt 的私有头文件（Qt6::WidgetsPrivate）。有的 Linux 发行版的 Qt 不带（比如 Ubuntu 的 Qt 6.4：目标定义了，头文件在另一个包里），所以 CMake 按 Qt 装头文件的地方找 `private/qapplication_p.h`，找到才编这个类，并定义 `COWKIT_UI_WIDGET_TREE_INPUT`（编译宏，也是给上层 CMake 的变量）；找不到时 cowkit_ui 照样能编，只是少这一个类。
  - 新文件头 `tools/cowkit_ui_header.txt` 那段说明换成了这个类自己的出处（写在文件里，不改模板）。
- **测试**：cowkit_tests 加 VST3WrapperStateTest（10 个测试函数）；cowkit_ui_tests 加 WidgetTreeInputTest（10 个测试函数，Qt 的 offscreen 平台上跑）。
- **顺手改的**：0.7.0 的 CMakeLists.txt 里 `project(cowkit VERSION …)` 还写着 0.6.0，README 标题也还是 0.6.0，都改成 0.8.0。
- 别的没改。

## 0.7.0（2026-11-27）：文字排版——GlyphArrangement、drawText、drawFittedText（Vital 1.0.6.10 的文字要用）
- 新文件 `cowkit/gui/GlyphArrangement_qt.h` / `src/gui/GlyphArrangement_qt.cpp`。Qt 的 QTextLayout / QPainter::drawText 没有 JUCE 那套"一行放不下先横向压缩、压到 70% 还放不下就切掉加省略号"，也没有 JUCE 拆行、缩字的规则，Vital 的标签、预设名、按钮字都靠这个，所以照 JUCE 的规则自己写（不用 JUCE 的代码），字形和字距从 Qt 来：
  - `PositionedGlyph`（字、字形、位置、宽、是不是空白、横向缩放）、`GlyphArrangement`：`addLineOfText`、`addCurtailedLineOfText`（切掉、可加 "..."）、`addJustifiedText`（按宽度换行、对齐）、`addFittedText`（压缩 / 拆行 / 加省略号；最小横向缩放 0 = JUCE 默认的 0.7）、`getBoundingBox`、`justifyGlyphs`、`moveRangeOfGlyphs`、`stretchRangeOfGlyphs`、`removeRangeOfGlyphs`、`draw`（按 painter 的笔色画，同一字体、同一缩放的连着画成一个 QGlyphRun）。
  - `drawText(painter, font, text, area, justification, use_ellipses)`、`drawFittedText(painter, font, text, area, justification, max_lines, min_scale)`：JUCE Graphics 的同名函数，字体作为参数（JUCE 存在 Graphics 里）。
  - 字体的函数：`withPointHeight`（JUCE 同名：em 大小，逻辑像素；QFont 里存成 96 DPI 下的磅数，Qt 6 给屏幕和 QImage 的逻辑 DPI 就是 96，所以 Qt 自己画这个 QFont 也是这么大）、`withHeight`、`getPointHeight`、`getHeight`（JUCE 的 height = ascent + descent）、`getAscent`、`getDescent`、`getStringWidthFloat`。
  - **量字的方法**：QRawFont 给的大小是 1/64 像素一格的（12 号字的 a 宽 10.125，字体里是 10.14），所以在"一像素一个字体单位"的大小上量，再按比例缩回来，得到字体设计的原值（JUCE 也是拿字体单位按比例算）。不 hint；字距用字体的 kern 表（JUCE 也是）。
  - **字体里没有的字**（比如系统字体缺的中文）：用 Qt 自己的字体后备为那个字找到的字体和字形，JUCE 里会是空框。
  - 对齐用 Qt::Alignment：AlignLeft / AlignRight / AlignHCenter / AlignJustify / AlignTop / AlignBottom / AlignVCenter 对 JUCE 的 left / right / horizontallyCentred / horizontallyJustified / top / bottom / verticallyCentred。
- 测试：cowkit_gui_tests 加 GlyphArrangementTest（11 个测试函数）。
- 别的没改。

## 0.6.0（2026-11-27）：Colour::overlaidWith（Vital 1.0.6.08 的滚动条要用）
- 新文件 `cowkit/gui/ColourFunctions_qt.h` / `src/gui/ColourFunctions_qt.cpp`：`overlaidWith(dest, src)`，JUCE Colour 的同名成员函数，这里是自由函数（第一个参数是 dest，就是 JUCE 里调用它的那个颜色）。照 JUCE 6.0.5 用 8 位整数算（`>> 8`，不是 / 255），所以结果和 JUCE 每一位都一样；QColor 自己没有这个函数，Qt 的混合用的是别的算法。Vital 的 OpenGlScrollBar 按下时用它把条子提亮（`color_.overlaidWith(color_)`）。
- 测试：cowkit_gui_tests 加 ColourFunctionsTest（4 个测试函数：不透明的 src、透明的 dest、透明的 src、半透明叠半透明的几个 JUCE 算出来的值）。
- 别的没改。

## 0.5.0（2026-11-27）：cowkit_gui——QPainterPath 没有的路径函数、SVG 轮廓、控件颜色（Vital 1.0.6.07 的界面要用）
**新的一层 cowkit_gui**（可选，`COWKIT_GUI`，要 Qt 6 Gui 和 Widgets；单独编时默认开，作为子目录默认关）。和核心一样照 JUCE 的名字、自己写，只是要用 Qt 的类型，所以不能放进只用标准库的核心。核心、cowkit_ui 都没改。
- `PathFunctions_qt.h`：`addLineSegment`、`addCentredArc`、`addArc`、`addPieSegment`、`addStar`、`createStrokeWithArrowheads`、`getBounds`、`getTransformToScaleToFit`。JUCE 是 Path 的成员函数，这里是自由函数，第一个参数是 QPainterPath。坐标和 JUCE 一样用 float 算，角度从 12 点顺时针，圆弧是每 0.05 弧度一段的折线（JUCE 就是这样），所以点和 JUCE 一个不差。QPainterPath 有的（moveTo、lineTo、addEllipse、addRect、描边 QPainterPathStroker）不放进来，用 Qt 的。
  - **零长度的线段**：JUCE 是四个相同的点，不填东西，但算进边界；Vital 用它给图标标方框，再按边界缩放图标。QPainterPath 会把重复的点丢掉，边界就变成图形本身，图标会画大、画偏。所以这种线段在 CowKit 里是一条长 1e-6、面积为零的细条：不填像素，边界和 JUCE 一样（宽 1e-6）。
  - `createStrokeWithArrowheads`：线用平头描好（QPainterPathStroker），箭头和端头作为单独的子路径加上，绕向和描边一致，非零规则下就是并集。起初用 QPainterPath::united 合并：它把曲线按固定的距离（路径单位）变成折线，在 0–1 大小的图标上圆角只剩几段，而且箭头底边和线的端头重合时会算错、丢掉整条线，所以不用它。
  - `getBounds` 是 QPainterPath::controlPointRect（JUCE 的边界也包括曲线的控制点）。
- `Drawable_qt.h`：`Drawable::createFromImageData` / `getOutlineAsPath`。用 QXmlStreamReader 读 SVG，读法照 JUCE 的 SVG 解析（path 的 M L H V C S Q T A Z、rect、circle、ellipse、line、polyline、polygon、use、g、a、switch、嵌套的 svg、transform、style、单位 in mm cm pc %、viewBox 和 preserveAspectRatio）。JUCE 的几个特点照做：use 的颜色、描边从 use 自己和它外层找，不从被引用的元素找；有可见描边的形状给的是描边的轮廓；svg 没有 preserveAspectRatio 时 viewBox 不变换；圆和椭圆用 JUCE 的 0.55 曲线。**只有 M 的子路径**（Vital 的 logo 用来标方框，比如 vital_word.svg 里的 `M 935.96,245.98`）和零长度线段一样做成细条；有描边的形状不加（JUCE 的描边也不管这种点）。
- `ComponentColours_qt.h`：`setColour`、`removeColour`、`isColourSpecified`、`findColour`（往外层控件找，到窗口为止）、默认 look-and-feel 的颜色（`setDefaultLookAndFeelColour` 等，都找不到时用，再没有是不透明黑，和 JUCE 一样）。颜色作为一个动态属性存在 QWidget 上。
- 测试：新程序 `cowkit_gui_tests`，3 个测试类、27 个测试函数（PathFunctions 11、Drawable 11、ComponentColours 5；QtTest 的计数另加每个类自带的 2 个）。
- 新文件头 `tools/cowkit_gui_header.txt`。

## 0.4.0（2026-11-27）：四个 MIDI 函数、通道号照 JUCE 夹住、Qt 前置声明（Vital 1.0.6.06 的 VST3 外壳要用）
- `MidiMessage::controllerEvent(channel, controller_type, value)`、`pitchWheel(channel, position)`、`channelPressureChange(channel, pressure)`、`aftertouchChange(channel, note_number, aftertouch_value)`：照 JUCE 6.0.5，数据值按位截（`& 127`，弯音 0–16383）。VST3 外壳把宿主经 IMidiMapping 发来的 CC / 弯音 / 通道触后、复音触后（IEventList）转成 MIDI 时用。
- **通道号不在 1–16 时夹到 1 或 16**（JUCE 的 `jlimit(0, 15, channel - 1)`）。0.1.0–0.3.0 是 `(channel - 1) & 0x0f`，0 会变成 16、17 会变成 1，和 JUCE 不一样；0.1.0 的对照只比了 1–16 通道，没查出来。影响所有建消息的函数（noteOn、noteOff 和这次新加的）。Vital 只传 1–16，结果不变。
- cowkit_ui 的头文件里 Qt 类的前置声明（`class QMenu;` 等）改成 `QT_FORWARD_DECLARE_CLASS(QMenu)`：Qt 编在命名空间里（`-qtnamespace`，Vital 的 VST3 用 VitalQt）时，原来的写法会声明出一个命名空间外的 QMenu，编不过。改在搬运脚本 move.py 里（重跑能复现）；没有任何 Qt 头文件的 win11_qt.h 另加 `#include <QtGlobal>`。
- 测试：MidiMessageTest 加 2 个（新函数、通道号夹住）。

## 0.3.0（2026-11-27）：cowkit_ui——Cowcat Blue、Glass 主题、性能显示、HDR 开关（requested by Forrest Cowcat）
**新的一层 cowkit_ui**（可选，要 Qt 6 Widgets）；核心 cowkit 没改，还是只用标准库。CMake 选项：
- `COWKIT_UI`：编 cowkit_ui（单独编时默认开，作为子目录时默认关，所以 Vital 不受影响）
- `COWKIT_UI_RHI`：HDR 窗口（rhiHdr_qt），要 Qt 6.7 以上（和 Consed 一样，用 gui-private），Qt 6.7 以上默认开
- `COWKIT_WIN11`：Windows 11 版的 win11_qt，默认关（和 Consed 的 `CONFIG+=win11` 一样，开了程序在 Windows 10 上会提示并退出）

**从 Consed Qt 移植版 29.2.5.60 搬来**（`tools/move_from_consed/move.py` 一次做完，所有改动都在这个脚本里，搬完没有再手改）：UiTheme_qt、win11_qt、rhiCornerSwitch_qt、rhiPerfOverlay_qt、rhiHdr_qt（各 .h/.cpp），加上 HDR 窗口的两个着色器 drawingArea_qt.vert、rhiHdr_qt.frag（.qsb 原样复制，着色器代码没改，只换了文件头注释）。改了这些：
1. 文件头：Consed 移植版的文件头换成 cowkit_ui 的 MIT 文件头（`tools/cowkit_ui_header.txt`），下面加一段说明：从哪来、注释里的 Consed 名字是怎么回事。
2. 放进 `namespace cowkit`（Qt 类的前置声明留在外面）。
3. include 改成 `<cowkit/ui/…>`；include guard 改名（`COWKIT_UI_…_H`，原名写在旁边），Consed 换过来的时候两份可以同时 include。
4. 设置：`QSettings( "Consed", "QtPort" )` → `UiSettings::settings()`。里面的键名（uiTheme、rhiCornerShadows、rhiBackend、rhiAntiAliasing、rhiVsync）一个没改。
5. 环境变量：`CONSED_X` → `UiSettings::envName( "X" )`（前缀 + 原来的名字）。
6. 日志：`"consed: …"` → `"%s: …"` + `UiSettings::logPrefix()`。
7. 给用户看的字里的 "Consed" → `UiSettings::productName()`；HDR 提示里的 `CONSED_RHI_HDR` → 这个程序自己的变量名；win11 的提示里的版本和包名（`CONSED_PORT_VERSION_STRING`、`consed_qt6`）→ UiSettings 的 soVersion、soPackagePrefix；`QMessageBox` 的标题 → 程序名。
8. HDR 提示的标题颜色：原来读 Consed 的读名黄（ColorDefaults 的 colorScale，经 GuiColorText）→ `UiSettings::colorNoticeTitle()`。Consed 把那个黄传进来；不传是 29.2.5.37 以前的 `QColor( 255, 214, 120 )`。
9. `UiFontPreference::setFontForThemeClasses()`（Consed 的字体，Android 上用）→ `UiSettings::afterStyleChange()`，由程序传进来（Consed 传的就是它）。
10. `CONSED_WIN11_QT` → `COWKIT_WIN11`；着色器资源 `:/rhi_qt/…` → `:/cowkit/rhi_qt/…`。

逐个文件查过：五个文件在 Consed 里都标着 "Qt port only"、"the original has nothing of this"，没有 Consed 原版的代码；也没有 Qt 示例或其他第三方的代码和版权声明。

**新写的**：
- `UiSettings_qt.h/.cpp`：上面 4–9 条用的东西。`format` 默认 NativeFormat（和 Consed 一样，Windows 上是注册表），测试用 IniFormat。
- `CowcatBlue_qt.h`：Cowcat Blue 的颜色常量（#232B39 按钮、#181E28 菜单栏、#161B24 面板、#0F131B 最深、#2B3443 / #334055 悬停、#46A0FF 按下和选中、#E6EDF5 字、#68707C 灰字、#6EC8FF 光，Ardour 的 #304057 海军蓝、#41CD52 波形、#FFC400 选中，三角的绿紫黄）。Glass 主题照旧用自己那份（和 Consed 一样），测试检查两边一样。"提亮一档"用不用 #6EC8FF 还没定。

**没搬的**：Consed 的绘图区（rhiDrawingArea_qt：贴性能显示、接 HDR 窗口）、UiFontPreference；Nestopia 后来改的（三角只在鼠标放上去时显示、BPM 悬窗风格）等它的源码。

**README**：0.1.0 起写错的命名空间 `cowcat` 改成 `cowkit`。

**测试**：新程序 `cowkit_ui_tests`（5 个测试类）；新程序 `consed_diff`（只在 Linux，要 `-DCOWKIT_CONSED_DIR`）：Consed 的原文件和 CowKit 的放进同一个程序逐项对照，外加反面对照。Consed 的文件编译时复制进构建目录，不放进这个包；对照用的三个替身头文件（colorDefaults.h、guicolortext.h、UiFontPreference_qt.h）是自己写的。

## 0.2.0（2026-11-27）：AudioBuffer、compareNatural（Vital 1.0.6.04 要用）
- `cowkit::AudioBuffer<T>`（`cowkit/audio/AudioBuffer.h`，只有头文件）和 `using AudioSampleBuffer = AudioBuffer<float>`：构造（声道数, 采样数）、引用外部声道指针的构造（VST3 外壳包宿主的缓冲区用）、getNumChannels、getNumSamples、getReadPointer、getWritePointer（各两种）、setSize（声道数, 采样数）、clear。不能复制。
- `cowkit::compareNatural(std::u32string_view, std::u32string_view, bool is_case_sensitive = false)`（`cowkit/text/NaturalStringCompare.h`）：JUCE `String::compareNatural` 的排序规则，字符分类用和 JUCE 一样的 C 库函数（iswspace、iswdigit、iswalnum、towupper），所以结果在每个平台上都和 JUCE 一样。Vital 的 LoadSave::FileSorterAscending 用它（上一个/下一个预设的顺序）。
- 测试：加 AudioBufferTest（6 个）、NaturalStringCompareTest（7 个）。

## 0.1.0（2026-11-27）：第一版，MIDI
- 新建，MIT 许可。名字 Forrest 定的：先叫 CowcatKit，同一天改成 CowKit（Lenny 叫它 cowkit，Kit 和 cat 谐音，kit 也是小猫）；外号猫包。命名空间 `cowkit`。
- `cowkit::MidiMessage`、`MidiBuffer`（+ `MidiMessageMetadata`）、`MidiKeyboardState`、`MidiRPNDetector`（+ `MidiRPNMessage`）、`MPEZoneLayout`（+ `MPEZoneLayout::Zone`）。函数只做了 Vital 的 common/ 用到的，加上它们内部要用的。
- 行为照 JUCE 6.0.5（对照了 Vital 自带的 JUCE 源码，只读不抄），和 JUCE 有意不同的地方见 README 和 TESTS。
- 线程：`MidiKeyboardState` 的 noteOn / noteOff 和 processNextMidiBuffer 用同一把锁（std::recursive_mutex，JUCE 用的也是可重入的 CriticalSection）；按键状态用 `std::atomic<uint16_t>`，界面线程不加锁读也没有数据竞争（JUCE 是普通 uint16）。
- 测试：QtTest，5 个测试类、42 个测试函数（QtTest 的计数是 52：每个类另有它自带的 initTestCase / cleanupTestCase）。
