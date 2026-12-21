初代 Xbox《忍者龙剑传》《死或生》《天诛》三个系列共七作的非官方 Windows 原生移植，一个启动器、一个包。**1.2.4**。

## 1.2.4：天诛 3 墙上不再闪黑影、两人可以共用一个键盘，沙滩排球两处切换画面的毛病修好

从 1.2.3 或更早升级：解压覆盖原文件夹即可。存档、设置、已转换的音乐缓存都不受影响。

### 天诛 3：镜头一动，墙和门上有黑影乱飞

有些屋子的墙有两层，前面亮、后面暗，离得很近。游戏的投影矩阵里有一个数比 1 大一点点，显卡算远近时因此有舍入误差，比两层墙的距离还大。镜头一动，后面的暗墙就一块一块冒到前面来。现在把这个数改成正好 1，两层分得清了。

在出现问题的那个房间试玩，黑影没有了。另外用小程序按这两层墙的距离画 60 个角度，最多 38 个角度出现黑块，修正后核显和独显都是 0。

### 天诛 3：两位玩家可以共用一个键盘

- 双人合作、双人对战时，两位玩家各有一套键盘按键，也可以一人手柄一人键盘。每位玩家的手柄各有自己的按钮重映射。都在启动器的「控制」页设置。
- **1P 的默认按键和旧版本一样，只有视角变了**：从方向键换到 Y M U P（上下左右），因为方向键给 2P 走路。
- 2P 的默认按键：方向键移动，Delete 和 Page Down 换道具，小键盘 1 2 3 5 是 X Y A B，4 6 是扳机，+ 是 Start。没有小键盘的按键见「控制」页的说明。
- 旧版本里改过的按键和重映射会保留给 1P。**改过按键、视角仍在方向键上的人**：2P 没有走路的键，要到「控制」页给 2P 设，或者点「恢复默认」。

### 沙滩排球：地图右下角的预览图中间跳一下

时段变过之后（比如白天到黄昏），切换地点时预览图会先淡入上一个时段的画面，到一半突然变对。原因是移植版判断「贴图内容换没换」时只抽查一部分数据，而抽查的位置正好全是透明度，不透明的图都一样，所以认不出换了图。现在抽查的位置错开，数量不变。

这个判断是七个游戏共用的，从最早的版本起就有。其他游戏如果有同样的旧图，也会一起好；没有逐个去找。

### 沙滩排球：进背包、收藏时闪一帧横条

打开背包或收藏的瞬间，有一帧画面变成左右错位的横条。原因是游戏只是打开画面内存看了一眼，移植版就以为它往里面画了东西，把里面的旧画面盖了上来。现在先确认真的写过才用。

### 启动器

- 系列改成下拉框，名字写全。
- 天诛 3 的页面有了背景图（美版标题画面）。
- 按钮和下拉框的底色加深，压在明亮的背景图上也看得清。
- 游戏里更新失败时怎么办（删掉 `$t` 文件夹），说明现在包括每个会更新的游戏，以前只写了死或生。

### 其他

- 忍者龙剑传附带的街机版和 SFC 版忍龙，窗口标题现在是「Classic Ninja Gaiden」。

### 切回原样

| 改动 | 切回原样 |
|---|---|
| 天诛 3 的投影改成正好 1（1.2.4） | 运行中按键文件 `cfg:farone:0` |
| 贴图抽查的位置错开（1.2.4） | 运行中按键文件 `cfg:texhash:0` |
| 画面内存写过才上传（1.2.4） | 运行中按键文件 `cfg:lockwrites:0` |

### 测试

- **打包检查**：启动器截图 252 张、代码规则检查和编译期测试通过；Windows Defender 扫描 9 个程序，没有报毒。**每个游戏版本逐个开机、对局中重建显示设备、3D 声音数据这几项自动检查，在发布时还没有跑完**，发布后接着跑；发现问题会出修正版。
- **试玩**：沙滩排球的两处和天诛 3 的黑影，都由作者在原来出问题的地方试过，正常。
- **死或生 2**：选人画面切换 4 次（新旧做法各 2 次）逐帧录下，没有坏帧。
- **启动器**：系列下拉框和天诛 3 的「控制」页，逐个控件点了 79 次，没有发现问题。
- **核显性能对比（Iris Xe，4 倍分辨率、各向异性 16，1.2.3 发布包和这一版的程序交替各 2 局）**：每帧平均用时（毫秒）。只有 2 对，差别都在误差范围内。

  | 游戏 | 1.2.3 → 1.2.4 |
  |---|---|
  | 忍龙黑之章 | 4.69 → 4.65 |
  | 忍龙 2004 | 2.29 → 2.34 |
  | 沙滩排球 | 4.19 → 4.25 |

