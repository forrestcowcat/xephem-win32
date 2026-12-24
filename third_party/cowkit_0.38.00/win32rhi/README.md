# Win32RHI（猫包的 Windows 图形层）

## 0.37.40.00 · 垂直同步 `setVsync()` 进来了（Nestopia），和别的怎么配

- `win32rhi::setVsync(true)`：每次 present 等一次屏幕刷新（D3D11 / D3D12 `Present(1, 0)`，D3D9、OpenGL、GLES 各自的办法，Vulkan 本来就等）。默认关。
  **给只有一个画面的程序用**（Nestopia：开了以后帧才匀）。它是全局的。
- 一个窗口里很多块画面一起刷的程序（Consed 的 Win32 界面、cowkit_x11/graphics）不要开它：那种程序自己用 DwmFlush 打拍子，
  一拍里把所有画面送出去；再让每个交换链各等一帧，画面越多越慢。
- 和 Look、`setHdr()`、`presentDrawn()` 不冲突：它只改 `Present` 的第一个参数。
- OpenGL 后端多了 2.1 这一档（Nestopia 0.37.35.03）；Qt 适配层的 `Window::setPresentAtOnce(true)`：帧到了马上画，不等 Qt 的 update request。
- 用到 `win32rhi.h` 的程序，自己的 target 要带 `/utf-8`（头文件注释里有中文，中文 Windows 上 MSVC 不带它会读坏）。

## 0.37.39.00 · 两种 HDR 都在

XEphem 那条线的 `setHdr()`（0.37.35.08）、显卡直画 `presentDrawn()` + MSAA（0.37.35.10）和主干的 `Look`（0.37.38，下面一节）合在一起了。
- `setHdr(Hdr)`：调用的程序自己知道显示器的情况，一个窗口说一次；最高字节 255 = 提亮，0 = 不提亮。Direct3D 11、12。
- `Look`：全局设一次，Presenter 自己问显示器；最高字节是 `MarkUi` / `MarkSharp` 两个标记位。Direct3D 11。
- 一个 Presenter 被 `setHdr()` 打开以后不理 Look；`presentDrawn()` 不套 Look。新程序挑一种用，别混。
- MSAA 现在有了：不是给画好的图，是 `presentDrawn()` 让显卡自己画三角形时带的（`maxSamples()`）。

## 0.37.38.00 · Look：HDR 和 FXAA（Direct3D 11）

出图前的最后一步。图还是 CPU 画的（GDI / X），Win32RHI 只管怎么送上屏幕。默认全关，和 0.37.37 一个像素都不差。

```cpp
win32rhi::Look look;
look.fxaa = win32rhi::supports( win32rhi::Feature::Fxaa );   // 现在只有 Direct3D 11 说 true
look.hdr  = win32rhi::supports( win32rhi::Feature::Hdr );    // 编进去了（COWKIT_WIN32RHI_HDR，默认 ON）而且是 Direct3D 11
win32rhi::setLook( look );                                   // 所有 Presenter 下一次 present 起生效
...
presenter->refreshHdr();          // 每隔几秒问一次：显示器的 HDR 开没开、SDR 白多亮；返回 true 就重新 present
presenter->hdrState();            // on / white / peak（尼特）/ why（没开的原因）
```

- FXAA：斜线、曲线的锯齿抹平。文字抹了会发毛：画完文字把那块像素的最高字节或上 `win32rhi::MarkSharp`，它和周围一圈就原样出。
- HDR：显示器在 Windows 里开了 HDR 才出 HDR（交换链换成 16 位浮点 scRGB）。灰色按系统的 SDR 白出（和别的窗口一样亮），
  鲜艳的颜色最多到 SDR 白的 `boost`（1.5）倍，不超过显示器峰值。界面元素（图例、浮层）或上 `win32rhi::MarkUi`，就固定在 SDR 白。
- 只给 XP / Vista / 7 的构建用 `-DCOWKIT_WIN32RHI_HDR=OFF`，HDR 一行都不编。同一个 exe 要跑 7 也要跑 10 就保持 ON：
  新接口全是运行时问出来的，老系统回答“没有”而已。
- MSAA 不在这层：它要 GPU 自己画三角形和线才有用，这里拿到手的已经是画好的图。
- 测试：`tests/rhi_look.cpp`（独立构建里叫 `rhi_look`）。不看屏幕，看交换链里实际画出来的值；HDR 用 `Look::testWhite / testPeak`
  假装显示器开着 HDR，所以没有 HDR 显示器也能测。最后几行会打印这台机器的显示器实际怎么回答。
