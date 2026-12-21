初代 Xbox《忍者龙剑传》《死或生》《天诛》三个系列共七作的非官方 Windows 原生移植，一个启动器、一个包。**1.2.3**。

## 1.2.3：天诛 3 每帧耗时减半、死或生 3 美版和沙滩排球的 3D 声音、切换全屏不再丢背景、存档导入更安全

从 1.2.2 或更早升级：解压覆盖原文件夹即可。存档、设置、已转换的音乐缓存都不受影响。

### 天诛 3 每帧耗时减少一半以上

天诛 3 每帧都要问显卡「人物有没有被墙挡住」。以前程序当场停下来等答案，现在和 Xbox 一样，等游戏真正来取时才等。死或生 2 判断太阳是否被挡住也用这个办法。

同一场景里新旧写法来回切换实测（i5-12500H，各向异性 16×）：

| | 每帧平均 | 最慢的 1% |
|---|---|---|
| 天诛 3，核显，4 倍分辨率 | 10.47 → 5.15 毫秒 | 13.8 → 8.3 毫秒 |
| 天诛 3，独显 RTX 3060，8 倍分辨率 | 7.38 → 2.63 毫秒 | 10.5 → 4.2 毫秒 |
| 死或生 2，核显，4 倍分辨率 | 5.56 → 5.36 毫秒（在误差内） | 16.1 → 11.9 毫秒 |
| 死或生 2，独显 RTX 3060，8 倍分辨率 | 4.27 → 4.03 毫秒 | 10.3 → 6.2 毫秒 |

其他五作没有这样的提升。

### 天诛 3：从开机到第一关开场少卡一下

游戏第一次用到某个着色器时要现场编译，画面会顿一下。包里现在带了天诛 3 预先做好的着色器，覆盖从开机到第一关开场。

用空缓存第一次启动、跑 120 秒实测，各 2 次：以前最慢的一帧要 112–122 毫秒（核显 4 倍、独显 8 倍分辨率都是），现在 4 次都没有一帧超过 50 毫秒。美版实测；日版和欧版英语程序各跑过一次，也没有超过 50 毫秒的帧；法语程序没跑。后面的关卡和双人模式没有录，第一次进去仍可能顿一下，之后就不会了。

### 死或生 3 美版、沙滩排球：3D 声音和原机一样处理方向

这两作用的声音库版本不同，程序以前找不到库里的 HRTF 数据（让左右耳听出声音方向的滤波器），3D 声音只按普通左右声道播放。现在用的是游戏自己的数据，和其他几作一样。

- 3D 声音会比以前轻 2–6 分贝。真机是否也是这个音量，还没有证实。
- 死或生 3 美版的每帧平均用时差 0.013 毫秒，小于测量误差，分不清有没有变慢；沙滩排球没有测出变慢。
- 想要原来的声音：在 `hayabusa.ini` 的 `[doa3]` 或 `[doax]` 里写 `hrtf = 0`。

### 九个版本的 3D 声音数据被改坏了一小块

黑之章（欧版以外的六个版本）、死或生 1 终极版、忍者龙剑传 2004 更新版和日版体验版：程序启动时在游戏的库函数上做标记，有几处把声音数据误认成了函数，改坏了几个字节，个别方向的 3D 声音因此不准。现在不再往数据里写。耳朵能不能听出差别，没有证实。

### 导入存档、安装 DLC 中途失败时，原来的东西不动

- 导入存档时如果选中了正在用的存档文件夹，或者复制到一半失败，以前原来的存档会被移进备份，原处留空或只剩一半。现在先完整复制好，再替换；失败就恢复原样。
- 安装 DLC 和标题更新也一样。以前把自己的硬盘文件夹选作来源，会删掉已经装好的更新。
- 损坏的光盘镜像（文件名带路径、目录互相指向等）现在会直接报告损坏，不会把文件写到别处。

### 沙滩排球：开着背包切换全屏，背景变黑

