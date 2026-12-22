// The launcher's texts, each once: X(name, Simplified Chinese, English). strings.h makes the names an enum from
// this list and strings.cpp the texts a table, so a name and its texts cannot come apart (docs/33 stage 4: they were
// two lists matched by position). Runs the code counts on (Str::NavStart + page, Str::InA + input) are in order here.

X(WindowTitle, L"隼龙 · 初代 Xbox 合集", // the product (docs/37 §16; the file name says x); the window title adds the game
  L"XBOX OG NINJA×DOA PC Launcher")
X(NavStart, L"开始游戏",
  L"Play") // the navigation, in page order
X(NavInstall, L"安装",
  L"Install")
X(NavDisplay, L"显示",
  L"Display")
X(NavGraphics, L"图形",
  L"Graphics")
X(NavControls, L"控制",
  L"Controls")
X(NavSaves, L"存档",
  L"Saves")
X(NavOnline, L"联网",
  L"Online")
X(NavAbout, L"关于",
  L"About")
X(NavSupport, L"支持作者",
  L"Support") // the author's WeChat Pay and Alipay codes
X(Title, L"忍者龙剑传  黑之章",
  L"NINJA GAIDEN BLACK")
X(Subtitle, L"PC 原生移植 · 美版原版与汉化 / 飓风版都能玩",
  L"Native PC port \u00B7 the US release and its translated / Hurricane editions")
X(Play, L"开始游戏",
  L"PLAY")
X(NotReady, L"还没有找到游戏，或缺少游戏程序：请在「安装」页安装；缺少游戏程序时请重新解压下载的压缩包。",
  L"The game is not installed yet, or the game program is missing: install on the Install page; if the program is missing, extract the download again.")
X(Game, L"游戏",
  L"Game")
X(GameMissing, L"未安装",
  L"Not installed")
X(Gpu, L"显卡",
  L"Graphics card")
X(Display, L"画面",
  L"Display")
X(Footer, L"非官方粉丝移植 · 需要自备游戏镜像 · 版本 %ls",
  L"Unofficial fan port · your own game image required · version %ls")
X(ComingSoon, L"此页面将在接下来的步骤中实现。",
  L"This page comes in the next steps.")
// the install page
X(FromImage, L"从镜像安装",
  L"Install from a disc image")
X(Image, L"镜像",
  L"Image")
X(Choose, L"选择镜像…",
  L"Choose image…")
X(Change, L"更改…",
  L"Change…")
X(NotChosen, L"未选择",
  L"None chosen")
X(Space, L"将安装到下方的游戏安装路径 · 需要 %.1f GB · 可用 %.1f GB",
  L"Installs to the game folder below · %.1f GB needed · %.1f GB free") // %.1f GB needed, %.1f GB free
X(NoSpace, L"空间不足",
  L"Not enough space")
X(StartInstall, L"开始安装",
  L"Install")
X(Cancel, L"取消",
  L"Cancel")
X(Installing, L"正在安装 %d / %d",
  L"Installing %d / %d") // %d / %d files
X(InstallDone, L"安装完成，写入的文件核对无误。",
  L"Installed; the written files check out.") // which build: the game folder's line below
X(InstallFailed, L"安装失败：",
  L"Install failed: ")
X(InstallCancelled, L"已取消安装。",
  L"Install cancelled.")
X(DeleteImage, L"删除镜像（移到回收站）",
  L"Delete the image (to the Recycle Bin)")
X(DeleteConfirm, L"游戏已安装并核对无误。要把镜像移到回收站吗？",
  L"The game is installed and checked. Move the image to the Recycle Bin?")
X(ImageDeleted, L"镜像已移到回收站。",
  L"The image is in the Recycle Bin.")
X(InstalledGame, L"游戏安装路径",
  L"Game folder")
X(GameChecked, L"已核对：飓风版 x2.1 中英文版（default.xbe 与 4 个附带程序）",
  L"Checked: Hurricane x2.1, Chinese / English (default.xbe and 4 bundled programs)")
X(GameCheckedUs, L"已核对：美版原版（default.xbe 与 2 个附带程序）",
  L"Checked: the original US release (default.xbe and 2 bundled programs)")
X(GameCheckedJp, L"已核对：飓风版 x2.1 日英版（default.xbe 与 4 个附带程序）",
  L"Checked: Hurricane x2.1, Japanese / English (default.xbe and 4 bundled programs)")
X(GameCheckedJk, L"已核对：日韩版原版（default.xbe 与 2 个附带程序）",
  L"Checked: the Japan / Korea release (default.xbe and 2 bundled programs)")
X(GameCheckedEu, L"已核对：欧版原版（default.xbe 与 2 个附带程序）",
  L"Checked: the European release (default.xbe and 2 bundled programs)")
X(GameCheckedBasic, L"已核对：基本版 x2 中英文版（default.xbe 与 2 个附带程序）",
  L"Checked: basic edition x2, Chinese / English (default.xbe and 2 bundled programs)")
X(GameWrong, L"核对未通过：",
  L"Check failed: ")
X(FaultNoXbe, L"缺少 default.xbe",
  L"default.xbe is missing") // what a check found wrong (install::Fault)
X(FaultUnknownXbe, L"default.xbe 不是支持的版本",
  L"default.xbe is not a supported build")
X(FaultMissing, L"缺少 %ls",
  L"%ls is missing") // %ls: a bundled program
X(FaultOther, L"%ls 与 default.xbe 不是同一版本",
  L"%ls is not of default.xbe’s build")
X(ImageIsDlc, L"这是 2004 飓风包的安装镜像，不是游戏：请在 2004 页最下面的「飓风包」卡片里选择它。",
  L"This is the 2004 Hurricane Packs installer, not the game: pick it in the Hurricane Packs card at the bottom of the 2004 page.")
X(ImageNotGame, L"镜像里不是支持的游戏版本（default.xbe 不认识），不能安装。",
  L"Not a supported game in this image (an unknown default.xbe): it cannot be installed.")
X(ImageBroken, L"镜像里的游戏不完整（%ls），不能安装。",
  L"The game in this image is incomplete (%ls): it cannot be installed.") // %ls: a Fault text
X(InstallCheckFailed, L"写入后核对没有通过（%ls），请再安装一次。",
  L"the written copy did not check out (%ls); please install again.") // after InstallFailed; %ls: a Fault text
X(NotAnImage, L"不是 Xbox 光盘镜像",
  L"Not an Xbox disc image")
X(ImageFilter, L"Xbox 光盘镜像 (*.iso)",
  L"Xbox disc image (*.iso)")
X(HelpFromImage, L"选择你自己的《忍者龙剑传 黑之章》光盘镜像（.iso）：飓风版 x2.1（中英 / 日英）、基本版 x2（中英），或美版原版（英文）、日韩版原版（英日）、欧版原版（英法德西意）。extract-xiso 做的精简镜像和完整的 redump 镜像都可以。\n\n"
    L"选择后先在镜像里核对 default.xbe 与附带程序（飓风版：街机版与 SFC 三部曲，日版、美版各一，共 4 个；基本版与美版、日韩版、欧版原版：街机版三部曲 2 个）的 SHA-256，"
    L"确认是支持的版本，这时还不写任何文件；不是支持的版本、2004 的镜像或飓风包安装镜像会直接说明，不能安装。\n\n"
    L"安装会把镜像里的全部文件（约 5.9 GB）写到下方「游戏安装路径」的文件夹，写完后再核对一次。\n\n"
    L"安装中可以随时取消；已经写出的文件会留在文件夹里，再次安装时会被覆盖。\n\n"
    L"核对通过后，可以把镜像移到回收站来节省空间；以后需要时，还能从回收站还原。",
  L"Choose your own disc image (.iso) of NINJA GAIDEN BLACK: the Hurricane edition x2.1 (Chinese / English or "
    L"Japanese / English), the basic edition x2 (Chinese / English), the original US release (English), the Japan / Korea "
    L"release (English / Japanese) or the European release (English, French, German, Spanish, Italian). Both an "
    L"extract-xiso image and a full redump image will do.\n\n"
    L"Once chosen, the SHA-256 of default.xbe and the bundled programs (Hurricane: the arcade version and the SNES trilogy, a "
    L"Japanese and a US build of each; basic, US, Japan / Korea and Europe: the two arcade trilogies) is checked inside the "
    L"image, before anything is written; another build, a 2004 image or the Hurricane Packs installer is named and cannot be "
    L"installed.\n\n"
    L"Installing writes every file of the image (about 5.9 GB) to the game folder below and checks them once more.\n\n"
    L"You can cancel at any time; the files written so far stay in the folder and are overwritten by the next install.\n\n"
    L"Once the check passes you can move the image to the Recycle Bin to save space, and restore it from there later.") // the "?" panels: their text
X(HelpInstalled, L"这里是游戏所在的文件夹：从镜像安装时装到这里，开始游戏时也从这里启动。\n\n"
    L"点「更改…」选一个文件夹：如果里面已经有解包好的游戏（有 default.xbe），就直接使用，不需要重新安装；"
    L"如果是空文件夹，就可以从上方的镜像安装到这里。「默认路径」会改回启动器旁边的 game 文件夹（2004 是 game_ng04）。\n\n"
    L"核对会计算 default.xbe 与附带程序的 SHA-256：金色的「已核对」表示是支持的版本（黑之章：飓风版 x2.1 中英 / 日英、基本版 x2、美版、日韩版与欧版原版；2004：美版光盘 1.02（Redump 版也可以）、欧版光盘 1.10、日版店头体验版）；红色表示缺少文件或是别的版本，"
    L"游戏可能无法启动。\n\n"
    L"存档不在游戏文件夹里，更换路径不会影响存档。",
  L"This is the game's folder: an install from an image goes here, and the game starts from here.\n\n"
    L"Choose a folder with \"Change\": if the game is already extracted there (a folder with default.xbe in it), it "
    L"is used as it is, with no need to install again; if the folder is empty, install into it from an image above. "
    L"\"Default\" goes back to the game folder next to the launcher (game_ng04 for 2004).\n\n"
    L"The check computes the SHA-256 of default.xbe and the bundled programs: a gold \"Checked\" line means a "
    L"supported build (Black: Hurricane x2.1, basic x2, the US, Japan / Korea or European release; 2004: the US disc\u2019s 1.02, Redump\u2019s too, the European disc’s 1.10, or the Japanese shop demo); red means a file is missing or another build, and the game may not start.\n\n"
    L"Saved games are not kept in the game folder, so changing it does not touch them.")
X(GotIt, L"知道了",
  L"Got it")
X(AskOverwriteTitle, L"覆盖已安装的游戏？",
  L"Replace the installed game?") // the confirmations
X(AskOverwrite, L"这个文件夹里已经装有核对无误的游戏。重新安装会用镜像里的文件覆盖它们（存档不受影响）。\n\n要继续吗？",
  L"This folder already holds a game that checks out. Installing again replaces its files with the image's (saved "
    L"games are not touched).\n\nContinue?")
X(AskNonEmptyTitle, L"文件夹不是空的",
  L"The folder is not empty")
X(AskNonEmpty, L"这个文件夹里已经有其他文件。安装会覆盖同名的文件，其余的文件保留不动。\n\n如果里面是别的版本，两个版本的文件会混在一起，建议换一个空文件夹。\n\n要继续吗？",
  L"This folder already has files in it. Installing replaces those with the same names and leaves the rest.\n\nIf "
    L"another build is in there, the two would be mixed: an empty folder is better.\n\nContinue?")
X(AskDeleteTitle, L"删除镜像？",
  L"Delete the image?")
X(Continue, L"继续",
  L"Continue")
X(MoveToBin, L"移到回收站",
  L"Move to Recycle Bin")
X(NotInstalledHere, L"尚未安装：可以从上方的镜像安装到这里。",
  L"Not installed yet: install it here from an image above.")
X(DefaultPath, L"默认路径",
  L"Default")
// the display page
X(DisplayMode, L"显示模式",
  L"Display mode")
X(ModeWindow, L"窗口",
  L"Window")
X(ModeBorderless, L"无边框",
  L"Borderless")
X(Aspect, L"画面比例",
  L"Aspect ratio")
X(AspectSoon, L"比 16:9 宽时，HUD、文字与菜单保持 16:9 比例；比 16:9 宽的比例为实验性。",
  L"Wider than 16:9, the HUD, text and menus keep a 16:9 shape; shapes wider than 16:9 are experimental.")
X(Resolution, L"渲染分辨率",
  L"Render resolution")
X(ResWindow, L"跟随窗口",
  L"Window size")
X(AntiAlias, L"抗锯齿",
  L"Anti-aliasing")
X(On, L"开",
  L"On")
X(Off, L"关",
  L"Off")
X(Brightness, L"亮度",
  L"Brightness")
X(Gamma, L"伽马",
  L"Gamma")
X(SeamFill, L"填补模型接缝",
  L"Fill geometry seams")
X(EffectsNative, L"特效保持原始分辨率",
  L"Effects at Xbox size")
X(GpuCard, L"显卡",
  L"Graphics card")
X(GpuHigh, L"高性能",
  L"High performance")
X(GpuLow, L"省电",
  L"Power saving")
X(GpuWindows, L"由 Windows 决定",
  L"Let Windows decide")
X(AppliesNext, L"设定会在下次启动游戏时生效。",
  L"Settings take effect the next time the game starts.")
X(Picture, L"显示设定",
  L"Display settings")
X(ModeFullscreen, L"全屏",
  L"Fullscreen")
X(WindowSize, L"窗口大小",
  L"Window size")
X(SizeAuto, L"自动",
  L"Auto")
X(Rendering, L"渲染",
  L"Rendering")
X(ResWindowNote, L"按窗口或屏幕的实际像素",
  L"The window's or screen's own pixels")
X(ResOriginal, L"（原版）",
  L" (original)")
X(ResDefault, L"（默认）",
  L" (default)")
X(ResFooter, L"倍数越高越清晰，也越吃显卡。数字是游戏内部画面的像素（主机画面横向拉伸显示，16:9 内部再加宽 4/3），不是屏幕比例。宽度最多 8192。",
  L"Higher is sharper and heavier on the GPU. Sizes are the internal picture, shown stretched sideways (16:9: 4/3 wider), not the screen's shape. Max width 8192.")
X(ModeWindowNote, L"带边框的窗口，可拖动、改大小",
  L"A framed window you can move and resize")
X(ModeFullscreenNote, L"独占屏幕，按桌面分辨率显示",
  L"Takes over the screen at the desktop resolution")
X(ModeBorderlessNote, L"铺满屏幕的无边框窗口",
  L"Borderless, fills the screen")
X(Aspect169Note, L"宽屏",
  L"Widescreen")
X(Aspect43Note, L"原版画面比例",
  L"The original shape")
X(SizeAutoNote, L"按屏幕大小自动选择",
  L"Picked to fit the screen")
X(TooLarge, L"超出屏幕",
  L"Larger than the screen")
X(WindowOnly, L"窗口大小只用于窗口模式；全屏与无边框按屏幕大小显示。",
  L"The window size is for window mode; fullscreen and borderless use the screen's size.")
X(GainNote, L"在游戏自己的亮度设定之上再调整；1.00 为不调整。",
  L"Applied on top of the game's own brightness setting; 1.00 changes nothing.")
X(ShadowQuality, L"阴影质量",
  L"Shadow quality")
X(ShadowLow, L"低",
  L"Low")
X(ShadowMid, L"中",
  L"Medium")
X(ShadowHigh, L"高",
  L"High")
X(ShadowUltra, L"极高",
  L"Ultra")
X(ShadowXbox, L"Xbox 原版",
  L"As on the Xbox")
X(ShadowDefault, L"默认",
  L"Default")
X(ShadowNote, L"阴影贴图的分辨率：越高影子边缘越平滑，也越吃显卡。",
  L"The shadow map's resolution: higher gives smoother shadow edges and costs more GPU time.")
X(VSync, L"垂直同步",
  L"Vertical sync")
X(VSyncNote, L"仅独占全屏有效，防止画面撕裂",
  L"Exclusive fullscreen only; prevents tearing")
X(AboveNormal, L"优先于其他程序",
  L"Ahead of other programs") // Graphics: hayabusa.ini above_normal, off by default
X(AboveNormalNote, L"游戏在前台时排在其他程序前面；切到别的窗口即恢复",
  L"In front, the game goes before other programs; switching away undoes it")
X(HelpAboveNormal, L"默认关闭。关闭时和以前的版本完全一样。\n\n"
    L"主机上只有游戏在用处理器；电脑上还有浏览器、下载、聊天、杀毒等程序。游戏的主线程每帧要等显卡和刷新，"
    L"醒来时如果同一个处理器核上正好有别的程序在跑，就要排在它后面。开启后，游戏窗口在前台时，Windows 把游戏排在普通程序前面"
    L"（进程优先级「高于正常」）；游戏自己的各线程之间的先后不变，也仍然排在桌面合成和 Windows 声音服务后面。"
    L"切到别的窗口（或 Alt+Tab 离开全屏）就立即恢复正常，不拖慢你正在用的程序。\n\n"
    L"收益：我们的实测看不出。集显（Iris Xe）上的忍龙黑和沙滩排球，不管电脑空闲还是处理器的每个核都被别的程序占满，"
    L"开和关的每帧用时都差不多，晚到的画面也没有变少。\n\n"
    L"代价：玩的时候，后台程序（下载、录屏 / 直播、浏览器视频）在游戏占着的那个核上要等游戏先跑，可能稍慢；"
    L"用同一台电脑录屏或直播时，如果录出来的画面掉帧，就关掉。\n\n"
    L"建议：平时保持关闭。只有后台开着别的程序时游戏才一顿一顿的，可以打开试试；没有改善就关掉。Wine / Steam Deck 下可能不起作用（日志里记有实际的优先级）。",
  L"Off by default; off, it is exactly as earlier versions.\n\n"
    L"On the console only the game uses the processor; a PC also runs a browser, downloads, chat, antivirus and more. Every frame the game's main thread "
    L"waits for the graphics card and the refresh, and when it wakes while another program runs on the same core, it waits behind that program. On, while "
    L"the game's window is in front Windows puts the game ahead of ordinary programs (the process priority \u201cabove normal\u201d); the game's own threads keep "
    L"their order among themselves and still come after the desktop's compositor and Windows' sound service. Switching to another window (or Alt+Tab out "
    L"of fullscreen) puts it back to normal at once, so the program you use is not slowed down.\n\n"
    L"Gain: none that we could measure. In Ninja Gaiden Black and Xtreme Beach Volleyball on integrated graphics (Iris Xe), with the PC idle and with "
    L"other programs keeping every core busy, the time per frame was about the same on and off, and no fewer frames came late.\n\n"
    L"Cost: while you play, background programs (downloads, recording or streaming, a video in the browser) wait for the game on the core it uses and may "
    L"run a little slower; if you record or stream on the same PC and the recording drops frames, turn it off.\n\n"
    L"Recommended: leave it off. If the game stutters only while other programs run, try it, and turn it off again if nothing changes. Under Wine / Steam Deck "
    L"it may have no effect (the log records the priority Windows gave).")
X(PerfHud, L"性能参数",
  L"Performance overlay")
X(PerfHudNote, L"游戏画面右上角显示帧率、显卡、CPU、内存与磁盘",
  L"Frame rate, GPU, CPU, memory and disk in the game's top-right corner")
X(ResetPage, L"恢复默认",
  L"Restore defaults")
X(ResetTitle, L"恢复默认设定",
  L"Restore the defaults")
X(ResetDisplay, L"把「显示」页恢复为默认：窗口模式、16:9、自动窗口大小、全屏分辨率跟随屏幕、亮度与伽马 1.00；主机设置（全部游戏共用，七作都变）：系统语言英文、立体声、数字输出关。\n\n按「保存」后才会生效；其他页的设定不受影响。",
  L"Back to the Display page's defaults: window mode, 16:9, automatic window size, fullscreen at the screen\u2019s size, brightness and gamma 1.00; and the console settings (all games share them): English, stereo, digital output off.\n\nIt takes effect once saved; the other pages keep their settings.")
X(ResetGraphics, L"把「图形」页恢复为默认：渲染 3×、阴影「中」、影子柔化开、抗锯齿 FXAA、纹理过滤关、垂直同步关、全屏时用 60 Hz 开、低延迟呈现关、填补接缝关、特效原尺寸关、屏幕白光开、性能参数关、编译预算关、优先于其他程序关、显卡高性能。\n\n按「保存」后才会生效；其他页的设定不受影响。",
  L"Back to the Graphics page's defaults: 3\u00D7 rendering, medium shadows, soft shadows on, FXAA anti-aliasing, texture filtering off, vertical sync off, 60 Hz in fullscreen on, low-latency present off, seam fill off, effects at Xbox size off, screen flashes on, performance overlay off, compile budget off, ahead of other programs off, the high-performance graphics card.\n\nIt takes effect once saved; the other pages keep their settings.")
X(ResetYes, L"恢复",
  L"Restore")
X(Save, L"保存",
  L"Save")
X(Discard, L"放弃更改",
  L"Discard")
X(Unsaved, L"有未保存的更改：按「保存」后才会生效。",
  L"Unsaved changes: they take effect once saved.")
