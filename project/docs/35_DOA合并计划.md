# DOA 合并进本仓库：架构与计划

> **合并已完成（1.0.0，2026-12-12）**：本文保留当时的设计和证据。现在的分层规则见 [46](46_优化路线图.md) 和 `loader/README.md`，没做完的事项收在 [48](48_待办总表.md)。

2026-12-11 定（用户）：DOA 不再单独维护一份加载器，合并进本仓库（ngb-pc-native-port）。要求：**设计好架构，不再产生屎山；
不能影响黑之章（及 2004）的准确性**。本文是架构、规矩、步骤和每一步的检查。和 docs/33（架构清理）、docs/34（回归测试）连着读。

## 1. 现状（2026-12-11 实测）

- DOA 仓库 `E:\games\emu\Dead or alive native port\doa-native`（GitHub: DOA123x-xbox-collection-pc-native-port）是从本仓库
  **1099dc6（2026-11-18）分出去的**，之后 151 个提交：**127 个是从忍龙搬过去的**（2.3 帧节拍、2.3.1.x 修复等），DOA 自己的 24 个。
- 两边今天的差别（`diff -w`，按文件，忍龙已挪位置的按新位置对）：
  - 帧节拍几乎相同：`d3d/host.cpp` 差 9 行，`frame_clock.*` 相同。
  - 共用层改法不同的：`d3d/device.cpp` 372 行、`main.cpp` 398、`settings.cpp` 321（忍龙已改成一张表）、`input/xinput.cpp` 209、
    `net/vnet.cpp` 190、`input/padkeys.cpp` 143、`input/sdlpad.cpp` 112、内核 `k_misc / k_file / ktable` 约 200、`audio/dsound.cpp` 56、
    `d3d/dispatch.cpp` 48、`d3d/draw.cpp` 16。
  - 只有 DOA 有的共用层文件：`d3d/d3d_oldxdk.*`（XDK 3925 / 4134 层）、`d3d/d3d_4928.cpp`、`input/ports.*`（每个手柄一个口）、
    `input/voice.*`（Xbox Communicator）、`kernel/cri_lock.cpp`、`net/upnp.*`；工具 `doa_checks.ps1`、`make_doa_release.ps1`、
    `padkeys_test.cpp`、`ports_test.cpp`。
  - 启动器：DOA 复制了一份忍龙启动器做成 `launcher_doa/`（main.cpp 约 4000 行、strings.inc 约 900 行），是最大的一块重复。
  - DOA 加载器里仍编译着忍龙和 BLACK 的全部代码：共用代码里写死的游戏地址 181 个（`check_addresses.py`），版本配置 19 个。
- 运行库名：忍龙 `blackrt.dll`，DOA `hayabusa.dll`（20606d2）。

## 2. 目标架构

### 2.0 最终目标（用户 2026-12-11 定）

**架构要能容纳任何初代 Xbox 游戏：每加一款游戏，只写这款游戏自己的部分。** 具体标准：

- 别人照文档就能把一款游戏接进来，新增的东西只在 `games/<游戏>/`，遇到没见过的 XDK 版本再加一个 `xdk/` 层；
  不改 core，也不用问我们。哪里逼人改 core，哪里就是设计没到位。
- 检验办法：合并完成后挑一款没碰过的同代游戏，按上面的标准试接一次（§7c 第 4 项）。

**这不等于"任何游戏放进来就能跑"**。这条路线在 PC 上直接运行游戏自己的代码、按函数地址挂钩，每款游戏仍然要单独接入和打磨：

- 每个版本都要生成 HLE 表并核对，常常还要补游戏自己的修正（模拟器不用做这一步，这是路线的代价）；
- HLE 只实现了已接的游戏用到的函数，新游戏会用到没实现的 Direct3D / DirectSound 函数或别的库（XACT、更多 Xbox Live 接口等）；
- 每款游戏都会带来新的渲染特性和声音效果，要单独对照真机或 xemu 修；
- 新的 XDK 版本要新的层（现有 3925、4134、4928、5659、5849）。

所以目标的准确说法是：**架构按"能容纳任何 Xbox 游戏"设计，每款游戏的接入工作量只落在它自己的目录里。**

### 2.1 三层，依赖只能往下

```
games/<游戏>/        每个游戏自己的：版本配置、生成的表、地址补丁、菜单、功能          ← 只有这里能写游戏地址
xdk/<版本>/          按 XDK 版本不同的东西：D3D / DSound 结构布局、旧 XDK 的 HLE 实现    ← 不认游戏，只认 XDK 版本
core（其余）          内核、D3D 翻译、声音、输入、联网、线程、加载、设置框架、日志        ← 不认游戏、不认 XDK 版本号
```

- **core 不 include `games/` 下的任何头文件**，只认 `games/games.h`（注册表）和 `build_profile.h`（数据结构）。
- **core 不比较标题 ID、不写游戏地址、不出现游戏名**（`ngb_`、`ng04_`、`doa`、`black` 等前缀的符号只在 `games/` 里）。
- **xdk/ 只按 XDK 版本选**：BuildProfile 写明 `xdk`（3925 / 4134 / 4928 / 5849 …），布局用数据表（`DataLayout` 一类）表达，
  调用处不写 `if (xdk == …)`；旧 XDK 的函数实现是 xdk/ 里的一组 HLE 表项。
- **游戏要的能力由版本配置声明，不靠 core 猜**：例如 `pads = 4`（每个手柄一个口）、`voice = true`（Communicator）、
  `cri_lock = true`、`exit_menu = …`。core 只看这些字段；忍龙的配置不声明的能力，在忍龙里就完全不走。
  启动时把生效的能力写进 setup 日志（一行），回归逐行对比，任何能力被意外打开都会被看到。

### 2.2 目录

```
loader/src/
  core 现有目录：kernel/ d3d/ audio/ input/ net/ …（共用）
  xdk/3925/ xdk/4134/ xdk/4928/ …    ← DOA 的 d3d_oldxdk、d3d_4928 拆到这里
  games/games.h                      ← 注册表：游戏 → 功能安装函数
  games/ninja_gaiden/ ngb/ ng04/ black/   ← 已有
  games/doa/                         ← DOA1 / DOA2 / DOA3（各区）/ DOAX 的配置、表、功能
shared/known_xbes.inc                ← 加上 DOA 各版本（启动器和加载器共用一张）
launcher/
  common/                            ← 两个启动器共用：界面控件、文字表机制、XDVDFS 安装与镜像核对、存档、联网页、手柄 / 按键
  ngb/                               ← 忍龙启动器（现在的 launcher/src 去掉共用部分）
  doa/                               ← DOA 启动器
tools/
  checks.ps1（由 ngb_checks.ps1 推广）  ← 一套检查，游戏清单来自 known_xbes.inc + 本机的游戏目录
```

### 2.3 产品

- 一份源码，CMake 出两个产品：忍龙（`Ninja Gaiden Black.exe`、`Ninja Gaiden.exe`、忍龙启动器、`blackrt.dll`）和 DOA
  （DOA 的程序、DOA 启动器、`hayabusa.dll`）。**运行库名不改**（改名会让已装玩家的快捷方式、显卡首选项失效）：
  同一份 core，按产品给输出名。
- 发版各自独立：`make_release.ps1 -Product ngb|doa`，各发到各自的发布仓库；两个产品的包都不含对方的游戏代码以外的东西
  （运行库是同一份 core，含全部 games/ 的代码，这没关系：只按版本配置启用）。

### 2.4 core 怎么认游戏（2026-12-11 定稿，DOA 的 games/doa 照此写）

在本仓库已有的机制（`build_profile.h` 的 BuildProfile、`game_features.cpp` 的 `patches_for`）上扩展，不另起一套：