- **和 1.2.3 的发布包比**：预先做好的着色器数据没有变，只更新了生成器标记（这次的改动不改着色器文字；天诛 3 不带预热数据重跑两次，编出的着色器全部已在其中，其他游戏没有重跑）。

### 没有测过的

- 没有人从头到尾完整玩过这一版。
- 性能对比没有测独显，也没有测死或生 1、2、3 和天诛 3。
- 天诛 3 的双人没有用真手柄测过；黑影没有和真机或 xemu 比过，不知道原版主机会不会也闪。
- 贴图仍然是抽查：大贴图里只改很小一块，还是可能认不出来，和以前一样。
- 启动器只逐个点了改过的部分。

### 还没做到的

- 有玩家报告 Windows Defender 把「Tenchu Return from Darkness.exe」当作病毒删除。这里用 Defender 扫描没有报毒，原因还没找到，这一版没有针对它的改动。遇到的话，请把「保护历史记录」里的威胁名称和你用的版本告诉我们。
- 玩家报告的死机：这一版没有新的进展，也不能保证不再发生。如果遇到，请把 `logs` 文件夹发给我们。
- 沙滩排球：夜间 Niki 海滩的残影、马尾折痕，原因没有确认。
- 天诛 3：日版、欧版联网没测。
- 手柄：只用程序模拟的手柄测过，真手柄和震动没有测。
- Linux / Steam Deck（Wine）：没有测。

## 发布包