X(UnsavedTitle, L"设定还没保存",
  L"Settings not saved")
X(UnsavedStart, L"你改过的设定还没保存，游戏只会使用已保存的设定。\n\n要先保存再开始游戏吗？",
  L"Your changes are not saved yet, and the game uses only saved settings.\n\nSave them before starting the game?")
X(UnsavedClose, L"你改过的设定还没保存。\n\n关闭启动器前要保存吗？",
  L"Your changes are not saved yet.\n\nSave them before closing the launcher?")
X(DontSave, L"不保存",
  L"Don\u2019t save")
X(SavesCard, L"存档",
  L"Saves")
X(RestoreBtn, L"还原",
  L"Restore")
X(SavesWhere, L"位置",
  L"Location")
X(SavesContents, L"内容",
  L"Contents")
X(SavesNone, L"还没有存档。",
  L"No saves yet.")
X(SavesSummary, L"共 %d 个存档，最近一次：%ls（%ls）",
  L"%d saves; the latest: %ls (%ls)")
X(SavesDup, L"存档号码重复，游戏每个号码只会显示其中一个。每个号码留一个，其余点「移除」（放进回收站）：",
  L"Saves with the same slot number; the game shows only one of each. Keep one of each number and remove the others (to the Recycle Bin):")
X(SavesDupGroup, L"%d 号：",
  L"No. %d:")
X(SavesDupSlot, L"    · %ls（%ls，文件夹 %ls%ls）",
  L"    · %ls (%ls, folder %ls%ls)")
X(SavesDupRemove, L"移除",
  L"Remove")
X(SavesDupForeign, L"，签名不是本机：别处拷来的",
  L"; signed elsewhere: copied in")
X(OpenFolder, L"打开文件夹",
  L"Open folder")
X(BackupCard, L"备份",
  L"Backups")
X(BackupNow, L"立即备份",
  L"Back up now")
X(OpenBackups, L"打开备份文件夹",
  L"Open backups")
X(NoBackups, L"还没有备份。",
  L"No backups yet.")
X(BackupSlots, L"%d 个存档",
  L"%d saves")
X(NoteByHand, L"手动备份",
  L"Backed up by hand")
X(NoteBeforeRestore, L"还原前自动备份的存档",
  L"Saves before a restore")
X(NoteBeforeImport, L"导入前自动备份的存档",
  L"Saves before an import")
X(NoteXreviveBefore, L"导出前 xRevive 原有的存档",
  L"xRevive\u2019s saves before an export")
X(XreviveCard, L"与 xRevive 互通",
  L"xRevive")
X(XreviveFolder, L"xRevive 文件夹",
  L"xRevive folder")
X(XreviveNoSaves, L"这里没有 xRevive 的忍龙存档",
  L"no Ninja Gaiden saves of xRevive here")
X(ChooseFolder, L"选择…",
  L"Choose\u2026")
X(ImportX, L"从 xRevive 导入",
  L"Import from xRevive")
X(ExportX, L"导出到 xRevive",
  L"Export to xRevive")
X(GameRunning, L"游戏正在运行：请先关闭游戏，再备份、还原、导入或导出存档。",
  L"The game is running: close it before backing up, restoring, importing or exporting saves.")
X(BackupDone, L"已备份到 %ls",
  L"Backed up to %ls")
X(RestoreDone, L"已还原。原来的存档移到了 %ls",
  L"Restored. The saves that were there are now in %ls")
X(ImportDone, L"已导入。原来的存档移到了 %ls",
  L"Imported. The saves that were there are now in %ls")
X(ExportDone, L"已导出。xRevive 原有的存档移到了 %ls",
  L"Exported. xRevive\u2019s saves that were there are now in %ls")
X(SavesFailed, L"失败：%ls",
  L"Failed: %ls")
X(AskRestoreTitle, L"还原备份",
  L"Restore a backup")
X(AskRestore, L"用这份备份替换现在的存档吗？\n\n现在的存档不会被删除，会先整个移到一份新的备份里（标注「还原前自动备份的存档」），之后还能再还原回来。",
  L"Replace the saves now in use with this backup?\n\nThe saves now in use are not deleted: they are first moved into a new backup (\u201Csaves before a restore\u201D) and can be restored again.")
X(AskImport, L"用 xRevive 的存档替换这里的存档吗？\n\n这里现在的存档不会被删除，会先移到一份新的备份里（标注「导入前自动备份的存档」）。",
  L"Replace the saves here with xRevive\u2019s?\n\nThe saves here are not deleted: they are first moved into a new backup (\u201Csaves before an import\u201D).")
X(AskExport, L"用这里的存档替换 xRevive 的存档吗？\n\nxRevive 原有的存档不会被删除，会先移到这里的备份文件夹（标注「导出前 xRevive 原有的存档」）。",
  L"Replace xRevive\u2019s saves with the ones here?\n\nxRevive\u2019s saves are not deleted: they are first moved into the backups here (\u201CxRevive\u2019s saves before an export\u201D).")
X(HelpSavesCard, L"游戏把存档写在模拟的 Xbox 硬盘里：位置下的 Partition1\\UDATA\\5443000d（每个存档格一个文件夹）与 TDATA\\5443000d（系统存档）；2004 是 54430003。"
    L"位置在 launcher.ini 的 hdd 里设定，默认是启动器旁的 savedata 文件夹。\n\n存档是标准 Xbox 格式；复制整个 savedata 文件夹就是完整备份。\n\n"
    L"号码重复（只检查黑之章）：游戏按存档名开头的号码分配存档格（「2. CHAPTER 7 …」是 2 号），每个号码只显示一个存档。"
    L"从别处手动拷进来的存档文件夹，可能带进一个号码已被占用的存档：游戏只会显示两个中的一个，覆盖它时另一个还留着，之后可能又顶替回来。"
    L"本页会把这种存档标红列出来，每个后面有「移除」：每个号码留一个，其余移除；移除的会放进 Windows 回收站，删错了可以从回收站还原。游戏运行时不能移除。",
  L"The game writes its saves to the emulated Xbox hard disk: Partition1\\UDATA\\5443000d under the location (one folder "
    L"per slot) and TDATA\\5443000d (the system save); 54430003 for 2004. The location is launcher.ini\u2019s hdd, by default the savedata "
    L"folder beside the launcher.\n\nThe saves are in the standard Xbox format; a copy of the whole savedata folder is a full backup.\n\n"
    L"Same slot number (checked for Black only): the game files each save under the number its name starts with (“2. CHAPTER 7 …” is No. 2) and shows one save per number. "
    L"A save folder copied in by hand from another one can bring a second save with a number already used: the game then shows only one of the two, and "
    L"overwriting it leaves the other, which can come back in its place. This page lists such saves in red, each with Remove: keep one of each number and remove the others; a removed one goes to the Windows Recycle Bin, to take back from there. Not while the game runs.")
X(AboutTitle, L"忍者龙剑传 黑之章 / 忍者龙剑传（2004）· PC 原生移植",
  L"Ninja Gaiden Black / Ninja Gaiden (2004) \u00B7 native PC port")
X(AboutDesc, L"《忍者龙剑传 黑之章》与《忍者龙剑传》（2004）（均为初代 Xbox）的非官方 Windows 原生移植，在左上角切换。"
    L"黑之章：美版、日韩版、欧版原版，基本版 va\u2011zh\u2011x2，飓风版 vb\u2011zh\u2011x2.1 / vb\u2011jp\u2011x2.1。"
    L"2004：美版、欧版光盘（含 Redump 完整镜像）、日版店头体验版，可选装飓风包。需要你自己合法取得的游戏镜像。",
  L"An unofficial native Windows port of Ninja Gaiden Black and Ninja Gaiden (2004) for the original Xbox; switch at the top "
    L"left. Black: the US, Japan / Korea and European releases, va\u2011zh\u2011x2 (Chinese / English), Hurricane vb\u2011zh\u2011x2.1 (Chinese / English), "
    L"vb\u2011jp\u2011x2.1 (Japanese / English). 2004: the US or European disc (Redump too), the Japanese shop demo, optional Hurricane Packs. Your own legally obtained game image is required.")
X(AboutVersionLabel, L"版本",
  L"Version")
X(AboutVersion, L"启动器 %ls · 游戏程序 %ls",
  L"Launcher %ls \u00B7 game program %ls")
X(AboutSiteLabel, L"网站",
  L"Website")
X(AboutAuthorLabel, L"作者",
  L"Author")
X(AboutSourceLabel, L"发布页",
  L"Downloads")
X(AboutGithubLabel, L"源码", L"Source")
X(AboutDoaSourceLabel, L"旧版 DOA 源码", L"Old DOA source")
X(AboutBilibiliLabel, L"B 站",
  L"bilibili")
X(AboutEmailLabel, L"邮箱",
  L"Email")
X(AboutLicenseLabel, L"授权",
  L"Licence")
X(AboutLicense, L"GNU 通用公共许可证第 2 版或更新版本（见 LICENSE）",
  L"GNU General Public License, version 2 or later (see LICENSE)")
X(LegalTitle, L"法律声明",
  L"Legal")
X(LegalText, L"本项目与 Koei Tecmo、Team NINJA 及 Microsoft 无关，也未获其认可。Ninja Gaiden 是 Koei Tecmo 的商标，Xbox 是 Microsoft 的商标。"
    L"本程序不含游戏代码或数据，也不含 Microsoft Xbox 开发包的代码。请使用自己合法取得的游戏。\n\n"
    L"例外是启动器的背景图（取自作者自己的网站，其中隼龙的主视觉版权属于 Koei Tecmo）与程序图标（游戏里龙剑的贴图），仅作为本非商业粉丝移植的界面使用。",
  L"This project is not affiliated with or endorsed by Koei Tecmo, Team NINJA or Microsoft. Ninja Gaiden is a trademark of Koei Tecmo; "
    L"Xbox is a trademark of Microsoft. This program contains no game code or data and no code from the Microsoft Xbox Development Kit. "
    L"Please use your own legally obtained copy of the game.\n\n"
    L"The exceptions are the launcher\u2019s background art, taken from the author\u2019s own website (its Ryu Hayabusa key art is "
    L"Koei Tecmo\u2019s), and the programs\u2019 icon, the game\u2019s Dragon Sword texture, used only as the interface of this "
    L"non-commercial fan port.")
X(ClearCache, L"缓存",
  L"Cache")
X(CpuMode, L"CPU 核心分配",
  L"CPU cores")
X(AaFxaaRow, L"按窗口大小柔化边缘，几乎不耗性能",
  L"edges smoothed at the window\u2019s size, almost free")
X(AaMsaaRow, L"多重采样，倍数越高越平滑、越耗显卡",
  L"multisampling: higher is smoother and costs more")
X(AaNote, L"MSAA 最高 8×：Direct3D 9 下显卡提供的就是 2×、4×、8×。",
  L"MSAA up to 8\u00D7: the counts graphics cards offer under Direct3D 9 are 2\u00D7, 4\u00D7 and 8\u00D7.")
X(AaHeavy, L"渲染 3× 以上再开 MSAA 4×/8×，集显可能掉帧；建议降低渲染倍数或用 MSAA 2×",
  L"MSAA 4\u00D7/8\u00D7 at a 3\u00D7 render scale or more may drop frames on an integrated GPU; lower the render scale or use 2\u00D7")
X(CpuSingle, L"单核（默认）",
  L"One core (default)")
X(CpuAuto, L"自动分配（实验性）",
  L"Automatic (experimental)")
X(CpuNote, L"单核最接近 Xbox，也最稳定。自动分配让游戏线程分到多个性能核上，但游戏的主要计算集中在一个线程，不会更快，实测还略慢一点（第一章约 0.5 毫秒），也可能出现原版没有的问题；遇到异常请改回单核。下次启动游戏时生效。",
  L"One core is closest to the Xbox and the most stable. Automatic spreads the game's threads over the performance cores, but most of its work is on one thread: no faster (about 0.5 ms a frame slower in chapter 1), and it may bring problems the console never had; if so, switch back. Applies from the next start.")
X(FixedClock, L"固定游戏时钟",
  L"Fixed game clock")
X(FixedClockNote, L"固定为主机的 59.94 Hz，不对准屏幕。建议关；开着时 60 Hz 屏约每 17 秒多显示一帧。下次启动生效。",
  L"The console's fixed 59.94 Hz, not lined up with the screen. Best off; on, a 60 Hz screen repeats a frame every ~17 s. Next start.")
X(ClearCacheButton, L"清理着色器缓存",
  L"Clear shader cache")
X(ClearCacheNote, L"删除着色器缓存。下次启动游戏会重新编译，可能需要多等一会儿。",
  L"Delete the shader cache. The next start will compile the shaders again and may take a little longer.")
X(ClearCacheConfirm, L"删除启动器目录下的着色器缓存？下次启动游戏会重新编译着色器，可能需要多等一会儿。",
  L"Delete the shader cache in the launcher folder? The next start will compile the shaders again and may take a little longer.")
X(ClearCacheDone, L"已清理着色器缓存",
  L"Shader cache cleared")
X(ClearCacheFailed, L"清理失败：有文件正被游戏占用，请先关闭游戏。",
  L"Could not clear the cache: a file is in use; close the game first.")
X(TexFilter, L"纹理过滤",
  L"Texture filtering")
X(AnisoOff, L"关",
  L"Off")
X(AnisoRow, L"各向异性",
  L"Anisotropic")
X(AnisoNote, L"渲染倍数 1×–2× 时让远处与斜面的贴图更清楚；3× 以上几乎没有差别。",
  L"Sharper distant and slanted textures at 1\u00D7\u20132\u00D7 render scale; little difference from 3\u00D7 up.")
X(HelpTexFilter, L"贴图被缩小时（远处、斜着看的地面和墙）怎样取样。关 = 游戏原本的线性过滤；各向异性让这些贴图更清楚、更少糊。"
    L"渲染倍数 1×–2× 时差别看得出来；3× 以上画面本身已经超采样，几乎没有差别（实测 3× 时同一画面像素完全一样）。\n\n"
    L"性能：几乎没有影响。集成显卡实测 16×：3× 渲染时 8.14 对 7.88 毫秒，1× 渲染时 6.79 对 6.97 毫秒，都在测量误差内。",
  L"How textures are sampled when they shrink (distant or slanted floors and walls). Off = the game\u2019s own linear "
    L"filtering; anisotropic keeps them sharper. It shows at 1\u00D7\u20132\u00D7 render scale; from 3\u00D7 the picture is "
    L"already supersampled and it makes next to no difference (at 3\u00D7 the same frame came out pixel for pixel the same).\n\n"
    L"Performance: next to none. Measured at 16\u00D7 on integrated graphics: 8.14 against 7.88 ms a frame at 3\u00D7, 6.79 "
    L"against 6.97 ms at 1\u00D7, within measurement noise.")
X(KeyboardCard, L"键盘",
  L"Keyboard")
X(PadCard, L"手柄",
  L"Controller")
X(PressKey, L"按下按键…",
  L"Press a key\u2026")
X(GameRunningNote, L"游戏正在运行：保存的设定会在下次启动游戏时生效。",
  L"A game is running: what you save applies at its next start.")
X(Aspect1610Note, L"宽屏（16:10 显示器）",
  L"Widescreen (16:10 screens)")
X(Aspect219Note, L"超宽屏（实验性）",
  L"Ultrawide (experimental)")
X(KeyHint, L"点按键框，再按下新的键；Delete 清除，Esc 取消。一个键只对应一个输入。按住 Alt 时按键不会送进游戏。",
  L"Click a key box, then press the new key; Delete clears, Esc cancels. A key belongs to one input only. Keys do not reach the game while Alt is held.")
X(PadHint, L"左边是游戏收到的按钮，右边选择由手柄的哪个按钮触发。十字键与摇杆不能重映射。",
  L"On the left the button the game gets, on the right the controller button that presses it. The D-pad and sticks cannot be remapped.")
X(PadChanged, L"已改动",
  L"Changed")
X(ResetControls, L"把「控制」页恢复为默认：键盘用默认键位（WASD 移动、方向键视角、J/K 攻击、L 跳……），手柄按钮不重映射。\n\n按「保存」后才会生效；其他页的设定不受影响。",
  L"Back to the Controls page\u2019s defaults: the default keys (WASD to move, arrows for the camera, J/K to attack, L to jump\u2026) and no remapped controller buttons.\n\nIt takes effect once saved; the other pages keep their settings.")
X(HelpKeyboard, L"游戏本身只认手柄。这里的每个按键会直接按下手柄上对应的输入：按钮、扳机、十字键，或把摇杆推到底。每个输入可以设两个键。"
    L"键盘与手柄可以同时使用；只有游戏窗口在最前面时按键才有效。\n\n性能：没有影响（按键状态在游戏读手柄时一起读取，开销可以忽略）。",
  L"The game itself only reads its controller. Each key here simply presses that controller input: a button, a trigger, a D-pad "
    L"direction, or a stick pushed all the way. Every input can have two keys. Keyboard and controller work together; keys count only "
    L"while the game\u2019s window is in front.\n\nPerformance: none (the keys are read along with the controller, at a negligible cost).")
X(HelpPad, L"指定游戏里的每个按钮由手柄上的哪个按钮来按，例如把防御移到 LB/RB 习惯的位置。要交换两个按钮（如 A 与 B），两行都要改：A 行选 B，B 行选 A；只改一行时，那个手柄按钮会同时按下两个游戏按钮。改动只对这个游戏有效，不影响 Windows 和其他游戏。\n\n"
    L"Xbox 手柄的黑键 / 白键对应 PC 手柄的 RB / LB（肩键）。\n\n"
    L"支持的手柄：Xbox 与其他 XInput 手柄；PS3 / PS4 / PS5 手柄（PS3 需装驱动）、Switch Pro 手柄、Joy-Con（一对或单只）、"
    L"DirectInput 手柄与老手柄的 USB 转接器。按键按位置对应 Xbox 布局：最下面的键是 A、右边的键是 B，PS 手柄的触摸板按下等于 Back。",
  L"Chooses which controller button presses each of the game\u2019s buttons, for example moving guard to where your hands expect it. To "
    L"swap two buttons (A and B, say) change both rows: B for A and A for B; with one row changed, that controller button presses "
    L"both game buttons. It applies to this game only, not to "
    L"Windows or other games.\n\nThe Xbox controller\u2019s Black / White buttons are the PC controller\u2019s RB / LB (shoulder buttons).\n\n"
    L"Supported controllers: Xbox and other XInput pads; PS3 / PS4 / PS5 controllers (PS3 needs its driver), the Switch Pro "
    L"Controller, Joy-Cons (a pair or one), DirectInput pads and USB adapters for older pads. Buttons follow the Xbox layout by "
    L"position: the bottom one is A, the right one B; a PlayStation pad\u2019s touchpad click is Back.")
X(InA, L"A 键",
  L"A")
X(InB, L"B 键",
  L"B")
X(InX, L"X 键",
  L"X")
X(InY, L"Y 键",
  L"Y")
X(InBlack, L"黑键",
  L"Black")
X(InWhite, L"白键",
  L"White")
X(InLT, L"左扳机 LT",
  L"Left trigger")
X(InRT, L"右扳机 RT",
  L"Right trigger")
X(InStart, L"Start",
  L"Start")
X(InBack, L"Back",
  L"Back")
X(InLThumb, L"左摇杆按下",
  L"Left stick click")
X(InRThumb, L"右摇杆按下",
  L"Right stick click")
X(InDUp, L"十字键 上",
  L"D-pad up")
X(InDDown, L"十字键 下",
  L"D-pad down")
X(InDLeft, L"十字键 左",
  L"D-pad left")
X(InDRight, L"十字键 右",
  L"D-pad right")
X(InLUp, L"移动 上（左摇杆）",
  L"Move up (left stick)")
X(InLDown, L"移动 下",
  L"Move down")
X(InLLeft, L"移动 左",
  L"Move left")
X(InLRight, L"移动 右",
  L"Move right")
X(InRUp, L"视角 上（右摇杆）",
  L"Camera up (right stick)")
X(InRDown, L"视角 下",
  L"Camera down")
X(InRLeft, L"视角 左",
  L"Camera left")
X(InRRight, L"视角 右",
  L"Camera right")
X(HelpBackupCard, L"「立即备份」把本作的存档复制到启动器旁的 savedata_backups 文件夹（2004 是 savedata_backups_ng2004），每份以日期时间命名。列表里是最近 3 份备份，「还原」用选中的那份替换现在的存档；更早的备份在「打开备份文件夹」里。\n\n"
    L"还原、导入、导出都不会删除任何存档：被替换的存档会先移到一份新的备份里。游戏运行中不能备份、还原、导入或导出。",
  L"\u201CBack up now\u201D copies the game\u2019s saves into the savedata_backups folder beside the launcher (savedata_backups_ng2004 for 2004), one dated folder "
    L"each. The 3 newest are listed; \u201CRestore\u201D replaces the saves in use with the chosen one (older backups are in "
    L"\u201COpen backups\u201D).\n\nRestoring, importing and exporting never delete a save: what is replaced is first moved "
    L"into a new backup. None of these runs while the game is running.")
