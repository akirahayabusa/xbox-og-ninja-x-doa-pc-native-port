<!-- 下一版发版说明的草稿（2026-12-14 用户要求：自 1.0.1 以来的改进都要写上）。发版时：定版本号、加上那时新合进来的内容
     核对每一条仍然成立，再改名为 RELEASE_v<版本>.md。写到主线 fba6c28（天诛 3、设备持有计数已加入）。 -->

# 中文

## 新游戏：天诛 参（Tenchu: Return from Darkness）

- 第三个系列。支持日版、美版、欧版（英、法）光盘；只有 4:3 画面，一个手柄口。
- 联网（Insignia）在美版上测过：登录、排行榜正常，联网玩 10 分钟以上不崩。
- 程序图标是我们自己画的「天诛」（不含游戏美术）；启动器里还没有它的主视觉图。
- 还没有着色器预热数据：第一次进各个场景可能卡一下。日志在 `logs\tenchu3.log`。

## 修复：玩家会遇到的

- **忍龙黑、忍龙 2004 的贴图泄漏**：加载器把贴图写进了显卡设备的调色板位置，游戏清空调色板时会把那张贴图的计数改坏，
  它从此永远不释放（实测 300 秒：黑之章 10 张、2004 4 张）。现在贴图放在正确的位置，绑着的资源按原版的规则计数，
  到不再使用时才释放。画面逐像素不变，性能不变。

- **死或生 1、2 终极版互相切换**：在一作里选另一作，现在启动那一作自己的程序、用它自己的设置。1.0.x 有时会用错程序。
- **死或生的缓存分区按光盘分开**，不论从哪里启动。升级后第一次启动死或生，会把缓存重新复制一次，之后不再复制。
- **改过存档位置的玩家**：从一作切到另一作后，存档仍在启动器设的位置。以前切换后会回到默认位置。
- **NVIDIA 显卡按 Alt+Enter 切换窗口 / 无边框 / 全屏时显卡驱动崩溃**：游戏里放大或缩小复制画面之后再切换模式，NVIDIA 驱动会崩。
  现在这类复制改用绘制完成。在天诛上发现并证实（改前 9 次全崩，改后 9 次 36 次切换 0 崩溃）；原因在所有游戏共用的代码里。
- **离线时更像真机**：不联网时，网卡相当于拔了网线。游戏进联网菜单，会像真机一样提示「检查网线」或「没有账号」，然后能退回来。
  以前直接报「没有网络」，有的游戏会因此卡住。

## 更接近真机、更稳定（多数玩家察觉不到）

- **新线程的启动顺序**和真机单核一致：创建它的线程登记完，新线程才开始跑（修了一个约 86 次启动崩 1 次的竞争）。
- **显卡还在用的资源**不会被提前释放（照原版的做法）。
- **十几个原本「第一次调用就停下」的库函数**照原版实现：忍龙黑部分版本改视频设置时的显卡重置、Xbox Live 仪表盘的音效加载、
  记忆卡、声音流、几种绘制和画面复制。以前万一走到，游戏会停下。
- **系统错误码**照 Xbox 内核自己的对照表（从零售内核 5838、4627 反汇编核对），不再借用 Windows 的；Wine / Steam Deck 下也和 Windows 一样。
- **万一走到仍保留停下的函数**，日志会写明它为什么保留、证据在文档哪一节，报告问题时把日志发来即可。
- **构建时检查**：游戏能调用到的库函数一旦出现没实现的，构建直接失败，不会漏进发布包。

## 画面与性能

- NVIDIA 显卡上，死或生 2 菜单有一处画面以前错开一个像素，现在对齐了。Intel 显卡上一直是对的。
- 其他游戏画面、性能和 1.0.1 相同（集显性能对比，高倍率也测过）。

## 每项修正都可以切回原样

| 修正 | 切回原样 |
|---|---|
| 放大缩小复制画面改用绘制 | 按键文件 `cfg:drawcopy:0` |
| 离线时网卡拔网线 | 命令行 `--offline-net-stub` |
| 新线程登记后才开始跑 | 命令行 `--thread-resume-first` |
| 多重采样画面的复制按采样数算 | 按键文件 `cfg:mscopy:0` |
| 回调线程有线程局部存储 | 命令行 `--no-callback-tls` |
| 绑着的资源按原版计数、贴图放回正确位置 | 命令行 `--no-device-hold` |

# English

## New game: Tenchu: Return from Darkness

- A third series. The Japanese, US and European (English, French) discs; 4:3 only, one pad port.
- Online (Insignia) tested on the US disc: sign-in and leaderboards work, over 10 minutes of online play without a crash.
- Its program icon is drawn by us ("天诛", no game art); the launcher has no key art for it yet.
- No shader seed yet: the first visit to each place may hitch once. Its log is `logs\tenchu3.log`.

## Fixes players can run into

- **Texture leak in Ninja Gaiden Black and 2004**: the loader put textures in the device's palette slots, and the game's
  "clear palette" took a texture's count below zero, so it was never freed (300 s measured: 10 textures in Black, 4 in
  2004). Textures are now in their own slots and what is bound is counted as the original library counts it, freed once
  nothing uses it. Every picture is the same to the pixel; performance unchanged.

- **Dead or Alive Ultimate 1 and 2, switching from one to the other**: the other game now starts in its own program with its
  own settings. 1.0.x could start it in the wrong one.
- **Dead or Alive's cache partitions are per disc again**, however the game is started. The first start after the update
  copies the cache once.
- **A saves folder set in the launcher** is kept when one game starts the other. It used to fall back to the default.
- **NVIDIA driver crash on Alt+Enter** (window / borderless / fullscreen) after a game copied its picture at another size:
  such copies are now made by a draw. Found and proven on Tenchu (before: 9 of 9 runs crashed; after: 36 switches in 9
  runs, none); the cause was in code every game shares.
- **Offline is now like a console with the cable out**: a game's online menu says "check cables" or "no accounts" as on the
  console, and you can back out. Before, the network simply failed to start, and a game could hang on it.

## Closer to the console, more robust (most players will not notice)

- **New threads start in the console's order**: after their creator has registered them (a race that crashed about 1
  start in 86).
- **A resource the GPU still holds** is no longer freed early (as the original library does).
- **About a dozen library functions that used to stop the game on their first call** now work as the originals: the
  device reset when Ninja Gaiden Black's video settings change (some builds), the Xbox Live dashboard's sound effects,
  memory units, sound streams, some draw and copy calls.
- **System error codes** follow the Xbox kernel's own table (checked against the retail kernels 5838 and 4627), not
  Windows'; Wine / Steam Deck now give the same as Windows.
- **If a game ever reaches a function still kept as a stop**, the log says why it was kept and where the evidence is.
  Send the log with your report.
- **A build check**: a library function the games can reach that is not implemented fails the build.

## Picture and performance

- On NVIDIA, one picture in Dead or Alive 2's menus was one pixel off; it is aligned now (Intel was always right).
- Everything else looks and runs as in 1.0.1 (integrated GPU A/B, also at high render scales).

## Every fix can be switched back

| Fix | Switch back |
|---|---|
| Picture copies at another size by a draw | press file `cfg:drawcopy:0` |
| Offline: the network cable out | `--offline-net-stub` |
| New threads start after they are registered | `--thread-resume-first` |
| Multisampled picture copies counted in samples | press file `cfg:mscopy:0` |
| Loader threads calling the game get thread-local storage | `--no-callback-tls` |
| What is bound counted as the library does, textures in their own slots | `--no-device-hold` |
