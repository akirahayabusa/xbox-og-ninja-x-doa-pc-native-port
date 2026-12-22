// Paragraphs more than one launcher text shows: each written once here, in both languages, and used by name in strings*.inc
// (PZH_x in a text's Chinese, PEN_x in its English). A series' own file holds only what is really its own; a paragraph
// every series shows the same goes here, or the whole text stays in strings.inc alone (docs/48 P36: copies drifted apart,
// and a fix reached one copy only). Only strings.cpp includes this.
#pragma once

// ---- Online (Insignia): the same console, accounts and DNS for all seven games ----

#define PZH_OneConsole L"七作共用这一台主机：在任何一作里注册过，其他作品都能用。"
#define PEN_OneConsole L"The seven games share this one console: registered in any of them, it serves them all."
#define PZH_OnlineIdentity \
    L"游戏用的是存档目录里的主机身份（online_eeprom.bin）和账号（online_accounts.bin），有两种来源：在本页「新建主机」再「注册主机」；" \
    L"或点「从 xemu 导入」，复制你在 xemu 里注册好的那台主机和它的账号（以后在 xemu 里新建了账号，再导入一次就会补进来，本机已有的账号不受影响；" \
    L"xemu 的文件只读，不会被修改，也不会上传到别处）。" PZH_OneConsole L"\n\n" \
    L"存档目录里的 online_eeprom.bin 就是你的主机身份：不要把它发给别人。"
#define PEN_OnlineIdentity \
    L"The game uses the console identity (online_eeprom.bin) and accounts (online_accounts.bin) in the save folder, from either of " \
    L"two places: New console, then Register, on this page; or Import, which copies the console you registered in xemu and its " \
    L"accounts (accounts you make in xemu later come over with another Import, the ones here stay as they are; xemu’s files are " \
    L"only read, never changed or sent anywhere). " PEN_OneConsole L"\n\n" \
    L"online_eeprom.bin in the save folder is your console’s identity: do not give it to anyone."

#define PZH_OnlineOff \
    L"默认关闭；关闭时游戏看不到网络。用的是从 xemu 导入的主机时，xemu 在运行就不会开联网，因为同一台主机不能同时登录两次；本机新建的主机不受影响。"
#define PEN_OnlineOff \
    L"Off by default; off, the game sees no network. With a console imported from xemu, the port stays offline while xemu runs, " \
    L"since one console cannot sign in twice; a console made here is not affected."

#define PZH_LoginHow L"在游戏的联网菜单里选自己的玩家代号登录。还没有账号：看「注册步骤」，在 xemu 里或直接在移植版里注册。"
#define PEN_LoginHow \
    L"In the game’s online menu, choose your gamertag. No account yet: see How to register (in xemu, or right here in the port)."

#define PZH_DnsCommon \
    L"游戏登录前要先用 DNS 查到 Insignia 服务器的地址。下面两个名字很像，但不是一回事：\n" \
    L"· Insignia 公网 DNS：Insignia 架在网上的 DNS 服务器（46.101.64.175），什么都不用装。\n" \
    L"· 本地 InsigniaDNS.exe：从 Insignia 下载、在你电脑上运行的小程序，在这台电脑的局域网地址（如 192.168.x.x）上回答查询，127.0.0.1 不行。\n\n" \
    L"查询方式选「Insignia 公网 DNS」（推荐）：所有查询都转给它，不用开 InsigniaDNS.exe，也不管 xemu 里怎么设定。\n\n" \
    L"选「本地 InsigniaDNS.exe」：所有查询转给一台运行它的电脑，地址在这里填（「找本机」自动找）；换了电脑或网络只要改这里。\n\n" \
    L"开着代理（Clash 等）的 TUN 时，公网 DNS 会被截走（「检查网络」答出 198.18.x.x / 198.19.x.x）。" \
    L"办法：先关 TUN，启动 InsigniaDNS.exe，再开 TUN，然后选「本地 InsigniaDNS.exe」。或者直接关掉 TUN。"
