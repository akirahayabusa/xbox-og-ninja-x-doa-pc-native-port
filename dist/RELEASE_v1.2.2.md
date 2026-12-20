初代 Xbox《忍者龙剑传》《死或生》《天诛》三个系列共七作的非官方 Windows 原生移植，一个启动器、一个包。**1.2.2**。

## 1.2.2：死机原因、天诛 3 双人手柄、账号删除

从 1.2.1 或更早升级：解压覆盖原文件夹即可。存档、设置、已转换的音乐缓存都不受影响。

### 游戏中途死机（1.2.1「还没做到的」第一项）

玩家报告沙滩排球会死机。我们找到并修正了几处会让游戏停住的原因，死机应该会少很多，但不能保证不会再发生；如果还遇到，请把 `logs` 文件夹发给我们。

- **声音线程被主线程插队（死或生 3、沙滩排球）**：这两作的声音库靠 Xbox 的线程先后顺序保护自己，没有用锁。Windows 会临时抬高主线程的优先级，让它在声音处理到一半时插进来，声音库随后报错停机。现在这两作里，声音线程的优先级放在 Windows 抬不到的位置。实测插队的次数从每 1 万轮约 25 次降到约 0.5 次，最长 1.2 毫秒。代价是沙滩排球每帧平均多用约 0.09 毫秒（一帧有 16.7 毫秒）。
- **影片结束时停住（除天诛 3 外的六作）**：影片解码线程有时在做完之后才收到「提高优先级」的要求，于是一直占着处理器，游戏其余部分都不动。现在它发现没有人在等时，会自己把优先级降回来。
- **线程启动时久等（全部七作）**：低优先级的线程拿着 Windows 的内部锁时，可能被忙碌的主线程挤掉，后面的线程就一直启动不了。1.2.1 也有这个问题，强制重现时最长等了 23.6 秒；修正后同样的测试最长约 0.02 秒。
- **防卡死保护（全部七作）**：万一有线程以最高优先级连续占满处理器 2 秒，就让其他线程先跑一会儿，并写进日志。

### 天诛 3：第二个手柄可以用了

Xbox 有四个手柄口，以前天诛 3 只接通了一个。现在所有游戏默认接通四个口，只有本来就是单人的游戏仍把所有手柄都当作 1P。

- 本地对战和合作：在菜单里按 A 选模式的那个手柄是 1P，另一个手柄按 START 加入，是 2P。
- 手柄在震动时拔掉再插回，不会再接着震。
- 启动器的「操作」页会列出认不出的手柄，并提示该怎么办。

### 沙滩排球：显卡驱动重置后画面停住、音乐照放

有玩家的显卡驱动卡住了约 2 秒，Windows 把驱动重置了。程序照常建立了新的显示设备，但旧设备上还有两样东西没有释放：比赛中读回画面用的暂存区，以及一个测试用的计时功能。旧设备因此关不掉，窗口也换不到新设备的画面上。现在这两样也和其他资源一起释放。

在本机比赛中强制重建显示设备，验证结果：旧设备完全释放（剩余引用 0），画面恢复正常走动。

### 沙滩排球：单人场景转场时花屏

玩家报告：白天用雷芳进 Bass Island，镜头切换时画面变成红黄绿的花色，持续约 1 秒。这款游戏有两套画面内存布局，单人场景里「上一帧画面」放在另一套布局存深度（物体远近）的地方。程序没有记下那里已经换成了画面，淡入淡出时就把旧的深度当成颜色显示。现在每次把画面存进去时都会记下。

用同一份存档对比过：关掉修正能重现花屏，打开后整段转场正常。

### 沙滩排球：物品栏有几格是黑的

阴影质量高于 1× 时，物品图标是先画到一张小图上、平滑后再显示。光标刚离开的那一格，用的还是这张小图被清空时的旧副本，所以显示成黑色。现在一张图在被换掉时也会算作「已改动」，下次使用前重新平滑。

### 联网：启动器里可以删除账号

「联网」页每个账号旁多了「删除」：

- 先确认，对话框写明账号名。
- 账号在 Insignia 服务器上仍然存在，之后可以用 ACCOUNT MANAGEMENT 找回，或从 xemu 重新导入。
- 删除前的账号文件保留为 `online_accounts.bak`。它只保留最近一次的状态：下次删除会覆盖它。
- 游戏、Xbox Live 仪表盘或设置助理运行中时不能删除。