X(HelpXreviveCard, L"xRevive 是另一个 PC 版移植器，用同样的 Xbox 存档格式，存档在它的游戏文件夹下 SaveData\\Ninja Gaiden_ Black\\HddData。"
    L"选择 xRevive 的游戏文件夹后，可以把那边的存档导入这里，或把这里的存档导出过去（已实测互通）。\n\n"
    L"被替换的一方都会先备份到这里的 savedata_backups，不会丢失。",
  L"xRevive is another PC port that uses the same Xbox save format, under its game folder\u2019s SaveData\\Ninja Gaiden_ "
    L"Black\\HddData. Choose xRevive\u2019s game folder to import its saves here or export these to it (tested to work both "
    L"ways).\n\nWhichever side is replaced is first backed up to savedata_backups here, so nothing is lost.")
X(HelpDisplayMode, L"窗口：带边框的窗口，可拖动、改大小。\n全屏：独占屏幕，按桌面的分辨率与刷新率显示。\n无边框：铺满屏幕的无边框窗口。\n延迟（读手柄到画面上屏）：集显 60 Hz 屏上无边框约 30 ms 最低（显卡直接驱动这台显示器时，画面直接翻页，不经桌面合成），窗口约 46 ms，全屏约 30–61 ms（每次运行可能不同）；RTX 3060 + G-SYNC 上全屏约 17 ms 最低（屏幕随帧刷新），无边框约 28 ms。笔记本混合模式下用独显（画面由集显输出）时，窗口模式每秒可能有一两次轻微卡顿（跨显卡复制画面，实测 75 秒重复 226 次，无边框 30、全屏 13）：建议用无边框或全屏，或打开独显直连。\n游戏中按 Alt+Enter 依次切换：窗口 → 无边框 → 窗口 → 全屏 → 窗口 …，无边框和全屏之间总隔着窗口；每次切换，画面右下角会提示当前模式和下一次 Alt+Enter 会切到哪里。退出游戏时记住最后的模式，以及循环进行到哪一步。\n\n性能：模式本身几乎没有影响。但渲染分辨率选「跟随窗口」时，画面越大（全屏、无边框）要画的像素越多，越吃显卡。",
  L"Window: a framed window you can move and resize.\nFullscreen: takes over the screen at the desktop\u2019s resolution and refresh rate.\nBorderless: a borderless window over the whole screen.\nLatency (the pad read to the picture on the screen): on integrated graphics at 60 Hz borderless about 30 ms, the least (when the graphics card drives that screen its frames flip straight to it, not through the desktop compositor), a window about 46 ms, fullscreen about 30-61 ms (it may differ from run to run); on an RTX 3060 with G-SYNC fullscreen about 17 ms, the least (the screen refreshes as frames come), borderless about 28 ms. On a laptop in hybrid mode rendering on the dedicated GPU (the integrated one drives the panel), a window may hitch once or twice a second (the picture copied across GPUs: 226 pictures shown twice in 75 s measured, borderless 30, fullscreen 13): use borderless or fullscreen, or the laptop’s dedicated-GPU-only mode.\nIn the game, Alt+Enter goes round: window \u2192 borderless \u2192 window \u2192 fullscreen \u2192 window \u2026, always a window between borderless and fullscreen; each switch shows the mode and where the next Alt+Enter goes at the picture\u2019s bottom right. The game keeps the last mode, and where it is in the round, when it quits.\n\nPerformance: the mode itself costs next to nothing. With the render resolution at \u201CWindow size\u201D, a bigger picture (fullscreen, borderless) means more pixels to draw and more GPU time.")
X(HelpAspect, L"画面的形状：16:9、16:10、21:9 宽屏，三种带鱼屏（64:27、43:18、12:5），4:3 原版，或「跟随显示器」。下方「窗口大小」的选项会跟着改变。\n"
    L"比 16:9 宽时游戏的 3D 视野左右变宽（上下不变），16:10 时左右略窄；HUD、文字、菜单、标题画面与片头视频保持 16:9 的比例："
    L"比 16:9 宽时放在中央、左右留黑边，16:10 时上下留黑边。比 16:9 宽的比例为实验性：商店、游戏结束等画面还没有逐一检查。\n"
    L"带鱼屏多数不正好是 21:9：5120×2160、2560×1080 选 64:27，3440×1440 选 43:18，3840×1600 选 12:5，3D 画面正好铺满；"
    L"「跟随显示器」按这台电脑主显示器的比例。\n\n"
    L"性能：同样的渲染倍数下，画面越宽像素越多（3× 时 16:9 为 2880×1440，21:9 为 3780×1440，多约 31%），稍吃显卡。",
  L"The picture\u2019s shape: 16:9, 16:10 or 21:9 widescreen, three ultrawide shapes (64:27, 43:18, 12:5), the original 4:3, "
    L"or \u201CMatch the monitor\u201D. The window sizes below follow it.\n"
    L"Wider than 16:9 the game\u2019s 3D view widens (the height stays), at 16:10 it is a little narrower; the HUD, text, "
    L"menus, the title screen and the intro movie keep a 16:9 shape: when wider in the centre with black at the sides, at "
    L"16:10 with black above and below. Shapes wider than 16:9 are experimental: screens such as the shop and game over "
    L"have not all been checked yet.\nMost ultrawides are not exactly 21:9: choose 64:27 for 5120\u00D72160 and "
    L"2560\u00D71080, 43:18 for 3440\u00D71440, 12:5 for 3840\u00D71600, and the 3D picture fills them; "
    L"\u201CMatch the monitor\u201D takes this PC\u2019s main monitor\u2019s shape.\n\n"
    L"Performance: at the same render scale a wider picture has more pixels (at 3\u00D7, 2880\u00D71440 for 16:9 and "
    L"3780\u00D71440 for 21:9, about 31% more): a little more GPU time.")
X(HelpWindowSize, L"窗口模式下游戏画面的大小。「自动」选能放进桌面可用区域（不含任务栏）九成以内的最大尺寸；比可用区域大的尺寸不能选。全屏与无边框按屏幕大小显示，不使用这一项（下面「全屏分辨率」选「窗口大小」时除外）。\n\n性能：只有渲染分辨率选「跟随窗口」时，窗口越大越吃显卡；其他情况下窗口大小只影响最后的缩放，几乎没有代价。",
  L"The picture\u2019s size in window mode. \u201CAuto\u201D picks the largest within 90% of the desktop\u2019s usable area (without the taskbar); sizes larger than that area cannot be chosen. Fullscreen and borderless use the screen\u2019s size instead (unless \u201CFullscreen size\u201D below is \u201CWindow size\u201D).\n\nPerformance: only with the render resolution at \u201CWindow size\u201D does a bigger window cost more GPU time; otherwise the window size only changes the final scaling, which costs next to nothing.")
X(HelpBrightness, L"把整个画面按比例调亮或调暗。它在游戏自己的亮度设定之上再调整，1.00 为不调整；调得太高时，亮的地方会过曝变白。\n\n性能：没有影响，这一步每帧本来就会做。",
  L"Makes the whole picture brighter or darker in proportion. It applies on top of the game\u2019s own brightness setting; 1.00 changes nothing. Set too high, bright areas wash out to white.\n\nPerformance: none; this step runs every frame anyway.")
X(HelpGamma, L"主要调整中间调与暗部，纯黑与纯白基本不变，适合「暗处看不清」的情况。它在游戏自己的亮度设定之上再调整，1.00 为不调整。\n\n性能：没有影响，这一步每帧本来就会做。",
  L"Mostly lifts or lowers the mid-tones and shadows; pure black and white stay as they are. Good when dark areas are hard to see. It applies on top of the game\u2019s own brightness setting; 1.00 changes nothing.\n\nPerformance: none; this step runs every frame anyway.")
X(HelpResolution, L"游戏 3D 画面实际画出来的像素数，画好后再缩放到窗口或屏幕。倍数是相对 Xbox 原版的 720×480；「跟随窗口」按窗口的实际像素来画。倍数越高，边缘越锐利、细节越清楚。\n\n性能：这是最影响性能的一项，像素数随倍数的平方增加（2× 是原版的 4 倍像素，4× 是 16 倍）。集成显卡（Iris Xe）实测：3× 流畅；6× 在简单画面还行；10× 几乎每帧都卡。低配电脑建议 2×–3×，独立显卡可以选更高。",
  L"How many pixels the game\u2019s 3D picture is drawn with before it is scaled to the window or screen. The scale is relative to the Xbox\u2019s 720\u00D7480; \u201CWindow size\u201D draws at the window\u2019s own pixels. Higher is sharper.\n\nPerformance: the setting that matters most. Pixels grow with the square of the scale (2\u00D7 is 4 times the pixels, 4\u00D7 16 times). Measured on integrated graphics (Iris Xe): 3\u00D7 runs smoothly, 6\u00D7 is fine in simple scenes, 10\u00D7 stutters almost every frame. Low-end machines: 2\u00D7\u20133\u00D7; a dedicated card can go higher.")
X(HelpShadowQuality, L"Ryu 等角色的影子所用阴影贴图的分辨率。低 = Xbox 原版 128×128，影子边缘有明显锯齿；中（默认）以上边缘平滑，高与极高只再细一点。\n\n性能：影响很小。集成显卡实测低 / 中 / 极高的平均帧时间是 10.1 / 9.3 / 9.6 毫秒，差别在测量误差之内。",
  L"The resolution of the shadow map behind the characters\u2019 shadows. Low = the Xbox\u2019s 128\u00D7128, with jagged shadow edges; medium (the default) and up are smooth, high and ultra only a little finer.\n\nPerformance: very small. Measured on integrated graphics: 10.1 / 9.3 / 9.6 ms a frame on average at low / medium / ultra, within measurement noise.")
X(HelpAntiAlias, L"让物体边缘的锯齿变平滑。\n\nFXAA（默认）：画面缩放到窗口之后按窗口大小做的一道柔化，几乎不耗性能。渲染画面达到窗口的 2 倍以上时，缩小本身就是超采样（每个屏幕像素取它覆盖的全部渲染像素的平均），FXAA 不再额外处理。\n\nMSAA 2×/4×/8×：多重采样，3D 画面的边缘在绘制时就每像素取多个采样，比 FXAA 清晰，不糊贴图。Direct3D 9 下显卡提供的最高就是 8×。和低渲染倍数（1×–2×）搭配效果最好；3× 以上的渲染本身已经超采样，再开 MSAA 差别很小、代价却随倍数变大。开 MSAA 时「填补模型接缝」不起作用。\n\n性能（集成显卡实测，第一章，帧时间中位数）：3× 渲染时关 6.1 毫秒、2× 5.7、4× 10.7、8× 23.8（游戏变慢）；1× 渲染时 8× 与关闭相同（4.65 毫秒）。",
  L"Smooths jagged edges.\n\nFXAA (the default): a filter at the window’s size after the picture is scaled to it, almost free. When the 3D picture is at least twice the window’s size, the scaling down is supersampling by itself (each window pixel is the average of every rendered pixel it covers) and FXAA is not applied.\n\nMSAA 2×/4×/8×: multisampling: the 3D picture’s edges are drawn with several samples a pixel, sharper than FXAA and without blurring textures. 8× is the most graphics cards offer under Direct3D 9. It suits a low render scale (1×–2×) best; from 3× the rendering is already supersampled, so MSAA adds little and costs more the higher it goes. Seam fill does nothing while MSAA is on.\n\nPerformance (integrated GPU, chapter 1, median frame time): at 3× render scale off 6.1 ms, 2× 5.7, 4× 10.7, 8× 23.8 (the game slows down); at 1×, 8× costs nothing (4.65 ms).")
X(HelpVSync, L"只在「独占全屏」下起作用：等显示器刷新时才换画面，防止画面横向撕裂。窗口和无边框全屏的画面由 Windows 桌面合成显示，本来就不会撕裂，这时这一项不起作用。\n\n"
    L"关闭时延迟最低，仍会撕裂；在 60 Hz 一类的屏幕上，撕裂线被放在刷新的间隙或画面最上、最下的边缘，画面中间基本看不到。"
    L"「全屏时用 60 Hz」在独占全屏下、「低延迟呈现」都要打开这一项才起作用。\n\n性能：独占全屏下实测几乎没有代价（第一关同一段路的游戏速度）：集显 60 Hz 屏幕 96.9%（关闭时 97.0%），集显 165 Hz 96.6%（关闭时 96.6%），独显 60 Hz 97.1%（关闭时 97.1%）。",
  L"Works only in exclusive fullscreen: the picture changes only when the display refreshes, so it never tears horizontally. In a window or borderless fullscreen Windows' desktop compositor shows the picture and it never tears anyway; this setting does nothing there.\n\n"
    L"Off gives the least lag and still tears; on a 60 Hz-class screen the tear is put between refreshes or at the very top or bottom of the picture, hardly ever in the middle. "
    L"\"60 Hz in fullscreen\" in exclusive fullscreen, and \"Low-latency present\", work only with this on.\n\nPerformance: measured at almost no cost in exclusive fullscreen (game speed over the same stretch of chapter 1): integrated GPU at 60 Hz 96.9% (97.0% off), at 165 Hz 96.6% (96.6% off), dedicated GPU at 60 Hz 97.1% (97.1% off).")
X(HelpSeamFill, L"把模型拼接处在高渲染倍数下露出的细小裂缝补起来（由周围的颜色填上）。在本游戏中实测作用很小：第 1 章一帧只改了约 415 万像素中的 72 个，放大也看不出差别。默认关闭；只有接缝明显时才开（MSAA 开启时无效）。\n\n渲染画面达到窗口的 3 倍以上时，一条裂缝缩小后最多只占屏幕像素的三分之一，会被平均掉，这一项自动不做。\n\n性能：影响很小。",
  L"Fills the hairline cracks that open where model pieces meet at high render scales (with the colour around them). In this game it does very little: one chapter-1 frame had 72 of about 4.1 million pixels changed, invisible even zoomed in. Off by default; turn it on only if cracks are visible (MSAA makes it do nothing).\n\nWhen the 3D picture is at least three times the window’s size, a crack is a third of a window pixel at most once scaled down and is averaged away; this step is then skipped.\n\nPerformance: very small.")
X(HelpEffectsNative, L"光晕、灯光、模糊这些特效原本画在 320×240、160×120 之类的小缓冲区里。默认（关）把它们和画面一起放大并平滑；打开则保持 Xbox 原来的大小，光晕更柔、颗粒更粗，更接近原版主机的样子。\n\n性能：影响很小，打开反而稍省。集成显卡实测平均帧时间 7.97 对 7.63 毫秒，差别在测量误差内。",
  L"Glow, light and blur effects are drawn into small buffers (320\u00D7240, 160\u00D7120 and so on). Off (the default) scales them with the picture and smooths them; on keeps them at the Xbox\u2019s size: softer, coarser glows, closer to the original console.\n\nPerformance: very small; on is slightly cheaper. Measured on integrated graphics: 7.63 against 7.97 ms a frame on average, within measurement noise.")
X(HelpPerfHud, L"在游戏画面右上角显示：帧率、显卡与 CPU 的名称和使用率（CPU 另外列出游戏本身的占用）、内存、磁盘。\n\n性能：几乎没有影响。实测每帧只多 0.02 毫秒；读取这些数据在一个最低优先级的后台线程里，每秒一次，每次约 2–3 毫秒。",
  L"Shows in the game\u2019s top-right corner: frame rate, the graphics card and processor with their use (the processor also the game\u2019s own share), memory and disk.\n\nPerformance: next to none. Measured: 0.02 ms a frame; the figures are read on a lowest-priority thread once a second, about 2\u20133 ms each time.")
X(HelpGpuCard, L"选择游戏用哪张显卡（Windows「图形设置」里按程序指定的偏好）。列表只列出能选到的卡；默认是高性能那张。\n\n性能：独立显卡通常快很多，但在笔记本上更耗电、更热；集成显卡省电，但高渲染倍数时容易卡。",
  L"Which graphics card the game uses (Windows\u2019 per-program graphics preference). Only the cards that can be chosen are listed; the default is the high-performance one.\n\nPerformance: a dedicated card is usually much faster but uses more power and runs hotter on a laptop; integrated graphics saves power but stutters sooner at high render scales.")
X(OnlineCard, L"联网（Insignia）",
  L"Online (Insignia)")
X(OnlineNotThisGame,
  L"这一作原版没有 Xbox Live，不能联网。下面的主机和 DNS 是各作共用的，也可以在这里管理。",
  L"This game had no Xbox Live and cannot go online. The console and DNS below are shared by the games, and can be managed here too.")
X(OnlineSwitch, L"联网",
  L"Online")
X(OnlineEeprom, L"xemu EEPROM",
  L"xemu EEPROM")
X(OnlineHdd, L"xemu 硬盘镜像",
  L"xemu hard disk")
X(OnlineStatus, L"可导入的账号",
  L"To import")
X(OnlineFilesNone, L"导入用：选 xemu 里注册过 Insignia 的 EEPROM 和硬盘镜像",
  L"To import: the EEPROM and hard disk registered in xemu")
X(OnlineEepromBad, L"EEPROM 无效（不是 Xbox 的 EEPROM 文件？）",
  L"The EEPROM is not valid (not an Xbox EEPROM file?)")
X(OnlineEepromUnreadable, L"读不到 EEPROM 文件",
  L"Cannot read the EEPROM file")
X(OnlineHddBad, L"读不了硬盘镜像：",
  L"Cannot read the hard disk image: ")
X(OnlineNotRegistered, L"这台 xemu 主机没联网注册过，没有可导入的账号",
  L"This xemu console was never registered to play online: nothing to import")
X(OnlineXemu, L"xemu 正在运行：开始游戏前请关掉它（同一台主机不能同时登录两次）",
  L"xemu is running: close it before playing (one console cannot sign in twice)")
X(OnlineCheckFailed, L"检查不了（找不到游戏程序？）",
  L"Cannot check (is the game program missing?)")
X(OnlineFilter, L"Xbox 文件",
  L"Xbox files")
X(DnsCard, L"DNS",
  L"DNS")
X(DnsConsole, L"当前 DNS",
  L"DNS in use")
X(DnsAuto, L"自动  ",
  L"Automatic  ")
X(DnsManual, L"手动  ",
  L"Manual  ")
X(DnsMode, L"查询方式",
  L"Lookups")
X(DnsInsignia, L"Insignia 公网 DNS",
  L"Insignia public DNS")
X(DnsByConsole, L"本地 InsigniaDNS.exe",
  L"Local InsigniaDNS.exe")
X(DnsInsigniaNote, L"推荐：Insignia 架在网上的服务器，不用装任何程序。",
  L"Recommended: Insignia’s server on the internet; nothing to run.")
X(DnsConsoleNote, L"开着代理 TUN 时用：查询转给下面这台运行 InsigniaDNS.exe 的电脑。",
  L"With a proxy’s TUN on: lookups go to the PC below, running the InsigniaDNS.exe program.")
X(NetCheck, L"检查网络",
  L"Check network")
X(NetChecking, L"正在检查…",
  L"Checking…")
X(NetOk, L"✓ DNS 正常：AS.XBOXLIVE.COM → ",
  L"✓ DNS works: AS.XBOXLIVE.COM → ")
X(NetFake, L"DNS 被代理的 TUN 截走（回答 %s）：办法见 DNS 旁的「?」",
  L"A proxy’s TUN captures DNS (answer %s): see the “?” by DNS")
X(NetSilent, L"%s 没有回应：检查网络",
  L"%s does not answer: check the network")
X(NetSilentPc, L"%s 没有回应：那台电脑上 InsigniaDNS.exe 开着吗？",
  L"%s does not answer: is InsigniaDNS.exe running on that PC?")
X(NetNoAddr, L"DNS 有回答，但没有 AS.XBOXLIVE.COM 的地址",
  L"DNS answered without an address for AS.XBOXLIVE.COM")
X(LoginCard, L"登录",
  L"Signing in")
X(LoginHow, L"进游戏后：黑之章选主菜单「排行榜」，2004 选「MASTER NINJA TOURNAMENT」，再选自己的玩家代号。还没有账号：看「注册步骤」，在 xemu 里或直接在移植版里注册。",
  L"In the game: Ranking on Black’s main menu, MASTER NINJA TOURNAMENT in 2004, then your gamertag. No account yet: see How to register (in xemu, or right here in the port).")
X(InsigniaSite, L"Insignia 官网",
  L"Insignia website")
X(ResetOnline, L"联网关闭，DNS 查询方式改回「Insignia 公网 DNS」。选好的 EEPROM 与硬盘镜像保留。",
  L"Online off and lookups back to Insignia’s public DNS. The chosen EEPROM and hard disk image stay.")