玩家报告：打开背包后按 Alt+Enter，背景变成全黑，格子和文字还在，关掉背包再打开才恢复。背包的背景是打开时拍下的一张画面，游戏不会重画；切换显示方式时，程序把它一起丢掉了。在本机的核显上，切无边框、拖动窗口大小也会这样。现在切换时保留画面。

在独显和核显上、MSAA 关和 4×，各切换 4 次并改一次窗口大小，背景都保持原样。显卡驱动崩溃重启之后，旧画面读不回来，背景仍会变黑；关掉菜单再打开就恢复。

### 天诛 3：Intel 核显开 MSAA 会闪退

在 Intel Iris Xe 上开 MSAA，天诛 3 一到选角色的画面就闪退，1.2.2 也一样。原因是驱动不接受「关掉多重采样、同时使用模板」的画法，现在这种画法保持多重采样。修正后 2×、4×、8× 都能过这个画面，4× 进到了第一关。独显没有这个问题；别的 Intel 显卡没有测过。

### 内部整理

- `hayabusa.dll` 换了链接方式，小了 1.7 MB。
- 打包前新增两项检查：七个游戏在对局中重建显示设备、沙滩排球的背包在切换后背景不变，以及每个版本的 3D 声音数据和游戏文件一致。源码仓库现在由 GitHub 自动编译并跑构建期测试。

### 切回原样

| 改动 | 切回原样 |
|---|---|
| 可见性测试等游戏来取时才等（1.2.3） | 运行中按键文件 `cfg:vislater:0` |
| 死或生 3 美版、沙滩排球的 HRTF（1.2.3） | `hayabusa.ini` 的 `hrtf = 0` |
| 切换显示方式时保留画面（1.2.3） | 运行中按键文件 `cfg:keeppics:0` |
| 带模板的 2D 保持多重采样（1.2.3） | 运行中按键文件 `cfg:msstencil:0` |

声音数据不再被改坏、存档导入和 DLC 安装这几项没有开关：切回原样只会让错误重新出现。

### 测试

- **打包检查**：启动器截图 252 张；忍龙系列开机 32 局、死或生和天诛 11 局，没有报错；Windows Defender 扫描 9 个程序，没有报毒。
- **显示设备检查（新）**：七个游戏在对局中重建两次显示设备、重置一次，旧设备都完全释放，画面继续走动；沙滩排球打开背包后重置，背景不变。关掉相应的修正，背包和天诛 3 的 MSAA 两项都会失败，说明检查有效。
- **3D 声音数据检查（新）**：22 个程序的 HRTF 数据和游戏文件逐字节一致。
- **GitHub**：源码仓库每次推送都在干净的机器上编译、跑构建期测试，这一版通过。
- **和 1.2.2 的发布包比**：多了天诛 3 的着色器预热数据（5 个文件）；其余四份预热数据本身不变，只更新了生成器标记（改动只影响编译的时机，不改着色器文字；不带预热数据重跑，新程序编出的着色器几乎全部已在其中，例外是两个程序自带、本版没改的着色器）。
- **核显性能对比（Iris Xe，4 倍分辨率、各向异性 16，1.2.2 和 1.2.3 两个发布包交替各 2 局）**：每帧平均用时（毫秒）。只有 2 对，差别小的看不出来。

  | 游戏 | 1.2.2 → 1.2.3 |
  |---|---|
  | 天诛 3 | 7.33 → 3.90 |
  | 死或生 2 | 5.13 → 4.71 |
  | 死或生 3 | 4.91 → 4.79（两局相差大，看不出差别） |
  | 死或生 1 | 4.02 → 3.96 |
  | 沙滩排球 | 4.34 → 4.32 |
  | 忍龙黑之章 | 4.75 → 4.66 |
  | 忍龙 2004 | 2.31 → 2.33（误差范围内） |

  晚帧比例两版相同（主要是影片和读盘画面）。死或生 2 进场地时偶尔把一块深度缓冲当作颜色转换一次：1.2.3 四局都有，1.2.2 四局里有一局，是游戏本身的行为，出现与否看时机，不是这一版新加的。

