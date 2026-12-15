初代 Xbox《忍者龙剑传》《死或生》《天诛》三个系列共七作的非官方 Windows 原生移植，一个启动器、一个包。**1.2.1**。

## 1.2.1：沙滩排球的电台列出你的全部歌曲

从 1.2.0 或更早升级：解压覆盖原文件夹即可。存档、设置、已转换的音乐缓存都不受影响。

### 更正：电台不是最多 64 首

1.2.0 的说明和启动器都说沙滩排球的电台「最多 64 首」。这是我们查错了。有玩家放了 70 首，电台全部列出，我们回头查了游戏代码：

- 游戏开机时把全部歌曲数一遍，记下总数；64 只是它存放歌名的缓存大小。
- 电台按总数列出全部歌曲，缓存里没有的歌，游戏会当场去主机歌单里重新读。
- 真正的上限是主机歌单格式本身：最多 100 张专辑。存档里的主机音轨先占位，电脑上每个子文件夹算一张，超过 504 首的文件夹拆成几张。

实机验证：70 首全部列出，第 70 首能登记、能播放；在第 64 首前后来回滚动，歌名、顺序都对。

启动器随之改正：

- 「歌曲列表」不再把第 65 首以后标成灰色。只有超出 100 张专辑的部分变灰，注明「超出游戏歌单上限，电台不列」。
- 帮助文字和 README 的说法一并改正。

### 测试工具

- 自动测试里游戏卡住、超时退出时，现在能记下每个线程停在哪里（以前只记下一部分，而且记录本身可能卡住）。这只在测试用的
  `--timeout` 下运行，玩家玩游戏走不到这段代码。

### 每项修正都可以切回原样

本版没有新增需要切换的修正。下表与 1.2.0 相同：

| 修正 | 切回原样 |
|---|---|
| 打开文件时去掉原机不检查的属性位（1.2.0） | 命令行 `--no-file-attr-mask`，或运行中按键文件 `cfg:fileattrmask:0` |
| 不设音乐文件夹 | 「显示」页「自选音乐」的「清除」，再按「保存」（和 1.1.1 完全一样） |
| 新线程等创建者第一次等待才开始跑（1.1.1） | 命令行 `--no-creator-first` |
| 新线程登记后才开始跑（1.1.0） | 命令行 `--thread-resume-first`（优先于上一项） |
| 绑着的资源照原版计数、贴图放在正确位置 | 命令行 `--no-device-hold` |
| 放大缩小复制画面改用绘制 | 按键文件 `cfg:drawcopy:0` |
| 离线时网卡拔网线 | 命令行 `--offline-net-stub` |
| 多重采样画面的复制按采样数算 | 按键文件 `cfg:mscopy:0` |
| 回调线程有线程局部存储 | 命令行 `--no-callback-tls` |

### 测试

- **打包检查全部通过**：忍者龙剑传各版本连同附带小游戏开机 36 局，死或生 8 局（含 DOA3 四个区域），都没有错误；启动器七作中英文 252 张截图（每页的顶部和底部）、每个点击区域都有动作；Windows Defender 扫描 9 个程序都没有威胁。（1.1.1、1.2.0 的说明把这 44 局都算成了忍者龙剑传，实际是 36 + 8。）
- **和 1.2.0 的发布包比**：同样 39 个文件，没有多也没有少；改了的只有 7 个游戏程序（版本号）、启动器、运行库 `hayabusa.dll` 和两份死或生 README。
- **电台超过 64 首**：同一份带 70 首主机音轨的存档，走「继续存档 → 睡觉 → 第 2 天 → RADIO STATION」，在电台里滚到底，70 首全部列出；
  登记并播放第 70 首，日志显示它的 WMA 被打开，混音器一直在放；在第 64 首前后来回滚动 5 次，歌名、顺序都对。
- **启动器歌曲列表**：70 首主机音乐全部编号；105 个单曲专辑时前 100 张编号，后 5 张变灰并注明原因（中英文截图）。
- **超时记录线程**：沙滩排球 20 秒超时，10 个游戏线程全部记下（26 毫秒），以超时退出码正常结束。
- **没有做集显性能对比**：游戏运行时的代码与 1.2.0 相同（只改了一句日志文字和测试超时时才运行的代码）。

### 还没做到的

- 沙滩排球偶尔会冻住：画面停住，声音库（CRI 中间件）发现自己的缓冲区出错后停机，而这个线程优先级最高，把游戏挡住了。
  有玩家开机约 18 秒、菜单音效很密集时遇到过；自动测试大约 40 局出现一次。原因还没查清：我们怀疑的「锁被绕过」，
  经 30 局检测没有发生，所以本版没有放进相应的改动。遇到请带上 `logs` 反馈。
- 天诛：日版、欧版联网没测；没有着色器预热数据；启动器里没有主视觉图。
- 迁移时合并两台主机的账号；启动时自动发现旧文件夹。
- 死或生 3 美版和日版、亚洲版的存档互不相认（真 Xbox 上换盘也一样），换版本之前先在「存档」页备份；欧版不受影响。
- 死或生 2 终极版的 `system.dat` 不重签。

遇到问题请带上 `logs` 文件夹反馈。

## 发布包

