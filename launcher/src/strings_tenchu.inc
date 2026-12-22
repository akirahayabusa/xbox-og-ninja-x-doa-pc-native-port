// Tenchu 3's wording of texts Ninja Gaiden's launcher words otherwise: X(name, Simplified Chinese, English), the name
// one of strings.inc. S() gives these while Tenchu 3 is shown (strings.cpp). Only what the port has shown is claimed
// (project/docs/40); what is not tested yet is said to be so. Texts with nothing of a game's own are Dead or Alive's
// words (strings_doa.inc), where Ninja Gaiden's quote its own measurements.

X(HelpInstalled,
  L"这里是游戏所在的文件夹：从镜像安装时装到这里，开始游戏时也从这里启动。\n\n"
  L"点「更改…」选一个文件夹：如果里面已经有解包好的游戏，就直接使用，不需要重新安装；如果是空文件夹，就可以从上方的镜像安装到这里。「默认路径」会改回启动器旁边的 game_tenchu3 文件夹。\n\n"
  L"核对会计算游戏程序的 SHA-256（欧版还有英文版 UK.xbe 和法文版 France.xbe）：金色的「已核对」表示是支持的版本（日版、美版、欧版光盘）；红色表示缺少文件或是别的版本，游戏可能无法启动。\n\n"
  L"存档不在游戏文件夹里，更换路径不会影响存档。",
  L"This is the game's folder: an install from an image goes here, and the game starts from here.\n\n"
  L"Choose a folder with \"Change\": if the game is already extracted there it is used as it is; if the folder is empty, "
  L"install into it from an image above. \"Default\" goes back to the game_tenchu3 folder next to the launcher.\n\n"
  L"The check computes the programs’ SHA-256 (on the European disc also UK.xbe and France.xbe, its English and French "
  L"games): a gold \"Checked\" line means a supported build (the Japanese, US or European disc); red means a file is "
  L"missing or another build, and the game may not start.\n\n"
  L"Saved games are not kept in the game folder, so changing it does not touch them.")
X(AboutTitle, L"天诛 参 · PC 原生移植", L"Tenchu: Return from Darkness · native PC port")
X(AboutDesc,
  L"《天诛 参》（初代 Xbox）的非官方 Windows 原生移植，和忍者龙剑传、死或生在同一个启动器里，在左上角切换。支持日版《天誅 参 ～回帰ノ章～》、美版和欧版（英文 / 法文）光盘镜像。"
  L"美版的单人任务和双人模式都进去玩过，Insignia 登录和排行榜正常；日版和欧版英文版只试到第一关，法文版只试过启动；存档写入还没有核对过。需要你自己合法取得的游戏镜像。",
  L"An unofficial native Windows port of Tenchu: Return from Darkness for the original Xbox, in one launcher with Ninja "
  L"Gaiden and Dead or Alive; switch at the top left. The Japanese (Kaiki no Shou), US and European (English / French) "
  L"disc images. The US disc’s missions and two-player modes have been played, and Insignia and its leaderboards work there; the Japanese and English European games are tested up to the first level, the French one only to its start; writing saves is not checked yet. Your own legally obtained game image is required.")
X(LegalText,
  L"本项目与 FromSoftware、K2、Activision 及 Microsoft 无关，也未获其认可。天诛（Tenchu）是其权利人的商标，Xbox 是 Microsoft 的商标。"
  L"本程序不含游戏代码或数据，也不含 Microsoft Xbox 开发包的代码。请使用自己合法取得的游戏。\n\n"
  L"例外是启动器的背景图：游戏的标题画面，版权属于其权利人（FromSoftware、K2、Activision），仅作为本非商业粉丝移植的界面使用。",
  L"This project is not affiliated with or endorsed by FromSoftware, K2, Activision or Microsoft. Tenchu is a trademark "
  L"of its owner; Xbox is a trademark of Microsoft. This program contains no game code or data and no code from the "
  L"Microsoft Xbox Development Kit. Please use your own legally obtained copy of the game.\n\n"
  L"The exception is the launcher’s background art, the game’s title screen, which belongs to its rights holders "
  L"(FromSoftware, K2, Activision) and is used only as the interface of this non-commercial fan port.")
