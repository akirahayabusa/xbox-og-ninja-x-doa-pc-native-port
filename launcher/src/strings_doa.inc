// Dead or Alive's wording of texts Ninja Gaiden's launcher words otherwise: X(name, Simplified Chinese, English), the name
// one of strings.inc. S() gives these while a Dead or Alive game is shown (strings.cpp), so a page asks for the text
// and gets its series' (taken from the Dead or Alive port's launcher 1.1.0, docs/37 §18 5.4).

X(NavStart, L"开始游戏", L"Play")
X(NavSupport, L"支持作者", L"Support")
X(Space,
  L"将安装到下方的游戏安装路径 · 需要 %.1f GB · 可用 %.1f GB",
  L"Installs to the game folder below · %.1f GB needed · %.1f GB free")
X(Installing, L"正在安装 %d / %d", L"Installing %d / %d")
X(InstallDone, L"安装完成，已核对游戏程序。", L"Installed; the game programs check out.")
X(GameWrong, L"不是支持的版本：", L"Not the supported build: ")
X(HelpFromImage,
  L"选择你自己的《死或生》光盘镜像（.iso）。支持美版零售原版：终极版（两张光盘任选一张，1 和 2 都在里面）、3、沙滩排球；《死或生 3》的欧版、日版、亚洲版也可以。extract-xiso 做的精简镜像和完整的 redump 镜像都可以。启动器会认出是哪一作，"
  L"自动切换过去。\n"
  L"\n"
  L"安装会把镜像里的全部文件（每张盘约 4 GB）写到下方「游戏安装路径」的文件夹，写完后核对游戏程序的 SHA-256，确认是支持的版本。\n"
  L"\n"
  L"安装中可以随时取消；已经写出的文件会留在文件夹里，再次安装时会被覆盖。核对通过后，可以把镜像移到回收站来节省空间。",
  L"Choose your own Dead or Alive disc image (.iso). The original US retail discs: Ultimate (either disc; both hold 1 and "
  L"2), 3, or Xtreme Beach Volleyball; and Dead or Alive 3's European, Japanese and Asian discs. Both a trimmed extract-xiso image and a full redump image work. The "
  L"launcher recognises the game and changes to it.\n"
  L"\n"
  L"Installing writes all of the image’s files (about 4 GB a disc) into "
  L"the game folder below, then checks the programs’ SHA-256 to make sure it is a supported build.\n"
  L"\n"
  L"You can cancel at any time; files already written stay and are replaced by the next install. Once checked,"
  L" the image can go to the Recycle Bin to save space.")
X(HelpInstalled,
  L"这里是本作所在的文件夹：从镜像安装时装到这里，开始游戏时也从这里启动。1 终极版和 2 终极版用同一个文件夹。\n"
  L"\n"
  L"点「更改…」选一个文件夹：如果里面已经有解包好的游戏，就直接使用，不需要重新安装；如果是空文件夹，就可以从上方的镜像安装到这里。「默认路径」会改回启动器旁边的文件夹。\n"
  L"\n"
  L"核对会计算游戏程序的 SHA-256：金色的「已核对」表示是支持的版本；红色表示缺少文件或是别的版本，游戏可能无法启动。\n"
  L"\n"
  L"存档不在游戏文件夹里，更换路径不会影响存档。",
  L"This is the game's folder: an install from an image goes here, and the game starts from here. 1 and 2 "
  L"Ultimate use the same one.\n"
  L"\n"
  L"Choose a folder with \"Change\": if the game is already extracted there it is used as it is; if the folder "
  L"is empty, install into it from an image above. \"Default\" goes back to the folder next to the launcher."
  L"\n"
  L"\n"
  L"The check computes the programs’ SHA-256: a gold \"Checked\" line means a supported build; red means "
  L"a file is missing or another build, and the game may not start.\n"
  L"\n"
  L"Saved games are not kept in the game folder, so changing it does not touch them.")
X(AskOverwriteTitle, L"覆盖已安装的游戏？", L"Replace the installed game?")
X(ResetGraphics,
  L"把「图形」页恢复为默认：渲染 3×、阴影「中」、影子柔化开、抗锯齿 FXAA、纹理过滤关、垂直同步关、全屏时用 60 Hz 开、低延迟呈现关、填补接缝关、特效原尺寸关、性能参数关、编译预算关、优先于其他程序关、显卡高性能。\n"
  L"\n"
  L"按「保存」后才会生效；其他页的设定不受影响。",
  L"Back to the Graphics page's defaults: 3× rendering, medium shadows, soft shadows on, FXAA anti-aliasing, texture filtering off, vertical "
  L"sync off, 60 Hz in fullscreen on, low-latency present off, seam fill off, effects at Xbox size off, performance overlay off, compile budget off, ahead of other programs off, the high-performance "
  L"graphics card.\n"
  L"\n"
  L"It takes effect once saved; the other pages keep their settings.")