| 文件 | 大小 | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.2.1-win32.zip` | 6,300,914 字节 | `2b2b90edc249556aa1e82b9e65f55448f065eb277a5e47b12b05d9eba45c236c` |
| `xbox-og-ninja-x-doa-pc-launcher-1.2.1-win32-symbols.zip`（调试符号，只用来看崩溃报告，玩家不需要） | 35,694,230 字节 | `1cf4376f18518800d83b4e56fc7483f96e2b1f47e773cddad2c34299ab893bf8` |

解压后运行 `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`。不含任何游戏数据。

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

An unofficial native Windows port of seven original-Xbox games of three series, Ninja Gaiden, Dead or Alive and Tenchu:
one launcher, one package. **1.2.1**.

## 1.2.1: Xtreme Beach Volleyball's radio lists all your songs

From 1.2.0 or earlier: unzip over the old folder. Saves, settings and the converted music cache are not affected.

### Correction: the radio is not limited to 64 songs

1.2.0's notes and launcher said Xtreme's radio keeps 64 songs. We had that wrong. A player put in 70 songs and the radio
listed them all, so we went back to the game's code:

- At its start the game counts every song and keeps the total; 64 is only the size of its cache of song names.
- The radio lists the total, and reads a song not in the cache from the console's soundtrack list there and then.
- The real limit is the console's soundtrack list itself: 100 albums at most. The console soundtracks in the saves come first, each folder
  on the PC is one album, and a folder of more than 504 songs becomes several.

Checked in the game: all 70 songs listed, the 70th registered and played; scrolling back and forth across the 64th, the names and order are right.

The launcher now says so too:

- The Song list no longer greys the songs after the 64th. Only what is past the 100 albums is greyed, marked "Past the game's list limit:
  not on the radio".
- Its help and the READMEs are corrected.

### Test tools

- When the automated tests stop a game that stood still, every thread's place is now logged (before, only some were, and the logging itself
  could hang). This runs only with the tests' `--timeout`; playing never reaches it.

### Every fix can be switched back

No new fix to switch in this release. The table is 1.2.0's:

| Fix | Switch back |
|---|---|
| File attributes without the bits the console never checks (1.2.0) | command line `--no-file-attr-mask`, or the key file's `cfg:fileattrmask:0` while running |
| A music folder | the "Your music" row's Clear, then Save (exactly as 1.1.1) |
| New threads start when their creator first waits (1.1.1) | command line `--no-creator-first` |
| New threads start after they are registered (1.1.0) | command line `--thread-resume-first` (over the line above) |
| Bound resources counted as the original does, textures in the right place | command line `--no-device-hold` |
| Scaled screen copies drawn | key file `cfg:drawcopy:0` |
| Offline: the network cable is out | command line `--offline-net-stub` |
| Multisampled copies sized by the sample count | key file `cfg:mscopy:0` |
| Callback threads have thread-local storage | command line `--no-callback-tls` |

### Tests

- **All package checks passed**: Ninja Gaiden's builds with their bundled mini-games boot in 36 runs, Dead or Alive's in 8 (Dead or Alive 3 in four regions), all with no faults; the launcher's 252 pictures of the seven games in both languages (each page at its top and its end), every click area with an action; Windows Defender finds the 9 programs clean. (1.1.1's and 1.2.0's notes counted all 44 runs as Ninja Gaiden's; they are 36 + 8.)
- **Compared with the 1.2.0 package**: the same 39 files, none added or missing; changed are only the 7 game programs (the version), the launcher, the runtime `hayabusa.dll` and the two Dead or Alive READMEs.
- **The radio past 64 songs**: the same saves with 70 console songs, through "continue → sleep → day 2 → RADIO STATION", scrolled to the end:
  all 70 listed; the 70th registered and played (the log shows its WMA opened, the mixer playing it); scrolled back and forth across the
  64th five times, names and order right.
- **The launcher's Song list**: 70 console songs all numbered; with 105 one-song albums the first 100 numbered, the last 5 greyed with the
  reason (pictures in both languages).
- **Threads logged at a timeout**: Xtreme with a 20 s timeout: all 10 game threads logged (26 ms), ending with the timeout's code.
- **No iGPU performance comparison**: the code the games run is 1.2.0's (only a log line's text changed, and code that runs only at a
  test's timeout).

### Not done yet

- Xtreme Beach Volleyball now and then stands still: the sound library (CRI middleware) finds its buffer out of step and stops on
  purpose, on a thread at the highest priority that keeps the game from running. A player met it about 18 s after starting, with menu
  sounds playing fast; the automated tests about once in 40 runs. The cause is not found yet: the "lock gone round" we suspected did not
  happen in 30 runs watched for it, so no change for it is in this release. Please send the `logs` folder if it happens.
- Tenchu: online play on the Japanese and European discs not tested; no shader seed; no key art in the launcher.
- Merging two consoles' accounts when moving in; finding old folders at start.
- Dead or Alive 3's US build and its Japanese and Asian builds do not take each other's saves (the same on an Xbox when
  changing discs): back the saves up on the Saves page before changing. The European build is not affected.
- Dead or Alive 2 Ultimate's `system.dat` is not re-signed.

Please send the `logs` folder with any report.

## Package

| File | Size | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.2.1-win32.zip` | 6,300,914 bytes | `2b2b90edc249556aa1e82b9e65f55448f065eb277a5e47b12b05d9eba45c236c` |
| `xbox-og-ninja-x-doa-pc-launcher-1.2.1-win32-symbols.zip` (debug symbols, only to read crash reports; players don't need it) | 35,694,230 bytes | `1cf4376f18518800d83b4e56fc7483f96e2b1f47e773cddad2c34299ab893bf8` |

Unzip and run `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`. No game data is included.

Author: bilibili 哈雅布撒 (QQ: 2682557218)
