// Dead or Alive's wording of texts Ninja Gaiden's launcher words otherwise: X(name, Simplified Chinese, English), the name
// one of strings.inc. S() gives these while a Dead or Alive game is shown (strings.cpp), so a page asks for the text
// and gets its series' (taken from the Dead or Alive port's launcher 1.1.0, docs/37 §18 5.4).

X(HelpFromImage,
  L"选择你自己的《死或生》光盘镜像（.iso）。支持美版零售原版：终极版（两张光盘任选一张，1 和 2 都在里面）、3、沙滩排球；《死或生 3》的欧版、日版、亚洲版也可以。" PZH_ImageKinds L"启动器会认出是哪一作，"
  L"自动切换过去。\n"
  L"\n"
  PZH_InstallWrites(L"（每张盘约 4 GB）") PZH_InstallChecks L"\n\n"
  PZH_ImageCancel L"\n\n" PZH_ImageRecycle,
  L"Choose your own Dead or Alive disc image (.iso). The original US retail discs: Ultimate (either disc; both hold 1 and "
  L"2), 3, or Xtreme Beach Volleyball; and Dead or Alive 3's European, Japanese and Asian discs. " PEN_ImageKinds L" The "
  L"launcher recognises the game and changes to it.\n"
  L"\n"
  PEN_InstallWrites(L" (about 4 GB a disc)") PEN_InstallChecks L"\n\n"
  PEN_ImageCancel L"\n\n" PEN_ImageRecycle)
X(HelpInstalled,
  PZH_InstalledWhat L"1 终极版和 2 终极版用同一个文件夹。" L"\n\n"
  PZH_InstalledChange(L"文件夹（1、2 终极版是 game_dou，3 是 game_doa3，沙滩排球是 game_doax）") L"\n\n"
  PZH_InstalledCheck(L"游戏程序", L"") L"\n\n"
  PZH_KeepsSaves,
  PEN_InstalledWhat L" 1 and 2 Ultimate use the same one." L"\n\n"
  PEN_InstalledChange(L"the folder next to the launcher (game_dou for 1 and 2 Ultimate, game_doa3 for 3, game_doax for Xtreme)") L"\n\n"
  PEN_InstalledCheck(L"the game programs", L"") L"\n\n"
  PEN_KeepsSaves)
X(HelpSavesCard,
  PZH_SavesWhere L"1 终极版和 2 终极版共用 54430006（玩家档案两作通用），3 是 54430001（欧版 4D53002D），沙滩排球是 "
  L"54430007。\n"
  L"\n"
  L"四作共用这一个位置，2 终极版会在里面查找 3 和沙滩排球的存档。" PZH_SavesCache L"\n"
  L"\n"
  PZH_SavesFormat,
  PEN_SavesWhere
  L" 1 and 2 Ultimate share 54430006 (one player profile for both), 3 has 54430001 (the European disc 4D53002D), Xtreme 54430007.\n"
  L"\n"
  L"The four games share this one location; 2 Ultimate looks there for saves of 3 and Xtreme. " PEN_SavesCache
  L"\n"
  L"\n"
  PEN_SavesFormat)
X(AboutTitle, L"死或生 · PC 原生移植", L"Dead or Alive · native PC port")
X(AboutDesc,
  L"《死或生 1 终极版》《死或生 2 终极版》《死或生 3》《死或生 沙滩排球》（均为初代 Xbox）的非官方 Windows 原生移植，在左上角切换。支持美版零售原版光盘镜像，以及《死或生 3》欧版、日版、亚洲版；终极版的两张光盘任选一张，两作都能玩。"
  L"1、2 终极版能通过 Insignia 联网对战。需要你自己合法取得的游戏镜像。",
  L"An unofficial native Windows port of Dead or Alive 1 Ultimate, 2 Ultimate, 3 and Xtreme Beach Volleyball "
  L"for the original Xbox; switch at the top left. The original US retail disc images, and Dead or Alive 3's European, Japanese and Asian ones; either disc of Ultimate "
  L"has both games. 1 and 2 Ultimate play online over Insignia. Your own legally obtained game image is required.")
X(LegalText,
  PZH_LegalHead(L"Koei Tecmo、Team NINJA", L"Dead or Alive 是 Koei Tecmo 的商标") L"背景图是游戏截图，版权属于 Koei Tecmo。" PZH_LegalOwnCopy,
  PEN_LegalHead(L"Koei Tecmo, Team NINJA", L"Dead or Alive is a trademark of Koei Tecmo") L" The backgrounds are screenshots of the games, copyright Koei Tecmo. " PEN_LegalOwnCopy)
