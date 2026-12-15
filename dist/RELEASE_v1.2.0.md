初代 Xbox《忍者龙剑传》《死或生》《天诛》三个系列共七作的非官方 Windows 原生移植，一个启动器、一个包。**1.2.0**。

## 1.2.0：沙滩排球的电台可以放你自己的音乐

从 1.1.x 升级：解压覆盖原文件夹即可。存档、设置都不受影响；不设音乐文件夹时，一切和 1.1.1 相同。

### 新功能：自选音乐（死或生 沙滩排球）

原机能把 CD 里的歌拷进主机，在岛上地图的 RADIO STATION 播放。移植版现在也能：

- **选一个文件夹**：启动器「显示」页的「自选音乐」行（只在沙滩排球显示：七作里只有它的代码会列出玩家的音轨）。文件夹里每个子文件夹是一张专辑，
  MP3、M4A/AAC、FLAC、WAV、WMA 都行；从主机拷出来的 MUSIC 文件夹（带 ST.DB）也能直接选。
- **先问再转换**：游戏只能放 WMA，其他格式要转换一次。选好文件夹后，启动器会写明有几首、要转换几首、大约多久、占多少空间、硬盘还剩多少，
  你同意才开始；空间不够时不能开始，并说明原因。
- **看得见的进度**：转换时显示第几首、歌名、进度条和剩余时间，可以停止，之后再继续。转换中关窗口或开始游戏，会先问你。
- **歌曲列表**：一个下拉列表，按电台里的顺序列出每首歌、时长和状态（就绪、待转换、读不出、失败、没有编码器、超出 64 首）。
- **游戏的两个限制**（原版就是这样）：游戏只在开始时读一次歌曲列表，最多放 64 首。所以转换完再开始游戏，改了文件夹要重开游戏；
  电脑上的歌排在主机音轨前面。
- **转换用 Windows 自带的 Media Foundation**，每首两三秒。缓存放在本文件夹的 `cache\music`（每分钟音乐约 1.4 MB，100 首约 500 MB），
  下次直接用；文件夹里删掉的歌，下次开始游戏后缓存也会删掉；「自选音乐」行的「清除」会当场删掉全部缓存，再按「保存」就关掉这项。
- **没有 Media Foundation 或 WMA 编码器时**（部分 Windows N 版、Wine / Proton）：启动器写明原因，不显示转换按钮，不会崩溃；
  主机音轨（存档里的、文件夹里 ST.DB 的）照样能放。有 Media Foundation、只缺 WMA 编码器时，文件夹里本来就是 WMA 的歌也能放。
- **兜底**：没在启动器里转换的歌，游戏开始 10 秒后会在后台慢慢转换，不占游戏的 CPU，整张专辑转好后，下次开始游戏时就在电台里了。

### 修复

- **存档里的主机音轨一首都不显示**（沙滩排球）：游戏打开音轨列表时带了一个原机内核不检查、Windows 却拒绝的文件属性，
  于是电台里从来没有玩家的歌（比如从 xemu 导入的存档里的音轨）。现在照原机去掉这一位。这是七作共用的代码：实测约 9000 次打开文件，
  被拒的只有这一处。

### 每项修正都可以切回原样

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

- **打包检查全部通过**：忍者龙剑传每个版本、两个联网更新、附带小游戏、两个下载器都开机跑过，44 项都没有错误；死或生八项（含 DOA3 四个区域）都没有错误；启动器七作中英文 252 张截图（每页的顶部和底部）、每个点击区域都有动作；Windows Defender 扫描 9 个程序都没有威胁。
- **和 1.1.1 的发布包比**：同样 39 个文件，没有多也没有少；改了的只有 8 个程序、运行库 `hayabusa.dll` 和三份 README。
- **画面和声音**：七个游戏和 1.1.1 发布包逐像素对比，沙滩排球画面差 1.5%，其余都在 0.1% 以内，都在对比工具的正常范围内；声音完全相同。
- **自选音乐**：启动器每种状态的中英截图（读取、待转换、确认、转换中、列表到底含「超出 64 首」、已停止、空间不够、没有 Media Foundation）；
  在真窗口里点完「读取 → 确认 → 稍后 → 确认 → 开始 → 停止 → 继续 → 关窗口时询问 → 完成」，缓存没有残留；
  启动器转好后开始游戏，73 首直接从缓存组好（31 毫秒），不重转；启动器转换中开始游戏，游戏等启动器转完再用，也不重转；
  设了音乐文件夹后开忍龙黑之章和天诛，它们完全不碰音乐和缓存。