- 自己写了 Presenter 子类、或者有按 0.37.37 头文件编好的目标文件：要重编（Presenter 多了三个虚函数）。

## 0.37.35.00 · Qt Adapter

[Windows 构建、示例和接口说明](qt/README.md)。从猫包根目录运行 call win32rhi\tests\run_qt.cmd 5 或 6。原生 Win32RHI 仍可独立构建。

## 0.37.34.01 · Windows 回归

在 0.37.34.01 根目录执行 call win32rhi\tests\run_rhi.cmd。需要同时验证 POSIX 和 Vulkan 验证层时执行 call run_regression.cmd。保留 Win32RHI 和 Metal 目录原名。下文旧版本路径用于历史复现。

## 0.37.34.00 · OpenGL ES 3.x

在 Windows x64 Native Tools 命令行运行，测试时保持窗口可见。

```bat
cd /d G:\dev\cowkit_0.37.34.00
call win32rhi\tests\run_rhi.cmd
```

构建和运行日志在 win32rhi\out 的 rhi_build.log、rhi_run.log。最后一项为 gles，失败会返回非零。复测此项直接运行 win32rhi\out\rhi_smoke.exe gles。自动按 WGL、EGL 顺序尝试，每条路径从 ES 3.2 到 3.0。成功日志包含提供方、成功请求值和实际 GL_VERSION。检查实际上下文必须是 OpenGL ES，使用 GLSL ES 300，GL_RGBA8 上传后在片元着色器交换红蓝。该版本不支持 ES 2.0，也不包含 Android 窗口宿主。

- COWKIT_GLES_PROVIDER 可设 auto、wgl 或 egl。WGL 使用驱动的 ES profile，无需额外 DLL。EGL 需要来自同一发行版且与程序位数一致的 libEGL.dll、libGLESv2.dll 及其运行时依赖，放在 EXE 旁。测试程序位于 win32rhi\out。包内不分发 ANGLE。运行时加载失败不能视为 ES 通过。
- COWKIT_GLES_VERSION 可设 auto、3.2、3.1 或 3.0。明确设值时只请求该版本，允许驱动返回更高兼容的 ES 版本。与 COWKIT_GL_VERSION 独立。
- 统一接口 start(Api::OpenGLES, false, why)。X11 的 WIN32 模式使用 COWKIT_X11_RHI=gles，自动选择顺序保持已有五个 GPU 后端优先，随后 ES，再退回 GDI。
- 先销毁 Presenter，再 stop。单 UI 线程。EGL 使用默认 display，宿主如共用 display 应先完成自己的 EGL 初始化，并在 CowKit 停止后再销毁。

Linux 仅测试 EGL 离屏管线，在 win32rhi 目录下运行：

```sh
g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined tests/es_headless.cpp -ldl -o /tmp/escheck-bin
for v in 3.2 3.1 3.0; do EGL_PLATFORM=surfaceless MESA_GLES_VERSION_OVERRIDE=$v /tmp/escheck-bin || exit 1; done
```


## 0.37.33.00 · Windows Vulkan 与 macOS Metal

Windows 的 VS x64 Native Tools 命令行，保持测试窗口可见：

```bat
cd /d G:\dev\cowkit_0.37.33.00
call win32rhi\tests\run_rhi.cmd
```

统一入口依次测试 GL auto、GL 3.3、D3D9、D3D11、D3D12 和 Vulkan。日志在 win32rhi\out 下的 rhi_build.log 和 rhi_run.log。单测可执行 win32rhi\out\rhi_smoke.exe vulkan。额外的 call win32rhi\tests\validate_vulkan.cmd 使用 x64 SDK 的 Khronos 验证层，查看 vulkan_validation.log 中层加载记录和诊断，单看像素 PASS 不能确认层已工作。

优先使用 VULKAN_SDK，再找 C:\VulkanSDK\1.4.363.0，最后用包内 Khronos 头。run_rhi.cmd bundled 强制包内版本。独立 CMake 用 -DCOWKIT_USE_VULKAN_SDK=OFF 可选包内版本。CowKit X11 的内嵌构建使用包内版本。SDK 版本、运行时报告的设备 API 和程序使用的功能级别彼此独立。

Vulkan 使用 1.0 基础命令和 KHR_surface、KHR_win32_surface、KHR_swapchain。要求同一图形和呈现队列、可写入的不透明 UNORM 交换链、可用的 blit 格式以及主机可见的一致性内存。每窗独立纹理、上传缓冲和交换链。局部上传后使用最近邻 blit，超出客户区先缩放再裁剪。采用同步提交，目标为正确呈现，尚未做多帧流水线优化。仅从系统目录动态加载运行时。独立调用 start(Api::Vulkan, false, why)，X11 的 Windows 宿主可设置 COWKIT_X11_RHI=vulkan。自动顺序 D3D11 → D3D12 → OpenGL → D3D9 → Vulkan → GDI。

