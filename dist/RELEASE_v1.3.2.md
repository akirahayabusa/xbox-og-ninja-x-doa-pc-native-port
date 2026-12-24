初代 Xbox《忍者龙剑传》《死或生》《天诛》三个系列共七作的非官方 Windows 原生移植，一个启动器、一个包。**1.3.2**。

## 1.3.2：修正 1.3.1 读文件有时等得太久，死或生系列少占内存

从 1.3.1 或更早升级：解压覆盖原文件夹即可。存档、设置、已转换的音乐缓存都不受影响。用 1.3.1 的建议更新。

### 读盘

- **1.3.1 带来的问题：读文件有时等得太久**。1.3.1 为了修好沙滩排球的光盘错误，让游戏等其他线程也继续运行过，才知道文件读完了。但它有时会去等游戏里优先级最低的线程，那条线程一直轮不到运行，读盘就一直等着。
- 现在只等会先运行的线程，不再等轮不到的那条。七作都用这条规则。
- 八个游戏同时运行时，等得最久的一次：

  | | 1.3.1 | 1.3.2 |
  |---|---|---|
  | 死或生 2 | 2.19 秒 | 0.04 秒 |
  | 死或生 1（第一次读取） | 1.12 秒 | 0.21 秒 |
  | 死或生 3 欧版（第一次读取） | 0.85 秒 | 0.002 秒 |
  | 沙滩排球 | 0.70 秒 | 0.13 秒 |

  这是故意让电脑很忙的测试。跑得更久时，1.3.2 仍有个别读取等得较久：七个游戏同时玩 35 分钟，最长 0.21 秒，平均不到 0.001 秒。只开一个游戏时（集显高画质，七作，死或生 3 测了美版和欧版，各 90 秒），1.3.2 没有一次超过 0.02 秒；1.3.1 只量过死或生 3 一局，最长 0.08 秒。没有玩家报告过这个问题，我们也没有量过玩的时候能不能察觉。
- **沙滩排球的光盘错误和死或生 3 的开机黑屏没有回来**：故意让主线程在那个时刻停一下，两作（死或生 3 四个版本，「主机线程顺序」开和关）共 24 局没有出错；最终发布的程序又测 12 局，也没有出错。同一个程序关掉这条规则，沙滩排球每次都出错（共 4 局）。

### 内存

- **死或生 2、3 玩得越久占用越多**：游戏每换一场就用一批新贴图，有的场次还把影子画到新的地方，移植程序一直留着旧的。现在：
  - 留着的贴图超过 256 MB 时，放掉一分钟没有用过的，再用到时重新做一次。
  - 影子之类的画面，一分钟没有用过、游戏又已经把那块内存改作别用的，也放掉。
- **死或生 1 有些人物上场就涨**（英特尔集显上量到）：游戏随镜头距离不断换一个深度数值，显卡驱动把每个数值都另存一份。现在相近的数值合成一个。用 Jann Lee 打两分半钟，这部分内存从多占 33 MB 变成多占 9 MB。暂停在同一画面对比，每张约 69 万像素里最多 37 个有很浅的差别。RTX 3060 上没有量到这种上涨。
- **死或生 1 玩过以后启动变慢**：同一个原因让启动时要预先画的记录越积越多。拿玩了半小时留下的记录启动，第一次显示从约 1.8 秒变成约 1.1 秒（英特尔集显）。旧记录会自动合并，不用自己删。
- 前两条的规则七作都用。这次修正是给上涨封顶，刚开始半小时占用和以前差不多：死或生 2 单独连放 75 分钟演示（集显，默认画质），前 45 分钟从约 400 MB 涨到约 690 MB，贴图到 256 MB 后开始放掉旧的，最后 30 分钟停在 690 到 745 MB 之间。死或生 3 和沙滩排球连放 24 分钟，约 640 MB 和 530 MB，还没有到上限。死或生 3 贴图上限 256 MB 与不设上限各跑 15 分钟，帧时间看不出差别（集显，渲染 4 倍，各向异性 16，各一次）。

### 更正

- 1.3.1 的说明写黑之章的内存「现在约 32 KB」（每分钟），说得太肯定：单独跑 25 分钟，第 10 分钟以后看不出在涨。1.3.1 发布页上的这句话已经改过。

### 测试