X(HelpConsole,
  L"系统语言：初代 Xbox 主机设置里的 Language。欧版光盘启动时按它选择程序：法语启动法文版，英语启动英文版（其他语言会选哪一个还没测）。日版和美版是否读它还没测。\n\n"
  L"声音：主机的模拟音频输出。单声道把所有声音混成一路；立体声为默认；杜比环绕（Dolby Surround）把后方声道编码进两路立体声，接支持 Pro Logic 的功放可以解出后置。\n\n"
  L"数字输出：打开 Dolby Digital / DTS 后，游戏按 5.1 声道混音，移植版以 5.1 输出；音箱不足 6 声道时由 Windows 自动往下混。电脑只有一路输出，所以数字输出开启时「声音」一项不起作用。\n\n"
  L"这些设置对所有游戏生效，下次开始游戏时生效。",
  L"Console language: the Language in the original Xbox's settings. The European disc chooses its program by it at "
  L"start: French starts the French game, English the English one (which another language starts is not tested). "
  L"Whether the Japanese and US discs read it is not tested.\n\n"
  L"Sound: the console's analog output. Mono mixes everything into one channel; stereo is the default; Dolby Surround "
  L"matrixes the rear channels into the two (a Pro Logic receiver takes them back out).\n\n"
  L"Digital output: with Dolby Digital or DTS on, games mix for 5.1 and the port sends 5.1 out; Windows folds it for "
  L"fewer speakers. The PC has one output, so with the digital output on, Sound has no effect.\n\n"
  L"These apply to every game and take effect the next time a game starts.")
X(HelpShadowQuality,
  L"我们玩过的地方（美版的几个任务和双人模式）影子都不是用阴影贴图画的，所以这一项在这一作里很可能看不出作用。\n\n阴影贴图的大小：低 = Xbox 原版大小，影子边缘较粗；中（默认）为 4 倍，高、极高再细一些。\n\n性能：影响很小（在忍者龙剑传上实测，差别在测量误差之内）。",
  L"In what we played (some missions and the two-player modes of the US disc) no shadow was drawn with a shadow map, so this setting probably shows no difference here.\n\nThe shadow map’s size. Low is the Xbox’s size, with coarser edges; "
  L"Medium (the default) is 4 times it, High and Ultra finer still.\n\nPerformance: very little (measured on Ninja Gaiden: "
  L"within the measurement’s noise).")
X(HelpCompileBudget,
  L"实验性功能，默认关闭。\n\n游戏第一次用到某个着色器时要先编译，每个 2–40 ms。发布包附带的资料已经包含从开机到第一关开场，这些地方不会现编；其他地方（后面的关卡、双人模式等）第一次进去时可能卡一下。\n\n打开后，每帧当场编译最多用 4 ms，超出的放到后台线程编译，编好之前用到它的东西先不画：卡顿变短，代价是可能有几帧缺东西。\n\n"
  L"已经编过一次的着色器会记进缓存，以后不再受影响。",
  L"Experimental, off by default.\n\nA shader is compiled the first time the game uses it, 2–40 ms each. The package "
  L"holds what was made ahead from the start to the first mission’s opening, which is not compiled then; any other place "
  L"(later missions, two player mode) may stutter the first time.\n\nOn: at most 4 ms a frame "
  L"compiled at once, the rest on background threads, and what needs them is not drawn until they are ready: shorter "
  L"stutters, at the price of a few frames with things missing.\n\nA shader compiled once is kept in the cache and never "
  L"affects later play.")