#define PEN_DnsCommon \
    L"Before signing in the game looks up Insignia’s servers through DNS. Two things have nearly the same name:\n" \
    L"· Insignia’s public DNS: Insignia’s DNS server on the internet (46.101.64.175); nothing to install.\n" \
    L"· Local InsigniaDNS.exe: a small program from Insignia running on your PC; it answers on that PC’s LAN address (such as " \
    L"192.168.x.x), not on 127.0.0.1.\n\n" \
    L"“Insignia public DNS” (recommended): every lookup goes to it, with no InsigniaDNS.exe and whatever xemu was set to.\n\n" \
    L"“Local InsigniaDNS.exe”: every lookup goes to a PC running it, at the address entered here (“This PC” finds it); on another " \
    L"PC or network, change it here.\n\n" \
    L"With a proxy’s (Clash etc.) TUN on, public DNS is captured (Check network answers 198.18.x.x / 198.19.x.x). Turn TUN off, " \
    L"start InsigniaDNS.exe, turn TUN back on, then choose “Local InsigniaDNS.exe”. Or just turn TUN off."

// how to register, either way's last step
#define PZH_RegisterDone L"「本机账号」一行显示你的玩家代号就完成了。"
#define PEN_RegisterDone L"The Accounts row then shows your gamertag."

// ---- The console's settings (system language, sound): every game's ----

#define PZH_ConsoleLanguage \
    L"系统语言：初代 Xbox 主机设置里的 Language。游戏启动时读它，按它决定默认的菜单文字、字幕或语音；游戏里没有的语言一般会用英语。"
#define PEN_ConsoleLanguage \
    L"Console language: the Language in the original Xbox’s settings. Games read it at start and pick their menus, subtitles or " \
    L"voices from it; a language a game lacks usually means English."

#define PZH_ConsoleSound \
    L"声音：主机的模拟音频输出。单声道把所有声音混成一路；立体声为默认；杜比环绕（Dolby Surround）把后方声道编码进两路立体声，接支持 Pro Logic 的功放可以解出后置。\n\n" \
    L"数字输出：打开 Dolby Digital / DTS 后，游戏按 5.1 声道混音，移植版以 5.1 输出（前左、前右、中置、低音、后左、后右）；音箱不足 6 声道时由 Windows 自动往下混。" \
    L"电脑只有一路输出，所以数字输出开启时「声音」一项不起作用（原机上它管的是 AV 线的模拟输出）。"
#define PEN_ConsoleSound \
    L"Sound: the console\u2019s analog output. Mono mixes everything into one channel; stereo is the default; Dolby Surround matrixes " \
    L"the rear channels into the two (a Pro Logic receiver takes them back out).\n\n" \
    L"Digital output: with Dolby Digital or DTS on, games mix for 5.1 and the port sends 5.1 out (front left / right, centre, " \
    L"LFE, back left / right); Windows folds it for fewer speakers. The PC has one output, so with the digital output on, Sound " \
    L"has no effect (on the console it is the AV cable\u2019s analog output)."

#define PZH_ConsoleApplies L"这些设置七作共用，在哪一作里改都一样，下次开始游戏时生效。"
#define PEN_ConsoleApplies L"The seven games share these settings, wherever they are changed; they take effect the next time a game starts."

// ---- Controls ----

// player 2's spare keys (padlayout.h: every two-player keyboard has them)
#define PZH_KeyboardNoPad L"没有小键盘时，玩家 2 还可以用 , . / ; 和 [ ]，' 是 Start。用小键盘要打开 NumLock。"
#define PEN_KeyboardNoPad L"Without a number pad player 2 also has , . / ; and [ ], with ' as Start. The number pad needs NumLock on."

// the keyboard help's last lines
#define PZH_KeysFront L"键盘与手柄可以同时使用；只有游戏窗口在最前面时按键才有效。"
#define PEN_KeysFront L"Keyboard and controllers work together; keys count only while the game\u2019s window is in front."
#define PZH_KeysCost L"性能：没有影响（按键状态在游戏读手柄时一起读取，开销可以忽略）。"
#define PEN_KeysCost L"Performance: none (the keys are read along with the controller, at a negligible cost)."

// ---- Start page ----

// the CPU cores setting's note: its first sentence
#define PZH_CpuOne L"单核最接近 Xbox，也最稳定。"
#define PEN_CpuOne L"One core is closest to the Xbox and the most stable. "