### 没有测过的

- 没有人从头到尾完整玩过这一版；检查靠自动运行和固定场景。
- 3D 声音没有和真机或 xemu 录音对照，也没有请人试听。
- 死或生 2 的画面没有新旧逐张对比（它的场地是随机的）；天诛 3 对比过 217 张截图，没有差别。
- 玩家报告的死机：1.2.2 去掉了几处会让游戏停住的原因，这一版没有新的进展，也不能保证不再发生。如果遇到，请把 `logs` 文件夹发给我们。

### 还没做到的

- 沙滩排球：夜间 Niki 海滩的残影、马尾折痕，以及切换场景时淡化前半段偏慢，原因都没有确认，这一版没有改动。
- 天诛 3：日版、欧版联网没测；启动器里没有主视觉图；画面和声音没有和 xemu 对照。
- 手柄：只用程序模拟的手柄测过，真手柄和震动没有测。
- Linux / Steam Deck（Wine）：没有测。通常不支持调整线程优先级，1.2.2 的「声音线程被插队」修正在那里可能不起作用。
- 迁移时合并两台主机的账号；启动时自动发现旧文件夹；死或生 2 终极版的 `system.dat` 不重签。
- 死或生 3 美版和日版、亚洲版的存档互不相认（真 Xbox 上换盘也一样），换版本之前先在「存档」页备份；欧版不受影响。

## 发布包

