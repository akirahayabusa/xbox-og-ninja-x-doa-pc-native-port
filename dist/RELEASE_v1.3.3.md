初代 Xbox《忍者龙剑传》《死或生》《天诛》三个系列共七作的非官方 Windows 原生移植，一个启动器、一个包。**1.3.3**。

## 1.3.3：修正《沙滩排球》地图上房顶消失

从 1.3.2.1 或更早升级：解压覆盖原文件夹即可。存档、设置、已转换的音乐缓存都不受影响。

### 修正

- **死或生 沙滩排球：在地图上从别的地点移到 ZACK OF ALL TRADES 时，预览里小屋的草顶会突然消失**。现在草顶一直都在。
- 原因：预览画面用过的一块内存，后来装进了草顶的贴图，移植版却还把它当成之前的画面来用。改的是七个游戏共用的部分，其他游戏如果遇到同样的情况也会一起修正；这次测试里只在沙滩排球遇到。
- 如果更新后哪里的贴图变得不对，请告诉我们。用 `--press-file` 启动的话，写入 `cfg:targetreuse:0` 可以切回以前的做法来对比。

### 测试

- 用玩家的存档在 1.3.2.1 上重现了这个问题；更新后用同样的走法，房顶一直在。地图各处左右各走了一遍，画面正常。
- 七个游戏都检查了显卡设备重建；死或生 2、3 的演示各放 9 分钟，画面正常。
- 速度和 1.3.2.1 比（高画质，每边 2 次）：集显测了死或生 2、沙滩排球、黑之章、2004，独显测了沙滩排球、黑之章、2004，平均每帧相差都不到 0.1 毫秒。测的时候电脑上的远程控制软件一直占着约一个 CPU 核，不是安静的环境。死或生 1、3 和天诛没有测速。
- 用发布包里的程序检查，没有报错：从左右两边移到 ZACK OF ALL TRADES，逐帧看房顶都完整；七作的各个光盘版本各运行 40 到 45 秒，忍龙附带的小游戏各 20 秒；3D 声音的数据表 23 个程序都通过。

### 没有测过的和已知限制

- 沙滩排球只在一份存档的傍晚时段看过地图，其他时段没有看；没有和真机对比过。
- 如果一块内存在被画完的同一帧里又整个装进一张没有压缩的贴图，仍然会画出旧画面；没有见过这种情况。
- 忍龙 2004 的在线下载器这次没有测。
- 其他已知限制和 1.3.2.1 相同：Linux / Steam Deck（Wine）、联网、真手柄和震动、AMD 显卡没有测；玩家报告的其他卡死没有重现过。

## 发布包

| 文件 | 大小 | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.3.3-win32.zip` | 6,521,748 字节 | `2e4cf437d9bffd05e380fad24514a193f2c28995c4f12d0449b05e5ccb5a929f` |
| `xbox-og-ninja-x-doa-pc-launcher-1.3.3-win32-symbols.zip`（调试符号，只用来看崩溃报告，玩家不需要） | 23,581,691 字节 | `2984a9ba4db77ddac3b53c5f5300a55c8ea7983671c520b0943b5409c64e20ff` |

解压后运行 `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`。不含任何游戏数据，也不含汉化补丁。

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

Unofficial native Windows port of seven original Xbox games from three series (Ninja Gaiden, Dead or Alive, Tenchu): one launcher, one package. **1.3.3**.

## 1.3.3: the missing roof on Xtreme Beach Volleyball's map

Upgrading from 1.3.2.1 or earlier: unzip over the old folder. Saves, settings and the converted music cache stay as they are.

### Fixed

- **Dead or Alive Xtreme Beach Volleyball: moving to ZACK OF ALL TRADES on the map, the hut's thatched roof suddenly disappeared from the preview**. The roof now stays.
- Cause: the roof's texture is loaded into memory that an earlier preview had been drawn in, and the port went on using the old picture. The change is in the part all seven games share, so the same fault in another game would be fixed too; in these tests it was met only in Xtreme.
- If a texture looks wrong somewhere after updating, please tell us. Started with `--press-file`, the game takes `cfg:targetreuse:0` to go back to the old way for comparison.

### Tests

- The fault was reproduced in 1.3.2.1 with a player's save; with the update the same steps keep the roof. Every place on the map was visited once in each direction and the pictures were right.
- Making the graphics device anew was checked in all seven games; the demos of Dead or Alive 2 and 3 ran for 9 minutes each with correct pictures.
- Speed against 1.3.2.1 (high quality, 2 runs each): Dead or Alive 2, Xtreme, Ninja Gaiden Black and Ninja Gaiden (2004) on the integrated GPU, the last three on the dedicated one. The average frame differed by less than 0.1 ms in each. A remote-control program kept about one CPU core busy all the time, so the machine was not quiet. Dead or Alive 1 and 3 and Tenchu were not timed.
- With this release's own programs, without a fault: the hut was entered from both sides and its roof was whole in every frame; the disc editions of all seven games ran for 40 to 45 seconds each and the small games that come with Ninja Gaiden for 20 seconds; the 3D sound tables passed for all 23 programs.

### Not tested, and known limits

- Xtreme's map was seen only in the evening of one save, not at other times of day; nothing was compared with a real console.
- If an uncompressed texture is loaded over a picture in the same frame that picture was last drawn in, the old picture is still used; this was never seen.
- Ninja Gaiden (2004)'s online downloaders were not tested this time.
- The other known limits are 1.3.2.1's: Linux / Steam Deck (Wine), online play, real gamepads and rumble, and AMD graphics cards were not tested; the other freezes players reported were never reproduced.

## Package

| File | Size | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.3.3-win32.zip` | 6,521,748 bytes | `2e4cf437d9bffd05e380fad24514a193f2c28995c4f12d0449b05e5ccb5a929f` |
| `xbox-og-ninja-x-doa-pc-launcher-1.3.3-win32-symbols.zip` (debug symbols, only to read crash reports; players don't need it) | 23,581,691 bytes | `2984a9ba4db77ddac3b53c5f5300a55c8ea7983671c520b0943b5409c64e20ff` |

Unzip and run `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`. No game data and no translation patch is included.

Author: bilibili 哈雅布撒 (QQ: 2682557218)
