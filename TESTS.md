# 测试清单和记录（版本 01，2026-12-18，Ubuntu 24.04，gcc 13.3）

| 测试 | 结果 |
|---|---|
| 从本包解压后全新编译 | 见文末 |
| ctest：layers_have_no_gui、data_without_gui、astro_regression | 3/3 |
| 故意在 data/ 里加一行 Xm 头文件，检查会报错 | 会 |
| libastro 与原版 C 逐位对比：29 个内置天体 + 4000 个星表天体，1600 到 2400 年，41740 次位置计算，外加升落、章动、岁差、星座 | -O0、-O2 都完全相同 |
| 与原版 C 的窗口截图逐像素对比：主窗口和 11 个视图，共 23 张，冻结同一时刻 | 差 0 像素 |
| AddressSanitizer + UBSan：11 个视图各自打开，脚本点菜单和弹出菜单 | 0 报错 |
| 自有代码编译警告（-Wall -Wwrite-strings） | 0 |

## 还没测的（请 Forrest 试）
1. WSLg 里正常用一遍：改时间地点、星空缩放拖动、点天体弹窗、保存设置再重开。
2. 打印（PostScript）。缓冲区改动最多的就是这里：木星、火星、土星、天王星卫星页，星空，曲线图。
3. 联网：卫星和彗星数据更新、DSS 图像、GSC/USNO 在线星表、代理设置。
4. FIFO 和 INDI 望远镜连接。
5. 站点对话框里改时区（bug 5 动过）。
6. MSVC、Windows、ARM：都没编过。

## 从包里重编
解压到新目录，按 README 的命令：0 错误，自有代码 0 警告（第三方 libpng 1 个，原样没动），ctest 3/3，像素对比 23/23 相同。

# 版本 02（2026-12-18）
改动：BUGFIXES 第 11 到 13 条。

| 测试 | 结果 |
|---|---|
| 星空：打开后第 1、2、3 次右键，按住 0.1 秒和 0.35 秒各一轮 | 6/6 菜单留住（01 版和原版：第 1 次必丢，0.35 秒全丢） |
| 地球、月面、火星、木星、Night at a Glance：打开后第 1 次右键 | 菜单都留住 |
| 土星、天王星、太阳系：同上 | 没点到天体，没弹菜单，未验证 |
| 窗口截图与原版 C 逐像素对比 | 23/23 相同 |
| 编译警告（含第三方） / ctest | 0 / 3/3 |
| Forrest 的机器（Win10 WSL，gcc 13.3）上的 01 版 | 编译 0 错误；主窗口、改纽约、日历、星空、滚动条、右键 Center + Zoom 正常 |

要测：上面没验证的三个窗口的第一次右键；列表和文本框的双击（时限变了）。

# 版本 03（2026-12-18）
改动：BUGFIXES 第 14 条（月面下半截黑）；新增 tests/gui_test.py。

| 测试 | 结果 |
|---|---|
| gui_test.py 全套 46 项（从本包编出来的程序） | 46/46，405 秒 |
| 脚本对照 02 版：月面纯黑条 | FAIL，能查出来（123 行） |
| 脚本对照原版 C：星空、地球第一次右键 | FAIL，能查出来 |
| 窗口截图与原版 C 逐像素对比 | 22/23 相同，不同的一张是修好的月面 |
| 编译警告（含第三方） | 0 |

脚本管不到、要人测的：打印出来的内容对不对；联网下载；设置保存后重开；改时区对话框；FIFO 和 INDI 望远镜；
WSLg 窗口边框、字体；画面内容在天文上对不对（数值由 astro_regression 管）。

# 版本 09（2026-12-19）
改动：拆 netmenu（网络代码进 data/net.cpp）；BUGFIXES 第 15 条；猫包 0.37.23.04（XEphem 用的 X 字体）。

| 测试 | 结果 |
|---|---|
| net_without_gui（新）：不链界面，假代理（带 / 不带认证）、假 SOCKS 4（同意 / 拒绝）、连关着的端口 | 5 项全对，请求逐字节对 |
| 系统 Motif 版 ctest / 自有代码警告 | 4/4 / 0 |
| tests/gui_test.py（系统 Motif，Xvfb） | 45 过 0 没过 1 跳过 |
| 猫包版 ctest（offscreen 和 Xvfb + xcb） | 12/12 |
| 猫包 xfonttest：14 个字体的度量和每个字的像素，对真 X server | 14/14 相同 |
| 主窗口截图：猫包版 对 系统 Motif + 真 X server（装了 xfonts-75dpi / 100dpi），同一秒 | 0 像素不同 |

没测：网络设置对话框本身（勾选、填写、Ok）在真网络上用一遍；QRhi 版（这里只有 Qt 6.4.2）。

# 版本 10（2026-12-19）
改动：Windows（MSVC）编法，用猫包的 POSIX 补丁（cowkit_posix/prelude）；网络走 Winsock；帮助页、Endless Sun 用 Windows 的程序打开；猫包 0.37.23.05（prelude 补 fnmatch、strptime、pipe、O_NONBLOCK）。Linux 上程序的行为不变。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版 ctest / 自有代码警告 | 4/4 / 0 |
| 猫包版 ctest（offscreen） | 13/13（多了 cowkit_posix_text_compat） |
| cowkit_posix_text_compat：prelude 的 fnmatch、strptime 对 glibc（随机模式 × 随机串、XEphem 用的模式） | ctest 30 万组相同；另跑 5 个种子各 200 万组相同 |
| NULL 当 nullptr 编（Windows 的 prelude 在 64 位 C++ 里这样定义） | xephem 全部编过 |
| -Wvla -Wpedantic（MSVC 不认的 GCC 写法） | 没有 VLA；%1$s 这种带位置的格式已改掉 |

没测：**MSVC 没在这里编过**（这里没有 Windows），等 Forrest 的 build.log；Windows 上的网络、帮助页、Endless Sun。

# 版本 11（2026-12-19）
改动：Forrest 用 MSVC（VS 2026，SDK 10.0.28000）编 10 的 build.log：279 个错，按原因是 6 类，都改了（见 README "在 Windows 上编"）；猫包 0.37.23.06。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版 ctest / 自有代码警告 | 4/4 / 0 |
| 猫包版 ctest（offscreen） | 13/13 |
| windows.h 撞名：用 mingw-w64 的 windows.h（加 / 不加 WIN32_LEAN_AND_MEAN、NOGDI）预处理，取它的宏、类型、枚举、函数名，跟 XEphem 自己定义的名字对 | 不加：CONST CY FIXED POINT（FIXED、CY 正是 MSVC 报的）；加了：只剩 CONST（compiler.cpp 不带 windows.h）和 POINT（已改名） |

没测：MSVC 还是要 Forrest 再编一遍。

# 版本 12（2026-12-19）
改动：只有猫包 0.37.23.07（prelude 的 pthread_compat.cpp 不用 C++20 的 atomic_ref，prelude 回到 C++17）。xephem 代码和 11 相同。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版 ctest / 自有代码警告 | 4/4 / 0 |
| 猫包版 ctest（offscreen） | 13/13 |
| 新的 Interlocked 写法：mingw-w64 x86_64，-std=c++17 -Wall -Wextra，编出来跑一次（同一个槽两次拿到同一个对象，删掉后槽为空） | 0 警告；没有 wine，没跑 |

没测：MSVC。

# 版本 13（2026-12-19）
改动：英文 README.md（原来的中文说明改名 README.zh-CN.md），docs/windows_msvc_d3d11.png（Forrest 的 Windows 截图裁的）；run.sh / run.cmd 用 TELHOME 指数据目录，不再写 ~/.xephem/XEphem。程序代码和 12 相同。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版 ctest / 自有代码警告 | 4/4 / 0 |
| 空的 HOME + TELHOME=本目录/GUI，在 Xvfb 上开 20 秒 | 开起来，没有 "can not find"、没有 abort |
| Windows（12，Forrest）：MSVC、QRhi Direct3D 11 | 主窗口、星空正常；ctest 13/14（cowkit_x11_xpresenttest 截到整屏 edf2fa，待重跑） |