X(GameRunning,
  L"游戏正在运行：请先关闭游戏，再备份、还原或导入存档。",
  L"The game is running: close it before backing up, restoring or importing saves.")
X(HelpSavesCard,
  L"游戏把存档写在模拟的 Xbox 硬盘里：位置下的 Partition1\\UDATA 与 TDATA。1 终极版和 2 终极版共用 54430006（玩家档案两作通用），3 是 54430001（欧版 4D53002D），沙滩排球是 "
  L"54430007。\n"
  L"\n"
  L"四作共用这一个位置，2 终极版会在里面查找 3 和沙滩排球的存档。cache_ 开头的文件夹是游戏的缓存，各作分开，删掉后下次启动会重新生成。\n"
  L"\n"
  L"存档是标准 Xbox 格式；复制整个 savedata 文件夹就是完整备份。位置在 launcher.ini 的 hdd 里设定，默认是启动器旁的 savedata 文件夹。",
  L"The games write their saves to the emulated Xbox hard disk: Partition1\\UDATA and TDATA under the location."
  L" 1 and 2 Ultimate share 54430006 (one player profile for both), 3 has 54430001 (the European disc 4D53002D), Xtreme 54430007.\n"
  L"\n"
  L"The four games share this one location; 2 Ultimate looks there for saves of 3 and Xtreme. The folders "
  L"starting with cache_ are the games’ caches, one for each; deleted, they are made again at the next start."
  L"\n"
  L"\n"
  L"The saves are in the standard Xbox format; a copy of the whole savedata folder is a full backup. The "
  L"location is launcher.ini’s hdd, by default the savedata folder beside the launcher.")
X(AboutTitle, L"死或生 · PC 原生移植", L"Dead or Alive · native PC port")
X(AboutDesc,
  L"《死或生 1 终极版》《死或生 2 终极版》《死或生 3》《死或生 沙滩排球》（均为初代 Xbox）的非官方 Windows 原生移植，在左上角切换。支持美版零售原版光盘镜像，以及《死或生 3》欧版、日版、亚洲版；终极版的两张光盘任选一张，两作都能玩。"
  L"1、2 终极版能通过 Insignia 联网对战。需要你自己合法取得的游戏镜像。",
  L"An unofficial native Windows port of Dead or Alive 1 Ultimate, 2 Ultimate, 3 and Xtreme Beach Volleyball "
  L"for the original Xbox; switch at the top left. The original US retail disc images, and Dead or Alive 3's European, Japanese and Asian ones; either disc of Ultimate "
  L"has both games. 1 and 2 Ultimate play online over Insignia. Your own legally obtained game image is required.")
X(LegalText,
  L"本项目与 Koei Tecmo、Team NINJA 及 Microsoft 无关，也未获其认可。Dead or Alive 是 Koei Tecmo 的商标，Xbox 是 Microsoft 的商标。"
  L"本程序不含游戏代码或数据，也不含 Microsoft Xbox 开发包的代码。背景图是游戏截图，版权属于 Koei Tecmo。请使用自己合法取得的游戏。",
  L"This project is not affiliated with or endorsed by Koei Tecmo, Team NINJA or Microsoft. Dead or Alive "
  L"is a trademark of Koei Tecmo; Xbox is a trademark of Microsoft. This program contains no game code or "
  L"data and no code from the Microsoft Xbox Development Kit. The backgrounds are screenshots of the games, copyright Koei Tecmo. Please use your own legally obtained copy of "
  L"the game.")
X(AaHeavy,
  L"渲染 3× 以上再开 MSAA 4×/8×，集显可能掉帧；建议降低渲染倍数或用 MSAA 2×",
  L"MSAA 4×/8× at a 3× render scale or more may drop frames on an integrated GPU; lower the render scale "
  L"or use 2×")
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
  L"默认：玩家 1 用 WASD 移动，J K L I 是 X Y A B，U O 是扳机，回车是 Start；玩家 2 用方向键移动，小键盘 1 2 3 5 是 X Y A B，4 6 是扳机，+ 是 Start。"
  L"没有小键盘时，玩家 2 还可以用 , . / ; 和 [ ]，' 是 Start。用小键盘要打开 NumLock。\n"
  L"\n"
  L"键盘与手柄可以同时使用；只有游戏窗口在最前面时按键才有效。普通键盘同时按下很多键时可能漏键，这是键盘本身的限制。",
  L"Two players can share one keyboard, each with keys of their own, both always active. A key presses the "
  L"controller's input directly, two keys an input at most; one key belongs to one input of one player.\n"
  L"\n"
  L"Defaults: player 1 moves with WASD, J K L I are X Y A B, U O the triggers, Enter is Start; player 2 moves "
  L"with the arrows, number pad 1 2 3 5 are X Y A B, 4 6 the triggers, + is Start. Without a number pad player "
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
X(HelpBackupCard,
  L"「立即备份」把本作的存档复制到启动器旁的 savedata_backups 文件夹（各作有自己的子文件夹），每份以日期时间命名（1 终极版和 2 终极版的存档在一起）。列表里是最近 3 份备份，「还原」用选中的那份替换现在的存档；"
  L"更早的备份在「打开备份文件夹」里。\n"
  L"\n"
  L"还原和导入都不会删除任何存档：被替换的存档会先移到一份新的备份里。游戏运行中不能备份、还原或导入。",
  L"“Back up now” copies this game's saves to the savedata_backups folder beside the launcher (each game has its own folder in it), named by date "
  L"and time (1 and 2 Ultimate's saves are together). The list shows the last 3; “Restore” replaces the saves "
  L"now in use with the chosen one; older ones are in the backup folder.\n"
  L"\n"
  L"Restoring and importing never delete a save: what is replaced is first moved into a new backup. Not while "
  L"a game runs.")