macOS 需要 Apple SDK 和 Metal 设备。单独从猫包目录构建：

```sh
cmake -S win32rhi -B build-metal -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build-metal
ctest --test-dir build-metal --output-on-failure
```

宿主使用 start(Api::Metal,false,why)，给 createPresenter 传入 (__bridge void*)layer。CAMetalLayer 使用默认设备和 BGRA8Unorm。宿主负责把图层放到视图中并更新 drawableSize，单位为物理像素。在主线程调用，先释放所有 Presenter 再 stop。测试验证分派和离屏纹理回读，仍需另验屏幕显示。Metal 只在 macOS 编译。

## 0.37.32.00 · OpenGL Core 4.6 到 3.3

在 VS x64 Native Tools 命令行执行，桌面保持可见，测试窗口不要遮挡。全程通过 win32rhi.h 选择 API，不需要 Qt、X11 或 Nestopia。

```bat
cd /d G:\dev\cowkit_0.37.32.00
call win32rhi\tests\run_rhi.cmd
```

日志在 win32rhi\out\rhi_build.log 和 rhi_run.log。自动依次测试 OpenGL 自动协商、请求 3.3、D3D9、D3D11、D3D12。任一后端不可用或像素不正确，脚本返回非零，继续报告其他后端。旧 run_smoke.cmd 仍可单独测试 GL 和 D3D9。

默认 COWKIT_GL_VERSION=auto，依次请求 4.6、4.5、4.4、4.3、4.2、4.1、4.0、3.3 Core。创建、绑定、版本检查、管线初始化失败时尝试下一版。仍使用 GLSL 330，不依赖更高版本专属特性。日志中 requested 是成功的请求值，actual 为 GL_VERSION。驱动可返回更高的兼容版本。指定版本时不降级，例如在上述脚本编译成功后单独验证 4.6：

```bat
set "COWKIT_GL_VERSION=4.6"
win32rhi\out\rhi_smoke.exe opengl
set "COWKIT_GL_VERSION="
```

独立 CMake 构建也可以用 cmake -S win32rhi -B build-rhi -A x64，然后 cmake --build build-rhi --config Release 和 ctest --test-dir build-rhi -C Release --output-on-failure。新宿主可用 add_subdirectory(path/to/win32rhi) 并链接 CowKit::Win32RHI。已有 cowkit_x11 编译这组源文件时避免重复引入。

## 0.37.31.02 · Windows 10 优先，OpenGL 3.3 Core

`COWKIT_X11_RHI=opengl` 强制选择 Win32RHI 的 OpenGL。初始化失败时记录原因并退到 GDI。自动顺序为 D3D11 → D3D12 → OpenGL → D3D9 → Vulkan → ES → GDI（Forrest 2026-12-21 定：保留这个顺序）。程序运行时从系统目录加载 opengl32.dll。先用 WGL_ARB_create_context 从 4.6 Core 请求到 3.3 Core；都不行（或驱动没有 WGL_ARB_create_context，比如 XP、老显卡）再用 wglCreateContext 的普通上下文走 **OpenGL 2.1（GLSL 120）**（0.37.35.01）。`COWKIT_GL_VERSION=2.1` 只试 2.1。2.1 的着色器不用 gl_VertexID、texelFetch 和整数运算：三角形来自顶点属性，取像素 floor((p+0.5)·纹理尺寸/图尺寸)，在 Mesa 上和 Core 路的整数公式逐像素比过（tests/run_gl21_headless.sh，Linux）。启动信息显示实际渲染器及版本，2.1 时写 "requested 2.1"。

UI 线程共享一个上下文，恢复调用前的 WGL 绑定。每窗一个禁用输入的自有 DC 子窗口和一张纹理，避免修改原 HWND 的像素格式，回退时销毁子窗口。GLSL 330 全屏三角形按像素中心取样，忽略 DIB 高字节。glTexSubImage2D 配合 GL_UNPACK_ROW_LENGTH 更新裁剪后的区域。上下文丢失、交换失败交给宿主重建。Win32 真机需验收窗口遮挡恢复、菜单、鼠标、缩放和 GDI 回退。