X(SponsorText,
  L"天诛 参是接到这个启动器里的第三个系列。和前两个一样，它是从拆解原版程序做起，一处一处接到 PC 上的：画面、声音、过场、双人操作、排行榜。\n\n"
  L"它是免费的，以后也一直免费，赞不赞助都不影响你玩到的任何内容。如果觉得值一杯奶茶，扫下面任意一个码就好（微信、支付宝）。转账时请备注姓名或昵称，好让我知道这份心意来自谁。\n\n"
  L"不方便也完全没关系：玩得开心，遇到问题告诉我，一样是在帮它变得更好。",
  L"Tenchu 3 is the third series in this launcher. Like the other two it was built up from the original program piece "
  L"by piece: graphics, sound, cutscenes, two players, the leaderboards.\n\n"
  L"It is free and will stay free; nothing in it depends on a donation. If it feels worth a milk tea, either code below "
  L"works (WeChat Pay, Alipay). Please put your name or nickname in the note, so I know who it came from.\n\n"
  L"If not, that is perfectly fine: enjoy the game, and tell me about anything that goes wrong. That helps just as much.")

X(HelpAntiAlias,
  L"让物体边缘的锯齿变平滑。\n"
  L"\n"
  L"FXAA（默认）：画面缩放到窗口之后按窗口大小做的一道柔化，几乎不耗性能。渲染画面达到窗口的 2 倍以上时，缩小本身就是超采样，FXAA 不再额外处理。\n"
  L"\n"
  L"MSAA 2×/4×/8×：多重采样，3D 画面的边缘在绘制时就每像素取多个采样，比 FXAA 清晰，不糊贴图。和低渲染倍数（1×–2×）搭配效果最好；3× 以上的渲染本身已经超采样，再开 MSAA 差别很小、"
  L"代价却随倍数变大，集成显卡上可能掉帧。",
  L"Smooths jagged edges.\n"
  L"\n"
  L"FXAA (the default): a filter at the window’s size after the picture is scaled to it, almost free. When "
  L"the 3D picture is at least twice the window’s size, the scaling down is supersampling by itself and FXAA "
  L"is not applied.\n"
  L"\n"
  L"MSAA 2×/4×/8×: multisampling: edges are drawn with several samples a pixel, sharper than FXAA and without "
  L"blurring textures. It suits a low render scale (1×–2×) best; from 3× the rendering is already supersampled,"
  L" so MSAA adds little, costs more the higher it goes, and may drop frames on an integrated GPU.")
X(HelpVSync,
  L"只在「独占全屏」下起作用：等显示器刷新时才换画面，防止画面横向撕裂。窗口和无边框全屏的画面由 Windows 桌面合成显示，本来就不会撕裂，这时这一项不起作用。\n"
  L"\n"
  L"关闭时延迟最低，仍会撕裂；在 60 Hz 一类的屏幕上，撕裂线被放在刷新的间隙或画面最上、最下的边缘，画面中间基本看不到。「全屏时用 60 Hz」在独占全屏下、「低延迟呈现」都要打开这一项才起作用。\n"
  L"\n"
  L"性能：几乎没有代价。",
  L"Works only in exclusive fullscreen: the picture changes only when the display refreshes, so it never "
  L"tears horizontally. In a window or borderless fullscreen Windows' desktop compositor shows the picture "
  L"and it never tears anyway; this setting does nothing there.\n"
  L"\n"
  L"Off gives the least lag and still tears; on a 60 Hz-class screen the tear is put between refreshes or "
  L"at the very top or bottom of the picture, hardly ever in the middle. \"60 Hz in fullscreen\" in exclusive "
  L"fullscreen, and \"Low-latency present\", work only with this on.\n"
  L"\n"
  L"Performance: almost no cost.")
X(HelpSeamFill,
  L"把模型拼接处在高渲染倍数下露出的细小裂缝补起来（由周围的颜色填上）。默认关闭；只有看到明显的接缝时才开（MSAA 开启时无效）。渲染画面达到窗口的 3 倍以上时，裂缝缩小后会被平均掉，这一项自动不做。\n\n性能：影响很小。",
  L"Fills the hairline cracks that open between model pieces at high render scales (with the colours around them). Off by default; switch it on only if you see seams (no effect with MSAA). From 3 frame pixels a screen pixel up the cracks average away and it does nothing.\n\nPerformance: very little.")
X(CpuNote,
  L"单核最接近 Xbox，也最稳定。自动分配让游戏线程分到多个性能核上，可能出现原版没有的问题，在天诛上快慢还没有比较过；遇到异常请改回单核。下次启动游戏时生效。",
  L"One core is closest to the Xbox and the most stable. Automatic spreads the game\u2019s threads over the performance cores and may bring problems the console never had; for Tenchu its speed is not compared yet. If anything goes wrong, switch back. Applies from the next start.")