1. **事实写在 BuildProfile（数据）**：一个版本是什么样的——地址、表名、手柄口数、有没有语音、CRI 锁的位置、
   4:3 退回……都是 BuildProfile 的字段（或它指向的 `games/<游戏>/` 里的常量结构，像现在的
   `PatchSites`、`LoadMeter`）。字段名写它**是什么**，不写哪个游戏：`pad_ports`（1 = 共用一口，4 = 每个手柄一口）、
   `voice`、`cri_lock`（地址结构指针）、`widescreen_flag_43` 等；默认值 = 忍龙现在的行为，
   所以忍龙的配置一行不用改。
2. **功能在 `patches_for` 一处决定（代码装不装）**：`Game` 加 `DeadOrAlive1 / 2 / 3 / Xtreme`，表格注释加 DOA 列；
   core 的其他地方不再出现 `Game::`、`running_game(`、标题 ID 比较（`check_layers.py` 查）。
3. **XDK 版本从 XBE 自己读**（库版本表里 D3D8 / DSOUND 的版本号），不写进 BuildProfile：`xdk/<版本>/` 按它选，
   和游戏无关。DOA 现在的 `running_xbe_library("D3D8")` 就是这个，挪进 `xdk/` 的选择函数。
4. **游戏代码运行中要接进 core 的地方（钩子）**：`games/games.h` 里一个 `GameHooks` 结构（函数指针：手柄输入过滤、
   每帧回调、设置页……），由游戏的 install 函数填，core 只通过它调用、指针空就不调。BLACK 现在被 core 直接 include
   的那些（`main.cpp`、`xinput.cpp`、`settings.cpp`、`draw.cpp`，见 `check_layers.py` 的 ALLOWED）第 2 步先改成这样，
   给 DOA 当样板。
5. **HLE 表**：每个游戏 / 程序生成的表由 `games/<游戏>/` 登记到一张注册表（名字 → 表），core 按 BuildProfile::tables
   取，不再 include `games/ngb/*.inc`（第 3 步）。

## 3. 规矩（每个提交都要守）

1. **只搬不改的提交和改逻辑的提交分开**；挪文件的提交里不改一行逻辑（`git diff -M` 只显示改名）。
2. **忍龙的行为不变是硬条件**（见第 4 节），任何一个检查不过就不合并。
3. **不复制代码**：DOA 有、忍龙也有的东西，只留一份；两边写法不同的，选更好的那份并在提交说明里写为什么，另一份删掉。
4. **新东西先找位置再写**：属于某个游戏 → `games/`；属于某个 XDK 版本 → `xdk/`；其余才进 core，并且不能带游戏名或地址。
5. **检查进仓库**：`check_addresses.py`（core 里 0 个游戏地址）、新的 `check_layers.py`（core 不 include games/、不出现游戏名前缀；
   xdk/ 不 include games/）每次构建都跑，不过就构建失败。
6. 每一步做完在本文末尾记一行：提交号、检查结果、发现的问题。

## 4. 黑之章（和 2004）的准确性怎么保证

现有的检查（docs/34）加上合并前新做的两项，**每个改到 core 或 xdk 的提交都跑**：

| 检查 | 看什么 | 要求 |
|---|---|---|
| `ngb_checks`：每个已装版本开机 40 秒 + 附带程序 20 秒 | 无异常；setup 日志（版本、表、补丁、钩子、能力）逐行 | 与基线**逐行相同** |
| 启动器 400 张截图 + 约 1000 次点击 | 每一页、面板、确认、列表 | 逐像素相同（只改 DOA 时） |
| EXIT GAME（每个版本） | 开框、关、退出 | 全部通过 |
| 版本识别 77 例 + 镜像核对 12 例 | 启动器认版本 | 输出相同 |
| **新：指纹**（`-FingerprintBaseline`，`tools/fingerprint.py`） | 每个主程序 150 秒：每帧画面的哈希、混音输出、生成的着色器、绘制状态 | 基线各次都出现的部分（稳定集合）在新运行里重现，缺的不超过：画面 3%、声音 1%、着色器 6%、绘制状态 20% |
| 核显 A/B（2+2） | 游戏速度、平均帧时间、p99 | 不变慢（动到 d3d / 节拍 / 声音时必跑） |

- 确定性实测（2026-12-11，黑之章 x2.1，固定游戏时钟，每次 150 秒，4 次）：**按帧号逐像素比不成立**——
  读盘快慢不同，场景开始的帧号每次不同；标题后的实时 3D 演示每次演出来都不一样（同一程序两次只有 65–71% 的帧对得上）。
  能重现的：开机、警告、标题约 2800 种画面（按内容对齐，每次约 20 张淡入淡出的中间帧对不上，<1%）；声音从第一个
  非零样本起逐块相同（约 19 秒，噪声 0）；着色器 81 个（缺 0–3 个）；绘制状态约 1100 种（缺 2–13%，看演示走到哪；
  三次基线时降到 1% 以下）。所以指纹比的是"基线各次都出现的部分在新运行里还在"，不是逐帧相同：开机到标题的画面、
  声音、着色器是硬检查（翻译或混音一错就大片不见）；绘制状态只能发现大的变化，新出现的要逐个看。3D 场景的画面
  没有逐像素检查——这是已知的缺口，靠着色器 / 绘制状态、setup 逐行和"挪文件不改逻辑"补。要补齐得录下游戏发给
  D3D 的全部数据离线重放（约一周），暂不做。
- 反例检查：关掉雾（`--no-fog`）的运行必须被指纹判为不同（结果记在第 8 节）。
- 合法的改变只有两种：（a）DOA 带来的通用修复，忍龙也该有——单独一个提交，写明修了什么、忍龙哪里变了，
  更新基线前给用户看差异；（b）只对声明了某能力的游戏生效——忍龙的检查必须完全不变。

## 5. 步骤

在分支 `doa-merge`（从 cleanup）上做，忍龙照常从 cleanup / 发布分支发版；全部检查通过后再合进 cleanup。

| 步 | 内容 | 谁 | 检查 |
|---|---|---|---|
| 0 | 冻结 DOA：doa-native 打标签（1.1.0 之后的现状），之后 DOA 不在旧仓库加功能；只修紧急问题的，记下来稍后搬 | DOA 会话 | — |
| 1 | 准备：画面 / 声音指纹（先证明确定性）；`check_layers.py`；`ngb_checks` 推广成 `checks.ps1`（游戏清单可含 DOA） | 忍龙会话 | 指纹两次相同 |
| 2 | core 汇合，一个主题一个提交：内核（k_file / k_misc / ktable / k_thread）、输入（xinput / sdlpad / padkeys / ports / mouse）、联网（vnet / upnp）、声音（dsound）、D3D（device / dispatch / draw / texture / resources）、main / settings（DOA 的设置进 kSettings 表） | 忍龙会话主导，DOA 会话核对 DOA 的意图 | 第 4 节全套 |
| 3 | xdk/ 层：`d3d_oldxdk`、`d3d_4928` 拆进 `xdk/`，BuildProfile 加 `xdk` 字段，忍龙的版本标 5849（或实际版本） | 忍龙会话 | 第 4 节全套 |
| 4 | games/doa：DOA 各版本配置、生成的表（`gen_aux_tables.py` 支持 DOA）、DOA 功能；known_xbes.inc 加 DOA；CRI 锁、语音按能力开启 | DOA 会话（在本仓库 `doa-merge` 上） | 忍龙全套不变；DOA：`doa_checks` 的结果与 doa-native 标签版相同 |
| 5 | 启动器：先把共用部分抽成 `launcher/common`（只搬不改，忍龙启动器截图逐像素不变），再把 DOA 启动器建在上面，只留 DOA 自己的页面和文字 | 先忍龙会话（抽共用），后 DOA 会话 | 两个启动器的截图 + 点击 |
| 6 | 构建与发版：CMake 两个产品；`make_release.ps1 -Product`；DOA 的发版检查 | 忍龙会话 | 两个产品各打一次包，过全部检查 |
| 7 | 切换：DOA 之后都在本仓库开发；doa-native 归档；DOA 的 GitHub 源码仓库怎么处理（停更并在 README 指向本仓库，或镜像推送）由用户定 | 用户定 | — |

