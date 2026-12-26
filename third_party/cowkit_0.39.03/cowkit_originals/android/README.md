# cowkit_originals/android · Qt 6 Widgets 程序上安卓缺的那些

CowKit 0.37.41.00（2026-12-23，requested by Forrest Cowcat）。MIT。来自他的 Consed Qt 6 移植的安卓版（“Consed to go”，
29.2.5.53 – 29.3.0.28，三星 S23+ 上跑的），在那里是移植自己写的代码，不含 Consed 的代码。

桌面上写的 Qt Widgets 程序搬到安卓，会缺这些：没有窗口管理器（每个窗口都占满屏、没有边框）、没有鼠标、字太小、没有终端、
不能随便读写文件、不能起别的程序。这一层各补一件，**程序自己的源文件基本不用改**——靠全局事件过滤器和启动时的两次调用。

## 怎么用

```cpp
#include <cowkit_originals/settings/UiSettings_qt.h>
#include <cowkit_originals/android/androidConfig_qt.h>
#include <cowkit_originals/android/androidStartup_qt.h>
using namespace cowkit::originals;

int main( int argc, char** argv )
{
#ifdef Q_OS_ANDROID
   UiSettings::Config ui;                 // 这两步要在最前面：下一步就要用短名
   ui.soProductName = QStringLiteral( "My Program" );
   ui.abLogPrefix = "myprogram";          // 文件名、日志行的开头
   ui.soVersion = QStringLiteral( "1.0" );
   ui.soOrganization = QStringLiteral( "Me" );
   ui.soApplication = QStringLiteral( "MyProgram" );
   UiSettings::setConfig( ui );
   AndroidConfig android;                 // 都有默认值，要什么设什么
   android.soStartFolderKey = QStringLiteral( "lastFolder" );
   android.aToolNames = QStringList { QStringLiteral( "mytool" ) };
   setAndroidConfig_qt( android );
   androidEarlyStartup_qt();              // 换到 $HOME、接控制台、设 UI 大小；必须在 QApplication 之前
#endif
   QApplication app( argc, argv );
#ifdef Q_OS_ANDROID
   if ( !bAndroidStartup_qt() ) return 0; // 权限、起始文件夹、桌面、触摸、缩放、壁纸、中键；用户点了退出就返回 false
#endif
   ...
}
```

文件选择器给的 `content://` 地址用 `soAndroidPickedFolder_qt()` / `soAndroidRealPath_qt()` 换成真实路径。
Qt 的警告要转给 `androidSwapchainWarning_qt()`（控制台装的消息处理函数已经转了）。

## 各件

见 [CHANGES.md](../../CHANGES.md) 0.37.41.00 那一节的表；每个头文件开头有详细说明（Consed 移植时写的，保留了当时的版本号和缘由，
里面的 “Consed” 指当时的那个程序）。

`AndroidConfig` 的每一项在 `androidConfig_qt.h` 里。用 Consed 的值配出来，所有文件名、文件夹、设置键都和 Consed 安卓版原来的一样。

## 构建

- CMake：`COWKIT_ORIGINALS_ANDROID`（安卓上默认开）。要 Qt 6 和它的私有 Gui 头。
- AndroidManifest.xml / build.gradle：`tools/make_android_manifest_qt.py`，从 Qt 套件自己的模板改，参数见脚本开头。
  这一层要的权限：`MANAGE_EXTERNAL_STORAGE`（“所有文件访问权限”；`bAllFilesAccess = false` 就不用）、`VIBRATE`（中键扇形按下时的震动）。
- `cowkit_posix/bionic/include`：安卓的 C 库缺的 `<sys/timeb.h>`，老 Unix 程序用得着时放进 include 路径。

## APK 里带命令行程序

安卓只允许从 app 的原生库目录运行程序，文件只有“解压安装”时才会出现在那里。所以：

1. 每个程序用 NDK 编成可执行文件，**起名 `lib<名字>.so`**，放进 `<包目录>/libs/arm64-v8a/`；
2. build.gradle 里 `jniLibs.useLegacyPackaging = true`（`make_android_manifest_qt.py --unpack-native-libs`）；
3. `AndroidConfig::aToolNames` 列出名字；程序要读的数据文件放 APK 的 assets，列进 `aToolFiles`；
4. 启动时 `androidToolsStart_qt()`（`bAndroidStartup_qt()` 里调）在 `$HOME/bin` 建链接并放到 PATH 最前——
   之后 `system( "mytool ..." )`、`popen()`、`QProcess` 都按名字找得到。每次装了新 APK 会把每个程序空跑一次，结果写进共享文件夹的
   `<短名>_android_tools_qt.txt`。

安卓 app 不能再起一个自己：桌面版里“再开一个本程序”的功能要改成在同一个进程里做。

## 已知的限制

- 用了 Qt 的私有头（`qhighdpiscaling_p.h`、`qwindowsysteminterface.h`），在 Qt 6.12 上写的；换 Qt 版本要重新看。
- 缩放用一个全局比例：是按一块屏设计的（手机 / DeX）。
- 重按（firm press）靠触点面积：S23+ 不报压力。别的手机上的手感没试过。
- 主干（Consed 的对话）没有 NDK：0.37.41.00 这一层在安卓上没编过，见 [TESTS.md](../../TESTS.md)。