X(HelpBackupCard,
  PZH_BackupNow(L"（各作有自己的子文件夹）") L"1 终极版和 2 终极版的存档在一起。" PZH_BackupList L"\n\n"
  PZH_BackupKeeps L"\n\n"
  L"「一键重签」：1、2 终极版的玩家档案（ups.dat）除了签名，还用做档那台主机的网卡地址加了密。别的 Xbox 或 xemu 做的档案，启动器会先找出那个地址（每份约十几秒到两分钟，状态栏显示进度），再换成这台电脑的；"
  L"进行中可以看别的页面，但不能开始游戏、换游戏或做别的存档操作，关掉启动器就停止，不会写任何文件。",
  PEN_BackupNow(L" (each game has its own folder in it)") L" 1 and 2 Ultimate\u2019s saves are together. " PEN_BackupList L"\n\n"
  PEN_BackupKeeps L"\n\n"
  L"Re-sign saves: 1 and 2 Ultimate\u2019s profiles (ups.dat) are, besides signed, encrypted with the network address of the console "
  L"that made them. For a profile from another Xbox or from xemu the launcher first finds that address (about ten seconds to two "
  L"minutes each, its progress on the status line), then makes the profile again with this PC\u2019s. Meanwhile other pages can be "
  L"opened, but no game can be started or switched to and no other save action runs; closing the launcher stops it, with "
  L"nothing written.")
X(HelpAspect,
  L"画面的形状：16:9 宽屏或 4:3。2 终极版、3 和沙滩排球自己支持宽屏，选 16:9 时左右看到的更多；1 终极版是 4:3 的游戏，选什么都按 4:3 显示，左右留黑边。下方「窗口大小」的选项会跟着改变。"
  L"\n"
  L"\n"
  L"性能：同样的渲染倍数下，16:9 的像素比 4:3 多三分之一。",
  L"The picture\u2019s shape: 16:9 widescreen or 4:3. 2 Ultimate, 3 and Xtreme support widescreen themselves and "
  L"show more at the sides at 16:9; 1 Ultimate is a 4:3 game and is shown so, with black at the sides, whatever "
  L"is chosen. The window sizes below follow it.\n"
  L"\n"
  L"Performance: at the same render scale 16:9 has a third more pixels than 4:3.")
X(SponsorText,
  L"《死或生》这四作，用的是三个不同年代的 Xbox 开发包，没法做好一作就套到另外三作上：每一作都要从拆解原版程序做起，"
  L"画面、声音、存档、双人操作，一处一处接到 PC 上；接通之后再一个模式、一个场地地走，水面画错了、灯光不见了、打到一半卡住了，"
  L"就回头一条指令一条指令地查原因。\n\n"
  PZH_SponsorFree L"如果它让你又能和朋友挤在一起打上一局，觉得值一杯奶茶，"
  PZH_SponsorHow L"\n\n"
  PZH_SponsorNoNeed,
  L"These four games were built with three different generations of the Xbox development kit, so getting one to run never gave the other "
  L"three for free. Each was taken apart from its original program, its graphics, sound, saves and two-player controls joined to the PC piece "
  L"by piece, then walked through mode by mode and stage by stage: water drawn wrong, a light missing, a match that froze, each "
  L"traced back instruction by instruction.\n\n"
  PEN_SponsorFree L" If it got you and a friend side by side for another round and feels "
  L"worth a milk tea, " PEN_SponsorHow L"\n\n"
  PEN_SponsorNoNeed)
X(SysLangNote,
  L"游戏按主机的系统语言选择文字；美版有英语和日语，欧、日、亚洲版死或生 3 还有德法西意，没有的语言用英语",
  L"Games take their text from the console\u2019s language: the US discs have English and Japanese, Dead or Alive 3's European, Japanese and Asian ones also German, French, Spanish and Italian; others fall back to English")
X(HelpConsole,
  PZH_ConsoleLanguage L"四作的美版有英语和日语；欧版、日版、亚洲版《死或生 3》还有德语、法语、西班牙语和意大利语（亚洲版没有日语）。\n\n"
  PZH_ConsoleSound L"\n\n" PZH_ConsoleApplies,
  PEN_ConsoleLanguage L" The US discs of the four have English and Japanese; Dead or Alive 3\u2019s European, Japanese and Asian discs also German, French, Spanish and Italian (the Asian one no Japanese).\n\n"
  PEN_ConsoleSound L"\n\n" PEN_ConsoleApplies)
X(CpuNote,
  PZH_CpuOne L"自动分配让游戏线程分到多个性能核上，但游戏的主要计算集中在一个线程，不会更快，也可能出现原版没有的问题；遇到异常请改回单核。下次启动游戏时生效。",
  PEN_CpuOne L"Automatic spreads the game\u2019s threads over the performance cores, but most of its work is on one thread: no faster, and it may bring problems the console never had; if so, switch back. Applies from the next start.")
