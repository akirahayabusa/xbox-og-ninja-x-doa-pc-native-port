// Tenchu 3's wording of texts Ninja Gaiden's launcher words otherwise: X(name, Simplified Chinese, English), the name
// one of strings.inc. S() gives these while Tenchu 3 is shown (strings.cpp). Only what the port has shown is claimed
// (project/docs/40); what is not tested yet is said to be so. Texts with nothing of a game's own are Dead or Alive's
// words (strings_doa.inc), where Ninja Gaiden's quote its own measurements.

X(HelpInstalled,
  PZH_InstalledWhat L"\n\n"
  PZH_InstalledChange(L" game_tenchu3 文件夹") L"\n\n"
  PZH_InstalledCheck(L"游戏程序（欧版还有英文版 UK.xbe 和法文版 France.xbe）", L"（日版及其汉化版、美版、欧版光盘）") L"\n\n"
  PZH_KeepsSaves,
  PEN_InstalledWhat L"\n\n"
  PEN_InstalledChange(L"the game_tenchu3 folder next to the launcher") L"\n\n"
  PEN_InstalledCheck(L"the game programs (on the European disc also UK.xbe and France.xbe, its English and French games)", L" (the Japanese disc or its Chinese translation, the US or European disc)") L"\n\n"
  PEN_KeepsSaves)
X(AboutTitle, L"天诛 参 · PC 原生移植", L"Tenchu: Return from Darkness · native PC port")
X(AboutDesc,
  L"《天诛 参》（初代 Xbox）的非官方 Windows 原生移植，和忍者龙剑传、死或生在同一个启动器里，在左上角切换。支持日版《天誅 参 ～回帰ノ章～》及其简体中文汉化版、美版和欧版（英文 / 法文）光盘镜像。"
  L"美版的单人任务和双人模式都进去玩过，Insignia 登录和排行榜正常；日版、汉化版和欧版英文版只试到第一关，法文版只试过启动；存档写入还没有核对过。需要你自己合法取得的游戏镜像。",
  L"An unofficial native Windows port of Tenchu: Return from Darkness for the original Xbox, in one launcher with Ninja "
  L"Gaiden and Dead or Alive; switch at the top left. The Japanese (Kaiki no Shou, also in its Simplified Chinese translation), US and European (English / French) "
  L"disc images. The US disc’s missions and two-player modes have been played, and Insignia and its leaderboards work there; the Japanese game, its translation and the English European one are tested up to the first level, the French one only to its start; writing saves is not checked yet. Your own legally obtained game image is required.")
X(LegalText,
  PZH_LegalHead(L"FromSoftware、K2、Activision", L"天诛（Tenchu）是其权利人的商标") PZH_LegalOwnCopy L"\n\n"
  L"例外是启动器的背景图：游戏的标题画面，版权属于其权利人（FromSoftware、K2、Activision），仅作为本非商业粉丝移植的界面使用。",
  PEN_LegalHead(L"FromSoftware, K2, Activision", L"Tenchu is a trademark of its owner") L" " PEN_LegalOwnCopy L"\n\n"
  L"The exception is the launcher’s background art, the game’s title screen, which belongs to its rights holders "
  L"(FromSoftware, K2, Activision) and is used only as the interface of this non-commercial fan port.")
X(HelpConsole,
  PZH_ConsoleLanguage L"欧版光盘启动时按它选择程序：法语启动法文版，英语启动英文版（其他语言会选哪一个还没测）。日版和美版是否读它还没测。\n\n"
  PZH_ConsoleSound L"\n\n" PZH_ConsoleApplies,
  PEN_ConsoleLanguage L" The European disc chooses its program by it at start: French starts the French game, English the English one (which another language starts is not tested). Whether the Japanese and US discs read it is not tested.\n\n"
  PEN_ConsoleSound L"\n\n" PEN_ConsoleApplies)
X(HelpShadowQuality,
  PZH_NoShadowMapHere L"\n\n阴影贴图的大小：" PZH_ShadowLevels L"\n\n" PZH_ShadowCost,
  PEN_NoShadowMapHere L"\n\nThe shadow map’s size. " PEN_ShadowLevels L"\n\n" PEN_ShadowCost)
X(HelpCompileBudget,
  PZH_CompileFirst L"发布包附带的资料已经包含从开机到第一关开场，这些地方不会现编；其他地方（后面的关卡、双人模式等）第一次进去时可能卡一下。\n\n" PZH_CompileOn L"\n\n" PZH_CompileCached,
  PEN_CompileFirst L" The package holds what was made ahead from the start to the first mission’s opening, which is not compiled then; any other place (later missions, two player mode) may stutter the first time.\n\n" PEN_CompileOn L"\n\n" PEN_CompileCached)
