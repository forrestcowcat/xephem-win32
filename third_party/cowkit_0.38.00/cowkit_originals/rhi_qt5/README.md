# cowkit_originals/rhi_qt5 · Qt 5.15 上用显卡画控件

Qt 6.7 有 QRhiWidget，Qt 5.15 没有，这里补上。来自 Consed Qt port 29.1.0.19（Qt 5 线），requested by Forrest Cowcat。自己写的，MIT；不含 Consed 代码，也不含 Qt 代码。

**需要**：打过菲猫包 `not_cowkit_qtbase/5.15.2` 补丁的 Qt 5.15.2（公开 QRhi）。没打补丁的 Qt 5 自动跳过，不报错。

| 文件 | 作用 |
|---|---|
| `rhiWidget_qt5.h/.cpp` | `RhiWidgetQt5`：用法同 QRhiWidget。OpenGL、Vulkan、Direct3D 11、Metal；补丁里有 D3D9 时加上 Direct3D 9。设备丢失后自己重建 |
| `rhiHdr_qt5.h/.cpp` | HDR：只在 Windows 10 / 11 的 Direct3D 11 上起作用，运行时判断；默认关，记住用户的选择（`UiSettings`：rhiHdrOn） |
| `shaders/` | 三个着色器，`.qsb` 已编好（QSB 5，Qt 6 的 qsb 写的 Qt 5 读不了） |
| `dxbcForQsb_qt5/` | 在 Windows 上给 `.qsb` 加 D3D 字节码。**Direct3D 9 必须先跑它**；Direct3D 11 跑了启动快，Vista / 7 上也不用找编译器 |
| `tests/` | `rhiWidget_qt5_test`：每个后端画一张彩条图，跟屏幕逐像素比。`windowPixels_win`：截窗口、比图，别的测试也能用 |

用法：CMake 链接 `cowkit_rhi_qt5`，程序里调一次 `Q_INIT_RESOURCE( rhiWidget_qt5 )`；qmake 用 `include( .../rhi_qt5.pri )`。

```cpp
class MyArea : public cowkit::originals::RhiWidgetQt5 {
   void initialize( QRhiCommandBuffer* ) override;   // 做 buffer、pipeline
   void render( QRhiCommandBuffer* cb ) override;    // 画进 renderTarget()
   void releaseResources() override;                 // QRhi 没了之前放掉
   // HDR 时颜色最亮到哪：return RhiHdrQt5::fColorsUpTo( fSdrWhite, fPeak );
};
area->setApi( RhiWidgetQt5::Api::Direct3D11 );
```

要注意：
- 它是原生子窗口，盖在同一窗口的普通控件上面，要画在它上面的东西得画进它自己里。
- 自己的着色器，uniform 块必须起名字，同一个程序里两个块不能同名，否则 Qt 5.15 的 OpenGL 找不到，画面是黑的。
- Qt 5.15 的 Vulkan：先设 pipeline 再设 viewport，反过来会崩。
