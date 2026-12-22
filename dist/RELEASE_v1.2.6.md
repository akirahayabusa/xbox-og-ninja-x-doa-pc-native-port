初代 Xbox《忍者龙剑传》《死或生》《天诛》三个系列共七作的非官方 Windows 原生移植，一个启动器、一个包。**1.2.6**。

## 1.2.6：别的主机的死或生档案重签后能读了；沙滩排球「光盘有问题」少多了；启动器说明整理

从 1.2.5 或更早升级：解压覆盖原文件夹即可。存档、设置、已转换的音乐缓存都不受影响。

### 一键重签

- **死或生 1、2 终极版：别的 Xbox 或 xemu 做的玩家档案，重签后能读了**。以前重签完进游戏还是显示「This profile appears to be damaged」。原因是档案（`ups.dat`）除了签名，内容还用做档那台主机的网卡地址加了密，以前只改了签名。现在重签时会先找出那台主机的地址（每份约十几秒到两分钟，状态栏显示进度），再换成这台电脑的地址重新加密、签名。游戏进度不变，改之前照旧先自动备份。
- 找地址在后台进行，启动器不会卡住。进行中不能开始游戏、换游戏或做别的存档操作；中途关掉启动器就停止，不写任何文件。找不到地址的档案保持原样不改，状态栏会写出来。
- 死或生 1 终极版的页面以前只重签 `doasave.sav`，现在两作共用的玩家档案和对战记录也一起重签。
- **天诛 3 有一键重签了**。它的存档（`saved game.dat`）也带签名，以前没有这个按钮，别的主机的存档导入后可能显示损坏。
- 七作所有版本的存档签名方式重新逐个核对了一遍（见下面「测试」），其他作品没有发现问题。

### 沙滩排球

- **「There's a problem with the disc」出现得少多了**：移植版读文件比主机快，游戏的读盘程序有时在同一瞬间看到读完，就当成光盘出错。现在等发起读取的线程真正等待过以后，才告诉它读完，和主机上的顺序一样。所有游戏都按这个顺序。
- 代价：沙滩排球开机慢约 0.4 秒。别的游戏没有测到变化（见「测试」）。
- 不能保证完全不再出现：Windows 把游戏的 CPU 时间长时间让给别的程序时，仍可能出现。遇到的话请把 `logs` 文件夹发给我们。
- 如果这一改动带来问题，可以在启动参数里加 `--reads-as-host` 换回旧的做法。

### 启动器的说明文字

- **同样的话只写一次**：七作共用的说明（联网、DNS、主机设置、注册步骤、备份、导入、安装、存档位置、法律声明等）以前每个系列抄一份，改一处常漏另一处。现在每句只写一次，每个用到的地方显示同一份；跟着游戏特性变的部分（两套键盘、几个手柄口、画面比例、联网与语音）按游戏自动拼上。
- **更新失败删 `$t` 的说明**放的位置统一了：显示在会联网的游戏的「联网」说明、更新包和飓风包的说明里；以前死或生写在注册步骤里，连不能联网的死或生 3、沙滩排球也显示，现在不会了。注册步骤七作完全一样，游戏里怎么进联网菜单交给玩家自己看。
- 通读时改正的：
  - 天诛 3 英文的默认键位说明后半句不见了（玩家 2 的方向键、换道具、右摇杆），补回。
  - 「60 Hz 全屏」说明里的“从 2.3 起”是忍者龙剑传旧版的版本号，去掉。
  - 安装完成的提示和忍者龙剑传两作的镜像说明说“写入的文件核对无误”，实际写完只核对游戏程序的 SHA-256（七作一样），改成如实的说法。
  - 天诛 3 导入存档说明的英文写的是“可能会核对签名”，实际一定会核对（中文本来就对），英文改正。
  - 「游戏正在运行」的提示以前只列了备份、还原、导入，其实迁移、删除重复存档也会出现，改成不列举的一句。
- 删掉的各作句子：天诛 3 联网说明里游戏内 XBOX LIVE 菜单的走法；天诛 3 手柄口说明里“谁是 1P、按 START”的走法和“双人合作和双人对战每人一个手柄”；死或生、天诛 3 的特效和分辨率说明里在忍者龙剑传上量的数字。
- 英文说明的引号、撇号统一成弯引号。
- 构建时自动检查：同一句长句在源码里写了两遍就停下。

### 测试

