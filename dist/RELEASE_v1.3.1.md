初代 Xbox《忍者龙剑传》《死或生》《天诛》三个系列共七作的非官方 Windows 原生移植，一个启动器、一个包。**1.3.1**。

## 1.3.1：修好灰屏和画面变形；沙滩排球开机的光盘错误；死或生 3 开机可能黑屏

从 1.3.0 或更早升级：解压覆盖原文件夹即可。存档、设置、已转换的音乐缓存都不受影响。

### 画面

- **死或生 2：歌剧院场景整个画面变灰、闪烁，吊桥场景画面变形**。这在部分集显上出现（报告的玩家用的是 Intel UHD 770）。原因是移植版自己画全屏效果时，有的显卡状态沿用了游戏上一次绘制留下的值，不同的显卡驱动处理不一样。现在这些状态统一由一个地方设置，七作都适用。两个场景都由玩家用测试包确认恢复正常。

### 开机和读盘

- **沙滩排球偶尔一开机就显示「光盘有问题」**（There's a problem with the disc you're using）。硬盘读得比 Xbox 的光驱快得多，游戏的主线程如果正好被 Windows 暂停了一下，游戏用的声音库会把「读完一小块」误当成「全部读完」。
- **死或生 3 有同样的漏洞，后果是开机停在黑屏**。这是测试时发现的，没有玩家报告过。
- 现在读盘会等游戏的其他线程也继续运行过，才通知游戏读完，和主机上的先后次序一致。七作都用这条规则。
- 我们找到了让它稳定出现的办法：故意让主线程在那个时刻停一下，1.3.0 的沙滩排球每局都出错，死或生 3 欧版两局都黑屏；改用新规则后，两作（死或生 3 四个版本都试了）共 28 局没有再出现。

### 内存

- **黑之章开着时内存慢慢涨**：放完的声音没有收回，现在会重复使用。以前每分钟约涨 0.8 MB；修正后单独跑 25 分钟，第 10 分钟以后看不出在涨（2026-12-24 更正：原来写“现在约 32 KB”，说得太肯定）。

### 测试

- 用这次发布的程序开机，没有故障：手头有的忍龙黑之章和忍龙 2004 全部版本、附带的街机、FC、SFC 程序、死或生 1、2、死或生 3 四个版本、沙滩排球。
- 七作在「主机线程顺序」开和关时各跑一局，没有崩溃（用的是定稿前的测试版，读盘规则之后还改过；天诛只用测试版跑过）。

### 发版后补充（2026-12-24）

- **这一版读文件有时会等得太久**：游戏里优先级最低的线程轮不到运行时，读盘会一直等它，八个游戏同时运行时最长等过 2.19 秒。1.3.2 已修正，建议更新到 1.3.2。
- 补测：天诛（美、欧、日）用这次发布的程序开机，没有故障。
- 速度、显卡设备重建和重置、3D 声音的数据表改在 1.3.2 上测完（速度和 1.3.0 比，七作，集显和独显，没有变慢）。这一版自己没有再测。

### 发版时没有测过的

- **速度还没有完整测过**：发版前只在集显上比过死或生 3（新旧各一局），其他六作和独显都没有测。之后会补测，如果发现变慢会修正。
- 玩家报告的其他卡死没有重现过，不能说这次修好了它们。如果遇到，请把 `logs` 文件夹发给我们，并说明「主机线程顺序」是开还是关。
- 忍龙黑、忍龙 2004、死或生 1、2 也用了新的读盘规则，但我们没能让它们在旧版上出错，所以不知道它们原来有没有这个问题。
- 显卡设备重建和重置、3D 声音的数据表（1.3.0 测过，这一版还没有重测），之后会补测。
- Linux / Steam Deck（Wine）、联网、真手柄和震动没有测。
- AMD 显卡没有测。

## 发布包