X(HelpSavesCard,
  L"游戏把存档写在模拟的 Xbox 硬盘里：位置下的 Partition1\\UDATA 与 TDATA。天诛 参的日版是 46530005，美版是 41560026，欧版是 41560036（光盘各自的标题号）。存档的实际写入还没有在游玩中测过。\n"
  L"\n"
  L"所有游戏共用这一个位置。cache_ 开头的文件夹是游戏的缓存，各作分开，删掉后下次启动会重新生成。\n"
  L"\n"
  L"存档是标准 Xbox 格式；复制整个 savedata 文件夹就是完整备份。位置在 launcher.ini 的 hdd 里设定，默认是启动器旁的 savedata 文件夹。",
  L"The game writes its saves to the emulated Xbox hard disk: Partition1\\UDATA and TDATA under the location. Tenchu 3's "
  L"Japanese disc uses 46530005, the US disc 41560026, the European disc 41560036 (each disc's title id). Writing saves "
  L"is not tested in real play yet.\n"
  L"\n"
  L"Every game shares this one location. The folders starting with cache_ are the games\u2019 caches, one for each; "
  L"deleted, they are made again at the next start.\n"
  L"\n"
  L"The saves are in the standard Xbox format; a copy of the whole savedata folder is a full backup. The location is "
  L"launcher.ini\u2019s hdd, by default the savedata folder beside the launcher.")
X(LoginHow,
  L"进游戏后：标题菜单「XBOX LIVE」→ 选自己的玩家代号，登录和排行榜都在游戏里。还没有账号：看「注册步骤」，在 xemu 里或直接在移植版里注册。",
  L"In the game: the title menu\u2019s XBOX LIVE \u2192 your gamertag; signing in and the leaderboards are there. No account yet: see How to register (in xemu, or right here in the port).")
X(HelpOnline,
  L"用你自己的 Insignia 账号在游戏标题菜单的「XBOX LIVE」里登录、查看排行榜。游戏用的是存档目录里的主机身份（online_eeprom.bin）和账号（online_accounts.bin），有两种来源：在本页「新建主机」再「注册主机」；或点「从 xemu 导入」，复制你在 xemu 里注册好的那台主机和它的账号（xemu 的文件只读，不会被修改，也不会上传到别处）。\n\n"
  L"存档目录里的 online_eeprom.bin 就是你的主机身份：不要把它发给别人。\n\n"
  L"默认关闭；关闭时游戏看到的是一台没插网线的主机，选「XBOX LIVE」会提示没有账号，按 B 返回。用的是从 xemu 导入的主机时，xemu 在运行就不会开联网，因为同一台主机不能同时登录两次。\n\n"
  L"实测：美版登录和排行榜正常；日版、欧版的联网还没有测过。\n\n" UPDATE_FAILED_ZH,
  L"Sign in with your own Insignia account in XBOX LIVE on the game\u2019s title menu and see the leaderboards. The game uses the console identity (online_eeprom.bin) and accounts (online_accounts.bin) in the save folder, from either of two places: New console, then Register, on this page; or Import, which copies the console you registered in xemu and its accounts (xemu\u2019s files are only read, never changed or sent anywhere).\n\n"
  L"online_eeprom.bin in the save folder is your console\u2019s identity: do not give it to anyone.\n\n"
  L"Off by default; off, the game sees a console with no network cable: XBOX LIVE says there is no account, and B goes back. With a console imported from xemu, the port stays offline while xemu runs, since one console cannot sign in twice.\n\n"
  L"Tested: signing in and the leaderboards on the US disc; the Japanese and European discs\u2019 online play is not tested yet.\n\n" UPDATE_FAILED_EN)