- **存档里的主机音轨**：同一份带 70 首主机音轨的存档、不设音乐文件夹，1.2.0 的电台在游戏自带的歌后面列出了这些歌，1.1.1 一首都没有。
- **集显性能（Intel Iris Xe，1.2.0 对 1.1.1 发布包）**，平均 / 最慢 1% 帧时间（毫秒）：各 2 局，每局空着色器缓存。
  黑之章 4.49 / 16.80 对 4.48 / 16.95；2004 2.37 / 4.43 对 2.35 / 4.77；死或生 1 4.1 / 19.9 对 4.0 / 19.8；
  死或生 2 4.8 / 18.9 对 4.9 / 17.8；死或生 3 4.3 / 20.3 对 4.3 / 20.4；沙滩排球 4.2 / 20.4 对 4.3 / 20.5。差别都在局间浮动以内（不设音乐文件夹时，新功能的代码不运行）。

### 还没做到的

- 天诛：日版、欧版联网没测；没有着色器预热数据；启动器里没有主视觉图。
- 沙滩排球：自动测试里 1.1.1 有一次在 100 秒时冻住（游戏用的 CRI 中间件的锁被一个线程一直占着），只出现过这一次，1.2.0 没有改那部分代码，所以也可能遇到，之后再查。遇到请带上 `logs` 反馈。
- 迁移时合并两台主机的账号；启动时自动发现旧文件夹。
- 死或生 3 美版和日版、亚洲版的存档互不相认（真 Xbox 上换盘也一样），换版本之前先在「存档」页备份；欧版不受影响。
- 死或生 2 终极版的 `system.dat` 不重签。

遇到问题请带上 `logs` 文件夹反馈。

## 发布包