X(SponsorText,
  L"天诛 参是接到这个启动器里的第三个系列。和前两个一样，它是从拆解原版程序做起，一处一处接到 PC 上的：画面、声音、过场、双人操作、排行榜。\n\n"
  PZH_SponsorFree L"如果觉得值一杯奶茶，" PZH_SponsorHow L"\n\n"
  PZH_SponsorNoNeed,
  L"Tenchu 3 is the third series in this launcher. Like the other two it was built up from the original program piece "
  L"by piece: graphics, sound, cutscenes, two players, the leaderboards.\n\n"
  PEN_SponsorFree L" If it feels worth a milk tea, " PEN_SponsorHow L"\n\n"
  PEN_SponsorNoNeed)
X(CpuNote,
  PZH_CpuOne L"自动分配让游戏线程分到多个性能核上，可能出现原版没有的问题，在天诛上快慢还没有比较过；遇到异常请改回单核。下次启动游戏时生效。",
  PEN_CpuOne L"Automatic spreads the game\u2019s threads over the performance cores and may bring problems the console never had; for Tenchu its speed is not compared yet. If anything goes wrong, switch back. Applies from the next start.")
X(HelpSavesCard,
  PZH_SavesWhere L"天诛 参的日版和汉化版是 46530005，美版是 41560026，欧版是 41560036（光盘各自的标题号）。存档的实际写入还没有在游玩中测过。\n"
  L"\n"
  L"所有游戏共用这一个位置。" PZH_SavesCache L"\n"
  L"\n"
  PZH_SavesFormat,
  PEN_SavesWhere L" Tenchu 3's "
  L"Japanese disc and its Chinese translation use 46530005, the US disc 41560026, the European disc 41560036 (each disc\u2019s title id). Writing saves "
  L"is not tested in real play yet.\n"
  L"\n"
  L"Every game shares this one location. " PEN_SavesCache L"\n"
  L"\n"
  PEN_SavesFormat)
X(HelpOnline,
  L"用你自己的 Insignia 账号在游戏里登录、查看排行榜。\n\n" PZH_OnlineIdentity L"\n\n" PZH_OnlineOff L"\n\n"
  L"实测：美版登录和排行榜正常；日版、汉化版、欧版的联网还没有测过。",
  L"Sign in with your own Insignia account in the game and see the leaderboards.\n\n" PEN_OnlineIdentity L"\n\n" PEN_OnlineOff L"\n\n"
  L"Tested: signing in and the leaderboards on the US disc; online play on the Japanese disc, its Chinese translation and the European disc is not tested yet.")
// The Controls page: two keyboard players and a remapping for each pad, as Dead or Alive's (GameHooks::two_boards)
X(KeyboardDefaults,
  L"这一作走路用左摇杆，十字键是换道具，所以默认键位和死或生不同：玩家 1 用 WASD 移动，T G F H 换道具，Y M U P 是右摇杆（上下左右），J K L I 是 X Y A B，O 是左扳机，Q 是右扳机，B 是 Start；玩家 2 用方向键移动，Delete 和 Page Down 换道具，小键盘 1 2 3 5 是 X Y A B，4 6 是扳机，9 0 / * 是右摇杆，+ 是 Start。" PZH_KeyboardNoPad,
  L"Defaults: this game walks with the left stick and changes items with the D-pad, so they differ from Dead or Alive\u2019s: player 1 moves with WASD, T G F H are the D-pad (items), Y M U P the right stick (up, down, left, right), J K L I are X Y A B, O the left trigger, Q the right, B is Start; player 2 moves "
  L"with the arrows, Delete and Page Down change the item, number pad 1 2 3 5 are X Y A B, 4 6 the triggers, 9 0 / * the right stick, + is Start. " PEN_KeyboardNoPad)
X(ShadowNote,
  PZH_ShadowMapSize L"这一作玩过的地方都没用到它。",
  PEN_ShadowMapSize L" Not used in what we played of this game.")
X(HelpShadowSoft, PZH_NoShadowMapHere L"\n\n" PZH_ShadowSoft L"\n\n" PZH_LittleCost PZH_NextStart,
  PEN_NoShadowMapHere L"\n\n" PEN_ShadowSoft L"\n\n" PEN_LittleCost L" " PEN_NextStart)
X(HelpAspect,
  L"天诛 参只有 4:3 画面：游戏不读主机的宽屏设置，也没有宽屏画面，所以这里只有这一项。屏幕比 4:3 宽时，画面放在中央、左右留黑边。",
  L"Tenchu 3 has a 4:3 picture only: the game does not read the console’s widescreen setting and has no widescreen picture, so this is the one choice. On a wider screen the picture is in the centre with black at the sides.")