X(HelpAspect,
  L"画面的形状：16:9 宽屏或 4:3。2 终极版、3 和沙滩排球自己支持宽屏，选 16:9 时左右看到的更多；1 终极版是 4:3 的游戏，选什么都按 4:3 显示，左右留黑边。下方「窗口大小」的选项会跟着改变。"
  L"\n"
  L"\n"
  L"性能：同样的渲染倍数下，16:9 的像素比 4:3 多三分之一。",
  L"The picture's shape: 16:9 widescreen or 4:3. 2 Ultimate, 3 and Xtreme support widescreen themselves and "
  L"show more at the sides at 16:9; 1 Ultimate is a 4:3 game and is shown so, with black at the sides, whatever "
  L"is chosen. The window sizes below follow it.\n"
  L"\n"
  L"Performance: at the same render scale 16:9 has a third more pixels than 4:3.")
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
X(SponsorTitle, L"请作者喝杯奶茶", L"Buy the author a milk tea")
X(SponsorText,
  L"《死或生》这四作，用的是三个不同年代的 Xbox 开发包，没法做好一作就套到另外三作上：每一作都要从拆解原版程序做起，"
  L"画面、声音、存档、双人操作，一处一处接到 PC 上；接通之后再一个模式、一个场地地走，水面画错了、灯光不见了、打到一半卡住了，"
  L"就回头一条指令一条指令地查原因。\n\n"
  L"它是免费的，以后也一直免费，赞不赞助都不影响你玩到的任何内容。如果它让你又能和朋友挤在一起打上一局，觉得值一杯奶茶，"
  L"扫下面任意一个码就好（微信、支付宝）。转账时请备注姓名或昵称，好让我知道这份心意来自谁。\n\n"
  L"不方便也完全没关系：玩得开心，遇到问题告诉我，一样是在帮它变得更好。",
  L"These four games were built with three different generations of the Xbox development kit, so getting one to run never gave the other "
  L"three for free. Each was taken apart from its original program, its graphics, sound, saves and two-player controls joined to the PC piece "
  L"by piece, then walked through mode by mode and stage by stage: water drawn wrong, a light missing, a match that froze, each "
  L"traced back instruction by instruction.\n\n"
  L"It is free and will stay free; nothing in it depends on a donation. If it got you and a friend side by side for another round and feels "
  L"worth a milk tea, either code below works (WeChat Pay, Alipay). Please put your name or nickname in the note, so I know who it came from.\n\n"
  L"If not, that is perfectly fine: enjoy the games, and tell me about anything that goes wrong. That helps just as much.")
X(SizeScreen, L"跟随屏幕", L"The screen")
X(TooLargeBorderless, L"超出屏幕：选无边框可铺满", L"Larger than the screen: borderless fills it")
X(SavesDoneNoneMoved, L"完成。原来没有存档，所以没有移走任何东西。", L"Done. There were no saves there, so nothing was moved.")
X(FsRes, L"全屏分辨率", L"Fullscreen size")
X(WindowFsRes,
  L"全屏与无边框也按这个大小输出，再放大到整个屏幕。",
  L"Fullscreen and borderless show the picture at this size too, scaled up to the screen.")
X(SysLangNote,
  L"游戏按主机的系统语言选择文字；美版有英语和日语，欧、日、亚洲版死或生 3 还有德法西意，没有的语言用英语",
  L"Games take their text from the console's language: the US discs have English and Japanese, Dead or Alive 3's European, Japanese and Asian ones also German, French, Spanish and Italian; others fall back to English")