- 内存：修正前先查了七作：脚本按键玩 35 分钟，七作都没有持续上涨；自带演示 25 分钟，死或生 1、2、3 和沙滩排球一截一截地涨，黑之章、忍龙 2004、天诛基本不涨。集显，默认画质，按键是脚本盲按的，不一定走遍所有画面。
- 速度，和 1.3.0 比：高画质下七作的游戏速度和超时帧数都没有变化，集显（`--scale 4 --aniso 16`）和独显（`--scale 8 --aniso 16`）各两轮，天诛在集显上六轮。
- 显卡设备重建和重置、3D 声音的数据表（1.3.1 没有重测）：七作和 22 个游戏程序都通过。忍龙 2004 有一次因为截图时还在装载而没测成，重测通过。
- 用这次发布的程序开机：黑之章和忍龙 2004 的全部支持版本（含附带的街机、FC 等小游戏）、死或生 1、2、死或生 3 四个版本、沙滩排球、天诛（美、欧、日）都没有报错。

### 没有测过的和已知限制

- 八个游戏同时运行时，死或生 1、2 的最长等待仍比关掉这条规则时长（0.21 秒对 0.0004 秒、0.04 秒对 0.002 秒）；这是修好光盘错误的代价。
- 玩家报告的其他卡死没有重现过，不能说这次修好了它们。如果遇到，请把 `logs` 文件夹发给我们，并说明「主机线程顺序」是开还是关。
- NVIDIA 显卡上，显卡驱动会慢慢多占内存（死或生 3 每小时约 55 MB），原因没有查清。按量到的剩余空间，要连续玩约 60 小时才会用完。
- Linux / Steam Deck（Wine）、联网、真手柄和震动没有测。
- AMD 显卡没有测。死或生 1 有两名会触发上涨的人物没有截图比对；死或生系列的内存只在集显上量过长时间。

## 发布包

