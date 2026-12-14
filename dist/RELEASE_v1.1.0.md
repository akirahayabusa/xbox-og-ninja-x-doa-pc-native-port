初代 Xbox《忍者龙剑传》《死或生》《天诛》三个系列共七作的非官方 Windows 原生移植，一个启动器、一个包。**1.1.0**。

## 1.1.0：新增第三个系列《天诛 参》，修了一批问题

从 1.0.x 升级：解压覆盖原文件夹即可。天诛要在启动器「安装」页从你自己的光盘镜像或文件夹安装。

### 新游戏：天诛 参（Tenchu: Return from Darkness）

- 启动器顶上的系列开关多了「天诛」一格。支持日版、美版、欧版（英、法）光盘。
- 只有 4:3 画面，一个手柄口（所有手柄都是一号玩家），和原版一样。
- 联网（Insignia）在美版上测过：登录、排行榜正常，联网玩 10 分钟以上不崩。日版、欧版联网还没测。
- 程序图标是我们自己画的「天诛」（不含游戏美术）；启动器里还没有它的主视觉图，先用金色斜条和系列名代替。
- 还没有着色器预热数据：第一次进各个场景可能卡一下，之后就不会。日志在 `logs\tenchu3.log`。

### 修复：玩家会遇到的

- **忍龙黑、忍龙 2004 的贴图泄漏**：加载器把贴图写进了显卡设备的调色板位置，游戏清空调色板时会把那张贴图的计数改坏，
  它从此永远不释放（实测 300 秒：黑之章 10 张、2004 4 张）。现在贴图放在正确的位置，绑着的资源照原版的规则计数，
  游戏释放时如果还绑着，就等解绑后再释放。画面逐像素不变，性能不变。
- **NVIDIA 显卡按 Alt+Enter 切换窗口 / 无边框 / 全屏时显卡驱动崩溃**：游戏里放大或缩小复制画面之后再切换模式，NVIDIA 驱动会崩。
  现在这类复制改用绘制完成。在天诛上发现并证实（改前 9 次全崩，改后 9 次共 36 次切换 0 崩溃）；原因在所有游戏共用的代码里。
- **死或生 1、2 终极版互相切换**：在一作里选另一作，现在启动那一作自己的程序、用它自己的设置。1.0.x 有时会用错程序。
- **死或生的缓存分区按光盘分开**，不论从哪里启动。升级后第一次启动死或生，会把缓存重新复制一次，之后不再复制。
- **改过存档位置的玩家**：从一作切到另一作后，存档仍在启动器设的位置。以前切换后会回到默认位置。
- **离线时更像真机**：不联网时，网卡相当于拔了网线。游戏进联网菜单，会像真机一样提示「检查网线」或「没有账号」，然后能退回来。
  以前直接报「没有网络」，有的游戏会因此卡住。

### 更接近真机、更稳定（多数玩家察觉不到）

- **新线程的启动顺序**和真机单核一致：创建它的线程登记完，新线程才开始跑（修了一个约 86 次启动崩 1 次的竞争）。
- **十几个原本「第一次调用就停下」的库函数**照原版实现：忍龙黑部分版本改视频设置时的显卡重置、Xbox Live 仪表盘的音效加载、
  记忆卡、声音流、几种绘制和画面复制。以前万一走到，游戏会停下。
- **系统错误码**照 Xbox 内核自己的对照表（从零售内核 5838、4627 反汇编核对），不再借用 Windows 的；Wine / Steam Deck 下也和 Windows 一样。
- **万一走到仍保留停下的函数**，日志会写明它为什么保留、证据在文档哪一节，报告问题时把日志发来即可。
- **构建时检查**：游戏能调用到的库函数一旦出现没实现的，构建直接失败，不会漏进发布包。

### 画面与性能

- NVIDIA 显卡上，死或生 2 菜单有一处画面以前错开一个像素，现在对齐了。Intel 显卡上一直是对的。
- 其他画面和 1.0.1 逐像素相同，性能相同（见下面的测试）。

### 每项修正都可以切回原样

如果某项修正在你的电脑上反而出问题，可以单独切回 1.0.1 的做法，并请带上日志反馈：

| 修正 | 切回原样 |
|---|---|
| 绑着的资源照原版计数、贴图放在正确位置 | 命令行 `--no-device-hold` |
| 放大缩小复制画面改用绘制 | 按键文件 `cfg:drawcopy:0` |
| 离线时网卡拔网线 | 命令行 `--offline-net-stub` |
| 新线程登记后才开始跑 | 命令行 `--thread-resume-first` |
| 多重采样画面的复制按采样数算 | 按键文件 `cfg:mscopy:0` |
| 回调线程有线程局部存储 | 命令行 `--no-callback-tls` |