| 文件 | 大小 | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.2.0-win32.zip` | 6,293,182 字节 | `db8d154cf6a5ddbaca5c18161692018b3facd5a9c8f1ab4d0e2c70bb49f5aab5` |
| `xbox-og-ninja-x-doa-pc-launcher-1.2.0-win32-symbols.zip`（调试符号，只用来看崩溃报告，玩家不需要） | 32,407,511 字节 | `703f5b9cfb76184ceb660a6128dde7e6cdeb9be3b773631f5273020ed81ecdc6` |

解压后运行 `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`。不含任何游戏数据。

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

An unofficial native Windows port of seven original-Xbox games of three series, Ninja Gaiden, Dead or Alive and Tenchu:
one launcher, one package. **1.2.0**.

## 1.2.0: Xtreme Beach Volleyball's radio plays your own music

From 1.1.x: unzip over the old folder. Saves and settings are not affected; without a music folder everything is as in 1.1.1.

### New: Your music (Dead or Alive Xtreme Beach Volleyball)

On the console, songs ripped from CDs play on the RADIO STATION of the island map. The port now does the same:

- **Choose a folder**: the Display page's "Your music" row (shown for Xtreme only: of the seven games only its code lists the player's
  soundtracks). Each subfolder is an album, in MP3, M4A/AAC, FLAC, WAV or WMA; a MUSIC folder copied from a console (with its ST.DB) can be
  chosen too.
- **Asked before converting**: the game plays only WMA, so the other formats are converted once. Once a folder is chosen the launcher says how
  many songs there are, how many need converting, about how long and how much space it takes and how much the disk has left, and starts when you
  agree; without enough space it cannot start and says why.
- **Progress you can see**: the song number, its name, a progress bar and the time left; Stop, and continue later. Closing the window or starting
  the game during a conversion asks first.
- **The song list**: a drop-down in the radio's order with each song's length and state (ready, to convert, unreadable, failed, no encoder, beyond 64).
- **The game's two limits** (as on the console): it reads its song list once, when it starts, and keeps 64 songs. So start the game once the
  conversion is done, and restart it after changing the folder; the PC's songs come before the console's.
- **Conversion by Windows' own Media Foundation**, two or three seconds a song. The cache is in this folder's `cache\music` (about 1.4 MB a
  minute of music, some 500 MB for 100 songs), used again next time; songs taken out of the folder leave the cache after the game next starts; the row's Clear deletes the whole cache at once, and
  Save turns the feature off.
- **Without Media Foundation or its WMA encoder** (some Windows N editions, Wine / Proton): the launcher says so, shows no Convert button and
  does not crash; the console's soundtracks (in the saves, and the folder's ST.DB) still play. With Media Foundation but no
  WMA encoder, the folder's WMA songs that need no conversion play too.
- **Fallback**: songs not converted in the launcher are converted in the background from 10 s after the game starts, off the game's CPU, and
  an album is on the radio the next time the game starts once all its songs are converted.

### Fixes

- **The console soundtracks in the saves never showed** (Xtreme): the game opens its soundtrack list with a file attribute the console's kernel
  never checks and Windows refuses, so the radio never had the player's songs (such as those in saves imported from xemu). That bit now goes,
  as on the console. This code is shared by all seven games: in about 9000 file opens, this was the only one refused.

### Every fix can be switched back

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

- **All package checks passed**: every Ninja Gaiden build, both online updates, the bundled mini-games and both downloaders boot, 44 runs with no faults; Dead or Alive's eight (Dead or Alive 3 in four regions) with no faults; the launcher's 252 pictures of the seven games in both languages (each page at its top and its end), every click area with an action; Windows Defender finds the 9 programs clean.
- **Compared with the 1.1.1 package**: the same 39 files, none added or missing; changed are only the 8 programs, the runtime `hayabusa.dll` and three READMEs.
- **Pictures and sound**: the seven games against the 1.1.1 package pixel by pixel: Xtreme 1.5 %, the others within 0.1 %, all within
  the comparison's normal range; sound identical.
- **Your music**: launcher pictures of every state in both languages (reading, to convert, the question, converting, the list's end with
  "beyond 64", stopped, not enough space, no Media Foundation); in a real window, read → agree → later → agree → start → stop → continue → the
  question on closing → done, with nothing left in the cache; the game started after the launcher converted builds 73 songs from the cache
  (31 ms) and converts none again; started while the launcher converts, it waits for it and converts none again; with a music folder set,
  Ninja Gaiden Black and Tenchu do not touch the music or its cache.
- **The console soundtracks in the saves**: the same saves with 70 console songs, no music folder: 1.2.0's radio lists them after the
  game's own songs, 1.1.1's lists none.
- **iGPU performance (Intel Iris Xe, 1.2.0 against the 1.1.1 package)**, mean / slowest 1 % frame time (ms): 2 runs each, each with an empty shader cache.
  Black 4.49 / 16.80 against 4.48 / 16.95; 2004 2.37 / 4.43 against 2.35 / 4.77; Dead or Alive 1 4.1 / 19.9 against 4.0 / 19.8;
  Dead or Alive 2 4.8 / 18.9 against 4.9 / 17.8; Dead or Alive 3 4.3 / 20.3 against 4.3 / 20.4; Xtreme Beach Volleyball 4.2 / 20.4 against
  4.3 / 20.5. All within the run-to-run noise (without a music folder the new code does not run).

### Not done yet

- Tenchu: online play on the Japanese and European discs not tested; no shader seed; no key art in the launcher.
- Xtreme Beach Volleyball: in the automated tests 1.1.1 froze once at 100 s (the lock of the CRI middleware the game uses held by one thread); seen only
  this once, in code 1.2.0 does not change, so 1.2.0 may meet it too; to be looked into. Please send the `logs` folder if it happens.
- Merging two consoles' accounts when moving in; finding old folders at start.
- Dead or Alive 3's US build and its Japanese and Asian builds do not take each other's saves (the same on an Xbox when
  changing discs): back the saves up on the Saves page before changing. The European build is not affected.
- Dead or Alive 2 Ultimate's `system.dat` is not re-signed.

Please send the `logs` folder with any report.

## Package

| File | Size | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.2.0-win32.zip` | 6,293,182 bytes | `db8d154cf6a5ddbaca5c18161692018b3facd5a9c8f1ab4d0e2c70bb49f5aab5` |
| `xbox-og-ninja-x-doa-pc-launcher-1.2.0-win32-symbols.zip` (debug symbols, only to read crash reports; players don't need it) | 32,407,511 bytes | `703f5b9cfb76184ceb660a6128dde7e6cdeb9be3b773631f5273020ed81ecdc6` |

Unzip and run `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`. No game data is included.

Author: bilibili 哈雅布撒 (QQ: 2682557218)
