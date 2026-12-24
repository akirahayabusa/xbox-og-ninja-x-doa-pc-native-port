初代 Xbox《忍者龙剑传》《死或生》《天诛》三个系列共七作的非官方 Windows 原生移植，一个启动器、一个包。**1.3.2.1**。

## 1.3.2.1：支持《天诛 参》简体中文汉化版

从 1.3.2 或更早升级：解压覆盖原文件夹即可。存档、设置、已转换的音乐缓存都不受影响。只有要玩《天诛 参》汉化版才需要这次更新，其他和 1.3.2 相同。1.3.1 及更早的用户建议更新，1.3.2 的修正见 1.3.2 的说明。

### 天诛 参

- **新支持在日版《天誅 参 ～回帰ノ章～》上做的简体中文汉化版**。在「安装」页选择汉化版镜像，会显示「已核对：天诛 参（日版的简体中文汉化版）」，装法和其他版本一样。
- 汉化版的程序代码和日版完全相同，存档也放在同一个位置（日版的存档在汉化版里读取没有试过）。想同时留着日版和汉化版，请装到不同的文件夹。
- 不管「主机语言」设成什么，汉化版都显示中文。
- 启动器按镜像里的 `default.xbe` 认版本，这次认的是 2026-12-24 的汉化版。汉化以后再更新时，只要这个文件没变就能直接用；变了就要等移植版更新。

### 测试

- 用启动器自己的安装功能解开汉化版镜像，741 个文件和镜像里的完全一致。
- 汉化版和日版用同样的按键并排跑（集显，默认画质）：开机、标题、菜单、选角、过场字幕、第一关里走动和暂停，除文字外画面一致，没有报错。
- 用这次发布的程序开机，没有报错：七作的各个光盘版本（天诛是美、欧、日版和汉化版），也包括忍龙附带的小游戏。3D 声音的数据表 23 个程序都通过；天诛法文版和忍龙 2004 美版的联网更新只在这一项里启动过。速度没有再测，因为其他游戏的代码没有改动。

### 没有测过的和已知限制

- 汉化版只试到第一关：后面的关卡、双人模式、联网、存档和读档没有测。
- 忍龙 2004 的在线下载器这次没有测。
- 其他已知限制和 1.3.2 相同：Linux / Steam Deck（Wine）、联网、真手柄和震动、AMD 显卡没有测；玩家报告的其他卡死没有重现过。

## 发布包

| 文件 | 大小 | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.3.2.1-win32.zip` | 6,525,006 字节 | `b472c6d6c9b7ebbdb33d619ea37e53b43c2310ba356e12e3df33b88830b52397` |
| `xbox-og-ninja-x-doa-pc-launcher-1.3.2.1-win32-symbols.zip`（调试符号，只用来看崩溃报告，玩家不需要） | 28,531,700 字节 | `c22afe5c9abf1dd5148d28cc635f300f2c41778b73687c5ce6596c3c4d4c8eeb` |

解压后运行 `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`。不含任何游戏数据，也不含汉化补丁。

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

Unofficial native Windows port of seven original Xbox games from three series (Ninja Gaiden, Dead or Alive, Tenchu): one launcher, one package. **1.3.2.1**.

## 1.3.2.1: the Simplified Chinese translation of Tenchu 3

Upgrading from 1.3.2 or earlier: unzip over the old folder. Saves, settings and the converted music cache stay as they are. You only need this update to play the translation; everything else is as in 1.3.2. If you use 1.3.1 or earlier we recommend updating: the 1.3.2 notes list what was fixed.

### Tenchu: Return from Darkness

- **The Simplified Chinese translation made from the Japanese disc (Tenchu San: Kaiki no Shou) is now supported**. Choose its image on the Install page; the launcher says "Checked: Tenchu 3 (the Japanese disc translated into Simplified Chinese)". It installs like the other editions.
- Its program code is exactly the Japanese disc's, and its saves go to the same place (loading a Japanese save in the translation was not tried). To keep both, install them to different folders.
- It shows Chinese whatever the console language is set to.
- The launcher knows an edition by the image's `default.xbe`; this version knows the translation of 2026-12-24. A later translation works at once if that file is unchanged; otherwise it needs an update of the port.

### Tests

- The launcher's own installer unpacked the translated image: its 741 files are the image's, byte for byte.
- The translation and the Japanese disc were run side by side with the same keys (integrated GPU, default quality): start, title, menus, character select, cutscene subtitles, walking and pausing in the first mission. Apart from the text the pictures matched, and there were no errors.
- Started with this release's programs without a fault: the disc editions of all seven games (Tenchu's US, European and Japanese discs and the translation), and the small games that come with Ninja Gaiden. The 3D sound tables passed for all 23 programs; Tenchu's French game and the online update of the US Ninja Gaiden (2004) were started only in that check. Speed was not measured again, as no code of the other games changed.

### Not tested, and known limits

- The translation was tried only up to the first mission: later missions, the two-player modes, online play, saving and loading were not tested.
- Ninja Gaiden (2004)'s online downloaders were not tested this time.
- The other known limits are 1.3.2's: Linux / Steam Deck (Wine), online play, real gamepads and rumble, and AMD graphics cards were not tested; the other freezes players reported were never reproduced.

## Package

| File | Size | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.3.2.1-win32.zip` | 6,525,006 bytes | `b472c6d6c9b7ebbdb33d619ea37e53b43c2310ba356e12e3df33b88830b52397` |
| `xbox-og-ninja-x-doa-pc-launcher-1.3.2.1-win32-symbols.zip` (debug symbols, only to read crash reports; players don't need it) | 28,531,700 bytes | `c22afe5c9abf1dd5148d28cc635f300f2c41778b73687c5ce6596c3c4d4c8eeb` |

Unzip and run `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`. No game data and no translation patch is included.

Author: bilibili 哈雅布撒 (QQ: 2682557218)