| 文件 | 大小 | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.2.3-win32.zip` | 6,174,738 字节 | `3ef173fc8412e6b516d6fdc94fcd53ba9583c957621a256f4a306d830ee5ea92` |
| `xbox-og-ninja-x-doa-pc-launcher-1.2.3-win32-symbols.zip`（调试符号，只用来看崩溃报告，玩家不需要） | 26,742,240 字节 | `fb0c1fcf73a2beaec673a97a354b84094b4594497f3c79b2aed32bb9925d7462` |

解压后运行 `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`。不含任何游戏数据。

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

An unofficial native Windows port of seven original-Xbox games of three series, Ninja Gaiden, Dead or Alive and Tenchu:
one launcher, one package. **1.2.3**.

## 1.2.3: half the time per frame in Tenchu 3, 3D sound in Dead or Alive 3 US and Xtreme, menu backgrounds kept through Alt+Enter, safer save imports

From 1.2.2 or earlier: unzip over the old folder. Saves, settings and the converted music cache are not affected.

### Tenchu 3 needs less than half the time per frame

Every frame, Tenchu 3 asks the graphics card whether characters are hidden behind walls. The port used to stop and wait for
each answer at once. Now, as on the Xbox, it waits only when the game comes to fetch it. Dead or Alive 2 asks the same way
whether the sun is covered.

Measured in one scene, switching between the old and the new way (i5-12500H, anisotropic filtering 16×):

| | Average per frame | Slowest 1% |
|---|---|---|
| Tenchu 3, integrated graphics, 4× resolution | 10.47 → 5.15 ms | 13.8 → 8.3 ms |
| Tenchu 3, RTX 3060, 8× resolution | 7.38 → 2.63 ms | 10.5 → 4.2 ms |
| Dead or Alive 2, integrated graphics, 4× resolution | 5.56 → 5.36 ms (within the error) | 16.1 → 11.9 ms |
| Dead or Alive 2, RTX 3060, 8× resolution | 4.27 → 4.03 ms | 10.3 → 6.2 ms |

The other five games do not gain in this way.

### Tenchu 3: fewer stutters from start-up to the first mission's opening

The first time a game uses a shader it has to be compiled, and the picture stutters. The package now brings shaders prepared
for Tenchu 3, from start-up to the opening of the first mission.

First start with an empty cache, 120 s, two runs each: the slowest frame used to take 112–122 ms (integrated graphics at 4×
and the RTX 3060 at 8× alike); now no frame took over 50 ms in any of the four runs. That is the US version. The Japanese version
and the European version's English program ran once each, also without a frame over 50 ms; the French program was not run. Later missions
and the two-player modes are not covered: they can still stutter the first time you enter them, but not after that.

### Dead or Alive 3 US and Xtreme: 3D sounds get their direction as on the console

These two games use other builds of the sound library, and the port could not find the library's HRTF data (the filters that let
your two ears tell where a sound comes from). Their 3D sounds were only panned left and right. Now they use the game's own data,
like the other games.

- 3D sounds are 2–6 dB quieter than before. Whether a real console plays them at this volume is not confirmed.
- Dead or Alive 3 US measured 0.013 ms more per frame on average. That is less than the measuring error, so we can't tell
  whether it got slower. Xtreme showed no slowdown.
- To get the old sound back, put `hrtf = 0` under `[doa3]` or `[doax]` in `hayabusa.ini`.

### A small part of the 3D sound data was damaged in nine versions

Ninja Gaiden Black (the six versions other than the European one), Dead or Alive 1 Ultimate, and Ninja Gaiden (2004)'s title
update and Japanese demo: at start the port marks the game's library functions, and in a few places it took sound data for a
function and overwrote a few bytes. 3D sounds from some directions were therefore slightly wrong. The port no longer writes into
that data. Whether the difference can be heard is not confirmed.

### When a save import or a DLC install fails halfway, what you had stays

- Importing saves: if you chose the save folder already in use, or the copy failed halfway, your saves had been moved to the
  backup and their place was left empty or half filled. Now everything is copied first and swapped in only when complete; if
  that fails, your saves are put back.
- Installing DLC and title updates works the same way. Choosing the port's own hard disk folder as the source used to delete
  the updates already installed.
- Damaged disc images (file names containing paths, folders that point at each other and the like) are now reported as damaged
  and can't write files elsewhere.

### Xtreme: the background turned black when switching to fullscreen with the bag open

A player reported that pressing Alt+Enter with the bag open turned the background black; the item boxes and text stayed, and closing and reopening the bag brought it back. The bag's background is one picture taken when it opens, and the game does not draw it again; the port threw it away when the display mode changed. On the integrated graphics here, switching to borderless or resizing the window did the same. Now the picture is kept.

Checked on an RTX 3060 and on integrated graphics, with MSAA off and at 4×: four switches and one resize each, the background unchanged. After the graphics driver crashes and restarts, the old picture can't be read back, so the background still turns black; close the menu and open it again.

### Tenchu 3: crash with MSAA on Intel integrated graphics

On Intel Iris Xe with MSAA on, Tenchu 3 crashed as soon as it reached the character select; 1.2.2 does too. The driver does not accept drawing that has multisampling off and the stencil on. Such drawing now stays multisampled. With the fix 2×, 4× and 8× all get past that screen, and 4× went on into the first mission. The RTX 3060 did not have this problem; other Intel graphics were not tested.

### Internal changes

- `hayabusa.dll` is linked differently and is 1.7 MB smaller.
- Two new checks before packaging: the display device made anew during play in all seven games, Xtreme's bag keeping its background through a switch, and every version's 3D sound data
  matching the game's file. GitHub now builds the source repository automatically and runs the build-time tests.

### Switching back

| Change | Switch back |
|---|---|
| Visibility tests wait only when the game fetches the answer (1.2.3) | key file `cfg:vislater:0` while running |
| HRTF in Dead or Alive 3 US and Xtreme (1.2.3) | `hrtf = 0` in `hayabusa.ini` |
| Pictures kept when the display mode changes (1.2.3) | key file `cfg:keeppics:0` while running |
| 2D with the stencil on stays multisampled (1.2.3) | key file `cfg:msstencil:0` while running |

The undamaged sound data, the save import and the DLC install have no switch: switching them back would only bring the faults back.

### Tests

- **Packaging checks**: 252 launcher pictures; 32 starts of the Ninja Gaiden games and 11 of Dead or Alive and Tenchu, no faults; Windows Defender found nothing in the 9 programs.
- **Display device check (new)**: in all seven games the display device was made anew twice and reset once during play; the old device was released completely each time and the picture went on. Xtreme's bag was opened and the device reset behind it: the background stayed. With the matching fix switched off, the bag and Tenchu 3's MSAA both fail, so the check catches them.
- **3D sound data check (new)**: in 22 programs the HRTF data matches the game's file byte for byte.
- **GitHub**: every push to the source repository is built and its build-time tests run on a clean machine; this version passed.
- **Compared with the 1.2.2 package**: Tenchu 3's shader warm-up data was added (5 files). The other four warm-up sets are unchanged; only their generator stamps were updated (the change affected when shaders compile, not their text: runs without warm-up data compiled almost nothing the sets lack, the exceptions being two of the port's own shaders that this version did not change).
- **Speed on integrated graphics (Iris Xe, 4× resolution, anisotropic filtering 16×, the 1.2.2 and 1.2.3 packages alternated, 2 runs each)**: average time per frame, ms. With only 2 pairs, small differences can't be told apart.

  | Game | 1.2.2 → 1.2.3 |
  |---|---|
  | Tenchu 3 | 7.33 → 3.90 |
  | Dead or Alive 2 | 5.13 → 4.71 |
  | Dead or Alive 3 | 4.91 → 4.79 (the two runs differ a lot: no telling) |
  | Dead or Alive 1 | 4.02 → 3.96 |
  | Xtreme | 4.34 → 4.32 |
  | Ninja Gaiden Black | 4.75 → 4.66 |
  | Ninja Gaiden (2004) | 2.31 → 2.33 (within the error) |

  The share of late frames is the same in both (mostly movies and loading screens). Entering a stage, Dead or Alive 2 sometimes has a depth buffer converted from colour once: in all four 1.2.3 runs and in one of four 1.2.2 runs. That is the game's own behaviour and depends on timing; this version did not add it.

### Not tested

- Nobody has played this version from beginning to end; the checks are automatic runs and fixed scenes.
- The 3D sound was not compared with recordings from a console or xemu, and nobody was asked to listen to it.
- Dead or Alive 2's pictures were not compared one by one between old and new (its stages are random). Tenchu 3's were: 217
  screenshots, no difference.
- The freezes players reported: 1.2.2 removed several causes that can stop a game. This version adds nothing new there, and we
  can't promise they never happen again. If one does, please send us the `logs` folder.

### Not done yet

- Xtreme: the ghosting at night on Niki Beach, the fold in the ponytail, and the slow first half of the fades between scenes.
  Their causes are not confirmed, and this version changes nothing there.
- Tenchu: online play with the Japanese and European discs is not tested; the launcher has no key art for it; picture and sound
  were not compared with xemu.
- Controllers were tested only with simulated ones, not with real controllers or rumble.
- Linux / Steam Deck (Wine): not tested. Changing thread priorities usually does not work there, so 1.2.2's fix for the sound
  thread being interrupted may have no effect.
- Merging the accounts of two consoles when moving over; finding old folders by itself at start; re-signing Dead or Alive 2
  Ultimate's `system.dat`.
- Dead or Alive 3's US saves and its Japanese and Asian ones do not recognise each other (the same on a real Xbox when you change
  discs): back up on the Saves page before changing versions. The European version is not affected.

## Package

| File | Size | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.2.3-win32.zip` | 6,174,738 bytes | `3ef173fc8412e6b516d6fdc94fcd53ba9583c957621a256f4a306d830ee5ea92` |
| `xbox-og-ninja-x-doa-pc-launcher-1.2.3-win32-symbols.zip` (debug symbols, only to read crash reports; players don't need it) | 26,742,240 bytes | `fb0c1fcf73a2beaec673a97a354b84094b4594497f3c79b2aed32bb9925d7462` |

Unzip and run `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`. No game data is included.

Author: bilibili 哈雅布撒 (QQ: 2682557218)
