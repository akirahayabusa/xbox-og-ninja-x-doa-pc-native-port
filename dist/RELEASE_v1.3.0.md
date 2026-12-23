初代 Xbox《忍者龙剑传》《死或生》《天诛》三个系列共七作的非官方 Windows 原生移植，一个启动器、一个包。**1.3.0**。

## 1.3.0：实验性的「主机线程顺序」；正在存档时关窗口会先等存完；一批防出错的修正

从 1.2.6 或更早升级：解压覆盖原文件夹即可。存档、设置、已转换的音乐缓存都不受影响。

### 主机线程顺序（实验性，默认关闭）

- 在「开始游戏」页，七作共用一个开关，下次启动游戏时生效。关闭时，游戏线程的运行方式和 1.2.6 一样。
- **它做什么**：Xbox 只有一个处理器，哪条游戏线程先跑由主机内核决定。移植版一直是交给 Windows 决定。打开后，同一时刻只让一条游戏线程运行，下一条是谁按主机内核的规则定，不受其他程序的优先级影响。
- **什么时候试**：平时建议关。如果你遇到过游戏卡死，可以打开试试，**不保证有用**：我们没有重现过玩家报告的卡死，也没有证据说它们就是线程顺序造成的。
- **试验里看到的好处**：故意让另一个程序以高优先级占住游戏那颗 CPU，死或生 1 在 1.2.6 上掉到正常速度的 11%–64%，打开后保持 100%；沙滩排球的载入阶段也一样，1.2.6 明显变慢，最重的一档完全停住，打开后和没有干扰时相同（每种情况只测了一局）。对方用 Windows 最高一级（TIME_CRITICAL）时，开和关一样会停住，没有改善。真实的程序很少这样做。
- **代价**：没有测到游戏变慢，迟到的帧数和关闭时一样。每帧平均用时的变化在 −0.13 到 +0.33 毫秒之间，集显上多数略增；最慢的 1% 帧多数更短，黑之章长约 1 毫秒。
- 「CPU 核心分配」为自动分配时不起作用。
- 开发中有过一次：打开后启动《忍者龙剑传》2004，开机时有一条线程等了 2 秒才轮到，之后游戏照常运行。原因没有查清。另有两次是低优先级的线程等高优先级的，这是主机本来的规则。后来又开机 510 次（300 次着色器缓存大多已有内容，210 次缓存全空），两种都没有再出现，但不能说已经解决。

### 存档

- **正在写存档时关窗口，会先等它写完**：存档文件 0.5 秒没有变动才退出，最多等 3 秒；再关一次就立刻退出。这是预防，我们没有见过因此损坏的存档。
- 迁移旧版本的联网主机时，复制到一半失败会退回原样；这里原来的主机存进单独的文件夹，不再覆盖更早留下的那份。
- 「重建主机」改名留下的旧文件不再覆盖更早的 `.old`，依次叫 `.old2`、`.old3`。

### 其他修正

发版前把整个项目的代码从几个方向普查了一遍（玩家会走到的路径、出错时怎么办、坏文件和网络数据、长时间运行、静态分析）。下面这些大多是读代码发现的，不是玩家报告的：

- **显存不够时会说明原因**：渲染倍数和抗锯齿开得很高、画面缓冲建不出来时，以前直接崩溃，现在弹窗说明并正常退出；错误弹窗也不会再被全屏的游戏窗口挡住。
- **死或生 3 的日志不再越写越大**：以前每小时约 27 MB。
- 显示驱动报来的画面计数倒退时，画面不会再停住。
- 麦克风在游戏中被拔掉：转为静音，以前游戏的录音会一直等下去。
- 声音流和耳麦停止时，没通知完的包当场通知，不会在停止之后才来。
- 游戏把主机内存用完时，建贴图、缓冲和声音会照原版返回失败，以前返回一个没有内容的。
- 联网驱动取消了的后台任务不会再执行；网络收到异常数据时，占用的内存有上限。
- 启动器：删除文件夹时遇到指向别处的链接只删链接；镜像比回收站大时会先问，不直接永久删除；损坏的镜像不会让它占用大量内存或把文件写到文件夹外面。
- 设置文件和更新文件先确保写到硬盘再替换旧的；硬盘满时不留下半个文件。

### 测试