X(HelpOnline, L"用你自己的 Insignia 账号在游戏里登录、查看真实榜单：黑之章在主菜单「排行榜」，2004 在「MASTER NINJA TOURNAMENT」（忍者大师锦标赛）：第一次要先在游戏的 OPTIONS 里选国家；还没装游戏更新时，游戏会提示下载，也可以在「安装」页装好。游戏用的是存档目录里的主机身份（online_eeprom.bin）和账号（online_accounts.bin），有两种来源：在本页「新建主机」再「注册主机」；或点「从 xemu 导入」，复制你在 xemu 里注册好的那台主机和它的账号（以后在 xemu 里新建了账号，再导入一次就会补进来，本机已有的账号不受影响；xemu 的文件只读，不会被修改，也不会上传到别处）。\n\n存档目录里的 online_eeprom.bin 就是你的主机身份：不要把它发给别人。\n\n默认关闭；关闭时游戏看不到网络，和以前完全一样。用的是从 xemu 导入的主机时，xemu 在运行就不会开联网，因为同一台主机不能同时登录两次；本机新建的主机不受影响。\n\n性能：集成显卡黑之章第 1 章实测，开与关都是 97.7% 的游戏速度，网络只在进入这些菜单后才启动。\n\n" UPDATE_FAILED_ZH,
  L"Sign in with your own Insignia account in the game and see the real leaderboards: Black’s Ranking menu, or MASTER NINJA TOURNAMENT in 2004 (choose your country in its OPTIONS first; without the game’s update it offers to download it, or install it on the Install page). The game uses the console identity (online_eeprom.bin) and accounts (online_accounts.bin) in the save folder, from either of two places: New console, then Register, on this page; or Import, which copies the console you registered in xemu and its accounts (accounts you make in xemu later come over with another Import, the ones here stay as they are; xemu’s files are only read, never changed or sent anywhere).\n\nonline_eeprom.bin in the save folder is your console’s identity: do not give it to anyone.\n\nOff by default; off, the game sees no network, exactly as before. With a console imported from xemu, the port stays offline while xemu runs, since one console cannot sign in twice; a console made here is not affected.\n\nPerformance: measured on integrated graphics in chapter 1 of Black, 97.7% game speed both on and off; the network only starts once you open those menus.\n\n" UPDATE_FAILED_EN)
X(HelpDns, L"游戏登录前要先用 DNS 查到 Insignia 服务器的地址。下面两个名字很像，但不是一回事：\n"
    L"· Insignia 公网 DNS：Insignia 架在网上的 DNS 服务器（46.101.64.175），什么都不用装。\n"
    L"· 本地 InsigniaDNS.exe：从 Insignia 下载、在你电脑上运行的小程序，在这台电脑的局域网地址（如 192.168.x.x）上回答查询，127.0.0.1 不行。\n\n"
    L"查询方式选「Insignia 公网 DNS」（推荐）：所有查询都转给它，不用开 InsigniaDNS.exe，也不管 xemu 里怎么设定。\n\n"
    L"选「本地 InsigniaDNS.exe」：所有查询转给一台运行它的电脑，地址在这里填（「找本机」自动找）；换了电脑或网络只要改这里。\n\n"
    L"开着代理（Clash 等）的 TUN 时，公网 DNS 会被截走（「检查网络」答出 198.18.x.x / 198.19.x.x）。办法：先关 TUN，启动 InsigniaDNS.exe，再开 TUN，然后选「本地 InsigniaDNS.exe」。或者直接关掉 TUN。",
  L"Before signing in the game looks up Insignia’s servers through DNS. Two things have nearly the same name:\n"
    L"· Insignia’s public DNS: Insignia’s DNS server on the internet (46.101.64.175); nothing to install.\n"
    L"· Local InsigniaDNS.exe: a small program from Insignia running on your PC; it answers on that PC’s LAN address (such as 192.168.x.x), not on 127.0.0.1.\n\n"
    L"“Insignia public DNS” (recommended): every lookup goes to it, with no InsigniaDNS.exe and whatever xemu was set to.\n\n"
    L"“Local InsigniaDNS.exe”: every lookup goes to a PC running it, at the address entered here (“This PC” finds it); on another PC or network, change it here.\n\n"
    L"With a proxy’s (Clash etc.) TUN on, public DNS is captured (Check network answers 198.18.x.x / 198.19.x.x). Turn TUN off, start InsigniaDNS.exe, turn TUN back on, then choose “Local InsigniaDNS.exe”. Or just turn TUN off.")
X(ChooseFile, L"选择文件…",
  L"Choose file…")
X(DnsAddr, L"InsigniaDNS.exe 地址",
  L"InsigniaDNS.exe address")
X(DnsAddrHint, L"点这里填地址",
  L"Click to enter")
X(DnsFind, L"找本机",
  L"This PC")
X(DnsFound, L"✓ 找到本机正在运行的 InsigniaDNS.exe",
  L"✓ InsigniaDNS.exe is running on this PC")
X(DnsFoundNoListener, L"本机没有在运行的 InsigniaDNS.exe，先填了本机地址：记得打开它",
  L"No InsigniaDNS.exe running here; this PC’s address is filled in: start it")
X(DnsFindNone, L"找不到本机的网络地址",
  L"No network address found for this PC")
X(DnsAddrBad, L"地址格式不对，例如 192.168.1.10",
  L"Not an address, e.g. 192.168.1.10")
X(DnsInsigniaOwn, L"（Insignia 公网 DNS）",
  L" (Insignia’s public DNS)")
X(DnsPc, L"（本地 InsigniaDNS.exe）",
  L" (local InsigniaDNS.exe)")
X(DnsFallback, L"（还没填 InsigniaDNS.exe 地址，先用 Insignia 公网 DNS）",
  L" (no InsigniaDNS.exe address yet: Insignia’s public DNS for now)")
X(DnsLegacy, L"（xemu 主机设定里的）",
  L" (from the console’s setting in xemu)")
X(RegisterSteps, L"注册步骤",
  L"How to register") // the sign-in card's button and its panel: registering in xemu, step by step
X(RegisterTitle, L"注册 Insignia（只需一次）",
  L"Registering with Insignia (once)")
X(HelpRegister, L"两种方式，选一种。\n\n"
    L"■ 方式一：已经在 xemu 里注册过 Insignia\n"
    L"1. 关掉 xemu。\n"
    L"2. 在「xemu EEPROM」「xemu 硬盘镜像」两行选 xemu 用的文件（如 eeprom.bin、xbox_hdd.qcow2，位置在 xemu 设置的「系统」页）。建议先备份这两个文件。\n"
    L"3. 点「从 xemu 导入」。「本机账号」一行显示已注册和你的玩家代号就完成了。以后在 xemu 里新建了账号，再导入一次就会补进来，本机已有的不受影响。\n\n"
    L"■ 方式二：不用 xemu，直接在移植版里注册\n"
    L"要准备两样东西：Insignia 的注册程序 Insignia-Setup.iso（Insignia 官网免费下载）；以及微软的 Xbox 仪表盘（升级到 Insignia 要求的 5960 版），移植版从中取出 Xbox Live 仪表盘，它是微软的文件，移植版不能附带。仪表盘可以来自：装过官方仪表盘的 xemu 硬盘镜像（xbox_hdd.qcow2，不必注册过）；从自己的 Xbox 导出的硬盘镜像；或用 FTP 从改机 Xbox 拷出的整个 C 盘（选其中的 xboxdash.xbe）。xemu 官网的预制硬盘镜像没有微软仪表盘，不能用。\n"
    L"1. 点「新建主机」：生成一台新的 Xbox 主机，保存在存档目录里。\n"
    L"2. 点「注册主机」，第一次会让你选 Insignia-Setup.iso。注册程序打开后约 18 秒才能操作；选「Register Xbox」，看到 “Your Xbox was successfully registered” 后选「Quit Setup Assistant」退出。\n"
    L"3. 点「Xbox Live 仪表盘」，第一次会让你选上面说的硬盘镜像（或拷出的 C 盘里的 xboxdash.xbe）。进入后选「NETWORK SETUP」做一次连接测试，主机账户在这一步建立。开着代理（Clash 等）的 TUN 时这一步会失败：DNS 改用「本地 InsigniaDNS.exe」或关掉 TUN。\n"
    L"4. 在 insignia.live 首页填邮箱申请订阅码，订阅码会发到邮箱。\n"
    L"5. 在仪表盘选「NEW ACCOUNT」：选国家、取玩家代号、填订阅码。服务免费；到信用卡一步按官网说明填测试卡号 4111 1111 1111 1111 和假资料，不要填真卡；账单邮箱要和申请订阅码时一样。最后设一个通行码。\n"
    L"6. 退出仪表盘（BACK 退到底，或直接关窗口）。「本机账号」一行显示你的玩家代号就完成了。\n\n"
    L"删除账号：「本机账号」每个玩家代号右边的「删除」把它从这台主机拿掉（七作共用这台主机）；玩家代号还在 Insignia 上，以后可以用「ACCOUNT MANAGEMENT」找回。\n\n"
    L"两种方式都不用改仪表盘里的 DNS：移植版会把查询转给下面「DNS」卡片选的服务器。具体操作以 Insignia 官网和它的 Discord 为准。",
  L"Two ways; pick one.\n\n"
    L"\u25A0 1. Registered with Insignia in xemu already\n"
    L"1. Close xemu.\n"
    L"2. Choose xemu\u2019s files in the xemu EEPROM and xemu hard disk rows (e.g. eeprom.bin and xbox_hdd.qcow2; xemu\u2019s System settings show where they are). Back them up first.\n"
    L"3. Press Import. The Accounts here row then shows registered and your gamertag. Accounts you make in xemu later come over with another Import; the ones here stay as they are.\n\n"
    L"\u25A0 2. Without xemu, in the port\n"
    L"You need two things: Insignia's Setup Assistant, Insignia-Setup.iso (free on Insignia's website), and Microsoft's Xbox dashboard (updated to 5960, as Insignia asks): the port takes the Xbox Live dashboard from it, as it is Microsoft's and cannot come with the port. It can come from an xemu hard disk image with the official dashboard (xbox_hdd.qcow2, registered or not), an image of your own Xbox's disk, or a copy of a modded Xbox's whole C: taken by FTP (choose its xboxdash.xbe). The ready-made image on xemu's website has no Microsoft dashboard and does not work.\n"
    L"1. Press New console: the port makes a new Xbox console in the save folder.\n"
    L"2. Press Register; the first time it asks for Insignia-Setup.iso. The Setup Assistant takes about 18 seconds before it answers the pad; choose Register Xbox, and after \u201CYour Xbox was successfully registered\u201D choose Quit Setup Assistant.\n"
    L"3. Press Xbox Live; the first time it asks for the hard disk image above (or the xboxdash.xbe in a copy of C:). In the dashboard choose NETWORK SETUP and run the connection test: it makes the console\u2019s machine account. With a proxy\u2019s (Clash etc.) TUN on this step fails: use \u201cLocal InsigniaDNS.exe\u201d or turn TUN off.\n"
    L"4. Enter your email on insignia.live to get a subscription code; it is emailed to you.\n"
    L"5. In the dashboard choose NEW ACCOUNT: country, gamertag, the code. The service is free: at the card step use the test card 4111 1111 1111 1111 and made-up details as the site says, never a real card; the billing email must be the one you got the code with. Last, set a pass code.\n"
    L"6. Leave the dashboard (BACK all the way, or close its window). The Accounts here row then shows your gamertag.\n\n"
    L"Deleting an account: Delete beside a gamertag in the Accounts row takes it off this console (the seven games share it); the gamertag stays on Insignia and can be recovered later with ACCOUNT MANAGEMENT.\n\n"
    L"Neither way needs the dashboard\u2019s DNS setting changed: the port sends every lookup to the server chosen in the DNS card below. For the details, Insignia\u2019s site and Discord have the last word.")
X(SponsorTitle, L"请作者喝杯奶茶",
  L"Buy the author a milk tea") // the Support page
X(SponsorText, L"《黑之章》的中文汉化、飓风补丁，还有这个 PC 原生移植版（黑之章和《忍者龙剑传》2004），都是我做的。移植版从拆解原版程序做起，画面、声音、存档、联网，到最近修好的手柄震动，一点点接到了 PC 上。它们都免费，以后也一直免费，赞不赞助都不影响你玩到的任何内容。\n\n"
    L"如果它让你又一次握起了龙剑，觉得值一杯奶茶，扫下面任意一个码就好（微信、支付宝）。转账时请备注姓名或昵称，好让我知道这份心意来自谁。\n\n"
    L"不方便也完全没关系：玩得开心，遇到问题告诉我，一样是在帮它变得更好。",
  L"The Chinese translation of Ninja Gaiden Black, the Hurricane patch and this native PC port (Ninja Gaiden Black and Ninja Gaiden 2004) are all my work. The port was built up from the original program piece by piece: graphics, sound, saves, online play, and lately the controller’s rumble. All of it is free and will stay free; nothing in it depends on a donation.\n\n"
    L"If it put the Dragon Sword back in your hands and feels worth a milk tea, either code below works (WeChat Pay, Alipay). Please put your name or nickname in the note, so I know who it came from.\n\n"
    L"If not, that is perfectly fine: enjoy the game, and tell me about anything that goes wrong. That helps just as much.")
X(AspectMonitorNote, L"跟随显示器（3D 画面铺满这台显示器）",
  L"Match the monitor (the 3D picture fills it)") // the shape list's last row: the monitor's own shape (main.cpp init_monitor_aspect)
X(AspectMonitorOff, L"跟随显示器：超出支持范围（1.5:1 到 2.5:1）",
  L"Match the monitor: outside 1.5:1 to 2.5:1")
X(AspectMonitorBox, L"跟随显示器",
  L"Monitor") // the closed box with it chosen
X(SizeScreen, L"跟随屏幕",
  L"The screen") // the window size box in fullscreen / borderless
X(TooLargeBorderless, L"超出屏幕：选无边框可铺满",
  L"Larger than the screen: borderless fills it") // the screen's own size in window mode
X(Aspect6427Note, L"带鱼屏 5120×2160、2560×1080",
  L"Ultrawide 5120\u00D72160, 2560\u00D71080") // the ultrawide shapes in the shape list
X(Aspect4318Note, L"带鱼屏 3440×1440",
  L"Ultrawide 3440\u00D71440")
X(Aspect125Note, L"带鱼屏 3840×1600",
  L"Ultrawide 3840\u00D71600")
X(SavesDoneNoneMoved, L"完成。原来没有存档，所以没有移走任何东西。",
  L"Done. There were no saves there, so nothing was moved.") // a restore / import / export where nothing was there to move away
X(FsRes, L"全屏分辨率",
  L"Fullscreen size") // Display: fullscreen and borderless at the screen's size or at the window size
X(FsAtWindow, L"窗口大小",
  L"Window size")
X(FsResNote, L"配置较低时选它：画面按窗口大小输出再放大，更省显卡",
  L"For slow machines: shown at the window size, scaled up")
X(HelpFsRes, L"全屏与无边框时画面按多大的分辨率输出。\n「跟随屏幕」（默认）：按屏幕的分辨率输出，最清晰。\n「窗口大小」：按上面「窗口大小」选的尺寸输出（保持屏幕的比例，不会变形），再放大到整个屏幕，画面会软一些，但显卡要处理的像素少。无边框时由系统放大，全屏（独占）时由显卡在交给显示器前放大，都不切换显示器的分辨率。窗口大小不小于屏幕时没有区别。\n\n性能：给配置较低的电脑用。省下的是每帧最后几道全屏处理（伽马、抗锯齿、接缝填补）；「图形」页的渲染分辨率选「跟随窗口」时，3D 画面本身也按这个尺寸画，省得更多。屏幕越大（2K、4K）省得越多。想减轻显卡负担，先调低「图形」页的渲染分辨率，效果最明显。",
  L"The resolution the picture is shown at in fullscreen and borderless.\n\u201CThe screen\u201D (default): the screen\u2019s own, the sharpest.\n\u201CWindow size\u201D: the window size chosen above (kept at the screen\u2019s shape, so nothing is stretched), scaled up to the whole screen: a little softer, but fewer pixels for the graphics card. Borderless, Windows scales it; in (exclusive) fullscreen the graphics card scales it before the display shows it. The display\u2019s resolution is not changed. With a window size no smaller than the screen nothing changes.\n\nPerformance: for slow machines. It saves the last full-screen passes of each frame (gamma, anti-aliasing, seam fill); with the render resolution at \u201CWindow size\u201D on the Graphics page the 3D picture itself is drawn at this size too, saving more. The larger the screen (1440p, 4K), the more it saves. To lighten the load, lower the render resolution on the Graphics page first: that matters most.")
X(WindowFsRes, L"全屏与无边框也按这个大小输出，再放大到整个屏幕。",
  L"Fullscreen and borderless show the picture at this size too, scaled up to the screen.") // the window size list's note with fullscreen_res = window
// the Ninja Gaiden 2004 module
X(ModuleBlack, L"黑之章",
  L"Black")
X(ModuleNg04, L"2004",
  L"2004")
X(TitleNg04, L"忍者龙剑传",
  L"NINJA GAIDEN")
X(SubtitleNg04, L"PC 原生移植 · 2004 原版，装上飓风包可打忍者大师锦标赛",
  L"Native PC port \u00B7 the 2004 original; with the Hurricane Packs, the Master Ninja Tournament")
X(GameCheckedNg04, L"已核对：忍者龙剑传（2004）光盘版（default.xbe 与 2 个附带程序）",
  L"Checked: Ninja Gaiden (2004), the disc (default.xbe and 2 bundled programs)")
X(GameCheckedNg04Eu, L"已核对：忍者龙剑传（2004）欧版光盘（default.xbe 与 2 个附带程序）",
  L"Checked: Ninja Gaiden (2004), the European disc (default.xbe and 2 bundled programs)")
X(GameCheckedNg04JpDemo, L"已核对：忍者龙剑传（2004）日版店头体验版（default.xbe，没有附带程序）",
  L"Checked: Ninja Gaiden (2004), the Japanese shop demo (default.xbe, no bundled programs)")
X(GameIsNg04, L"这是忍者龙剑传（2004）：请在左上角选「忍者龙剑传」，再点「2004」",
  L"This is Ninja Gaiden (2004): choose Ninja Gaiden at the top left, then 2004")
X(GameIsBlack, L"这是黑之章：请在左上角选「忍者龙剑传」，再点「黑之章」",
  L"This is Ninja Gaiden Black: choose Ninja Gaiden at the top left, then Black")
X(DlcCard, L"飓风包（可选）",
  L"Hurricane Packs (optional)")
X(DlcFolder, L"安装包",
  L"Installer")
X(DlcInstall, L"安装飓风包",
  L"Install")
X(DlcNone, L"未安装：运行光盘原版 %ls",
  L"Not installed: the disc\u2019s %ls runs") // %ls: the disc's version (US 1.02, European 1.10)
X(DlcNeedGame, L"请先在上方安装 2004 游戏：飓风包要按光盘地区装对应的更新。",
  L"Install the 2004 game above first: the packs bring the update of its region.")
X(DlcHave, L"已安装：",
  L"Installed: ")
X(DlcUpdate, L"美版更新 1.06",
  L"US update 1.06")
X(DlcUpdateEu, L"欧版更新 1.14",
  L"EU update 1.14")
X(DlcUpdateUnknown, L"更新（不认识的版本）",
  L"an update (a build the port does not know)")
X(DlcUpdateNotOurs, L"（非当前光盘的，不运行）",
  L" (not this disc\u2019s)")
X(DlcPack1, L"飓风包 1",
  L"Hurricane Pack 1")
X(DlcPack2, L"飓风包 2",
  L"Hurricane Pack 2")
X(DlcDone, L"飓风包已安装。开始游戏时会自动运行%s。",
  L"Installed. The game now starts with the %s.")
X(DlcDonePacksOnly, L"飓风包已安装（安装包里没有当前光盘的更新：联网开始游戏时自己更新）",
  L"Packs installed (no update for this disc in it: the game updates itself online)")
X(DlcDemo, L"体验版没有联网与追加内容",
  L"The demo has no online play or extra content")
X(DlcChooseFolder, L"选择文件夹…",
  L"Choose folder\u2026")
X(DlcFailed, L"安装失败：",
  L"Could not install: ")
X(DlcNotInstaller, L"这里没有飓风包安装包的内容（第一版 content\\$u、$c，或第二版 content\\uNTSC、uPAL、c）。",
  L"No Hurricane Packs installer here (the first: content\\$u and $c; the second: content\\uNTSC, uPAL and c).")
X(DlcIsGame, L"这是游戏镜像，不是飓风包安装包：请在上面的「从镜像安装」里选择它。",
  L"That is a game image, not the packs installer: pick it under Install from a disc image.")
