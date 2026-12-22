// Ninja Gaiden's own wording of texts strings.inc words for every series (strings.cpp kNgText): only what is really
// Ninja Gaiden's (its measurements, its editions, its features). A paragraph it shares with strings.inc is a part
// (strings_parts.h). docs/48 P36.
X(HelpAntiAlias,
  PZH_AntiAlias L"\n\n性能（集成显卡实测，第一章，帧时间中位数）：3× 渲染时关 6.1 毫秒、2× 5.7、4× 10.7、8× 23.8（游戏变慢）；1× 渲染时 8× 与关闭相同（4.65 毫秒）。",
  PEN_AntiAlias L"\n\nPerformance (integrated GPU, chapter 1, median frame time): at 3× render scale off 6.1 ms, 2× 5.7, 4× 10.7, 8× 23.8 (the game slows down); at 1×, 8× costs nothing (4.65 ms).")
X(HelpVSync,
  PZH_VSync L"\n\n性能：独占全屏下实测几乎没有代价（第一关同一段路的游戏速度）：集显 60 Hz 屏幕 96.9%（关闭时 97.0%），集显 165 Hz 96.6%（关闭时 96.6%），独显 60 Hz 97.1%（关闭时 97.1%）。",
  PEN_VSync L"\n\nPerformance: measured at almost no cost in exclusive fullscreen (game speed over the same stretch of chapter 1): integrated GPU at 60 Hz 96.9% (97.0% off), at 165 Hz 96.6% (96.6% off), dedicated GPU at 60 Hz 97.1% (97.1% off).")
X(HelpSeamFill,
  PZH_SeamWhat L"在本游戏中实测作用很小：第 1 章一帧只改了约 415 万像素中的 72 个，放大也看不出差别。默认关闭；只有接缝明显时才开（MSAA 开启时无效）。\n\n"
  L"渲染画面达到窗口的 3 倍以上时，一条裂缝缩小后最多只占屏幕像素的三分之一，会被平均掉，这一项自动不做。\n\n" PZH_LittleCost,
  PEN_SeamWhat L" In this game it does very little: one chapter-1 frame had 72 of about 4.1 million pixels changed, invisible even zoomed in. Off by default; turn it on only if cracks are visible (MSAA makes it do nothing).\n\n"
  L"When the 3D picture is at least three times the window’s size, a crack is a third of a window pixel at most once scaled down and is averaged away; this step is then skipped.\n\n" PEN_LittleCost)
X(HelpShadowQuality, L"Ryu 等角色的影子所用阴影贴图的分辨率。低 = Xbox 原版 128×128，影子边缘有明显锯齿；中（默认）以上边缘平滑，高与极高只再细一点。\n\n性能：影响很小。集成显卡实测低 / 中 / 极高的平均帧时间是 10.1 / 9.3 / 9.6 毫秒，差别在测量误差之内。",
  L"The resolution of the shadow map behind the characters\u2019 shadows. Low = the Xbox\u2019s 128\u00D7128, with jagged shadow edges; medium (the default) and up are smooth, high and ultra only a little finer.\n\nPerformance: very small. Measured on integrated graphics: 10.1 / 9.3 / 9.6 ms a frame on average at low / medium / ultra, within measurement noise.")
X(HelpShadowSoft, L"角色影子的边缘按原机显卡的方式柔化：对阴影贴图周围 2×2 个点分别比较深度再混合（PCF，原机这一代显卡在阴影贴图开线性过滤时由硬件完成），"
    L"边缘是柔和的渐变，而不是硬边和锯齿。在所选的阴影分辨率上柔化：分辨率越高，边缘越细越平滑。关闭后为以前的做法：只比较一次，边缘硬朗。\n\n"
    L"性能影响很小（只多读几次阴影贴图，只在画影子的地方）。下次开始游戏时生效。",
  L"Character shadows get the soft edge of the console\u2019s GPU: four texels of the shadow map around each pixel are "
    L"compared and blended (percentage-closer filtering, done in hardware by that generation of GPUs when the shadow "
    L"map is filtered linearly), instead of a hard, stepped edge. It works at the chosen shadow resolution: the higher, "
    L"the finer and smoother the edge. Off: the earlier way, one compare, a hard edge.\n\n"
    L"Little cost (a few more shadow-map reads, only where shadows are drawn). Takes effect the next time the game starts.")
X(HelpCompileBudget,
  PZH_CompileFirst L"发布包附带的种子已经包含作者录过的内容（标题、待机演示、黑之章第 1–4 章、2004 第 1 章和第 2 章前半），这些地方不会现编；种子还没覆盖的地方（后面的章节），第一次进去时可能卡一下。\n\n"
  L"打开后，每帧当场编译最多用 4 ms，超出的着色器放到后台线程编译，编好之前用到它的东西先不画。这样卡顿变短（实测没有种子时最差一帧 237 → 98 ms），代价是进新区域时可能有几帧缺东西（实测约 4 帧），之后恢复正常。\n\n" PZH_CompileCached,
  PEN_CompileFirst L" The package\u2019s seed covers what the author recorded (the title, the attract demo, chapters 1-4 of Black, chapter 1 and half of 2 in 2004), so nothing compiles there; where the seed does not reach yet (later chapters) a first visit may stutter.\n\n"
  L"On, a frame spends at most 4 ms compiling; the shaders past that compile on background threads, and what uses them is not drawn until they are ready. Shorter stutters (with no seed, the worst frame 237 -> 98 ms measured), but entering a new area may show a few frames with pieces missing (about 4 measured), then all is back.\n\n" PEN_CompileCached)
X(HelpEffectsNative,
  L"光晕、灯光、模糊这些特效原本画在 320×240、160×120 之类的小缓冲区里。" PZH_EffectsNative L"\n\n" PZH_EffectsCost L"集成显卡实测平均帧时间 7.97 对 7.63 毫秒，差别在测量误差内。",
  L"Glow, light and blur effects are drawn into small buffers (320×240, 160×120 and so on). " PEN_EffectsNative L"\n\n" PEN_EffectsCost L" Measured on integrated graphics: 7.63 against 7.97 ms a frame on average, within measurement noise.")
X(HelpResolution,
  PZH_Resolution L"集成显卡（Iris Xe）实测：3× 流畅；6× 在简单画面还行；10× 几乎每帧都卡。" PZH_ResolutionAdvice,
  PEN_Resolution L" Measured on integrated graphics (Iris Xe): 3× runs smoothly, 6× is fine in simple scenes, 10× stutters almost every frame." PEN_ResolutionAdvice)
X(HelpBackupCard, PZH_BackupNow(L"（2004 是 savedata_backups_ng2004）") PZH_BackupList L"\n\n"
    L"还原、导入、导出都不会删除任何存档：被替换的存档会先移到一份新的备份里。游戏运行中不能备份、还原、导入或导出。",
  PEN_BackupNow(L" (savedata_backups_ng2004 for 2004)") L" " PEN_BackupList L"\n\nRestoring, importing and exporting never delete a save: what is replaced is first moved "
    L"into a new backup. None of these runs while the game is running.")