// ---- Graphics ----

// brightness and gamma
#define PZH_GainOnTop L"它在游戏自己的亮度设定之上再调整，1.00 为不调整"
#define PEN_GainOnTop L"It applies on top of the game\u2019s own brightness setting; 1.00 changes nothing"
#define PZH_EveryFrame L"性能：没有影响，这一步每帧本来就会做。"
#define PEN_EveryFrame L"Performance: none; this step runs every frame anyway."
// clearing the shader cache
#define PZH_CacheAgain L"下次启动游戏会重新编译着色器，可能需要多等一会儿。"
#define PEN_CacheAgain L"The next start will compile the shaders again and may take a little longer."

#define PZH_AntiAlias \
    L"让物体边缘的锯齿变平滑。\n\n" \
    L"FXAA（默认）：画面缩放到窗口之后按窗口大小做的一道柔化，几乎不耗性能。渲染画面达到窗口的 2 倍以上时，缩小本身就是超采样（每个屏幕像素取它覆盖的全部渲染像素的平均），FXAA 不再额外处理。\n\n" \
    L"MSAA 2×/4×/8×：多重采样，3D 画面的边缘在绘制时就每像素取多个采样，比 FXAA 清晰，不糊贴图。Direct3D 9 下显卡提供的最高就是 8×。和低渲染倍数（1×–2×）搭配效果最好；3× 以上的渲染本身已经超采样，再开 MSAA 差别很小、代价却随倍数变大，集成显卡上可能掉帧。开 MSAA 时「填补模型接缝」不起作用。"
#define PEN_AntiAlias \
    L"Smooths jagged edges.\n\n" \
    L"FXAA (the default): a filter at the window’s size after the picture is scaled to it, almost free. When the 3D picture is at least twice the window’s size, the scaling down is supersampling by itself (each window pixel is the average of every rendered pixel it covers) and FXAA is not applied.\n\n" \
    L"MSAA 2×/4×/8×: multisampling: the 3D picture’s edges are drawn with several samples a pixel, sharper than FXAA and without blurring textures. 8× is the most graphics cards offer under Direct3D 9. It suits a low render scale (1×–2×) best; from 3× the rendering is already supersampled, so MSAA adds little, costs more the higher it goes, and may drop frames on an integrated GPU. Seam fill does nothing while MSAA is on."

#define PZH_VSync \
    L"只在「独占全屏」下起作用：等显示器刷新时才换画面，防止画面横向撕裂。窗口和无边框全屏的画面由 Windows 桌面合成显示，本来就不会撕裂，这时这一项不起作用。\n\n" \
    L"关闭时延迟最低，仍会撕裂；在 60 Hz 一类的屏幕上，撕裂线被放在刷新的间隙或画面最上、最下的边缘，画面中间基本看不到。「全屏时用 60 Hz」在独占全屏下、「低延迟呈现」都要打开这一项才起作用。"
#define PEN_VSync \
    L"Works only in exclusive fullscreen: the picture changes only when the display refreshes, so it never tears horizontally. In a window or borderless fullscreen Windows' desktop compositor shows the picture and it never tears anyway; this setting does nothing there.\n\n" \
    L"Off gives the least lag and still tears; on a 60 Hz-class screen the tear is put between refreshes or at the very top or bottom of the picture, hardly ever in the middle. \u201C60 Hz in fullscreen\u201D in exclusive fullscreen, and \u201CLow-latency present\u201D, work only with this on."

#define PZH_SeamWhat L"把模型拼接处在高渲染倍数下露出的细小裂缝补起来（由周围的颜色填上）。"
#define PEN_SeamWhat L"Fills the hairline cracks that open where model pieces meet at high render scales (with the colour around them)."
#define PZH_LittleCost L"性能：影响很小。"
#define PEN_LittleCost L"Performance: very small."