X(HelpDlc, L"飓风包是 2004 年在 Xbox Live 上免费发布的追加内容（新关卡、新敌人、新武器与服装），配合「忍者大师锦标赛」，并带着游戏的更新版（美版 1.06、欧版 1.14）。\n\n先在上方装好 2004 游戏（美版或欧版光盘）：安装包里的更新按光盘地区选，没有游戏时不能安装。\n\n支持两种安装包：\n\u2022 「Ninja Gaiden DLC Installer」（第一版）：解压后点「选择文件夹…」选它（或里面的「content」）。只带美版更新 1.06。\n\u2022 「Ninja Gaiden DLC」（第二版，Downloadable Content Installer v2；也有做成镜像的「Ninja Gaiden UPD&DLC」）：选解压出来的文件夹，或者点「选择镜像…」直接选 .iso，不用解压。带美版 1.06、欧版 1.14 两个更新，以及飓风包 1、2 和三条锦标赛通知。\n\n然后点「安装飓风包」。它会装进存档所在的 Xbox 硬盘（TDATA\\54430003），和真机一样。只装当前光盘自己的更新（美版装 1.06，欧版装 1.14），另一个版本的不装；飓风包内容两个版本通用。\n\n装了：开始游戏时自动运行更新版；游戏每次启动时会按本机密钥给飓风包签名，所以不会提示「内容损坏」。锦标赛菜单需要联网：先在「联网」页配好 Insignia。\n\n没装：运行光盘原版（美版 1.02、欧版 1.10），可以正常单机游玩。欧版用第一版安装包时只装上飓风包；美版联网进入锦标赛时会提示更新到 1.06，欧版联网开始游戏时会自己更新到 1.14（和原机一样），飓风包也可以在锦标赛的「NEW NOTICE!」里联网下载。\n\n日版店头体验版没有联网与追加内容，不用安装。\n\n" UPDATE_FAILED_ZH,
  L"The Hurricane Packs were free downloads on Xbox Live in 2004 (new stages, enemies, weapons and costumes), played in the Master Ninja Tournament; they come with the game\u2019s update (US 1.06, European 1.14).\n\nInstall the 2004 game above first (the US or the European disc): the installer\u2019s update is chosen by the disc\u2019s region, so without the game nothing installs.\n\nTwo installers work:\n\u2022 \u201CNinja Gaiden DLC Installer\u201D (the first): extract it, then pick it (or the \u201Ccontent\u201D inside) with \u201CChoose folder\u201D. It has the US update 1.06 only.\n\u2022 \u201CNinja Gaiden DLC\u201D (the second, Downloadable Content Installer v2; also as the image \u201CNinja Gaiden UPD&DLC\u201D): pick the extracted folder, or pick the .iso itself with \u201CChoose image\u201D, no extracting. It has both updates (US 1.06, European 1.14), Hurricane Packs 1 and 2 and three tournament notices.\n\nThen press Install. They go onto the Xbox hard disk with the saves (TDATA\\54430003), as on the console. Only the installed disc\u2019s own update goes on (the US disc 1.06, the European 1.14), never the other one; the packs serve both.\n\nInstalled: the game starts with the update, and signs the packs for this console each time it starts, so they are not \u201Cdamaged\u201D. The tournament needs online play: set up Insignia on the Online page first.\n\nNot installed: the disc\u2019s own version runs (US 1.02, European 1.10), fine for playing on your own. With the first installer the European disc gets the packs only. Online, the US disc offers the update to 1.06 on entering the tournament and the European one updates itself to 1.14 when it starts (as on the console), and the packs also download in the tournament\u2019s \u201CNEW NOTICE!\u201D.\n\nThe Japanese shop demo has no online play and no extra content: nothing to install.\n\n" UPDATE_FAILED_EN)
X(HelpFromImageNg04, L"选择你自己的《忍者龙剑传》（2004，初代 Xbox）光盘镜像（.iso）。extract-xiso 做的精简镜像和完整的 redump 镜像都可以。\n\n选择后先在镜像里核对 default.xbe 与 2 个附带程序（SFC 三部曲，日版、美版各一）的 SHA-256，这时还不写任何文件；日版店头体验版（redump 镜像约 7.8 GB，实际文件约 0.9 GB）只有 default.xbe。不是支持的版本、黑之章的镜像或飓风包安装镜像会直接说明，不能安装（飓风包在下方「飓风包」卡片里装）。\n\n安装会把镜像里的全部文件（约 5.9 GB）写到下方「游戏安装路径」的文件夹（默认是启动器旁边的 game_ng04，和黑之章分开），写完后再核对一次。\n\n安装中可以随时取消；核对通过后，可以把镜像移到回收站来节省空间。",
  L"Choose your own disc image (.iso) of NINJA GAIDEN (2004, the original Xbox). Both an extract-xiso image and a full redump image will do.\n\nOnce chosen, the SHA-256 of default.xbe and the 2 bundled programs (the SNES trilogy, a Japanese and a US build) is checked inside the image, before anything is written; the Japanese shop demo (a 7.8 GB redump image, about 0.9 GB of files) has default.xbe only. Another build, a Black image or the Hurricane Packs installer is named and cannot be installed (the packs go in the Hurricane Packs card below).\n\nInstalling writes every file of the image (about 5.9 GB) to the game folder below (by default game_ng04 next to the launcher, apart from Black) and checks them once more.\n\nYou can cancel at any time; once the check passes you can move the image to the Recycle Bin.")
X(NoXreviveNg04, L"xRevive 导入导出只用于黑之章。",
  L"xRevive import and export are for Black only.")
// the Saves page: re-signing
X(ResignBtn, L"一键重签",
  L"Re-sign saves")
X(AskResignTitle, L"一键重签存档？",
  L"Re-sign the saves?")
X(AskResign, L"把当前游戏的存档重新签名成这台电脑的，让「另一台 Xbox / xemu / 别的玩家」的存档，以及旧版本开着联网时存的档，都能正常读取（不再显示 Damaged Game、「无法读取游戏设定」）。\n\n只改签名对不上的文件，游戏进度不变。死或生 Ultimate 的玩家档案（ups.dat）还用做档那台主机的网卡地址加了密：要先找出那个地址，再换成这台电脑的，每份档案约十几秒到两分钟。改之前会先把当前存档完整备份一份（备份列表里标「重签前」），随时可以还原。",
  L"Signs the current game\u2019s saves for this PC again, so saves from another Xbox, from xemu or from another player, and those made with online play on in earlier versions, load (no more Damaged Game or \u201CUnable to load game settings\u201D).\n\nOnly files whose signature is wrong change; the game\u2019s progress stays as it is. Dead or Alive Ultimate\u2019s profiles (ups.dat) are also encrypted with the network address of the console that made them: that address is found first and the profile made again with this PC\u2019s, from about ten seconds to two minutes each. The saves are backed up first (\u201Cbefore re-signing\u201D in the list), to restore at any time.")
X(ResignWorking, L"正在重签……",
  L"Re-signing\u2026")
X(ResignSearching, L"正在重签：在找做这份死或生档案的那台主机（%d%%），每份最多约两分钟……",
  L"Re-signing: looking for the console this Dead or Alive profile was made on (%d%%), up to about two minutes each\u2026")
X(ResignNotOpened, L"有 %d 份死或生玩家档案找不到做档主机的地址（不在 Xbox 主机的地址范围 00:50:F2 内），保持原样没改：%s",
  L"%d Dead or Alive profiles were made on a console whose address could not be found (none of the Xbox range 00:50:F2 opens them) and were left as they were: %s")
X(ResignBusy, L"正在重签存档，完成后再试。",
  L"The saves are being re-signed: try again when it is done.")
X(ResignDone, L"已重签 %d 个存档文件。原来的存档已备份到：%s",
  L"Re-signed %d save files. The saves before are backed up in: %s")
X(ResignNone, L"所有存档的签名都正确，不需要重签。",
  L"Every save is signed right: nothing to re-sign.")
X(NoteBeforeResign, L"重签前自动备份",
  L"Before re-signing")
X(NoteBeforeMigrate, L"迁移前自动备份",
  L"Before moving in")
X(AskRemoveDupTitle, L"移除重复的存档",
  L"Remove a duplicate save")
X(AskRemoveDup, L"移除：%ls（%ls，文件夹 %ls）\n保留：%ls\n\n移除的存档文件夹会放进 Windows 回收站，删错了可以从回收站还原。",
  L"Remove: %ls (%ls, folder %ls)\nKeep: %ls\n\nThe removed save’s folder goes to the Windows Recycle Bin, to take back from there if need be.")
X(RemoveDupDone, L"已把 %ls 移进回收站（文件夹 %ls）。",
  L"Moved %ls to the Recycle Bin (folder %ls).")
X(RemoveDupChanged, L"存档已经变了（%ls），没有移除任何东西，请看一眼最新的列表再操作。",
  L"The saves have changed (%ls); nothing was removed. Check the list again first.")
// Ninja Gaiden 2004: uninstalling content (the title update, the Hurricane Packs, what the game downloaded)
X(UninstallBox, L"卸载内容",
  L"Uninstall")
X(UninstallCount, L"%d 项",
  L"%d installed")
X(UninstallNone, L"没有已安装的内容",
  L"Nothing installed")
X(AskUninstallTitle, L"卸载这项内容？",
  L"Uninstall this content?")
X(AskUninstall, L"从游戏硬盘上删除「%s」（%s）。\n\n更新和飓风包随时可以用上面的「安装飓风包」装回来（欧版的更新 1.14 也会在联网开始游戏时自动装回）；在游戏里下载的通知等内容，可以在忍者大师锦标赛的「NEW NOTICE!」里重新下载。",
  L"Deletes “%s” (%s) from the game’s hard disk.\n\nThe updates and the Hurricane Packs come back with Install above at any time (the European disc\u2019s update 1.14 also comes back when it starts online); notices and other content downloaded in the game download again from “NEW NOTICE!” in the Master Ninja Tournament.")
X(UninstallDone, L"已卸载：%s",
  L"Uninstalled: %s")
X(UninstallFailed, L"卸载失败：%s",
  L"Could not uninstall: %s")
X(DlcExport, L"导出",
  L"Export")
X(DlcExported, L"已导出到 %s，别的玩家在「安装包」选这个文件夹即可安装",
  L"Exported to %s: another player chooses that folder as the installer and installs")
X(DlcExportFailed, L"导出失败：%s",
  L"Could not export: %s")
// the Display page: the console's settings the game reads (hayabusa.ini language)
X(ConsoleCard, L"主机设置",
  L"Console")
X(SysLang, L"系统语言",
  L"System language")
X(SysLangNote, L"游戏按主机的系统语言选默认语言；游戏没有的语言会用英语",
  L"Games pick their language from the console's; one a game lacks falls back to English")
X(HelpConsole, L"初代 Xbox 的系统语言（主机设置里的 Language）。游戏启动时读它，按它决定默认的菜单文字、字幕或语音；"
    L"游戏里没有的语言一般会用英语。七作共用这一项，在哪一作里改都一样。\n\n"
    L"汉化版（飓风版、基本版）是在英文文字上改成中文的，请保持「English」，换成别的语言可能显示回原来的外文。"
    L"\n\n声音：主机的模拟音频输出。单声道把所有声音混成一路；立体声为默认；杜比环绕（Dolby Surround）把后方声道编码进两路立体声，"
    L"接支持 Pro Logic 的功放可以解出后置。\n\n数字输出：Dolby Digital / DTS 打开后，游戏按 5.1 声道混音，移植版以 5.1 输出"
    L"（前左、前右、中置、低音、后左、后右）；音箱不足 6 声道时由 Windows 自动往下混。电脑只有一路输出，所以数字输出开启时「声音」一项不起作用（原机上它管的是 AV 线的模拟输出）。黑之章开 5.1 时原版会把背景音乐和过场声音"
    L"压到几乎听不见，移植版已修正。"
    L"\n\n下次开始游戏时生效。",
  L"The original Xbox's system language (Language in the console's settings). Games read it at start and pick their "
    L"menus, subtitles or voices from it; a language a game lacks usually means English. All seven games share "
    L"this setting.\n\nThe Chinese editions (Hurricane, basic) are translated over the English text: "
    L"keep \"English\"; another language may bring the original text back.\n\nSound: the console's analog output. Mono mixes everything into one channel; stereo is the default; Dolby Surround matrixes the rear channels into the two (a Pro Logic receiver takes them back out).\n\nDigital output: with Dolby Digital or DTS on, games mix for 5.1 and the port sends 5.1 out (front left / right, centre, LFE, back left / right); Windows folds it for fewer speakers. The PC has one output, so with the digital output on, Sound has no effect (on the console it is the AV cable's analog output). Black's original turns its music and movie sound almost silent on 5.1; the port fixes that.\n\nTakes effect the next time the game starts.")
X(AudioRow, L"声音",
  L"Sound") // the console's audio (hayabusa.ini audio_mode, audio_ac3, audio_dts)
X(AudioMono, L"单声道",
  L"Mono")
X(AudioStereo, L"立体声",
  L"Stereo")
X(AudioSurround, L"杜比环绕",
  L"Dolby Surround")
X(DigitalRow, L"数字输出",
  L"Digital output")
X(DigitalBoth, L"两者",
  L"Both")
// the Display page's console card: the player's music as the console's soundtracks (hayabusa.ini music_dir, every
// game's; the row only for the games that use soundtracks, games.h GameInfo::soundtracks; loader audio/soundtrack.h)
X(MusicRow, L"自选音乐",
  L"Your music")
X(MusicNone, L"未选择：只用存档里的主机音乐",
  L"None: only the console music in the saves")
X(MusicChoose, L"选择文件夹…",
  L"Choose folder…")
X(MusicClear, L"清除",
  L"Clear")
X(MusicMissing, L"找不到此文件夹：只用存档里的主机音乐",
  L"Folder not found: the saves' console music only")
X(MusicNoEncoder, L"Windows 缺 WMA 编码器：只能用 WMA 和主机音乐",
  L"No WMA encoder in Windows: WMA and console music only")
X(MusicClearConfirm, L"不再使用自选音乐，并删除已转换好的缓存（%s）？\n\n你的音乐文件不会被动。之后再选这个文件夹，需要重新转换。",
  L"Stop using your music and delete the converted copies (%s)?\n\nYour music files are not touched. Choosing the folder again converts them again.")
// the music row's library (music.h): its state under the folder, the conversion asked first, the song list
X(MusicReading, L"正在读取歌曲… %d / %d",
  L"Reading the songs… %d / %d")
X(MusicAllReady, L"%d 首就绪：开始游戏就能在电台选",
  L"Songs ready for the radio: %d")
X(MusicSomeWait, L"%d 首就绪，%d 首要先转换（约 %s，占 %s）",
  L"%d ready, %d to convert first (about %s, %s)")
X(MusicLeftOutNote, L" · %d 首用不了，原因见歌曲列表",
  L" · %d can't be used: see the song list")
X(MusicConverting, L"正在转换 %d / %d：%s",
  L"Converting %d of %d: %s")
X(MusicTimeLeft, L"约剩 %s",
  L"about %s left")
X(MusicCancelled, L"已停止：%d 首就绪，%d 首还没转换",
  L"Stopped: %d ready, %d not converted yet")
X(MusicNoMf, L"Windows 没有媒体功能（Media Foundation）：只能用转换好的歌和主机音乐",
  L"Windows has no Media Foundation: only songs converted before and console music")
X(MusicNoSpace, L"磁盘空间不够：转换约需 %s，这个磁盘只剩 %s",
  L"Not enough disk space: converting needs about %s, %s free on this drive")
X(MusicEmpty, L"这个文件夹里没有音乐文件（MP3、M4A、FLAC、WAV、WMA）",
  L"No music files in this folder (MP3, M4A, FLAC, WAV, WMA)")
X(MusicGameRunning, L"游戏正在运行：由游戏在后台转换",
  L"The game is running: it converts them in the background")
X(MusicConvert, L"转换",
  L"Convert")
X(MusicResume, L"继续转换",
  L"Resume")
X(MusicStop, L"停止",
  L"Stop")
X(MusicListShow, L"歌曲列表 ▾",
  L"Song list ▾")
X(MusicListHide, L"收起列表 ▴",
  L"Hide list ▴")
X(MusicListNote, L"电台在游戏自带的歌后面列出下面的歌，顺序同下：先文件夹里的歌，再主机音乐。编号是它们在电台里的次序，灰色的不会出现在电台里。",
  L"The radio lists these after the game's own songs, in the order below: the folder's songs first, then the console's. The number is their order on the radio; greyed songs won't be there at the next start.")
X(MusicTagFolder, L"文件夹 · %d 首",
  L"Folder · songs: %d")
X(MusicTagSaves, L"主机音轨 · 存档里的",
  L"Console soundtrack · in the saves")
X(MusicTagCopy, L"主机音轨 · 文件夹里的 ST.DB",
  L"Console soundtrack · the folder's ST.DB")
X(MusicAlbumWaits, L"整张转换完才会出现",
  L"Shows once all of it is converted")
X(MusicStReady, L"就绪",
  L"Ready")
X(MusicStToConvert, L"待转换",
  L"To convert")
X(MusicStUnreadable, L"读不出：格式不支持或文件损坏",
  L"Can't read: unsupported or damaged")
X(MusicStFailed, L"转换失败：点「转换」再试",
  L"Conversion failed: Convert tries again")
X(MusicStNoEncoder, L"Windows 不能转换这个格式",
  L"Windows can't convert this format")
X(MusicStPast, L"超出游戏歌单上限，电台不列",
  L"Past the game's list limit: not on the radio")
X(MusicSeconds, L"%u 秒",
  L"%u s")
X(MusicMinutes, L"%u 分钟",
  L"%u min")
X(AskMusicTitle, L"转换音乐？",
  L"Convert your music?")
X(AskMusic, L"「%s」里有 %d 首歌，其中 %d 首要先转换成游戏能播放的 WMA（主机的格式）。\n\n"
    L"· 约需 %s，在后台进行，期间可以继续用启动器\n"
    L"· 占用约 %s，放在程序目录的 cache\\music（这个磁盘还剩 %s）\n"
    L"· 你的音乐文件不会被改动\n\n"
    L"转换完再开始游戏，电台里就有这些歌。选「稍后」也行：开始游戏时会在后台转换，但这些歌要到再下一次开始游戏才会出现。",
  L"\"%s\" holds %d songs; %d of them must first be converted to WMA, the format the game plays (the console's).\n\n"
    L"· About %s, in the background: you can keep using the launcher\n"
    L"· About %s of disk, in the program's cache\\music folder (%s free on this drive)\n"
    L"· Your music files are not changed\n\n"
    L"Start the game once it is done and the radio has them all. Later works too: the game converts them in the "
    L"background when it starts, but they show only from the start after that.")
X(MusicLater, L"稍后",
  L"Later")
X(MusicConvertNow, L"开始转换",
  L"Convert now")
X(AskMusicBusyTitle, L"音乐还在转换",
  L"Your music is still converting")
X(AskMusicClose, L"还有 %d 首没转好。现在关闭会停止转换：转好的歌都保留，剩下的下次打开启动器可以继续转（开始游戏时也会在后台转）。",
  L"Songs not converted yet: %d. Closing now stops the conversion: the songs done are kept; the rest can be converted the next time you open the launcher (the game also converts them in the background).")
X(MusicKeepConverting, L"继续转换",
  L"Keep converting")
X(MusicCloseStop, L"关闭并停止",
  L"Close and stop")
X(AskMusicStart, L"还有 %d 首没转好（约剩 %s）。现在开始游戏，这些歌这一局不在电台里：游戏会在后台接着转，下一次开始游戏时出现。",
  L"Songs not converted yet: %d (about %s left). Start now and they won't be on the radio this time: the game keeps converting them in the background and they show from the next start.")
X(MusicWait, L"等转换完",
  L"Wait for it")
X(MusicStartAnyway, L"仍然开始",
  L"Start anyway")