在 VS 2026 的 x64 Native Tools Command Prompt 里执行。下载目录为 D:\BaiduNetdiskDownload，解压到 G:\dev。测试时保持桌面可见，勿遮挡窗口。脚本分别编译并运行 OpenGL 和 D3D9，任一失败都会返回非零值。两项都不需要 Qt、Consed 或 libX11。

```bat
if not exist G:\dev mkdir G:\dev
tar -xzf "D:\BaiduNetdiskDownload\cowkit_0.37.31.02.tar.gz" -C "G:\dev"
cd /d G:\dev\cowkit_0.37.31.02
call win32rhi\tests\run_smoke.cmd
```

根目录日志：opengl_build.log、opengl_run.log、d3d9_build.log、d3d9_run.log。单项编译失败时该项不会启动，旧运行日志不代表本次结果。

## 0.37.31.01 · Direct3D 9（待 Windows 验收）

`d3d9/` 使用系统目录里的 d3d9.dll 和 Direct3DCreate9。选择经典 HAL 设备、固定管线和点采样，避免依赖 D3DX、着色器编译器和 D3D9Ex。软件顶点处理只处理四个顶点。GDI 仍负责生成像素。此后端与 Qt QRhi 无关。

在窗口线程上共用一个设备，隐藏窗口持有主交换链，每个客户窗口使用附加交换链。按 stride 和 Pitch 写入 X8R8G8B8 托管纹理，裁剪脏区，必要时补齐到二次幂或正方形。用半像素偏移对齐像素中心。客户区变化时重建交换链并全量上传。TestCooperativeLevel 报 DEVICENOTRESET 时先释放所有附加交换链再 Reset。仍不可用则交给上层执行设备重建或 GDI 回退。退出前先释放全部 Presenter，再 stop()。

### 独立测试

在解压后的 CowKit 根目录用 x64 或 x86 Native Tools Command Prompt 执行。桌面保持可见，使用 SDR、32 位颜色，勿遮挡测试窗口。测试只链接本后端，没有 GDI 回退。XP 运行还需要兼容 XP 的工具链及运行库。

```bat
cl /nologo /std:c++17 /EHsc /utf-8 /W4 /WX win32rhi\tests\d3d9_smoke.cpp win32rhi\d3d9\rhi_d3d9.cpp user32.lib gdi32.lib /Fe:d3d9_smoke.exe > d3d9_build.log 2>&1
if errorlevel 1 (type d3d9_build.log) else (type d3d9_build.log & d3d9_smoke.exe > d3d9_run.log 2>&1 & type d3d9_run.log)
```

完整集成测试还需宿主提供 libX11 源码并启用 WIN32、COWKIT_X11_WIN32RHI、COWKIT_X11_TESTS。在该宿主构建目录执行 `ctest -C Release -R xpresenttest --output-on-failure -V -O present.log`。检查 opengl、d3d9 各五项测试及旧后端。详见 TESTS.md。

> **Win32RHI: a Qt-free presenting layer for Windows -- Direct3D 11, 12 and 9 implemented (GDI fallback),
> OpenGL Core 4.6 to 3.3 implemented, Vulkan presentation added, macOS Metal experimental. Win32's counterpart of Qt's QRhi.**
>
> 一句话（0.37.31，Forrest Cowcat 2026-12-20 "win32rhi 就是 windows sdk没做的东西 我给补上"）：Qt 有 QRhi，原生 Win32 没有对应的东西，这里补上。
> 它不替代 Windows SDK：Direct3D、DXGI 都是 SDK 给的原料；Win32RHI 在它们上面加一层——一个接口、各后端同样的呈现约定、
> 按顺序挑后端、设备丢失时重建、不行就退回 GDI 并说明原因。现在做的是**呈现**（把 CPU 画好的图交给显卡显示，tier 3a）；
> 用显卡**直接画**（3d）还没做。做完的后端写"today"，没做的写"planned"——不多说。

CowKit 0.37.18 起（tier 3a-R1 / R2；0.37.19：R3 Direct3D 12，Forrest Cowcat 2026-12-18 "那就自己写 开始"）。不带 Qt、不带 X 的 Windows GPU 图形层，
思路像 Qt 的 QRhi：一个小接口，下面挂各家 GPU API。自己写的，MIT（见猫包 LICENSE）。