#define PZH_ShadowMapSize L"阴影贴图的大小，以 Xbox 原版为 1×。"
#define PEN_ShadowMapSize L"The shadow map’s size, the Xbox’s being 1×."
#define PZH_ShadowLevels L"低 = Xbox 原版大小，影子边缘较粗；中（默认）为 4 倍，高、极高再细一些。"
#define PEN_ShadowLevels L"Low is the Xbox’s size, with coarser edges; Medium (the default) is 4 times it, High and Ultra finer still."
#define PZH_ShadowCost L"性能：影响很小（在忍者龙剑传上实测，差别在测量误差之内）。"
#define PEN_ShadowCost L"Performance: very little (measured on Ninja Gaiden: within the measurement\u2019s noise)."
// Tenchu 3 draws none of its shadows with a shadow map where it was played
#define PZH_NoShadowMapHere L"我们玩过的地方（美版的几个任务和双人模式）影子都不是用阴影贴图画的，所以这一项在这一作里很可能看不出作用。"
#define PEN_NoShadowMapHere L"In what we played (some missions and the two-player modes of the US disc) no shadow was drawn with a shadow map, so this setting probably shows no difference here."
#define PZH_ShadowSoft L"影子的边缘按原机显卡的方式柔化：在阴影贴图上取周围 2×2 个点分别比较再混合（PCF），边缘是柔和的渐变而不是硬边。关闭后只比较一次，边缘硬朗。"
#define PEN_ShadowSoft L"Shadow edges softened as the console’s graphics chip does it: 2×2 points of the shadow map compared and blended (PCF), a soft gradient rather than a hard edge. Off: one comparison, hard edges."
#define PZH_NextStart L"下次开始游戏时生效。"
#define PEN_NextStart L"Takes effect the next time the game starts."

// a setting that changes nothing until turned on (ahead of other programs, the console's thread order)
#define PZH_OffAsBefore L"默认关闭。关闭时和以前的版本完全一样。"
#define PEN_OffAsBefore L"Off by default; off, it is exactly as earlier versions."
// the console's thread order needs the game's threads on one core: its row's note and its help
#define PZH_PassAuto L"「CPU 核心分配」为自动分配时不生效"
#define PEN_PassAuto L"No effect while CPU cores is Automatic"

#define PZH_CompileFirst L"实验性功能，默认关闭。\n\n游戏第一次用到某个着色器时要先编译，每个 2–40 ms。"
#define PEN_CompileFirst L"Experimental, off by default.\n\nThe first time the game uses a shader it has to be compiled, 2–40 ms each."
#define PZH_CompileOn L"打开后，每帧当场编译最多用 4 ms，超出的放到后台线程编译，编好之前用到它的东西先不画：卡顿变短，代价是可能有几帧缺东西。"
#define PEN_CompileOn L"On: at most 4 ms a frame compiled at once, the rest on background threads, and what needs them is not drawn until they are ready: shorter stutters, at the price of a few frames with things missing."
#define PZH_CompileCached L"已经编过一次的着色器会记进缓存，以后不再受影响。觉得缺画面比卡一下更难受就保持关闭。"
#define PEN_CompileCached L"A shader compiled once is kept in the cache and never affects later play. Keep it off if missing pieces bother you more than a brief stutter."

#define PZH_EffectsNative L"默认（关）把它们和画面一起放大并平滑；打开则保持 Xbox 原来的大小，光晕更柔、颗粒更粗，更接近原版主机的样子。"
#define PEN_EffectsNative L"Off (the default) scales them with the picture and smooths them; on keeps them at the Xbox’s size: softer, coarser glows, closer to the original console."
#define PZH_EffectsCost L"性能：影响很小，打开反而稍省。"
#define PEN_EffectsCost L"Performance: very small; on is slightly cheaper."

// %ls: the game's own picture on the Xbox (S_game: GameInfo::buffer_w x buffer_h)
#define PZH_Resolution \
    L"游戏 3D 画面实际画出来的像素数，画好后再缩放到窗口或屏幕。倍数是相对这一作在 Xbox 上的 %ls；「跟随窗口」按窗口的实际像素来画。倍数越高，边缘越锐利、细节越清楚。\n\n" \
    L"性能：这是最影响性能的一项，像素数随倍数的平方增加（2× 是原版的 4 倍像素，4× 是 16 倍）。"