预计 2–3 周，主要在第 2 步（一个主题一个提交，每个都跑全套）。

## 5b. 第 3 步的设计（2026-12-11）

**现状**：HLE 表是"代码里的数组"：每个 core 源文件（device / resources / draw / dsound / input / ngb_extra）自己 include
BLACK、忍龙 x2.1、各附带程序的表（`{地址, 库函数名, &实现, 参数, 有无返回}`），因为表里要取实现函数的地址；dispatch.cpp
按 `Game::Black` / `Game::NinjaGaidenBlack` / `profile.tables` 三选一。分层检查剩下的 12 处"暂时允许"，有 10 处是这个。

**改成"表是数据，实现按名字找"**：
1. **游戏的表只有数据**：`{地址, 库函数名, 实现名, 参数, 有无返回}`，实现名是字符串（同一个实现可以服务多个库函数名，
   例如 `D3DDevice_SetPalette_4__LTCG_eax1` → `D3DDevice_SetPalette`；空 = 原样运行库自己的代码）。每组表（一个程序的
   函数清单 + 表项 + 设备布局）由 `games/<游戏>/` 登记：`hle_register({"NGB", ...})`，名字就是 BuildProfile::tables。
   BLACK 和忍龙 x2.1 也各有名字（`BLACK`、`NGB`），dispatch.cpp 不再认游戏。生成器 `gen_aux_tables.py` 输出数据，写进
   `games/ngb/`、`games/ng04/`、`games/doa/`（按组分目录），core 不再 include 任何表。
2. **core 的实现按名字公开**：每个源文件末尾一张"实现名 → 函数"清单（`HLE_IMPL(D3DDevice_SetMaterial)`…），
   dispatch 安装时按名字查。表里有、清单里没有的名字：启动失败并写出名字（检查会抓到），不会悄悄漏装。
3. **xdk 层**：`xdk/<版本>/` 一个层 = 自己的实现清单 + 安装函数，按 XBE 库版本表里 D3D8 / DSOUND 的版本号选
   （`xbe_library_version("D3D8")`，从 XBE 读，不认游戏）。5849（忍龙、BLACK、DOA Ultimate）是基准，没有层；
   3925 / 4134（DOA3）、4928（DOAX）各一个层。层的实现名只在层启用时能被查到。
   - DOA 会话提醒：旧 XDK 的 SetIndices 由层自己写 `g_dev + DEV_BASEVERTEX`（doa-native d3d_oldxdk.cpp:267），DOA3 的基准顶点靠它。
   - DOA docs/14 的 4.5（XBE 没有 XNET 段就不开联网）随库版本读取一起做（同一个读 XBE 库 / 段表的函数）。
   - 第 7 节第 3 条：保留区大小检查（已知版本里最大的程序末尾 + 余量不超过 stub 的保留区），加载时写日志。
4. **性能**：查名字只在安装时做一次，运行时和现在一样是直接跳转，没有额外开销。

**D 的细节（2026-12-11 与 DOA 会话定）**：
- 层的版本：DOA3 美版 D3D8 3925 / DSOUND 3936，欧日亚 4134；DOAX 4928；DOA2 和忍龙 5849。D3D 部分看 D3D8 版本，DSOUND 部分看 DSOUND 版本。
- oldxdk 层（3925、4134）：安装函数按版本选参数组，把 g_layout 的 render_state / texture_state 换成加载器按 5849 顺序排的表。
  它必须在取表组布局之后、装钩子之前运行。core 通过 `XdkHooks`（sync_in、sync_out、stored、stored_texture；没装层时为空）调用层。
  层的实现名带前缀（`oldxdk.SetIndices`）：3925 共 20 个，4134 共 14 个。旧 XDK 的 SetIndices 写的是程序自己的 texture_state 表，
  还要写 DEV_BASEVERTEX。层要用的 core 实现由 core 头文件公开。
- 4928 层：没有安装函数，4 个实现（`x4928.` 前缀：GetViewport、GetScreenSpaceOffset、GetVisibilityTestResult、SetIndices）。
- DSOUND：3936 及以下 mix bins 用掩码，4134 及以上用结构。没见过的版本写日志，按较近的已知版本处理。

**准确性怎么证明**（先于重构）：
- A. 测试参数 `--hooks-dump FILE`（默认关）：每个库函数一行"地址 种类 库名 -> 实现的符号名 (参数) returns"，符号名用 pdb 查
  （实现的偏移随任何代码改动都会变，不能直接比）。重构前用 A 的程序把 game\ 下所有 XBE 导出一份作基准。
- B 之后每一步：所有 XBE 的 hooks-dump 逐行相同（每个地址装的是同一个实现、同样的参数），setup 基线和指纹也对照。
- 实现名拼错、清单漏项：启动即失败，检查第一步就会报。

**顺序**：A 摘要 → B 实现清单 + BLACK / NGB 改成数据表（生成器改输出格式）→ C 附带程序 / 2004 / XOD 的表组移进
`games/` → D xdk 层（DOA 的 oldxdk / 4928 搬进来，DOA 会话核对）→ E 清掉 check_layers 的 ALLOWED，加"core 不 include 表"规则。
每步一个提交，每步跑第 4 节全套。

## 5c. 合并后启动器必须有（第 5 步的验收表，2026-12-12）

用户定（§7b）：两边启动器的功能都不能少，可以增强；只去掉忍龙的 xRevive 导入 / 导出。两份清单：忍龙 docs/36、DOA 项目
docs/16_DOA启动器功能清单.md。下表合成它们；〔忍〕〔D〕只有一边有，〔两〕两边都有。验收逐项打勾（中英文、每个作品各看一遍）。

**全局**
- [ ] 〔两〕左上切换作品：黑之章、2004、DOA1U、DOA2U、DOA3、DOAX；每作标题、副标题、主图（DOA 没图时画大数字和斜条）。
- [ ] 〔两〕9 页（开始、安装、显示、图形、控制、存档、联网、关于、支持作者），中英文，记住语言。
- [ ] 〔两〕恢复默认（先确认）；未保存的「保存 / 放弃 / 不保存」；游戏运行中的提示；每个控件的「?」说明；底栏版本和声明。
- [ ] 〔忍〕显卡偏好迁移；〔两〕hayabusa.ini 迁移（用户定保留）。

**开始游戏**
- [ ] 〔两〕开始游戏（按作品启动对应程序；DOA 传 `--hdd savedata --cache-dir savedata\cache_<盘>`）；未就绪时说明原因。
- [ ] 〔两〕游戏、显卡、画面三行状态；〔D〕四作一览（已装 / 未装）。
- [ ] 〔两〕CPU 核心（单核 / 自动）、固定游戏时钟。

**安装**
- [ ] 〔两〕从镜像安装：按 default.xbe 的 SHA-256 认版本（known_xbes，DOA 需要自己的版本位）、认到另一作时切过去 / 提示、
  不认 / 不完整拒绝、空间检查、进度、取消、装完核对、覆盖 / 非空确认、镜像移回收站；〔D〕终极版一张盘装一次两作都能玩、拒绝写到文件夹外。