// The Controls page: two keyboard players and a remapping for each pad, as Dead or Alive's (GameHooks::two_boards)
X(ResetControls,
  L"把「控制」页恢复为默认：两位玩家的键盘用默认键位，手柄按钮不重映射，每个手柄一位玩家。\n"
  L"\n"
  L"按「保存」后才会生效；其他页的设定不受影响。",
  L"Back to the Controls page's defaults: both players' default keys, no remapped controller buttons, a player "
  L"for each controller.\n"
  L"\n"
  L"It takes effect once saved; the other pages keep their settings.")
X(HelpKeyboard,
  L"两位玩家可以同时用一个键盘，各有自己的键位，始终都有效。每个按键会直接按下手柄上对应的输入，每个输入可以设两个键；同一个键只能给一位玩家的一个输入。\n"
  L"\n"
  L"这一作走路用左摇杆，十字键是换道具，所以默认键位和死或生不同：玩家 1 用 WASD 移动，T G F H 换道具，Y M U P 是右摇杆（上下左右），J K L I 是 X Y A B，O 是左扳机，Q 是右扳机，B 是 Start；玩家 2 用方向键移动，Delete 和 Page Down 换道具，小键盘 1 2 3 5 是 X Y A B，4 6 是扳机，9 0 / * 是右摇杆，+ 是 Start。"
  L"没有小键盘时，玩家 2 还可以用 , . / ; 和 [ ]，' 是 Start。用小键盘要打开 NumLock。\n"
  L"\n"
  L"键盘与手柄可以同时使用；只有游戏窗口在最前面时按键才有效。普通键盘同时按下很多键时可能漏键，这是键盘本身的限制。",
  L"Two players can share one keyboard, each with keys of their own, both always active. A key presses the "
  L"controller's input directly, two keys an input at most; one key belongs to one input of one player.\n"
  L"\n"
  L"Defaults: this game walks with the left stick and changes items with the D-pad, so they differ from Dead or Alive\u2019s: player 1 moves with WASD, T G F H are the D-pad (items), Y M U P the right stick (up, down, left, right), J K L I are X Y A B, O the left trigger, Q the right, B is Start; player 2 moves "
  L"with the arrows, Delete and Page Down change the item, number pad 1 2 3 5 are X Y A B, 4 6 the triggers, 9 0 / * the right stick, + is Start. Without a number pad player "
  L"2 also has , . / ; and [ ], with ' as Start. The number pad needs NumLock on.\n"
  L"\n"
  L"Keyboard and controllers work together; keys count only while the game window is in front. Ordinary keyboards "
  L"miss keys when many are held at once.")
X(HelpPad,
  L"四位玩家的手柄各有一份设置：谁是几 P，看下面「手柄分配」的列表。\n\n指定游戏里的每个按钮由手柄上的哪个按钮来按，例如把防御移到 LB/RB 习惯的位置。要交换两个按钮（如 A 与 B），两行都要改：A 行选 B，B 行选 A；只改一行时，那个手柄按钮会同时按下两个游戏按钮。改动只对这个游戏有效，不影响 Windows 和其他游戏。\n\n"
  L"Xbox 手柄的黑键 / 白键对应 PC 手柄的 RB / LB（肩键）。\n\n"
  L"支持的手柄：Xbox 与其他 XInput 手柄；PS3 / PS4 / PS5 手柄（PS3 需装驱动）、Switch Pro 手柄、Joy-Con（一对或单只）、"
  L"DirectInput 手柄与老手柄的 USB 转接器。按键按位置对应 Xbox 布局：最下面的键是 A、右边的键是 B，PS 手柄的触摸板按下等于 Back。",
  L"Each of the four players\u2019 controllers has settings of its own: the list under “Controller ports” shows which is whose.\n\n"
  L"Chooses which controller button presses each of the game\u2019s buttons, for example moving guard to where your hands expect it. To "
  L"swap two buttons (A and B, say) change both rows: B for A and A for B; with one row changed, that controller button presses "
  L"both game buttons. It applies to this game only, not to "
  L"Windows or other games.\n\nThe Xbox controller\u2019s Black / White buttons are the PC controller\u2019s RB / LB (shoulder buttons).\n\n"
  L"Supported controllers: Xbox and other XInput pads; PS3 / PS4 / PS5 controllers (PS3 needs its driver), the Switch Pro "
  L"Controller, Joy-Cons (a pair or one), DirectInput pads and USB adapters for older pads. Buttons follow the Xbox layout by "
  L"position: the bottom one is A, the right one B; a PlayStation pad\u2019s touchpad click is Back.")