X(HelpConsole,
  L"系统语言：初代 Xbox 主机设置里的 Language。游戏启动时读它来选择文字。四作的美版有英语和日语；欧版、日版、亚洲版《死或生 3》还有德语、法语、西班牙语和意大利语（亚洲版没有日语）。游戏没有的语言用英语。\n"
  L"\n"
  L"声音：主机的模拟音频输出。单声道把所有声音混成一路；立体声为默认；杜比环绕（Dolby Surround）把后方声道编码进两路立体声，接支持 Pro Logic 的功放可以解出后置。\n"
  L"\n"
  L"数字输出：打开 Dolby Digital / DTS 后，游戏按 5.1 声道混音，移植版以 5.1 输出；音箱不足 6 声道时由 Windows 自动往下混。电脑只有一路输出，所以数字输出开启时「声音」一项不起作用。"
  L"\n"
  L"\n"
  L"下次开始游戏时生效。",
  L"Console language: the Language in the original Xbox's settings. Games read it at start to choose their "
  L"text. The US discs of the four have English and Japanese; Dead or Alive 3's European, Japanese and Asian discs also German, French, "
  L"Spanish and Italian (the Asian one no Japanese). A language a game lacks falls back to English.\n"
  L"\n"
  L"Sound: the console's analog output. Mono mixes everything into one channel; stereo is the default; Dolby "
  L"Surround matrixes the rear channels into the two (a Pro Logic receiver takes them back out).\n"
  L"\n"
  L"Digital output: with Dolby Digital or DTS on, games mix for 5.1 and the port sends 5.1 out; Windows folds "
  L"it for fewer speakers. The PC has one output, so with the digital output on, Sound has no effect.\n"
  L"\n"
  L"It takes effect the next time a game starts.")
X(AudioRow, L"声音", L"Sound")
X(PresentEarly, L"低延迟呈现（实验性）", L"Low-latency present")
X(Exclusive60, L"全屏时用 60 Hz", L"60 Hz in fullscreen")
X(SpaceUnknown,
  L"将安装到下方的游戏安装路径 · 需要 %.1f GB · 可用空间未知",
  L"Installs to the game folder below · %.1f GB needed · free space unknown")
X(FixedClockNote,
  L"固定为主机的 59.94 Hz，不对准屏幕。建议关；开着时 60 Hz 屏约每 17 秒多显示一帧。下次启动生效。",
  L"The console\u2019s fixed 59.94 Hz, not lined up with the screen. Best off; on, a 60 Hz screen repeats a frame every ~17 s. Next start.")
X(CpuNote,
  L"单核最接近 Xbox，也最稳定。自动分配让游戏线程分到多个性能核上，但游戏的主要计算集中在一个线程，不会更快，也可能出现原版没有的问题；遇到异常请改回单核。下次启动游戏时生效。",
  L"One core is closest to the Xbox and the most stable. Automatic spreads the game\u2019s threads over the performance cores, but most of its work is on one thread: no faster, and it may bring problems the console never had; if so, switch back. Applies from the next start.")
X(ShadowDefault, L"默认", L"default")
X(ShadowNote,
  L"阴影贴图的大小，以 Xbox 原版为 1×。四作里只有沙滩排球用到。",
  L"The shadow map\u2019s size, the Xbox\u2019s being 1\u00D7. Of the four games only Xtreme Beach Volleyball uses one.")
X(ShadowSoft, L"影子柔化", L"Soft shadows")
X(SeamFill, L"填补模型接缝", L"Fill model seams")
X(CompileBudget, L"编译预算（实验性）", L"Compile budget")
X(CompileBudgetNote,
  L"未收录的着色器改到后台编译，期间可能短暂缺画面",
  L"Experimental: shaders not made ahead compile in the background; things may be missing briefly")
X(HelpShadowQuality,
  L"阴影贴图的大小。四作里只有《死或生 沙滩排球》用阴影贴图画角色在沙滩上的影子，其他三作不用，这一项对它们没有作用。\n\n低 = Xbox 原版大小，影子边缘较粗；中（默认）为 4 倍，高、极高再细一些。\n\n性能：影响很小（在忍者龙剑传上实测，差别在测量误差之内）。",
  L"The shadow map\u2019s size. Of the four games only Dead or Alive Xtreme Beach Volleyball draws one (the characters\u2019 shadows on the sand); for the other three this setting does nothing.\n\nLow is the Xbox\u2019s size, with coarser edges; Medium (the default) is 4 times it, High and Ultra finer still.\n\nPerformance: very little (measured on Ninja Gaiden: within the measurement\u2019s noise).")