### 死或生 1 / 2 终极版：游戏内更新失败怎么办

游戏内的更新卡住、装不上、或每次都要求重新更新时：

1. 关掉游戏；
2. 删除 `savedata\cache_dou\Partition5\$t`（更新的下载文件夹）；
3. 重新启动。

更新的帮助说明、Insignia 注册的说明和 README 都写了这几步。

### 新选项：优先于其他程序（默认关闭）

「图形」页多了这一项。开启后，游戏窗口在前台时，Windows 把游戏排在普通程序前面；切到别的窗口就恢复。

我们的实测看不出好处：集显上的忍龙黑和沙滩排球，电脑空闲时或处理器占满时，每帧用时都差不多。建议保持关闭；只有后台开着别的程序时游戏才一顿一顿的，可以打开试试。

### 认出用 extract-xiso 解出的镜像

extract-xiso 默认会改掉每个程序开机检查里的一个字节，所以用它做出的《忍者龙剑传》2004 日版体验版镜像，启动器以前认不出来。现在启动器和游戏程序比对版本时会先把这个字节改回原样，再计算 SHA-256。这只影响 2004 版一系的程序；黑之章、死或生、天诛的程序里本来就没有这段检查。

### 内部整理（不改变游戏行为）

- 每个游戏的补丁、版本资料、构建设置都收进它自己的文件夹，共用的代码不再点名任何游戏，构建时会检查这一点。
- 验证：22 个程序开机时的设置记录前后逐行相同；七个游戏程序的内存布局不变；发布包的文件清单不变。

### 每项修正都可以切回原样

本版新增的修正：

| 修正 | 切回原样 |
|---|---|
| 死或生 3、沙滩排球的线程先后顺序（1.2.2） | 命令行 `--loose-thread-order` |
| 影片解码线程自己降回优先级（1.2.2） | 命令行 `--cri-idle-as-game` |
| 线程启动和结束时用最高优先级（1.2.2） | 命令行 `--thread-start-own-level` |
| 防卡死保护（1.2.2） | 命令行 `--no-starve-guard` |
| 游戏线程在自己的核上等混音器的声音锁（1.2.2） | 命令行 `--no-dsound-spin` |
| CRI 的计数式加锁每次都加锁（1.2.2） | 命令行 `--cri-shared-counts` |
| 被换掉的图算作已改动（物品栏黑格，1.2.2） | 运行中按键文件 `cfg:rtunbind:0` |
| 存进内存的上一帧画面记作画面（转场花屏，1.2.2） | 运行中按键文件 `cfg:frontwritten:0` |

「显卡驱动重置后画面停住」这一项没有开关：它修的是资源没有释放，切回原样只会让画面重新停住。

之前版本的修正（与 1.2.1 相同）：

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

- **打包检查**：启动器截图 252 张；忍龙系列开机 39 局、死或生系列 8 局，没有报错；Windows Defender 扫描 9 个程序，没有报毒。天诛 3 美、欧、日三版各开机一次，都进到了开场剧情。
- **和 1.2.1 的发布包比**：同样 39 个文件；着色器预热数据和 1.2.1 相同，改动的是程序和四份 README。
- **集显性能对比（Iris Xe，和 1.2.1 交替运行）**：每帧平均用时，± 是标准误。七个游戏的晚帧都没有增多。

  | 游戏 | 对数 | 1.2.1 → 1.2.2（毫秒） | 差 |
  |---|---|---|---|
  | 沙滩排球 | 8 | 2.80 → 2.89 | +0.089 ± 0.036，慢了一点 |
  | 死或生 3 | 8 | 4.17 → 3.99 | -0.18 ± 0.24，场景每局不同，看不出差别 |
  | 死或生 2（开场的固定画面） | 10 | 4.23 → 4.28 | +0.05 ± 0.11，可能慢约 1% |
  | 死或生 1 | 4 | 3.40 → 3.44 | +0.04 ± 0.04，误差范围内 |
  | 忍龙黑之章 | 4 | 4.83 → 4.85 | +0.02 ± 0.04，误差范围内 |
  | 忍龙 2004 | 4 | 2.28 → 2.33 | +0.05 ± 0.03，误差范围内 |
  | 天诛 3 | 4 | 6.92 → 6.86 | -0.06 ± 0.03，没有变慢 |