- **你给的死或生 2 存档**（别的主机做的，地址 00:50:F2:CF:8E:EB）：用副本测试。原样进游戏显示档案损坏；重签后进游戏，档案正常读出，直接到 MODE SELECT。原件没有动过。
- **重签对得上每个游戏自己的签名**：拿十份游戏自己写的存档（黑之章、2004 的系统存档和进度存档，死或生 1 终极版存档、终极版玩家档案和对战记录，死或生 3，沙滩排球），把签名改乱当作别的主机的，重签后十份都和游戏原来写的逐字节相同。
- **逐个版本查了游戏代码**里写存档签名的地方：黑之章七个版本、2004 美版 / 欧版 / 日本体验版、死或生 Ultimate 光盘版和更新版、死或生 3 美 / 欧 / 日 / 亚、沙滩排球、天诛 3 日 / 美 / 英 / 法。死或生 3 美版的存档本来就不签名；2004 日本体验版不签名存档。
- 自动测试：死或生档案的加密来回、找地址、找不到地址时不改文件、带空格的文件名。
- **每个游戏版本逐个开机**：用发布包里的程序，七作各版本和附带的街机、FC、SFC 程序都没有故障。附带的街机版和 SFC 版另外按黑之章菜单真实交给它们的启动信息开机截图，画面和 1.2.5 完全一样。
- **说明文字**：整理前后，七作中英文全部 749 条说明逐条对比，变化都在上面列出的范围内；启动器 2100 张截图检查，没有放不下的文字。
- **速度没有变慢**：核显、高画质（4 倍渲染、16 倍各向异性），七作各跑两次，新旧两版对比：迟到的帧数和游戏速度完全相同，平均帧时间的差别在误差内。死或生 3 两次都慢 0.2–0.37 毫秒，是两次对局的画面不同（每帧绘制 346 到 461 次不等），每次绘制的耗时没有变多。

### 没有测过的

- 天诛 3 的重签只核对了游戏代码和自动测试，没有用真实的天诛 3 存档测过（手边没有）。
- 死或生 3 欧版、日版的重签只核对了代码，没有游戏写出的存档可以对照（亚洲版有，测过）。
- 死或生 1 终极版读取重签后的玩家档案没有在游戏里实测（和 2 终极版是同一个文件、同一种加密，2 终极版测过）。
- 启动器界面里重签时的进度显示只做了自动测试，没有人手动点过。
- Linux / Steam Deck（Wine）没有测：读盘修正在 Wine 上改用另一种判断，没有实测。

### 还没做到的

- 有玩家报告 Windows Defender 把「Tenchu Return from Darkness.exe」当作病毒删除，原因还没找到。
- 玩家报告的死机：这一版没有新的进展，也不能保证不再发生。如果遇到，请把 `logs` 文件夹发给我们。
- 沙滩排球：夜间 Niki 海滩的残影、马尾折痕，原因没有确认。
- 真手柄和震动没有测。

## 发布包