- **关闭时的速度**：和 1.2.6 发布版相比没有变慢。高画质（集显 4 倍、独显 8 倍渲染，16 倍各向异性），七作各三局（独显上 1.2.6 的死或生 1、3 各只有两局有数据）：游戏速度和迟到的帧数在误差内相同，平均帧时间差 −0.18 到 +0.22 毫秒，最大的两个都是死或生 3，它每局的对战画面不同，绘制次数也不同。
- **打开时的速度**：同一组对照，见上面的「代价」。
- **正确性**：用发布包里的程序，手头有的每个游戏版本和附带的街机、FC、SFC 程序都能开机，没有故障；七作进入游戏或自动演示后，把显卡设备重建两次、重置一次，画面都能继续（「主机线程顺序」开和关各一遍）。另外七作开和关各跑一局，截图对比没有发现画面问题。
- **长时间运行**：打开「主机线程顺序」，七作各 25 分钟，没有卡住，也没有崩溃。黑之章和死或生 3 与 1.2.6 并排各跑 50 分钟，内存涨得一样多。
- 启动器的九个页面（七作、中英文）和 1.2.6 逐像素对比，变化只有「开始游戏」页的新开关（上面几行为它挪紧了一点）和版本号。
- 迁移、重建主机、删文件夹、读损坏的镜像、显存不足的弹窗：都人为造出出错的情况测过。

### 没有测过的

- 玩家报告的卡死没有重现过，所以不知道「主机线程顺序」对它们有没有用。
- 下面几项只读过代码：断电时的写盘次序、硬盘满时的更新、主机内存用完、拔掉麦克风、异常的网络数据、显示驱动的计数倒退、镜像比回收站大时的询问。
- 联网这次没有实测，包括忍者龙剑传 2004 的联网下载程序。
- Linux / Steam Deck（Wine）没有测。
- 没有单独测过分性能核与能效核时的差别。

### 还没做到的

- 黑之章开着不动，内存每小时涨约 45 MB（1.2.6 也一样），来源还没查清。
- 有玩家报告 Windows Defender 把「Tenchu Return from Darkness.exe」当作病毒删除，原因还没找到。
- 玩家报告的死机：不能保证不再发生。如果遇到，请把 `logs` 文件夹发给我们，并说明「主机线程顺序」是开还是关。
- 沙滩排球：夜间 Niki 海滩的残影、马尾折痕，原因没有确认。
- 真手柄和震动没有测。

## 发布包

