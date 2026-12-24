# 原版 bug 修复记录

| # | 文件 | 问题 | 修法 |
|---|---|---|---|
| 1 | data/homeio.cpp expand_home | 去掉路径末尾的 / 和空格时直接改写调用者的字符串，传字符串常量会崩 | 只算长度，不写输入 |
| 2 | data/db.cpp db_connect_fifo | 把局部数组 fn 的地址交给回调，函数返回后就失效，报错时读到垃圾 | 改为 static |
| 3 | data/db.cpp dbfifo_cb | 不完整行正好 256 字节时 strcpy 越界 1 字节 | > 改成 >= |
| 4 | data/db.cpp dbfifo_cb | 读满缓冲区后在末尾外写 \0 | 少读 1 字节 |
| 5 | GUI/sites.cpp | 时区名填长了会写穿 64 字节的 si_tzdefn | 拼接时检查长度 |
| 6 | GUI/msgmenu.cpp xe_msg | 消息超过 2048 字节会越界 | vsnprintf |
| 7 | libastro/astro.h | 各类天体记录按大小紧挨着存，用 Obj * 读时没有对齐（ARM 有风险） | 统一按 double 对齐 |
| 8 | GUI/sunmenu.cpp | 没有文件时把空指针交给 qsort | 多于一个才排 |
| 9 | GUI/skyfits.cpp prepOpen | 长命令写进 1024 字节的 errmsg 会越界 | 截断到 800 字符 |
| 10 | 约 20 处固定长度文本缓冲区 | 编译器算出可能写不下（木、火、土、天王星卫星页的打印、海报标题等） | 开到够大，并改 snprintf |
| 11 | 10 个视图窗口 | 打开后第一次右键点击，菜单一松手就消失（手册说会留着）。菜单是在按键之后才创建的，Motif 没来得及记下按键时间。Forrest 发现 | 菜单随窗口一起建好 |
| 12 | GUI/xephem.cpp | 从按下到松开超过 200 毫秒，右键菜单也会消失，WSL / 远程下几乎点不住 | 时限改为 500 毫秒（双击的时限也随之变为 500） |
| 13 | libpng/pngrutil.c | 数据损坏的 PNG，报错文字写穿 50 字节缓冲区 | 两处开到 64 |
| 14 | GUI/moonmenu.cpp m_exp_cb | 打开月面时下半截可能一直是黑的。画到一半处理积压事件，重画函数套进自己，把空画布贴上了屏幕 | 途中来的重画请求先记下，画完整张再贴 |
| 15 | GUI/netmenu.cpp httpGET / httpsGET | 代理认证用的是对话框里现在的勾选和名字，没按 Ok、甚至按了 Close 也算；代理和 SOCKS 却用按 Ok 存下的。拆 netmenu 时发现（09） | 一律用按 Ok 存下的（data/net.cpp，net_state） |
| 16 | GUI/jupmenu.cpp jm_fimage / jm_timage（14 起在 data/jupview.cpp） | 木星贴图（jupitermap.gif，512 宽）取色时经度坐标用 `% 512`，被减数是负数时结果也是负数：两极附近读到上一行末尾的颜色，在第一行时读到贴图开头之前的内存。tests/view_test.cpp 在贴图前后各放一行哨兵，12 年里 1320 张图有 248 个像素读到了贴图外面。拆木星视图时发现（14） | 取正余数（`(… % 512 + 512) % 512`）。13 的冻结时间截图里大视图（JupViewUp_alt）因此变了 5 个像素，都在南极边上，打印的 PostScript 里同样 5 个 |
| 17 | GUI/marsmmenu.cpp marsm_draw_map（14 起在 data/moonview.cpp） | 火卫视图给每个卫星的选取记录清零时写成 `memset (&o, 0, sizeof(0))`，只清了 4 个字节，其余是栈上的旧数据，跟着记录存进选取表（右键弹出的菜单只读名字、星等、坐标，所以看不出来）。拆视图时对照木、土、天王星三份同样的代码发现（14） | `sizeof(o)`；tests/view_test.cpp 检查卫星记录其余字段为 0 |
| 18 | GUI/marsmenu.cpp m_readFeatures（15 起在 data/marsview.cpp） | 读 auxil/mars_db 时用不限长的 `%[^|]` 读进 128 字节的 name / type，文件里有一行名字或类型超过 127 个字符就写穿栈上的缓冲区。原版自带的 mars_db 没有这么长的行。拆火星视图时发现（15） | 改成 `%127[^|]`、`%127[^\n]`，太长的行和其他格式不对的行一样跳过；tests/view_test.cpp 用一行 300 字符的名字测 |
| 19 | data/net.cpp ssl_recvbytes / ssl_readbytes（原在 GUI/xephem/netmenu.cpp） | 每次读之前先 select 等套接字有数据，可 OpenSSL 一次解开一整条记录（最多 16 KB），没读完的留在它自己的缓冲区里，套接字上已经没东西了：服务器发完不马上断开时，就干等到对方断开或超时（180 秒）才读到这些字节。https 读 HTTP 头是一个字节一个字节读的，所以几乎每次都会剩。拆 DSS 下载时发现（16）；tests/fake_dss.py 的假服务器发完等 10 秒再断，改之前 dss_test 要 10 秒，之后 0 秒 | 先看 SSL_pending，OpenSSL 手里有就直接读，不等 select |
| 20 | GUI/xephem/indimenu.cpp newBLOB_cb | 给 INDI 设备发文件（BLOB）出错时：读文件失败的提示用 `%s` 去印文件长度（一个整数），当成指针读，多半直接崩；另外三处提示在 `XtFree (fn)` 之后才印 fn，读的是已经释放的内存。拆 INDI 时发现（17） | 提示里印 fn，先印再释放 |
| 21 | xe_msg、host_msg 的调用 | 这两个函数和 printf 一样拿第一个参数当格式，可 5 处直接把别处来的文字当格式传进去（favmenu 里用户敲的天体定义报错、fsmenu 的目录检查、skyfits 的 FITS Watch、skyip 的 WCS、xmisc 找不到的颜色名）：文字里有 % 就会去读不存在的参数。ucac.cpp 有 15 处用 `%d` / `%ld` 印 sizeof 的结果（size_t），64 位 Windows 上 long 只有 32 位，对不上。给两个函数加上 printf 格式检查后编译器全报出来了（17） | 改成 `xe_msg (1, "%s", 文字)`；ucac 的换成 `%lu` 并转 unsigned long，或转 long；两个函数的声明加了 GCC 的 printf 格式检查，以后写错编译就报 |
| 22 | GUI/xephem/solsysmenu.cpp hloc_add | 太阳只该记一个点（它不动），判断写成 `npoints[SUN]`：SUN 是天体编号 8，不是太阳在收藏列表里的序号。收藏少于 9 个时读到数组外面，多于 9 个时看的是别的天体的点数，太阳就可能跟着建轨迹点。拆太阳系视图时发现（18） | `npoints[favi]` |
| 23 | GUI/xephem/solsysmenu.cpp ss_all | 资源里写了 `XEphem*SolarSystem*Stereo.set: True`（比如手抄了别人的设置），一打开太阳系视图就因 BadDrawable 退出：立体窗口还没开，它的 pixmap 是 0，就去画了。拆太阳系视图时发现（18） | 窗口开出来后跟着把立体窗口也开出来；第一次 expose 之前不画立体图 |
| 24 | libastro/refract.cpp refract | 求“视高度”用割线法迭代，没有次数上限。气压不寻常时（主窗口只在超过 4000 hPa 时提示一句，照收），地平线下几度的地方永远不收敛，XEphem 就此卡死、只能杀掉。最容易碰上的是单位选英制时把气压照公制填成 1010：读进来是 1010 英寸汞柱 = 34199 hPa，数据表一开升落时间就卡住。正常范围（600 到 1100 hPa、-40 到 50 度、地平线下 5 度到上 20 度，2400 万个点）最多 9 次就收敛。做数据表截图时发现（19） | 最多 100 次，不收敛就不加大气折射、返回原高度；原来能收敛的情况结果一模一样。tests/datatable_test.cpp 测 34199 hPa 下几个原来会卡死的高度 |
| 25 | GUI/xephem/moonmenu.cpp m_readdb | 读月面地物库 lo/lodb.xml 时先打开等待光标（watch_cursor(1)），文件不是合法 XML、或者不是 XEphem 月面库时报错就返回，漏了 watch_cursor(0)。等待光标是计数的（broadcast.cpp），之后所有窗口一直显示等待光标。拆月面视图时发现（23） | 报错后也关掉等待光标 |
| 26 | GUI/xephem/moonmenu.cpp m_shrink | 换月面比例时，读进来的 moon.fts 缩小后原图已经 free 了；接着建 X 图像（mxim_create）失败时又对 FITS 结构调 resetFImage，把同一块内存再 free 一次（比例 1X 到 3X 都会），而且新缩好的图没释放。只在内存不够建图像时走到。拆月面视图时发现（23） | 失败时释放新图、不再碰已经释放的原图 |
| 27 | GUI/xephem/saveres.cpp sr_save / fgetres（29 起在 data/resfile.cpp） | Preferences > Save 存设置时，把旧的资源文件（~/.xephem/XEphem）一行行抄进新文件，可读行的函数有三个毛病：① 文件最后一行没有换行符（手改过、或别的编辑器存的）时当成读到头，这一行没抄过去，存一次就丢了；② 一行超过 1023 字节（比如很长的星表文件列表）时读行函数报错，循环就此结束，这一行和它后面的所有设置都没抄过去；③ 要存的值有 1000 字节左右以上时，拼成“名字: 值”写进 1024 字节的栈上缓冲区会写穿。另外行末是反斜杠加一个字符、又正好落在缓冲区最后一格时多写 1 字节。拆存设置时发现（29） | 读行和拼行都改用不限长的 std::string；最后一行没换行也照抄；名字部分超过 1023 字节的行不当资源、原样抄。tests/settings_test.cpp 测这几种文件；tests/view_shots.py 的 SaveWindow_fix 在界面上存一次，28 丢了最后一行，29 留着 |
| 28 | GUI/xephem/mainmenu.cpp chg_fld（29 起在 data/mainview.cpp mv_chg_fld） | 主窗口“暂停”一格填了读不出数字的东西（比如 x、空白）时，sscanf 读失败，接着照样用没赋过值的局部变量 tmp 算暂停毫秒数：结果是栈上剩下的任意值，实际常常就是上一次填的值（Forrest 的编译下是 2000 毫秒）。原版就有。Forrest 用 settings_test 查出来（35） | 读出数字才改暂停时间，读不出就保持原值（输入框照旧刷新成现值）。settings_test 里“x”这一例现在固定是原值 0 |
| 29 | GUI/xephem/skyip.cpp build_histo / build_colormap（41 起在 data/imtools.cpp sic_build_histo / sic_build_colormap） | 星空视图载入 FITS 图像时算直方图，数组只开了 MAXCAMPIX（65535）格，下标却是像素值本身，0 到 65535 共 65536 个：图里有值为 65535 的像素（16 位相机饱和的星点、BZERO 32768 的满值）时，histo[65535]++ 写到数组后面 4 字节，堆就坏了；找最大像素时又从 65534 往下找，看不到 65535。整张图都是 65535 时往下一路读到数组前面去，直到碰上一个非零值（测试里直接段错误）。显示用的 colormap 也只有 65535 格，画这种像素时 gray_pixel 读到数组后面 1 字节。原版自带的两张 FITS 没有 65535，所以平常看不出来。拆图像工具时用 AddressSanitizer 跑原版对照查出来（41） | 两个数组都开 NCAMPIX（65536）格，从 65535 开始往下找最大值，colormap 填到 65535。没有 65535 像素的图结果一模一样（原版对照逐行相同）；tests/imtools_test.cpp 测一张带饱和星点的图和一张全是 65535 的图 |
| 30 | GUI/xephem/calmenu.cpp calm_newres / calm_set | Preferences > Colors 里改背景或文字颜色、开关 Night mode 之后，主窗口日历里“今天”的反色和上下月日期的灰色都没了，要等到日期变了才回来：换颜色时把所有按钮的前景背景一起刷了，calm_newres 只记下新颜色，calm_set 却只在日期、时区或一周起始日变了时才重画。做 Cowcat Blue 时发现（43）；原版 42 用 Night mode 开再关就能看到 | calm_newres 记一个标记，下一次 calm_set 照样重画日历（主窗口换色后紧接着就调用） |
| 31 | data/time.cpp tz_fromsys（只在 Windows 上） | 选了站点以后，XEphem 把站点的时区规则（如悉尼的 `EST-10EDT,M10.5.0,M3.5.0`）交给 C 库算当地时间。Windows 的 C 库只认名字和时差，逗号后面的夏令时规则一律不看，全按美国的日期算：悉尼在南半球的冬天反而快一小时，欧洲每年春天早三周、秋天晚一周；1970 年以前完全不更新时区。Motif 版和 Win32 版都受影响，Linux 没有这个问题。在 Wine 里跑 Win32 主窗口时发现（50） | 新加 data/tzposix.cpp 自己按 POSIX 规则算，Windows 上用它。tests/tzposix_test.cpp 拿站点表里 48 种时区和 glibc 比 23 万个时刻，全部相同；另有 4 种写法不全的（共 5 个站点）glibc 自己也算不对，不比 |
| 32 | GUI/xephem/skyviewmenu3.cpp draw_allobjs（35 起在 data/skydraw.cpp svd_allobjs） | 星图给最亮的 N 个天体标名字，先按星等排序；比较函数对一样亮的两个天体从不返回“相等”（两边谁先都说“我在后”），排出来的次序全看 C 库的 qsort 怎么走。glibc 是一种，Windows 的 C 库是另一种：同样的设置，默认星图在 Linux 上给御夫座一颗星标名字，在 Windows 上给阁道三（Ruchbah）标，两颗恰好一样亮，名额只剩一个。原版在 macOS、BSD 上也会这样。拿 MinGW 编的画图工具在 Wine 里逐像素对比时发现（56） | 改用自己的归并排序，步骤和 glibc 的 qsort 一致，所以 Linux 上的图一个像素都没变，Windows 上从此和 Linux 相同 |
| 33 | GUI/xephem/skyhist.cpp del_i | 星图历史里删一条时，把后面的条目往前挪用的是 memcpy，来源和目标重叠，C 标准不允许；C 库换个写法，剩下的条目就可能乱。翻译历史窗口时发现（57） | 换成 memmove |
| 34 | GUI/xephem/skyhist.cpp loadhist | 历史文件在一条的中间断掉时，报错窗口显示的是没有写过的栈上缓冲区（一串乱字符，也可能读出界）；文件是空的时，拿没读到的那一行去找 Version。翻译历史窗口时发现（57） | 一开始就把提示写成“File ends too soon.”，行缓冲区先清空 |
| 35 | GUI/xephem/hznmenu.cpp hzn_save_cb | 存地平线文件打不开时（目录只读、名字里有不存在的目录），出错的话拼好了却没有显示，看上去像存好了。翻译地平线窗口时发现（57） | 用 xe_msg 显示出来 |
| 36 | GUI/xephem/skyeyep.cpp se_calc1_cb | 目镜窗口的视场计算器，焦平面大小填英寸时乘 25.4e6 换成微米，应当是 25.4e3，算出的角度大了一千倍（毫米和微米没有错）。翻译目镜窗口时发现（57） | 25.4e3 |
| 37 | GUI/xephem/skyviewmenu3.cpp sv_da_exp_cb | 没有任何历史文件时，星图第一次显示就把当前设置记成第一条历史，可那时还不知道画布多大，宽和高记成 0；之后选这一条，窗口被改成 0 大小，接着除以 0。原版自带一份历史文件，所以平常碰不到。翻译历史窗口时发现（57） | 等画布大小定了再记 |
| 38 | GUI/xephem/plotmenu.cpp、listmenu.cpp 存配置 | 画图和列表工具的配置文件是 XML，标题、标签、字段名却原样写进去：标题里有 `&`、`<`，标签里有单引号，存下的文件自己就读不回来。翻译这两个窗口时发现（63） | 用 entityXML 转义（和求解器窗口一样） |
| 39 | GUI/xephem/plotmenu.cpp 读配置 | 读画图配置时不管里面有几对字段，超过 40 对就写到 pltlines 数组外面。翻译画图窗口时发现（63） | 只读前 40 对 |
| 40 | GUI/xephem/datamenu.cpp dm_list_get | 数据表一个收藏都没有时选 List 或 Print，去读不存在的第一行，直接崩。翻译数据表时发现（63） | 没有行就只按标题算列宽 |
| 41 | GUI/xephem/dbmenu.cpp db_showhdr | 看星表文件头时打开的文件从来不关，看多了文件句柄用光。翻译星表窗口时发现（64） | 移到 data/objinfo.cpp oi_cathdr，读完就关 |
| 42 | GUI/xephem/webdbmenu.cpp getURL | ① 网址太长时写穿 512 字节的请求缓冲区；② 本地文件建不了时直接返回，Stop 小窗口一直留着；③ 请求写的是 HTTP/1.1，服务器分块发时块长度那行混进内容，把一行天体切成两半。翻译下载窗口时发现（64） | 移到 data/webdb.cpp：请求不限长，每条路都收掉小窗口，改用 HTTP/1.0 |
| 43 | data/net.cpp httpsGET | 连 https 时没告诉服务器要找哪个域名（SNI）。一个地址上放很多网站的服务器（现在很普遍）会拒绝连接或者给错证书：试了 pypi.org、registry.npmjs.org、static.rust-lang.org，63 都连不上。加小行星下载时发现（64） | SSL_set_tlsext_host_name；三个都是 200 |
| 44 | GUI/xephem/objmenu.cpp obj_srch_cb | 查找框里填的字超过一个天体名字的长度时，抄进固定长度的缓冲区写穿；名字总数不满 20 个时，找到后算出的滚动位置是负数。翻译查找窗口时发现（64） | 上次找的字用 std::string 存；位置不小于 0 |
| 45 | GUI/xephem/objmenu.cpp | 查找窗口正显示一个天体时，把它所在的星表删掉，窗口还拿着已经释放的那个天体，再按 Sky Point 或 Save as Favorite 就读到乱七八糟的内存，常常直接崩。翻译查找窗口时发现（64） | 删星表后清掉当前天体，按钮提示“No current object” |
| 46 | GUI/xephem/gallerymenu.cpp fillReport | 图库说明的第一个字符是换行时，去读它前面一个字节（不属于这段文字）。翻译图库时发现（64） | 第一个字符不看前面 |
| 47 | GUI/xephem/favmenu.cpp 存收藏 | 收藏文件是 XML，天体名字原样写进去：名字里有 `&` 或 `<` 时，存下的文件自己读不回来。翻译收藏窗口时发现（64） | 用 entityXML 转义 |
| 48 | GUI/xephem/mainmenu.cpp ext_ok_cb | File > External file：程序启动后还没连续走过就用它，算进度时除以 0（总步数还是 0），直接崩。在 Wine 里试外部文件时发现（64），原版同样 | 开始时把总步数也设好 |
| 49 | GUI/xephem/objmenu.cpp 椭圆轨道天体的信息 | “Size @ 1AU”一行印的是轨道半长径 e_a，不是大小 e_size。翻译查找窗口时发现（64） | e_size |
| 50 | GUI/xephem/imregmenu.cpp、skyfits.cpp 的 Help 按钮 | 要打开说明书的 “Registration” 和 “Sky FITS” 两节，说明书里它们叫 imreg 和 Sky_FITS，浏览器只停在开头。翻译帮助时逐个核对标签发现（66）。另外 AAVSO 窗口的 “AAVSO” 说明书里根本没有这一节，没法改 | 改成说明书里的名字 |
| 51 | GUI/xephem/earthmenu2.cpp e_ed_rate（67 起在 data/earthview.cpp ev_edist_rate） | 地球视图算目标距离变化率时，把目标天体推到半小时以后再算一次，算完却没推回来，还标着“已是当前”：之后 Objects 窗口和打印里太阳的高度、方位都是半小时以后的（图上的位置不受影响）。核对打印时发现（67） | 在一份拷贝上算 |
| 52 | GUI/xephem/skylist.cpp、obslog.cpp 列表存盘 | 存的文件打不开时（目录只读、目录不存在）报完错接着往空指针写，直接崩。翻译这两个窗口时发现（67） | 报错后不再写 |
| 53 | data/homeio.cpp fopendq（只在 Windows 上，这边移植时带进来的） | `C:\...` 和 `\\服务器` 这样的完整名字被当成相对 ~/.xephem 的名字，前面又拼一段目录，存不进去（67） | 认作完整名字 |
| 54 | GUI/xephem/obslog.cpp | 观测日志的 Constel（星座）一栏填的是观测地点的名字；没选地点时直接崩。翻译观测日志时发现（67） | 填星座名 |
| 55 | GUI/xephem/obslog.cpp 存日志 | 日志是 XML，备注和各栏原样写进去：里面有 `&` 或 `<`，整本日志从此读不回来（早先记的也列不出来）。文件缺结尾标记时，打开的文件也没关。翻译观测日志时发现（67） | 用 entityXML 转义；每条路都关文件 |
| 56 | GUI/xephem/earthmenu3.cpp e_getwxgif | 气象图下载下来放在 200000 字节的缓冲区，图再大就写穿；服务器回的不是 GIF 时什么都不说。翻译气象图时发现（67） | 移到 data/wxmap.cpp：长度不限，不是 GIF 就报错 |
| 57 | GUI/xephem/earthmenu2.cpp e_proj_cb | 选 Weather map 之后，菜单里 Cyl image、Sph image 原来选中的那个还亮着，看上去选了两个。翻译气象图时发现（67） | 一起关掉 |
| 58 | GUI/xephem/annotmenu.cpp 存和读 | 注释文件是 XML，文字原样写进去：有 `&` 或 `<` 的整个文件读不回来；藏起来的注释读回来全显示了；窗口名、文件名写进定长数组不查长度。没存成也说存好了。翻译注释窗口时发现（68） | 移到 data/annot.cpp：转义、记住藏没藏、长度不限；真写完才说 saved |
| 59 | GUI/xephem/moviemenu.cpp 删帧 | 影片删掉一帧后，帧号滑块的最大值还能拖到最后一帧后面，一拖程序就 abort。翻译影片窗口时发现（68） | 最大值跟着帧数减 |
| 60 | GUI/xephem/scope.cpp | **Telescope GoTo 点太阳、月亮、行星、彗星等，发给望远镜的 RA/Dec 是乱的**：f_RA、f_dec 只有恒星类天体才有，别的天体在同一块内存里是别的东西。实测土星在 0h32m +0°45′，原版发的是 11.39h +13.5°。Equinox 设成 EOD 时，恒星也没做岁差。另外：发 RA/Dec 失败时关掉的是 EDB 那个开关；POSIX 时间在一天最后半秒会写成 24 点、日期不变；GoTo History 用的是当时的高度，早落山了也照发；端口输入框的提示写到主机框上；设备、属性名超过 63 个字符写穿数组；EDB 那条路漏内存。翻译望远镜设置时发现（68） | 移到 data/telescope.cpp：不是恒星类或 Equinox 是 EOD 时，按望远镜要的坐标重新算一遍位置；其余逐条改正。tests/indiprops_test.cpp 有用例 |
| 61 | GUI/xephem/skyfifos.cpp | 关进来的管道时，把 XtInputId 当成文件号去 close：管道漏着，还可能关掉别的文件；一次读满 64 字节时在数组外写一个 0；INDI 的 GoTo 开着时，xephem_loc_fifo 从来不会打开，天体就发不到管道。翻译管道时发现（68） | 关对的那个；数组多一格；两边都查 |
| 62 | GUI/xephem/indimenu.cpp | 服务器给的名字、消息用 sprintf 写进定长数组（消息 1024、错误 1024），长了写穿；数字的显示格式是服务器给的，直接当 printf 格式用（`%s`、`%n`、`%999f` 都照做），`%f` 显示 1e300 也写穿 64 字节的数组；发回去的文字没转义，有 `&` 或 `<` 服务器就读不懂。翻译 INDI 面板时发现（68） | 移到 data/indiprops.cpp：std::string，格式只认一个浮点数的，发出去的都转义 |
| 63 | GUI/xephem/indimenu.cpp 图像 | Auto display 和 Auto save 都开着时，关掉一个，另一个也收不到图了；自动存盘打不开文件时，关掉的是 Auto display；收到坏的 base64 后同一块内存释放两次；服务器给只写的 BLOB 发图时读空指针；断线时图像的内存不释放。翻译 INDI 面板时发现（68） | 两个都关才停；关对的那个；其余逐条改正 |
| 64 | data/skyfilter.cpp（原来在 GUI/xephem/skyfiltmenu.cpp）、skyip.cpp、libip/fsmatch.cpp | 自动星等表（XEphem.AutoMag）里两行视场一样、星图配准时两颗场星一样亮或两对顶点得票一样多，谁排在前面看 C 库的 qsort：glibc 保持原来的次序，MSVC 的不保持，于是同样的设置在 Windows 上可能用了另一行星等上限，或拿另一组星去配准。默认的 AutoMag 表没有一样的行，所以平常看不出来。用微软编译器编出来跑 ctest 时发现（71） | 改用 std::stable_sort，次序和 glibc 相同，Linux 上结果不变 |
| 65 | data/mainview.cpp mv_setsite_tz、data/tzposix.cpp（只在 Windows 上） | 站点没写时区规则时，XEphem 执行 `TZ=`。Linux 的 C 库把空的 TZ 当作 UTC，Windows 却把它当成“删掉 TZ”，于是用了电脑自己的时区：在美国东部的电脑上，这样的站点快慢差 5 小时。自带的站点都写了规则，自己加的才会碰到。Forrest 在真 Windows 上跑 71 的 ctest 时发现（72） | Windows 上改成 `TZ=:`，tz_posix() 认作 UTC，名字为空，和 Linux 相同 |
| 66 | GUI/xephem/xephem.cpp addOurDBs | TELHOME 拼进 256 字节的数组，没有查长度，文件夹名字很长时写过头。现在是 4128 字节，用 snprintf。读代码发现的，没有写复现用例 |

1 到 9 中，7、8 是 UBSan 运行时报出来的；其余由编译器警告或读代码发现，没有逐条写复现用例（1 有测试）。