| 文件 | 大小 | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.3.1-win32.zip` | 6,507,262 字节 | `aa1d0390be35e91c3a42b1fc225204804295909310e4601ceda61e058b7074c2` |
| `xbox-og-ninja-x-doa-pc-launcher-1.3.1-win32-symbols.zip`（调试符号，只用来看崩溃报告，玩家不需要） | 27,988,595 字节 | `e932c6ca246ad779af4c9aefe29395a7dbdbabfc514db879cf52e2feb9cb7f66` |

解压后运行 `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`。不含任何游戏数据。

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

Unofficial native Windows port of seven original Xbox games from three series (Ninja Gaiden, Dead or Alive, Tenchu): one launcher, one package. **1.3.1**.

## 1.3.1: grey and distorted pictures fixed; Xtreme's disc error at start; a possible black screen when Dead or Alive 3 starts

Upgrading from 1.3.0 or earlier: unzip over the old folder. Saves, settings and the converted music cache stay as they are.

### Picture

- **Dead or Alive 2: the whole picture turned grey and flickered in the opera house, and was distorted at the rope bridge**. This happened on some integrated GPUs (the player who reported it has an Intel UHD 770). When the port drew its own full-screen effects, some graphics states were left over from the game's last draw, and drivers treat those differently. One place now sets them all, for all seven games. A player confirmed both scenes fixed with test packages.

### Starting and reading files

- **Xtreme Beach Volleyball sometimes started with "There's a problem with the disc you're using"**. A PC's disk is far faster than the Xbox's drive. If Windows happened to pause the game's main thread at the wrong moment, the game's sound library took "one piece is read" for "everything is read".
- **Dead or Alive 3 has the same hole, and stops at a black screen when it starts**. We found this while testing; no player reported it.
- A read is now reported as done only after the game's other threads have gone on too, in the order the console has it. The rule is the same for all seven games.
- We found a way to make it happen reliably, by pausing the main thread at that moment on purpose: on 1.3.0 Xtreme failed in every run and the European Dead or Alive 3 stopped at a black screen in both of its runs; with the new rule it did not happen in 28 runs of the two games (all four editions of Dead or Alive 3 included).

### Memory

- **Black's memory grew slowly while it ran**: sounds that had finished were not given back; they are now used again. It was about 0.8 MB a minute; with the fix, in a run of 25 minutes, no growth could be seen after the first 10 (corrected 2026-12-24: this said "now about 32 KB", which was more than the measurement shows).

### Tests

- These booted without a fault with this release's programs: every edition at hand of Ninja Gaiden Black and Ninja Gaiden (2004), the bundled arcade, FC and SFC programs, Dead or Alive 1 and 2, all four editions of Dead or Alive 3, and Xtreme.
- Each of the seven games was run once with Console thread order off and once on, without a crash (on a test build from before the last change to the reading rule; Tenchu was only run on test builds).

### Added after the release (2026-12-24)

- **This version sometimes holds file reads too long**: while the game's lowest-priority thread gets no turn to run, a read keeps waiting for it; with eight games running at once the longest wait was 2.19 s. Fixed in 1.3.2; please update to it.
- Checked since: Tenchu (US, Europe, Japan) boots without a fault with this release's programs.
- Speed, making the graphics device anew and resetting it, and the 3D sound tables were tested on 1.3.2 instead (speed against 1.3.0, all seven games, integrated and dedicated GPU: no slower). This version itself was not tested again.

### Not tested at the release

- **Speed has not been fully measured**: before this release only Dead or Alive 3 was compared, on the integrated GPU (one run each of the old and new version); not the other six games, nor the dedicated GPU. We will measure them afterwards and fix any slowdown we find.
- The other freezes players reported were never reproduced, so we cannot say this fixes them. If one happens, please send us the `logs` folder and say whether Console thread order was on.
- Ninja Gaiden Black, Ninja Gaiden (2004) and Dead or Alive 1 and 2 use the new reading rule too, but we could not make them fail on the old version, so we do not know whether they had this problem.
- Making the graphics device anew and resetting it, and the 3D sound tables (checked on 1.3.0, not yet again on this version); we will do it afterwards.
- Linux / Steam Deck (Wine), online play, real gamepads and rumble.
- AMD graphics cards.

## Package

| File | Size | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.3.1-win32.zip` | 6,507,262 bytes | `aa1d0390be35e91c3a42b1fc225204804295909310e4601ceda61e058b7074c2` |
| `xbox-og-ninja-x-doa-pc-launcher-1.3.1-win32-symbols.zip` (debug symbols, only to read crash reports; players don't need it) | 27,988,595 bytes | `e932c6ca246ad779af4c9aefe29395a7dbdbabfc514db879cf52e2feb9cb7f66` |

Unzip and run `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`. No game data is included.

Author: bilibili 哈雅布撒 (QQ: 2682557218)