X(ShadowNote,
  PZH_ShadowMapSize L"四作里只有沙滩排球用到。",
  PEN_ShadowMapSize L" Of the four games only Xtreme Beach Volleyball uses one.")
X(HelpShadowQuality,
  L"阴影贴图的大小。四作里只有《死或生 沙滩排球》用阴影贴图画角色在沙滩上的影子，其他三作不用，这一项对它们没有作用。\n\n" PZH_ShadowLevels L"\n\n" PZH_ShadowCost,
  L"The shadow map’s size. Of the four games only Dead or Alive Xtreme Beach Volleyball draws one (the characters’ shadows on the sand); for the other three this setting does nothing.\n\n" PEN_ShadowLevels L"\n\n" PEN_ShadowCost)
X(HelpShadowSoft, PZH_ShadowSoft L"四作里只对沙滩排球有作用。\n\n" PZH_LittleCost PZH_NextStart,
  PEN_ShadowSoft L" Of the four games it only acts in Xtreme Beach Volleyball.\n\n" PEN_LittleCost L" " PEN_NextStart)
X(HelpEffectsNative,
  L"光晕、模糊这类特效原本画在比画面小得多的缓冲区里（《死或生 2 终极版》的光晕就是）。" PZH_EffectsNative L"\n\n" PZH_EffectsCost,
  L"Glow and blur effects are drawn into buffers far smaller than the picture (2 Ultimate’s glow is). " PEN_EffectsNative L"\n\n" PEN_EffectsCost)
X(HelpCompileBudget,
  PZH_CompileFirst L"发布包附带的预备资料已经包含四作录过的场景，这些地方不会现编；没录到的地方第一次进去可能卡一下。\n\n" PZH_CompileOn L"\n\n" PZH_CompileCached,
  PEN_CompileFirst L" The package’s files made ahead hold the scenes recorded in the four games, which are not compiled then; a place not recorded may stutter on a first visit.\n\n" PEN_CompileOn L"\n\n" PEN_CompileCached)
X(HelpDns,
  PZH_DnsCommon L"\n\n联网对战时 TUN 还会让加入房间失败（游戏的连接被分到不同线路，对手和 Insignia 看到的不是同一个地址）：对战时请关掉 TUN，或在代理规则里让游戏程序直连。",
  PEN_DnsCommon L"\n\nIn online fights TUN also makes joining a match fail (the game\u2019s connections go out different ways, so the opponent and Insignia see different addresses): turn TUN off for fights, or let the game programs go direct in the proxy\u2019s rules.")
X(LoginHow,
  PZH_LoginHow L"只有 1、2 Ultimate 能联网，《死或生 3》《沙滩排球》原版就没有。",
  PEN_LoginHow L" Only 1 and 2 Ultimate play online; Dead or Alive 3 and Xtreme never did.")
X(UninstallCount, L"%d 项", L"%d")
X(AskUninstall,
  L"从游戏硬盘上删除「%s」（%s）。\n\n之后开始游戏会运行光盘原版。更新随时可以用上面的「安装更新」装回来，或在游戏里登录 Insignia 时按提示重新下载（联网对战需要更新版）。",
  L"Deletes “%s” (%s) from the game’s hard disk.\n\nThe game then starts with the disc’s programs. The update comes back with Install above at any time, or downloads again when the game signs in to Insignia (online play needs it).")
X(HelpImportCard,
  PZH_ImportWhat L"（1 终极版和 2 终极版一起）。\n\n" PZH_ImportResign L"（美版《死或生 3》的存档不带签名，没有这个按钮，也不需要）。",
  PEN_ImportWhat L" (1 and 2 Ultimate together).\n\n" PEN_ImportResign L" (the US Dead or Alive 3 does not sign its saves: no button, and none needed).")
X(HelpOnline,
  L"用你自己的 Insignia 账号和别的玩家联网对战。四作里只有 1、2 终极版能联网，《死或生 3》《沙滩排球》原版没有 Xbox Live；主机、账号和 DNS 七作共用，所以这一页照样能管理它们。\n\n"
  PZH_OnlineIdentity L"\n\n" PZH_OnlineOff L"\n\n" L"联网对战需要游戏更新版；也可以先在「安装」页从别的玩家导出的文件夹装好。",
  L"Play other people online with your own Insignia account. Of the four games only 1 and 2 Ultimate go online; Dead or Alive 3 and Xtreme never had Xbox Live. The console, its accounts and DNS are shared by all seven games, so they can be managed here too.\n\n"
  PEN_OnlineIdentity L"\n\n" PEN_OnlineOff L"\n\n" L"Online play needs the title update; it can also be installed beforehand on the Install page, from a folder another player exported.")