X(HelpShadowSoft,
  L"影子的边缘按原机显卡的方式柔化：在阴影贴图上取周围 2×2 个点分别比较再混合（PCF），边缘是柔和的渐变而不是硬边。四作里只对沙滩排球有作用。关闭后只比较一次，边缘硬朗。\n\n性能：影响很小。下次开始游戏时生效。",
  L"Shadow edges softened as the console\u2019s graphics chip does it: 2\u00D72 points of the shadow map compared and blended (PCF), a soft gradient rather than a hard edge. Of the four games it only acts in Xtreme Beach Volleyball. Off: one comparison, hard edges.\n\nPerformance: very little. Applies from the next start.")
X(HelpSeamFill,
  L"把模型拼接处在高渲染倍数下露出的细小裂缝补起来（由周围的颜色填上）。默认关闭；只有看到明显的接缝时才开（MSAA 开启时无效）。渲染画面达到窗口的 3 倍以上时，裂缝缩小后会被平均掉，这一项自动不做。\n\n性能：影响很小。",
  L"Fills the hairline cracks that open between model pieces at high render scales (with the colours around them). Off by default; switch it on only if you see seams (no effect with MSAA). From 3 frame pixels a screen pixel up the cracks average away and it does nothing.\n\nPerformance: very little.")
X(HelpEffectsNative,
  L"光晕、模糊这类特效原本画在比画面小得多的缓冲区里（《死或生 2 终极版》的光晕就是）。默认（关）把它们和画面一起放大并平滑；打开则保持 Xbox 原来的大小，光晕更柔、颗粒更粗，更接近原版主机。\n\n性能：影响很小，打开反而稍省。",
  L"Glow and blur effects are drawn into buffers far smaller than the picture (2 Ultimate\u2019s glow is). Off (the default) scales them with the picture and smooths them; on keeps the Xbox\u2019s size: softer, grainier glow, closer to the console.\n\nPerformance: very little; on is a little cheaper.")
X(HelpCompileBudget,
  L"实验性功能，默认关闭。\n\n游戏第一次用到某个着色器时要先编译，每个 2–40 ms。发布包附带的预备资料已经包含四作录过的场景，这些地方不会现编；没录到的地方第一次进去可能卡一下。\n\n打开后，每帧当场编译最多用 4 ms，超出的放到后台线程编译，编好之前用到它的东西先不画：卡顿变短，代价是可能有几帧缺东西。",
  L"Experimental, off by default.\n\nA shader is compiled the first time the game uses it, 2\u201340 ms each. The package\u2019s files made ahead hold the scenes recorded in the four games, which are not compiled then; a place not recorded may stutter on a first visit.\n\nOn: at most 4 ms a frame compiled at once, the rest on background threads, and what needs them is not drawn until they are ready: shorter stutters, at the price of a few frames with things missing.")
X(ResetOnline,
  L"联网恢复为关闭，DNS 恢复为 Insignia 公网 DNS；1、2 终极版的 UPnP 和语音聊天恢复为开，麦克风和语音输出恢复为 Windows 默认。本机主机、账号和选好的 xemu 文件不受影响。",
  L"Online goes back to off and DNS to Insignia’s public DNS; in 1 and 2 Ultimate UPnP and voice chat go back to on, the microphone and voice output to Windows’ default. The console, its accounts and the chosen xemu files stay.")
X(DashNoDns, L"仪表盘没打开：", L"Dashboard not opened: ")
X(DashNoMachine,
  L"仪表盘的联网测试没有通过，本机主机还不能联网：在仪表盘 NETWORK SETUP 里再测一次；开着代理的 TUN 时，DNS 改用「本地 InsigniaDNS.exe」或关掉 TUN（DNS 旁的「?」）",
  L"The dashboard’s network test did not get through, so the console cannot go online yet: test again in NETWORK SETUP; with a proxy’s TUN on, use “Local InsigniaDNS.exe” or turn TUN off (the “?” by DNS)")
X(OnlineAccountsRow, L"本机账号", L"Accounts")
X(OnlineDamaged, L"校验不过、没有导入：", L"Did not check out, not imported: ")
X(OnlineLocalRegistered, L"主机已注册。下一步：在仪表盘里做联网测试", L"Registered. Next: the connection test in the dashboard")
X(OnlineLocalWillImport,
  L"开始游戏时会自动从下面选好的 xemu 文件导入以前的主机；也可以现在按「从 xemu 导入」",
  L"Your earlier console is imported from the xemu files below when the game starts; or press Import now")