- **死机修正**：上面的性能对比中，1.2.1 的沙滩排球 9 局里死机 1 次，停在声音库的报错处；1.2.2 跑了 9 局没有死机。次数太少，不能当作已经修好的证明。另外，开机和启动共 65 次，死或生 3 和沙滩排球各连续运行 12 分钟，都没有停住。
- **手柄**：只用程序模拟的手柄测过。忍龙 2004、死或生 1、死或生 3、沙滩排球、天诛 3 都能操作；死或生 1 和 3 中第二个手柄能中途加入对战。这一版没有用真手柄试过，天诛 3 双人和震动也一样，有问题请反馈。
- **驱动重置**：比赛中强制重建显示设备，旧设备完全释放，画面恢复。
- **删除账号**：在一份有两个账号的主机拷贝上删除第一个账号，Xbox Live 仪表盘读到剩下的那个，列为唯一账号；删除不存在的账号、重复删除时回答「找不到」；仪表盘开着时回答「忙」；中英文截图。
- **玩家回报的场景**：Bass Island 的花屏已对比确认（关掉修正会花屏，打开就正常）；死或生 2、死或生 3、忍龙黑之章的转场也开关对比过，没有异常。

### 还没做到的

- 死或生 3 美版和沙滩排球用的是较旧的 DirectSound，程序找不到它们的 HRTF 表，所以 3D 声音只做左右声道分配，不像主机那样做 3D 滤波。
- Linux / Steam Deck（Wine）：通常不支持调整线程优先级，所以「声音线程被插队」的修正在那里可能不起作用；没有在 Wine 上测过。
- 天诛：日版、欧版联网没测；没有着色器预热数据；启动器里没有主视觉图。
- 迁移时合并两台主机的账号；启动时自动发现旧文件夹。
- 死或生 3 美版和日版、亚洲版的存档互不相认（真 Xbox 上换盘也一样），换版本之前先在「存档」页备份；欧版不受影响。
- 死或生 2 终极版的 `system.dat` 不重签。
- 沙滩排球：有玩家反映 Niki 海滩夜间有残影、马尾有折痕。还没确认原因，本版没有改动。

遇到问题请带上 `logs` 文件夹反馈。

## 发布包

