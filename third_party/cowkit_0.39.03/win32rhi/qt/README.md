# CowKit Qt Adapter · Win32RHI 0.37.35.00

Windows 上使用 Qt 5.15 或 Qt 6 的公开 Core、Gui 和 Widgets 接口。默认不开启。适配层在专用原生窗口显示 CPU 图像，保留 Qt 本身的控件绘制方式。独立目标 CowKit::Win32RHIQt 链接原来的 CowKit::Win32RHI。核心无 Qt 依赖。Qt 5 和 Qt 6 使用相同源码，分别构建，不能混用二进制。

## Windows 测试

在 VS x64 Native Tools 命令行里从猫包根目录执行，需 CMake、Ninja 和对应的 Qt MSVC x64 套件。保持桌面可见，不要遮挡测试窗口。

```bat
call win32rhi\tests\run_qt.cmd 5
call win32rhi\tests\run_qt.cmd 6
```

脚本先看第二个参数、QT5_ROOT 或 QT6_ROOT，再搜索 C:\Qt 下的对应套件。可以指定路径。第三个参数 demo 表示测试成功后打开后端切换演示。

```bat
call win32rhi\tests\run_qt.cmd 5 "C:\Qt\5.15.2\msvc2019_64" demo
call win32rhi\tests\run_qt.cmd 6 "C:\Qt\6.12.0\msvc2022_64" demo
```

Qt 5 路径为示例。自动搜索并启动演示用 run_qt.cmd 5 "" demo。两套输出分别在 win32rhi\out-qt5 和 win32rhi\out-qt6，含 configure.log、build.log 和 test.log。应用在 bin\Release。脚本只为当前进程设置 Qt 路径，手动单独运行演示程序时要保证运行时和平台插件匹配。

每套 8 项 CTest。契约测试使用真实 Qt 事件循环和测试 Presenter。CPU 和六个 GPU 测试分别启动独立进程，检查 QWindow、嵌入控件、局部更新、缩放、窗口重建，并用 Windows 桌面像素确认结果。GPU 测试中回退到 CPU 计为失败。ES 如走 EGL，将匹配的运行时放在 bin\Release。Vulkan 由系统运行时加载。

## 集成

推荐直接对 win32rhi 子目录使用 add_subdirectory，避免引入其他模块。在宿主已选定 Qt 版本后，例如：

```cmake
set(COWKIT_QT_MAJOR 5)
set(COWKIT_WIN32RHI_QT ON)
add_subdirectory(path/to/cowkit/win32rhi)
target_link_libraries(my_app PRIVATE CowKit::Win32RHIQt)
```

如通过猫包根 CMake 引入，也可以显式开启 COWKIT_WIN32RHI_QT。请只选一个入口。原 Win32RHI API 和独立脚本保持原状。示例程序在 qt/demo.cpp。

```cpp
#include <QApplication>
#include <QPainter>
#include <qt/rhi_qt.h>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    std::string why;
    const bool gpu = win32rhi::start(win32rhi::Api::D3D11, false, why);
    int status;
    {
        win32rhi::qt::Widget view;
        view.resize(640, 360);
        QImage frame(640, 360, QImage::Format_RGB32);
        frame.fill(Qt::black);
        QPainter p(&frame);
        p.setPen(Qt::white);
        p.drawText(frame.rect(), Qt::AlignCenter, QStringLiteral("CowKit"));
        p.end();
        view.setFrame(frame);
        view.show();
        status = app.exec();
    }
    if (gpu) win32rhi::stop();
    return status;
}
```

## 生命周期和像素

- GUI 线程使用。每个进程一个 Win32RHI 设备。先 start，再创建各个视图。关闭或切换 API 前先析构全部视图，再 stop。适配器不会自行关闭其他窗口共享的设备。设备丢失后可按此顺序重启。临时呈现失败可用 retry() 重建本窗口呈现器。
- Window 可独立使用。Widget 用 createWindowContainer 持有 Window，通过 view() 访问设置。原生窗口有自己的叠放顺序，叠加图层请先绘入 QImage。不要对这个 HWND 同时启用其他图形交换链。
- setPresentAtOnce(true)（0.37.35.55.06）：setFrame 来了马上画，不等窗口下一次 update request（requestUpdate 等 Qt 的下一拍，
  帧刚过那一拍才到的话要等快一整个刷新，有的刷新出两帧、有的一帧没有，看着一顿一顿）。填色、尺寸、换屏照旧走 update request。
  默认 false（和以前一样）。配 win32rhi::setVsync(true)：每帧到了就交给交换链，等垂直同步出。
- setFrame(image) 提交整帧，setFrame(image, dirty) 接收完整快照和源图像像素坐标的 QRegion，空区域表示源像素未改动。事件循环可能合并多次提交。空图像清屏。重建、恢复显示或尺寸变化时全量上传。
- RGB32 直接借用 QImage 存储和实际行距，GPU 上传仍有传输开销。其他格式会转换，透明图像先合成到 setFill 指定的背景。外部内存构造的 QImage 需保证其存储在快照使用期间有效且不被写入，无法保证时传 image.copy()。
- 默认拉伸到整个客户区。setDestination(QSize) 指定从左上角开始的逻辑尺寸，按窗口 DPR 转成物理像素，越界裁剪，剩余填色。setDestination(QSize()) 恢复拉伸。窗口句柄销毁前释放旧 Presenter。
- usingRhi() 表示最近一次成功显示是否经过 Win32RHI。设备未启动时用 QBackingStore 和 QPainter；创建或呈现失败时 lastError() 有诊断，保持 CPU 回退直到 retry 或窗口重建。