X(OpenDashboard, L"Xbox Live \u4eea\u8868\u76d8", L"Xbox Live")
X(RebuildConsole, L"重建主机", L"Rebuild")
X(RegisterSteps, L"注册步骤", L"How to register")
X(HelpDns,
  L"游戏登录前要先用 DNS 查到 Insignia 服务器的地址。下面两个名字很像，但不是一回事：\n· Insignia 公网 DNS：Insignia 架在网上的 DNS 服务器（46.101.64.175），什么都不用装。\n· 本地 InsigniaDNS.exe：从 Insignia 下载、在你电脑上运行的小程序，在这台电脑的局域网地址（如 192.168.x.x）上回答查询，127.0.0.1 不行。\n\n查询方式选「Insignia 公网 DNS」（推荐）：所有查询都转给它，不用开 InsigniaDNS.exe，也不管 xemu 里怎么设定。\n\n选「本地 InsigniaDNS.exe」：所有查询转给一台运行它的电脑，地址在这里填（「找本机」自动找）；换了电脑或网络只要改这里。\n\n开着代理（Clash 等）的 TUN 时，公网 DNS 会被截走（「检查网络」答出 198.18.x.x / 198.19.x.x）。办法：先关 TUN，启动 InsigniaDNS.exe，再开 TUN，然后选「本地 InsigniaDNS.exe」。或者直接关掉 TUN。\n\n联网对战时 TUN 还会让加入房间失败（游戏的连接被分到不同线路，对手和 Insignia 看到的不是同一个地址）：对战时请关掉 TUN，或在代理规则里让游戏程序直连。",
  L"Before signing in the game looks up Insignia’s servers through DNS. Two things have nearly the same name:\n· Insignia’s public DNS: Insignia’s DNS server on the internet (46.101.64.175); nothing to install.\n· Local InsigniaDNS.exe: a small program from Insignia running on your PC; it answers on that PC’s LAN address (such as 192.168.x.x), not on 127.0.0.1.\n\n“Insignia public DNS” (recommended): every lookup goes to it, with no InsigniaDNS.exe and whatever xemu was set to.\n\n“Local InsigniaDNS.exe”: every lookup goes to a PC running it, at the address entered here (“This PC” finds it); on another PC or network, change it here.\n\nWith a proxy’s (Clash etc.) TUN on, public DNS is captured (Check network answers 198.18.x.x / 198.19.x.x). Turn TUN off, start InsigniaDNS.exe, turn TUN back on, then choose “Local InsigniaDNS.exe”. Or just turn TUN off.\n\nIn online fights TUN also makes joining a match fail (the game’s connections go out different ways, so the opponent and Insignia see different addresses): turn TUN off for fights, or let the game programs go direct in the proxy’s rules.")
X(OnlineCard, L"联网（Insignia）", L"Online (Insignia)")
X(AskRebuild,
  L"本机主机的文件坏了或不配套，没法再用。\n\n重建会把旧文件改名为 .old 留在存档文件夹里，再新建一台主机。新主机要重新注册（「注册主机」和仪表盘的联网测试），以前的玩家代号要在仪表盘里按 Insignia 官网的说明找回。\n\n以前在 xemu 里联网玩过的，用下面的「从 xemu 导入」更简单，不用重建。",
  L"This console\u2019s files are damaged or do not match and cannot be used.\n\nRebuild renames the old files to .old in the save folder and makes a new console. It has to be registered again (Register, then the dashboard\u2019s connection test); earlier gamertags are recovered in the dashboard as Insignia\u2019s website explains.\n\nPlayed online in xemu before? Import from xemu below is simpler, with no rebuild.")
X(OnlineLocalBad,
  L"存档目录里的主机文件损坏或不配套：重新导入，或按「重建主机」",
  L"The console files in the save folder are damaged or do not match: import again, or Rebuild")
X(OnlineLocalOther,
  L"存档目录里的账号属于另一台主机：重新导入，或按「重建主机」",
  L"The accounts in the save folder are another console\u2019s: import again, or Rebuild")
X(LoginHow,
  L"进游戏后选「DOA ONLINE」（2 代在 MODE SELECT 里，1 代在标题菜单），再选自己的玩家代号。只有 1、2 Ultimate 能联网，《死或生 3》《沙滩排球》原版就没有。",
  L"In the game: DOA ONLINE (2 Ultimate: in MODE SELECT; 1 Ultimate: on the title menu) \u2192 your gamertag. Only 1 and 2 Ultimate play online; Dead or Alive 3 and Xtreme never did.")
X(UninstallCount, L"%d 项", L"%d")
X(AskUninstall,
  L"从游戏硬盘上删除「%s」（%s）。\n\n之后开始游戏会运行光盘原版。更新随时可以用上面的「安装更新」装回来，或在游戏里登录 Insignia 时按提示重新下载（联网对战需要更新版）。",
  L"Deletes “%s” (%s) from the game’s hard disk.\n\nThe game then starts with the disc’s programs. The update comes back with Install above at any time, or downloads again when the game signs in to Insignia (online play needs it).")