### 测试

- **打包检查全部通过**：忍者龙剑传每个版本、两个联网更新、附带小游戏、两个下载器都开机跑过，44 项都没有错误；死或生八项（含 DOA3 四个区域）都没有错误；
  启动器七作中英文 126 张截图、每个点击区域都有动作；Windows Defender 扫描 9 个程序都没有威胁。
- **和 1.0.1 的发布包比**：多了 `Tenchu Return from Darkness.exe`，没有少任何文件，没有多出设置、缓存、日志或测试文件。
- **画面**：7 个游戏新旧做法逐像素对比，除上面写的死或生 2 那一处外完全相同。
- **天诛**：日、美、欧（英、法）各版从开机进到第一关；美版联网 10 分钟以上；NVIDIA 显卡 Alt+Enter 切换 36 次 0 崩溃。
- **启动器**：七作中英文共 1200 多次点击，和 1.0.1 相比只有新加的天诛那一格和相关列表不同。
- **集显性能（Intel Iris Xe，1.1.0 对 1.0.1 发布包，各 2 局，每局空着色器缓存）**，平均 / 最慢 1% 帧时间（毫秒）：
  黑之章 4.41 / 16.89 对 4.45 / 17.15；2004 2.33 / 4.31 对 2.33 / 4.67；死或生 1 4.0 / 20.0 对 4.0 / 19.9；
  死或生 2 4.8 / 19.2 对 4.6 / 19.2；死或生 3 4.3 / 20.3 对 4.4 / 20.4；沙滩排球 4.2 / 20.5 对 4.1 / 20.3。差别都在局间浮动以内。

### 还没做到的

- 天诛：日版、欧版联网没测；没有着色器预热数据；启动器里没有主视觉图。
- 迁移时合并两台主机的账号；启动时自动发现旧文件夹。
- 死或生 3 美版和日版、亚洲版的存档互不相认（真 Xbox 上换盘也一样），换版本之前先在「存档」页备份；欧版不受影响。
- 死或生 2 终极版的 `system.dat` 不重签。

遇到问题请带上 `logs` 文件夹反馈。

## 发布包