# 版本 14（2026-12-19）
改动：拆行星与卫星视图（木星、土星、天王星、火卫）。画什么、在哪画、哪里能用鼠标点选，搬进 data/（moonview.h；jupview.cpp、satview.cpp、moonview.cpp，结果是一张绘图清单 data/drawlist.h）；GUI 只剩 Motif 控件、读贴图、按清单用 X 和 PostScript 画（GUI/xephem/drawlist_x.cpp）。四个界面文件共少了约 1170 行。修了两个原版 bug（BUGFIXES 16、17）。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版 ctest / 自有代码警告 | 5/5（新的 views_without_gui）/ 0 |
| 猫包版 ctest（Xvfb）/ 自有代码警告 | 14/14 / 0 |
| views_without_gui：不链界面，木星 12 年 1320 张图，土星、天王星、火卫 621 张 | 贴图外读取 0（修之前 248），清单结构、选取表和画出的卫星对得上；点选规则（最近、平手取先、10 像素内） |
| tests/view_shots.py：冻结时间（2026-12-19 22:00 UTC），29 个窗口截图 + 8 份打印的 PostScript，和从 13 发布包干净编出来的比 | 28 张逐像素相同；JupViewUp_alt 差 5 个像素（BUGFIXES 16），对应的 PostScript 差同样 5 个，其余 7 份逐字节相同 |
| 同上，去掉 saturnNN.gif（土星改用线条画） | 6 张截图、2 份 PostScript 全同 |
| 新的 data/*.cpp 用 mingw-w64 g++ -std=c++17 编 | 无错（MSVC 待 Forrest） |

# 版本 15（2026-12-19，小测）
改动：拆火星视图。投影（经纬度和图上坐标互换、地平线方位）、火星盘面（地图形变、阴影、视宁度模糊）、地物表（读 mars_db、点选）、网格、地物名、方位字母、大小标尺搬进 data/marsview.cpp，画法同 14 的绘图清单；GUI/xephem/marsmenu.cpp 剩控件、读 jpg、红色色阶、放大镜，少了约 540 行。修了一个原版 bug（BUGFIXES 18）。
按 Forrest 定的：15、16、17 小测（只测改到的），18 全测。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版 ctest / 自有代码警告 | 5/5 / 0 |
| views_without_gui 新加的火星部分：843 个地物 26 类、按名字排好；经纬度和坐标来回一致；盘面里外；网格、地物名、方位字母；手动定中心时不画方位和中心叉；在地物位置上点得到地物；300 字符长名字一行被跳过 | 全过 |
| tests/view_shots.py --only MarsViewUp（新加的 _alt：关网格、上下左右翻转、标 4 类地物、视宁度 2"；两种都打印 PostScript），和 14 比 | 2 张截图逐像素相同，2 份 PostScript 逐字节相同 |
| 同上 --only Mars（火卫视图，14 拆的） | 7 张截图、2 份 PostScript 相同 |
| data/marsview.cpp 用 mingw-w64 g++ -std=c++17 查语法 | 无错 |

view_shots 用法：`python3 tests/view_shots.py --bin 旧/build/xephem --out a`，同样对新的跑一次到 b，再 `--compare a b`。要 Xvfb、xdotool、x11-utils、imagemagick。

# 版本 16（2026-12-19，小测）
改动：DSS 图像下载不再 fork。原来 skyfits.cpp fork 一个子进程解 https、再 fork/exec 一个 gunzip，用管道串起来；
Windows 上两样都没有。现在 data/dss.cpp 在同一个进程里读（DssFetch：发请求、读 HTTP 头、边收边用 zlib 解压、
看 FITS 头算出总大小、收齐后 readFITSmem），GUI 用一个 20 毫秒的定时器去收（原来是 XtAppAddInput 盯管道），
进度条、Stop、出错和服务器回网页时的提示照旧。请求总是要压缩的（原来没装 gunzip 时要不压缩的）。
修了一个原版 bug（BUGFIXES 19）。netmenu 测代理时关套接字改用 net_close（Windows 上套接字不是文件描述符）。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版 ctest / 自有代码警告 | 7/7 / 0 |
| dss_without_gui（新，tests/dss_test.cpp，不链界面）：ESO、STScI 请求逐字节对 15 的写法；300×211 的 FITS 用 zlib 压缩，按 1、7、333、4096 字节和整块喂进去，压缩和不压缩，结果和直接 readFITSmem 一样；两段 gzip 接着（gunzip 也认）；收一半时百分比在中间、不给结果；坏的 gzip、网页代替 FITS、BITPIX 32 报原来的错；Linux 上再用 socketpair 走一遍 HTTP 头 + 分段到达的正文，和中途断掉 | 全过；AddressSanitizer + UBSan 下也全过 |
| dss_https（新，Linux）：tests/fake_dss.py 在 127.0.0.1 上当代理（CONNECT）再自己做 TLS 服务器，回压缩的 FITS，发完 10 秒才断 | 过，0 秒收完；把 BUGFIXES 19 的改动去掉就要 10 秒、FAIL |
| 真程序走一遍（Xvfb）：XEphem 设代理指向 fake_dss.py，星空 Images → Load and save... → Get，STScI 和 ESO 各一次 | 图下载、解压、显示，按图里的 WCS 命名 0535-0523.fts，星空转到图中心 5:35:17 −5:23；服务器回网页时弹 "Message from server in File -> System log"，日志里是网页内容，同原版 |
| tests/view_shots.py --only SkyViewUp 和 15 比；Sky FITS 对话框截图和 15 比 | 都是 0 像素不同 |
| data/dss.cpp、data/net.cpp、tests/dss_test.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查语法（有 / 没有 OpenSSL） | 无错（顺带查出 dss.cpp 里 net.h 要放在 astro.h 前面，同 xephem.h 的规矩，已改） |
| 猫包版 ctest（Xvfb） | 16/16，自有代码 0 警告 |

要 Forrest 试：真的从 STScI、ESO 下一张（Linux 和 Windows 各一次）；Windows 要有 OpenSSL 才有 https。

# 版本 17（2026-12-19，小测）
改动：INDI 面板不再用 fdopen 套接字。原来 indimenu.cpp 把连 INDI 服务器的套接字 fdopen 成 FILE，fprintf 写 XML，read 读，fclose 关；
Windows 的套接字不是 C 运行库的文件描述符，这些都不行。现在 data/indilink.cpp（IndiLink）负责连接、格式化后用 sendbytes 发、net_read 收、
liblilxml 解析；连不上时照旧把 XML 打到标准输出（原版的跟踪）。界面仍用 XtAppAddInput 等套接字（猫包的 Xt 用 select 看，Windows 的 select 认套接字）。
修了原版 bug：BUGFIXES 20（发文件出错的提示会崩、读已释放的内存）、21（5 处把外来文字当 printf 格式，ucac 的 size_t 格式在 64 位 Windows 上不对；
xe_msg、host_msg 加了 printf 格式检查）。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版 ctest / 自有代码警告 | 8/8 / 0 |
| indi_without_gui（新，tests/indi_test.cpp，Linux）：同一串面板消息（getProperties、newNumber/Switch/Text、3000 字符的文字、5000 字节的 BLOB 按 72 字符一行）分别用原版的 fdopen + 不缓冲 fprintf 和 IndiLink 发给本机的小服务器 | 10911 字节逐字节相同 |
| 同上：服务器按 1、7、32、4096 字节一段发 4 个元素和 1 个坏元素再断开 | 每段都拿回 4 个完整元素、1 条解析报错，断开时返回 0；每次最多读 32 字节（同原来的 inputCB） |
| 同上：连关着的端口 | 返回 -1 并给出原因，之后 XML 打到标准输出；没连过也没开跟踪时什么都不写并返回 -1 |
| 真程序走一遍（Xvfb）：tests/fake_indi.py 在 127.0.0.1:7624 当 INDI 服务器，星空 Telescope → INDI panel...，点 Connect | 收到 getProperties，面板列出 Fake Telescope 的 Connection、RA Dec、Site 和消息；点设备里的 Connect，服务器收到 newSwitchVector；改 RA 为 6:00:00 按 Set，服务器收到 newNumberVector（RA 6）并回 Ok，面板显示 6:00:00；关 Connect 服务器看到断开；停掉服务器面板清空、Connect 复位 |
| INDI 面板（没连时）截图和 16 比 | 0 像素不同 |
| data/indilink.cpp、data/ucac.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查（有 / 没有 OpenSSL）；GUI/xephem 74 个文件中 62 个也这样查了 printf 格式（其余 12 个 mingw 的线程头和 prelude 冲突，查不了，MSVC 不受影响） | 无错；ucac 的 3 处 `%ld` 就是这样查出来的（Linux 上 long 和 size_t 一样宽，看不出） |
| 猫包版 ctest（Xvfb） | 17/17，自有代码 0 警告 |

要 Forrest 试：有真望远镜或 indiserver 的话连一次（Linux；Windows 上 INDI 这版起应该也能连，没试过）。没有的话 `python3 tests/fake_indi.py` 也行。

# 版本 18（2026-12-19，大测）
改动：拆太阳系视图。眼睛位置、投影（ss_loc）、收藏天体某一时刻的日心坐标、主视图和立体视图怎么画（黄道圈、
小行星彗星每 50 个一批、竖线、轨迹点、太阳的圈、名字）搬进 data/solsysview.cpp，结果是绘图清单；绘图清单多了三种批量画法
（DL_POINTS、DL_SEGMENTS、DL_ARCS，对应 XDrawPoints / XDrawSegments / XDrawArcs 和它们的 XPS 版本）。
GUI/xephem/solsysmenu.cpp 剩控件、收藏天体的点表、轨迹对话框、画笔、点选弹窗，从 2308 行减到约 1860 行。
TrTS（轨迹时间戳）挪到 data/trts.h。修了两个原版 bug（BUGFIXES 22、23）。
按 Forrest 定的规矩，这是第 4 版，全测，对比 14（上一次全测的版本）。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：干净编译 / ctest / 自有代码警告 | 0 错 / 8/8 / 0 |
| 猫包版（Xvfb）：干净编译 / ctest / 自有代码警告 | 0 错 / 17/17 / 0（第三方 10 个，原样） |
| views_without_gui 新加的太阳系部分：眼睛的三个滑块换算、太阳在中心并按视差偏、背面不偏；地球从太阳数据来且约 1 AU；用 tests/solsys_test.edb（130 颗小行星、5 颗彗星）描述主视图和立体视图、有无竖线 4 种：清空、黄道字体、"x AU"、主视图椭圆 / 立体视图 32 点闭合折线、小行星每批不超过 50 个共 3 批且全进 PostScript、轨迹交给界面 2 段、太阳的圈 1 个、名字 3 个（地球写作 Earth）、恒星收藏不画、关掉轨迹只画当前点 | 全过 |
| tests/view_shots.py 全套（新加太阳系 _alt：小行星带竖线、倾斜转向、建轨迹、立体窗口；_alt2：只画点、不标名、从黄道下方看；都打印 PostScript），14 的发布包干净编出来的对比 18 | 35 张截图逐像素相同，12 份 PostScript 逐字节相同 |
| 同上，去掉 saturnNN.gif（土星改用线条画） | 6 张截图、2 份 PostScript 全同 |
| tests/gui_test.py（系统 Motif，Xvfb） | 45 过，0 没过，1 跳过（同 09 起各版） |
| tests/gui_test.py 用猫包版 | 不适用：脚本靠 X 子窗口找绘图区（猫包没有 X 子窗口），里面跑的 ctest 也没给显示；猫包版以上面的 ctest 为准 |
| data/solsysview.cpp、data/drawlist.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错 |
| 资源里写 Stereo.set: True（BUGFIXES 23） | 17 版一开太阳系视图就 BadDrawable 退出；18 版两个窗口都开出来 |

# 版本 19（2026-12-19，小测）
改动：拆数据表。每一格怎么算、怎么格式化（41 列：赤经赤纬、时角、方位高度、星等、自行、大小、相位、距角、光谱、
日心 / 银道 / 黄道坐标、距离和光行时间、三本星图的页码、升起 / 中天 / 落下的时间和方位、在天上的小时数、和某个收藏天体的角距）
搬进 data/datatable.cpp：dt_format 交回文字，和原来 field_log 记给作图、搜索、列表的数值。原来 dm_format 用一串 f_xxx 直接写控件，
星空的弹窗、今夜一览、天体列表要文字时还得借一个隐藏的标签控件转一道，现在直接拿。fs_ra、fs_pangle 等纯字符串格式化挪到
data/fsformat.cpp，DMCol 挪到 data/datatable.h（GUI/xephem/dm.h 照旧可用）。GUI/xephem/datamenu.cpp 从 1849 行减到 1404 行。
修了原版 bug：BUGFIXES 24（英制下气压照公制填成 1010，升落计算永远算不完，XEphem 卡死）。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 9/9 / 0 |
| datatable_without_gui（新，tests/datatable_test.cpp）：tests/datatable_test.fav 的 19 个天体（10 个太阳系天体、天狼星、北极星、南极座σ、M31、椭圆轨道小行星、双曲线和抛物线彗星、低轨和地球同步卫星）在 2026-12-19 22:00 UTC，每个 41 格，高精度 / 公制 / 本地时间和低精度 / 英制 / UTC 两遍，文字、记录的数值、是不是数值逐格和 tests/datatable_test.expected 比 | 1558 格全同 |
| 同一组输入，把 18 版原来的 dm_format、dm_showtim、dm_rs_hrsup、show_constellation 和 formats.cpp 的 f_xxx 原样抽出来（控件换成记录文字和数值的小结构）编一个对照程序，和 19 版逐格比 | 1558 格的文字、数值、类型全同 |
| 同上测试里：34199 hPa 下地平线下 8 度附近、2000 hPa 下地平线下 5 度附近原来会卡死的 5 个高度；1010 hPa 地平线上的折射 | 都马上返回，不加折射；地平线上约 29 角分，同原来 |
| tests/view_shots.py 新加数据表 5 张（默认；_alt / _alt2：测试天体、41 列分两半、高精度、本地时间、_alt 以中心对 2.5 度地平线、_alt2 以上沿并算到太阳的角距；_alt3 / _alt4：低精度、英制、UTC、地心、到月亮的角距），18 版编出来的对比 19 | 5 张逐像素相同 |
| 资源里单位选英制、气压不改（读成 34199 hPa），开数据表 | 18 版卡在 refract 里不动（gdb 看到）；19 版正常打开 |
| data/datatable.cpp、data/fsformat.cpp、tests/datatable_test.cpp、GUI/xephem/datamenu.cpp、formats.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错 |
| 猫包版 ctest（Xvfb） | 18/18，自有代码 0 警告 |

# 版本 20（2026-12-19，小测）
改动：拆作图。Tools → Plot values 画出来的图（GUI/xephem/plot_aux.cpp 的 plot_cartesian、x_ticks、draw_x_label）搬进
data/plotview.cpp：读 .plt、定刻度（数字或日期）、按字体量边距、记下轴、刻度、标签、标题和每条曲线，结果是绘图清单，
界面按清单画（屏幕和 PostScript）。plot_aux.cpp 从 411 行减到 214 行，剩取色、字体、鼠标坐标。没发现新的原版 bug。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 10/10 / 0 |
| plot_without_gui（新，tests/plot_test.cpp）：auxil/analemma.plt 和 tests/plot_test1..4.plt（3 条曲线带标题；12 条、x 是 5 个月的儒略日；x 是 9 天的儒略日；x 是年份、一个标签在顶上），各种翻转、网格、日期显示、窗口大小共 14 种，加原版不画的 3 种（只有标题、没有跨度、41 条曲线），假字体，每一笔和图框逐行和 tests/plot_test.expected 比 | 3579 行全同 |
| 同一组输入，把 19 版原来的 plot_cartesian、x_ticks、draw_x_label 原样抽出来（X 调用换成记录）编一个对照程序，和 20 版比 | 3579 行全同（每一笔的颜色、坐标、文字，三种报错的原文） |
| tests/view_shots.py 新加作图 5 张（Tools → Plot values → Show plot file 选文件；默认 analemma；_alt 双向翻转、无网格、500x400，另一张鼠标在图里显示坐标；_alt2 / _alt3 儒略日按月 / 按天显示为日期；_alt4 年份显示为日期、小窗口），都打印 PostScript，19 版编出来的对比 20 | 6 张截图逐像素相同，5 份 PostScript 逐字节相同（第一次比时鼠标坐标那张不同：拆开后画坐标用的 plt_gc 没设作图字体，坐标字变大了；已在 mk_gcs 里补上） |
| data/plotview.cpp、tests/plot_test.cpp、GUI/xephem/plot_aux.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错 |
| 猫包版 ctest（Xvfb） | 19/19，自有代码 0 警告 |

# 版本 21（2026-12-19，小测）
改动：拆主窗口的计算。mainmenu.cpp 里的时间步进（mm_step_now）、夜间框（mm_twilight）、时间地点各字段（mm_now）、
磁偏角（print_magdecl）、步长那一格（print_tminc）搬进 data/mainview.cpp，交回文字和原来记给作图的数值；
找不到黎明、日落等时交回原版的提示，界面照旧打到系统日志并停下。数据表的格子格式化挪到 data/fsformat.cpp 共用。
mainmenu.cpp 从 2675 行减到 2362 行；控件、输入提示和解析、运行循环留在界面。没发现新的原版 bug。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 11/11 / 0 |
| mainview_without_gui（新，tests/mainview_test.cpp）：纽约、斯瓦尔巴、悉尼、0/0、麦克默多 × 4 个日期（含 1990 年，磁偏角模型不覆盖）× 2 套偏好（本地/UTC、公制/英制、M/D/Y / Y/M/D、高/低精度、2000.0 / 当天、18 / 6 度）：夜间框、时间地点各字段、磁偏角、除"跟电脑时钟"外每种步进的前进和后退；再加每种步进 × 10 种步长的步长格 | 1760 行和 tests/mainview_test.expected 全同（其中 114 次步进按原版报"两天内没有……"） |
| 同一组输入，把 20 版原来的 mm_step_now、mm_twilight、mm_now、print_magdecl、print_tminc 和 formats.cpp 的 f_xxx 原样抽出来（控件换成记录）编对照程序，和 21 版比 | 1760 行全同 |
| tests/view_shots.py 新加主窗口 5 张：默认；_alt 悉尼、英制、UTC、低精度、Y/M/D、当天、6 度，按一次 Update 走到下一个黎明；_alt2 麦克默多，按 Update 找日落（极昼，系统日志报找不到）。20 版编出来的对比 21 | 5 张逐像素相同 |
| data/mainview.cpp、fsformat.cpp、datatable.cpp、tests/mainview_test.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错（GUI/xephem/mainmenu.cpp 同 17 起说的，mingw 的线程头和 prelude 冲突查不了；除此之外无错） |
| 猫包版 ctest（Xvfb） | 20/20，自有代码 0 警告 |

# 版本 22（2026-12-19，大测）
改动：无代码改动。按 Forrest 定的规矩，第 4 版全测：19（数据表）、20（作图）、21（主窗口）三版合起来，对比 18（上一次全测的版本）。
对比用的 18 是 releases/ 里的发布包解开后干净编出来的。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：干净编译 / ctest / 自有代码警告 | 0 错 / 11/11 / 0 |
| 猫包版（Xvfb）：干净编译 / ctest / 自有代码警告 | 0 错 / 20/20 / 0（第三方 11 个，原样） |
| tests/view_shots.py 全套（18 以来新加的数据表 5 张、作图 6 张加 5 份 PostScript、主窗口 5 张都在内），18 对 22 | 51 张截图逐像素相同，17 份 PostScript 逐字节相同 |
| 同上，去掉 saturnNN.gif（土星改用线条画） | 6 张截图、2 份 PostScript 全同 |
| tests/gui_test.py（系统 Motif，Xvfb） | 45 过，0 没过，1 跳过（没有 build.log，同以前各版） |
| tests/gui_test.py 用猫包版 | 不适用（同 18：脚本靠 X 子窗口找绘图区） |
| 解开 22 的发布包干净重编 | 0 错，0 警告，ctest 11/11 |

# 版本 23（2026-12-19，小测）
改动：拆月面视图的图像和地物库。moonmenu.cpp 里读 moon.fts 缩放（m_shrink 的前半）、黑白抖动、翻转、xy2ll / ll2xy、
m_info、地照边界（m_esedges）和灰度（image_setup 的计算）、读 lo/lodb.xml、地物定位和点选最近地物搬进 data/lunarview.cpp；
界面只把灰度换成像素。moonmenu.cpp 从 3927 行减到 3409 行。BUGFIXES 第 25 条（lodb.xml 坏了等待光标一直不消）、
第 26 条（建 X 图像失败时重复 free）。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 12/12 / 0 |
| lunar_without_gui（新，tests/lunar_test.cpp）：moon.fts 按 1 到 6 倍缩小，抖不抖黑白；左右、上下翻转再翻回；图上每 23 像素换经纬度再换回，经度每 15 度看背面；4 个日期 × 本地/UTC × 3 个点的 More info；地照边界和灰度（2 种左右 × 2 种上下 × 地照 0/3/10 × 2/31/64 级灰）；地物库 984 条在两种比例下的位置、每种翻转下点选最近的地物；找不到文件的报错 | 500 行和 tests/lunar_test.expected 全同 |
| 同一组输入，把 22 版原来的 m_shrink（前半）、mBWdither、fliplr、fliptb、xy2ll、ll2xy、m_info、m_esedges、image_setup、m_readdb、m_dbloc、closeMoonDB 原样抽出来（控件、XPutPixel 换成记录）编对照程序，和 23 版比 | 500 行全同 |
| tests/view_shots.py 月面视图从 1 张加到 4 张，每张都打印：默认（3X）；_alt 6X 原尺寸、左右上下都翻、网格、天空背景、本影；_alt2 1X、网格、不标名字；_alt3 2X、只上下翻。22 版编出来的对比 23 | 4 张逐像素相同，4 份 PostScript 逐字节相同 |
| data/lunarview.cpp、tests/lunar_test.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错无警告 |
| 猫包版 ctest（Xvfb） | 21/21，自有代码 0 警告 |

# 版本 24（2026-12-19，小测）
改动：月面视图叠在图上的笔画搬进 data/lunarview.cpp，记成绘图清单（lv_umbra、lv_sub、lv_mark_libr、lv_grid、lv_labels、
lv_orientation、lv_wantlabel），界面用 drawlist_x 画；换字体和虚线 / 实线是界面的 hook。moonmenu.cpp 从 3409 行减到 3286 行。
没发现新的原版 bug。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 12/12 / 0 |
| lunar_without_gui 加上笔画：3X、6X 两种比例 × 4 个日期（含 2025-03-14 月全食、2025-09-07 月全食）× 16 种选项组合（左右、上下翻，Labels，Spacecraft），每 7 个地物标一个常驻名字：七部分各自的绘图清单（每条的种类、颜色、是否进打印、坐标）和"要不要标名字" | 4588 行和 tests/lunar_test.expected 全同（前 500 行同 23） |
| 同一组输入，把 22 版原来的 m_umbra、m_sub、m_mark_libr、m_grid、m_wantlabel、m_labels、m_orientation 原样抽出来（XPS 调用、XSetFont、XSetLineAttributes 换成记录）编对照程序，和 24 版比 | 4588 行全同 |
| tests/view_shots.py 月面视图加 _eclipse：同 _alt，时间定在 2025-03-14 月全食（脚本里按截图单独给时间），本影、半影圈都画出来。22 版编出来的对比 24 | 5 张逐像素相同，5 份 PostScript 逐字节相同（月食那份里有半影的虚线圈） |
| data/lunarview.cpp、tests/lunar_test.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错无警告 |
| 猫包版 ctest（Xvfb） | 21/21，自有代码 0 警告 |

# 版本 25（2026-12-19，小测）
改动：拆地球视图的几何。earthmenu3.cpp 里的 e_coord、e_uncoord、mollweide_llxy / xyll、e_subobject、e_edist_rate、
ll2rd、rd2ll、e_viewrad、e_issunlit、e_greatCircle 搬进 data/earthview.cpp，界面留同名的一行转接；投影的枚举和天气图的
尺寸也挪过去。海岸线表 earthmap.cpp 和 map.h 从 GUI/xephem 挪到 data/（只挪位置，内容没动；8365 行是数据表，
同 libastro/vsop87_data.cpp，不按模块拆）。没发现新的原版 bug。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 13/13 / 0 |
| earth_without_gui（新，tests/earth_test.cpp）：海岸线表的校验和；5 种投影 × 4 个视点（纽约、0/0、麦克默多、近北极点）× 2 种窗口，经纬度每 5 度投到屏幕、每 30 度再投回来，屏幕每 7 像素反投；天气图每 15 度来回；4 个时刻（含月全食）太阳、月亮、火星、一颗卫星的星下点和距离变化率，头顶赤经赤纬来回，4 种高度 × 5 种仰角的可视圈，全球每 6 度有没有日照，到纽约的大圆距离和方位 | 4554 行和 tests/earth_test.expected 全同 |
| 同一组输入，把 24 版原来 earthmenu3.cpp 的这 11 个函数原样抽出来编对照程序，和 25 版比 | 4554 行全同 |
| tests/view_shots.py 地球视图从 1 张加到 4 张，每张都打印：默认（球面图像）；_alt 柱面线条、站点；_alt2 柱面图像、无网格；_alt3 球面线条放大、站点、无夜灯。22 版编出来的对比 25 | 4 张逐像素相同，4 份 PostScript 逐字节相同 |
| data/earthview.cpp、data/earthmap.cpp、tests/earth_test.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错无警告 |
| 猫包版 ctest（Xvfb） | 22/22，自有代码 0 警告 |

# 版本 26（2026-12-19，大测）
改动：无代码改动。按 Forrest 定的规矩（23 起一轮推四版，三版小测、一版大测），23（月面视图的图像和地物）、24（月面视图的笔画）、
25（地球视图的几何）三版合起来全测，对比 22（上一次全测的版本）。对比用的 22 是 releases/ 里的发布包解开后干净编出来的。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：干净编译 / ctest / 自有代码警告 | 0 错 / 13/13 / 0 |
| 猫包版（Xvfb）：干净编译 / ctest / 自有代码警告 | 0 错 / 22/22 / 0（第三方 10 个，原样，同 22） |
| tests/view_shots.py 全套（22 以来新加的月面 4 张含月食、地球 3 张，都打印），22 对 26 | 58 张截图逐像素相同，26 份 PostScript 逐字节相同 |
| 同上，去掉 saturnNN.gif（土星改用线条画） | 6 张截图、2 份 PostScript 全同 |
| tests/gui_test.py（系统 Motif，Xvfb） | 45 过，0 没过，1 跳过（没有 build.log，同以前各版） |
| tests/gui_test.py 用猫包版 | 不适用（同 18：脚本靠 X 子窗口找绘图区） |
| 解开 26 的发布包干净重编（改这一行之前的包） | 0 错，0 警告，ctest 13/13 |

# 版本 27（2026-12-19，小测）
改动：地球视图的底图笔画搬进 data/earthview.cpp：e_sunlit、e_msunlit、e_ssunlit、e_drawgrid、e_drawcontinents、e_drawsites、
e_drawcircle、e_drawcross、add_to_polyline，记成绘图清单，界面用 drawlist_x 画；换线宽、换颜色是界面的 hook。绘图清单多一种
DL_FILLPOLY（XFillPolygon / XPSFillPolygon）。没发现新的原版 bug。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 13/13 / 0 |
| earth_without_gui 加上笔画：4 个时刻 × 5 种投影 × 4 个视点 × 2 种窗口，日照区、网格、海岸线、6 个站点、4 个可视圈、6 个十字、6 个加号的绘图清单（每条的种类、笔、坐标，换线宽换颜色） | 6234 行和 tests/earth_test.expected 全同（前 4554 行同 25） |
| 同一组输入，把 26 版原来 earthmenu3.cpp 的这 9 个函数原样抽出来（X 调用换成记录）编对照程序，和 27 版比 | 6234 行全同 |
| tests/view_shots.py 地球视图 4 张，都打印，22 版编出来的对比 27 | 4 张逐像素相同，4 份 PostScript 逐字节相同 |
| data/earthview.cpp、data/drawlist.cpp、tests/earth_test.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错无警告 |
| 猫包版 ctest（Xvfb） | 22/22，自有代码 0 警告 |

# 版本 28（2026-12-19，小测）
改动：地球视图的天体搬进 data/earthview.cpp：e_drawfootprint、e_drawobject、e_drawtrail、e_draworbit、e_mainmenuloc、
e_soleclipse，记成绘图清单；轨迹的刻度和标签（tr_draw）、轨道上的名字（要字体）是界面的 hook。没发现新的原版 bug。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 13/13 / 0 |
| earth_without_gui 加上天体：3 个时刻（含 2026-08-12 日全食）× 5 种投影 × 4 个视点 × 2 种窗口，一颗卫星的足迹、带足迹和不带的当前位置、40 点的轨迹（每段的 tr_draw 参数、每点的屏幕位置）、一圈轨道（名字位置、当前点）、主站点、日食中心 | 7759 行和 tests/earth_test.expected 全同（前 6234 行同 27） |
| 同一组输入，把 26 版原来的这 6 个函数原样抽出来（X 调用、tr_draw、名字换成记录）编对照程序，和 28 版比 | 7759 行全同 |
| tests/view_shots.py 地球视图加两张，都打印：_objs 收藏换成 tests/earth_test.fav（太阳、月亮、一颗编的 ISS），Control > Objects... 打开太阳和 ISS（名字、足迹、轨道默认开），点 ISS 的 Trail、轨迹对话框 Ok，柱面线条；_objs2 同样的在球面线条上缩小，轨道绕到地球背后。26 版编出来的对比 28 | 6 张逐像素相同，6 份 PostScript 逐字节相同 |
| data/earthview.cpp、tests/earth_test.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错无警告 |
| 猫包版 ctest（Xvfb） | 22/22，自有代码 0 警告 |

# 版本 29（2026-12-19，小测）
改动：存设置的文件读写（crackNam、crackVal、fmtRes、cpyNoWS、fgetres、fputres 和 sr_save 写文件那一段）搬进
data/resfile.cpp；主窗口的输入解析 chg_fld、mm_set_step_code、步长选项表、mm_setll 里按经度猜时区搬进 data/mainview.cpp。
BUGFIXES 第 27 条（存设置会丢掉旧文件最后一行没换行的那行、超长行及其后所有行；超长的值写穿缓冲区）。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 14/14 / 0 |
| settings_without_gui（新）：19 种输入字段，每种 3 到 12 个输入（正常的、怪的、错的），3 个日期 × 2 个站点 × 3 种日期格式 × 公制英制，改完的 Now、ΔT、步数、步长、要界面做的后续和提示文字；资源名和值的拆分、对齐；存进没有的文件、存两次、存进有注释、续行、转义、重复项、别的类名的旧文件、什么都没勾、目录不存在、.bak 是个目录；BUGFIXES 27 的三种文件 | 11897 行和 tests/settings_test.expected 全同 |
| 同一组输入（BUGFIXES 27 那几种除外），把 28 版原来的 chg_fld、mm_set_step_code、mm_setll 和 saveres 的 8 个函数原样抽出来编对照程序，和 29 版比 | 11873 行全同 |
| tests/view_shots.py 新加 SaveWindow：HOME 里放一个有注释、续行、转义、别的类名的旧资源文件，Preferences > Save...，打开 Main -- Basics，勾 6 项，Save now；存出的文件和 .bak 逐字节比（路径换成占位）。_fix 同样，旧文件最后一行没有换行。连同主窗口 5 张，28 版编出来的对比 29 | 9 张逐像素相同；SaveWindow 的文件和两个 .bak 相同；SaveWindow_fix.res 不同，只差 28 丢掉的最后一行（BUGFIXES 27，预期） |
| 同一个脚本连跑两次 29 | 全同（勾选要先移鼠标、停 0.3 秒再点，否则偶尔丢一次点击） |
| data/resfile.cpp、data/mainview.cpp、tests/settings_test.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错无警告 |
| 猫包版 ctest（Xvfb） | 23/23，自有代码 0 警告 |

# 版本 30（2026-12-19，大测）
改动：无代码改动。27（地球视图的底图笔画）、28（地球视图的天体）、29（存设置的文件读写、主窗口的输入解析）三版合起来全测，
对比 26（上一次全测的版本）。对比用的 26 是 releases/ 里的发布包解开后干净编出来的，两边用 30 的 tests/view_shots.py。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：干净编译 / ctest / 自有代码警告 | 0 错 / 14/14 / 0 |
| 猫包版（Xvfb）：干净编译 / ctest / 自有代码警告 | 0 错 / 23/23 / 0（第三方 10 个，原样，同 26） |
| tests/view_shots.py 全套（26 以来新加的地球视图天体 2 张、存设置窗口 4 张，都算），26 对 30 | 64 张截图逐像素相同，28 份 PostScript 逐字节相同；存出的设置文件和 .bak 4 份里 3 份相同，SaveWindow_fix.res 只差 26 丢掉的最后一行（BUGFIXES 27，预期） |
| 同上，去掉 saturnNN.gif（土星改用线条画） | 6 张截图、2 份 PostScript 全同（和带贴图的确实不同：742 像素） |
| tests/gui_test.py（系统 Motif，Xvfb） | 45 过，0 没过，1 跳过（没有 build.log，同以前各版） |
| tests/gui_test.py 用猫包版 | 不适用（同 18：脚本靠 X 子窗口找绘图区） |
| 解开 30 的发布包干净重编（改这一行之前的包） | 0 错，0 警告，ctest 14/14 |

# 版本 31（2026-12-19，小测）
改动：星空视图的几何搬进 data/skyview.cpp：sv_loc、sv_unloc、sv_other、sv_fullwhere、sv_ano、segisvis、sv_onscrn、objdiam、
x_angle、sv_win2im，和 skyip.cpp 的 si_im2win / si_win2im；视图状态成了 SVView。没发现新的原版 bug。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 15/15 / 0 |
| sky_without_gui（新）：288 种视图（地平 / 赤道 × 球面 / 柱面 × 3 种翻转 × 4 种视场 0.5 到 179 度 × 3 个中心含天极 × 2 种窗口大小）加 8 种贴在 FITS 图（TAN 投影 WCS，转 12 度）上：一组天球点的窗口位置、一组窗口点的天球位置、sv_ano 来回、8 条线段裁剪、24 个恒星的粗判、10 种天体的符号大小、6 个位置角；另有坐标互换 32 组 | 7153 行和 tests/sky_test.expected 全同 |
| 同一组输入，把 30 版原来的这 12 个函数原样抽出来编对照程序，和 31 版比 | 7153 行全同 |
| tests/view_shots.py 星空加三张，都打印：_alt 赤道、柱面、左右翻、网格带标注、天赤道、星座边界名字缩写、90 度；_alt2 地平、地平网格、地平线轮廓、地平下不画、上下翻、符号、30 度；_alt3 赤道、球面、5 度、北天极。连同月面 5 张，30 版编出来的对比 31 | 9 张逐像素相同，8 份 PostScript 逐字节相同 |
| data/skyview.cpp、tests/sky_test.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错无警告 |
| 猫包版 ctest（Xvfb） | 24/24，自有代码 0 警告 |

# 版本 32（2026-12-19，小测）
改动：星空视图的背景笔画搬进 data/skydraw.cpp：draw_ecliptic、draw_umbra、draw_equator、draw_galactic、draw_milkyway、
draw_cnsbounds、draw_cns、draw_cnsname、split_line、split_lines、split_segs、split_wrap，记成绘图清单（X 调用的同名宏照原顺序记），
界面用 drawlist_x 画；GC 的字体、颜色、线型是 hook。没发现新的原版 bug。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 15/15 / 0 |
| sky_without_gui 加上笔画：两个时刻（其中一个是 2025-03-14 月全食）× 地平 / 赤道 × 球面 / 柱面 × 10 度和 120 度 × 3 个中心（月亮、天空中间、近天极，带翻转），两套星座连线文件，黄道、本影、天赤道、银道、银河、星座边界、连线、名字和缩写的绘图清单（每条的种类、GC、坐标、文字，换字体颜色线型） | 65653 行和 tests/sky_test.expected 全同（前 7153 行同 31） |
| 同一组输入，把 30 版原来的这 12 个函数原样抽出来（X 调用换成记录，文字用同一套假字宽）编对照程序，和 32 版比 | 65653 行全同 |
| tests/view_shots.py 星空加一张 _eclipse（2025-03-14 月全食时的月亮，本影、半影、反日点），打印。星空 5 张，30 版编出来的对比 32 | 5 张逐像素相同，4 份 PostScript 逐字节相同 |
| 同上，猫包版（Qt xcb，Xvfb），30 对 32 | 5 张逐像素相同，4 份 PostScript 逐字节相同（文字宽度改用字体 ID 问 XQueryTextExtents，猫包和 GContext 一样，xephemtest 测过） |
| data/skydraw.cpp、tests/sky_test.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错无警告 |
| 猫包版 ctest（Xvfb） | 24/24，自有代码 0 警告 |

# 版本 33（2026-12-19，小测）
改动：星空视图其余的底图笔画搬进 data/skydraw.cpp：niceStep、draw_grid_label、draw_grid、draw_hznmap、draw_hznac、
draw_hznother、draw_hznProfile、draw_compass、draw_eyep，同 32 的办法（X 调用的同名宏照原顺序记）。原来的局部变量 v
跟视图参数同名，在 svd_grid 里叫 gv、svd_hznProfile 里叫 pv；draw_eyep 里的 mm_get_now() 换成参数 np（界面传的就是它）。
GUI 的 split_segs 没人用了，删掉。没发现新的原版 bug。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 15/15 / 0 |
| sky_without_gui 再加：每个视图画网格（地平或赤道、同或不同于显示坐标系、带不带标注、自动或输入步长，输入太大的报错）、地平线（一条做出来的 72 点轮廓，填不填黑、打印与否）、罗盘（有无 FITS 图两种走法）、5 个目镜（圆 / 方、实心 / 空心、地平或赤道定义、一个小到不画），记下交回的网格步长、画了几个目镜、最大的是哪个 | 69717 行和 tests/sky_test.expected 全同（前面同 32） |
| 同一组输入，把 30 版原来的这 9 个函数原样抽出来（X 调用换成记录）编对照程序，和 33 版比 | 69717 行全同 |
| tests/view_shots.py 星空加一张 _eyep：tests/sky_test.epp 当作 eyepieces.epp，打开目镜窗口时读进 4 个目镜；赤道柱面、地平网格带标注、地平线填黑，90 度，往后 14 小时（地平线横穿画面）；打印。星空 6 张，30 版编出来的对比 33 | 6 张逐像素相同，5 份 PostScript 逐字节相同 |
| 同上，猫包版（Qt xcb，Xvfb），30 对 33 | 6 张逐像素相同，5 份 PostScript 逐字节相同 |
| data/skydraw.cpp、tests/sky_test.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错无警告 |
| 猫包版 ctest（Xvfb） | 24/24，自有代码 0 警告 |

# 版本 34（2026-12-19，大测）
改动：无代码改动。31（星空视图的几何）、32（星空视图的背景笔画）、33（网格、地平线、罗盘、目镜）三版合起来全测，
对比 30（上一次全测的版本）。对比用的 30 是 releases/ 里的发布包解开后干净编出来的，两边用 34 的 tests/view_shots.py。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：干净编译 / ctest / 自有代码警告 | 0 错 / 15/15 / 0（30：14/14） |
| 猫包版（Xvfb）：干净编译 / ctest / 自有代码警告 | 0 错 / 24/24 / 0（第三方 10 个，原样，同 30；30：23/23） |
| tests/view_shots.py 全套（30 以来新加的星空 5 张，都算），系统 Motif 版，30 对 34 | 69 张截图逐像素相同，33 份 PostScript 逐字节相同，存出的设置文件和 .bak 4 份相同 |
| 同上，猫包版（Qt xcb） | 69 张、33 份、4 份全同（34 那次火星卫星窗口没点开，4 个一起跑时菜单点早了；单独重跑这一项后相同） |
| 同上，去掉 saturnNN.gif（土星改用线条画） | 6 张截图、2 份 PostScript 全同（和带贴图的确实不同：742 像素） |
| tests/gui_test.py（系统 Motif，Xvfb），30 和 34 | 都是 45 过，0 没过，1 跳过（没有 build.log，同以前各版） |
| tests/gui_test.py 用猫包版 | 不适用（同 18：脚本靠 X 子窗口找绘图区） |
| 解开 34 的发布包干净重编（改这一行之前的包） | 0 错，0 警告，ctest 15/15 |

# 版本 35（2026-12-19，小测）
改动：sv_draw_obj（和 sv_drawBin、sv_drawComet、sv_draw_pl）搬进 data/skydraw.cpp 的 svd_draw_obj，同 32 的办法。
原版的静态符号缓存变成 SVObjCache（界面留一个，跨调用、跨窗口，同原版）；GC 是编号（sv_gcnum）。绘图清单加
DL_FILLARCS、DL_RECTS、DL_FILLRECTS。sv_draw_obj_x（木、土、天王星、火卫、月面视图画背景星）不再临时改星空的全局变量，
传一份改过视场的 SVView。另修 BUGFIXES 28（data/mainview.cpp 暂停时间，Forrest 用 settings_test 查出）。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 15/15 / 0 |
| sky_without_gui 再加：每个时刻 × 8 个视图，21 种深空天体类别（含未知类别）、7 种位相的行星、双曲线和抛物线彗星、名字像彗星的椭圆轨道天体、小行星、人造卫星、两颗双星（一颗按轨道算方位）× 8 种大小 × 只画点与否，轮流用 3 个 GC，每组后冲掉缓存；再画 160 个点把缓存攒满、一个大疏散星团在画的途中攒满 | 82773 行和 tests/sky_test.expected 全同（前面同 33） |
| 同一组输入，把 30 版原来的 sv_draw_obj、sv_drawBin、sv_drawComet、sv_draw_pl 原样抽出来编对照程序，和 35 版比 | 82773 行全同 |
| settings_without_gui（BUGFIXES 28 之后） | 11906 行全同（"x" 一例原来碰巧是 0，现在固定是原值 0） |
| tests/view_shots.py 全套（星空、各卫星视图、月面都用 sv_draw_obj），34 版编出来的对比 35 | 69 张逐像素相同，33 份 PostScript、4 份设置文件逐字节相同（天王星那次 Xvfb 没连上，单独重跑后相同） |
| 猫包版（Qt xcb）星空 6 张、木星 6 张，34 对 35 | 12 张逐像素相同，7 份 PostScript 逐字节相同 |
| data/skydraw.cpp、data/drawlist.cpp、tests/sky_test.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错无警告 |
| 猫包版 ctest（Xvfb） | 24/24，自有代码 0 警告 |

# 版本 36（2026-12-19，小测）
改动：draw_label、chk_greeklabel 搬进 data/skydraw.cpp（svd_label、svd_greeklabel），同 32 的办法。希腊字的 GC 是 SVG_GGC，
字体 SVF_GF；它取天体 GC 的颜色改成 hook。OBJF_* 挪到 data/skydraw.h。没发现新的原版 bug。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 15/15 / 0 |
| sky_without_gui 再加：每个时刻 × 4 个视图 × 有无希腊字体，31 个名字（普通、各希腊字母、带上标、带 Flamsteed 号、格式差一点的、空名字）× 11 种标注标志（名字、星等、左右、常驻），加一颗在地影里和不在地影里的卫星；测天体符号那部分的 GC 编号从 3 起改成 5 起（3 现在是希腊字的 GC） | 86837 行和 tests/sky_test.expected 全同 |
| 同一组输入，把 30 版原来的 draw_label、chk_greeklabel（和 35 那 4 个、33 那 9 个）原样抽出来编对照程序，和 36 版比 | 86837 行全同 |
| tests/view_shots.py 星空 6 张（满屏的名字，含希腊字母），34 版编出来的对比 36 | 6 张逐像素相同，5 份 PostScript 逐字节相同 |
| 同上，猫包版（Qt xcb），34 对 36 | 6 张、5 份全同 |
| data/skydraw.cpp、tests/sky_test.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错无警告 |
| 猫包版 ctest（Xvfb） | 24/24，自有代码 0 警告 |

# 版本 37（2026-12-19，小测）
改动：draw_allobjs、labelSide、draw_edist_cmpf、draw_mag_cmpf 和它们的类型（DrawLbl、OneObj、OneObjList）搬进
data/skydraw.cpp（svd_allobjs），同 32 的办法。界面的判断（sv_dbobjloc、objGC）和 X 的 Region 经回调问界面。没发现新的原版 bug。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 15/15 / 0 |
| sky_without_gui 再加：读进 Messier.edb、SKY2k65.edb（8992 个天体），M42 和火星常驻标注，视场中心周围 30 颗编的视场星；每个视图画全部天体（有无视场星、只画点与否），各类"标注最亮几个"10、5、3、20，标注选项按视图变；记下在屏上的天体数。sv_dbobjloc、objGC 用测试里的简化版，Region 用测试里的矩形表（两边一样） | 114334 行和 tests/sky_test.expected 全同 |
| 同一组输入，把 30 版原来的 draw_allobjs、labelSide 等原样抽出来（和 33、35、36 的那些）编对照程序，和 37 版比 | 114334 行全同（对照程序里 sv_draw_pl 设天空色那一句固定用天空的笔：它的 sky_p 是给目镜那段模拟的，碰上"目镜色等于天空色"那组视图时会给成目镜的笔号；两者在界面上是同一个颜色） |
| tests/view_shots.py 星空 6 张，34 版编出来的对比 37 | 6 张逐像素相同，5 份 PostScript 逐字节相同 |
| 同上，猫包版（Qt xcb），34 对 37 | 6 张、5 份全同 |
| data/skydraw.cpp、tests/sky_test.cpp 用 mingw-w64 g++ -std=c++17 加猫包 prelude 查 | 无错无警告 |
| 猫包版 ctest（Xvfb） | 24/24，自有代码 0 警告 |

# 版本 38（2026-12-19，大测）
改动：无代码改动。35（天体符号，BUGFIXES 28）、36（名字标注）、37（画全部天体）三版合起来全测，对比 34（上一次全测的
版本）。对比用的 34 是 releases/ 里的发布包解开后干净编出来的，两边用 38 的 tests/view_shots.py。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：干净编译 / ctest / 自有代码警告 | 0 错 / 15/15 / 0（34：15/15） |
| 猫包版（Xvfb）：干净编译 / ctest / 自有代码警告 | 0 错 / 24/24 / 0（第三方 10 个，原样，同 34） |
| tests/view_shots.py 全套，系统 Motif 版，34 对 38 | 69 张截图逐像素相同，33 份 PostScript、4 份设置文件逐字节相同 |
| 同上，猫包版（Qt xcb），34 对 38 | 69 张、33 份、4 份全同 |
| 同上，去掉 saturnNN.gif（土星改用线条画） | 6 张截图、2 份 PostScript 全同 |
| tests/gui_test.py（系统 Motif，Xvfb），34 和 38 | 都是 45 过，0 没过，1 跳过（没有 build.log，同以前各版） |
| tests/gui_test.py 用猫包版 | 不适用（同 18：脚本靠 X 子窗口找绘图区） |
| 解开 38 的发布包干净重编（改这一行之前的包） | 0 错，0 警告，ctest 15/15 |

# 版本 39（2026-12-19，小测）
改动：猫包换成 0.37.30（Forrest 发来；= Consed 的 0.37.29 加这边的 0.37.23.03 – .07，Linux 上编进来的代码和 0.37.23.07
相同，只差 Windows 的 posix_win32_compat.cpp、cowkit_c_names.h 和 libX11 的 MSVC 选项）。星空视图剩下的逻辑搬进 data/：
skyfiltmenu.cpp 的 svf_filter_ok、svf_bright_ok、am_cf、svf_initautomag 和 svf_automag 挑行的循环进 data/skyfilter.cpp
（表和星等上限放 SVFilter）；sv_hznOpOk、sv_precheck、sv_dbobjloc、sv_trailobjloc、tobj_display_all 里一条轨迹的循环、
sv_drawtm、sv_drawm 进 data/skydraw.cpp，同 32 的办法（函数体逐行照搬，X 调用是宏）；轨迹的 tr_draw 经 SVH_TRDRAW 钩子回
界面；TSky 挪进 data/skydraw.h。没发现新的原版 bug。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 15/15 / 0 |
| sky_without_gui 再加：三组筛选（全开；不要行星、星系、星云；隔一个类型、三个类别去一个）× 三组星等上限，编的各类天体（双曲、抛物、椭圆轨道的 H/G 和 g/k 星等、近地的、卫星、双星、行星、21 个类别 × 13 个星等）；AutoMag 资源 7 种（没有、空、乱写、正常、乱序带尾逗号、中间坏一组、同视场两行），列出表和 17 个视场挑的行、程序发的消息；每个视图把 9021 个天体过一遍 sv_precheck、sv_dbobjloc（筛选、地平线遮挡、常驻标注）；5 条编的轨迹（行星、卫星带地影、星系、视场星、跨柱面接缝）的标注和每段 tr_draw；两种标记 | 122073 行和 tests/sky_test.expected 全同 |
| 同一组输入，把 30 版原来的这些函数原样抽出来编对照程序（svf_automag 的表改成从外面给），和 39 版比 | 122073 行全同 |
| tests/view_shots.py 全套，系统 Motif 版，38 对 39 | 69 张截图逐像素相同，33 份 PostScript、4 份设置文件逐字节相同 |
| 同上，猫包版（0.37.30，Qt xcb），38（0.37.23.07）对 39 | 69 张、33 份、4 份全同 |
| 新加 SkyViewUp_trail（月亮 60 度视场，右键 Create Trail...，1 Hour，Ok）：38 和 39 都用 39 的脚本跑 | 系统、猫包两边都逐像素相同，PostScript 逐字节相同（以前的截图都没有星空轨迹）|
| data/skyfilter.cpp、data/skydraw.cpp 用 mingw-w64 g++ -std=c++17 加猫包 0.37.30 的 prelude 查 | 无错无警告 |
| 猫包版 ctest（Xvfb） | 24/24，自有代码 0 警告（第三方 10 个，同 38） |
| 解开 39 的发布包干净重编（改这一行之前的包） | 0 错，0 警告，ctest 15/15 |

# 版本 40（2026-12-19，小测）
改动：工具窗口的计算搬进 data/，函数体逐行照搬，界面留同名的薄包装：srchmenu.cpp 的 srch_max、srch_min、srch_solve0、
srch_binary（函数内静态量收进 SolverState）进 data/solver.cpp；closemenu.cpp 的分带、找对、排序和列表文字进
data/closepairs.cpp；trailmenu.cpp 的 do_trails 中间排时间那段、tStep、tr_setres / tr_getres 的格式化和解析进
data/trailtimes.cpp（TrState 等挪进 data/trts.h）；sites.cpp 的读站点文件、排序、缩写、查找、写一行进 data/sitesfile.cpp；
gallerymenu.cpp 读 .gly 索引、排序、按名字找进 data/gallery.cpp。没发现新的原版 bug。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 16/16 / 0 |
| 新 ctest tools_without_gui（tests/tools_test.cpp）：求解的四种目标（极大、极小、零点、二分）按主循环的走法跑编的函数；近距对用 Messier、SKY2k65 和行星，几组间距、星等上限和选项，含进度条；轨迹的时间刻度和设置字符串，每种步长、取整、标注代码，加乱写的字符串；站点文件：自带的 xephem_sites 加一份编的，排序、缩写、glob 查找、写出再读回；图库索引：自带的加编的私有 .gly（正常、根不对、标签坏、空文件，各轮一个），排序、按名字和按天体找；程序发的消息都记进报告 | 8569 行和 tests/tools_test.expected 全同 |
| 同一组输入，把 39 版原来的这些函数原样抽出来编对照程序，和 40 版比 | 8569 行全同 |
| tests/view_shots.py 全套，系统 Motif 版，39 对 40 | 70 张截图逐像素相同，34 份 PostScript、4 份设置文件逐字节相同 |
| 手点工具窗口，39 和 40 各跑一遍比截图：Tools > Find close pairs > Control > Run（38 对）；File > Gallery；主窗口点站点名开 Site Selection，搜 *Sydney* | 三处截图逐像素相同 |
| 同上，猫包版（0.37.30，Qt xcb），39 对 40 | 70 张、34 份、4 份全同 |
| tests/gui_test.py（系统 Motif 版） | 45 过，0 没过，1 跳过（没有 build.log） |
| 新 data/ 五个文件用 mingw-w64 g++ -std=c++17 加猫包 0.37.30 的 prelude 查 | 无错无警告 |
| 猫包版 ctest（Xvfb） | 25/25，自有代码 0 警告（第三方 10 个，同 39） |
| 解开 40 的发布包干净重编（改这一行之前的包） | 0 错，0 警告，ctest 16/16 |

# 版本 41（2026-12-19，小测）
改动：图像工具的计算搬进 data/imtools.cpp，函数体逐行照搬，界面留同名的薄包装：skyip.cpp 的 build_histo、
build_colormap、defContrast、八个对比度按钮（si_mcontrast 等）、findWholeImageStats、setMag、chooseMag（状态收进
SIContrast，gamma 滑块和 Reverse 开关的值由界面拷进拷出，缩放写进 SVImage；ZM_Undo 挪进 data/imtools.h）；
imregmenu.cpp 的 find2dXform、imXform、wcsXform；skyfits.cpp 的 fitsObs。mainmenu.cpp 的 mm_setsite 里设位置和时区
两步、ext_readnext 读行的循环进 data/mainview.cpp。BUGFIXES 29：FITS 里有 65535 的像素时直方图写出数组（原版对照
用 AddressSanitizer 跑出来的）。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 17/17 / 0 |
| 新 ctest imtools_without_gui（tests/imtools_test.cpp）：7 张编的图（星空加噪声加星、两种常数、斜坡、两级、带饱和星点、全是 65535），整图统计和直方图；三种灰度数下默认对比度、八个按钮两两接着按、每个连按 6 次、duller 和 darker 碰 gamma 上下限，每步的 lo、hi、gamma、设没设滑块和灰度表校验和；FITS 里 XEphem 自己的三个关键字 12 种（正常、反相、越界、缺项）；缩放：5 种图 × 4 种窗口 × 16 种翻转 × 0 到 4 层缩放栈；两星配准 5 组，像素校验和、有 WCS 和没 WCS 的图改完的 WCS；观测时间 17 种头（JD、EPOCH、ISO、年月日、月日年、两位年 49/50、乱写）；6 个站点 × 3 个时刻的位置和时区（POSIX TZ 写法）；外部文件 9 种行（注释、空行、少一列、多余字、Tab、科学计数、超过 1023 字节、最后没换行） | 4563 行和 tests/imtools_test.expected 全同 |
| 同一组输入，把 40 版原来的这些函数原样抽出来编对照程序（X 调用换成记数），开 AddressSanitizer 和 UBSan | 原版在带 65535 的图上 heap-buffer-overflow（BUGFIXES 29）；去掉那两张图，4563 行里其余部分和 41 逐行相同；对照程序只改数组大小（同 41 的修法）后 4563 行全同，无报错 |
| tests/view_shots.py 全套（40 的 70 张），系统 Motif 版，40 对 41 | 70 张截图逐像素相同，34 份 PostScript、4 份设置文件逐字节相同 |
| 新加 SkyViewUp_fits、SkyViewUp_fits_tools：载入 fits/horsehead.fts，开图像工具，按 4 次 Duller 和 1 次 Brighter；40 和 41 都用 41 的脚本跑 | 两张截图逐像素相同，打印的 PostScript 逐字节相同 |
| 手点：同上载入后把 8 个对比度按钮和 Reverse 按 17 下，每下截整屏，40 对 41 | 21 张全同 |
| data/imtools.cpp、data/mainview.cpp 用 mingw-w64 g++ -std=c++17 加猫包 0.37.30 的 prelude 查 | 无错无警告 |
| 猫包版 ctest（Xvfb） | 26/26，自有代码 0 警告（第三方 10 个，同 40） |
| 猫包版（0.37.30，Qt xcb）view_shots，40 对 41 | 40 的 70 张、34 份、4 份全同；SkyViewUp_fits、_fits_tools 两张和 PostScript 也全同（猫包版和系统版这两张也逐像素相同） |
| tests/gui_test.py（系统 Motif 版） | 45 过，0 没过，1 跳过（没有 build.log） |
| 解开 41 的发布包干净重编（改这一行之前的包） | 0 错，0 警告，ctest 17/17 |

# 版本 42（2026-12-19，大测）
改动：无代码改动。39（星空视图收尾，猫包换成 0.37.30）、40（工具窗口）、41（图像工具，BUGFIXES 29）三版合起来全测，对比 38
（上一次全测的版本）。对比用的 38 是 releases/ 里的发布包解开后干净编出来的（系统版和猫包版都是；38 的猫包是 0.37.23.07，
42 的是 0.37.30），两边用 42 的 tests/view_shots.py、各用自己的 ShareDir。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：干净编译 / ctest / 自有代码警告 | 0 错 / 17/17 / 0（38：15/15；多的两项是 40 的 tools_without_gui、41 的 imtools_without_gui） |
| 猫包版（Xvfb）：干净编译 / ctest / 自有代码警告 | 0 错 / 26/26 / 0（第三方 10 个，原样，同 38） |
| tests/view_shots.py 全套，系统 Motif 版，38 对 42 | 72 张截图逐像素相同，35 份 PostScript、4 份设置文件逐字节相同（比 38 那次多的 SkyViewUp_trail、SkyViewUp_fits、_fits_tools 两边都用 42 的脚本跑） |
| 同上，猫包版（Qt xcb），38（0.37.23.07）对 42（0.37.30） | 72 张、35 份、4 份全同 |
| 同上，去掉 saturnNN.gif（土星改用线条画），系统 Motif 版 | 6 张截图、2 份 PostScript 全同 |
| tests/gui_test.py（系统 Motif，Xvfb），38 和 42 | 都是 45 过，0 没过，1 跳过（没有 build.log，同以前各版） |
| tests/gui_test.py 用猫包版 | 不适用（同 18：脚本靠 X 子窗口找绘图区） |
| 解开 42 的发布包干净重编（改这一行之前的包） | 0 错，0 警告，ctest 17/17 |

# 版本 43（2026-12-19，小测）
改动：Preferences 菜单最底下加 “Use Cowcat Blue” 开关（深蓝配色，取自 Chronos-28 Theme.cpp 的 Glass 主题；Motif 没有的颜色就近似成
四个底色/字色），默认关（原来的绿），开关写进用户资源文件 XEphem.CowcatBlue，下次启动保持。夜视模式打开时以夜视为准。
另修 BUGFIXES 30：换颜色或开关夜视后，日历丢掉今天的高亮和非本月的灰字，要等日期变了才回来。对比 42。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 17/17 / 0 |
| tests/view_shots.py 全套，系统 Motif 版，42 对 43 | 42 的 72 张截图逐像素相同，35 份 PostScript、4 份设置文件逐字节相同 |
| 新加 MainWindow_blue、MainWindow_blue_step、SkyViewUp_blue（资源 XEphem.CowcatBlue: True 启动） | 主窗口、星空视图都是深蓝；星空视图照常打印出 PostScript |
| 手点：Preferences > Use Cowcat Blue 打开 | 资源文件写入 XEphem.CowcatBlue: True，留 .bak；重启后仍是蓝色，截图和 MainWindow_blue 逐像素相同 |
| 手点：再关掉 | 写回 False，重启是原来的绿，和 MainWindow 逐像素相同 |
| 运行中切换和启动时就是蓝色对比 | 差 543 像素（日历按钮阴影、时钟/月相小图标）；原版夜视开再关同样有这类差别（936 像素），是 XEphem 运行中换色方法本身的局限；重启后完全一致 |
| 猫包版（0.37.30，Xvfb）：编译 / ctest / 自有代码警告 | 0 错 / 26/26 / 0（第三方 10 个，同 42） |
| 猫包版 view_shots，42 对 43 | 72 张、35 份、4 份全同；三张蓝色截图和系统版逐像素相同 |
| 解开 43 的发布包干净重编（改这一行之前的包） | 0 错，0 警告，ctest 17/17 |

# 版本 44（2026-12-19，小测）
改动：MSVC 警告预清第一批。没有 Forrest 的 MSVC build.log 之前，先用 clang 按 64 位 Windows 的类型宽度（long 32 位、
size_t 64 位，mingw-w64 头文件）只做语法检查，列出 MSVC /W3 会报的四类转换：C4244（double 转 float、浮点转整数、
64 位转 32 位）、C4267（size_t 转 int）、C4305（double 常数给 float）、C4018（有无符号比较）。43 的自有代码共 1746 处
（libastro、libip、liblilxml、data/、tests/ 1567 处，其中星空视图银河边界表的常数占一千多；GUI 179 处）。这一版改前一组：
能对上语法树的由脚本加显式转换（常数加 f 后缀，其余加 (float)、(int) 等），宏里和复合赋值（+= 等）的 60 处手改，
星空 data/skydraw.cpp 的 8 处 `n = xp - xpoints` 改成 (int)。另：6 个 GUI 文件里的 `(Pixmap) NULL` 改成 `(Pixmap) 0`
（在 64 位 Windows 上 clang 当成指针截断报错；MSVC 的 NULL 是 0，不报，只为让检查能跑完）。新加 tests/win_conv_check.py
和 tests/win64-clang-toolchain.cmake，用法写在脚本开头。

| 测试 | 结果 |
|---|---|
| tests/win_conv_check.py（clang 18，64 位 Windows 目标） | 194 个文件全部能解析；libastro、libip、liblilxml、data/、tests/ 从 1567 处到 0；GUI 还剩 179 处（45 改） |
| 改成 f 后缀的 660 个不同常数：编个小程序逐个比 (float)(double 常数) 和 常数f | 660 个逐位相同 |
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 17/17 / 0 |
| 系统 Motif 版，43 和 44 自有代码的 196 个 .o：逐个比 .text、.rodata*、.data* 段 | 196 个全同（改动只是把原来隐式的转换写出来，机器码一个字节都没变）；拿 42 对 43 跑同一脚本能查出 43 改过的 4 个文件，说明脚本有效 |
| 猫包版（0.37.30，Xvfb）：编译 / ctest / 自有代码警告 | 0 错 / 26/26 / 0（第三方 10 个，同 43） |
| 猫包版，43 和 44 的 .o 同上比 | 自有代码全同（只有猫包自带的 xdifftest、xfonttest 两个测试程序因为构建目录路径写进字符串而不同） |
| 解开 44 的发布包干净重编（改这一行之前的包） | 0 错，0 警告，ctest 17/17 |

# 版本 45（2026-12-19，小测）
改动：MSVC 警告预清第二批，GUI/xephem 的 179 处（156 处 64 位转 32 位，多是 strlen 给 int、Xt 回调里的 client 转 int；
23 处 double 转 float）。167 处由同一个脚本加显式转换，12 处手改：rotated.cpp 两处 `angle*=M_PI/180` 写成
`angle = (float)(angle * (M_PI/180))`，skyfifos.cpp 的 f_epoch，sunmenu.cpp SOHO 表的 8 个 degrad() 常数加 (float)。

| 测试 | 结果 |
|---|---|
| tests/win_conv_check.py（clang 18，64 位 Windows 目标） | 194 个文件全部能解析，自有代码 0 处（44 是 179） |
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 17/17 / 0 |
| 系统 Motif 版，44 和 45 自有代码的 196 个 .o 逐个比 .text、.rodata*、.data* 段 | 196 个全同 |
| 猫包版（0.37.30，Xvfb）：编译 / ctest / 自有代码警告 | 0 错 / 26/26 / 0（第三方 10 个，同 44） |
| 猫包版，44 和 45 的 .o 同上比 | 自有代码全同（只有猫包自带的 xdifftest、xfonttest 因构建目录路径不同） |
| 解开 45 的发布包干净重编（改这一行之前的包） | 0 错，0 警告，ctest 17/17 |

# 版本 46（2026-12-19，小测）
改动：MSVC 警告预清第三批。MSVC 1 级警告 C4312：32 位的 int、long 或枚举直接转成更宽的指针（64 位 Windows 上
long 也是 32 位），几乎都是 Xt 回调参数 `(XtPointer)MONTH`、`(XtPointer)XtInputReadMask` 这种。clang 在 C++ 里
不报这一类，所以用 clang-query 找 IntegralToPointer 转换、看被转的类型：GUI/xephem 25 个文件 119 处，全改成
`(XtPointer)(intptr_t)MONTH`（和原来一样做符号扩展）。其中 8 处在宏里（XtInputReadMask、OBJF_LLABEL/RLABEL），手改。
tests/win_conv_check.py 装了 clang-query 时也查这一类（系统头文件里的不算，比如 mingw 的 SIG_IGN）。
没找到的其它 MSVC 1 到 3 级警告：clang 按 64 位 Windows 再查 -Wformat、-Wconstant-conversion、-Wliteral-conversion、
-Wunused-variable、-Wshift-count-overflow、-Wint-in-bool-context、指针转窄整数，自有代码都是 0。

| 测试 | 结果 |
|---|---|
| tests/win_conv_check.py（clang 18 + clang-query 18，64 位 Windows 目标） | 46：194 个文件，0 处；同一脚本跑 45：119 处 C4312，说明能查出来 |
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 17/17 / 0 |
| 系统 Motif 版，45 和 46 自有代码的 196 个 .o 逐个比 .text、.rodata*、.data* 段 | 196 个全同 |
| 猫包版（0.37.30，Xvfb）：编译 / ctest / 自有代码警告 | 0 错 / 26/26 / 0（第三方 10 个，同 45） |
| 猫包版，45 和 46 的 .o 同上比 | 自有代码全同（只有猫包自带的 xdifftest、xfonttest 因构建目录路径不同） |
| 解开 46 的发布包干净重编（改这一行之前的包） | 0 错，0 警告，ctest 17/17 |

# 版本 47（2026-12-19，大测）
改动：无代码改动。43（Cowcat Blue，BUGFIXES 30）、44 到 46（MSVC 警告预清三批）合起来全测，对比 42（上一次全测的版本）。
对比用的 42 是 releases/ 里的发布包解开后干净编出来的（系统版和猫包版都是，猫包都是 0.37.30），两边用 47 的
tests/view_shots.py、各用自己的 ShareDir。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 17/17 / 0 |
| 猫包版（Xvfb）：编译 / ctest / 自有代码警告 | 0 错 / 26/26 / 0（第三方 10 个，同 42） |
| tests/win_conv_check.py（clang 18 + clang-query，64 位 Windows 目标） | 194 个文件，0 处 |
| 42 和 47 自有代码 196 个 .o 逐个比 .text、.rodata*、.data* 段（系统版） | 192 个全同；不同的 4 个正是 43 改的 saveres、preferences、xephem、calmenu |
| tests/view_shots.py 全套，系统 Motif 版，42 对 47 | 75 张里 72 张逐像素相同，36 份 PostScript、4 份设置文件逐字节相同；不同的 3 张是 MainWindow_blue、_blue_step、SkyViewUp_blue（42 没有 Cowcat Blue，照设计不同） |
| 同上，猫包版 | 同上：72 张、36 份、4 份全同，只有那 3 张蓝色的不同 |
| 三张蓝色截图，43 对 47（两种构建） | 全同 |
| 同上，去掉 saturnNN.gif（土星改用线条画），系统 Motif 版 | 6 张截图、2 份 PostScript 全同 |
| tests/gui_test.py（系统 Motif，Xvfb），42 和 47 | 都是 45 过，0 没过，1 跳过（没有 build.log，同以前各版） |
| 解开 47 的发布包干净重编（改这一行之前的包） | 0 错，0 警告，ctest 17/17 |

# 版本 48（2026-12-22，小测）
改动：Windows 原生界面开头（XEPHEM_GUI=WIN32，GUI/win32/：资源库、Win32Host、主窗口和菜单）；CMake 的
XEPHEM_GUI 改成 MOTIF / WIN32 / OFF；猫包换成 0.37.35.01（= Forrest 给的 0.37.35.00 + 两处修复：
cowkit_x11 的头文件检查放过 win32rhi 的 Qt 适配层；prelude 的 sys/types.h 在 MinGW-w64 上取它自己的 off_t）；
tests/dss_test.cpp 的 nap() 只在 POSIX 上编（MinGW 报没用到）。GUI/xephem 一行没改。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 18/18（多 win32_resdb_vs_xrm）/ 0 |
| 猫包版（0.37.35.01，Xvfb）：编译 / ctest / 警告 | 0 错 / 27/27 / 自有 0，第三方 10 个（同 47） |
| 猫包 0.37.35.00 原样 | 编不过：cowkit_x11_header_check 把 win32rhi/qt/、tests/qt_*.cpp 当成 Win32 那边带了 Qt |
| 47 和 48 的 .o 逐个比 .text、.rodata*、.data* 段（系统版） | 195 个相同；dss_test.o 不同（nap 挪了位置，后面的 __LINE__ 变了） |
| 同上，猫包版的 xephem 自有代码 | 全同（不同的只有猫包自己的测试程序） |
| tests/view_shots.py 全套，猫包版 47（0.37.30）对 48（0.37.35.01） | 75 张截图、36 份 PostScript、4 份设置文件全同 |
| win32_resdb_vs_xrm：GUI/win32/resdb.cpp 对 libX11 的 Xrm | 39996 次查询（fallbacks[] 全部 + tests/resdb_test.res，名字随机加层、换类名），0 处不同；另 7 处手核（续行、转义、前导空白、setApp） |
| MinGW-w64 GCC 13（win32 线程模型）交叉编译，XEPHEM_GUI=OFF | 0 错 0 警告，库和所有测试程序都链上 |
| 同上，XEPHEM_GUI=WIN32 | 0 错 0 警告；xephem.exe 静态链接，只引用 KERNEL32、USER32、GDI32、COMCTL32、WS2_32、msvcrt；子系统 Windows GUI |

没测的：Windows 上真跑。这台机器上 Wine 9.0 一启动就在 ntdll 里 free() 崩，所以窗口、菜单、状态栏的提示没亲眼看过。
请在 Windows 上试（MSVC 或我给的 MinGW 版 exe 都行）：开得起来；六个菜单都在、Preferences 各项勾的跟 Motif 版一样；
鼠标移过菜单项时状态栏出提示；Ctrl+D 退出；Help > About 出版本框；其余菜单项点了状态栏说哪一版做。

# 版本 49（2026-12-22，小测）
改动：Windows 原生界面画视图用的底子。GUI/win32/xcanvas.h/.cpp、xpaint_be.cpp：XCanvas，不用 X、按 X 的规则画在内存里
（猫包 cowkit_x11/core 的光栅化原样编进来：细线、mi 宽线和弧、多边形、X 位图字体；底下的内存画法是 xpaint_be.cpp：
16 种 GC 函数、平面掩码、裁剪矩形和裁剪掩码、平铺和点画）；GUI/win32/drawlist_w.h/.cpp：DrawList 回放器（drawlist_x.cpp
的 Windows 版，带 ps.cpp 屏幕那一半的小圆点位图和星星光晕）。猫包换成 0.37.35.02（四处像素对上真 X，见它的 CHANGES）。
GUI/xephem、data/ 一行没改。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 21/21（多 win32_xcanvas_vs_x、win32_drawlist_vs_x、win32_xcanvas_selftest）/ 0 |
| win32_xcanvas_vs_x：XCanvas 对 Xvfb 21.1 的 pixmap，17 种调用随机参数、随机 GC（函数、平面掩码、线宽、虚线、端点、拐角、填充规则、弧模式、裁剪）、XEphem 的 11 种字体 | 修猫包前 3000 次 51 次不同；修后 10 组种子 62000 次（30000 次强制非 GXcopy）0 像素不同；字体度量、XTextExtents 全对 |
| win32_drawlist_vs_x：回放器对 drawlist_x.cpp 的同一串 X 调用（含 x_fill_circle、x_drawstar、haloCache） | 400 个随机清单（19 种操作全有，GXxor 笔也有）+ 木星、火卫视图 12 年里 216 个时刻的主图和顶视图，共 1264 幅，0 像素不同，点选表相同；光晕颜色 3000 个全同 |
| 以上两个 + 自检在 valgrind 下 | 0 报错 |
| win32_xcanvas_selftest：不用 X，400 幅固定场景的校验和 | 和 Linux 上的相同（这个在 Windows 上跑 PASS 就说明 Windows 版画得和 X 一样） |
| 猫包版（0.37.35.02，Xvfb）：编译 / ctest / 警告 | 0 错 / 30/30 / 自有 0，第三方 10 个（同 48） |
| tests/view_shots.py 全套，猫包版 48（0.37.35.01）对 49（0.37.35.02） | 75 张截图、36 份 PostScript 全同（猫包四处改动在 XEphem 现有画面里不起作用：都是 GXxor、双色虚线这类） |
| MinGW-w64 交叉编译，XEPHEM_GUI=WIN32 | 0 错 0 警告；xephem.exe 已链上 XCanvas 和回放器；xcanvas_selftest.exe 只引用 KERNEL32、msvcrt |
| tests/win_conv_check.py：XEPHEM_GUI=WIN32 / Motif 配 WIN32 后端 | 130 个文件 0 处 / 198 个文件 0 处 |

没测的：Windows 上真跑（Wine 还是一启动就崩）。请在 Windows 上跑一下 xcanvas_selftest.exe（MinGW 版在发布目录里，或 MSVC 编
的 build\xcanvas_selftest.exe），应该打印 XCANVAS_SELFTEST RESULT: PASS。主窗口还和 48 一样，视图 52 起接上。

# 版本 50（2026-12-22，小测）
改动：Windows 原生界面的主窗口（GUI/win32/mainmodel、prefs_w、mainview_w）；XEPHEM_DRAW（画法和界面分开选）；data/tzposix.cpp
（BUGFIXES 31）；猫包换成 0.37.35.03（WIN32 后端能用 MinGW 编；XCanvas 和 X 资源库从 GUI/win32 搬进 cowkit_motif 不要 Qt 的一半）。
GUI/xephem 只改了 indimenu.cpp 一处 strncpy 的长度（结果一样，GCC 不再警告）。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / ctest / 自有代码警告 | 0 错 / 23/23（多 tz_rules、win32_mainwin_vs_motif；搬进猫包以后除后一项外重跑 22/22）/ 0 |
| win32_mainwin_vs_motif：xdotool 点真的 Motif 版，同样的步骤给 MainModel，每步比主窗口每个标签 | 7 组（默认、悉尼、麦克默多、格林尼治、墨尔本、提示框、实时）全同 |
| 同一个 MainModel，Linux 版对 Windows 版（Wine），400 步随机操作 | 38496 行 0 不同 |
| tz_rules：站点表 48 种时区规则对 glibc | 231766 个时刻 0 不同；Wine 里也 PASS |
| 猫包版（0.37.35.03，Xvfb）：编译 / ctest / 自有代码警告 | 0 错 / 31/31 / 0 |
| MinGW-w64：XEPHEM_GUI=WIN32 | 0 错 0 警告；Wine 9.0 里点过提示框、单步、站点、月份年份菜单、日历、Preferences |
| MinGW-w64：XEPHEM_GUI=MOTIF，XEPHEM_DRAW=GDI / WIN32RHI | 0 错，自有代码 0 警告；Wine 里都打开了主窗口和地球视图（日志：GDI StretchDIBits / Direct3D 11，Wine 的 D3D 走软件 OpenGL） |
| XEPHEM_DRAW 配置检查：Linux 的 X11 / QRHI / QPAINTER；Linux 选 GDI、乱写的值 | 前三个配得过；后两个停下来说明 |
| xcanvas_selftest.exe 在 Wine 里 | PASS，校验和同 Linux |
| tests/win_conv_check.py：WIN32 / Motif 配 WIN32RHI | 136 个文件 0 处 / 202 个文件 0 处（检查脚本改了：64 位的 LPARAM、LONG_PTR 转指针不算） |

没测的：真 Windows、MSVC。Linux 这边的 Qt 是 6.4，XEPHEM_DRAW=QRHI 在这里退回 QPainter。

# 版本 51（2026-12-22，48 到 50 的大测，对比 47，代码没改）
从 51 的压缩包解到新目录、全新编；47 用它自己全新编的那次的截图（view_shots.py、gui_test.py 从 47 起没改过）。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / 警告 / ctest | 0 错 / 0 / 23/23（含真 Motif 点击对照 win32_mainwin_vs_motif 的 7 组） |
| 猫包版（0.37.35.03，Xvfb）：编译 / 警告 / ctest | 0 错 / 自有 0，第三方 10 个（同 47）/ 31/31 |
| tests/view_shots.py 全套，系统 Motif 版，47 对 51 | 75 张截图逐像素相同，36 份 PostScript、4 份设置文件逐字节相同 |
| 同上，猫包版，47（猫包 0.37.30）对 51（0.37.35.03） | 全同。两套一起跑时有 3 个窗口没来得及打开（EarthViewUp、DataViewUp_alt3、PlotViewUp），单独重跑这三种视图，全同 |
| 同上，去掉 saturnNN.gif，系统 Motif 版 | 6 张截图、2 份 PostScript 全同 |
| tests/gui_test.py（系统 Motif，Xvfb） | 45 过，0 没过，1 跳过（同 47） |
| MinGW-w64：WIN32 | 0 错 0 警告；Wine 里主窗口、xcanvas_selftest、tzposix_test 都对 |
| MinGW-w64：Motif 配 WIN32RHI / GDI | 0 错；XEphem 自己 0 警告，猫包测试 x3btest.c 1 个（MinGW 头文件没声明 _putenv_s），第三方 372 个；Wine 里主窗口都对 |

没测的：真 Windows、MSVC；QRhi（这里的 Qt 是 6.4）。

# 版本 52（2026-12-22，小测）
改动：Windows 原生界面的木星、土星、天王星、火星卫星视图；视图的五种画法；猫包 0.37.35.04。GUI/xephem 没动。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / 自有代码警告 / ctest | 0 错 / 0 / 23/23 |
| tests/view_w_compare.py：四个视图、默认和 _alt 两套设置、主图和俯视图，对 51 的 Motif 截图 | 16 张逐像素相同 |
| 同上，MinGW 编的 view_w_shot 在 Wine 里；视图用 Xlib 画的那种编法（XEPHEM_DRAW=X11） | 各 16 张逐像素相同 |
| Win32 版，XEPHEM_DRAW = WIN32RHI / GDI / X11 / QPAINTER / QRHI，Wine 9.0 里打开 | 都编得过（自有代码 0 警告）、都开了视图；日志：Direct3D 11、GDI、Qt 6.8.3 的 QPainter、QRhi Direct3D 11。点过菜单、刻度条、俯视图、数据表、右键菜单、动画、改窗口大小 |
| tests/win_conv_check.py：WIN32 / Motif 配 WIN32RHI | 144 个文件 0 处 / 208 个文件 0 处 |

没测的：真 Windows、MSVC。猫包版（Linux）留到 55 的大测。

# 版本 53（2026-12-22，小测）
改动：Windows 原生界面的火星、月球视图；猫包 0.37.35.05。GUI/xephem 只把 JPEG 读取拆到 jpegread.cpp（两个界面共用）。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / 自有代码警告 / ctest | 0 错 / 0 / 23/23 |
| tests/view_w_compare.py，对 51 的 Motif 截图；Linux 上编的和 MinGW 编的（Wine） | 各 23 张逐像素相同 |
| tests/win_conv_check.py：WIN32 / Motif 配 WIN32RHI | 149 个文件 0 处 / 212 个文件 0 处 |

没测的：真 Windows、MSVC。猫包版（Linux）留到 55 的大测。

# 版本 54（2026-12-22，小测）
改动：Windows 原生界面的地球、太阳系视图，轨迹对话框；Glass 主题（Cowcat Blue）和现代字体，都默认开；猫包 0.37.35.06。GUI/xephem 没动。
点的时候查出 52 起的一个错并改掉（52、53 重新打了包）：视图的小窗口和主窗口的对话框用了同一个窗口类名，先开了哪一种，另一种就开不出来，主窗口还会一直停在等对话框的状态。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / 自有代码警告 / ctest | 0 错 / 0 / 24/24（新的一项 rottext_w：转角度的字对原来的画法） |
| tests/view_w_compare.py，关掉现代字体，对 51 的 Motif 截图；Linux 上编的和 MinGW 编的（Wine） | 各 35 张逐像素相同 |
| tests/win_conv_check.py：WIN32 / Motif 配 WIN32RHI | 158 个文件 0 处 / 217 个文件 0 处 |
| Wine 9.0，GDI 和 Direct3D 11，点过 | 主窗口的菜单、站点和步长对话框；两个新选项关、开、重启后还记得；地球四种画法、站点、量距离、右键菜单、Objects 窗口；太阳系的轨迹（三个方向）、立体对、右键菜单；月球的放大、网格、信息窗、地照、动画；火星的 Features 窗口（列宽改成按字算，原来长的说明会被截掉） |

用 Direct3D 时查出两处并改掉：同时开三四个视图，先开的那个是黑的；菜单点完留在画面上（都是没人叫它再显示一次，GDI 没有）。
Wine 里看得到、真 Windows 上应该没有的：滚动条是浅色的（Windows 10 起跟着变深）；带冒号的小字右边偶尔少一个像素（Wine 量得比画得窄）。
没测的：真 Windows、MSVC。猫包版（Linux）留到 55 的大测。

# 版本 55（2026-12-22，大测，对比 51）
代码同 54。全部从干净的目录重新编译。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / 警告 / ctest | 0 错 / 0 / 24/24 |
| 猫包版（0.37.35.06，Xvfb）：编译 / 警告 / ctest | 0 错 / 自有 0，第三方 10 个（同 51）/ 32/32 |
| tests/view_shots.py 全套，51 对 55，系统 Motif 版 | 75 张截图逐像素相同，36 份 PostScript、4 份设置文件逐字节相同（SaveWindow_fix 在编译同时跑时没来得及打开，单独重跑，同） |
| 同上，猫包版 | 全同 |
| 同上，去掉 saturnNN.gif，系统 Motif 版 | 全同 |
| tests/gui_test.py（系统 Motif，Xvfb） | 45 过，0 没过，1 跳过（同 51） |
| tests/view_w_compare.py，对 55 自己的 Motif 截图；Linux 上编的和 MinGW 编的（Wine） | 各 35 张逐像素相同 |
| MinGW-w64：WIN32 界面，五种画法 | 都 0 错 0 警告；Wine 9.0 里同时开地球、月球、火星、太阳系四个视图，都对 |
| MinGW-w64：Motif 配 WIN32RHI / GDI | 0 错；XEphem 自己 0 警告，猫包和第三方 373 个（同 51）；WIN32RHI 的在 Wine 里开了主窗口和地球、木星、太阳系三个视图 |
| tests/win_conv_check.py：WIN32 / Motif 配 WIN32RHI | 158 个文件 0 处 / 217 个文件 0 处 |

没测的：真 Windows、MSVC。

# 版本 56（2026-12-22，小测）
改动：Windows 原生界面的星空视图（画面、窗口、菜单、Options 窗口）；猫包 0.37.35.07。GUI/xephem 没动；data/skydraw.cpp 改了一处原版的错（BUGFIXES 32：一样亮的星给谁标名字，Windows 和 Linux 不一样），Linux 上的图不变。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / 自有代码警告 / ctest | 0 错 / 0 / 24/24 |
| tests/view_w_compare.py，对 55 的 Motif 截图：原来 35 张加星空 8 张（默认、_alt、_alt2、_alt3、_blue、_eclipse、_eyep、_trail）；Linux 上编的和 MinGW 编的（Wine） | 各 43 张逐像素相同 |
| Win32 版（MinGW），Wine 9.0 | 0 错 0 警告；开着星空启动，点过 Options 的坐标、投影、网格、星座线文件，2:1、45:00、中键拖、滚轮、方向键、收藏菜单 |
| tests/win_conv_check.py：WIN32 / Motif 配 WIN32RHI | 163 个文件 0 处 / 221 个文件 0 处 |

没测的：真 Windows、MSVC。猫包版（Linux）留到 59 的大测。

# 版本 57（2026-12-22，小测）
改动：Windows 原生界面的星空视图加上工具条、右键菜单、框选、过滤、地平线、目镜、历史、双星轨道、轨迹；改了原版的五处错（BUGFIXES 33 到 37，Motif 版一起改）。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / 自有代码警告 / ctest | 0 错 / 0 / 24/24 |
| tests/view_w_compare.py，对 55 的 Motif 截图，Linux 上编的 | 43 张逐像素相同 |
| tests/win_conv_check.py：WIN32 / Motif 配 WIN32RHI | 170 个文件 0 处 / 223 个文件 0 处 |
| Win32 版（MinGW），Wine 9.0 | 0 错 0 警告；逐个点过：地平线开关和鼠标画地平线、框选放大和还原、历史菜单、历史窗口的 Apply / Down / Delete、目镜窗口的 Add 和放置目镜、右键菜单（居中、居中并放大、轨迹、跟踪、双星轨道）、GDI 和 Direct3D 11 两种显示 |

没逐个试的：历史窗口的 Save / Load、工具条上其余的标注按钮、Endless Sun 真的放出来。没测的：真 Windows、MSVC。

# 版本 58（2026-12-22，小测）
改动：图形设置（图形 API、性能显示、HDR、阴影、FXAA、垂直同步），Win32 界面和 Motif 界面都有；猫包 0.37.35.08。Win32 默认开，Motif 默认关。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / 自有代码警告 / ctest | 0 错 / 0 / 25/25（多一项 cowkit_gfxhudtest） |
| tests/view_w_compare.py，对 55 的 Motif 截图，Linux 上编的 | 43 张逐像素相同 |
| tests/win_conv_check.py：WIN32 / Motif 配 WIN32RHI | 171 个文件 0 处 / 224 个文件 0 处 |
| 猫包版（Linux，QPainter）：编译 / 自有警告 / 猫包的 ctest | 0 错 / 0 / 11/11（多一项 xgraphicstest：开着性能显示，XGetImage 拿到的画一个像素不变，点在三角上的鼠标不会传给程序） |
| MinGW-w64，Wine 9.0：Win32 界面配 Win32RHI、GDI、QRhi；Motif 界面配 Win32RHI、GDI、QRhi | 0 错；性能显示都对；Win32RHI 和 GDI 的还点过收起、拖成小窗口、右键菜单、设置存盘（Win32 界面另试过 Direct3D 9） |
| HDR 提亮 | 只能用假的 HDR 数值看计算对不对：鲜艳的颜色变亮，菜单文字不变；没有 HDR 时点开关会说明原因 |

没测的：真 Windows、MSVC、**真的 HDR 显示器**、QRhi 的 HDR 着色器、Direct3D 12 / Vulkan / OpenGL 下的性能显示（Wine 里开不了）。静态编的 Qt 自带 libpng，和 XEphem 的 libpng 重名，Motif 配 QRhi 链接时要加 `-Wl,--allow-multiple-definition`；动态的 Qt（平常装的）没有这回事。Motif 默认关时和 55 的全套截图对比留到大测。

# 版本 59（2026-12-22，小测）
改动：视图里按住左键就能拖（小手，刻度条、滚动条跟着动），两种界面都有；性能显示能收成一列，开着不再变卡；去掉 FXAA；猫包 0.37.35.09。原版左键的功能改成 Shift 加左键。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / 自有代码警告 / ctest | 0 错 / 0 / 26/26（多一项 view_grab：抓住的那一点拖动后离鼠标差多少，星空 0 像素，地球 0.05 像素） |
| tests/view_w_compare.py，对 55 的 Motif 截图，Linux 上编的 | 43 张逐像素相同 |
| tests/win_conv_check.py：WIN32 / Motif 配 WIN32RHI | 173 个文件 0 处 / 227 个文件 0 处 |
| 猫包版（Linux，QPainter）：猫包的 ctest | 12/12 |
| Win32 版（MinGW），Wine 9.0 | 拖过星空、地球、火星、月球、太阳系；Shift 加左键的大圆、放大镜；性能显示收成一列再展开、右键菜单；拖星空时 56 到 79 FPS，不动时写 idle |
| Motif 猫包版（Linux） | 拖过星空、地球、火星、太阳系；Shift 加左键的大圆 |

没测的：真 Windows、MSVC。

# 版本 60（2026-12-22，小测）
改动：图形设置里加“Drawn by the GPU”和 Anti-aliasing（MSAA），两种界面都有，默认关；猫包 0.37.35.10。

| 测试 | 结果 |
|---|---|
| 系统 Motif 版：编译 / 自有代码警告 / ctest | 0 错 / 0 / 27/27（多一项 cowkit_scene_test：随机画，显卡要画的图形和 X 的像素比，矩形、文字、图片、复制、橡皮筋一个像素不差，线和圆弧只差在边上） |
| tests/view_w_compare.py，对 55 的 Motif 截图（没开 GPU 画） | 43 张逐像素相同 |
| tests/win_conv_check.py：WIN32 / Motif 配 WIN32RHI | 173 个文件 0 处 / 227 个文件 0 处 |
| Win32 版（MinGW），Wine 9.0，Direct3D 11，GPU 画加 MSAA | 看过星空、地球、太阳系、月球；拖动、框选的橡皮筋、鼠标旁的数字都对；菜单里来回切换马上生效 |
| Motif 版（MinGW，Win32RHI），Wine 9.0，同上 | 看过星空，拖过 |

没测的：真 Windows、真显卡的速度（这里的显卡是 CPU 模拟的，MSAA 最多 4x）、MSVC、GPU 画加 HDR。GPU 画只有 Direct3D 11 有。

# 版本 61（2026-12-22，大测）
从包里全新编译，和 55（上一次大测）比。对 60 没有改界面代码；大测时发现 Qt 后端没把“Drawn by the GPU”变灰（它还不会画图形），已改在猫包 0.37.35.10 里，60 的包也换成改过的。

| 测试 | 结果 |
|---|---|
| 编译：Linux 系统 Motif、猫包 Motif；MinGW 的 Win32（WIN32RHI、QPAINTER、QRHI、X11）和 Motif（WIN32RHI、GDI、QRHI） | 9 个都 0 错，自有代码 0 警告 |
| tests/view_shots.py，系统 Motif 版对 55 | 75 张 PNG 差 0 个像素，36 个 PS、4 个资源文件相同（另加没有土星图片的 6 张，也相同） |
| 同上，猫包版对 55 | 同样 75 + 36 + 4，全部相同 |
| tests/gui_test.py | 45 过，0 没过，1 跳过（没有 build.log） |
| ctest，系统 Motif 版 / 猫包版 | 27/27 / 36/36 |
| view_w_compare、win_conv_check | 60 小测时过了，之后没改这些代码 |
| Win32 版（MinGW），Wine 9.0，GPU 画加 MSAA 4x | 又看过木星、土星、火星；火星的放大镜、星空的框选都对 |

没测的：真 Windows、MSVC、真显卡的速度、真的 HDR 显示器。GPU 画加 HDR 也没法在 Wine 里试：Wine 不接受 HDR 的颜色空间，程序照规矩退回普通颜色。

# 版本 62（2026-12-22，小测）
Windows 界面的星空图像：装载、保存 FITS，DSS 下载，对比度、放大镜、切片、测光、WCS 求解、配准。

| 测试 | 结果 |
|---|---|
| 编译：Linux 系统 Motif，MinGW Win32 | 0 错，自有代码 0 警告 |
| tests/view_w_compare.py，对 61 的 Motif 截图 | 全部相同；新加一张载入 FITS 的星空（SkyViewUp_fits，402x338，差 0 个像素） |
| ctest，系统 Motif 版 | 第一次 1 项不过（layers_have_no_gui：data/winhttps.cpp 直接用了 windows.h），改掉后只重跑这一项，过了；其余都过 |
| tests/win_conv_check.py，WIN32 / MOTIF | 0 / 0 |
| WinHTTP（没有 OpenSSL 的 Windows 版走系统的 https） | Wine 里从 pypi.org 取一页，200，内容完整 |
| Wine 9.0 里手试 | 打开 Abell426、马头星云，看文件头，存文件，各个对比度按钮，放大镜，切片，框选统计，高斯拟合，放大，配准（同一张图） |

没测的：真的 DSS 下载（archive.stsci.edu 这里连不上，程序会照实报错）、WCS 自动求解（要场星目录）、Watch 文件、真 Windows、MSVC。

# 版本 63（2026-12-22，小测）
Windows 界面的工具窗口：数据表、夜间图、太阳、画图、列表、求解、近距对、坐标换算。猫包 0.37.35.11。BUGFIXES 38 到 40（Motif 版也改了）。

| 测试 | 结果 |
|---|---|
| 编译：Linux 系统 Motif，MinGW Win32 | 0 错，自有代码 0 警告 |
| tests/view_w_compare.py，对 Motif 截图 | 全部相同；新加画图 5 张（含坐标读数 1 张）、夜间图、太阳，都是差 0 个像素 |
| ctest，系统 Motif 版 | 27/27 |
| tests/win_conv_check.py，WIN32 / MOTIF | 第一次 1 / 0（dlg_w.cpp 一处指针转换），改掉后只重跑 WIN32：0 |
| Wine 9.0 里手试 | 数据表（列、选字段）、夜间图右键菜单、太阳（本地图）、画图（48 步存两条曲线再画出来）、列表、求解（月亮最高时刻）、近距对（38 对）、坐标换算 |

没测的：SOHO 图像下载（这里连不上，程序会照实报错）、真 Windows、MSVC。

# 版本 64（2026-12-22，小测）
Windows 界面的数据窗口：星表文件、天体索引、收藏、下载、场星，还有图库、系统日志、外部文件、Stop 小窗口。猫包 0.37.35.12（分隔条）。BUGFIXES 41 到 49（Motif 版也改了）。

| 测试 | 结果 |
|---|---|
| 编译：Linux 系统 Motif，MinGW Win32 | 0 错，自有代码 0 警告 |
| tests/view_w_compare.py，对 Motif 截图 | 全部相同 |
| ctest，系统 Motif 版 | 第一次 27/28（win32_mainwin_vs_motif 有一段机器忙，Motif 程序没启动起来），只重跑这一项，过了；新加 asteroids_vs_perl：小行星大表换成 .edb，和原版两个 perl 脚本的输出逐字节相同 |
| tests/win_conv_check.py，WIN32 / MOTIF | 0 / 0 |
| https 带域名（BUGFIXES 43） | pypi.org、registry.npmjs.org、static.rust-lang.org：63 都连不上，64 都是 200 |
| Wine 9.0 里手试 | 删一个星表、全部删除（索引正显示的天体跟着清掉）、看文件头；按 M*3? 查找；收藏的加、勾、移、删；从本机的服务器下 .edb 和 TLE，中途按 Stop；场星目录不在时的提示；系统日志；图库换图、拖分隔条；外部文件跑起来、按 Stop 停 |

没测的：celestrak、小行星中心、Lowell 的真下载（这里连不上），真的场星目录，真 Windows、MSVC。

# 版本 65（2026-12-22，大测）
从包里全新编译，和 61（上一次大测）比。XEphem 对 64 没有改代码；猫包 0.37.35.13 改了一处大测里查出来的崩溃，改完重编猫包版，ctest 里相关的几项重跑。

| 测试 | 结果 |
|---|---|
| 编译：Linux 系统 Motif、猫包 Motif；MinGW 的 Win32（WIN32RHI、QPAINTER、QRHI、X11）和 Motif（WIN32RHI、GDI、QRHI） | 9 个都 0 错，自有代码 0 警告 |
| tests/view_shots.py，系统 Motif 版对 61 | 77 张 PNG 差 0 个像素（比 61 多夜间图和太阳），36 个 PS、4 个资源文件相同（另加没有土星图片的 6 张，也相同） |
| 同上，猫包版对 61 | 同样 75 + 36 + 4，全部相同；夜间图和太阳 61 没有猫包版的图，和这次的系统版逐字节相同 |
| tests/gui_test.py | 45 过，0 没过，1 跳过（没有 build.log） |
| ctest，系统 Motif 版 / 猫包版 | 28/28 / 第一次 35/37：xpresenttest 截到了同时跑的别的测试窗口，单独重跑就过；xgraphicstest 随机崩，是猫包的老毛病（61 也会：性能显示浮出来时销毁窗口，重画用到已释放的内存），改掉后连跑 10 次都过，valgrind 从 106525 个错误降到 1 个（在系统的 libxcb 里），猫包的 11 项全过 |
| view_w_compare、win_conv_check | 64 小测时过了，之后没改代码 |

没测的：真 Windows、MSVC、真的 HDR 显示器；这里连不上的下载（SOHO、celestrak、小行星中心、Lowell、DSS）。

# 版本 66（2026-12-22，小测）
Windows 界面的保存、字体、颜色、网络设置、帮助。能保存的设置有 751 项：715 项是把 Motif 版的窗口全部打开一遍、从 sr_reg 记下来的，另外 36 项（注释、目镜、星空列表、双星图、帮助）的窗口要先选天体才开，从它们的 sr_reg 和默认值里取。

| 测试 | 结果 |
|---|---|
| 编译：Linux 系统 Motif；MinGW 的 Win32（WIN32RHI） | 0 错 0 警告 |
| ctest，系统 Motif 版 | 28/28 |
| view_w_compare：Win32 的场景代码对 Motif 的截图 | 全部相同 |
| win_conv_check（clang 按 Win64 的类型查 MSVC 会报的转换） | 第一次查出 2 处，改掉后 WIN32 196 个、MOTIF 235 个文件 0 警告 |
| Wine 里手动试 | 保存（写进文件、退出时提醒）、字体、颜色和夜间模式、网络设置、滚动条的拖动和箭头 |
没测的：真 Windows、MSVC；帮助在真 Windows 上打开浏览器。

# 版本 67（2026-12-23，小测）
打印、星空目标列表、观测日志、地球气象图。逻辑都搬到 data/（psout、pscap、objlist、obslog、wxmap），Motif 版也改用同一份。

| 测试 | 结果 |
|---|---|
| 编译：Linux 系统 Motif；MinGW 的 Win32（WIN32RHI） | 0 错 0 警告 |
| ctest，系统 Motif 版 | 28/28 |
| view_w_compare：Win32 的场景代码对 65 的 Motif，画面和 PostScript 文件 | 画面全部相同；PS 36 个里 34 个逐行相同，地球 Objects 的两个只有太阳高度方位那一行不同，是 BUGFIXES 51 修的 |
| 目标列表：Motif 66 对 67，32 种排序和 .edb 存盘 | 33 个文件逐字节相同 |
| 气象图：用自己画的假地图（tests/wx_test.gif），Motif 66 对 67、Win32 对 Motif | 画面和 PS 都相同 |
| win_conv_check | WIN32 204 个、MOTIF 240 个文件 0 警告 |
| Wine 里手动试 | 打印到文件、没有打印机时的提示、目标列表、观测日志（带 & 和 < 的备注能读回）、气象图 |
没测的：真 Windows、MSVC、真打印机（打印的内容用预览程序看过 8 个文件）；从 ssec.wisc.edu 下载真的气象图（这里连不上）。

# 版本 68（2026-12-23，小测）
注释、影片循环、望远镜（INDI 面板、设置、GoTo、管道）。Win32 的窗口到这里全了。INDI 和望远镜的逻辑搬到 data/，Motif 版也改用同一份（indimenu.cpp 从 3365 行到约 1480 行）。

| 测试 | 结果 |
|---|---|
| 编译：Linux 系统 Motif；MinGW 的 Win32（WIN32RHI） | 0 错 0 警告 |
| ctest，系统 Motif 版（多了 indiprops_without_gui） | 29/29 |
| view_w_compare，多了带注释的 6 个视图（tests/annot_test.ano） | 画面全部相同；PS 只有地球 Objects 的两个不同，原因同 67（BUGFIXES 51） |
| win_conv_check | WIN32 214 个、MOTIF 245 个文件 0 警告 |
| Motif 67 对 68 的 INDI 面板，接 `tests/fake_indi.py --full`，全部展开 | 差 0 像素；调步长、设数、开关、收图、存图、GoTo、管道都能用 |
| Wine 里手动试，接同一个假服务器 | 注释、影片循环；启动时自动连接、设数、开关、收图存图、发文件、三处 GoTo、历史、标记、JD / 时间 / 经纬度、气温气压、两条管道、服务器断线 |
没测的：真 Windows、MSVC、真望远镜；太阳、夜间图、画图三个窗口里的注释没有手动试（用的是同一份代码）。

# 版本 69（2026-12-23，大测）
从包里全新编译，和 65（上一次大测）比。程序和 68 一样，只改了说明文档。到这里原版的窗口在 Win32 版里全有了（AAVSO 除外，它在 4.3.0 里本来就关着）。

| 测试 | 结果 |
|---|---|
| 全新编译 9 种：Linux 系统 Motif、猫包；MinGW 的 Win32（WIN32RHI、QPAINTER、QRHI、X11）、Motif（WIN32RHI、GDI、QRHI） | 都成；自有代码 0 警告。QPAINTER、QRHI、Motif QRHI 三种是静态 Qt，链接要加 `-Wl,--allow-multiple-definition`（两份 libpng） |
| tests/view_shots.py，系统 Motif 版和猫包版各一遍，对 65 | 77 张 PNG 全部 0 像素差；36 个 PS 里 34 个相同，地球 Objects 的两个只差太阳高度方位那一行（BUGFIXES 51 修的）；4 个设置文件相同 |
| 没有 Saturn 图片时的土星视图 | 6 张相同 |
| tests/gui_test.py | 45 过，0 没过，1 跳过 |
| ctest，系统 Motif 版 | 29/29 |
| ctest，猫包版 | 38/38（xpresenttest_qpainter 第一次没过，单独重跑过了：同时跑的测试窗口盖在它上面） |
没测的：同 68。

# 版本 70（2026-12-23，小测）
“Drawn by the GPU”和 MSAA 在 QRhi 上也能开（猫包 0.37.35.17）。XEphem 自己的代码只改了注释。

| 测试 | 结果 |
|---|---|
| xgpudrawtest（新）：从屏幕读回来，矩形、文字、图片一个像素不差，斜线和圆在原位、边缘平滑，GXxor 两次什么都不剩，40 帧以后、改窗口大小以后还对，关掉以后和 X 的画面相同；设备丢失后也对 | OpenGL、Vulkan（Linux，Mesa 软件渲染）、Direct3D 11（Wine）都过 |
| Motif + QRHI，手动看 | OpenGL、Vulkan、Direct3D 11：星空、地球、月球、火星、土星、太阳系都对；拖动、右键、菜单里开关和换 MSAA 都对；显卡不会 8x 时自动用 4x |
| Win32 + QRHI（MinGW，Wine，Direct3D 11） | 星空：拖动、右键菜单、HUD 都对 |
| 猫包版（Qt 6.8.4，QRhi 开）的 ctest | 43/43 |
| 猫包版不开 GPU 画：星空、地球、太阳系 18 张截图对 65 | 逐像素相同 |
| ctest，系统 Motif 版 | 29/29 |
| view_w_compare、win_conv_check | 同 69 / 0 警告 |
没测的：真显卡、真 Windows、MSVC、Direct3D 12、GPU 画加 HDR。用静态的 Qt 编时，要加 `-DCMAKE_EXE_LINKER_FLAGS="-static -Wl,--allow-multiple-definition"`（Qt 和 XEphem 各带一份 libpng）；用 Qt 的 DLL 不用。

# 版本 71（2026-12-23，小测）
修 Forrest 用 MSVC 编 70 的 build.log 里的错误和警告（猫包 0.37.35.18）。这次多了一种编法：微软自己的编译器 cl 19.11（VS 2017）在 Linux 上用 Wine 跑。它比 VS 2022 旧，有几处 C++17 不认，编之前在临时拷贝里改写了，包里的代码没有这些改写。

| 测试 | 结果 |
|---|---|
| cl 19.11 编 70 | 和 build.log 一样的 C3493、C2064、C4244、C4267、C4996 |
| cl 19.11 编 71：Win32 + WIN32RHI | 全部编成、链成；自有代码和猫包 0 警告 |
| cl 19.11 编 71：Motif + WIN32RHI | 全部编成、链成；自有代码 0 警告。猫包留着 C4706（if 里赋值，括号已经写了两层），第三方 x11、motif 的警告照规矩不动 |
| 编译错误修好后第一次跑 cl 编的 ctest，Wine | 19 项里 8 项没过；其中 earth、settings、sky、tools、imtools 用 MinGW 编也没过，不是 MSVC 才有的 |
| 71 的 ctest，Wine：cl 编的、MinGW 编的 | 各 19 项：18 项过；astro_regression 的脚本不经过 wine 启动 exe，跑不起来，手动比它的输出，和期望值逐字节相同 |
| ctest，系统 Motif 版 | 29/29（win32_mainwin_vs_motif 起先没过：测试机器没装 X 的点阵字体，70 原样编出来也要装上才过） |
| tests/view_shots.py，系统 Motif 版，对 70 | 86 张 PNG 0 像素差，42 份 PostScript、4 份设置文件相同 |
| view_w_compare（Linux 版的 view_w_shot 对 71 的 Motif 截图） | PASS |
| win_conv_check | 245 个文件，0 警告 |
| cl 编的 xephem.exe，Wine 里打开 | Win32 版：主窗口、星空视图（HUD 写 Direct3D 11）、Preferences 菜单、Colors；Motif 版：主窗口 |
| Night 模式下 What / Where / How 三个标题是白的 | 没能复现：Win32 版试了启动就是夜间、运行中切换、Glass 开和关，标题都是夜间色 #7AA87A；Motif 版只看了启动就是夜间的样子。没改代码 |
GCC 的 Release 编译还报 4 个 -Wmaybe-uninitialized（GUI/xephem/sunmenu.cpp，getTS 的 t、s），没改；MSVC 不报。
没测的：真 Windows、VS 2022；用 MSVC 编 Qt / QRhi 的文件（cl 19.11 编不了 Qt 6）；猫包版的 Linux 编译；gui_test.py。

测试比较的变化：tests/expected_win.h 让 sky、earth、tools、imtools 四项在 Windows 上容许 C 库最后一位的差别（最多 2% 的行），Linux 上照旧逐字节比；settings_test、xcanvas_selftest 去掉了对编译器和系统的依赖，期望值没变。

# 版本 72（2026-12-23，小测）
Forrest 在真 Windows 上（VS 2026，MSVC 19.52）编、试 71 纯 Win32 版：354 步全过，0 错 0 警告；ctest 18/19，没过的是 imtools_without_gui（空时区，BUGFIXES 65）；星空拖动流畅。72 改他提的几处（猫包 0.37.35.19）。

| 测试 | 结果 |
|---|---|
| 71 的 imtools_without_gui，Wine 里时区设成 America/New_York | 和真 Windows 一样没过（tz 5，应是 0）；71 发出前只在 UTC 下跑过，所以没发现 |
| 72 的 ctest，Wine，cl 19.11 和 MinGW，时区各用 America/New_York 和 UTC | 各 19 项：18 项过；astro_regression 的脚本不经过 wine 启动 exe，手动比输出，相同 |
| ctest，系统 Motif 版 | 29/29（含 win32_mainwin_vs_motif） |
| cl 19.11：Win32 + WIN32RHI；Motif + WIN32RHI | 都编成、链成；自有代码 0 警告（猫包 Motif 那边的 C4706 同 71） |
| cl 编的 Win32 版，Wine 里看 | About（Glass、夜间）、上下文帮助、出错框（麦克默多找不到日落）跟着主题；回车、Esc、空格都能关；HUD 黄字像素是 #fffacd；开火星窗口后状态栏正常；COWKIT_X11_RHI=off 时菜单写出原因 |
没测的：72 在真 Windows、新的 MSVC 上；星空里删除、替换前的确认框（代码同一个，没有点开）；新图标在资源管理器、任务栏里的样子；Motif 版的 HUD 颜色和图标没有打开看；view_shots 没有重跑（Linux 上编进去的代码没有变）。Forrest 的 71 截图里 HUD 一度写 GDI，是显卡驱动当时出了错，重启后回到 Direct3D 11。

# 版本 73（2026-12-23，大测）
Forrest 用 MSVC 19.52、Qt 6.12.0 编 72 的 Motif + QRhi 版：0 错误，自有代码和猫包 0 警告，ctest 33/33；主窗口、星空（Direct3D 11）、About 都正常。73 改窗口图标和标题栏（猫包 0.37.35.20）。

和上一次大测 69 比。69 的源码包手边没有，拿 70 代替编来对照（70 相对 69，XEphem 自己的代码只改了注释，见 70 的记录）。

| 测试 | 结果 |
|---|---|
| 全新编译 5 种：Linux 系统 Motif、猫包（Qt 6.8.4，QRhi）；MinGW 的 Win32 + WIN32RHI、Motif + WIN32RHI、Motif + GDI | 都成。系统 Motif、Win32 + WIN32RHI 0 警告；另外三种 sunmenu.cpp 有 4 处 -Wmaybe-uninitialized（同 71 的记录，没有动），MinGW 的 Motif 版另有猫包 draw_gdi.cpp 的 -Warray-bounds、x3btest.c 的 _putenv_s |
| cl 19.11（Wine）：Win32 + WIN32RHI、Motif + WIN32RHI | 都编成、链成，自有代码 0 警告（猫包 Motif 那边的 C4706 同 71） |
| tests/view_shots.py，系统 Motif 版，对 70 | 86 张 PNG 0 像素差，42 个 PS、4 个设置文件相同（70 那边木星少截 3 张，单独重截后齐） |
| 同上，猫包版 | 86 张、42 个、4 个全同。火星 _alt 第一次差 16 个像素，两版各重截一次后相同；重截的 73 和 70 第一次那张仍差 16 个，所以是 70 那张截得不稳。数据表 _alt 第一次没截到，重截后相同 |
| tests/gui_test.py，系统 Motif 版 | 45 过，0 没过，1 跳过（没有 build.log） |
| ctest，系统 Motif 版 | 29/29 |
| ctest，猫包版 | 43/43。xgpudrawtest 两项要设 COWKIT_X11_RHI_SOFTWARE=1 才肯用 Mesa 软件渲染，不设就跳过；OpenGL、Vulkan 都过 |
| ctest，Wine，cl 19.11 和 MinGW 的 Win32 版，时区各用 America/New_York 和 UTC | 各 19 项：18 项过；astro_regression 的脚本不经过 wine 启动 exe，手动比输出，相同 |
| view_w_compare / win_conv_check | PASS / 245 个源文件 0 警告 |
| 标题栏：cl 编的 Motif + WIN32RHI，Wine | Cowcat Blue 开着时调用了 DwmSetWindowAttribute（20），原来的绿色配色时没有调用。Wine 不会真的变色 |
| 标题栏：猫包 Qt 后端 | 用 Qt 6.8.4 的 Windows 头文件和 MinGW 检查语法，先查出 2 处编译错误，改后 0 错 0 警告 |
没测的：Windows 上用 Qt 的版本（QPAINTER、QRHI、Motif QRHI）这次没有编，这里没有能链接的 Windows 版 Qt；X11 那种也没编；没有 Saturn 图片时的土星视图没有重跑；标题栏和图标在真 Windows 上的样子；夜间模式的标题栏；真显卡。

# 版本 74（2026-12-24，小测）
Forrest 用 MSVC 编 73：两版都编过，ctest 19/19（纯 Win32）和 33/33（Motif + QRhi）。双击 73 的 xephem.exe 打不开，去找 12 版的文件夹；74 改这个，换小图标，猫包换成 Consed 主干的 0.38.00。

| 测试 | 结果 |
|---|---|
| 0.37.35.18 到 .20 在这边改的，逐个文件和 0.38.00 比 | 都在 |
| 从头编：cl 19.11（Wine）和 MinGW 的 Win32 + WIN32RHI、Motif + WIN32RHI；Linux 系统 Motif、猫包（Qt 6.8.4，QRhi） | 都成，自有代码的警告同 73 |
| 新猫包要这边跟着改的（cowkit/cowkit.cmake） | Linux：imTrans.c 由猫包自己换掉，删了这边的 imTrans_stub.c。MinGW 的 Motif 版：不再给 mode_t=int；Xmos.c 先包含 sys/time.h；猫包的 X 测试不编，xgraphicstest.c 用的 timespec_get 在 MinGW 的 msvcrt.dll 里没有。MSVC 不受影响 |
| ctest，Wine，cl 和 MinGW 的 Win32 版，时区各用 America/New_York 和 UTC | cl 19 项、MinGW 20 项（多一个猫包的 mingw_prelude_test）。astro_regression 和 mingw_prelude_test 没经过 wine 启动，手动跑，都过；其余全过 |
| ctest，系统 Motif 版 / 猫包版 | 29/29 / 43/43 |
| tests/view_shots.py，猫包版，对 73 | 86 张 PNG 0 像素差，42 个 PS、4 个设置文件相同 |
| 不给 TELHOME 直接开 xephem.exe，设置文件里的 ShareDir 指着不存在的 12 版文件夹（Wine） | 73 弹出和 Forrest 截图一样的错；74 的 Win32 版在 build\、发布包布局、中文文件夹里都能开，Motif 版在 build_motif\ 里能开；给了 TELHOME 的照旧用它；附近没有数据时和以前一样报错 |
| 猫包 Qt 后端的 Windows 那一半 | 用 Qt 6.8.4 的 Windows 头文件和 MinGW 查过语法 |
没测的：真 Windows、MSVC 19.52；Windows 上的 Motif + QRhi 版没有编成程序；系统 Motif 版的 view_shots 和 gui_test.py 没有重跑；新小图标在任务栏、资源管理器里的样子；HDR（猫包 0.37.40 起最亮只到 SDR 白的 2 倍）。

# 74 之后：猫包换成 0.39.03，Win32 界面能在 Linux 上编（2026-12-26）
版本号没变，还是 4.3.0.74；data/ 没动。

| 测试 | 结果 |
|---|---|
| 从头编：Linux 的 Win32 界面（cowkit_winapi，xcb）、Linux 系统 Motif、MinGW 的 Win32 + WIN32RHI、MinGW 的 Motif + WIN32RHI | 都成。Win32 的两种 0 警告；系统 Motif 版 4 条，都在 sunmenu.cpp（这次没动它）；MinGW 的 Motif 版的警告都在第三方 motif、x11 |
| ctest，Linux 的 Win32 界面 / 系统 Motif 版 | 27/28 / 28/29。没过的都是 imtools_without_gui：空时区那几行，这台机器给出 UTC，期望是空的。换猫包之前的代码在同一台机器上也这样 |
| ctest，Wine 9，MinGW 的 Win32 版（America/New_York）和 Motif 版 | 各 19/20。astro_regression 的脚本不经过 wine 启动 exe，手动比输出，相同（Win32 版） |
| deploy_yours.sh | 打出 .tar.gz 和 .deb，tar.gz 那个文件夹里的程序能打开 |
| 看画面 | Linux 的 Win32 界面：主窗口、View 菜单、Sky View；Wine 里的 Win32 版：主窗口 |
没测的：MSVC、真 Windows；用 Qt 的版本（猫包 Qt 版、Motif + QRhi）；view_shots.py 和 gui_test.py。