X(HelpRegister,
  L"两种方式，选一种。下面说到的按钮在「本机主机」一行，只在用得到时出现（例如已经有主机时不显示「新建主机」）。七作共用这一台主机：在任何一作里注册过，其他作品都能用。\n\n\u25A0 方式一：已经在 xemu 里注册过 Insignia\n1. 关掉 xemu。\n2. 在「xemu EEPROM」「xemu 硬盘镜像」两行选 xemu 用的文件（如 eeprom.bin、xbox_hdd.qcow2，位置在 xemu 设置的「系统」页）。建议先备份这两个文件。\n3. 点「从 xemu 导入」。「本机账号」一行显示你的玩家代号就完成了。\n\n\u25A0 方式二：直接在移植版里注册\n要准备两样东西：Insignia 的注册程序 Insignia-Setup.iso（Insignia 官网免费下载）；以及微软的 Xbox 仪表盘（升级到 Insignia 要求的 5960 版），移植版从中取出 Xbox Live 仪表盘，它是微软的文件，移植版不能附带。仪表盘可以来自：装过官方仪表盘的 xemu 硬盘镜像（xbox_hdd.qcow2，不必注册过）；自己 Xbox 的硬盘镜像；或用 FTP 从改机 Xbox 拷出的整个 C 盘（选其中的 xboxdash.xbe）。xemu 官网的现成硬盘镜像没有微软仪表盘，不能用。\n1. 点「新建主机」：生成一台新的 Xbox 主机，保存在存档目录里。\n2. 点「注册主机」，第一次会让你选 Insignia-Setup.iso。注册程序打开后约 18 秒才能操作；选「Register Xbox」，看到 \u201cYour Xbox was successfully registered\u201d 后选「Quit Setup Assistant」退出。\n3. 点「Xbox Live 仪表盘」，第一次会让你选上面说的硬盘镜像（或拷出的 C 盘里的 xboxdash.xbe）。进入后选「NETWORK SETUP」做一次连接测试，主机账户在这一步建立。开着代理（Clash 等）的 TUN 时这一步会失败：DNS 改用「本地 InsigniaDNS.exe」或关掉 TUN。\n4. 在 insignia.live 首页填邮箱申请订阅码，订阅码会发到邮箱。\n5. 在仪表盘选「NEW ACCOUNT」：选国家、取玩家代号、填订阅码。服务免费；到信用卡一步按官网说明填测试卡号和假资料，不要填真卡；账单邮箱要和申请订阅码时一样。最后设一个通行码。已有的玩家代号用「ACCOUNT MANAGEMENT」找回到这台主机。\n6. 退出仪表盘（BACK 退到底，或直接关窗口）。「本机账号」一行显示你的玩家代号就完成了。\n\n第一次在游戏里登录时，Insignia 会要求先装游戏更新：按 A，游戏自己下载安装，装好后回到游戏。也可以先在「安装」页从别的玩家导出的文件夹装好。\n\n" UPDATE_FAILED_ZH L"\n\n删除账号：「本机账号」每个玩家代号右边的「删除」把它从这台主机拿掉（七作共用这台主机）；玩家代号还在 Insignia 上，以后可以用「ACCOUNT MANAGEMENT」找回。\n\n第一次联网时 Windows 防火墙会询问是否允许游戏联网，请允许。\n\n两种方式都不用改仪表盘里的 DNS：移植版会把查询转给本页「DNS」卡片选的服务器。具体操作以 Insignia 官网和它的 Discord 为准。",
  L"Two ways; pick one. The buttons named below are on the This console row, shown only when they apply (with a console here there is no New console). The seven games share this one console: registered in any of them, it serves them all.\n\n\u25A0 1. Registered with Insignia in xemu already\n1. Close xemu.\n2. Choose xemu\u2019s files in the xemu EEPROM and xemu hard disk rows (e.g. eeprom.bin and xbox_hdd.qcow2; xemu\u2019s System settings show where they are). Back them up first.\n3. Press Import. The Accounts row then shows your gamertag.\n\n\u25A0 2. In the port\nYou need Insignia\u2019s Setup Assistant, Insignia-Setup.iso (free on Insignia\u2019s website), and Microsoft\u2019s Xbox dashboard (updated to 5960, as Insignia asks): the port takes the Xbox Live dashboard from it, as it is Microsoft\u2019s and cannot come with the port. It can come from an xemu hard disk image with the official dashboard (xbox_hdd.qcow2, registered or not), an image of your own Xbox\u2019s disk, or a copy of a modded Xbox\u2019s whole C: taken by FTP (choose its xboxdash.xbe). The ready-made image on xemu\u2019s website has no Microsoft dashboard and does not work.\n1. Press New console: the port makes a new Xbox console in the save folder.\n2. Press Register; the first time it asks for Insignia-Setup.iso. The Setup Assistant takes about 18 seconds before it answers the pad; choose Register Xbox, and after \u201cYour Xbox was successfully registered\u201d choose Quit Setup Assistant.\n3. Press Xbox Live; the first time it asks for the hard disk image above (or the xboxdash.xbe in a copy of C:). In the dashboard choose NETWORK SETUP and run the connection test: it makes the console\u2019s machine account. With a proxy\u2019s (Clash etc.) TUN on this step fails: use \u201cLocal InsigniaDNS.exe\u201d or turn TUN off.\n4. Enter your email on insignia.live to get a subscription code; it is emailed to you.\n5. In the dashboard choose NEW ACCOUNT: country, gamertag, the code. The service is free: at the card step use the test card and made-up details as the site says, never a real card; the billing email must be the one you got the code with. Last, set a pass code. A gamertag you already have is recovered onto this console with ACCOUNT MANAGEMENT.\n6. Leave the dashboard (BACK all the way, or close its window). The Accounts row then shows your gamertag.\n\nThe first time you sign in in the game, Insignia asks for the title update: press A, the game downloads and installs it and comes back. It can also be installed beforehand on the Install page, from a folder another player exported.\n\n" UPDATE_FAILED_EN L"\n\nDeleting an account: Delete beside a gamertag in the Accounts row takes it off this console (the seven games share it); the gamertag stays on Insignia and can be recovered later with ACCOUNT MANAGEMENT.\n\nThe first time the game goes online Windows Firewall asks whether to let it: allow it.\n\nNeither way needs the dashboard\u2019s DNS setting changed: the port sends every lookup to the server chosen in this page\u2019s DNS card. For the details, Insignia\u2019s site and Discord have the last word.")