| 文件 | 大小 | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.3.2-win32.zip` | 6,520,430 字节 | `7d8e5b6e8bf2f5313d45291f147cde886a5bb7be13ca9c2b825a62dc36070cae` |
| `xbox-og-ninja-x-doa-pc-launcher-1.3.2-win32-symbols.zip`（调试符号，只用来看崩溃报告，玩家不需要） | 27,431,140 字节 | `306382ccdad04b03397a54d2cccb2abf0e01252f015c56c66f80fd87b3fffbf0` |

解压后运行 `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`。不含任何游戏数据。

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

Unofficial native Windows port of seven original Xbox games from three series (Ninja Gaiden, Dead or Alive, Tenchu): one launcher, one package. **1.3.2**.

## 1.3.2: file reads that 1.3.1 sometimes held too long; less memory in the Dead or Alive games

Upgrading from 1.3.1 or earlier: unzip over the old folder. Saves, settings and the converted music cache stay as they are. If you use 1.3.1, we recommend updating.

### Reading files

- **A fault that 1.3.1 brought in: file reads were sometimes held too long**. To fix Xtreme's disc error, 1.3.1 told the game that a file was read only after the game's other threads had gone on too. Sometimes it waited for the game's lowest-priority thread, which got no turn to run, and the read was held all that time.
- It now waits only for the threads that would run first, no longer for one that gets no turn. The rule is the same for all seven games.
- The longest wait with eight games running at once:

  | | 1.3.1 | 1.3.2 |
  |---|---|---|
  | Dead or Alive 2 | 2.19 s | 0.04 s |
  | Dead or Alive 1 (first read) | 1.12 s | 0.21 s |
  | Dead or Alive 3, European (first read) | 0.85 s | 0.002 s |
  | Xtreme Beach Volleyball | 0.70 s | 0.13 s |

  This test keeps the PC busy on purpose. Over longer runs 1.3.2 still holds single reads for longer: up to 0.21 s in 35 minutes with seven games at once, under 0.001 s on average. With one game alone (integrated GPU, high quality, all seven games, Dead or Alive 3 in its US and European editions, 90 s each) no read on 1.3.2 was held over 0.02 s; 1.3.1 was only measured in one run of Dead or Alive 3 (longest 0.08 s). No player reported the fault, and we did not measure whether it can be noticed in play.
- **Xtreme's disc error and Dead or Alive 3's black screen did not come back**: with the main thread paused at that moment on purpose, none of 24 runs of the two games failed (all four editions of Dead or Alive 3, Console thread order on and off). The programs of this release ran 12 more times without a failure. With the rule turned off in the same program, Xtreme failed every time (4 runs).

### Memory

- **Dead or Alive 2 and 3 took more memory the longer they ran**: each new fight brings new textures, some also draw their shadows in a new place, and the port kept all the old ones. Now:
  - when the textures kept come to more than 256 MB, those unused for a minute are let go, and made again if the game needs them;
  - shadows and similar pictures go too, once they are unused for a minute and the game has put something else in their memory.
- **Dead or Alive 1 grew whenever certain fighters were on screen** (measured on Intel integrated graphics): the game keeps changing a depth value with the camera's distance, and the graphics driver stored something for every value. Values close together are now made one. In two and a half minutes of fights with Jann Lee, this memory grew by 9 MB, before by 33 MB. Compared on the same paused picture, at most 37 of about 690,000 pixels differed, all slightly. On an RTX 3060 we measured no such growth.
- **Dead or Alive 1 started more slowly after it had been played**: for the same reason, the records drawn ahead at start piled up. With the records half an hour had left, the first picture now comes after about 1.1 s, before after about 1.8 s (Intel integrated graphics). Old records are merged by themselves; there is nothing to delete.
- The rules of the first two points are the same for all seven games. The change puts a ceiling on the growth; in the first half hour the games take about as much as before. Dead or Alive 2 alone, showing its demos for 75 minutes (integrated GPU, default quality), went from about 400 to about 690 MB in the first 45 minutes; at 256 MB of textures the old ones began to go, and in the last 30 minutes it stayed between 690 and 745 MB. Dead or Alive 3 and Xtreme stood at about 640 and 530 MB after 24 minutes of demos, not yet at the limit. Dead or Alive 3 ran 15 minutes each with the 256 MB limit and with none, and the frame times showed no difference (integrated GPU, render scale 4, anisotropic filtering 16, one run each).

### Correction

- The 1.3.1 notes said Black's memory now grows by about 32 KB a minute. That was more than the measurement shows: in a run of 25 minutes no growth could be seen after the first 10. The sentence on the 1.3.1 page has been corrected.

### Tests

- Memory: all seven games were checked before the fixes. In 35 minutes with buttons pressed by a script none kept growing; in 25 minutes of their own demos Dead or Alive 1, 2, 3 and Xtreme grew step by step, while Black, Ninja Gaiden 2004 and Tenchu hardly did. Integrated GPU, default quality; the script presses blindly, so it did not see every screen.
- Speed against 1.3.0: at high quality, game speed and late frames did not change in any of the seven games: two rounds each on the integrated GPU (`--scale 4 --aniso 16`) and the dedicated one (`--scale 8 --aniso 16`), six for Tenchu on the integrated one.
- Making the graphics device anew and resetting it, and the 3D sound tables (not checked again for 1.3.1): all seven games and 22 game programs passed. One run of Ninja Gaiden 2004 did not count because the game was still loading when the picture was taken; it passed when repeated.
- Started with this release's programs: every supported edition of Black and Ninja Gaiden 2004 (with the small arcade and Famicom games that come with them), Dead or Alive 1 and 2, all four editions of Dead or Alive 3, Xtreme and Tenchu (US, Europe, Japan), without a fault.

### Not tested, and known limits

- With eight games at once, the longest waits of Dead or Alive 1 and 2 are still longer than with the rule turned off (0.21 s against 0.0004, 0.04 against 0.002); that is the price of fixing the disc error.
- The other freezes players reported were never reproduced, so we cannot say this fixes them. If one happens, please send us the `logs` folder and say whether Console thread order was on.
- On NVIDIA cards the graphics driver slowly takes more memory (about 55 MB an hour in Dead or Alive 3); we have not found the cause. By the free space we measured, it would take about 60 hours of continuous play to run out.
- Linux / Steam Deck (Wine), online play, real gamepads and rumble were not tested.
- AMD graphics cards were not tested. Two of the Dead or Alive 1 fighters that cause its growth were not compared in pictures, and the Dead or Alive games' memory was measured over long runs on the integrated GPU only.

## Package

| File | Size | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.3.2-win32.zip` | 6,520,430 bytes | `7d8e5b6e8bf2f5313d45291f147cde886a5bb7be13ca9c2b825a62dc36070cae` |
| `xbox-og-ninja-x-doa-pc-launcher-1.3.2-win32-symbols.zip` (debug symbols, only to read crash reports; players don't need it) | 27,431,140 bytes | `306382ccdad04b03397a54d2cccb2abf0e01252f015c56c66f80fd87b3fffbf0` |

Unzip and run `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`. No game data is included.

Author: bilibili 哈雅布撒 (QQ: 2682557218)
