初代 Xbox《忍者龙剑传》《死或生》《天诛》三个系列共七作的非官方 Windows 原生移植，一个启动器、一个包。**1.2.5**。

## 1.2.5：启动器的说明和实际对上了，设定没存上会告诉你

从 1.2.4 或更早升级：解压覆盖原文件夹即可。存档、设置、已转换的音乐缓存都不受影响。

这一版主要修启动器。游戏的画面、声音和操作没有改动。

### 设定和存档文件夹

- **设定没存上会说**：`hayabusa.ini` 是只读的，或者正被别的程序占用时，以前没有任何提示，改动就丢了。现在会弹出说明，改动留在启动器里，处理好后可以再存一次。
- **写到一半出错不会弄坏原文件**：先写好新文件，再换掉旧的。
- **存档文件夹以反斜杠结尾**（在 `launcher.ini` 里手动写成 `D:\saves\` 这样）：以前后面的启动参数会全部乱掉，现在正常。
- 选显卡时，不再清掉 Windows 图形设置里给游戏程序的其他选项（例如自动 HDR）。
- 「打开存档文件夹」「打开备份」在文件夹还不存在时会先建好，以前点了没反应。

### 防止互相覆盖

- 有游戏、仪表盘或注册程序在运行时，不能从 xemu 导入主机，也不能往已经有文件的文件夹里安装游戏。以前可能互相覆盖。
- 仪表盘或注册程序在运行时，不能再开游戏。

### 说明文字

- 七作的「?」说明按每一作实际的样子重写了一遍，中英文都改了。以前有些作品的说明写的是忍者龙剑传的内容。例如：2004 要在「MASTER NINJA TOURNAMENT」里登录 Insignia，不是「排行榜」；死或生只有 1、2 终极版能联网；天诛 3 只有 4:3 画面。
- 安装、导入、存档出错时，原因用启动器的语言写，不再是英文代码。
- 游戏里的联网提示跟着启动器的语言走，以前只有中文。
- 放不下的文字、列表和确认框现在按内容撑大；页面滚动后，下拉框朝有空间的一边打开。

### 联网

- 对方的网络地址以 .255 结尾时，以前移植版会把发给他的数据当成广播丢掉，现在照常发送。
- 要打开仪表盘、而选好的 xemu 硬盘里没有它时，现在会让你另选文件，以前直接失败。

### 测试

- **每个游戏版本逐个开机**：用发布包里的程序，忍者龙剑传、死或生、天诛 3 的各个版本和附带的街机、FC、SFC 程序，每个跑 20 到 45 秒，都没有故障。
- **在游戏里核对**（新旧两版对比）：黑之章用反斜杠结尾的存档文件夹能开始；死或生 2 从光盘的 default.xbe 切换到游戏本体正常；黑之章 Alt+Enter 切到无边框再退出，下次还是无边框；游戏运行时不能导入，提示是中英文。
- **启动器**：560 张截图自动检查文字有没有放不下，没有发现；新旧两版逐个点击约 2900 次，没有发现新问题（点击是在最后几处排版修改之前做的）。
- Windows Defender 扫描 9 个程序，没有报毒。预先做好的着色器数据和 1.2.4 完全一样。
- 1.2.4 发布时还没跑完的自动检查后来都跑完了，没有发现程序的问题。

### 没有测过的

- 没有人从头到尾完整玩过这一版。
- .255 地址的修正没有实测：手边没有这样的玩家，只核对了代码。
- 死或生 1、2 会用到的一处系统句柄处理有改动，自动运行中没有确认它被用到。
- 没有重测速度：这一版没有改每帧画面的程序。
- 对局中重建显示设备、3D 声音数据这两项检查没有重跑，这一版没有改到它们；2004 的游戏内下载也没有重跑。

### 还没做到的

- 有玩家报告 Windows Defender 把「Tenchu Return from Darkness.exe」当作病毒删除。这里扫描没有报毒，原因还没找到，这一版没有针对它的改动。遇到的话，请把「保护历史记录」里的威胁名称和你用的版本告诉我们。
- 玩家报告的死机：这一版没有新的进展，也不能保证不再发生。如果遇到，请把 `logs` 文件夹发给我们。
- 沙滩排球：夜间 Niki 海滩的残影、马尾折痕，原因没有确认。
- 天诛 3：日版、欧版联网没测。
- 真手柄和震动没有测；Linux / Steam Deck（Wine）没有测。

## 发布包

| 文件 | 大小 | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.2.5-win32.zip` | 6,438,055 字节 | `b44d5d8837152ebc6531db0b7a42801a13cecad70be5f184384e9bb951965d90` |
| `xbox-og-ninja-x-doa-pc-launcher-1.2.5-win32-symbols.zip`（调试符号，只用来看崩溃报告，玩家不需要） | 27,389,714 字节 | `aecb237e457918c3501a4b67d21e92890a2c469d61e959397ed8928d02a22003` |