| 文件 | 大小 | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.1.0-win32.zip` | 6,143,758 字节 | `fa7902f1e33c90ee613b707e82523980ae5ce58a5f6b45949519fe068b27b30a` |
| `xbox-og-ninja-x-doa-pc-launcher-1.1.0-win32-symbols.zip`（调试符号，只用来看崩溃报告，玩家不需要） | 34,934,081 字节 | `1c55d536e6a98a3899d6550adef2828de39c6856e4603118d7236ce4a6b2785e` |

解压后运行 `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`。不含任何游戏数据。

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

An unofficial native Windows port of seven original-Xbox games of three series, Ninja Gaiden, Dead or Alive and Tenchu:
one launcher, one package. **1.1.0**.

## 1.1.0: a third series, Tenchu: Return from Darkness, and a set of fixes

From 1.0.x: unzip over the old folder. Tenchu is installed on the launcher's Install page from your own disc image or folder.

### New game: Tenchu: Return from Darkness

- The series switch at the top of the launcher has a third cell, "Tenchu". The Japanese, US and European (English, French)
  discs.
- 4:3 only and one pad port (every pad is player 1), as the original.
- Online (Insignia) tested on the US disc: sign-in and leaderboards work, over 10 minutes of online play without a crash.
  The Japanese and European discs' online play is not tested yet.
- Its program icon is drawn by us ("天诛", no game art); the launcher has no key art for it yet and shows gold stripes and
  the series' name instead.
- No shader seed yet: the first visit to each place may hitch once, not after. Its log is `logs\tenchu3.log`.

### Fixes players can run into

- **Texture leak in Ninja Gaiden Black and 2004**: the loader put textures in the device's palette slots, and the game's
  "clear palette" took a texture's count below zero, so it was never freed (300 s measured: 10 textures in Black, 4 in
  2004). Textures are now in their own slots and what is bound is counted as the original library counts it: a texture
  the game releases while it is still bound is freed when it is unbound. Every picture is the same to the pixel;
  performance unchanged.
- **NVIDIA driver crash on Alt+Enter** (window / borderless / fullscreen) after a game copied its picture at another size:
  such copies are now made by a draw. Found and proven on Tenchu (before: 9 of 9 runs crashed; after: 36 switches in 9
  runs, none); the cause was in code every game shares.
- **Dead or Alive Ultimate 1 and 2, switching from one to the other**: the other game now starts in its own program with its
  own settings. 1.0.x could start it in the wrong one.
- **Dead or Alive's cache partitions are per disc again**, however the game is started. The first start after the update
  copies the cache once.
- **A saves folder set in the launcher** is kept when one game starts the other. It used to fall back to the default.
- **Offline is now like a console with the cable out**: a game's online menu says "check cables" or "no accounts" as on the
  console, and you can back out. Before, the network simply failed to start, and a game could hang on it.

### Closer to the console, more robust (most players will not notice)

- **New threads start in the console's order**: after their creator has registered them (a race that crashed about 1
  start in 86).
- **About a dozen library functions that used to stop the game on their first call** now work as the originals: the
  device reset when Ninja Gaiden Black's video settings change (some builds), the Xbox Live dashboard's sound effects,
  memory units, sound streams, some draw and copy calls.
- **System error codes** follow the Xbox kernel's own table (checked against the retail kernels 5838 and 4627), not
  Windows'; Wine / Steam Deck now give the same as Windows.
- **If a game ever reaches a function still kept as a stop**, the log says why it was kept and where the evidence is.
  Send the log with your report.
- **A build check**: a library function the games can reach that is not implemented fails the build.

### Picture and performance

- On NVIDIA, one picture in Dead or Alive 2's menus was one pixel off; it is aligned now (Intel was always right).
- Everything else is the same as 1.0.1 to the pixel, and runs the same (see the tests below).

### Every fix can be switched back

If a fix causes trouble on your PC, it can be switched back to 1.0.1's way on its own; please send the logs too:

| Fix | Switch back |
|---|---|
| What is bound counted as the library does, textures in their own slots | `--no-device-hold` |
| Picture copies at another size by a draw | press file `cfg:drawcopy:0` |
| Offline: the network cable out | `--offline-net-stub` |
| New threads start after they are registered | `--thread-resume-first` |
| Multisampled picture copies counted in samples | press file `cfg:mscopy:0` |
| Loader threads calling the game get thread-local storage | `--no-callback-tls` |

### Tests

- **Package checks all passed**: every Ninja Gaiden build, both online updates, the bundled games and both downloaders
  started, 44 runs with no errors; Dead or Alive's eight runs (Dead or Alive 3's four regions among them) had none; 126
  launcher pictures (seven games, Chinese and English), every click area with an action; Windows Defender found the 9
  programs clean.
- **Compared with 1.0.1's package**: `Tenchu Return from Darkness.exe` added, no file missing, no settings, cache, log or
  test files added.
- **Pictures**: all 7 games compared per pixel with and without the changes: the same apart from Dead or Alive 2's one
  picture above.
- **Tenchu**: the Japanese, US and European (English, French) discs from power-on into the first level; over 10 minutes online on the US
  disc; 36 Alt+Enter switches on NVIDIA without a crash.
- **Launcher**: over 1200 clicks over the seven games in both languages: the same as 1.0.1 apart from Tenchu's new cell
  and lists.
- **Integrated GPU (Intel Iris Xe), 1.1.0 against 1.0.1's package, 2 runs each from an empty shader cache**, mean / slowest
  1% frame time (ms): Black 4.41 / 16.89 vs 4.45 / 17.15; 2004 2.33 / 4.31 vs 2.33 / 4.67; Dead or Alive 1 4.0 / 20.0 vs
  4.0 / 19.9; Dead or Alive 2 4.8 / 19.2 vs 4.6 / 19.2; Dead or Alive 3 4.3 / 20.3 vs 4.4 / 20.4; Xtreme 4.2 / 20.5 vs
  4.1 / 20.3. The differences are within run-to-run spread.

### Not done yet

- Tenchu: online play on the Japanese and European discs not tested; no shader seed; no key art in the launcher.
- Merging two consoles' accounts when moving in; finding old folders at start.
- Dead or Alive 3's US build and its Japanese and Asian builds do not take each other's saves (the same on an Xbox when
  changing discs): back the saves up on the Saves page before changing. The European build is not affected.
- Dead or Alive 2 Ultimate's `system.dat` is not re-signed.

Please send the `logs` folder with any report.

## Package

| File | Size | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.1.0-win32.zip` | 6,143,758 bytes | `fa7902f1e33c90ee613b707e82523980ae5ce58a5f6b45949519fe068b27b30a` |
| `xbox-og-ninja-x-doa-pc-launcher-1.1.0-win32-symbols.zip` (debug symbols, only to read crash reports; players don't need it) | 34,934,081 bytes | `1c55d536e6a98a3899d6550adef2828de39c6856e4603118d7236ce4a6b2785e` |

Unzip and run `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`. No game data is included.

Author: bilibili 哈雅布撒 (QQ: 2682557218)