#define PEN_Resolution \
    L"How many pixels the game’s 3D picture is drawn with before it is scaled to the window or screen. The scale is relative to this game’s %ls on the Xbox; “Window size” draws at the window’s own pixels. Higher is sharper.\n\n" \
    L"Performance: the setting that matters most. Pixels grow with the square of the scale (2× is 4 times the pixels, 4× 16 times)."
#define PZH_ResolutionAdvice L"低配电脑建议 2×–3×，独立显卡可以选更高。"
#define PEN_ResolutionAdvice L" Low-end machines: 2×–3×; a dedicated card can go higher."

// ---- Saves, installing ----

// the Saves page: where the games write (each its own title folders), the cache folders, the format
#define PZH_SavesWhere L"游戏把存档写在模拟的 Xbox 硬盘里：位置下的 Partition1\\UDATA 与 TDATA。"
#define PEN_SavesWhere L"The game writes its saves to the emulated Xbox hard disk: Partition1\\UDATA and TDATA under the location."
#define PZH_SavesCache L"cache_ 开头的文件夹是游戏的缓存，各作分开，删掉后下次启动会重新生成。"
#define PEN_SavesCache L"The folders starting with cache_ are the games\u2019 caches, one for each; deleted, they are made again at the next start."
#define PZH_SavesFormat L"存档是标准 Xbox 格式；复制整个 savedata 文件夹就是完整备份。位置在 launcher.ini 的 hdd 里设定，默认是启动器旁的 savedata 文件夹。"
#define PEN_SavesFormat L"The saves are in the standard Xbox format; a copy of the whole savedata folder is a full backup. The location is launcher.ini’s hdd, by default the savedata folder beside the launcher."

// the backups card: the first sentence takes where each game's backups go (a literal, may be empty)
#define PZH_BackupNow(where) L"「立即备份」把本作的存档复制到启动器旁的 savedata_backups 文件夹" where L"，每份以日期时间命名。"
#define PEN_BackupNow(where) L"\u201CBack up now\u201D copies the game\u2019s saves into the savedata_backups folder beside the launcher" where L", one dated folder each."
#define PZH_BackupList L"列表里是最近 3 份备份，「还原」用选中的那份替换现在的存档；更早的备份在「打开备份文件夹」里。"
#define PEN_BackupList L"The 3 newest are listed; \u201CRestore\u201D replaces the saves in use with the chosen one (older backups are in \u201COpen backups\u201D)."
#define PZH_BackupKeeps L"还原和导入都不会删除任何存档：被替换的存档会先移到一份新的备份里。游戏运行中不能备份、还原或导入。"
#define PEN_BackupKeeps L"Restoring and importing never delete a save: what is replaced is first moved into a new backup. None of these runs while the game is running."
// the import card (it ends where a series says more)
#define PZH_ImportWhat L"把另一个文件夹里本作的存档拿来用。可以选：以前用过的 savedata 文件夹，或里面有 UDATA 的文件夹。只导入左上角选中的这一作"
#define PEN_ImportWhat L"Takes this game\u2019s saves from another folder: an earlier savedata folder, or a folder with UDATA in it. Only the game chosen at the top left"
#define PZH_ImportResign L"从实机或 xemu 取出的存档可以复制进来，但游戏会用主机的密钥检查存档，别的主机做的存档可能会显示损坏：导入后点上面「备份」卡片里的「一键重签」就能读"
#define PEN_ImportResign L"Saves taken from a console or from xemu can be copied in, but the games check them with the console\u2019s key: saves made on another console may show as damaged: press Re-sign saves in the Backups card above after importing, and they load"

// the image helps: either kind of image
#define PZH_ImageKinds L"extract-xiso 做的精简镜像和完整的 redump 镜像都可以。"
#define PEN_ImageKinds L"Both a trimmed extract-xiso image and a full redump image will do."
#define PZH_ImageCancel L"安装中可以随时取消；已经写出的文件会留在文件夹里，再次安装时会被覆盖。"
#define PEN_ImageCancel L"You can cancel at any time; the files written so far stay in the folder and are overwritten by the next install."
#define PZH_ImageRecycle L"核对通过后，可以把镜像移到回收站来节省空间；以后需要时，还能从回收站还原。"
#define PEN_ImageRecycle L"Once the check passes you can move the image to the Recycle Bin to save space, and restore it from there later."