解压后运行 `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`。不含任何游戏数据。

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

An unofficial native Windows port of seven original-Xbox games of three series, Ninja Gaiden, Dead or Alive and Tenchu:
one launcher, one package. **1.2.5**.

## 1.2.5: the launcher's help matches the games, and settings that could not be saved are reported

From 1.2.4 or earlier: unzip over the old folder. Saves, settings and the converted music cache are not affected.

This version is mostly about the launcher. The games' picture, sound and controls are unchanged.

### Settings and the save folder

- **Settings that could not be saved are reported**: with `hayabusa.ini` read-only or open in another program, changes were lost
  without a word. The launcher now says so and keeps them, so you can save again.
- **A failed write no longer damages the file**: the new file is written first, then takes the old one's place.
- **A save folder ending in a backslash** (written by hand in `launcher.ini`, such as `D:\saves\`) garbled every start option after it. Fixed.
- Choosing a graphics card no longer clears the other options Windows' graphics settings keep for the game (Auto HDR, for example).
- "Open folder" for saves and backups makes the folder if it is not there yet; the button used to do nothing.

### No more overwriting each other

- While a game, the dashboard or the Setup Assistant runs, the console can't be imported from xemu, and a game can't be installed into a
  folder that already holds files. They could overwrite each other before.
- While the dashboard or the Setup Assistant runs, a game can't be started.

### Texts

- The "?" help was rewritten for each of the seven games as it really is, in both languages; some games showed Ninja Gaiden's.
  For example: 2004 signs in to Insignia through MASTER NINJA TOURNAMENT, not Ranking; of the Dead or Alive games only 1 and 2 Ultimate go
  online; Tenchu 3 has a 4:3 picture only.
- Reasons for a failed install, import or save copy are given in the launcher's language, not as English codes.
- The online notices inside the games follow the launcher's language; they were Chinese only.
- Texts, lists and confirmation boxes grow to fit; on a scrolled page, a list opens towards the side with room.

### Online

- Data for a player whose internet address ends in .255 was taken for a broadcast and dropped. It is sent now.
- When the dashboard is needed and the chosen xemu disk does not have it, you can now pick another file; it used to just fail.

### Tests

- **Every game version started**: with the package's own programs, each version of Ninja Gaiden, Dead or Alive and Tenchu 3, and the
  arcade, Famicom and SNES programs that come with them, ran 20 to 45 seconds without a fault.
- **Checked in the games** (the old version against the new): Black starts with a save folder ending in a backslash; Dead or Alive 2 goes from the disc's
  default.xbe to the game itself; Black closed after Alt+Enter to borderless is borderless the next time; importing is refused
  while a game runs, with the reason in both languages.
- **Launcher**: 560 pictures checked automatically for text that does not fit, none found; about 2,900 clicks in the old and the new version, no new
  fault found (the clicks were made before the last few layout changes).
- Windows Defender found nothing in the 9 programs. The prepared shaders are identical to 1.2.4's.
- The automatic checks that were unfinished when 1.2.4 was published have since finished; they found no fault in the programs.

### Not tested

- Nobody has played this version from beginning to end.
- The fix for addresses ending in .255: we have no such player to try it with; only the code was checked.
- One change to how system handles are copied, which only Dead or Alive 1 and 2 can use: we did not confirm that the automatic runs use it.
- Speed was not measured again: this version does not change the code that draws each frame.
- The checks of the display device made anew in play and of the 3D sound data were not repeated, as nothing they cover changed; nor was
  2004's in-game download.

### Not done yet

- A player reported that Windows Defender deleted "Tenchu Return from Darkness.exe" as a virus. Defender finds nothing in it here, the
  cause is not known, and this version changes nothing for it. If it happens to you, please send us the threat's name from
  Protection history and the version you use.
- The freezes players reported: nothing new in this version, and we can't promise they never happen again. If one does, please send
  us the `logs` folder.
- Xtreme: the ghosting at night on Niki Beach and the fold in the ponytail; their causes are not confirmed.
- Tenchu 3: online play with the Japanese and European discs is not tested.
- Real controllers and rumble are not tested, nor is Linux / Steam Deck (Wine).

## Package

| File | Size | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.2.5-win32.zip` | 6,438,055 bytes | `b44d5d8837152ebc6531db0b7a42801a13cecad70be5f184384e9bb951965d90` |
| `xbox-og-ninja-x-doa-pc-launcher-1.2.5-win32-symbols.zip` (debug symbols, only to read crash reports; players don't need it) | 27,389,714 bytes | `aecb237e457918c3501a4b67d21e92890a2c469d61e959397ed8928d02a22003` |

Unzip and run `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`. No game data is included.

Author: bilibili 哈雅布撒 (QQ: 2682557218)