- `win32rhi.h`：接口。只用 `<cstdint>` / `<string>`，窗口是 `void*` 的 HWND。
  - `start(api, allowSoftware, why)` / `stop()` / `started()` / `info()`：整个程序一个设备。
  - `createPresenter(hwnd, why)` → `Presenter::present(image, dstW, dstH, dirty, n, fill)`：一个窗口一个，
    把 CPU 的图（32 位 DIB 的排法）按最近邻放大贴到窗口上，只上传改过的矩形；返回 Ok / DeviceLost / Failed。
  - `setVsync(bool)` / `vsync()`（0.37.35.55.06）：present 时等屏幕的垂直同步（每帧整张出、出得匀）。默认关（和以前一样，马上出，
    可能撕裂）。每次 present 都读：D3D11 / D3D12 `Present(1, 0)`；D3D9 窗口的交换链按 `D3DPRESENT_INTERVAL_ONE` 重建；
    OpenGL、OpenGL ES 交换间隔 1（没有 WGL_EXT_swap_control 就照驱动自己的设置）。Vulkan 一直是 FIFO（本来就等），Metal 是系统的。
- `d3d11/`：Direct3D 11 后端（R2）。flip 模型交换链（Win10 FLIP_DISCARD，8 / 8.1 FLIP_SEQUENTIAL，再不行旧的 DISCARD），
  图在同尺寸纹理里，每次 present 用一个三角形画满整个客户区（Texture2D.Load 取像素中心下的那个像素：任何缩放下都是清楚的
  X 像素，同 StretchDIBits 的 COLORONCOLOR），图外面用填充色。d3d11.dll、d3dcompiler_47.dll（D3DCompile）运行时才找：
  程序不多导入任何 DLL，没有 Direct3D 11 的地方也照样启动，start() 说明原因。着色器启动时从源码编，不放二进制。
  软件适配器（Microsoft Basic Render Driver / WARP）默认不用（CPU 路更好），`COWKIT_X11_RHI_SOFTWARE=1` 才用。
- `d3d12/`：Direct3D 12 后端（R3，0.37.19）。做的事和 d3d11/ 一样：flip 交换链（FLIP_DISCARD，不行 FLIP_SEQUENTIAL）、同尺寸纹理、
  只拷改过的矩形（经过一个按纹理拷贝排法的 upload buffer，一直 map 着）、同一个着色器（两组数用 root constants 给）、Present(0, 0)。
  Direct3D 12 的同步要自己管：每次 present 等 GPU 做完（fence）再返回，所以 upload buffer 和 command allocator 下次可以直接再用。
  适配器按 DXGI 给的顺序找第一个有 Direct3D 12 驱动的硬件适配器；d3d12.dll、dxgi.dll 也是运行时才找。
- 选择顺序（cowkit_x11 的 Win32 窗口）：强制（COWKIT_X11_RHI）只试那一个；存下的选择先试它，再试别的；自动 = Direct3D 11，
  不行 Direct3D 12、OpenGL，再试 Direct3D 9；都不行 GDI。"presented by" 那行写出哪个没起来、为什么。
- HDR（0.37.35.08）：Direct3D 11、12 的 presenter 可以换成 FP16 / scRGB 交换链，图的最高字节说哪个像素可以提亮
  （255 可以，0 照 SDR 白）。显示器或系统没开 HDR、或者没有 IDXGISwapChain3 就开不了，返回原因。真的 HDR 显示器还没试过。
- 待做：GPU 直接绘图。

用的人：cowkit_x11 的 Win32 窗口（tier 3a）。COWKIT_X11_WIN32RHI=ON（默认）时编进去；运行时：环境变量
`COWKIT_X11_RHI=off|d3d11|d3d12|opengl|d3d9|vulkan`（强制），否则存下的选择（Graphics API 菜单：Automatic / Direct3D 11 / Direct3D 12 / OpenGL / Direct3D 9 / Vulkan / Off），否则自动（11 → 12 → OpenGL → 9 → Vulkan）。
起不来就 GDI（StretchDIBits）出图；运行中设备丢了（驱动更新、TDR、显卡拔了）就重建设备（一次运行最多 3 次），
present 出别的错或重建不成，就所有窗口改回 GDI——画面在 GDI 画的 DIB 里，什么都不丢。

测试：xpresenttest（屏幕上的像素和 X 的图逐块比）跑四遍——自动（Direct3D 11）、`COWKIT_X11_RHI=off`（GDI）、
`COWKIT_X11_RHI_TEST_LOSE=2`（第 3 次 present 当作设备丢失：重建）、`COWKIT_X11_RHI_TEST_FAIL=2`（当作出错：改回 GDI）。
`COWKIT_X11_RHI_TRACE=1`：每次 present 打一行（调试用）。
0.37.19 再加两遍：`COWKIT_X11_RHI=d3d12`（强制 Direct3D 12）、`COWKIT_X11_RHI_TEST_REFUSE=d3d11`（当作 Direct3D 11 起不来：自动要接着选 Direct3D 12）。
