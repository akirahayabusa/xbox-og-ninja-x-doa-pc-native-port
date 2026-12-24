**简体中文** | [English](README.en.md)

# XBOX OG NINJA×DOA PC Launcher（隼龙 · 初代 Xbox 合集）

初代 Xbox 上《忍者龙剑传》《死或生》《天诛》三个系列共七作的非官方 Windows 原生移植，一个启动器、一个包：

| 系列 | 作品与版本 | 这一系列的说明 |
|---|---|---|
| 忍者龙剑传 | 黑之章：美版、日韩版、欧版原版，基本版 va-zh-x2、飓风版 vb-zh-x2.1 / vb-jp-x2.1；忍者龙剑传（2004）：美版、欧版光盘（含各自的联网更新）、日版店头体验版和飓风包 | [README-Ninja-Gaiden.md](README-Ninja-Gaiden.md) |
| 死或生 | 死或生 1 终极版、死或生 2 终极版、死或生 3（美版、欧版、日版、亚洲版）、死或生 沙滩排球 | [README-DOA.md](README-DOA.md) |
| 天诛 | 天诛 参：日版及其简体中文汉化版、美版、欧版（英文、法文） | 本文下方「天诛 参」 |

这份说明写三个系列共同的部分：启动器与安装、每作分开和七作共用的设置、显示、手柄、联网准备、在 Windows 和 Linux 上运行、
构建。各作支持哪些版本、截图、更新记录、已知问题和只属于这一系列的内容，见上表里各系列的说明。

每作一个游戏程序，读取你自己的 `default.xbe`，把原版 x86 游戏代码直接放在 PC 上运行；Xbox 内核、Direct3D 8、DirectSound
等系统部分由七作共用的加载器 `hayabusa.dll` 在 PC 上重新实现（HLE）。游戏代码不经模拟器逐条解释，也不在磁盘上修改。