- [ ] 〔两〕游戏文件夹：更改、默认路径；〔忍〕使用已安装的副本。
- [ ] 〔两〕装完显示"已核对：…"的版本说明；〔D〕终极版（1、2 都能玩）、DOA3 美 / 欧 / 亚（欧版存档单独存放，亚洲版和美版共用）、DOAX。
- [ ] 〔忍〕2004 飓风包卡片（安装包两种布局、本区更新、试玩版说明）；〔D〕1、2 Ultimate 的游戏更新卡片（导出的文件夹 / TDATA / $u，
  核对两个程序）。〔两〕卸载内容（下拉，先确认）、导出。

**显示 / 图形**
- [ ] 〔两〕显示模式、窗口大小、全屏大小、全屏时 60 Hz；亮度、伽马；显卡选择；垂直同步；PerfHUD；低延迟呈现；渲染分辨率；
  抗锯齿（FXAA / MSAA）；纹理过滤；阴影质量、影子柔化、填补接缝、特效保持原尺寸、编译预算；清理着色器缓存。
- [ ] 画面比例：〔两〕16:9、4:3；〔忍〕16:10、21:9、三种超宽、跟随显示器。
- [ ] 〔忍〕招式 / 屏幕闪光（move_flash）。
- [ ] **用户定（2026-12-12，§7b）**：按作品各自显示——只对某作有效的设置，选别的作品时不显示（招式闪光、超宽屏、屏幕白光
  对 DOA 不显示；DOA 的多人键位、手柄分口、更新卡片对忍龙不显示）。实现：由 games/ 登记"这作有哪些设置"，启动器读登记表，
  不在启动器里写作品判断。
- [ ] 一作的设置不影响别的作品（用户定，§7b；设置文件按作品分开的设计见 §7b）。

**控制**
- [ ] 〔忍〕键盘（每个手柄输入一个键）、手柄按钮重映射（`padmap_*`）。
- [ ] 〔D〕1P / 2P 键盘、1P–4P 手柄（`kp1_*`、`kp2_*`、`pad1_*`…`pad4_*`）；手柄分配（每人一个 / 都控制 1P）、交换 1P / 2P；
  实时手柄列表（几 P、按着什么、「按一下试试」，超过四个提示）。两套键位并存，按作品显示。
- [ ] 〔两〕键位冲突规则：一个键只属于一位玩家的一个输入，改键时冲突的那个键被清掉（〔D〕padkeys_test 测这条）。
- [ ] 主机设置（系统语言、声音、数字输出）：〔两〕都有（忍龙在显示页，DOA 在控制页），合并后放一处。
- [ ] 系统语言列表 9 种（用户定 2026-12-12）；某作没带的语言怎么处理：等 DOA 会话验证 language=7 / 8 / 9，验证前不写结论。
- [ ] 全局四组（联网主机 / 账号 / DNS；显卡；系统语言 / 声音 / 数字输出；CPU 核心 / 固定时钟）标"全部游戏"，改一处六作都变（§7b）。

**存档**
- [ ] 〔两〕位置、打开文件夹、摘要；备份（立即、列表与标注、还原先确认、打开备份文件夹）。
- [ ] 〔忍〕同号存档的列出与移除；重签存档。
- [ ] 〔D〕从别处导入存档（选文件夹，先备份）；四作共用 savedata\Partition1、缓存各作分开（DOA2 认得 DOA3 / DOAX 的存档）。
- [ ] 〔D〕实测：存档副本里放一份 DOA3（美版）存档，开 DOA2，日志里打开了 DOA3 的存档文件夹（DOA docs/07 的证据方式；
  欧版 DOA3 是 4D53002D，原机上本来找不到，不算）。
- [ ] ~~〔忍〕xRevive 导入 / 导出~~：用户定去掉。

**联网**
- [ ] 〔两〕联网开关；本机主机（新建、重建、状态、账号列表）；注册（Setup Assistant、步骤、官网、Xbox Live 仪表盘）；
  从 xemu 导入账号；DNS（公网 / 本地 InsigniaDNS、找本机、格式检查）、检查网络。
- [ ] 〔忍〕登录说明（Ranking）；〔D〕DNS 手动地址；〔D〕语音聊天开关和设备选择、UPnP 开关；〔D〕从黑之章导入主机。

**关于、支持作者**
- [ ] 〔两〕关于（版本、作者、网站 / 下载 / 源码 / B 站 / 邮箱、授权、法律声明）；支持作者（文字按各作，收款码）。

**测试和检查**
- [ ] 〔两〕截图与展示开关（`--snap`、`--show-help`、`--show-list`、`--show-ask` 等）；〔忍〕直接执行的开关（`--check-game`、
  `--install-dlc`、`--resign` …）；〔D〕`--update install|export|uninstall`、`--virtual-pads N`。
- [ ] 〔两〕`check_launcher_hits.py`；点击测试；每作 9 页中英文截图对照。
- [ ] 〔D〕ports_test、padkeys_test 用 ctest 跑；〔D〕doa_checks 的开机关口：每个游戏程序空硬盘开机 45 秒，没有未实现的函数和异常、
  跑到超时、至少 300 帧。推广到六作，作为发版前的硬关口。

## 5d. 第 6 步的设计：一个包（2026-12-12，用户定的名字和仓库见 docs/37 §16）

**包的样子**（发版仓库 xbox-og-ninja-x-doa-pc-launcher-release，从 1.0.0 起；源码仓库不发）

```
XBOX-OG-NINJA-x-DOA\
  XBOX OG NINJA x DOA PC Launcher.exe     启动器（从这里进）
  Ninja Gaiden Black.exe  Ninja Gaiden.exe  Dead or Alive 1 Ultimate.exe  Dead or Alive 2 Ultimate.exe
  Dead or Alive 3.exe  Dead or Alive Xtreme Beach Volleyball.exe  hayabusa.dll
  seed\ninja_gaiden\  seed\dou\  seed\doa3\  seed\doax\     每份：shader_seed.bin draw_states.bin texture_pool.txt
                                                            vertex_programs.bin shader_generator.txt（忍龙另有 cpu_textures.bin）
  README.md  README.en.md                 共同的部分：启动器、安装、共用设置、联网、存档、常见问题
  README-Ninja-Gaiden.md  .en.md          忍龙独有的
  README-DOA.md  .en.md                   DOA 独有的
  Smoothness-Settings-CN.md  -EN.md       流畅度指南（共用设置，放共同部分）
  LICENSE.txt
```
另有 -symbols 压缩包：hayabusa.pdb、hayabusa.map、启动器的 .pdb。

