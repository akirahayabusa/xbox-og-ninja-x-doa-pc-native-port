初代 Xbox《忍者龙剑传》《死或生》《天诛》三个系列共七作的非官方 Windows 原生移植，一个启动器、一个包。**1.1.1**。

## 1.1.1：修好天诛 参开机崩溃，启动器安装页列表修正

从 1.1.0 升级：解压覆盖原文件夹即可。存档、设置、缓存都不受影响。

### 修复

- **天诛 参开机偶尔崩溃**（玩家反馈，1.1.0）：游戏在一个对象还没构造完时就开了它的线程。在真 Xbox 上，同优先级的新线程要等创建它的线程
  停下来等待才会开始跑，那时对象已经构造好了；在 Windows 上新线程可能抢先跑，于是崩溃。现在照真机的规则：新的游戏线程先等着，
  创建它的线程第一次等待时才放行（另有 20 毫秒兜底，防止一直等下去）。这是七作共用的代码：
  - 把崩溃窗口人为放大到必现的测试里：旧做法 20 次全崩，新做法 20 次 0 崩。
  - 查了七个游戏的代码，只有天诛有「对象没构造完就开线程」这种写法；其他六作行为不变，只是线程开始的时机更像真机。
  - 开机速度不变（七作第一帧出现的时间新旧相差在几十毫秒的浮动以内），新线程最多被延后约 34 毫秒，只发生在开机时。
- **启动器「安装」页的游戏列表**：加了天诛（第七作）以后，最后一行画到了框外。现在框的高度跟着行数走。

### 每项修正都可以切回原样

如果新做法在你的电脑上反而出问题，可以切回，并请带上日志反馈：

| 修正 | 切回原样 |
|---|---|
| 新线程等创建者第一次等待才开始跑（1.1.1） | 命令行 `--no-creator-first`（回到 1.1.0） |
| 新线程登记后才开始跑（1.1.0） | 命令行 `--thread-resume-first`（回到 1.0.x，优先于上一项） |
| 绑着的资源照原版计数、贴图放在正确位置 | 命令行 `--no-device-hold` |
| 放大缩小复制画面改用绘制 | 按键文件 `cfg:drawcopy:0` |
| 离线时网卡拔网线 | 命令行 `--offline-net-stub` |
| 多重采样画面的复制按采样数算 | 按键文件 `cfg:mscopy:0` |
| 回调线程有线程局部存储 | 命令行 `--no-callback-tls` |

### 测试

- **打包检查全部通过**：忍者龙剑传每个版本、两个联网更新、附带小游戏、两个下载器都开机跑过，45 项都没有错误；死或生八项（含 DOA3 四个区域）都没有错误；启动器七作中英文 252 张截图（每页的顶部和底部，底部是这次新加的检查，就是它能抓到安装页列表那种画到框外的问题）、每个点击区域都有动作；Windows Defender 扫描 9 个程序都没有威胁。
- **和 1.1.0 的发布包比**：同样 39 个文件，没有多也没有少；改了的只有 8 个程序、运行库 `hayabusa.dll`、`README.md` 和 `LICENSE.txt`（后者内容不变，只是换行符和源码仓库一致）。
- **画面和声音**：七个游戏新旧做法逐像素对比，五作完全相同；死或生 2 和沙滩排球的差别在同一做法两次运行之间的正常浮动以内。声音完全相同。
- **三种线程顺序**（默认、`--no-creator-first`、`--thread-resume-first`）都测过；天诛日、美、欧版开机进游戏正常。
- **集显性能（Intel Iris Xe，1.1.1 对 1.1.0 发布包）**，平均 / 最慢 1% 帧时间（毫秒）：各 2 局，每局空着色器缓存。
  黑之章 4.45 / 16.83 对 4.45 / 16.87；2004 2.34 / 3.58 对 2.27 / 3.46；死或生 1 3.9 / 19.8 对 3.9 / 19.7；
  死或生 2 4.7 / 18.2 对 4.8 / 19.4；死或生 3 4.5 / 20.2 对 4.3 / 20.1；沙滩排球 4.2 / 20.4 对 4.1 / 20.2。差别都在局间浮动以内（这次只改了线程开始的时机，没有每帧执行的代码）。

### 还没做到的

和 1.1.0 相同：

- 天诛：日版、欧版联网没测；没有着色器预热数据；启动器里没有主视觉图。
- 迁移时合并两台主机的账号；启动时自动发现旧文件夹。
- 死或生 3 美版和日版、亚洲版的存档互不相认（真 Xbox 上换盘也一样），换版本之前先在「存档」页备份；欧版不受影响。
- 死或生 2 终极版的 `system.dat` 不重签。

遇到问题请带上 `logs` 文件夹反馈。

## 发布包

