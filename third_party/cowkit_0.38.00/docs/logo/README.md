# CowKit（猫包）logo

设计：2026-11-27，© 2026 Forrest Cowcat。一只手提着黑色软猫包，拉链没拉严，奶牛猫探出头。

| 文件 | 是什么 | 用在哪 |
|---|---|---|
| `svg/cowkit_mark.svg` | 图形，透明底，400 × 400 | 深色、浅色底都行 |
| `svg/cowkit_icon.svg` | 方形图标，圆角米色底，512 × 512 | 程序图标、头像 |
| `svg/cowkit_logo.svg` | 横版（图形 + CowKit + 猫包），米色底，960 × 480 | README 开头 |
| `svg/cowkit_logo_transparent.svg` | 横版，透明底 | 只用在浅色底上（字是黑的） |
| `png/` | 上面四个导出的 PNG：图标 16–1024，图形 256–1024，横版 960、1920 宽 | |
| `cowkit.ico` | Windows 图标，16、24、32、48、64、128、256 七种大小 | `.rc` 文件 |
| `source/` | 设计画布的源文件（.dc.html，不是普通网页，要在画布里打开） | 改设计时用 |

- 字已经转成轮廓，不用装字体（CowKit 是 Space Grotesk Bold，中文和小字是思源黑体 / Noto Sans，都是 OFL 许可）。
- SVG 没有用 clip-path：Qt 的 QSvgRenderer 不认它。用 Qt 6.12 的 QSvgRenderer 画过，和原设计一样。
- 颜色：黑 #141414，米色底 #F6F3EC，眼睛 #C9D63C，鼻子 #F08F8C，手 #F0C8A6，小字 #5E5A52。

放进 CowKit 的话，建议整个放在 `docs/logo/`，主 README 开头加一行：

    ![CowKit](docs/logo/svg/cowkit_logo.svg)