X(HelpPorts,
  L"双人合作和双人对战每人一个手柄或一套键盘按键。下面列出现在接着的手柄和它们是几 P，按一下手柄上的键，对应的那一行会亮。\n\n"
  L"谁是 1P 由游戏定：在菜单里按 A 选模式的手柄是 1P，选双人模式后，另一个手柄按 START 就是 2P（用键盘的，按那位玩家的 Start 键）。下面的号码是插在 Xbox 的第几个口。\n\n"
  L"怎么分：Xbox 类手柄在前，PS、Switch 和其他手柄在后，依次是 1P、2P、3P、4P。游戏中途接上的手柄拿空着的最小号码；拔掉的位置空出来，其他人不变，再插回来会补上。\n\n"
  L"「交换 1P / 2P」：第一个手柄换到 2 号口。只有一个手柄时，它就是 2P，1P 用键盘。\n\n"
  L"「都控制玩家 1」：所有手柄都按玩家 1 的按钮。\n\n"
  L"键盘的两位玩家（1P 和 2P）始终有效，不受这里影响，所以一个手柄加键盘、或者只用键盘，都能两个人玩。每位玩家的手柄各有自己的按钮重映射。\n\n"
  L"不要同时开着 DS4Windows 这类转换工具：它会再造出一个虚拟手柄，同一个手柄就占了两位玩家（按一个键，列表里亮两行）。",
  L"In co-op and versus each player has a controller or a set of keys. Below are the controllers connected now and whose they are; press a button and its line lights up.\n\n"
  L"The game decides who is player 1: the controller whose A picks the mode in the menu. In a two-player mode, another controller's START joins as player 2 (on the keyboard, that player's Start key). The numbers below are the Xbox's ports.\n\n"
  L"The rule: Xbox-type controllers first, then PlayStation, Switch and others, as players 1, 2, 3 and 4. One plugged in during a game takes the lowest free number; "
  L"unplugged, its place is free and the others stay, and plugged in again it fills it.\n\n"
  L"“Swap 1P / 2P”: the first controller goes to port 2. A single controller is then player 2, with player 1 on the keyboard.\n\n"
  L"“All are player 1”: every controller presses player 1's buttons.\n\n"
  L"The keyboard's two players are always there, whatever is chosen, so one controller and the keyboard, or the keyboard alone, are enough for two. Each player's controller has its own remapped buttons.\n\n"
  L"Leave out converters such as DS4Windows: they add a virtual controller, so one controller takes two players' places (one press lights two lines).")
X(ShadowNote,
  L"阴影贴图的大小，以 Xbox 原版为 1×。这一作玩过的地方都没用到它。",
  L"The shadow map's size, the Xbox's as 1×. Not used in what we played of this game.")
X(HelpShadowSoft,
  L"我们玩过的地方（美版的几个任务和双人模式）影子都不是用阴影贴图画的，所以这一项在这一作里很可能看不出作用。\n\n游戏用阴影贴图画影子时，影子的边缘按原机显卡的方式柔化：取周围 2×2 个点分别比较再混合（PCF），边缘是柔和的渐变而不是硬边。\n\n性能：影响很小。下次开始游戏时生效。",
  L"In what we played (some missions and the two-player modes of the US disc) no shadow was drawn with a shadow map, so this setting probably shows no difference here.\n\nWhere a shadow map is used, the shadow gets the soft edge of the console’s GPU: 2×2 texels are compared and blended (percentage-closer filtering) instead of a hard edge.\n\nPerformance: very little. Takes effect the next time the game starts.")
X(HelpAspect,
  L"天诛 参只有 4:3 画面：游戏不读主机的宽屏设置，也没有宽屏画面，所以这里只有这一项。屏幕比 4:3 宽时，画面放在中央、左右留黑边。",
  L"Tenchu 3 has a 4:3 picture only: the game does not read the console’s widescreen setting and has no widescreen picture, so this is the one choice. On a wider screen the picture is in the centre with black at the sides.")