| 文件 | 大小 | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.2.6-win32.zip` | 6,455,272 字节 | `adad9f3991d4d75f79f6da8312d5293c2c7c1b430b2849288b12ddbc8c35d9f7` |
| `xbox-og-ninja-x-doa-pc-launcher-1.2.6-win32-symbols.zip`（调试符号，只用来看崩溃报告，玩家不需要） | 27,444,936 字节 | `a8840bf3d15797aecb1094b4ddd742a2b013a91c0837d7c38f9b84a508055169` |

解压后运行 `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`。不含任何游戏数据。

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

Unofficial native Windows port of seven original Xbox games from three series (Ninja Gaiden, Dead or Alive, Tenchu): one launcher, one package. **1.2.6**.

## 1.2.6: Dead or Alive profiles from other consoles load after re-signing; Xtreme's "problem with the disc" much less likely; the launcher's help tidied

Upgrading from 1.2.5 or earlier: unzip over the old folder. Saves, settings and the converted music cache stay as they are.

### Re-sign saves

- **Dead or Alive 1 and 2 Ultimate: profiles made on another Xbox or in xemu load after re-signing.** Before, the game still said "This profile appears to be damaged". The profile (`ups.dat`) is, besides signed, encrypted with the network address of the console that made it, and only the signature was changed. Now the re-sign first finds that console's address (about ten seconds to two minutes per profile, its progress on the status line), then encrypts the profile again with this PC's address and signs it. The game's progress stays as it is; the saves are backed up first, as before.
- The search runs in the background: the launcher does not freeze. Meanwhile no game can be started or switched to and no other save action runs; closing the launcher stops it, with nothing written. A profile whose address cannot be found is left as it was, and the status line says so.
- 1 Ultimate's page re-signed only `doasave.sav`; it now re-signs the profiles and battle records both games share too.
- **Tenchu 3 has a re-sign now.** Its save (`saved game.dat`) is signed too; there was no button, and a save from another console could show as damaged after importing.
- How every build of the seven games signs its saves was checked again, one by one (Tests below); nothing else was wrong.

### Xtreme Beach Volleyball

- **"There's a problem with the disc" is much less likely**: the port read files faster than a console, and the game's disc reader sometimes saw a read finish in the same instant and took it for a disc error. Now a read is reported done only after the thread that started it has really waited, in the console's order. All games use this order.
- Cost: Xtreme boots about 0.4 s later. No change was measured in the other games (Tests).
- Not guaranteed gone: when Windows gives the game's CPU time to other programs for long, it can still happen. If it does, please send us the `logs` folder.
- If this change causes trouble, add `--reads-as-host` to the launch arguments to go back to the old way.

### Launcher help text

- **The same words are written once**: what all seven games share (online, DNS, console settings, the registration steps, backups, importing, installing, where saves go, the legal note) was copied for each series, and a fix often reached one copy only. Each sentence is now written once and every place that needs it shows the same one; what depends on the game (two keyboard players, how many pad ports, the aspect choices, online and voice) is joined in for each game.
- **Deleting `$t` after a failed update** now shows in the same places for every game: the Online help of the games that go online, and the title update and Hurricane Packs helps. Dead or Alive had it in the registration steps, and showed it even in Dead or Alive 3 and Xtreme, which never go online. The registration steps are the same for all seven games; how to reach each game's online menu is left to the game.
- Fixed while reading every text:
  - Tenchu 3's English default keys had lost their second half (player 2's arrows, items and right stick); restored.
  - The "60 Hz in fullscreen" help said "since 2.3", an old Ninja Gaiden version number; removed.
  - "Installed; the written files check out" and Ninja Gaiden's image helps claimed more than is checked: after an install the game programs' SHA-256 is checked, the same in all seven games. Now said so.
  - Tenchu 3's import help said in English the game "may" check the signature; it does (the Chinese was right).
  - "The game is running" listed backing up, restoring and importing, but also shows for moving in and removing a duplicate save; now one sentence that lists nothing.
- Removed per-game sentences: Tenchu 3's walk through the in-game XBOX LIVE menu; Tenchu 3's "who is player 1, press START" in the pad ports help and "in co-op and versus each player has a controller"; Ninja Gaiden's measurements in Dead or Alive's and Tenchu 3's effects and resolution helps.
- English quotes and apostrophes are curly throughout.
- The build stops when a long sentence is written twice in the source.

### Tests

- **The Dead or Alive 2 save you sent** (made on another console, address 00:50:F2:CF:8E:EB), on a copy: as it was, the game said the profile was damaged; after the re-sign it loaded and went straight to MODE SELECT. The original was not touched.
- **The re-sign matches each game's own signatures**: ten saves the games wrote (Black's and 2004's system and progress saves, 1 Ultimate's save, Ultimate's profile and battle records, Dead or Alive 3, Xtreme), their signatures scrambled as another console's, came back byte for byte as the games wrote them.
- **Each build's code was checked** where it signs saves: Black's seven builds, 2004 US / European / Japanese demo, Dead or Alive Ultimate disc and title update, Dead or Alive 3 US / European / Japanese / Asian, Xtreme, Tenchu 3 Japanese / US / UK / French. The US Dead or Alive 3 never signs its save; the 2004 Japanese demo signs no save.
- Automated tests: the profile's encryption round trip, finding the address, a file no address opens left alone, a file name with a space.
- **Every build booted**: with the package's programs, every build of the seven games and the bundled arcade, FC and SFC programs ran without a fault. The bundled arcade and SFC programs were also started with the launch data Black's menu really gives them and screenshotted: the same picture as 1.2.5.
- **Help texts**: all 749 texts of the seven games in both languages compared, before and after, one by one: every change is one listed above; 2100 launcher screenshots checked, no text that does not fit.
- **No slowdown**: on the integrated GPU at high quality (4x render scale, 16x anisotropic), all seven games twice each, old against new: the late frames and the game speed are exactly the same, and the average frame time differs within noise. Dead or Alive 3 was 0.2-0.37 ms slower both times because the fights differed (346 to 461 draws a frame); the cost of each draw did not grow.

### Not tested

- Tenchu 3's re-sign was checked against the game's code and automated tests only, not with a real Tenchu 3 save (none at hand).
- Dead or Alive 3's European and Japanese re-sign was checked against the code only, with no save the game wrote to compare (the Asian one was).
- 1 Ultimate reading a re-signed profile was not tried in the game (the same file and encryption as 2 Ultimate, which was).
- The launcher's progress display during a re-sign was tested automatically only; nobody clicked through it.
- Linux / Steam Deck (Wine) not tested: the read fix uses another check under Wine, not tried.

### Not done yet

- A player reports Windows Defender deleting "Tenchu Return from Darkness.exe" as a virus; the cause is not found.
- Freezes players reported: nothing new in this version, and no promise they are gone. If one happens, please send us the `logs` folder.
- Xtreme: the ghosting on Niki's beach at night and the ponytail crease, cause not confirmed.
- Real gamepads and rumble not tested.

## Package

| File | Size | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.2.6-win32.zip` | 6,455,272 bytes | `adad9f3991d4d75f79f6da8312d5293c2c7c1b430b2849288b12ddbc8c35d9f7` |
| `xbox-og-ninja-x-doa-pc-launcher-1.2.6-win32-symbols.zip` (debug symbols, only to read crash reports; players don't need it) | 27,444,936 bytes | `a8840bf3d15797aecb1094b4ddd742a2b013a91c0837d7c38f9b84a508055169` |

Unzip and run `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`. No game data is included.

Author: bilibili 哈雅布撒 (QQ: 2682557218)