| 文件 | 大小 | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.2.4-win32.zip` | 6,426,038 字节 | `7e32c360fa1ba48db6c45046c98af382b9e1c7b376d89747edfba2b31543563c` |
| `xbox-og-ninja-x-doa-pc-launcher-1.2.4-win32-symbols.zip`（调试符号，只用来看崩溃报告，玩家不需要） | 27,301,559 字节 | `1f20a4dcc42a6099601cbe4e64274de56c3784f74be376d14c7f4f3b7f95d23e` |

解压后运行 `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`。不含任何游戏数据。

作者：b站 哈雅布撒（QQ：2682557218）

---

## English

An unofficial native Windows port of seven original-Xbox games of three series, Ninja Gaiden, Dead or Alive and Tenchu:
one launcher, one package. **1.2.4**.

## 1.2.4: no more black patches on Tenchu 3's walls, two players on one keyboard, two picture faults in Xtreme fixed

From 1.2.3 or earlier: unzip over the old folder. Saves, settings and the converted music cache are not affected.

### Tenchu 3: black patches flickered over walls and doors when the camera moved

Some rooms have two layers of wall close together, a lit one in front and a dark one behind. One number in the game's projection
matrix is slightly more than 1, and the rounding error this causes in the depth was larger than the gap between the layers. When
the camera moved, pieces of the dark wall came through. The number is now exactly 1 and the layers stay apart.

In the room where it was reported, the patches are gone. A small test program also drew two walls at these distances from 60
angles: up to 38 showed black patches before, none after, on integrated graphics and on an RTX 3060.

### Tenchu 3: two players can share one keyboard

- In the two-player modes each player has keys of their own, or one plays on a controller and one on the keyboard. Each player's
  controller has remapped buttons of its own. All of it is on the launcher's Controls page.
- **Player 1's default keys are the earlier versions', except the camera**, which moved from the arrows to Y M U P (up, down, left,
  right), because player 2 walks with the arrows.
- Player 2's default keys: the arrows move, Delete and Page Down change the item, number pad 1 2 3 5 are X Y A B, 4 6 the triggers,
  + is Start. The Controls page's help lists keys for keyboards without a number pad.
- Keys and remapped buttons you changed in an earlier version are kept for player 1. **If you changed keys and the camera is still
  on the arrows**, player 2 has no keys to walk with: set them on the Controls page, or choose "Restore defaults".

### Xtreme: the map's preview picture jumped halfway

After the time of day had changed (from day to evening, for example), moving to another place on the map faded in the preview for the earlier time, which
then suddenly changed to the right one. To see whether a texture's contents changed, the port reads a sample of the data, and
all of the sample happened to be transparency, which is the same in every opaque picture. The sample is now spread out; it is as
large as before.

All seven games share this check, and it has been there since the first version. Another game with the same kind of stale picture
is fixed too; we did not look for them one by one.

### Xtreme: one frame of stripes when opening the bag or the collection

As the bag or the collection opened, one frame turned into shifted stripes. The game had only looked at the picture's memory, but
the port took that as the game having drawn there, and put the old contents over the picture. The port now checks that something
was really written.

### Launcher

- The series are now a drop-down list with full names.
- Tenchu 3's pages have a background picture (the US title screen).
- Buttons and lists have a darker ground, so they can be read over bright pictures.
- The help for an update that fails inside a game (delete the `$t` folder) now covers every game that updates, not only Dead or Alive.

### Other

- The arcade and SNES Ninja Gaidens that come with Ninja Gaiden now have the window title "Classic Ninja Gaiden".

### Switching back

| Change | Switch back |
|---|---|
| Tenchu 3's projection made exactly 1 (1.2.4) | key file `cfg:farone:0` while running |
| The texture check's sample spread out (1.2.4) | key file `cfg:texhash:0` while running |
| Picture memory uploaded only when written (1.2.4) | key file `cfg:lockwrites:0` while running |

### Tests

- **Packaging checks**: 252 launcher pictures, the code rules and the build-time tests passed; Windows Defender found nothing in the 9 programs. **The automatic runs of every game version, of the display device made anew in play, and of the 3D sound data were not finished when this was published.** They run after it; if they find a fault, a fixed version follows.
- **Played by hand**: the author tried both Xtreme fixes and Tenchu 3's walls where the faults had been seen; all are right.
- **Dead or Alive 2**: four changes at the character select recorded frame by frame (two the old way, two the new): no bad frame.
- **Launcher**: every control of the series list and of Tenchu 3's Controls page clicked, 79 clicks, no fault found.
- **Speed on integrated graphics (Iris Xe, 4× resolution, anisotropic filtering 16×, the 1.2.3 package and this version's programs
  alternated, 2 runs each)**: average time per frame, ms. With only 2 pairs, all differences are within the error.

  | Game | 1.2.3 → 1.2.4 |
  |---|---|
  | Ninja Gaiden Black | 4.69 → 4.65 |
  | Ninja Gaiden (2004) | 2.29 → 2.34 |
  | Xtreme | 4.19 → 4.25 |

- **Compared with the 1.2.3 package**: the prepared shaders are unchanged; only their generator stamps were updated (this version
  does not change the shaders' text: two runs of Tenchu 3 without the prepared data compiled only shaders it already has; the other games were
  not run again).

### Not tested

- Nobody has played this version from beginning to end.
- Speed was not compared on a dedicated graphics card, nor in Dead or Alive 1, 2 and 3 and Tenchu 3.
- Tenchu 3's two-player modes were not tried with real controllers. Its walls were not compared with a console or xemu, so we don't
  know whether the original flickers too.
- The texture check still reads a sample: a very small change in a large texture can be missed, as before.
- In the launcher, only the changed parts were clicked one by one.

### Not done yet

- A player reported that Windows Defender deleted "Tenchu Return from Darkness.exe" as a virus. Defender finds nothing in it here, the
  cause is not known, and this version changes nothing for it. If it happens to you, please send us the threat's name from
  Protection history and the version you use.
- The freezes players reported: nothing new in this version, and we can't promise they never happen again. If one does, please send
  us the `logs` folder.
- Xtreme: the ghosting at night on Niki Beach and the fold in the ponytail; their causes are not confirmed.
- Tenchu 3: online play with the Japanese and European discs is not tested.
- Controllers were tested only with simulated ones, not with real controllers or rumble.
- Linux / Steam Deck (Wine): not tested.

## Package

| File | Size | SHA-256 |
|---|---|---|
| `xbox-og-ninja-x-doa-pc-launcher-1.2.4-win32.zip` | 6,426,038 bytes | `7e32c360fa1ba48db6c45046c98af382b9e1c7b376d89747edfba2b31543563c` |
| `xbox-og-ninja-x-doa-pc-launcher-1.2.4-win32-symbols.zip` (debug symbols, only to read crash reports; players don't need it) | 27,301,559 bytes | `1f20a4dcc42a6099601cbe4e64274de56c3784f74be376d14c7f4f3b7f95d23e` |

Unzip and run `XBOX-OG-NINJA-x-DOA\XBOX OG NINJA x DOA PC Launcher.exe`. No game data is included.

Author: bilibili 哈雅布撒 (QQ: 2682557218)