X(HelpImportCard,
  L"把另一个文件夹里本作的存档拿来用。可以选：以前用过的 savedata 文件夹，或里面有 UDATA 的文件夹。只导入左上角选中的这一作（1 终极版和 2 终极版一起）。\n"
  L"\n"
  L"从实机或 xemu 取出的存档可以复制进来，但游戏会用主机的密钥检查存档，别的主机做的存档可能会显示损坏：导入后点上面「备份」卡片里的「一键重签」就能读（美版《死或生 3》的存档不带签名，没有这个按钮，也不需要）。",
  L"Takes this game's saves from another folder: an earlier savedata folder, or a folder with UDATA in it."
  L" Only the game chosen at the top left (1 and 2 Ultimate together).\n"
  L"\n"
  L"Saves taken from a console or from xemu can be copied in, but the games check them with the console's "
  L"key: saves made on another console may show as damaged: press Re-sign saves in the Backups card above after importing, and they load (the US Dead or Alive 3 does not sign its saves: no button, and none needed).")
X(HelpOnline,
  L"用你自己的 Insignia 账号和别的玩家联网对战。四作里只有 1、2 终极版能联网：2 代在 MODE SELECT 选「DOA ONLINE」，1 代在标题菜单选。《死或生 3》《沙滩排球》原版没有 Xbox Live；主机、账号和 DNS 七作共用，所以这一页照样能管理它们。\n\n"
  L"游戏用的是存档目录里的主机身份（online_eeprom.bin）和账号（online_accounts.bin），有两种来源：在本页「新建主机」再「注册主机」；或点「从 xemu 导入」，复制你在 xemu 里注册好的那台主机和它的账号（xemu 的文件只读，不会被修改，也不会上传到别处）。\n\n"
  L"存档目录里的 online_eeprom.bin 就是你的主机身份：不要把它发给别人。\n\n"
  L"默认关闭；关闭时游戏看不到网络。用的是从 xemu 导入的主机时，xemu 在运行就不会开联网，因为同一台主机不能同时登录两次；本机新建的主机不受影响。\n\n"
  L"联网对战需要游戏更新版：第一次登录时游戏会提示，按 A 下载安装，也可以先在「安装」页装好。\n\n" UPDATE_FAILED_ZH,
  L"Play other people online with your own Insignia account. Of the four games only 1 and 2 Ultimate go online: DOA ONLINE, in 2 Ultimate’s MODE SELECT and on 1 Ultimate’s title menu. Dead or Alive 3 and Xtreme never had Xbox Live; the console, its accounts and DNS are shared by all seven games, so they can be managed here too.\n\n"
  L"The game uses the console identity (online_eeprom.bin) and accounts (online_accounts.bin) in the save folder, from either of two places: New console, then Register, on this page; or Import, which copies the console you registered in xemu and its accounts (xemu’s files are only read, never changed or sent anywhere).\n\n"
  L"online_eeprom.bin in the save folder is your console’s identity: do not give it to anyone.\n\n"
  L"Off by default; off, the game sees no network. With a console imported from xemu, the port stays offline while xemu runs, since one console cannot sign in twice; a console made here is not affected.\n\n"
  L"Online play needs the title update: the game asks for it at the first sign-in (press A, it downloads and installs), or install it beforehand on the Install page.\n\n" UPDATE_FAILED_EN)