X(HelpMusic, L"让游戏里能选自定义音乐的地方（目前是死或生 沙滩排球的电台）播放电脑里的音乐。所有游戏共用这一项。\n\n"
    L"选一个文件夹：里面的 MP3、M4A/AAC、FLAC、WAV、WMA 都能用；每个子文件夹在游戏里算一张专辑（主机叫「音轨」），"
    L"歌名取音乐文件里的标题，没有就用文件名。也可以直接选从主机拷出来的 MUSIC 文件夹（里面有 ST.DB 和 0000 等子文件夹），"
    L"原样使用，不用任何工具转换；电脑里的歌可以放进它的子文件夹，一起用。存档里原有的主机音乐照样都在。\n\n"
    L"转换：游戏只会播放主机的 WMA 格式，其他格式要先转换一次（用 Windows 自带的 Media Foundation，每首约 2–5 秒）。"
    L"选好文件夹后，启动器会先告诉你要转换几首、约多久、占多少空间，你同意才开始；转换在后台进行，这一行显示进度"
    L"（第几首、歌名、约剩多久），可以随时「停止」，转好的保留，之后点「继续转换」接着转。磁盘空间不够时不会开始，并写明差多少。"
    L"转换完再开始游戏，电台里就有全部的歌。\n\n"
    L"没在启动器里转换也行：开始游戏后，游戏会在后台转换（不占游戏用的 CPU 核心，不影响帧率、不拖慢开机）。"
    L"但游戏只在开始时读一次歌单，这样转好的歌要到下一次开始游戏才会出现。增删歌也是下次开始游戏时生效。\n\n"
    L"「歌曲列表」按电台里的顺序列出每张专辑和每首歌：编号是它在电台里的位置，旁边是长度和状态。"
    L"电台（岛上地图的 RADIO STATION）在游戏自带的歌后面列出你的全部歌曲：先列文件夹里的歌（按文件夹名、文件名），"
    L"再列主机音乐。游戏的歌单最多 100 张专辑（存档里的主机音轨先占，每个子文件夹算一张，超过 504 首的拆成几张），"
    L"超出的在列表里变灰、注明「电台不列」。读不出或转换失败的歌也在列表里写明原因，其余的歌照常可用。"
    L"一张专辑里还有歌没转换时，整张要等转换完才会出现。\n\n"
    L"占用空间：转好的放在程序目录的 cache\\music 里，每分钟音乐约 1.4 MB（100 首约 500 MB）。从文件夹里删掉的歌，"
    L"下次开始游戏时自动删掉它的缓存；点「清除」停用这一项并删掉全部缓存，你的音乐文件不会被动。\n\n"
    L"建议：放常听的几十首即可；普通 WMA 文件直接使用，不转换、不占额外空间。\n\n"
    L"Windows N / KN 版没装「媒体功能包」、或部分 Wine / Proton 环境没有 WMA 编码器时，只能用 WMA 和从主机拷出的音乐，"
    L"其他格式会跳过（这一行和歌曲列表会写明）。不选（默认）时和原来完全一样。\n\n下次开始游戏时生效。",
  L"Lets the places in a game where you pick your own music (for now Dead or Alive Xtreme's radio) play the music on "
    L"this PC. Every game shares this setting.\n\nChoose a folder: MP3, M4A/AAC, FLAC, WAV and WMA files in it all work; "
    L"each folder becomes an album in the game (a \"soundtrack\" on the console), the songs named by their files' titles, "
    L"else by their file names. You can also choose a MUSIC folder copied from a console (with ST.DB and folders such as "
    L"0000): it is used as it is, no tool needed, and your PC's songs can go in folders inside it. The console music "
    L"already in the saves stays there too.\n\n"
    L"Converting: the game plays only the console's WMA, so other formats are converted once first (by Windows' own Media "
    L"Foundation, about 2-5 s a song). Once you choose a folder the launcher says how many songs need it, about how long "
    L"and how much space it takes, and starts only when you agree. It runs in the background and this row shows how far "
    L"it is (which song, its name, about how long is left); Stop it at any time: what is done is kept, and Resume carries "
    L"on. It does not start without enough disk space, and says how much is missing. Start the game once it is done and "
    L"the radio has all your songs.\n\n"
    L"Not converting here works too: once the game starts it converts them in the background (off the CPU core the game "
    L"uses: the frame rate is not touched and the game starts as fast as before). But the game reads its list once, when "
    L"it starts, so those songs show only from the next start. Songs added or removed also show from the next start.\n\n"
    L"The Song list shows every album and song in the radio's order: the number is the song's place on the radio, then "
    L"its length and state. The radio (RADIO STATION on the island map) lists all your songs after the game's own: the "
    L"folder's songs first (by folder and file name), then the console's. The game's list holds up to 100 albums (the "
    L"console soundtracks in the saves first, then one per folder, a folder of more than 504 songs as several); the rest "
    L"are greyed in the list and marked as not on the radio. A song that cannot be read or converted is listed with the reason; the others work "
    L"as usual. An album with songs still to convert shows once all of it is converted.\n\n"
    L"Space: the converted songs are kept in cache\\music in the program's folder, about 1.4 MB a minute of music (some "
    L"500 MB for 100 songs). A song taken out of the folder has its copy deleted the next time the game starts; Clear "
    L"turns this off and deletes all the copies. Your music files are never touched.\n\nSuggested: a few dozen songs you "
    L"like; plain WMA files are used as they are, with no converting and no extra space.\n\nOn Windows N / KN without "
    L"the Media Feature Pack, or a Wine / Proton set-up without a WMA encoder, only WMA files and music copied from a "
    L"console can be used; other formats are skipped (this row and the song list say so). Not chosen (the default): "
    L"exactly as before.\n\nTakes effect the next time the game starts.")
X(AudioDigitalNote, L"数字输出开启时以 5.1 输出，此项不起作用",
  L"Digital output on: 5.1 out, this has no effect")
X(ShadowSoft, L"影子柔化",
  L"Soft shadows") // the Graphics page: soft shadow edges (hayabusa.ini shadowsoft)
X(HelpShadowSoft, L"角色影子的边缘按原机显卡的方式柔化：对阴影贴图周围 2×2 个点分别比较深度再混合（PCF，原机这一代显卡在阴影贴图开线性过滤时由硬件完成），"
    L"边缘是柔和的渐变，而不是硬边和锯齿。在所选的阴影分辨率上柔化：分辨率越高，边缘越细越平滑。关闭后为以前的做法：只比较一次，边缘硬朗。\n\n"
    L"性能影响很小（只多读几次阴影贴图，只在画影子的地方）。下次开始游戏时生效。",
  L"Character shadows get the soft edge of the console's GPU: four texels of the shadow map around each pixel are "
    L"compared and blended (percentage-closer filtering, done in hardware by that generation of GPUs when the shadow "
    L"map is filtered linearly), instead of a hard, stepped edge. It works at the chosen shadow resolution: the higher, "
    L"the finer and smoother the edge. Off: the earlier way, one compare, a hard edge.\n\n"
    L"Little cost (a few more shadow-map reads, only where shadows are drawn). Takes effect the next time the game starts.")
// the Online page: the port's own console (the hard disk folder's online_eeprom.bin / online_accounts.bin) and the
// import from xemu (the game program's --online-import)
X(OnlineLocal, L"本机主机",
  L"This console")
X(OnlineLocalOk, L"✓ 可以联网",
  L"✓ Ready to play online")
X(OnlineLocalNone, L"还没有：点「新建主机」，或用下面的「从 xemu 导入」",
  L"None yet: press New console, or import from xemu below")
X(OnlineLocalBad, L"存档目录里的主机文件损坏或不配套：从 xemu 重新导入，或按「重建主机」",
  L"The console files in the save folder are damaged or do not match: import from xemu again, or Rebuild")
X(OnlineLocalOther, L"存档目录里的账号属于另一台主机：从 xemu 重新导入，或按「重建主机」",
  L"The accounts in the save folder are another console\u2019s: import from xemu again, or Rebuild")
X(OnlineLocalNotReg, L"还不能联网：按「注册步骤」先注册",
  L"Not ready to play online yet: register first (How to register)")
X(OnlineXemuOptional, L"导入账号时才用到；不选也能用本机账号联网。",
  L"Only for importing accounts; not needed to play online.")
X(OnlineOtherConsole, L"（会转到本机主机）",
  L" (moved onto this console)")
X(OnlineImportable, L"：",
  L": ")
X(OnlineAllHere, L"✓ 账号都已在本机",
  L"✓ All its accounts are here")
X(OnlineImport, L"从 xemu 导入",
  L"Import")
X(OnlineImported, L"导入了：",
  L"Imported: ")
X(OnlineExists, L"已有：",
  L"Already here: ")
X(OnlineFull, L"没有空位（最多 8 个账号）：",
  L"No free slot (8 accounts at most): ")
X(OnlineNothing, L"没有要导入的账号",
  L"Nothing to import")
X(OnlineImportFailed, L"导入失败：",
  L"Import failed: ")
X(OnlineXemuOk, L"✓ 可以导入",
  L"✓ Can be imported")
// a console of the port's own without xemu (--online-new-console) and registering it (the Insignia Setup Assistant)
X(NewConsole, L"新建主机",
  L"New console")
X(RegisterConsole, L"注册主机",
  L"Register")
X(AskNewConsoleTitle, L"新建一台主机？",
  L"Make a new console?")
X(AskNewConsole, L"移植版会生成一台新的 Xbox 主机（新的序列号和密钥），保存在存档目录里。接着用 Insignia 注册程序注册它（「注册主机」），再建玩家代号。\n\n"
    L"以前在 xemu 里联网玩过的话，直接「从 xemu 导入」更省事，不用新建。新建以后，xemu 里的账号也还能导入过来（会转到这台新主机上）。",
  L"The port makes a new Xbox console (a new serial number and keys) in the save folder. Then register it with the Insignia Setup Assistant (Register) and make a gamertag.\n\n"
    L"Played online in xemu before? Import is simpler, with no new console. Made one anyway, xemu\u2019s accounts can still be imported onto it.")
X(NewConsoleFailed, L"新建失败：",
  L"Could not make it: ")
X(RegisterRunning, L"注册程序正在运行：在它的窗口里选「Register Xbox」，完成后选「Quit」关掉它",
  L"The Setup Assistant is running: choose Register Xbox in its window, then Quit")
X(InsigniaFilter, L"Insignia 注册程序（Insignia-Setup.iso 或其中的 default.xbe）",
  L"Insignia Setup Assistant (Insignia-Setup.iso or its default.xbe)")
X(NotSetupAssistant, L"这不是 Insignia 注册程序：请从 Insignia 官网下载 Insignia-Setup.iso",
  L"That is not the Insignia Setup Assistant: get Insignia-Setup.iso from Insignia\u2019s website")
X(OpenDashboard, L"Xbox Live \u4eea\u8868\u76d8",
  L"Xbox Live") // the Xbox Live dashboard from the launcher (network test, new account, account management)
X(DashRunning, L"\u4eea\u8868\u76d8\u6b63\u5728\u8fd0\u884c\uff1a\u505a\u5b8c\u540e BACK \u9000\u51fa\uff0c\u6216\u5173\u6389\u5b83\u7684\u7a97\u53e3",
  L"The dashboard is running: when done, BACK out of it or close its window")
X(DashFilter, L"Xbox 硬盘镜像（含仪表盘，如 xbox_hdd.qcow2），或从 Xbox 拷出的 C 盘里的 xboxdash.xbe",
  L"Xbox hard disk image with the dashboard (e.g. xbox_hdd.qcow2), or xboxdash.xbe in a copy of an Xbox\u2019s C:")
X(DashMissing, L"选的镜像或文件夹里\u6ca1\u6709\u79fb\u690d\u7248\u80fd\u7528\u7684\u4eea\u8868\u76d8（要 C:\\xodash 里的 5971 版 xonlinedash.xbe；拷出的 C 盘要有 xodash、fonts 和 xboxdash.xbe）",
  L"No dashboard the port can run there (it needs C:\\xodash with xonlinedash.xbe 5971; a copy of C: needs xodash, fonts and xboxdash.xbe)")
X(OnlineAccountsRow, L"本机账号",
  L"Accounts") // the Online page: the console's gamertags, one a row, and the import card
X(DeleteAccount, L"删除",
  L"Delete") // an account row's button (the Online page): asks first (kAskDeleteAccount)
X(AskDeleteAccountTitle, L"删除玩家账号？",
  L"Delete this account?")
X(AskDeleteAccount, L"从本机主机删除玩家代号「%ls」。七作共用这台主机，删除后哪一作都不再有这个账号。\n\n"
    L"玩家代号本身还在 Insignia 上：以后可以在「Xbox Live 仪表盘」的「ACCOUNT MANAGEMENT」找回；从 xemu 导入的，也可以再导入一次。\n\n"
    L"删除前的账号文件存为存档文件夹里的 online_accounts.bak（只留最近一次删除前的）。",
  L"Delete the gamertag \u201c%ls\u201d from this console. The seven games share it: none of them has the account afterwards.\n\n"
    L"The gamertag itself stays on Insignia: recover it later with ACCOUNT MANAGEMENT in the Xbox Live dashboard, or import it from xemu again if it came from there.\n\n"
    L"The account file as it was is kept as online_accounts.bak in the save folder (only the one before the latest deletion).")
X(DeleteAccountYes, L"删除账号",
  L"Delete account")
X(AccountDeleted, L"已删除玩家代号「%ls」",
  L"Deleted the gamertag \u201c%ls\u201d")
X(AccountDeleteMissing, L"删除失败：本机主机里已经没有这个账号了",
  L"Not deleted: this console no longer has that account")
X(AccountDeleteAmbiguous, L"删除失败：本机有两个同名的账号，请在「Xbox Live 仪表盘」里删除",
  L"Not deleted: two accounts here have that name; delete it in the Xbox Live dashboard")
X(AccountDeleteWrite, L"删除失败：写不了存档文件夹里的账号文件（只读，或者被别的程序占用）",
  L"Not deleted: the account file in the save folder cannot be written (read-only, or another program has it open)")
X(AccountDeleteBusy, L"删除失败：有游戏或仪表盘正在运行，关掉它再删",
  L"Not deleted: a game or the dashboard is running; close it first")
X(AccountDeleteNoReply, L"删除失败：游戏程序没有回应（找不到游戏程序？）",
  L"Not deleted: the game program did not answer (is it missing?)")
X(OnlineNoGamertag, L"还没有玩家代号：在「Xbox Live 仪表盘」里选 NEW ACCOUNT 新建",
  L"No gamertag yet: make one with NEW ACCOUNT in the Xbox Live dashboard")
X(OnlineXemuCard, L"从 xemu 导入（以前在 xemu 里联网玩过才需要）",
  L"Import from xemu (only if you played online in xemu before)")
X(OnlineDamaged, L"校验不过、没有导入：",
  L"Did not check out, not imported: ") // an account that did not check out with its console's key (left out of an import)
X(DashNoDns, L"仪表盘没打开：",
  L"Dashboard not opened: ") // the dashboard not opened: the DNS check failed (its network test could not make the machine account)
X(DashNoMachine, L"仪表盘的联网测试没有通过，本机主机还不能联网：在仪表盘 NETWORK SETUP 里再测一次；开着代理的 TUN 时，DNS 改用「本地 InsigniaDNS.exe」或关掉 TUN（DNS 旁的「?」）",
  L"The dashboard’s network test did not get through, so the console cannot go online yet: test again in NETWORK SETUP; with a proxy’s TUN on, use “Local InsigniaDNS.exe” or turn TUN off (the “?” by DNS)") // the dashboard closed and the console still has no machine account
X(OnlineLocalRegistered, L"主机已注册。下一步：在仪表盘里做联网测试",
  L"Registered. Next: the connection test in the dashboard") // the Setup Assistant got Insignia's yes; the dashboard's network test is next
X(OnlineLocalWillImport, L"开始游戏时会自动从下面选好的 xemu 文件导入以前的主机；也可以现在按「从 xemu 导入」",
  L"Your earlier console is imported from the xemu files below when the game starts; or press Import now") // no console yet, xemu's registered one chosen: the game imports it at its first online start
X(RebuildConsole, L"重建主机",
  L"Rebuild") // the button, for a console whose files are damaged or do not match
X(AskRebuildTitle, L"重建主机",
  L"Rebuild the console")
X(AskRebuild, L"本机主机的文件坏了或不配套，没法再用。\n\n"
    L"重建会把旧文件改名为 .old 留在存档文件夹里，再新建一台主机。新主机要重新注册（「注册主机」和仪表盘的联网测试），以前的玩家代号要在仪表盘里按 Insignia 官网的说明找回。\n\n"
    L"以前在 xemu 里联网玩过的，用下面的「从 xemu 导入」更简单，不用重建。",
  L"This console’s files are damaged or do not match and cannot be used.\n\n"
    L"Rebuild renames the old files to .old in the save folder and makes a new console. It has to be registered again (Register, then the dashboard’s connection test); earlier gamertags are recovered in the dashboard as Insignia’s website explains.\n\n"
    L"Played online in xemu before? Import from xemu below is simpler, with no rebuild.")
X(CompileBudget, L"编译预算（实验性）",
  L"Compile budget") // Graphics: the compile budget (hayabusa.ini compile_budget), experimental
X(CompileBudgetNote, L"未收录的着色器改到后台编译，期间可能短暂缺画面",
  L"Experimental: shaders not yet cached compile in the background; pieces may be missing briefly")
X(HelpCompileBudget, L"实验性功能，默认关闭。\n\n"
    L"游戏第一次用到某个着色器时要先编译，每个 2–40 ms。发布包附带的种子已经包含作者录过的内容（标题、待机演示、黑之章第 1–4 章、2004 第 1 章和第 2 章前半），"
    L"这些地方不会现编；种子还没覆盖的地方（后面的章节），第一次进去时可能卡一下。\n\n"
    L"打开后，每帧当场编译最多用 4 ms，超出的着色器放到后台线程编译，编好之前用到它的东西先不画。"
    L"这样卡顿变短（实测没有种子时最差一帧 237 → 98 ms），代价是进新区域时可能有几帧缺东西（实测约 4 帧），之后恢复正常。\n\n"
    L"已经编过一次的着色器会记进缓存，以后不再受影响。觉得缺画面比卡一下更难受就保持关闭。",
  L"Experimental, off by default.\n\n"
    L"The first time the game uses a shader it has to be compiled, 2-40 ms each. The package's seed covers what the author recorded (the title, the attract demo, "
    L"chapters 1-4 of Black, chapter 1 and half of 2 in 2004), so nothing compiles there; where the seed does not reach yet (later chapters) a first visit may stutter.\n\n"
    L"On, a frame spends at most 4 ms compiling; the shaders past that compile on background threads, and what uses them is not drawn until they are ready. "
    L"Shorter stutters (with no seed, the worst frame 237 -> 98 ms measured), but entering a new area may show a few frames with pieces missing (about 4 measured), then all is back.\n\n"
    L"A shader compiled once is kept in the cache and never affects later play. Keep it off if missing pieces bother you more than a brief stutter.")
X(PresentEarly, L"低延迟呈现（实验性）",
  L"Low-latency present") // Graphics: low-latency present (hayabusa.ini low_latency_present), off by default
X(PresentEarlyNote, L"画面早一次刷新显示，延迟更低；程序按屏幕实测自动开关",
  L"A refresh sooner, less lag; on and off by what reaches the screen")
X(HelpPresentEarly, L"实验性，默认关闭。\n\n"
    L"游戏按主机的节奏每秒 60 帧：每帧开头读手柄，算好、画好，再等下一个节拍。画好的帧通常也要等到节拍那一刻才送去显示。"
    L"开启后，画好的帧赶得上节拍前的那次刷新就先送出，早一次刷新出现；游戏本身的节奏和速度完全不变。\n\n"
    L"程序从显卡的呈现统计知道每帧实际在哪次刷新上屏：自动学习要提前多少才赶得上（显卡越慢要越早）；赶不上的帧照常等节拍，"
    L"回落得越频繁，要连续赶得上越久才再提前；提前的帧如果并没有更早上屏，就自动停用一段时间再试。\n\n"
    L"各显示模式的边界（读手柄到画面上屏；集显 = Iris Xe 60 Hz 屏，RTX = RTX 3060 + G-SYNC）：\n"
    L"• 窗口：提前的帧约 46 → 31 ms，代价很小（每分钟约 2 帧）；提前的比例随场景变（集显 150 秒实测：第一分钟 91%，第二分钟 37%）。建议开。\n"
    L"• 窗口，屏幕保持 144 / 165 Hz：集显约 23 → 10–14 ms；RTX + G-SYNC 约 22 → 9 ms，但帧间隔没那么匀（±1 ms 内 78% → 68%）。\n"
    L"• 独占全屏 + 垂直同步（固定刷新）：Windows 每次呈现独占全屏的方式可能不同，不开低延迟时约 30、44 或 61 ms（同一台电脑不同次运行都见过）。"
    L"在慢的那几档，提前的帧约 44 → 30 ms；Windows 让独占全屏本来就快（约 30 ms）时、以及开着录屏 / 直播软件时，提前没有更早上屏，程序自动停用"
    L"（集显、RTX 3060 上都常见，150 秒里常常只有第一分钟在提前）。可以开，但别指望总有收益。\n"
    L"• 无边框全屏：集显上本来就是延迟最低的模式（约 30 ms，画面直接翻页，不经桌面合成），开启后赶上的帧约 14 ms，"
    L"但每次从等节拍回到提前要丢一帧，每分钟约 5 次，敏感的人能看出偶尔一下小顿。在意流畅就关，在意最后一点延迟再开。\n"
    L"• 开着 G-SYNC / FreeSync：独占全屏约 17 → 4–8 ms，无边框约 28 → 4–8 ms，帧间隔照样均匀（RTX 实测 ±1 ms 内 99.5% 以上）；"
    L"关掉「全屏时用 60 Hz」保留高刷时约 17 → 4 ms。程序启动后约 40 秒才能认出屏幕跟着画面刷新，之前不提前。建议开。\n"
    L"• 屏幕是 120 / 240 Hz：节拍后的第一次刷新只隔约 7 / 4 ms，作用很小或没有。\n\n"
    L"不起作用：独占全屏关掉垂直同步（节拍把撕裂线放在画面边缘，提前送出会让它回到画面中间）；"
    L"笔记本 Optimus 下用独显渲染、画面由集显输出时的窗口和无边框（拿不到呈现统计，漏帧无从得知）；Wine。",
  L"Experimental, off by default.\n\n"
    L"The game runs on the console's beat, 60 frames a second: each frame reads the pad at its start, is worked out and drawn, then waits for the next beat. "
    L"A finished frame usually waits for that beat too before it goes out. On, a finished frame that makes the refresh before its beat goes out at once and "
    L"shows a refresh sooner; the game's own timing and speed are exactly as before.\n\n"
    L"From the graphics card's present statistics the program knows at which refresh each frame reached the screen: it learns how early a frame must be "
    L"ready (the slower the card, the earlier); a frame that would miss waits for the beat as usual, and the more often frames fall back the longer they "
    L"must make it before going early again; when early frames reach the screen no sooner, it stops for a while and tries again later.\n\n"
    L"Each display mode's boundary (the pad read to the picture on the screen; iGPU = Iris Xe on a 60 Hz screen, RTX = RTX 3060 with G-SYNC):\n"
    L"\u2022 Window: frames sent early about 46 -> 31 ms at little cost (about 2 pictures a minute); how many go early depends on the scene (iGPU, "
    L"150 s: 91% in the first minute, 37% in the second). Worth turning on.\n"
    L"\u2022 Window with the screen kept at 144 / 165 Hz: iGPU about 23 -> 10-14 ms; RTX with G-SYNC about 22 -> 9 ms, but the frames come less "
    L"evenly (within +-1 ms 78% -> 68%).\n"
    L"\u2022 Exclusive fullscreen with V-Sync (a fixed refresh): Windows may present exclusive fullscreen differently from one run to the next, about "
    L"30, 44 or 61 ms with it off (all seen on one PC). In the slow ones, frames sent early about 44 -> 30 ms; when Windows makes exclusive fullscreen "
    L"fast anyway (about 30 ms), and with recording / streaming software running, early frames reach the screen no sooner and the program stops it "
    L"(common on the iGPU and the RTX 3060: in 150 s often only the first minute went early). Fine to turn on, but do not count on a gain.\n"
    L"\u2022 Borderless fullscreen: on the iGPU already the mode with the least lag (about 30 ms: its frames flip straight to the screen, not through "
    L"the desktop compositor); on, frames that make it take about 14 ms, but each return from waiting to early drops a picture, about 5 a minute: "
    L"sensitive eyes may see a brief hitch now and then. Keep it off for smoothness; on only for the last bit of lag.\n"
    L"\u2022 G-SYNC / FreeSync on: exclusive about 17 -> 4-8 ms, borderless about 28 -> 4-8 ms, the frames as even (RTX: over 99.5% within +-1 ms); "
    L"with \"60 Hz in fullscreen\" off (the high refresh kept) about 17 -> 4 ms. The program needs about 40 s after the start to tell that the "
    L"screen refreshes as frames come, and sends nothing early before. Worth turning on.\n"
    L"\u2022 A 120 / 240 Hz screen: the first refresh after the beat is only about 7 / 4 ms after it: little or no effect.\n\n"
    L"No effect: exclusive fullscreen without V-Sync (the beat keeps the tear at the picture's edges; an early frame would put it back in the middle); "
    L"a window or borderless on a laptop rendering on the dedicated GPU while the integrated one drives the panel (Optimus: no statistics, a missed "
    L"frame would go unseen); Wine.")