本项目从 [black-pc](https://github.com/Spark198rus/black-pc) 分支而来。black-pc 是 BLACK 的原生移植：BLACK 中文名
《黑煞》，是 Criterion / EA 2006 年的第一人称射击游戏，**不是《忍者龙剑传 黑之章》**。

**需要自备游戏。** 本仓库和发布包都不含任何游戏代码、数据或 Microsoft XDK 代码。

**下载**：[xbox-og-ninja-x-doa-pc-launcher-release](https://github.com/akirahayabusa/xbox-og-ninja-x-doa-pc-launcher-release)，
从 1.0.0 起。以前单独发布的《忍者龙剑传》移植（最后一版 3.0.0）和《死或生》移植（最后一版 1.1.0）的设定、存档和联网主机，
可以用启动器的「从旧版文件夹迁移」搬过来（见下文）。

## 流畅度设置

游戏速度在任何设置下都正确：屏幕是 60 / 120 / 240 Hz 一类时，游戏时钟对准屏幕的刷新（和 59.94 Hz 最多差 0.4%），其他刷新率下固定
59.94 Hz，时钟从不等待屏幕。下面的设置只影响画面是否均匀、是否撕裂。

| 显示器 | 推荐显示模式 | 垂直同步 | 全屏时用 60 Hz | 低延迟呈现 |
|---|---|---|---|---|
| 60 Hz | 无边框（延迟最低）；任意 | 真全屏：开或关都行 | 无影响 | 窗口、真全屏建议开；无边框在意流畅就关（见下） |
| 120 / 240 Hz | 任意 | 真全屏：开 | 无影响 | 几乎无作用 |
| 144 / 165 Hz | 无边框或真全屏 | 真全屏：开 | 开（默认） | 窗口、真全屏建议开；无边框在意流畅就关（见下） |
| 开了 G-SYNC / FreeSync | 无边框或真全屏，保持默认 | 开或关都行 | 开（默认，最均匀）；想保留高刷就关 | 窗口、真全屏建议开；无边框在意流畅就关（见下） |

144 / 165 Hz 屏幕用窗口时仍是每帧 3 次 / 2 次刷新交替（窗口不能单独改屏幕刷新率），想均匀请把 Windows 刷新率改成 60 Hz。
详细说明见发布包里的 `Smoothness-Settings-CN.md`。

## 运行

**需要**：Windows 10 或 11（64 位系统即可，程序本身是 32 位），支持 Direct3D 9 的显卡（集成显卡也可以），以及你自己的
游戏镜像（各系列说明里列出的版本之一）。不需要另外安装任何运行环境：用到的 Direct3D、XAudio2、XInput 都是 Windows 自带的，C++ 运行库已编进程序。

**用启动器（推荐）**：

1. 解压发布包。里面的 `XBOX-OG-NINJA-x-DOA\` 文件夹放在哪里都可以：

   ```
   XBOX-OG-NINJA-x-DOA\
     XBOX OG NINJA x DOA PC Launcher.exe         启动器：七作都从这里进
     Ninja Gaiden Black.exe                      忍者龙剑传 黑之章
     Ninja Gaiden.exe                            忍者龙剑传（2004）
     Dead or Alive 1 Ultimate.exe                死或生 1 终极版
     Dead or Alive 2 Ultimate.exe                死或生 2 终极版
     Dead or Alive 3.exe                         死或生 3
     Dead or Alive Xtreme Beach Volleyball.exe   死或生 沙滩排球
     Tenchu Return from Darkness.exe             天诛 参
     hayabusa.dll                                七个游戏程序共用的运行库
     seed\                                       预先做好的着色器等，每作一份（天诛 参只录到第一关开场）：第一次进场景少卡一下
     game\  game_ng04\  game_dou\  game_doa3\  game_doax\  game_tenchu3\
                                                 各作的安装位置（启动器装进来；终极版 1、2 同一张盘，共用 game_dou）
     savedata\                                   Xbox 硬盘：存档与游戏设定（第一次运行时自动建立）
     hayabusa.ini                                设置：每作一节，七作共用的在最前面
   ```

2. 打开启动器，左上角先选系列（忍者龙剑传 / 死或生 / 天诛），再选作品。在「安装」页选这一作的游戏镜像（`.iso`），装到「游戏安装
   路径」（默认是启动器旁对应的 `game…` 文件夹）。装完会逐个核对游戏程序，也可以选择把镜像移到回收站。已经解包过的游戏，
   在同一页选那个文件夹即可。
   「安装」页下面的「七作一览」显示哪几作已经装好，点一行切过去；已装的作品可以按「快捷方式」在桌面建一个，效果和按「开始
   游戏」一样。装好后也可以直接双击游戏程序开始，各自找启动器装好的那个游戏。
3. 在「显示」「图形」「控制」「联网」页按需要调整（按「保存」才生效，每项旁的「?」有说明），回到「开始游戏」页开始。

**每作的设置分开**：设置按作品保存，改一作不影响别的作品。带金色「全部游戏」标签的项是七作共用的：系统语言、声音与数字输出、
显卡、CPU 核心与固定游戏时钟，以及联网用的主机、账号、DNS、UPnP 和语音设备。点标签可以看到完整的共用清单。想让这一作和
另一作一样，用页头的「复制自」把另一作这一页的设置复制过来：目标作品没有的项不复制，确认框里会列出来；复制后按「保存」才生效。

**从旧版搬过来**：以前用过单独发布的《忍者龙剑传》移植（3.x 及更早）或《死或生》移植（1.x），在「安装」页或「联网」页的
「从旧版文件夹迁移」里选旧文件夹：设定、存档、备份、联网主机都会搬过来，装好的游戏默认直接用旧文件夹里的，不用重装，旧文件夹
不会被改动。也可以在确认框里选「把游戏移到本文件夹」：好处是游戏和启动器在一起，旧文件夹可以整个删掉；代价是旧版启动器从此
找不到这些游戏。同一个盘瞬间搬完；另一个盘要复制（要有足够空间，DOA 每作约 4 GB），复制完校验通过才把原文件夹移进回收站，
不通过就删掉复制的、游戏留在原处。两边各有一台联网主机时由你选留哪台（默认留注册过的那台）；两台主机上的账号目前不会合并。缓存不复制，第一次进
各场景时会重新做一次。

「存档」页可以备份 / 还原存档、从别的文件夹导入存档；「关于」页有版本、源码与法律声明；「支持作者」页有作者的微信、支付宝
收款码，赞助全凭自愿。

显示模式有三种：窗口（`hayabusa.ini` 里 `fullscreen = 0`）、无边框（`fullscreen = 1`）与独占全屏（`fullscreen = 2`），
启动时的模式在启动器的「显示」页选择。游戏里按 **Alt+Enter** 依次切换：窗口 → 无边框 → 窗口 → 全屏 → 窗口 …，
无边框和全屏之间总隔着窗口；每次切换，画面右下角会提示当前模式和下一次会切到哪里。退出时记住最后的模式，
以及从窗口再按 Alt+Enter 会去哪种全屏（`fullscreen_kind`：1 无边框，2 全屏）。

配置较低的电脑可以把「显示」页的**全屏分辨率**选成「窗口大小」（`fullscreen_res = window`，默认 `screen`）：全屏与无边框时
画面按「窗口大小」输出（保持屏幕的比例，按窗口大小等比缩小），再线性放大铺满屏幕，每帧最后几道全屏处理要算的像素少了；
渲染分辨率选「跟随窗口」时，3D 画面本身也按这个尺寸画。显示器的分辨率不变：无边框由系统放大，独占全屏由显卡在交付前
放大。集成显卡实测（1920×1200 屏幕、渲染 3 倍、窗口 1280×720）：无边框平均帧时间 9.37 → 8.47 毫秒。

**显卡**：默认用独立显卡，没有独显时用集成显卡。程序第一次运行时，若 Windows 的图形设置里还没有它的偏好，就替它登记为
"高性能"；之后想换，在启动器的「图形」页，或 Windows 设置 > 系统 > 屏幕 > 显示卡（图形）里改，程序不会覆盖你的选择。日志里 `host: Direct3D 9
device ... on '显卡名'` 一行记着实际用的是哪张卡。

**图形设定**（启动器「图形」页，或 `hayabusa.ini`）：`shadow` 阴影贴图倍数（1 = Xbox 原版 128×128，默认 4 = 512×512，最高
16）；`vsync = 1` 垂直同步（只在独占全屏下起作用，防撕裂；窗口和无边框全屏本来不撕裂；实测几乎不影响速度；默认关）；`perfhud = 1` 在画面右上角显示 FPS、平均帧间隔与最大帧间隔、输入到 Present 延迟、GPU/CPU/RAM/磁盘的型号与总使用率、游戏自身使用率、最大执行绪和系统最忙核心；面板为固定大小，不随窗口缩放（默认关）；`aniso` 各向异性纹理过滤（1 = 关，2–16）；`above_normal = 1` 游戏窗口在前台时排在普通程序前面（启动器「优先于其他程序」，1.2.2；切到别的窗口即恢复；实测看不出收益，默认关，建议保持关闭）；`pass_scheduler = 1` 游戏的线程按 Xbox 内核的规则轮流运行，同一时刻只有一条（启动器开始游戏页「主机线程顺序」，实验性；要单核；实测每帧平均最多多约 0.3 ms、最慢 1% 最多多约 1.1 ms，速度不变；开发中的版本里忍者龙剑传 2004 开机有过 1 次一条线程等了 2 秒多，改进后 510 次没有再出现，原因没有找到；默认关，建议保持关闭；命令行 `--pass-scheduler` / `--no-pass-scheduler`）。命令行也可用 `--vsync`、`--perfhud`、`--aniso N`；命令行的值只用于
这一次，不会写回 `hayabusa.ini`。

**键盘与手柄**：游戏本身只认手柄；键盘的每个键直接按下手柄上的一个输入（默认按键各作不同，见各系列的说明），在启动器的「控制」页可改，也可把手柄按钮重新映射。`hayabusa.ini` 里是 `kb_<输入> = 键[,键]` 与
`padmap_<输入> = <输入>`。按住 Alt 时按键不会送进游戏。

**支持的手柄**：Xbox 手柄和其他 XInput 手柄由 Windows 的 XInput 读；其余手柄由内置的 SDL3（zlib 许可，静态编进
`hayabusa.dll`）读，不用装 DS4Windows 之类的工具（同时开着会多出一个虚拟手柄，一个手柄占两位玩家）：PS4 / PS5 手柄（USB 或蓝牙）、Switch Pro 手柄、Joy-Con（一对合成一个
手柄，也可只用一只横握）、DirectInput 手柄与 PS1 / PS2 手柄的 USB 转接器（转接器能否震动看转接器本身）。PS3 手柄要先装
驱动（如 DsHidMini）。按键按位置对应 Xbox 布局：最下面的键是 A、右边是 B、左边是 X、上面是 Y，所以 Switch 手柄上标着 B
的键是 A；PS 手柄的触摸板按下等于 Back。几个手柄可以同时插着：忍者龙剑传里都控制同一个角色，死或生和天诛 参里每个手柄一位玩家（见 [README-DOA.md](README-DOA.md)）。内置手柄库里没有的杂牌手柄用不了，启动器「控制」页会列出来并注明；有 X / D 模式开关的拨到 X（Xbox 模式）即可。只想用 XInput 时加 `--no-sdl-pads`。

**着色器缓存**：程序第一次遇到某个着色器时要现场编译，会卡一下；编译结果存在程序旁的 `cache\shaders\`（七作共用），下次启动时一次读进
内存，之后就不再卡。启动器「图形」页最下面的「清理着色器缓存」可以主动清空（确认后执行）；删掉这个文件夹没有坏处，只是会重新编译一遍。

**联网（Insignia，可选）**

移植版在存档文件夹（`savedata\`）里有一台自己的「主机」：`online_eeprom.bin` 是主机身份，`online_accounts.bin` 是它的网络
设置、主机账号和玩家账号。游戏联网只用这两个文件，不读 xemu 的。游戏自己的联网代码原样运行，和在真 Xbox 上登录一样。
拿到一台能联网的主机有两条路，都在启动器「联网」页做（「注册步骤」按钮里有同样的分步说明）：

**A. 以前在 xemu 里联网玩过：从 xemu 导入**（最省事）

1. 关掉 xemu。
2. 在「从 xemu 导入」卡里用「选择文件…」选 xemu 的 EEPROM（`eeprom.bin`）和硬盘镜像（`xbox_hdd.qcow2`）。两个文件只读，
   不会被修改。
3. 按「从 xemu 导入」。第一次会把 xemu 那台主机连同账号一起搬过来；以后再导入，只补进本机还没有的账号（本机已有 A、D，
   xemu 里有 A、B、C，导入后是 A、B、C、D）。别的主机上的账号也能导入，会改成用本机的钥匙加密。
   以前的版本里开过联网的玩家，第一次用 2.2.0 开联网时会自动导入一次。

**B. 没用过 xemu：在移植版里新建并注册一台主机**

要准备：

- Insignia 官网的注册程序 `Insignia-Setup.iso`。
- 微软的 Xbox 仪表板（升级到 Insignia 要求的 5960 版）。移植版从中读出 Xbox Live 仪表盘的文件，只读、不修改。这是微软的文件，
  移植版不能附带，下面三种来源任选一种：
  - 装过官方仪表板的 xemu 硬盘镜像 `xbox_hdd.qcow2`（不必注册过 Insignia）；
  - 从自己的 Xbox 导出的硬盘镜像（XboxHDM、FATXplorer 等工具做的）；
  - 用 FTP 从改机 Xbox 拷出的整个 C 盘文件夹：选择文件时选其中的 `xboxdash.xbe`，移植版会取出同一文件夹里的 `xodash`、
    `fonts` 和 `xboxdash.xbe`。

  注意：xemu 官网提供的预制硬盘镜像里没有微软仪表板（装的是一个简易的替代品），不能用。

1. 「本机主机」一行按「新建主机」：在存档文件夹里生成一台新主机（随机主机编号）。
2. 按「注册主机」，选 `Insignia-Setup.iso`。注册程序打开后选 Register Xbox，成功后选 Quit 退出。
3. 按「Xbox Live 仪表盘」（第一次会让你选上面的硬盘镜像或 `xboxdash.xbe`）。在仪表盘里进 NETWORK SETUP 做一次联网测试：通过后本机才有
   「主机账号」，才能登录。开着代理的 TUN 时这一步会失败，见下文「连不上时」。
4. 还在仪表盘里，选 NEW ACCOUNT 新建玩家代号（按 Insignia 官网的说明填写）。

**进游戏**：在这一作的「联网」页把「联网」选「开」，按「保存」。游戏里从哪里进联网菜单、能玩什么，各作不同，见各系列的
说明：忍者龙剑传是排行榜（[README-Ninja-Gaiden.md](README-Ninja-Gaiden.md)），死或生是 1、2 终极版的 DOA ONLINE
（[README-DOA.md](README-DOA.md)），天诛 参是标题菜单「XBOX LIVE」（见下文「天诛 参」）。联网主机、账号和 DNS 七作共用，在哪一作的「联网」页改都一样。

**账号文件的备份**：每次运行第一次改动 `online_accounts.bin` 之前，旧的一份先存为 `online_accounts.bak`；
`online_accounts.bin` 丢失或损坏时自动从它读回。备份时复制整个 `savedata` 文件夹即可。主机文件坏到读不回来时，「本机主机」
一行会出现「重建主机」：旧文件改名为 `.old` 留着，再新建一台，要重新注册。

**xemu 开着时**：从 xemu 导入的主机和 xemu 里的是同一台，xemu 开着时游戏不联网（同一台主机不能同时登录两次）；在移植版里
新建的主机不受影响。

**游戏里的更新失败**：游戏联网更新时下载到一半中断、装不上，或者每次开游戏都又要更新，先关掉游戏，删掉名为 `$t` 的文件夹
（游戏下载更新用的临时文件夹，不是存档），再开游戏重新更新。每个会更新的 Xbox 游戏都用它，它在 `Partition3`、`Partition4`、
`Partition5` 其中一个里（看之前运行过什么），哪个里有就删哪个：

| 游戏 | 在哪里找 `$t` |
|---|---|
| 忍者龙剑传 黑之章、忍者龙剑传（2004） | `savedata\Partition3` 到 `Partition5` |
| 死或生 1、2 终极版 | `savedata\cache_dou\Partition3` 到 `Partition5` |
| 天诛 参 | `savedata\cache_tenchu3\Partition3` 到 `Partition5` |

《忍者龙剑传》（2004）和死或生 1、2 终极版的更新也可以在启动器「安装」页安装。

**要不要开 InsigniaDNS.exe？** 默认不用。先分清两个名字很像的东西：

- **Insignia 公网 DNS**：Insignia 架在网上的 DNS 服务器（`46.101.64.175`），什么都不用装。
- **本地 InsigniaDNS.exe**：从 Insignia 下载、在你电脑上运行的小程序，在这台电脑的局域网地址上回答查询。

「联网」页的 DNS「查询方式」就是在这两个里选：

- **Insignia 公网 DNS**（默认，推荐）：游戏的所有 DNS 查询都由移植版转给它（地址可用 `online_dns = …` 改），不管 xemu 里
  怎么设定的，也不用开 InsigniaDNS.exe。只在移植版里生效，不改主机文件。
- **本地 InsigniaDNS.exe**：所有查询转给一台运行 InsigniaDNS.exe 的电脑，地址在「InsigniaDNS.exe 地址」里填。点「找本机」
  会找这台电脑上正在运行的 InsigniaDNS.exe 并填上它的地址。它只在局域网地址（`192.168.x.x`）上监听，填 `127.0.0.1` 不行。
  这个地址存在移植版的设置里，不看 xemu 里填的 DNS，所以换了电脑或网络只要在这里改。开着代理 TUN 时用这个（见下）。

「当前 DNS」一行显示游戏实际会用的 DNS：「自动 46.101.64.175（Insignia 公网 DNS）」或「手动 192.168.x.x（本地 InsigniaDNS.exe）」，随上面的选择变化。
xemu 主机设定里填的 DNS 不用，也不再显示：移植版会把游戏的每个 DNS 查询都改发到这里显示的地址。

**连不上时：**

- 先按「联网」页的「检查网络」。它会用当前的查询方式问一次 `AS.XBOXLIVE.COM`：
  - 答出地址：DNS 正常；
  - 答出 `198.18.x.x`：代理软件（Clash 等）的 TUN / fake-ip 模式截走了 DNS；
  - 没有回应：检查网络，或那台电脑上的 InsigniaDNS.exe。

  被 TUN 截走时，不想关 TUN 也行：**先关 TUN，启动 InsigniaDNS.exe，再开 TUN**，然后查询方式选「本地 InsigniaDNS.exe」。
  局域网地址（`192.168.x.x`）上的 InsigniaDNS.exe 不会被 TUN 截走。也可以直接关掉 TUN，用 Insignia 公网 DNS。
- 开着 TUN、用 Insignia 公网 DNS 时，「注册主机」照样会成功（它走 HTTPS，经过代理也能到），但仪表盘的联网测试过不了，
  建不出主机账号。所以启动器打开仪表盘前会先检查一次 DNS，被截走时不打开并提示；仪表盘关掉后还没有主机账号，也会提示。
- 游戏里也会在右下角提示连不上的原因：DNS 被截走、DNS 没有回应、xemu 正在运行、文件无效等。
- 游戏的「无法连接 / 修复玩家代号」框里，Ⓐ 打开 Xbox Live 仪表盘；还没有仪表盘的文件时（没按过启动器的「Xbox Live
  仪表盘」，也没选 xemu 硬盘镜像），Ⓐ 和 Ⓑ 一样是取消。
- 日志 `hayabusa.log` 里搜 `online:` 和 `[net]`，能看到身份是否读成功、DNS 问到了什么。

**联网是怎么做到的（通俗版）**

初代 Xbox 的官方联网服务 Xbox Live 早已关闭。Insignia 是玩家社区搭的替代服务器，专门扮成当年的 Xbox Live，让老游戏重新
能联网。移植版要连上它，办了四件事：

1. **联网功能用游戏原来的那一套。** 游戏里本来就有完整的联网代码（登录、排行榜、加密通信），移植版一行没重写，让它原样
   运行。对游戏来说，它就是在像当年一样连 Xbox Live。
2. **给它一块「假网卡」。** 真 Xbox 里有网卡，PC 上没有。移植版用软件模拟了一块 Xbox 网卡：游戏往网卡发的数据，移植版交给
   Windows 送上网；服务器的回信，再塞回这块网卡给游戏。就像游戏把信投进自家信箱，移植版当邮递员。
3. **带一台「已登记的主机」的身份。** Insignia 只认登记过的 Xbox。移植版在存档文件夹里放了一台自己的虚拟主机：身份证
   （主机编号和密钥）在 `online_eeprom.bin`，账号在 `online_accounts.bin`。这台主机可以从你在 xemu 里注册过的那台搬过来，
   也可以新建一台，再用 Insignia 自己的注册程序去登记。从 xemu 搬来的主机不能同时在 xemu 和移植版里登录，就像一张身份证
   不能同时在两处刷。
4. **换一本「电话簿」（DNS）。** 联网第一步是查「Xbox Live 的服务器在哪」，这叫 DNS，相当于查电话簿。普通电话簿里 Xbox Live
   的号码早停机了；Insignia 的电话簿把这些名字指到 Insignia 自己的服务器。不管游戏去查哪本，移植版都换成 Insignia 的：
   「Insignia 公网 DNS」查 Insignia 放在网上的那本；「本地 InsigniaDNS.exe」查你电脑上那个小程序手里的那本，给代理软件截走查询时用。

结果：游戏以为自己连上了当年的 Xbox Live，Insignia 以为来的是一台真 Xbox（你注册的那台），两边对上，就能登录、看排行榜。

一句话：游戏原封不动，移植版给它造了一块网卡，配了一台注册过的主机身份，再把查服务器地址的电话簿换成 Insignia 的。

细节与证据见 `project/docs/09_联网_Insignia.md`。

## 天诛 参

《天诛 参》（Tenchu: Return from Darkness，FromSoftware / Activision）还没有自己的说明，这里写它和另外两个系列不同的地方：

- **版本**：日版及其简体中文汉化版（1.3.2.1 起）、美版、欧版光盘。汉化版的存档和日版放在同一个位置（互相读取没有试过）。欧版按 Xbox 系统语言自己选英文（`UK.xbe`）或法文（`France.xbe`）。启动器认镜像里的
  `default.xbe`，装到 `game_tenchu3\`，程序是 `Tenchu Return from Darkness.exe`。
- **画面**：游戏只有 4:3，没有宽屏，启动器的画面比例只有 4:3；没有语音。
- **手柄与键盘**：双人合作、双人对战每人一个手柄或一套键盘按键：在菜单里按 A 选模式的是 1P，进入双人模式后另一位按 START 就是 2P。
  两个人可以共用一个键盘，也可以一人手柄一人键盘（一个手柄默认是 1P，「控制」页的「交换 1P / 2P」把它换成 2P）；每位玩家的手柄各有自己的按钮重映射。
  这一作走路用左摇杆，十字键换道具，默认按键：1P 和旧版本一样（W S A D 移动、T G F H 换道具、J K L I 是 X Y A B、O 和 Q 是左右扳机、B 是 Start），
  只有视角从方向键换到 Y M U P（上下左右），因为方向键给 2P 走路；
  2P 用方向键移动、Delete 和 Page Down 换道具、小键盘 1 2 3 5 是 X Y A B、4 6 是扳机、+ 是 Start，都可以改。
  旧版本里改过的按键和重映射会保留给 1P（重映射给每个手柄）。
- **联网**：美版作者测过，在标题菜单「XBOX LIVE」登录 Insignia、看排行榜都正常。日版、汉化版、欧版没测过。
- **还没测过**：没有从头玩到尾（美版的单人任务和双人模式进去玩过）；没用真手柄试过；存档写入没核对过；没有和 xemu 的截图、录音对照；预先做好的着色器
  （`seed\`）只录到第一关开场，之后第一次进新场景会卡一下。遇到问题请附上 `logs\tenchu3.log`。

细节与证据见 `project/docs/39_天诛3静态分析.md`、`project/docs/40_天诛3移植计划.md`。

## 在 Windows 和 Linux 上运行

### Windows

- **需要**：Windows 10 或 11（64 位；程序本身是 32 位），支持 Direct3D 9 的显卡（集成显卡也可以），以及你自己的游戏镜像。
  不需要另外安装任何运行库。
- **显卡**：第一次运行时，如果你没有为游戏程序设过 Windows 的“图形首选项”，程序会把它设为“高性能”，有独立显卡的笔记本就用独显。
  你自己设过的不会被改。
- **日志**：从启动器开始游戏时在 `logs\hayabusa.log`；直接双击游戏程序（`Ninja Gaiden Black.exe` / `Ninja Gaiden.exe`）时在它旁边的 `hayabusa.log`。
  反馈问题时请附上。
- **启动失败时**会弹出说明（2.2.36.3 起）：例如 Direct3D 无法启动时，写明失败在哪一步、错误码的含义、显卡和驱动版本，以及该怎么办，
  然后正常退出，不再直接崩溃。
- 少数杀毒软件会误报，见“已知问题”。

### Linux（Wine / Proton）

没有单独的 Linux 版，用 Wine 或 Proton 运行 Windows 版。

**实测情况**：

| 环境 | 情况 |
|---|---|
| 标准 Wine 10.0（WineHQ 官方包，Ubuntu 24.04；作者 2026-11-18 实测 2.2.36.2 / 2.2.36.3） | 开机、开场动画、标题、主菜单、从主菜单退出都正常，没有任何报错。用的是 Wine 自带的 Direct3D 转换（wined3d），在 WSL 里以软件渲染测试，所以没测速度 |
| Batocera v44（wine-proton；赛扬 1037U + GT730、AMD A8-7500；一位玩家，2.2.36.x 及之后所有版本，2026-11-30） | 玩家报告游戏完全正常：没有贴图错误，没有死机。用 `autorun.cmd` 写 `CMD="Ninja Gaiden Black.exe"` 可以直接进游戏（见下）。1037U 的 HD4000 集成显卡把 `hayabusa.ini` 里的 `window` 设成 `400x300`，可以跑到 55 fps 以上，基本可玩。更早 2.2.36.2 修了每次开机提示“可用区块不足”和启动器方块字；当时报告过部分 CG 画面不动，玩家确认现在已不再出现 |
| Steam Deck，Proton 11.0-2（玩家，1.1.x） | 跑通过，期间修了两处 Proton 与 Windows 的差异（1.1.3 开机报光盘脏污、1.1.4 警告画面后崩溃）；之后的版本还没有 Deck 上的报告 |

**Steam Deck**：

1. 切到桌面模式，解压压缩包。
2. Steam →「添加游戏」→「添加非 Steam 游戏」，选 `XBOX OG NINJA x DOA PC Launcher.exe`。
3. 右键这个游戏 →「属性」→「兼容性」，勾选「强制使用特定 Steam Play 兼容工具」，选 Proton（试过的是 11.0-2，也可以选 Experimental）。
4. 启动，在启动器里安装游戏或选好游戏路径，再开始游戏。之后在游戏模式里从库里直接启动。
5. Deck 的按键在 Proton 里就是一个 Xbox 手柄。屏幕是 16:10，可在启动器「画面比例」里选「宽屏（16:10 显示器）」。

**其他 Linux（Wine、Lutris、Bottles、Batocera 等）**：

1. 用 Wine 10 或更新的版本。**本程序是 32 位的，需要显卡的 32 位驱动**，例如：
   - Debian / Ubuntu：`sudo apt install libgl1-mesa-dri:i386 mesa-vulkan-drivers:i386`（NVIDIA 专有驱动另装它的 32 位库）
   - Arch：`lib32-mesa` 以及 `lib32-vulkan-radeon` / `lib32-vulkan-intel` / `lib32-nvidia-utils`

   缺少时游戏会弹出说明并退出（2.2.36.3 起），说明里写着失败原因和要装什么。
2. 运行启动器：`wine "XBOX OG NINJA x DOA PC Launcher.exe"`，安装游戏、调整设置后开始游戏；也可以直接运行 `wine "Ninja Gaiden Black.exe"`（黑之章）或 `wine "Ninja Gaiden.exe"`（2004）。
   有 Steam 的话，也可以按上面 Steam Deck 的第 2–4 步用 Proton。
3. Batocera：把整个文件夹放进 `roms/windows`，文件夹名以 `.pc` 结尾，在里面放一个 `autorun.cmd`，写一行
   `CMD="Ninja Gaiden Black.exe"`，就会直接进游戏（先在启动器里装好游戏、调好设置）。玩家实测 wine-proton 可用。
   老电脑（如赛扬 1037U 的 HD4000 集成显卡）可以在 `hayabusa.ini` 里把 `window` 设成 `400x300` 这样的小尺寸，玩家实测 55 fps 以上。
   Batocera 等整合系统也可以换用不同的 Wine 运行器，或切换 DXVK 开关试试。DXVK 把 Direct3D 9 转成 Vulkan，通常比 Wine 自带的
   转换快（作者没有对比测过）；不用 Batocera 时可以 `winetricks dxvk`。

**Linux 下要知道的几件事**：

- **启动器和报错框的中文**：Wine 里通常没有中文字体。2.2.36.2 起启动器找不到中文字体时改用英文显示、不画图标；2.2.36.3 起报错框也只显示英文。
  想看中文，把任意一个中文字体（如 Windows 的 `msyh.ttc`、`NotoSansCJK-Regular.ttc` 或文泉驿）复制到 Wine 前缀的
  `drive_c/windows/Fonts` 里即可。游戏里的中文来自游戏自己的字库，不受影响。
- **剩余空间**：有的文件系统不向 Wine 报告剩余空间（回答 0）。2.2.36.2 起遇到这种情况，程序实际写入 1 MB 来判断盘满没满，
  不再误报“可用区块不足”。
- **加载角色时崩溃**：多半是缓存被写坏了（例如旧版卡死时被强制关闭或断电）。删除 `savedata` 下 `Partition4`、`Partition5` 里的内容即可
  （只是缓存，游戏会重建；**不要动 `Partition1`，那是存档**）。删除后第一次启动会重建缓存，开场动画可能花屏一次，之后正常。
- **着色器**：游戏运行时用 Wine / Proton 自带的 `d3dcompiler_47` 编译着色器，如果画面缺东西，可以试 `winetricks d3dcompiler_47`。
- 联网（Insignia）在 Wine 下没有验证过。
- 遇到问题请把日志（见上面 Windows 一节）发到 issue。

## 构建

本项目用 Visual Studio 2017（x86 C++ 工具）与 CMake 构建，产出 32 位程序：

```
cmake -S loader -B build -G "Visual Studio 15 2017" -A Win32
cmake --build build --config RelWithDebInfo
```

得到 `build\RelWithDebInfo\` 下的七个游戏程序、启动器与 `hayabusa.dll`。`loader/CMakePresets.json` 里另有上游的 Visual Studio
2022 / 2026 预设。

**SDL3**：配置时 CMake 会下载 SDL3 3.4.18 的源码包（校验 SHA256）并与程序一起编译；已有解压好的源码时用
`-DNGB_SDL3_DIR=<路径>`，不再下载。

**图标**：忍者龙剑传的两个程序默认带 `launcher/art/icon.ico`（龙剑），死或生的四个带 `launcher_doa/art/icon.ico`，天诛 参带 `launcher_tenchu/art/icon.ico`，启动器带 `launcher/art/launcher.ico`（见"法律声明"；
前一个和启动器的由 `tools/make_icons.py` 画）。要换别的图标或不要图标，配置时用
`-DPORT_ICON=<.ico 路径>` / `-DDOA_ICON=<.ico 路径>` / `-DTENCHU_ICON=<.ico 路径>` / `-DLAUNCHER_ICON=<.ico 路径>`，或设为空。

**发布包**：运行 `tools\make_release.ps1 -Bin <构建目录>\RelWithDebInfo -GameFolder <忍者龙剑传的游戏> -DoaGameFolder <死或生的游戏>`，得到
`dist\xbox-og-ninja-x-doa-pc-launcher-<版本>-win32.zip`（启动器、七个游戏程序、`hayabusa.dll`、`seed\`、三组中英文 README、LICENSE）与符号包。
打包前脚本会检查每份 seed、版本号、图标、Windows Defender 扫描，并跑忍者龙剑传、死或生两个系列的全部检查（天诛 参有开机检查和设备重建检查）。

## 诊断工具

用 `--press-file <文件>` 启动后，往这个文本文件里追加一行命令，游戏会即时执行：

| 命令 | 作用 |
|---|---|
| `shot:名字` | 截下一整帧，存为 `名字.png` |
| `trace` / `trace:N` | 记录下一帧（或之后 N 帧）的每个绘制：状态、贴图、顶点、调用者、顶点程序读到的常数，并转储渲染目标 |
| `cfg:pixwatch:X,Y` | 在追踪帧里逐个绘制回读屏幕上的一点，记下改动它的绘制 |
| `cfg:pixwatchrt:地址` | 同上，但盯某张渲染贴图（按数据地址） |
| `cfg:skipcaller:地址` | 跳过调用栈里含该返回地址的绘制，用来找是谁画了某个东西 |
| `cfg:<开关>:0` / `:1` | 即时关闭 / 打开各项修正，对照原样，例如 `rhwedge`、`edgemirror`、`vsdivide`、`rhwoffset` |

启动参数 `--debug-frame N` 可以直接指定要追踪的帧。

性能与卡顿排查用的启动参数：

| 参数 | 作用 |
|---|---|
| `--hitch-detail` | 超过 50 ms 的帧在日志里写明时间花在哪：绘制调用、缓冲锁、贴图创建 / 解码 / 上传、着色器编译、各线程 CPU、GPU 时间 |
| `--perf-at S:D` | 从第 S 秒起录 D 秒性能，写到 `perf\`（含超过 20 ms 的帧里游戏代码的采样）；要录满才写报告 |
| `--vsh-record 文件` | 记录用到的游戏顶点程序，供 `tools/make_vsh_seed.py` 做种子 |
| `--trace` | 记录每一次内核调用（日志很大） |
| `--log-vsh` | 写出每个顶点程序的反汇编 |
| `--compile-budget MS` | 编译预算（默认关，见上文「流畅度」） |
| `--set 键=值` | 从命令行给任何一项 `hayabusa.ini` 设置（后台测试模式不读 `hayabusa.ini`） |
| `--compile-port-shaders` | 启动时把移植层所有着色器版本编进缓存，用来做种子 |
| `--no-draw-warm` / `--no-tex-pool` / `--no-cpu-tex` / `--ring-discard` | 关掉对应的流畅度改动，对照用 |
| `--no-creator-first` | 新建的游戏线程立刻开始跑，不等创建者第一次等待（1.1.0 的做法；默认按原机：创建者先跑到等待为止），对照用 |
| `--no-file-attr-mask`（运行中 `cfg:fileattrmask:0/1`） | 打开文件时把游戏给的属性原样交给 Windows（默认去掉 Windows 不认、原机内核不检查的位：DOAX 打开主机音轨库 ST.DB 用 0xC，原样会被拒），对照用 |
| `--close-at-once` | 关窗口立刻结束游戏，存档写到一半也不等（1.2.6 的做法；默认等存档文件 0.5 秒没有改动，最多 3 秒，再关一次则立刻结束），对照用 |
| `--pass-game-levels` / `--pass-dispatch-held` | 配合 `--pass-scheduler`：线程保留不开它时的优先级与 CPU / IRQL 2 上等待的线程继续拿着 IRQL 锁，都是改之前的做法，对照用 |
| `--pass-check` / `--pass-trace` | 配合 `--pass-scheduler`：记录没轮到却在运行的线程、拿着轮次时的宿主代码 / 切换、等待、换 CPU 的次数与耗时，诊断用 |
| `--music-convert-at S` | 自选音乐文件夹里缓存没有的歌，等游戏出第一帧 S 秒后才查编码器、读取、转换（默认 10；0 = 立刻，旧做法：200 首未转换时 DOAX 集显第一帧 0.76 → 0.86 s），对照用 |
| `--thread-resume-first` | 新建的游戏线程在写日志之前就恢复（1.1.0 之前的做法），优先于上一项和默认做法，对照用 |
| `--thread-yield-after-create` | 测试用：创建者放行新线程后立刻让出时间片，把天诛3 开机那个崩溃的窗口放大到必现 |
| `--no-device-hold` | 绑定的贴图、调色板、顶点流、索引、渲染目标不算作设备持有（改前的做法，贴图也写回原来的位置），对照用 |
| `--cpu-tex-verify` | 水波纹贴图每次仍由游戏计算，并与缓存逐字节比对 |
| `--ffp-vs` / `--ffp-vs-check N` | 用生成的顶点着色器代替 D3D9 固定管线（默认关）/ 两种画法逐像素比较 |

## 目录

| 位置 | 内容 |
|---|---|
| `loader/` | 加载器源码：`kernel/` 内核 HLE；`d3d/` Direct3D 8 → 9，NV2A 顶点程序与寄存器合成器译为 HLSL；`audio/` DirectSound 混音；`input/` 输入；`ngb/` 忍龙专用的地址表与补丁 |
| `project/docs/` | 过程文档：输入清单、工具链、静态分析、加载器与内核、图形、音频输入存档、功能验证矩阵、证据盘点 |
| `project/tools/` | 分析与比对脚本：XBE 普查、函数表、图像比对、xemu 存档导出等 |
| `launcher/` | 启动器（开发中，见 `project/docs/08_PC启动器计划.md`）：从镜像安装、选择游戏安装路径、启动游戏；`art/` 为界面背景图 |
| `notes/` | 上游对《黑煞》（BLACK）的分析结果 |

反编译与反汇编输出、游戏文件、测试运行目录都只留在本地，不进仓库。

## 原理

游戏程序（`Ninja Gaiden Black.exe` / `Ninja Gaiden.exe`，同一份源码编两次）是一个链接在 XBE 基址的小程序，抢在 Windows 往这段地址放别的东西之前占住它。`hayabusa.dll` 把
`default.xbe` 映射进这段地址，提供游戏导入的 Xbox 内核函数，并在 Xbox 库（Direct3D 8、DirectSound、XAPI）的入口
打补丁，转到 PC 上的实现。

游戏程序开启了数据执行保护（DEP）：原版代码只在 `hayabusa.dll` 自己标为可执行的内存里运行（XBE 映射区、连续内存、
跳板页），其余内存不可执行。

忍龙主程序是 LTCG 构建（寄存器传参、函数内联），库函数地址表是逐个核对的；附带程序是普通 D3D8，地址表由
XbSymbolDatabase 的识别结果生成。每一条模拟规则都要有依据：原版程序、xemu / 文档、硬件规格或实测对照。依据记在
`project/docs/07_证据盘点.md`。

## 法律声明

本项目与 Koei Tecmo、Team NINJA、FromSoftware、Activision 及 Microsoft 无关，也未获其认可。Ninja Gaiden 和 Dead or Alive 是
Koei Tecmo 的商标，Tenchu（天诛）是 FromSoftware 的商标，Xbox 是 Microsoft 的商标。仓库和发布包都不含游戏代码或数据，也不含 Microsoft Xbox 开发包的代码。请使用自己合法取得的游戏。

例外是 `launcher/art/` 里的图和程序图标：
- 启动器的背景图：忍者龙剑传的取自作者自己的网站，其中隼龙的主视觉版权属于 Koei Tecmo；死或生的是在本移植里运行游戏时截的图，
  版权属于 Koei Tecmo；天诛 参的是在本移植里运行美版时截的标题画面，版权属于其权利人。
- 程序图标：忍者龙剑传的是游戏里龙剑的贴图，放在作者画的底板上（`tools/make_icons.py`）；死或生的是作者画的「DOA」字样
  （`tools/make_doa_icon.ps1`）；天诛 参的是同一块底板、靛蓝斜条上作者画的「天诛」字样（同一脚本）；启动器的是作者画的「隼」字和
  交叉的两条斜条（`tools/make_icons.py`）。后三个不含游戏美术。
- 作者本人的两张收款码。

它们都只用于这个非商业粉丝移植的界面和说明，出处见 `launcher/art/SOURCES.md`。各系列说明里的截图出处见
`docs/screenshots/`。

本项目是自由软件，以 GNU 通用公共许可证第 2 版或（由你选择）任何更新的版本发布，见 `LICENSE`。

## 致谢

- [black-pc](https://github.com/Spark198rus/black-pc)（Spark198rus）：本项目所基于的加载器，原本是《黑煞》（BLACK，
  2006 年的射击游戏，并非《忍者龙剑传 黑之章》）的原生移植。
- [ngbrecomp](https://github.com/gamboozino/ngbrecomp)（GPL-2.0）：忍龙主程序的 D3D 符号表；另有下面这些做法参照了它
  （都按本项目自己的结构重新实现，没有复制代码；参照的是它当时最新的版本）：
  - 着色器种子随包发布（`packaging/d3d-seed.bin`、`docs/renderer.md`），2.2.31。
  - 游戏顶点程序只发它在 `default.xbe` 里的位置、启动时从玩家的镜像读出（`d3d-seed.bin` 的同一做法），2.2.31。
  - 冷启动时套用存档里的音量（0.9.54 #182，`src/sound_boot.c`），2.2.31。
  - 编译预算：超出预算的着色器放到后台编译、已缓存的总是当场建好（0.9.68 #94、#21），2.2.31 作为默认关闭的选项。
  - 画完立即呈现、不等节拍（0.9.70 `docs/TECHNICAL.md`「Presentation」），2.2.33 的低延迟呈现；它的固定时间呈现（pace_target）
    也试过，在本项目的 D3D9 独占全屏下会多出迟到帧，没有采用。
  - ngbrecomp 也发布绘制状态的预热表（`packaging/shader-seed/states.bin`）；本项目的绘制状态回放是在 D3D9 驱动上
    逐项实测出来的（光源形状、矩阵的 0/1 结构等），格式和做法不同。
  - 更早的版本：HUD 判断游戏中（`src/hud.c`，2.2.27）、第 2 章水面 LOD 偏移 NaN 取 -16（#16，2.2.18）、
    负载计（#50、#96）。
- [xemu](https://xemu.app) 与 [Cxbx-Reloaded](https://github.com/Cxbx-Reloaded/Cxbx-Reloaded)：Xbox 内核与 NV2A
  行为的参考（未复制代码）。
- [genma-pc](https://github.com/w1284603830/genma-pc)：同类的 Xbox 原生移植，CLIPPLANE 等行为的参照。
- [XbSymbolDatabase](https://github.com/Cxbx-Reloaded/XbSymbolDatabase)：识别游戏里的 Xbox 库函数。
- [SDL3](https://libsdl.org)（zlib 许可，静态编进 `hayabusa.dll`）：读 XInput 以外的手柄与它们的震动。

开发：哈雅布撒（b 站），与 Claude Code 合作。