X(HelpResolution,
  L"游戏 3D 画面实际画出来的像素数，画好后再缩放到窗口或屏幕。倍数是相对这一作在 Xbox 上的 640×480；「跟随窗口」按窗口的实际像素来画。倍数越高，边缘越锐利、细节越清楚。\n\n性能：这是最影响性能的一项，像素数随倍数的平方增加（2× 是原版的 4 倍像素，4× 是 16 倍）。低配电脑建议 2×–3×，独立显卡可以选更高。",
  L"How many pixels the game’s 3D picture is drawn with before it is scaled to the window or screen. The scale is relative to this game’s 640×480 on the Xbox; “Window size” draws at the window’s own pixels. Higher is sharper.\n\nPerformance: the setting that matters most. Pixels grow with the square of the scale (2× is 4 times the pixels, 4× 16 times). Low-end machines: 2×–3×; a dedicated card can go higher.")
X(ResetDisplay,
  L"把「显示」页恢复为默认：窗口模式、自动窗口大小、全屏分辨率跟随屏幕、亮度与伽马 1.00；主机设置（全部游戏共用，七作都变）：系统语言英文、立体声、数字输出关。\n\n按「保存」后才会生效；其他页的设定不受影响。",
  L"Back to the Display page's defaults: window mode, automatic window size, fullscreen at the screen’s size, brightness and gamma 1.00; and the console settings (all games share them): English, stereo, digital output off.\n\nIt takes effect once saved; the other pages keep their settings.")
X(ResetGraphics,
  L"把「图形」页恢复为默认：渲染 3×、阴影「中」、影子柔化开、抗锯齿 FXAA、纹理过滤关、垂直同步关、全屏时用 60 Hz 开、低延迟呈现关、填补接缝关、特效原尺寸关、性能参数关、编译预算关、优先于其他程序关、显卡高性能。\n\n按「保存」后才会生效；其他页的设定不受影响。",
  L"Back to the Graphics page's defaults: 3× rendering, medium shadows, soft shadows on, FXAA anti-aliasing, texture filtering off, vertical sync off, 60 Hz in fullscreen on, low-latency present off, seam fill off, effects at Xbox size off, performance overlay off, compile budget off, ahead of other programs off, the high-performance graphics card.\n\nIt takes effect once saved; the other pages keep their settings.")
X(GameRunning,
  L"游戏正在运行：请先关闭游戏，再备份、还原或导入存档。",
  L"The game is running: close it before backing up, restoring or importing saves.")
X(HelpBackupCard,
  L"「立即备份」把本作的存档复制到启动器旁的 savedata_backups 文件夹（各作有自己的子文件夹），每份以日期时间命名。列表里是最近 3 份备份，「还原」用选中的那份替换现在的存档；更早的备份在「打开备份文件夹」里。\n\n还原和导入都不会删除任何存档：被替换的存档会先移到一份新的备份里。游戏运行中不能备份、还原或导入。",
  L"“Back up now” copies the game’s saves into the savedata_backups folder beside the launcher (each game has its own folder in it), one dated folder each. The 3 newest are listed; “Restore” replaces the saves in use with the chosen one (older backups are in “Open backups”).\n\nRestoring and importing never delete a save: what is replaced is first moved into a new backup. Neither runs while the game is running.")
X(HelpImportCard,
  L"把另一个文件夹里本作的存档拿来用。可以选：以前用过的 savedata 文件夹，或里面有 UDATA 的文件夹。只导入左上角选中的这一作。\n\n从实机或 xemu 取出的存档可以复制进来，但游戏会用主机的密钥检查存档，别的主机做的存档可能会显示损坏：导入后点上面「备份」卡片里的「一键重签」就能读。",
  L"Takes this game's saves from another folder: an earlier savedata folder, or a folder with UDATA in it. Only the game chosen at the top left.\n\nSaves taken from a console or from xemu can be copied in, but the game may check them with the console's key: saves made on another console may show as damaged: press Re-sign saves in the Backups card above after importing, and they load.")