X(Exclusive60, L"全屏时用 60 Hz",
  L"60 Hz in fullscreen") // Graphics: borderless, and exclusive fullscreen with V-Sync, at 60 Hz on a 144 / 165 Hz-class screen (hayabusa.ini exclusive_60hz)
X(Exclusive60Note, L"144/165 Hz 屏全屏时切到 60 Hz，每帧一次刷新",
  L"Fullscreen on a 144 / 165 Hz screen switches it to 60 Hz, one refresh a frame")
X(HelpExclusive60, L"默认开启。在“无边框全屏”，以及打开了“垂直同步”的“独占全屏”时起作用；窗口模式不受影响（窗口不能单独改屏幕刷新率）。\n\n"
    L"游戏每秒 60 帧。屏幕是 144、165 Hz 这类不能被 60 整除的刷新率时，垂直同步只能对齐屏幕的刷新：在 165 Hz 上每帧停 3、3、3、2 次刷新交替，"
    L"也就是 18 ms 和 12 ms 来回变，画面一顿一顿的。开启后进入全屏时把屏幕换成同分辨率的 60 Hz（屏幕要支持），每帧显示一次。"
    L"无边框最小化或回到窗口时换回原来的刷新率，再显示时又换成 60 Hz；游戏退出时也会换回。\n\n"
    L"60、120、240 Hz 的屏幕不用切换：从 2.3 起游戏时钟对齐这类屏幕的刷新（每 1、2、4 次刷新一帧），每帧显示的刷新次数相同，"
    L"不再有以前那种大约每 17 秒多显示一帧的情况。\n\n"
    L"代价：进出全屏（包括独占全屏的 Alt+Tab、无边框的最小化）要切换显示模式，会多黑约 1.5 秒；无边框时 Alt+Tab 到别的程序，桌面也是 60 Hz；"
    L"画面要等 60 Hz 的刷新才显示，比 165 Hz 时稍晚几毫秒。\n\n"
    L"关闭则沿用桌面的刷新率。开着 G-SYNC / FreeSync 时屏幕跟着画面刷新，程序把每帧送出的时刻对齐到节拍后的同一位置（多约 5 ms 延迟），"
    L"比固定高刷均匀，但最均匀的仍是切到 60 Hz。",
  L"On by default. It applies to borderless fullscreen, and to exclusive fullscreen with V-Sync on; a window is not affected (a window "
    L"cannot change the screen's refresh rate for itself).\n\n"
    L"The game makes 60 frames a second. On a screen 60 does not divide, such as 144 or 165 Hz, V-Sync can only line them up with the "
    L"screen's refreshes: at 165 Hz each frame stays for 3, 3, 3, 2 refreshes in turn, 18 ms and 12 ms back and forth, and the picture "
    L"judders. On, entering fullscreen switches the screen to 60 Hz at the same size (if the screen has it): each frame is shown once. "
    L"Borderless switches back when minimised or back in a window, and to 60 Hz again when shown; the game's exit switches back too.\n\n"
    L"60, 120 and 240 Hz screens are not switched: since 2.3 the game's clock lines up with their refreshes (a frame every 1, 2 or 4), "
    L"every frame stays for the same number of refreshes, and the old extra refresh about every 17 s is gone.\n\n"
    L"Costs: entering or leaving fullscreen (Alt+Tab in exclusive, minimising in borderless) changes the display mode, about 1.5 s more "
    L"of black screen; Alt+Tab away from borderless leaves the desktop at 60 Hz; "
    L"a picture waits for a 60 Hz refresh, a few ms later than at 165 Hz.\n\n"
    L"Off keeps the desktop's refresh rate. With G-SYNC / FreeSync the screen then refreshes with the picture, and the program sends "
    L"every frame out at the same time after its beat (about 5 ms more lag): more even than a fixed high refresh, though 60 Hz is the most even.")
X(MoveFlash, L"屏幕白光",
  L"Screen flashes") // Graphics: the full-screen glow of the wall run's slash and some techniques (hayabusa.ini move_flash)
X(MoveFlashNote, L"跳墙斩、技能、捡道具时的整屏白光；关闭后不再晃眼",
  L"The full-screen white flash of the wall-run slash, techniques and pickups; off, no dazzle")
X(HelpMoveFlash, L"默认开启，和原版一样。\n\n"
    L"跳墙斩、一些技能，以及捡道具、开宝箱时，游戏会让整个画面闪一下白光：\n"
    L"• 黑之章：叠三层场景的图像，一层亮的场景、一层放大模糊的上一帧，以及一层整屏加亮叠加的泛光，晃眼的是这层泛光；\n"
    L"• 2004：直接在整个画面上加亮叠一层白色。\n"
    L"另外，一些游戏事件进行中（例如进入下一个区域时）会用一层白色把整个画面盖住。\n\n"
    L"关闭后去掉这些整屏白光，招式的模糊、亮光和光芒特效仍然保留；菜单、普通场景切换的淡入淡出和正常的战斗画面不受影响。\n\n"
    L"程序按白光的画法来认（铺满整屏、这一帧已经画过 3D，加亮叠加，或在招式 / 事件进行中盖上的白色），黑之章和 2004 都实测过。",
  L"On by default, as in the original.\n\n"
    L"The wall-run slash, some techniques, picking up an item and opening a chest flash the whole screen white:\n"
    L"• Black lays three pictures of the scene over it: a bright one, a zoomed blur of the last frame, and a glow added over the whole "
    L"screen; the glow is what dazzles;\n"
    L"• NG2004 adds a white layer over the whole screen.\n"
    L"Some game events (entering the next area, say) also cover the whole screen with white.\n\n"
    L"Off leaves out these full-screen whites; the moves keep their blur, light and rays. Menus, the fades of ordinary scene changes "
    L"and normal play are not affected.\n\n"
    L"Told by how it is drawn (the whole screen after the frame's 3D, added on, or white laid over during a move or an event); tested in "
    L"Black and NG2004.")
X(SpaceUnknown, L"将安装到下方的游戏安装路径 · 需要 %.1f GB · 可用空间未知",
  L"Installs to the game folder below · %.1f GB needed · free space unknown") // %.1f GB needed, free space unknown (the system gave none: Wine on some Linux mounts)

// ---- Dead or Alive (its port's launcher 1.1.0, docs/37 §18 5.4): the names only it has. Its wording of names both
// launchers have is in strings_doa.inc.
X(PadHintPlayer,
  L"玩家 %d 的手柄（下面列表里的 %dP）。左边是游戏收到的按钮，右边选由手柄的哪个按钮触发；十字键与摇杆不能改。",
  L"Player %d\u2019s controller (%dP in the list below). Left: the button the game gets; right: the controller button that presses it. Not the D-pad and sticks.")
X(TabDoa1, L"DOA1U", L"DOA1U")
X(TabDoa2, L"DOA2U", L"DOA2U")
X(TabDoa3, L"DOA3", L"DOA3")
X(TabDoax, L"DOAX", L"DOAX")
X(NameDoa1, L"死或生 1 终极版", L"Dead or Alive 1 Ultimate")
X(TitleDoa1, L"死或生 1 终极版", L"DEAD OR ALIVE 1 ULTIMATE") // the Start page's title: Dead or Alive's capitals
X(NameDoa2, L"死或生 2 终极版", L"Dead or Alive 2 Ultimate")
X(TitleDoa2, L"死或生 2 终极版", L"DEAD OR ALIVE 2 ULTIMATE") // the Start page's title: Dead or Alive's capitals
X(NameDoa3, L"死或生 3", L"Dead or Alive 3")
X(TitleDoa3, L"死或生 3", L"DEAD OR ALIVE 3") // the Start page's title: Dead or Alive's capitals
X(NameDoax, L"死或生 沙滩排球", L"DOA Xtreme Beach Volleyball")
X(TitleDoax, L"死或生 沙滩排球", L"DOA XTREME BEACH VOLLEYBALL") // the Start page's title: Dead or Alive's capitals
X(SubDoa1, L"PC 原生移植 · 初代的终极版，4:3 画面", L"Native PC port · the first game, remastered; a 4:3 picture")
X(SubDoa2, L"PC 原生移植 · 本地对战，每个手柄一位玩家", L"Native PC port · local versus, a controller for each player")
X(SubDoa3, L"PC 原生移植 · 单人与双打，13 个场地", L"Native PC port · single and tag battles over 13 stages")
X(SubDoax, L"PC 原生移植 · 沙滩排球与岛上假期", L"Native PC port · beach volleyball and a holiday on the island")
X(ImageOther,
  L"这是另一作的镜像：已切换到那一作，装到它自己的文件夹。",
  L"This image is another game's: the launcher changed to that game, to install it into its own folder.")
X(GameCheckedUltimate, L"已核对：死或生 终极版（1 与 2 都能玩）", L"Checked: Dead or Alive Ultimate (both 1 and 2)")
X(GameCheckedDoa3, L"已核对：死或生 3（美版）", L"Checked: Dead or Alive 3 (US)")
X(GameCheckedDoa3Eu, L"已核对：死或生 3（欧版，存档单独存放）", L"Checked: Dead or Alive 3 (Europe; its saves are its own)")
X(GameCheckedDoa3Jp,
  L"已核对：死或生 3（日版，和美版共用存档）",
  L"Checked: Dead or Alive 3 (Japan; saves shared with the US disc)")
X(GameCheckedDoa3As, L"已核对：死或生 3（亚洲版，和美版共用存档）", L"Checked: Dead or Alive 3 (Asia; saves shared with the US disc)")
X(GameCheckedXtreme, L"已核对：死或生 沙滩排球（美版）", L"Checked: Dead or Alive Xtreme Beach Volleyball (US)")
X(AllGames, L"七作一览（点一行切换过去）", L"The seven games (click one to show it)")
X(AllGamesTag, L"全部游戏", L"All games")
X(HelpAllGames,
  L"标着「全部游戏」的设定，七个游戏共用一份：在哪一作里改，七作都跟着变。\n\n共用的有：联网的主机、账号、DNS、UPnP、麦克风和语音输出；显卡；主机的系统语言、声音、数字输出；CPU 核心、固定游戏时钟；自选音乐（目前只有沙滩排球用得到）。\n\n其余设定（画面、图形、键位、联网开关、语音开关）每作各存一份，只对左上选中的这一作生效；想让几作一样，用页头的「复制自…」。",
  L"Settings marked All games are one for all seven games: change one in any game and every game has it.\n\nShared: the online console, its accounts, DNS, UPnP, the microphone and voice output; the graphics card; the console\u2019s language, sound and digital output; CPU cores and the fixed game clock; your own music (only Xtreme uses it so far).\n\nEvery other setting (picture, graphics, keys, the online and voice switches) is kept for each game and applies to the game chosen at the top left; to make games alike, use Copy from at the top of the page.")
X(CopyFrom, L"复制自", L"Copy from")
X(CopyFromNote, L"把那一作这一页的设定复制过来（先确认，按「保存」后才生效）",
  L"Takes that game\u2019s settings on this page (asked first; they take effect once saved)")
X(CopyNotSame, L"按键布局不同", L"other controls")
X(AskCopyTitle, L"复制设定", L"Copy settings")
X(AskCopy,
  L"把《%s》「%s」页的设定复制到《%s》。%s\n\n复制后要按「保存」才生效；不想要就按「放弃更改」。标着「全部游戏」的设定本来就共用，不在其中。",
  L"Copy %s\u2019s %s settings to %s?%s\n\nThey take effect once saved; Discard undoes them. Settings marked All games are shared already and not part of this.")
X(CopySkipped, L"\n不复制：%s（%s 没有这一项）。", L"\nNot copied: %s (%s does not have it).")
X(CopyYes, L"复制", L"Copy")
X(ListComma, L"、", L", ")
X(LangEnglish, L"%s 没有这种语言：会用英文（实测）", L"%s has no such language: it shows English (tested)")
X(StateInstalled, L"已安装", L"Installed")
X(MigrateCard, L"从旧版文件夹迁移", L"Move in from an older folder")
X(MigrateNote,
  L"以前用过忍龙 3.x 或 DOA 1.x 的移植？选那个文件夹：设定、存档、备份、联网主机搬过来，装好的游戏直接用那里的，不用重装。旧文件夹不会被改动。",
  L"Played an older Ninja Gaiden 3.x or Dead or Alive 1.x port? Choose its folder: settings, saves, backups and the online console move in; its installed games are used where they are. The old folder is not changed.")
X(MigrateButton, L"选旧文件夹…", L"Choose the folder\u2026")
X(HelpMigrate,
  L"选旧移植的文件夹（有它的游戏程序的那个），先列出要做的事，确认后才动：\n\n• 设定：旧的 hayabusa.ini（或更早的 black.ini）给那个系列的每一作，这一作没有的项不搬；全部游戏共用的设定只在这里还没设过时才搬。\n• 存档：每作的存档复制过来，这里原有的先存进备份；旧的备份这里没有的也复制过来。\n• 游戏：这里没装的，默认直接用旧文件夹里装好的（推荐：旧版启动器也照样能用）；也可以在确认框里选「移到本文件夹」：同一个盘瞬间搬完；另一个盘要复制，复制完校验通过才把原文件夹移进回收站，空间不够时不能选。搬走以后旧版启动器就找不到这些游戏了；这里同名文件夹不是空的那一作不搬。\n• 联网主机：这里还没有就复制过来（连同 Xbox Live 仪表盘）；两边各有一台时选留哪台，默认注册过的、账号多的、忍龙那台，另一台的文件存进存档目录的 online_console_before_migrate。另一台的账号现在还不能并过来。\n• 显卡偏好：Windows 按程序位置记的「省电 / 高性能」，这里的游戏程序还没设过的，照旧文件夹里的设。\n• 缓存不复制：游戏会自己重建。\n\n同一个文件夹里直接覆盖旧包的不用这个：设定会自动接着用。",
  L"Choose the older port\u2019s folder (the one with its game program). What will happen is listed first; nothing moves until you confirm:\n\n\u2022 Settings: its hayabusa.ini (or the older black.ini) goes to each game of that series, without what a game does not have; a setting all games share moves only if it is not set here yet.\n\u2022 Saves: each game\u2019s are copied in, the ones here going into a backup first; its backups not here yet are copied too.\n\u2022 Games: the ones not installed here are by default used where they are installed there (recommended: the older launcher still works with them); or choose Move into this folder in the confirmation: on the same drive at once; on another drive copied, and the old folder goes to the Recycle Bin only once the copy checks out (not offered without the room). Once moved, the older launcher no longer finds them; a game whose folder here is not empty stays.\n\u2022 The online console: copied in when there is none here (with the Xbox Live dashboard); when both have one, choose which stays (by default the registered one, then the one with more accounts, then Ninja Gaiden\u2019s); the other\u2019s files go into online_console_before_migrate in the save folder. Its accounts cannot be merged in yet.\n\u2022 Graphics preference: Windows keeps power saving / high performance by the program\u2019s path; a game program here with none set takes the old one\u2019s.\n\u2022 Caches are not copied: the games build them again.\n\nA new package unpacked over an old one in the same folder needs none of this: its settings carry on by themselves.")
X(MigrateSame, L"那就是现在这个文件夹", L"That is this folder")
X(MigrateNotPort, L"那里没有忍龙或 DOA 的移植（找不到它们的游戏程序）", L"No Ninja Gaiden or Dead or Alive port there (none of their game programs)")
X(MigrateNothing, L"那里没有可以搬过来的东西", L"Nothing there to move in")
X(MigrateFrom, L"从：%s", L"From: %s")
X(MigrateSettings, L"\u2022 设定：给%s的每一作（共用的设定只在这里还没设过时才搬）", L"\u2022 Settings: for each %s game (a shared one only if not set here yet)")
X(MigrateSaves, L"\u2022 存档：%s（这里原有的先存进备份）", L"\u2022 Saves: %s (the ones here go into a backup first)")
X(MigrateBackups, L"\u2022 备份：%s 份", L"\u2022 Backups: %s")
X(MigrateGames, L"\u2022 游戏：%s，用旧文件夹里装好的", L"\u2022 Games: %s, used where they are installed there")
X(MigrateGpu, L"\u2022 显卡偏好（省电 / 高性能）：%s（这里还没设过的）", L"\u2022 Graphics preference (power saving / high performance): %s (where none is set here)")
X(MigrateConsoleCopy, L"\u2022 联网主机：复制过来（%s；这里还没有）", L"\u2022 The online console: copied in (%s; there is none here)")
X(MigrateConsoleSame, L"\u2022 联网主机：两边是同一台，不用动%s", L"\u2022 The online console: the same one in both, nothing to do%s")
X(MigrateConsoleBoth, L"\u2022 联网主机：两边各有一台，只能留一台（在下面选）%s", L"\u2022 The online console: each folder has one; one stays (choose below)%s")
X(MigrateUntouched, L"旧文件夹不会被改动；缓存不复制（游戏会自己重建）。", L"The old folder is not changed; caches are not copied (the games build them again).")
X(MigrateUnsaved, L"\n这里有未保存的设定，会先保存。", L"\nUnsaved settings here are saved first.")
X(MigrateWhichConsole, L"留哪一台主机：", L"Which console stays:")
X(MigrateKeepHere, L"这里的（%s）", L"This folder\u2019s (%s)")
X(MigrateKeepOld, L"旧文件夹的（%s）", L"The old folder\u2019s (%s)")
X(ConsoleRegistered, L"已注册", L"registered")
X(ConsoleNotRegistered, L"未注册", L"not registered")
X(ConsoleAccounts, L"，%d 个账号", L", %d accounts")
X(MigrateYes, L"迁移", L"Move in")
X(MigratedSettings, L"设定", L"settings")
X(MigratedSaves, L"存档", L"saves")
X(MigratedBackups, L"备份", L"backups")
X(MigratedGames, L"游戏位置", L"game folders")
X(MigratedGpu, L"显卡偏好", L"graphics preference")
X(MigratedConsole, L"联网主机", L"the online console")
X(MigrateDone, L"已迁移：%s。", L"Moved in: %s.")
X(MigrateFailed, L"没有全部完成，失败的是：%s（其余已迁移）", L"Not all done; these failed: %s (the rest moved in)")
X(ShortcutButton, L"快捷方式", L"Shortcut")
X(InstallingNoPlay, L"正在安装：装完再开始游戏。", L"Installing: play when it is done.")
X(AskCloseInstallTitle, L"安装还没完成", L"The install is not done")
X(AskCloseInstall, L"现在关闭会取消安装，装了一半的游戏要重新安装。", L"Closing now cancels the install; the half-installed game must be installed again.")
X(KeepInstalling, L"继续安装", L"Keep installing")
X(CloseStopInstall, L"取消安装并关闭", L"Cancel install and close")
X(GameRunningContent, L"游戏正在运行：请先关闭游戏，再安装或卸载内容。", L"The game is running: close it before installing or uninstalling content.")
X(LaunchFailed, L"没能启动游戏：%ls（错误 %u）。杀毒软件可能拦下了它，或游戏程序已被删除：请把本文件夹加入杀毒软件的例外，或重新解压下载的压缩包。",
  L"The game did not start: %ls (error %u). An antivirus may have blocked it, or the program is missing: add this folder to its exceptions, or unpack the download again.")