| 文件 | 大小 | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.1.1-win32.zip` | 6,141,630 字节 | `986fb774994001b08b245568a9e9b79310d753c88804b5ead1c2c3d2f6cf6e38` |
| `xbox-og-ninja-x-doa-pc-launcher-1.1.1-win32-symbols.zip`（调试符号，只用来看崩溃报告，玩家不需要） | 31,532,094 字节 | `563b7e4345b12f418a6fd311bf8c625e0e63266cf65046603e07e7d57f04116a` |

解压后运行 `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`。不含任何游戏数据。

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

An unofficial native Windows port of seven original-Xbox games of three series, Ninja Gaiden, Dead or Alive and Tenchu:
one launcher, one package. **1.1.1**.

## 1.1.1: Tenchu: Return from Darkness start-up crash fixed; the Install page's list

From 1.1.0: unzip over the old folder. Saves, settings and caches are not affected.

### Fixes

- **Tenchu: Return from Darkness sometimes crashed at start** (a player's report, 1.1.0): the game starts an object's thread
  before the object is fully built. On a real Xbox a new thread of the same priority only runs once its creator waits, and by
  then the object is ready; on Windows the new thread could run first and crash. New game threads now follow the console:
  they wait until their creator first waits (with a 20 ms fallback so that none waits forever). This code is shared by all
  seven games:
  - In a test that widens the crash window until it always crashes: the old way crashed 20 times out of 20, the new way 0.
  - Of the seven games' code, only Tenchu starts a thread before its object is built; the other six behave the same, their
    threads just start at the console's moment.
  - Start-up is as fast as before (each game's first frame within the run-to-run noise of a few tens of ms); a new thread is
    held back for at most about 34 ms, and only during start-up.
- **The Install page's games list**: with Tenchu, the seventh game, its last row was drawn below the card. The card now grows
  with its rows.

### Every fix can be switched back

If a change causes trouble on your PC, switch it back and please send the logs:

| Fix | Switch back |
|---|---|
| New threads start when their creator first waits (1.1.1) | command line `--no-creator-first` (as 1.1.0) |
| New threads start after they are registered (1.1.0) | command line `--thread-resume-first` (as 1.0.x; over the line above) |
| Bound resources counted as the original does, textures in the right place | command line `--no-device-hold` |
| Scaled screen copies drawn | key file `cfg:drawcopy:0` |
| Offline: the network cable is out | command line `--offline-net-stub` |
| Multisampled copies sized by the sample count | key file `cfg:mscopy:0` |
| Callback threads have thread-local storage | command line `--no-callback-tls` |

### Tests

- **All package checks passed**: every Ninja Gaiden build, both online updates, the bundled mini-games and both downloaders boot, 45 runs with no faults; Dead or Alive's eight (Dead or Alive 3 in four regions) with no faults; the launcher's 252 pictures of the seven games in both languages (each page at its top and, new, at its end: the check that catches a list drawn outside its card, as the Install page's was), every click area with an action; Windows Defender finds the 9 programs clean.
- **Compared with the 1.1.0 package**: the same 39 files, none added or missing; changed are only the 8 programs, the runtime `hayabusa.dll`, `README.md` and `LICENSE.txt` (its text unchanged: line endings as in the source repository).
- **Pictures and sound**: the seven games compared pixel by pixel, old way against new: five identical; Dead or Alive 2 and Xtreme Beach Volleyball within the difference between two runs of the same build. Sound identical.
- **All three thread orders** (default, `--no-creator-first`, `--thread-resume-first`) tested; Tenchu's Japanese, US and
  European discs start and play.
- **iGPU performance (Intel Iris Xe, 1.1.1 against the 1.1.0 package)**, mean / slowest 1 % frame time (ms): 2 runs each, each with an empty shader cache.
  Black 4.45 / 16.83 against 4.45 / 16.87; 2004 2.34 / 3.58 against 2.27 / 3.46; Dead or Alive 1 3.9 / 19.8 against 3.9 / 19.7;
  Dead or Alive 2 4.7 / 18.2 against 4.8 / 19.4; Dead or Alive 3 4.5 / 20.2 against 4.3 / 20.1; Xtreme Beach Volleyball 4.2 / 20.4 against
  4.1 / 20.2. All within the run-to-run noise (this release only changes when a thread starts; no per-frame code).

### Not done yet

As in 1.1.0:

- Tenchu: online play on the Japanese and European discs not tested; no shader seed; no key art in the launcher.
- Merging two consoles' accounts when moving in; finding old folders at start.
- Dead or Alive 3's US build and its Japanese and Asian builds do not take each other's saves (the same on an Xbox when
  changing discs): back the saves up on the Saves page before changing. The European build is not affected.
- Dead or Alive 2 Ultimate's `system.dat` is not re-signed.

Please send the `logs` folder with any report.

## Package

| File | Size | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.1.1-win32.zip` | 6,141,630 bytes | `986fb774994001b08b245568a9e9b79310d753c88804b5ead1c2c3d2f6cf6e38` |
| `xbox-og-ninja-x-doa-pc-launcher-1.1.1-win32-symbols.zip` (debug symbols, only to read crash reports; players don't need it) | 31,532,094 bytes | `563b7e4345b12f418a6fd311bf8c625e0e63266cf65046603e07e7d57f04116a` |

Unzip and run `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`. No game data is included.

Author: bilibili 哈雅布撒 (QQ: 2682557218)