**seed 按作品分文件夹**：以前 seed 文件直接放在程序旁边，文件名是写死的；忍龙和 DOA 两套同名，放进一个包就会互相覆盖。
- 现在 `StubProgram::seed`（games/）给每作登记一个名字，加载器只读 `seed\<名字>\`，学到的放 `cache\<名字>\`。
- 一份 seed 对应一起录的几作：
  - 忍龙两作共用 `ninja_gaiden`，和 3.0.0 一样，所以忍龙的行为不变；
  - DOA 分 `dou`（1U、2U，同一张盘）、`doa3`、`doax`。DOA 1.x 四作共用一份，每作开机都把四作的 2514 种状态全预热一遍；分开后每作只预热自己的。
  - DOA3 的四个地区版共用 `doa3`，用不上的条目按 xbe 跳过。
- 找不到文件夹就不预热，不去读别作的。
- `cache\shaders` 仍是共用的：条目按 HLSL 哈希命名，互相不冲突，别作做过的着色器还能省一次编译。
- 代价：从 3.0.0 或 DOA 1.x 原地覆盖升级的玩家，以前学到的 `cache\draw_states.bin`、`texture_pool.txt`、`cpu_textures.bin` 不再读，
  某些地方第一次去会和新装一样。原因是旧文件分不清属于哪一作（覆盖的可能是忍龙文件夹，也可能是 DOA 文件夹）。seed 覆盖了大部分；发布说明里写明。
- 工具（make_*_seed.py）默认写 `seed\ninja_gaiden\`，DOA 的用 `--seed seed\<名字>\...`。ab_igpu、ngb_checks 复制整个 seed\ 文件夹。
  fingerprint.py 读 `cache\<名字>\draw_states.bin`，旧版的构建仍读 `cache\draw_states.bin`。

**发版前的关口**（两边的合起来）：
- ngb_checks：启动器点击、各页截图、忍龙各版本开机；
- doa_checks：六作各开机 45 秒；
- 每份 seed 都要 `shader_generator.py --check`，没盖戳的先用试跑证明再 `--stamp`；
- 每个程序的 ProductVersion 等于发版号；
- Windows Defender 扫描要干净；
- 核显前后对比照旧（ab_igpu），用户的铁律 clean-release 照旧。

## 6. 两个会话怎么分工

- 同一个仓库，**各自的分支**：忍龙会话在 `doa-merge` 上做 0–3、5 的前半、6；DOA 会话在 `doa-merge-games` 上做 4、5 的后半，
  做完由忍龙会话按第 3 节规矩审一遍再合进 `doa-merge`。
- 改 core 的提交只走 `doa-merge`，DOA 会话需要改 core 时提出来，由忍龙会话做（或审过后合）。
- 合并期间 DOA 的玩家问题：在 doa-native 标签版上修紧急的，记进本文第 8 节，第 4 步时一起搬。

## 7. 合并顺带解决的 DOA 待办（2026-12-10 记下、未发的三条）

1. DOA 的 hooks / perf / k_file 里写死的 BLACK 地址范围 → 本仓库已改成按运行的程序判断（166175b、45c5e54），第 2 步自然带过去。
2. DOA 里忍龙和 BLACK 的无用代码（181 个写死地址）→ 合并后它们本来就在 `games/` 下，只对自己的版本生效。
3. stub 的 `XBOX_RESERVE_SIZE 0x1070000` 只比 DOA2 的程序末尾 0x106DAE0 多约 9 KB → 第 3 步加一个检查：已知版本里最大的程序
   末尾 + 余量不超过保留区（加载时日志写出，checks 比对）。

## 7b. 用户已定的通用修复

- UPnP 端口转发（DOA docs/14 4.4，2026-12-11 用户定）：代码一份共用，默认值按产品分——DOA 开，忍龙关
  （black.ini `online_upnp = 0`，玩家可自己打开）。理由：忍龙联网只有排行榜 / 锦标赛（连服务器，没有玩家之间直连），
  转发对它没有好处；副作用是运行时路由器开着一个对外 UDP 端口、崩溃后转发残留到下次启动、退出最多多等 1.5 秒。
- Xbox 取这台 PC 的局域网地址 + 代理 ARP（DOA docs/14 4.1、4.2，2026-12-11 用户定）：同 UPnP，设置 `online_lan`，
  DOA 开、忍龙关（同一路由器后的主机互连只对点对点对战有用）。两个都关时不查网卡，Xbox 仍是 10.0.2.15，DHCP / ARP 与以前一样。
- 其他已给用户看过并提交的通用修复（2026-12-11）：纤程偏移从代码读（f25a9b6，忍龙 12 个程序读出都是 +8）、
  SetMaterial 写设备对象（e8b8cff，忍龙游戏不调用，只影响 2004 更新程序和仪表盘）、切错的函数交给 HLE 跳转（b673a62，
  忍龙走不到）、基准顶点按库的规则对所有程序生效（d6a88de，忍龙实测 400 多万次索引绘制全为 0）。
- 没有 XNET 网络库的程序不进联网（DOA docs/14 4.5，827b220，2026-12-11 用户定，两个会话里各说了一次：忍龙会话"提交吧"，
  DOA 会话"保留XNET，街机版不能联网没关系"）：只对已知版本；受影响的是 DOA3、DOAX 和忍龙附带的街机 / FC 程序，
  它们本来就没有可联网的东西，日志少了联网那几行，其余照常。
- 文件名（2026-12-11，两个会话里都说了"都叫hayabusa"）：运行库、设置、日志全部 hayabusa.dll / .ini / .log（fc3451e、b80fc25）；
  DOA 程序用 DOA 原有图标（忍龙会话："doa图标用原有图标，如果只用一个dll就改名为hayabusa.dll"）。
- 发版只出一个包（2026-12-12，DOA 会话转告，原话"同意，一个包，seed按你说的规则来"）：忍龙和 DOA 同一个包、一份发版脚本、
  一个版本号、一份发版前检查。版本号怎么编、README 怎么合没定，第 6 步时问用户。
- 首次进场景的预备资料（忍龙的 seed、seed_doa）的规则（同上，2026-12-12）：
  a. 谁改着色器生成器，谁就在同一次改动里重做所有游戏的 seed；
  b. 每份 seed 记下它是哪一版生成器产生的（生成器的哈希），发版检查发现不一致就拒绝打包——记录和检查在 core 与发版脚本，忍龙会话做；
  c. DOA 各作重做 seed 的步骤写成脚本放在 DOA 的目录——DOA 会话做（按 b 定下的格式）。
- 启动器（2026-12-12，DOA 会话转告，原话"保留，自动搬移，总之启动器上面两边不能缺功能，忍龙那边从xreview导出导入的功能不要了，
  其他基础功能都得有可以增强但不能少"）：合并后的启动器（第 5 步）里，忍龙启动器和 DOA 启动器原有的功能都要在，只能增强不能少。
  唯一去掉的：忍龙"存档"页的"从 xRevive 导入 / 导出到 xRevive"（strings.inc 的 ImportX、ExportX、ImportDone、ExportDone、
  AskImport、AskExport 和导入前的备份说明；原话写作"xreview"，启动器里只有 xRevive 这一组，按它理解）。"联网"页的
  "从 xemu 导入主机身份"不在其内，保留。第 5 步动手前两个会话各列自己启动器的功能清单（逐页逐项），合成"合并后必须有"的表
  写进本文，验收逐项打勾（已列：§5c，忍龙 docs/36）。
- 设置按作品（2026-12-12，DOA 会话转告，原话"合并的话按游戏各自显示，个性化的设置不能影响全局游戏"）：
  1. 启动器按当前选的作品显示设置：只对某作有效的不显示给别的作品（§5c）。
  2. 一作的设置不能改变别的作品。**现状不符**：hayabusa.ini 一个文件、不分节，黑之章和 2004 一直共用全部键（忍龙这边），
     DOA 1.x 的四作也共用（doa-v1.1.0-final launcher_doa main.cpp 376–437；只有游戏文件夹、所选作品、缓存目录分开）。
     合并后六作读同一组键——DOA2 改 4:3，忍龙也跟着变。要改。
  **方案**（两个会话一致，第 5 步做；格式定后 DOA 会话改它那边的读写）：
  - 仍是一个 hayabusa.ini，每作一节：`[black]`、`[ng04]`、`[doa1u]`、`[doa2u]`、`[doa3]`、`[doax]`。节名由 games/ 登记（和作品的
    其他事实放一起），core 和启动器只读登记，不写作品名。
  - 读：本作那一节有值用它；没有用程序默认值，**不回落到别的作品**。写：游戏内菜单、Alt+Enter、启动器都只写本作那一节。
  - 全局一份的只有下面用户定的那些（b），放在文件开头（节外）。
  - 迁移：不分节的旧文件（含刚从 black.ini 搬来的）第一次读到时，把每个旧值复制给每一作当初值，再写成分节格式——老玩家什么都不丢。
  **用户定**（2026-12-12，DOA 会话用选择题问的）：
  a. 黑之章和 2004 也分开。老玩家两作的初值相同（旧值），之后各改各的。
  b. 全局一份（改一次所有作品都变），四组全选：联网的主机身份 / 账号 / DNS；显卡选择；系统语言、声音、数字输出；
     CPU 核心、固定游戏时钟。其余设置全部每作一份。
  c. 系统语言（用户附言，原话"我之前注意到doa的系统语言比忍龙少，应该是有问题，所以一并修了"）：语言是全局一份，列表只能有一个，
     用忍龙的 9 种（DOA 1.x 启动器只列 1–6，doa-v1.1.0-final launcher_doa main.cpp 2363–2375，理由是各盘只带这几种文字）；
     第 5 步做。待验证（DOA 会话跑）：DOA 各作选它没带的语言（7 / 8 / 9）时退回英文、不出错。
  b 的格式（忍龙会话定，2026-12-12）：生成器 = `tools/shader_generator.py` 里 FILES 列的源文件（ffp_ps、ffp_vs、pshader、
  vshader、nv2a_vsh 的 .cpp/.h），生成器号 = 它们去掉注释和空白后的 SHA-256 前 16 位（只改注释不算换生成器，改任何代码都算）。
  一个 seed 文件夹里只有 shader_seed.bin 装着生成器的产物（HLSL 和字节码），其余是输入（绘制状态、贴图形状、顶点程序位置、
  CPU 贴图），所以记录只对它：同文件夹的 `shader_generator.txt`，第一行生成器号，第二行说明是什么做的。
  `tools/make_shader_seed.py` 写 seed 时自动写这个文件；`--base`（在旧 seed 上加）在旧 seed 的生成器号不是现在的时拒绝。
  `make_release.ps1` 对每个要发的 seed 文件夹跑 `shader_generator.py --check`，不一致就停。DOA 的脚本：做完 seed_doa\shader_seed.bin
  时同样调用 `shader_generator.py --stamp seed_doa`（或直接用 make_shader_seed.py 输出到 seed_doa\，它自己会写）。
  现状：seed\ 还没有记录，发版检查会拒绝；要先用一次测试运行的缓存跑 `make_shader_seed.py --check` 证明它还对，再 `--stamp`。

## 7c. 这部作品还欠缺什么（2026-12-11，两个会话合起来的看法；做不做、先做哪项由用户在合并完成后定）

用户 2026-12-11 确认这份清单（忍龙会话："把这5项记进文档，合并再决定做不做吧"；DOA 会话："记下来，给忍龙那边也说一下"）。
**合并跑通后由用户挑选，之前两个会话都不开工。** 第五节"两套产品怎么共存"的问题，第 5、6 步前由先走到那一步的会话拿去问用户。

标注：〔忍〕忍龙会话提的，〔D〕DOA 会话提的，〔两〕两边都提了。

**前提**〔两〕：合并本身要跑通。第 3 步 D、E 还没跑游戏验证；DOA 还没在本仓库的程序上开机（第 4 步）。

**一、代码**（按两边商定的顺序；做的话按 docs/33 的方式先出设计，每步 hooks-dump、setup 基线、指纹对照，一步一个提交）

1. **快速测试**〔两〕：不依赖游戏的部分写秒级测试（旧 XDK 的状态编号翻译 rs_new / ts_new / op_new、掩码转 mix bins、
   xdk_install 的边界、black.ini 解析、XBE 读取），每次构建都跑；整套检查（约一小时）留给发版前。现在只有手柄分配和
   键盘双人有规则测试。排第一：有了它，下面的拆分才敢拆、拆得快。
2. **拆大文件**〔两〕：device.cpp（三千多行）、dsound.cpp（一千八百行）、draw.cpp、main.cpp 按职责拆开。最容易带进回归。
2'. **生成器的特例变数据**〔忍，D 建议和 2 并列〕：gen_aux_tables.py 里按程序写的地址（NAMED、SAME_LIBRARIES、各程序的
   地址列表、NOT_DOA3 等）挪进各游戏目录的数据文件，生成器只留通用逻辑。它决定"加一款游戏要不要碰 tools/ 和 core"。
3. **注释瘦身**〔忍〕：长段来龙去脉挪进 docs，代码只留"是什么、为什么"。条件〔D〕：注释里的"地址 + 证据"（如
   0x1C6E7F、MaskBins 的来源）挪进 docs 并留链接，不能删（结论附证据是项目规矩）。
- **统一换行符**〔忍〕：加 .gitattributes。成本近乎零，不排队，合并完找没有并行分支的空档随时做。

**二、设计是否真的到位**〔D〕

4. **用一款没碰过的同代游戏验证分层**：合并完成后只写 games/ 和必要的 xdk/ 去接；哪里逼人改 core，哪里就是设计没到位。
   目标：别人照文档就能加一款游戏，不用问我们。
5. **指纹按画面状态按键**：现在 --press 只认画格编号，载入时间或构建一变格号就可能对不上（DOA2 录基线时还碰到：警告页按 start 跳不过，之后的影片只有长按 A 能跳；doa-native docs/15_指纹基线.md）。
   加"画面哈希稳定 N 格后再按"或"等日志出现某行"的写法。

**三、DOA 的准确性缺口**〔D〕（都记在 doa-native 的 docs 里，没修）

- 混响近似：游戏下载给 DSP 的效果程序没翻译（DOA2 xtalkamp.bin；DOA3 dsstdfx.bin 25,728 字节，不是忍龙那份），四作都受影响。
- 四作都没和 xemu / 真机对照过。已知疑点：DOA2U 光晕比原机弱（玩家反馈，doa-native docs/11_玩家反馈.md §2）；皮肤、丝袜亮度和紫色偏色；
  枫叶场景演示时天空是黑的；DOA3 MODE SELECT 墙上的白十字。
- 只存不做：D3DRS_MULTISAMPLETYPE；Present 的矩形被忽略；wbinvd 靠异常跳过。
- DOA2U 摔进爆炸的 20 FPS 慢动作：联机有、单机没有，原机单机是否也有没证实（doa-native docs/11_玩家反馈.md §3）。

**四、没测过的**〔D〕：同一路由器后两台电脑联机；语音能否互相听到；DOA1U 联机对战；DOAX 没完整过完一个假期；
DOA3、DOAX 没在集显上测过。

**五、两套产品怎么共存**〔D〕（第 5、6 步前要用户定）

- ~~运行库和设置文件的名字~~ **已定（用户 2026-12-11）**：只有一个运行库，全部叫 hayabusa.dll / hayabusa.ini / hayabusa.log
  （fc3451e、b80fc25）。老玩家原地更新时，black.ini 自动改名为 hayabusa.ini、设置保留（没有 hayabusa.ini 时才改；
  两个都在时不动 black.ini）：**用户定，保留**（2026-12-12，DOA 会话转告，原话"保留，自动搬移"）。
- 发版：make_doa_release.ps1 和忍龙的两份脚本；安装包、README 一个还是两个。
- DOA 各作互找存档：**用户要支持（2026-12-11）**。更正（DOA 会话）：原来这里写"各用各的 hdd、互相找不到"是 doa-native
  docs/04、05 的旧记录；DOA 1.x 的启动器起就已支持（doa-native docs/07）：四作共用 savedata\Partition1，缓存各作分开
  （cache_dou、cache_doa3、cache_doax），DOA2 能找到 DOA3、DOAX 的存档，也不互删 voice.afs。合并后结构照此
  （StubProgram 的 hdd_default 四作都是 savedata，cache 为 dou / dou / doa3 / doax，3c2002c 的 `--cache-dir`）。
  第 5 步的 DOA 启动器页面传 `--hdd savedata` 和 `--cache-dir cache_<x>`；**最终验收加一项**：测试存档副本里放一份 DOA3 存档，
  DOA2 能认出来。DOA2 找的标题是 54430001（美、日、亚版 DOA3）和 54430007（DOAX）；欧版 DOA3 是 4D53002D，原机上本来就
  找不到，不是缺陷。
- seed_doa（首次进场景的预备资料）：着色器生成器文字一改就要重做。合并后谁负责、何时做。

**第 4 步的已知卡点**〔D〕（不是清理项，记在这里备查）：kDoaNeeds 等 BuildProfile 的能力字段 pad_ports、voice、
cri_lock、draw_base_vertex、widescreen_flag_43；忍龙会话负责。

## 8. 记录

（每步做完记一行：提交号、检查结果、发现的问题。）

- 第 1 步（2026-12-11）：329d64b `--frame-hashes`；`tools/fingerprint.py`、`check_layers.py`（ALLOWED 29 项待第 2–3 步清掉）、`ngb_checks.ps1` 的 -SaveFingerprints / -FingerprintBaseline / -Only。反例：关雾（`--no-fog`）两次运行都判为不同——绘制状态缺 53%（画面、声音、着色器不变：标题画面不用雾，雾是渲染状态不在着色器里）；正常运行对三次基线缺 0.9%。
- 第 2 步（2026-12-11）：712035d `Game` 加 DOA 四作、`Program::Boot`；5335c59 BLACK 改由 `games.h` 的 GameHooks（PC 输入、测试键 / 提示、视野缩放、interval TWO、屏幕偏移基数）和 `settings_add_lines` 接入，`check_layers` 允许名单 29 → 12。运行验证（run/merge_check1.log）：启动器 400 张逐像素相同；12 个程序 + 附带程序 setup 逐行同基线；指纹全部通过（画面判定部分缺 0–0.3%，声音 0，着色器 0–1，绘制状态 0.7–11.6%）。2004 的着色器 / 绘制状态"未检查"：2004 没有演示，只自动播 CG，之后停在 2D 标题菜单（用户说明），要靠按键脚本进第 1 章补 3D 覆盖。BLACK（黑煞）没有游戏文件，只编译 + 逐行对照，未运行。
- `--skip-videos` 是 black-pc 带来的 BLACK 专用开关（把 BLACK 的 `.xmv` 换成它 9 秒的 `LO_n_US.xmv`），对忍龙的 `.sfd` 从来不起作用；指纹和 EXIT GAME 检查以前带着它，等于没带，结果不受影响。现已移到 `games/black/black.cpp`，通过 GameHooks 的 `disc_file_for` 接入；共用代码里那段只在这个开关下打印 `.sfd` 读取的日志（"为 --skip-videos 做准备"，从未接上）删除；`check_layers` 新增一条规则：共用代码不点名游戏自己的光盘文件（视频、归档、音频库）。另外 2004 首次游玩不能跳过开头 CG，看过并存档后才能跳（用户说明）。
- 第 2 步（2026-12-11，91f1ff7）：搬入 DOA docs/14 的 5.1（23 个内核导入）、5.2、5.5（光驱 MODE SENSE 0x3E 页），忍龙都走不到。`GameHooks::disc_file` 改为回答"同一个 / 另一个 / 没有这个文件"，打开、取属性、FindFirstFile 单个文件都问它。**计划更正**：DOA 的一盘两作标记（`doa1.txt` / `doa2.txt`）是 DOA 自己的光盘文件规则，由 DOA 会话写成这个钩子放在 games/doa，不设 `disc_pair` 字段；忍龙的"黑之章 ↔ 2004 程序切换"是产品层的事（哪个程序配哪个游戏、提示文字），归第 6 步。`save_xnaddr_call`（5.7）是改游戏固定地址上的一条 call，属于游戏补丁，放 games/doa，由 patches_for 决定，不是 BuildProfile 字段。2004 指纹改为按帧号按键进第 1 章（f932342，见上）。
- 第 2 步（2026-12-11，续）：合入 DOA 会话的 games/doa（42d0c49、aa85dfe：表、配置、光盘标记、存档地址；用它改过的生成器重新生成忍龙的表，逐字节相同）；core 加 `Patches::doa`、`--game-option`（e582f8b）；上面 7b 的五项通用修复；联网两项设置（e84a853）。未搬：DOA 的 4.5（没有 XNET 段不开联网，需要 `running_xbe_section`）、第 3 步的 xdk 内容、输入（3.x）、语音。DOA 产品的 `online_lan` / `online_upnp` 默认开，第 6 步在产品层设。
- 第 3 步 A（2026-12-11）：`--hooks-dump`（b62baa8）。B：表成了数据。BLACK 的手写行原样搬到 `games/black/*_table.inc`（H 宏在 `games/black/hle_tables.cpp` 里展开成 `{地址, 名, "实现名", 参数, 返回}`）；忍龙 x2.1 的手写行在 `games/ngb/`（hle_tables.cpp、extra_table.inc、dsound_rows.inc、input_table.inc）；生成的附带程序 / 2004 / XOD 表搬到 `games/ninja_gaiden/auxtab/`，DOA 的由 `games/doa/doa_tables.cpp` 登记；设备布局随各自的组。core 文件末尾只剩 `kImpls`（HLE_IMPL 名字清单），dispatch 按 `BuildProfile::tables`（BLACK 现在是 "BLACK"，忍龙主程序 "NGB"）找组、按名字找实现，找不到就不启动。生成器改成输出数据：重新生成的 20 个文件除格式和第一行外逐行相同（生成器以前读整个 core 文件的 H 行，连带忍龙 dsound / input 的手写行，现在显式读这两个文件，顺序不变）。`games/ngb/d3d_ngb.cpp` 的替换函数其实是 XDK 5849 LTCG 的包装，附带程序和 DOA 也用，D 时挪到 xdk 层。check_layers 的 ALLOWED 只剩 main.cpp 的 3 处（第 6 步）；check_addresses 去掉了对表的豁免。
- 第 3 步 B 的运行验证（2026-12-11，run/merge_check3.log，2721234 的构建）：2004 五个程序的指纹基线改成按键进第 1 章（run/fp_base，每个 3 遍：着色器 8 → 34、绘制状态 3 → 126–129；旧的标题版移到 run/fp_base_2004title）。全部通过：启动器 400 张逐像素相同；12 个程序 + 附带程序 setup 逐行同基线；指纹画面缺 0–0.4%、声音 0、着色器 0–1、绘制状态 0–14.3%（va_x2 最高，限 20%）。2004 美版更新包能判定的稳定画面只有 2706 帧（其他 2004 程序 9000–10000），它的三遍基线较早分开，画面一项覆盖较少。DOA 会话的层前缀（b10faaf）已合入，忍龙的表不变。
- 第 3 步 D（2026-12-11）：DOA 的 d3d_oldxdk / d3d_4928 原样搬进 `xdk/oldxdk.cpp`、`xdk/x4928.cpp`；`xdk/xdk.cpp` 按 XBE 库表里 D3D8 / DSOUND 的 build 选层（`xbe_library_build`，不认游戏）。core 调层的接口 `XdkHooks` 放在 core 的 `xdk_hooks.h`（sync_in / sync_out / stored / stored_texture，外加 DSOUND 的`dsound_mask_bins`），没装层时全空，core 只多一次判空；层用到的 core 实现由 `d3d/hle_api.h` 公开（d3d_ngb.cpp 原来自己写的 6 个声明也改用它）。层的实现名 `oldxdk.*`（20 个）、`x4928.*`（4 个）只在层安装时登记，和 games/doa 表里的 24 个名字逐一对上。DSOUND 掩码形式（3936 及以下）进了 audio/dsound.cpp（CreateSoundBuffer、SetMixBins；SetMixBinVolumes 的 12 字节形式留给第 2 步的 DOA 新 HLE）。忍龙 x2.1 的 LTCG 包装留在 games/ngb：它们属于那次链接，不属于 XDK 版本。新工具 `tools/check_xdk.py 文件夹…`：列出每个 XBE 的 D3D8 / DSOUND build、分到的层、有无 XNET、离保留区末尾还剩多少（少于 64 KB 失败；dashupdate.xbe 不算，移植从不运行它）。忍龙全部 41 个程序无层，最紧的 2004 欧版剩 260 KB；DOA：DOA3 美版 oldxdk(3925)+掩码，欧日亚 oldxdk(4134)，DOAX x4928，DOA1/2 无层，和约定一致。**第 4 步要注意**：DOA2 末尾 0x106E000 超出本仓库 stub 的保留区（0xF00000，末尾 0xF10000），DOAX 只剩 68 KB；DOA 的程序进来时保留区要加大（至少到 0x1080000）。
- 第 3 步 E（2026-12-11）：main.cpp 里最后 3 处认游戏（黑之章 / 2004 两个 exe 找游戏、找错游戏时的提示）改成游戏登记的数据：`games.h StubProgram`（NGB_GAME、exe 名、title ID、launcher.ini 的键、默认路径、两条提示），忍龙的 3 项（0 = 任意、1 黑之章、2 2004）在 `games/ninja_gaiden/programs.cpp`，提示原文不动；DOA 的程序进来时各自登记即可。check_layers.py 的 ALLOWED 清空并删掉，新增两条：core 不 include HLE 表（*_table(s).inc、*_functions.inc、*_rows.inc、auxtab/），core 只 include xdk/ 的 xdk.h；在临时副本里埋 4 种违规，全部报出。
- 第 3 步 D、E、XNET 的运行验证（2026-12-11）：hooks-dump 对照 D 之前冻结的程序，忍龙 37 个程序逐行相同（run/hooksdump_D_before、run/hooksdump_D_after）；DOA 的程序还不在已知版本表里（第 4 步加），所以它们的层要到第 4 步才能实跑。整套检查（run/merge_check4.log）全部通过：启动器 400 张逐像素相同，12 个程序和附带程序 setup 逐行同基线，指纹画面缺 0–0.2%、声音 0、着色器 0–1、绘制状态 0–11%。整套检查都带 --offline，走不到 XNET 判断，所以另测：美版 NinjaTomoe.xbe 带 --online 开机，日志有 "online: off (this program has no XNET library...)"，没有 Insignia / vnet / UPnP 的任何一行，画面到 780 格、声音在放，按超时正常退出。第 3 步到此验证完。附带的检查盲点：XNET 那种只在联网时走的路径，整套检查覆盖不到。
- 第 4 步起步（2026-12-11）：程序表改成各游戏登记、`games/programs.cpp` 汇总（`StubPrograms ninja_gaiden_programs()`，DOA 会话加 `doa_programs()`）；StubProgram 加 `xbe`（非空时 launcher.ini 的值是游戏文件夹，接上这个文件名：DOA1、DOA2 同盘共用 game_dou）和 `hdd_default`（ini 没有 hdd 时的存档文件夹，DOA 是 savedata）。和 doa-native 的一处不同（DOA 会话已接受）：ini 指的文件夹里找不到程序时退回默认路径再报错。
- 第 4 步 core 部分（2026-12-11，忍龙会话，用户睡前交代"和 DOA 协作准确合并完"）：DOA 在 core 里有、本仓库没有的全部搬入，一个主题一个提交：34dc026 每个玩家一个手柄口（input/ports、sdlpad 多槽、padkeys 的 kp1_/kp2_ 和 pad1_–pad4_，`BuildProfile::pad_ports`，新测试 ports_test 每次构建跑）；8dbebe3 语音（`BuildProfile::voice`）；78c652c 游戏不要宽屏时 4:3（`widescreen_flag_43`）；3c2002c 缓存分区单独的文件夹（`--cache-dir`、`StubProgram::cache`）；0f26aac Boot 程序重启带 --press；7a6548f 游戏自己的帧缓冲、超采样后缓冲回读、D3DDevice_Reset；2b0e655 只有普通 D3D8 程序调用的 20 个 D3D 函数；4099d43 CreateIndexBuffer2 / CreatePalette2；bf21e1f 推送缓冲 0x1518；90ec39e XAudioDownloadEffectsImage；75b86d9 DOA 四个 exe（4–7，名字同 doa-native）、保留区 0xF00000 → 0x1080000（check_xdk 全部通过，最紧 DOA2 剩 136 KB）。DOA 会话的 games/doa 提交 dab1ea0、a5eeaa8、8c19c4a 摘过来（kDoaNeeds 删掉，能力全在 BuildProfile）。新函数在 games/black 的目录表里地址为 0（不装），名字进 gen_aux_tables 的 DOA_ONLY，gen_ngb_hle 也跳过它们；每组重新生成后只有 games/doa 变，按（程序、地址、名字、实现、参数、返回）和 doa-v1.1.0-final 的 auxtab 逐行比，169 行全部相同；games/doa 表里 223 个实现名全部有登记。和 doa-native 不同的写法：XAudioDownloadEffectsImage 用已有的 `image_xbe()->section_named` 找段，不再加 `running_xbe_section`。draw.cpp 剩下的差别只是 --debug-draws 的调用者判断（本仓库已是第 2 步的写法），不搬。
  **忍龙行为变化（2026-12-12 查清，用户看过）**：7a6548f 的 set_multisample 按游戏要的多重采样类型写设备对象 0x96C / 0x970（后台缓冲缩放，GetBackBufferScale 读；3.0.0 固定写 1.0）。忍龙本体要 0x11、附带 SNES / 街机程序要 0，写的仍是 1.0；只有 2004 的下载程序（NEW NOTICE!）要 0x2222（2×2 超采样），现在写 2.0 并真开超采样。实测（run/dl_*，联网，同一份硬盘副本）：美版光盘、欧版标题更新的下载程序各 60 秒，3.0.0 与新构建各 12 张截图，只有选中账号名的闪动处（x 440–771、y 371–406）不同，其余逐像素相同——保留。下载程序进了 ngb_checks（-OnlineHdd，联网跑；离线它 4 秒就回游戏，不跑）。**等用户定**：DOA exe 的图标（暂无；DOA 自己的在 doa-native launcher_doa/art）、产品名 / 版本信息、运行库名（现在 blackrt.dll）——都属第五节。
- 用户定（2026-12-11）：DOA 程序用 DOA 原有图标；运行库只有一个，改名为 hayabusa.dll（fc3451e：CMake 目标 hayabusa；host.cpp 用 `__ImageBase` 找自己，文件名只在 CMake 里；DOA 四个 exe 用 `launcher_doa/art/icon.ico`，和 doa-native 同一个文件，生成脚本 `tools/make_doa_icon.ps1` 一起搬来；检查和 A/B 工具两个名字都认，旧构建是 blackrt.dll）。设置 / 日志文件名（black.ini / black.log）用户没说，未动。玩家解压覆盖旧版时会留下一个没人加载的 blackrt.dll，发版说明里写一句。另：c9a3216（known_xbes 的 DOA 行）的提交说明写的 Fifteen，实际 14 行，不改历史，记在这里。
- 用户定（2026-12-11）：设置和日志也叫 hayabusa（"都叫hayabusa"，DOA 会话那边也说了"都叫hayabusa.*"）：b80fc25，`shared/port_files.h` 一处命名（游戏程序和启动器共用）；black.ini 的迁移见第五节"待用户看"。验证：settings_compare 旧构建（blackrt + black.ini）对新构建 17 例全同；迁移三种情况（只有 black.ini / 两个都有 / 都没有）实测都对。整套检查第 6 轮因此停掉重跑（在 b80fc25 的构建上）。