X(RebuildMoveFailed, L"重建失败：存档目录里的 %ls 改不了名（游戏或别的程序正在用它？），旧主机保持原样。", L"Could not rebuild: %ls in the save folder cannot be renamed (in use by the game or another program?); the old console stays as it was.")
X(MoveNotApart, L"旧文件夹和这里互相包含，分不开", L"the folders are inside each other")
X(MoveNotEmpty, L"这里的同名文件夹不是空的", L"its folder here is not empty")
X(MoveCannot, L"不能搬：%ls，留在原处", L"cannot move: %ls; it stays where it is")
X(MoveSameDrive, L"同一个盘，瞬间完成", L"the same drive: at once")
X(MoveOtherDrive, L"另一个盘：复制 %.1f GB，校验通过后原文件夹移进回收站", L"another drive: %.1f GB copied and checked, then the old folder goes to the Recycle Bin")
X(MoveLine, L"• 游戏 %ls → %ls（%ls）", L"• Game %ls → %ls (%ls)")
X(MoveSpace, L"要复制 %.1f GB，这个盘可用 %.1f GB。", L"%.1f GB to copy, %.1f GB free on this drive.")
X(MoveNoSpace, L"要复制 %.1f GB，这个盘只有 %.1f GB：空间不够，游戏只能留在原处。", L"%.1f GB to copy, only %.1f GB free on this drive: the games can only stay where they are.")
X(MoveWhich, L"游戏：", L"Games:")
X(MoveKeep, L"留在原处（推荐）", L"Stay where they are (recommended)")
X(MoveHere, L"移到本文件夹", L"Move into this folder")
X(MoveWarn, L"移到本文件夹以后，旧版本的启动器就找不到这些游戏了。", L"Once moved here, the older launcher no longer finds these games.")
X(MoveStarted, L"正在把游戏搬到本文件夹，进度在本页上方。", L"Moving the games into this folder; the progress is at the top of this page.")
X(MoveCancelled, L"停止了，留在原处", L"stopped; it stays where it is")
X(MoveInUse, L"原文件夹正被使用（旧启动器或游戏开着？），留在原处", L"its folder is in use (the older launcher or a game open?); it stays where it is")
X(MoveCopyFailed, L"复制 %ls 失败，复制了一半的已删除，留在原处", L"copying %ls failed; the half-made copy is removed and it stays where it is")
X(MoveCheckFailed, L"复制后的校验没通过，复制的已删除，留在原处", L"the copy did not check out; it is removed and the game stays where it is")
X(MoveOldStays, L"已搬，但原文件夹没能移进回收站，请自己删除：%ls", L"moved, but its old folder could not go to the Recycle Bin; delete it yourself: %ls")
X(MovedHere, L"已搬到本文件夹：%ls。", L"Moved into this folder: %ls.")
X(MoveStayedLine, L"%ls：%ls。", L"%ls: %ls.")
X(Moving, L"正在搬游戏 %d / %d", L"Moving games %d / %d")
X(MovingNoPlay, L"正在搬游戏：搬完再开始游戏。", L"Moving games: play when it is done.")
X(MovingNoSwitch, L"正在搬游戏：搬完再切换到别的游戏。", L"Moving games: switch to another game when it is done.")
X(AskCloseMoveTitle, L"游戏还没搬完", L"The games are not moved yet")
X(AskCloseMove, L"现在关闭会停止搬游戏：复制了一半的会删掉，游戏留在原处。", L"Closing now stops the move: a half-made copy is removed and the game stays where it is.")
X(KeepMoving, L"继续搬", L"Keep moving")
X(CloseStopMove, L"停止并关闭", L"Stop and close")
X(InstallingNoSwitch, L"正在安装：装完再切换到别的游戏。", L"Installing: switch to another game when it is done.")
X(ShortcutMade, L"已放到桌面", L"On the desktop")
X(ShortcutFailed, L"没能创建", L"Failed")
X(HelpLibrary,
  L"七个游戏一行一个：装没装、点一行就切到那一作。\n\n已装的旁边有「快捷方式」：在桌面放一个直接开始那一作的图标，不经过启动器（存档、设定和从这里按「开始游戏」完全一样）。改了设定照样在启动器里改；整个文件夹搬了地方，重新点一次就好。",
  L"One row for each of the seven games: installed or not; click a row to show that game.\n\nAn installed game has Shortcut: an icon on the desktop that starts that game without the launcher (the same saves and settings as Play here). Settings are still changed in the launcher; if the folder moves, click it again.")
X(AspectNote,
  L"1 终极版是 4:3 的游戏，这里选什么都按 4:3 显示",
  L"1 Ultimate is a 4:3 game and shown so whatever is chosen here")
X(TabPlayer1, L"1P 键盘", L"1P keys")
X(TabPlayer2, L"2P 键盘", L"2P keys")
X(PadsNow, L"已连接的手柄", L"Controllers connected")
X(PortsCard, L"手柄分配", L"Controller ports")
X(PortsEach, L"每个手柄一位玩家", L"A player each")
X(PortsOne, L"都控制玩家 1", L"All are player 1")
X(ImportCard, L"从别处导入存档", L"Import saves")
X(ImportNote,
  L"选一个放着本作存档的文件夹：以前的 savedata，或 Xbox 硬盘里解出的文件夹。",
  L"Choose a folder with this game's saves: an earlier savedata folder, or one taken from an Xbox hard disk.")
X(ImportNone, L"这个文件夹里没有本作的存档。", L"There are no saves of this game in that folder.")
X(HelpImportCard,
  L"把另一个文件夹里本作的存档拿来用。可以选：以前用过的 savedata 文件夹，或里面有 UDATA 的文件夹。只导入左上角选中的这一作。\n"
  L"\n"
  L"从实机或 xemu 取出的存档可以复制进来，但游戏会用主机的密钥检查存档，别的主机做的存档可能会显示损坏：导入后点上面「备份」卡片里的「一键重签」就能读。",
  L"Takes this game's saves from another folder: an earlier savedata folder, or a folder with UDATA in it."
  L" Only the game chosen at the top left.\n"
  L"\n"
  L"Saves taken from a console or from xemu can be copied in, but the games check them with the console's "
  L"key: saves made on another console may show as damaged: press Re-sign saves in the Backups card above after importing, and they load.")
X(AskImportFolder,
  L"用这个文件夹里的存档替换本作现在的存档吗？\n"
  L"\n"
  L"现在的存档不会被删除，会先移到一份新的备份里（标注「导入前自动备份的存档」）。",
  L"Replace this game's saves with the ones in that folder?\n"
  L"\n"
  L"The saves now in use are not deleted: they are first moved into a new backup (“saves before an import”).")
X(HelpPorts,
  L"下面列出现在接着的手柄和它们是几 P，按一下手柄上的键，对应的那一行会亮。\n\n"
  L"怎么分：Xbox 类手柄在前，PS、Switch 和其他手柄在后，依次是 1P、2P、3P、4P。游戏中途接上的手柄拿空着的最小号码；拔掉的位置空出来，其他人不变，再插回来会补上。\n\n"
  L"「交换 1P / 2P」：第一个手柄当 2P，第二个当 1P。只有一个手柄时，它就是 2P，1P 用键盘。\n\n"
  L"「都控制玩家 1」：所有手柄都按玩家 1 的按钮。\n\n"
  L"键盘的两位玩家（1P 和 2P）始终有效，不受这里影响，所以一个手柄加键盘也能两个人玩。\n\n"
  L"不要同时开着 DS4Windows 这类转换工具：它会再造出一个虚拟手柄，同一个手柄就占了两位玩家（按一个键，列表里亮两行）。",
  L"Below are the controllers connected now and whose they are; press a button and its line lights up.\n\n"
  L"The rule: Xbox-type controllers first, then PlayStation, Switch and others, as players 1, 2, 3 and 4. One plugged in during a game takes the lowest free number; "
  L"unplugged, its place is free and the others stay, and plugged in again it fills it.\n\n"
  L"“Swap 1P / 2P”: the first controller is player 2, the second player 1. A single controller is then player 2, with player 1 on the keyboard.\n\n"
  L"“All are player 1”: every controller presses player 1’s buttons.\n\n"
  L"The keyboard’s two players are always there, whatever is chosen, so one controller and the keyboard are enough for two.\n\n"
  L"Leave out converters such as DS4Windows: they add a virtual controller, so one controller takes two players' places (one press lights two lines).")
X(TabPad, L"%dP 手柄", L"%dP pad")
X(PadHintOff,
  L"下面选了「都控制玩家 1」，玩家 %d 的手柄设置现在不起作用。",
  L"“All are player 1” is chosen below: player %d\u2019s controller settings have no effect now.")
X(PadSwap, L"交换 1P / 2P", L"Swap 1P / 2P")
X(PadSwapped, L"已交换（点一下换回）", L"Swapped (click: back)")
X(PadsNone,
  L"没有接手柄。接上后会显示在这里，按键时会亮。",
  L"No controller connected. One plugged in shows here and lights up when pressed.")
X(PadXbox, L"Xbox 手柄", L"Xbox controller")
X(PadExtra, L"超过四个，不用", L"more than four: not used")
X(PadUnknown, L"认不出，用不了", L"not recognised: not used")
X(PadUnknownNote,
  L"认不出的手柄，游戏里也用不了。手柄上有 X / D 模式开关的，拨到 X（Xbox 模式）再重新插上。",
  L"A controller that is not recognised does not work in the games either. If it has an X / D mode switch, set it to X (Xbox mode) and plug it in again.")
X(PadTry, L"按一下试试", L"press a button")
X(PadStick, L"摇杆", L"stick")
X(VoiceSwitch, L"语音聊天", L"Voice chat")
X(VoiceNote,
  L"电脑的麦克风和扬声器当 Xbox 耳机用，联网对战时和对手说话。没有麦克风时游戏当作没插耳机。",
  L"The PC’s microphone and speakers as the Xbox headset, to talk with opponents online. Without a microphone the game sees no headset.")
X(VoiceMicRow, L"麦克风", L"Microphone")
X(VoiceOutRow, L"语音输出", L"Voice output")
X(VoiceDefaultDev, L"Windows 默认（通信设备）", L"Windows default (communications)")
X(UpnpRow, L"UPnP 开端口", L"UPnP")
X(UpnpNote,
  L"联网时请路由器把 Xbox Live 端口转到这台电脑，异地对手更容易连进来。路由器不支持时没有影响。",
  L"Asks the router to forward Xbox Live’s port here while online, so opponents elsewhere reach you; harmless without UPnP.")
X(TuRow, L"游戏更新", L"Title update")
X(TuCard, L"游戏更新（可选）", L"Title update (optional)")
X(TuSource, L"更新包", L"Update")
X(TuInstall, L"安装更新", L"Install")
X(TuExport, L"导出", L"Export")
X(TuNone, L"未安装：运行光盘原版", L"Not installed: the disc’s programs run")
X(TuHave, L"已安装：1、2 Ultimate 更新版", L"Installed: 1 and 2 Ultimate’s update")
X(TuOther, L"硬盘上的更新不是已知版本，不会运行", L"The update on the disk is another build: it does not run")
X(TuDone, L"更新已安装。开始游戏时会自动运行更新版。", L"Installed. The game now starts with the update.")
X(TuFailed, L"安装失败：", L"Could not install: ")
X(TuExported,
  L"已导出到 %s，别的玩家在「更新包」选这个文件夹即可安装",
  L"Exported to %s: another player chooses that folder as the update and installs")
X(TuExportFailed, L"导出失败：%s", L"Could not export: %s")
X(HelpTu,
  L"《死或生 Ultimate》的游戏更新：1、2 Ultimate 各一个更新版程序，是 Insignia 联网要求的版本。\n\n"
  L"装了：开始游戏时自动运行更新版，单机也一样。没装：运行光盘原版，可以正常单机游玩；登录 Insignia 时游戏会要求先更新。\n\n"
  L"安装有两种方式：\n"
  L"· 在游戏里登录 Insignia，游戏提示更新时按 A，自动下载安装（和真机一样）。\n"
  L"· 在这里安装：点「选择…」，选别的玩家用「导出」做出的「Dead or Alive Ultimate Update」文件夹"
  L"（也可以选另一个 Xbox 硬盘里的 TDATA\\54430006 或其中的 $u），再点「安装更新」。安装前会核对两个程序的 SHA-256，不是这个版本不会装。\n\n"
  UPDATE_FAILED_ZH L"\n\n"
  L"更新装在存档所在的 Xbox 硬盘（TDATA\\54430006\\$u），两张光盘共用。\n\n"
  L"「导出」：把装好的更新复制到一个文件夹，给别的玩家安装。\n"
  L"「卸载内容」：删掉更新，之后运行光盘原版；随时可以再装回来。",
  L"Dead or Alive Ultimate’s title update: an updated program for each of 1 and 2 Ultimate, the build Insignia asks for.\n\n"
  L"Installed: the game starts with the update, offline too. Not installed: the disc’s programs run, fine for playing on your own; "
  L"signing in to Insignia then asks for the update first.\n\n"
  L"Two ways to install it:\n"
  L"· In the game: sign in to Insignia and press A when it asks for the update; it downloads and installs, as on the console.\n"
  L"· Here: press “Choose…” and choose the “Dead or Alive Ultimate Update” folder another player made with Export "
  L"(or TDATA\\54430006 of another Xbox hard disk, or the $u in it), then press Install. Both programs’ SHA-256 are checked first; "
  L"another build is not installed.\n\n"
  UPDATE_FAILED_EN L"\n\n"
  L"The update goes onto the Xbox hard disk with the saves (TDATA\\54430006\\$u), for both discs.\n\n"
  L"Export: the installed update copied into a folder, for another player to install.\n"
  L"Uninstall: the update deleted; the disc’s programs run again. It can be installed again at any time.")

// ---- the merged launcher (docs/37 §2, §16)
X(SeriesNg, L"忍者龙剑传", L"Ninja Gaiden")
X(SeriesDoa, L"死或生", L"Dead or Alive")
X(GameNameBlack, L"忍者龙剑传 黑之章", L"Ninja Gaiden Black")
X(GameNameNg04, L"忍者龙剑传（2004）", L"Ninja Gaiden (2004)")
X(GameIsDoaU, L"这是死或生 终极版：请在左上角选「死或生」，再点「DOA1U」或「DOA2U」",
  L"This is Dead or Alive Ultimate: choose Dead or Alive at the top left, then DOA1U or DOA2U")
X(GameIsDoa3, L"这是死或生 3：请在左上角选「死或生」，再点「DOA3」",
  L"This is Dead or Alive 3: choose Dead or Alive at the top left, then DOA3")
X(GameIsDoax, L"这是死或生 沙滩排球：请在左上角选「死或生」，再点「DOAX」",
  L"This is Dead or Alive Xtreme Beach Volleyball: choose Dead or Alive at the top left, then DOAX")

// ---- Tenchu 3 (project/docs/40): its series, game, editions and the texts its pages word for it
X(SeriesTenchu, L"天诛", L"Tenchu")
X(TabTenchu3, L"天诛 参", L"Tenchu 3")
X(NameTenchu3, L"天诛 参", L"Tenchu: Return from Darkness")
X(TitleTenchu3, L"天诛 参", L"TENCHU: RETURN FROM DARKNESS") // the Start page's title
X(SubTenchu3, L"PC 原生移植 · 日版、美版与欧版（英文 / 法文）光盘",
  L"Native PC port · the Japanese, US and European (English / French) discs")
X(GameIsTenchu3, L"这是天诛 参：请在左上角选「天诛」",
  L"This is Tenchu: Return from Darkness: choose Tenchu at the top left")
X(GameCheckedT3Jp, L"已核对：天诛 参（日版 天誅 参 ～回帰ノ章～）", L"Checked: Tenchu 3 (the Japanese disc, Kaiki no Shou)")
X(GameCheckedT3Us, L"已核对：天诛 参（美版）", L"Checked: Tenchu: Return from Darkness (US)")
X(GameCheckedT3Eu, L"已核对：天诛 参（欧版：英文版与法文版，按主机语言选择）",
  L"Checked: Tenchu: Return from Darkness (Europe: English and French, chosen by the console's language)")
X(AspectNoteTenchu3,
  L"天诛 参只有 4:3 画面：游戏不读主机的宽屏设置，也不要宽屏画面",
  L"Tenchu 3 has only a 4:3 picture: it reads no widescreen setting of the console and asks for no wide picture")
X(HelpFromImageTenchu3,
  L"选择你自己的《天诛 参》光盘镜像（.iso）：日版《天誅 参 ～回帰ノ章～》、美版《Tenchu: Return from Darkness》，或欧版（英文版和法文版在同一张盘上）。extract-xiso 做的精简镜像和完整的 redump 镜像都可以。\n\n"
  L"安装会把镜像里的全部文件写到下方「游戏安装路径」的文件夹，写完后核对游戏程序的 SHA-256，确认是支持的版本。\n\n"
  L"安装中可以随时取消；已经写出的文件会留在文件夹里，再次安装时会被覆盖。核对通过后，可以把镜像移到回收站来节省空间。",
  L"Choose your own Tenchu 3 disc image (.iso): the Japanese Tenchu San: Kaiki no Shou, the US Tenchu: Return from Darkness, "
  L"or the European disc (its English and French games on one disc). Images made by extract-xiso and full Redump images both work.\n\n"
  L"Installing writes every file of the image to the game folder below, then checks the game programs’ SHA-256 to "
  L"confirm a supported build.\n\n"
  L"An install can be cancelled at any time; the files already written stay in the folder and are overwritten by the "
  L"next install. Once the check passes, the image can be moved to the Recycle Bin to save space.")
// Why an install, an export or a save's copying did not work (install.cpp, saves.cpp), after "Could not install: " and the like
X(WhyOpenImage, L"打不开镜像文件", L"the image cannot be opened")
X(WhyImageDir, L"镜像里的文件目录损坏", L"the image’s file directory is damaged")
X(WhyMakeFolder, L"建不了文件夹 %ls", L"the folder %ls cannot be made")
X(WhyCopy, L"复制不了 %ls（文件损坏、磁盘已满，或被占用）", L"%ls cannot be copied (damaged, the disk is full, or in use)")
X(WhyRead, L"读不了 %ls", L"%ls cannot be read")
X(WhyWrite, L"写不了 %ls（只读，或者被占用）", L"%ls cannot be written (read-only, or in use)")
X(WhyDelete, L"删不掉 %ls（游戏在运行？）", L"%ls cannot be deleted (is the game running?)")
X(WhyReadWrite, L"读镜像或写文件出错：%ls（镜像损坏，或者磁盘已满）", L"an error reading the image or writing %ls (a damaged image, or a full disk)")
X(WhyNothingInstalled, L"没有装任何内容", L"nothing is installed")
X(WhyNoUpdate, L"那里没有 $u 文件夹，也没有 doa2.xbe", L"no $u folder there, and no doa2.xbe")
X(WhyUpdateOther, L"doa2.xbe、doa1.xbe 缺少，或者不是移植版认识的版本", L"doa2.xbe or doa1.xbe is missing, or a build the port does not know")
X(WhyNoSaves, L"%ls 里没有存档", L"no saves in %ls")
// What was asked for did not happen
X(SettingsNotSaved,
  L"设定没有保存：写不了启动器文件夹里的 hayabusa.ini（文件是只读的，或者正被别的程序占用）。\n\n原来的文件没有变动。去掉只读、关掉占用它的程序后，再保存一次。",
  L"The settings were not saved: hayabusa.ini in the launcher’s folder cannot be written (read-only, or another program has it open).\n\n"
  L"The file is as it was. Clear read-only or close that program, then save again.")
X(ImageDeleteFailed, L"镜像没有删掉：文件是只读的，或者正被别的程序占用。",
  L"The image was not deleted: it is read-only, or another program has it open.")
X(InstallGameRunning, L"有游戏正在运行：请先关掉它，再装到已经有文件的文件夹。",
  L"A game is running: close it before installing into a folder that already holds files.")
X(MusicClearFailed, L"有几首转好的歌没有删掉：游戏正在用它们。关掉游戏后，可以自己删掉启动器文件夹里的 cache\\music。",
  L"Some converted songs were not deleted: the game has them open. Close it, then delete cache\\music in the launcher’s folder yourself.")
X(ImportBusy, L"有游戏或仪表盘正在运行，关掉它再导入", L"A game or the dashboard is running: close it before importing")