| 文件 | 大小 | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.2.2-win32.zip` | 6,313,787 字节 | `dd0d2bc120aae2f4114b4917924172d416491d7d382a891f3fdb2b9bbf81ba02` |
| `xbox-og-ninja-x-doa-pc-launcher-1.2.2-win32-symbols.zip`（调试符号，只用来看崩溃报告，玩家不需要） | 22,954,789 字节 | `c76f77a0b7274505a21df922c4e79d0039b409033e463a4ee822e1c50459673b` |

解压后运行 `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`。不含任何游戏数据。

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

An unofficial native Windows port of seven original-Xbox games of three series, Ninja Gaiden, Dead or Alive and Tenchu:
one launcher, one package. **1.2.2**.

## 1.2.2: freezes, Tenchu 3's second controller, deleting accounts

From 1.2.1 or earlier: unzip over the old folder. Saves, settings and the converted music cache are not affected.

### Freezes during play (1.2.1's first "not done yet")

Players reported freezes in Xtreme Beach Volleyball. We found and fixed several causes that can stop a game. Freezes should be
much rarer, but we can't promise they never happen again; if one does, please send us the `logs` folder.

- **The main thread cutting in on the sound threads (Dead or Alive 3, Xtreme)**: in these two games the sound library relies on
  the Xbox's thread order instead of a lock. Windows raises the main thread for a while, which let it in halfway through the
  sound work; the library then reported an error and stopped. In these two games the sound threads now run at a level that
  raise can't reach. Measured, the cut-ins went from about 25 to about 0.5 in 10,000 passes, 1.2 ms at most.
  The cost: Xtreme needs about 0.09 ms more per frame on average (a frame has 16.7 ms).
- **Standing still at a movie's end (the six games other than Tenchu 3)**: the movie thread could be told to raise its priority
  after it was already done. It then kept the CPU, and nothing else in the game ran. Now it lowers itself when nobody waits for it.
- **Threads that started late (all seven games)**: a low-priority thread holding a lock inside Windows could lose the CPU to the
  busy main thread, and the threads behind it could not start. 1.2.1 has this too: up to 23.6 s when forced. With the fix the
  same test waits about 0.02 s at most.
- **A guard against standstills (all seven games)**: if a thread keeps the CPU at the highest priority for 2 s, the others get to
  run for a moment, and the log says so.

### Tenchu 3: the second controller works

The Xbox has four controller ports; Tenchu 3 had only one connected. Now every game has all four by default. Only games made
for one player still take every controller as player 1.

- Local versus and co-op: the controller that chooses the mode in the menu with A is player 1; another one joins as player 2 with START.
- A controller unplugged while it rumbles no longer goes on rumbling when plugged back in.
- The launcher's Controls page lists controllers it can't recognise and says what to do.

### Xtreme: the picture stood still after a driver reset while the music went on

A player's graphics driver hung for about 2 s and Windows reset it. The port made a new display device as it should, but
two things were still held on the old one: the surface Xtreme reads the picture back through in a match, and a test-only
timing feature. So the old device couldn't close, and the window couldn't move to the new device's picture. Now both are
released with everything else.

Checked by forcing a new device in a match here: the old device fully released (0 references left), and the picture moving again.

### Xtreme: garbled colours in a solo scene's cross-fade

A player reported that entering Bass Island by day with Lei Fang, the picture turned red, yellow and green for about a second at
a cut. The game has two layouts of its frame buffers; in solo scenes the last frame's picture is kept where the other layout
has its depth buffer. The port didn't note that this memory now held a picture, so the cross-fade showed the old depth as
colours. Now it is noted each time a picture is stored there.

Compared on one save: garbled with the fix off, the whole cross-fade right with it on.

### Xtreme: some item boxes were black

With shadow quality above 1×, the item icons are drawn into a small picture that is smoothed before it is shown. The box the
cursor had just left used an old copy of that picture taken while it was cleared, so it showed black. Now a picture that is
switched away from also counts as changed, and is smoothed again before its next use.

### Online: delete an account in the launcher

Each account on the Online page now has Delete:

- It asks first, and the dialog names the gamertag.
- The account stays on Insignia's servers: get it back with ACCOUNT MANAGEMENT, or import it from xemu again.
- The account file from before the deletion is kept as `online_accounts.bak`. It keeps only the latest state: the next deletion replaces it.
- It can't be used while a game, the Xbox Live dashboard or the Setup Assistant is running.

### Dead or Alive 1 / 2 Ultimate: when the in-game update fails

When the game's own update stops, doesn't install, or is asked for again every time:

1. close the game;
2. delete `savedata\cache_dou\Partition5\$t` (the update's download folder);
3. start again.

The title update's help, the Insignia registration help and the READMEs now say so.

### New option: ahead of other programs (off by default)

The Graphics page has this new option. On, Windows puts the game ahead of ordinary programs while its window is in front;
switching to another window undoes it.

We could not measure a gain: in Ninja Gaiden Black and Xtreme on integrated graphics, with the PC idle or the processor fully
busy, the time per frame was about the same. We suggest leaving it off; if the game stutters only while other programs run, try it.

### Images made with extract-xiso are recognised

By default, extract-xiso changes one byte in each program's start-up check, so the launcher didn't recognise a Ninja Gaiden
(2004) Japanese demo image made with it. Now the launcher and the game programs put that byte back before computing the
SHA-256 they compare builds by. Only the 2004 family's programs have that check; Black's, Dead or Alive's and Tenchu's don't.

### Internal reorganisation (no change to how the games run)

- Each game's patches, build data and build settings now live in its own folder. The shared code names no game, and the build checks that it doesn't.
- Checked: the set-up lines of 22 programs are the same line for line; the seven game programs' memory layout is unchanged;
  the package's file list is unchanged.

### Every fix can be switched back

New in this release:

| Fix | Switch back |
|---|---|
| The thread order in Dead or Alive 3 and Xtreme (1.2.2) | command line `--loose-thread-order` |
| The movie thread lowers itself (1.2.2) | command line `--cri-idle-as-game` |
| Threads start and end at the highest priority (1.2.2) | command line `--thread-start-own-level` |
| The guard against standstills (1.2.2) | command line `--no-starve-guard` |
| Game threads wait on their own core for the mixer's voice lock (1.2.2) | command line `--no-dsound-spin` |
| CRI's counted locking takes the lock every time (1.2.2) | command line `--cri-shared-counts` |
| A picture switched away from counts as changed (black item boxes, 1.2.2) | key file `cfg:rtunbind:0` while running |
| The stored last frame is noted as a picture (garbled cross-fade, 1.2.2) | key file `cfg:frontwritten:0` while running |

The fix for the picture standing still after a driver reset has no switch: it releases what was left held, and switching it
back would only bring the standstill back.

Earlier fixes (as in 1.2.1):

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

- **Package checks**: 252 launcher pictures; 39 starts of the Ninja Gaiden games and 8 of the Dead or Alive games without a fault; Windows Defender found nothing in the 9 programs. Tenchu 3's US, European and Japanese builds each started once and reached the opening story.
- **Compared with the 1.2.1 package**: the same 39 files; the shader seeds are the same as 1.2.1's; the programs and four READMEs changed.
- **iGPU performance (Iris Xe, alternating with 1.2.1)**: average time per frame, ± is the standard error. None of the seven games has more late frames.

  | Game | Pairs | 1.2.1 → 1.2.2 (ms) | Difference |
  |---|---|---|---|
  | Xtreme | 8 | 2.80 → 2.89 | +0.089 ± 0.036, slightly slower |
  | Dead or Alive 3 | 8 | 4.17 → 3.99 | -0.18 ± 0.24, the scene differs each run: no difference shown |
  | Dead or Alive 2 (the fixed opening scenes) | 10 | 4.23 → 4.28 | +0.05 ± 0.11, perhaps 1% slower |
  | Dead or Alive 1 | 4 | 3.40 → 3.44 | +0.04 ± 0.04, within the error |
  | Ninja Gaiden Black | 4 | 4.83 → 4.85 | +0.02 ± 0.04, within the error |
  | Ninja Gaiden (2004) | 4 | 2.28 → 2.33 | +0.05 ± 0.03, within the error |
  | Tenchu 3 | 4 | 6.92 → 6.86 | -0.06 ± 0.03, not slower |
- **Freeze fixes**: in the comparison above, 1.2.1 froze once in 9 runs of Xtreme, in the sound library's error stop; 1.2.2 did not in 9 runs. That is too few to prove it fixed. Also 65 starts, and 12 minutes each of Dead or Alive 3 and Xtreme, without a standstill.
- **Controllers**: tested only with controllers simulated in software. They work in Ninja Gaiden (2004), Dead or Alive 1 and 3, Xtreme and Tenchu 3, and a second one joins a fight in Dead or Alive 1 and 3. This version has not been tried with real controllers, Tenchu 3 with two players and rumble included; please tell us if something is wrong.
- **Driver reset**: a new device forced in a match: the old one fully released, the picture back.
- **Deleting an account**: on a copy of a two-account console, the first deleted. The Xbox Live dashboard reads the other
  and lists it as its one account. A name not there, or deleted twice, answers "missing"; with the dashboard open it answers
  "busy". Pictures in both languages.
- **Scenes players reported**: the garbled Bass Island cut compared (garbled with the fix off, right with it on); scene changes in Dead or Alive 2, Dead or Alive 3 and Ninja Gaiden Black compared the same way, nothing wrong.

### Not done yet

- Dead or Alive 3 US and Xtreme use older DirectSound builds whose HRTF tables the port doesn't find, so their 3D sounds are
  panned between the speakers rather than 3D-filtered as on the console.
- Linux / Steam Deck (Wine): thread priorities usually can't be changed there, so the fix for the cut-ins on the sound threads may have no effect; not tested on Wine.
- Tenchu: online play on the Japanese and European discs not tested; no shader seed; no key art in the launcher.
- Merging two consoles' accounts when moving in; finding old folders at start.
- Dead or Alive 3's US build and its Japanese and Asian builds do not take each other's saves (the same on an Xbox when
  changing discs): back the saves up on the Saves page before changing. The European build is not affected.
- Dead or Alive 2 Ultimate's `system.dat` is not re-signed.
- Xtreme: reports of ghosting on Niki Beach at night and of a crease in a ponytail. The cause is not confirmed; nothing changed in this version.

Please send the `logs` folder with any report.

## Package

| File | Size | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.2.2-win32.zip` | 6,313,787 bytes | `dd0d2bc120aae2f4114b4917924172d416491d7d382a891f3fdb2b9bbf81ba02` |
| `xbox-og-ninja-x-doa-pc-launcher-1.2.2-win32-symbols.zip` (debug symbols, only to read crash reports; players don't need it) | 22,954,789 bytes | `c76f77a0b7274505a21df922c4e79d0039b409033e463a4ee822e1c50459673b` |

Unzip and run `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`. No game data is included.

Author: bilibili 哈雅布撒 (QQ: 2682557218)