| 文件 | 大小 | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.3.0-win32.zip` | 6,501,917 字节 | `74929d9b3c84ca5c5a8fb1b28088e07ca8ce267aec33150f1515ed61a20e7398` |
| `xbox-og-ninja-x-doa-pc-launcher-1.3.0-win32-symbols.zip`（调试符号，只用来看崩溃报告，玩家不需要） | 27,564,822 字节 | `f13cc3584ff047b419d5263ce7a776dfbcbc3004d1b40dd98eca22fb86ee98e2` |

解压后运行 `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`。不含任何游戏数据。

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

Unofficial native Windows port of seven original Xbox games from three series (Ninja Gaiden, Dead or Alive, Tenchu): one launcher, one package. **1.3.0**.

## 1.3.0: an experimental "Console thread order"; closing the window waits for a save being written; a set of preventive fixes

Upgrading from 1.2.6 or earlier: unzip over the old folder. Saves, settings and the converted music cache stay as they are.

### Console thread order (experimental, off by default)

- One switch for all seven games on the Play page; it takes effect the next time a game starts. Off, the game's threads run as in 1.2.6.
- **What it does**: the Xbox has one processor, and its kernel decides which game thread runs first. The port has always left that to Windows. On, only one game thread runs at a time and the console kernel's rules choose the next one, whatever the priorities of other programs.
- **When to try it**: best left off. If a game has frozen on you, try it, **without any promise**: we have not reproduced the freezes players reported, and have no evidence that thread order causes them.
- **What our experiment showed**: with another program deliberately holding the game's CPU at a high priority, Dead or Alive 1 fell to 11-64% of its normal speed on 1.2.6 and stayed at 100% with the option on; the same in Xtreme's loading, where 1.2.6 slowed down clearly and stopped at the heaviest setting, and with it on ran as without the other program (one run of each case). Against a program at Windows' very top level (TIME_CRITICAL) the game stops with it on or off: no gain there. Real programs seldom do this.
- **Cost**: no slowdown was measured, and late frames are the same as with it off. The average frame time changed by -0.13 to +0.33 ms, mostly a little up on the integrated GPU; the slowest 1% of frames are shorter in most games and about 1 ms longer in Black.
- It has no effect while CPU cores is Automatic.
- Seen once during development: with it on, one thread of Ninja Gaiden (2004) waited 2 s for its turn while the game started; the game then ran on normally. The cause was not found. Two more times a low thread waited for higher ones, which is the console's own rule. Neither was seen in 510 later starts (300 mostly with a filled shader cache, 210 with an empty one), which does not prove it gone.

### Saves

- **Closing the window while a save is being written now waits for it**: the game ends once the save files have been left alone for 0.5 s, after 3 s at most; closing it again ends it at once. This is a precaution: we have not seen a save damaged this way.
- Moving in an older version's online console goes back to how it was if the copy fails half way; the console that was here is kept in a folder of its own and no longer replaces one kept earlier.
- The files Rebuild keeps no longer replace an earlier `.old`: they become `.old2`, `.old3`.

### Other fixes

Before this release the whole project's code was surveyed from several sides (what players do, what happens on errors, damaged files and network data, long runs, static analysis). Most of these were found by reading the code, not reported by players:

- **Out of video memory is explained**: when the picture buffers cannot be made at a very high render scale and anti-aliasing, the game crashed; now a message says why and it exits cleanly. Error messages are no longer hidden behind a fullscreen game.
- **Dead or Alive 3's log no longer grows without end**: it was about 27 MB an hour.
- The picture no longer stands still when the display driver's frame counter jumps back.
- A microphone unplugged during a game turns to silence; before, the game's recording would wait for ever.
- When a sound stream or the headset is stopped, what was not yet reported is reported then, not after the stop.
- When a game uses up the console's memory, creating textures, buffers and sounds fails as on the console; before, it got an empty one.
- A background task the network driver has cancelled no longer runs; memory taken for abnormal network data is limited.
- Launcher: deleting a folder removes a link inside it, never what the link leads to; an image too large for the Recycle Bin is asked about, not deleted for good; a damaged image can no longer make it take a lot of memory or write outside its folder.
- Settings and update files are on the disk before they replace the old ones; a full disk leaves no half-written file.

### Tests

- **Speed, off**: no slower than the released 1.2.6. At high quality (4x render scale on the integrated GPU, 8x on the dedicated one, 16x anisotropic), three runs of each game (1.2.6 on the dedicated GPU: two runs with data for Dead or Alive 1 and 3): game speed and late frames are the same within noise, and the average frame time differs by -0.18 to +0.22 ms; both extremes are Dead or Alive 3, whose fights, and so the number of draws, differ from run to run.
- **Speed, on**: the same comparison; see Cost above.
- **Correctness**: with the package's programs, every edition at hand and the bundled arcade, FC and SFC programs booted without a fault. With each of the seven games in play or in its demo, the graphics device was made anew twice and reset once, and the picture went on, with Console thread order off and on. Each game was also run once with it off and once on; the screenshots showed no picture fault.
- **Long runs**: with Console thread order on, each of the seven games ran 25 minutes without a stall or a crash. Black and Dead or Alive 3 ran 50 minutes beside 1.2.6: memory grew equally.
- The launcher's nine pages (seven games, both languages) were compared with 1.2.6's pixel by pixel: the only changes are the new switch on the Play page, the lines above it set a little closer to make room, and the version number.
- Moving in and rebuilding a console, deleting folders, damaged images and the out-of-video-memory message were tested with failures made on purpose.

### Not tested

- The freezes players reported were never reproduced, so we do not know whether Console thread order helps with them.
- Only read, not tried: write order at a power cut, updating with a full disk, the console's memory used up, unplugging a microphone, abnormal network data, the display driver's counter jumping back, the question for an image larger than the Recycle Bin.
- Online play was not tried this time, nor Ninja Gaiden (2004)'s online downloader.
- Linux / Steam Deck (Wine) not tested.
- Processors with performance and efficiency cores: the difference between them was not measured separately.

### Not done yet

- Black left running gains about 45 MB of memory an hour (1.2.6 too); the source is not found yet.
- A player reports Windows Defender deleting "Tenchu Return from Darkness.exe" as a virus; the cause is not found.
- Freezes players reported: no promise they are gone. If one happens, please send us the `logs` folder and say whether Console thread order was on.
- Xtreme: the ghosting on Niki's beach at night and the ponytail crease, cause not confirmed.
- Real gamepads and rumble not tested.

## Package

| File | Size | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.3.0-win32.zip` | 6,501,917 bytes | `74929d9b3c84ca5c5a8fb1b28088e07ca8ce267aec33150f1515ed61a20e7398` |
| `xbox-og-ninja-x-doa-pc-launcher-1.3.0-win32-symbols.zip` (debug symbols, only to read crash reports; players don't need it) | 27,564,822 bytes | `f13cc3584ff047b419d5263ce7a776dfbcbc3004d1b40dd98eca22fb86ee98e2` |

Unzip and run `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`. No game data is included.

Author: bilibili 哈雅布撒 (QQ: 2682557218)
