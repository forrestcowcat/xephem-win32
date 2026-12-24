# YOURS W3a · Your Old USER32, Recompiled from Source

基于 CowKit 0.37.44.00，未改版本。完整包直接解压。只用增量时在 W3 根目录执行 patch -p1 < ../cowkit_winapi_w3a.diff。W3a 含 W0–W3。变动限根 CMakeLists.txt 的选项和 cowkit_winapi/。未含业务应用或 Windows SDK。未对照真机。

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

## Linux 实测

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

在 W3a 解压根目录打开 VS Developer PowerShell，原生 SDK，无 v6 控件清单，窗口调用 SetWindowTheme。请回传 msgtrace-win.txt、退出码、gditest.png 和两窗客户区截图。失败也保留输出。tests/msgtrace-linux.txt 是 W1 无界面基线。对过消息顺序前不进 W4。

    cmake -S cowkit_winapi -B trace-win -A x64
    cmake --build trace-win --config Debug --target msgtrace gditest hellowin
    .\trace-win\Debug\msgtrace.exe 2>&1 | Tee-Object msgtrace-win.txt
    $LASTEXITCODE
    .\trace-win\Debug\gditest.exe
    .\trace-win\Debug\hellowin.exe

## WSL Ubuntu 24.04 和 S23+

仅检查了脚本 bash -n。默认 ~/Qt/6.12.0/android_arm64_v8a 和 gcc_64、~/Android/Sdk、NDK 27.2.12479018。需要 Qt 私有头、Ninja、JDK、SDK Build Tools 支持 zipalign -P 16。脚本用 Release 构建，找到唯一未签名 APK，zipalign，再用 apksigner sign 和 verify。首次 keytool 提示创建个人测试密钥密码，保存 ~/.android/yours-test.jks，更新要用同一把钥匙。勿发密钥或密码。

    bash cowkit_winapi/tests/run_android.sh
    ~/Android/Sdk/platform-tools/adb install -r build-android-yours/hellowin.apk

在手机打开 hellowin。拖标题栏让 A、B 叠放，从 Windows 菜单切换。Touch 选 Direct Touch，单击看 Left，长按看 Right，切到 Touchpad 模式再双指平行拖看 Wheel。点 A 输入中文和退格，点 B 键盘应收起。切后台、回来、旋转、缩放，检查文字和计数。分别关窗，最后一个关闭后退出。请回传截图、异常步骤与 build-android-yours 下 configure.log、build.log。

另试 Xvfb/xcb 时沙箱无法建立 X server 监听套接字，未能验证 xcb。Linux 上述结果均为 offscreen。