#define PZH_InstalledWhat L"这里是游戏所在的文件夹：从镜像安装时装到这里，开始游戏时也从这里启动。"
#define PEN_InstalledWhat L"This is the game\u2019s folder: an install from an image goes here, and the game starts from here."
// "Change" and the check: where "Default" goes, what is hashed and which builds pass (literals, the builds may be empty)
#define PZH_InstalledChange(home) L"点「更改…」选一个文件夹：如果里面已经有解包好的游戏（有 default.xbe），就直接使用，不需要重新安装；如果是空文件夹，就可以从上方的镜像安装到这里。「默认路径」会改回启动器旁边的" home L"。"
#define PEN_InstalledChange(home) L"Choose a folder with \u201CChange\u201D: if the game is already extracted there (a folder with default.xbe in it), it is used as it is, with no need to install again; if the folder is empty, install into it from an image above. \u201CDefault\u201D goes back to " home L"."
#define PZH_InstalledCheck(what, builds) L"核对会计算" what L"的 SHA-256：金色的「已核对」表示是支持的版本" builds L"；红色表示缺少文件或是别的版本，游戏可能无法启动。"
#define PEN_InstalledCheck(what, builds) L"The check computes the SHA-256 of " what L": a gold \u201CChecked\u201D line means a supported build" builds L"; red means a file is missing or another build, and the game may not start."
#define PZH_KeepsSaves L"存档不在游戏文件夹里，更换路径不会影响存档。"
#define PEN_KeepsSaves L"Saved games are not kept in the game folder, so changing it does not touch them."

// the image helps' install step: what is written where (the size, as a part of the literal, may be empty), then the
// check install.cpp makes on the written copy (check_game: the game programs' SHA-256, the same for every game)
#define PZH_InstallWrites(size) L"安装会把镜像里的全部文件" size L"写到下方「游戏安装路径」的文件夹"
#define PEN_InstallWrites(size) L"Installing writes every file of the image" size L" to the game folder below"
#define PZH_InstallChecks L"，写完后核对游戏程序的 SHA-256，确认是支持的版本。"
#define PEN_InstallChecks L", then checks the game programs\u2019 SHA-256 to confirm a supported build."

// ---- Settings pages' "Restore defaults" ----

#define PZH_ResetSave L"按「保存」后才会生效；其他页的设定不受影响。"
#define PEN_ResetSave L"It takes effect once saved; the other pages keep their settings."

// ---- About ----

// the legal note's first lines: who the project is not tied to, whose trademark the series is; then the last line
#define PZH_LegalHead(who, mark) L"本项目与 " who L" 及 Microsoft 无关，也未获其认可。" mark L"，Xbox 是 Microsoft 的商标。本程序不含游戏代码或数据，也不含 Microsoft Xbox 开发包的代码。"
#define PEN_LegalHead(who, mark) L"This project is not affiliated with or endorsed by " who L" or Microsoft. " mark L"; Xbox is a trademark of Microsoft. This program contains no game code or data and no code from the Microsoft Xbox Development Kit."
#define PZH_LegalOwnCopy L"请使用自己合法取得的游戏。"
#define PEN_LegalOwnCopy L"Please use your own legally obtained copy of the game."

// the sponsor page: how to send one (after "feels worth a milk tea, "), and the last paragraph
#define PZH_SponsorHow L"扫下面任意一个码就好（微信、支付宝）。转账时请备注姓名或昵称，好让我知道这份心意来自谁。"
#define PEN_SponsorHow L"either code below works (WeChat Pay, Alipay). Please put your name or nickname in the note, so I know who it came from."
#define PZH_SponsorFree L"它是免费的，以后也一直免费，赞不赞助都不影响你玩到的任何内容。"
#define PEN_SponsorFree L"It is free and will stay free; nothing in it depends on a donation."
#define PZH_SponsorNoNeed L"不方便也完全没关系：玩得开心，遇到问题告诉我，一样是在帮它变得更好。"
#define PEN_SponsorNoNeed L"If not, that is perfectly fine: enjoy playing, and tell me about anything that goes wrong. That helps just as much."

