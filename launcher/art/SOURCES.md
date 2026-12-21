# Launcher art: sources

Both images come from the project author's own website, https://akirahayabusa.github.io/ngb-hurricane-patch/
(fetched 2026-10-22), where they are embedded in the page's stylesheet as data URIs. The author chose them for the
launcher (2026-10-22).

| File | Size | Where on the site | SHA-256 (first 20 hex) |
|---|---|---|---|
| `hero.jpg` | 1024x512 | `.hero .art` background (Ryu Hayabusa, Ninja Gaiden key art) | `f6b255d6bf8c0ac8ff83` |
| `texture.jpg` | 512x400 | `body::before` background (dark wood with wave and crane patterns) | `537bd25e54a4797f0308` |

The Ryu Hayabusa artwork is Koei Tecmo's. It is used here as the interface of a non-commercial fan port, at the
author's decision (2026-10-22); see the legal note in README.md.

## `hero_ng04.jpg`: the key art of the Ninja Gaiden (2004) module

Ninja Gaiden (2004)'s title screen ("PRESS START BUTTON"; the red sky, the ninja's silhouette and the logo), captured
from the user's own game running in the port (title update 1.06.04, frame 480 of run r764, 1728x972) at the author's
request (2026-11-01: "启动器切换到2004的时候，背景用ng2004标题界面的背景图，保持和ngb相同的摆放风格"). The source rectangle
x 0-1466, y 30-700 (above "PRESS START BUTTON") was placed on a 1720x860 canvas at x 254, its left and bottom 140
pixels feathered into the background's own dark red (58, 0, 0) that fills the rest, so the silhouette and the logo sit at
the top right as Ryu does in `hero.jpg`; then scaled to 1024x512 (JPEG quality 90). SHA-256 (first 20 hex):
`816d4de76dc108fe0f54`. The artwork is Koei Tecmo's.

## `sword.png`, `icon.ico`: Ninja Gaiden's programs' icon

The Dragon Sword from the game's pause menu (weapons page): its texture dumped from the user's own game with the
loader's `trace`, made into an .ico (sizes 16 to 256) for the local builds on 2026-10-22, then put into the repository
and the release at the author's decision the same day ("仍用龙剑图标"; that icon's SHA-256, first 20 hex:
`eb6e2b63165e62171b14`). The artwork is Koei Tecmo's.

On 2026-12-12 the author had it put on Dead or Alive's plate ("给忍龙的icon图片加上背景改成和DOA对称的白色斜线"):
`sword.png` is that icon's 256x256 picture as it was, kept as the source (SHA-256 `3e6ff407eab5e8a5ac5a`); `icon.ico` is
drawn from it by `tools/make_icons.py`: the sword with a dark glow over a steel-grey bar mirroring Dead or Alive's red one, on
the dark plate with the gold edge. The bar is the launcher icon's steel grey, to go with it (the author, the same day:
"忍龙背景那个对称线要和启动器里那个灰色呼应"; SHA-256 `40b90f715984eec95efe`). Both Ninja Gaiden programs carry it through PORT_ICON
(loader/CMakeLists.txt).

## `launcher.ico`: the launcher's icon

Drawn by `tools/make_icons.py`, no game art (the author's choice, 2026-12-12: "用C，字改成白色"): a steel bar (Ninja
Gaiden) and a red one (Dead or Alive) crossed as an X under a bone-white 隼 (Microsoft YaHei Bold) with a dark outline, on
the same plate. SHA-256 `12dba5ba13c0b73e8429`. Carried through LAUNCHER_ICON (loader/CMakeLists.txt).

## `launcher_tenchu/art/icon.ico`: Tenchu 3's program icon

Drawn by `tools/make_doa_icon.ps1`, no game art: Dead or Alive's plate (dark rounded square, gold edge) with an indigo bar
instead of its red one, and 天诛 in bone white (Microsoft YaHei Bold) with a dark outline. The author chose this one over
the same plate with the red bar on 2026-12-14 (the red one is hard to tell from Dead or Alive's in the taskbar), and the
same day asked for both characters at every size ("不管图标多小，天诛两字都显示全"; at first 16 and 24 pixels had 天 alone):
there the text is wider and taller on the plate (240 / 210 of 256) and its outline 0.6 pixels, so the strokes stay
apart. Command: `-Out launcher_tenchu/art/icon.ico -Text "\u5929\u8bdb" -Font "Microsoft YaHei" -Style Bold -Stretch 1
-Height 150 -Bar indigo -SmallWidth 240 -SmallHeight 210 -SmallEdge 0.6`. SHA-256 `d7ef994d11c70cdd95d2`. Carried through TENCHU_ICON (loader/CMakeLists.txt).

## `pay_wechat.jpg`, `pay_alipay.jpg`: the author's payment codes

The author's own WeChat Pay and Alipay receiving codes, given on 2026-10-23 for the launcher's "支持作者" (Support) page
("如果玩家有兴趣赞助，请备注姓名"), published as they are at the author's decision ("照原样发吧"). The WeChat one is the file as
given (828x1124); the Alipay one is the given 1708x2560 image halved to 854x1280 (JPEG quality 92). At the author's request ("把支付宝二维码中间
我的照片换成另外微信中间的图片") the photo in the Alipay code's centre (box x 738-969, y 1362-1593 of the given image) was replaced
with the WeChat code's centre picture (x 365-461, y 420-515; the WeChat badge over its corner filled from the neighbouring
pixels), scaled into the box with rounded corners; no pixel outside the box changed, so the code's modules are as given. SHA-256 (first 20
hex): `pay_wechat.jpg` `d05784b833486a388ebf`, `pay_alipay.jpg` `768f8ad648ed09abcc85`.

## `hero_doa1.jpg`, `hero_doa2.jpg`, `hero_doa3.jpg`, `hero_doax.jpg`: Dead or Alive's four games

The Dead or Alive port's launcher's backgrounds (its `launcher_doa/art/doa1.jpg` ... `doax.jpg`, 1800x1012): screenshots of the
author's own games running in that port (2026-12-04), cropped and saved as JPEG; in its package and repository at the
author's decision the same day ("发布带图"). Copied unchanged when the two launchers became one (docs/37 §18 5.3), now built
into the launcher as Ninja Gaiden's pictures are (that launcher read them from an `art` folder beside it). SHA-256 (first
20 hex): `hero_doa1.jpg` `cdd5430d21e97fec756d`, `hero_doa2.jpg` `a7c258cd8c29bf0af82d`, `hero_doa3.jpg`
`20cd142f6bea3aa84791`, `hero_doax.jpg` `ab3b99a290862b757f00`. The artwork is Koei Tecmo's, used here only as the
interface of a non-commercial fan port.

## `hero_tenchu3.jpg`: Tenchu 3's

The US game's title screen (the logo on red wood), captured from the user's own disc running in the port (2026-12-21,
`--scale 4 --aniso 16`, 1720x1290, a moment "PRESS START BUTTON" was faded out), at the author's request the same day
("天诛的预览图就用美版标题界面，截出标题部分"). The screen from y 205 to 990 (above the copyright notice), scaled to 1040 wide,
is at the top right of an 1800x1012 canvas, so the logo stands above the page's title in both languages; the left and what is
below go on with the screen's own plain wood (x 200-1500, y 600-960), mirrored; brightened 1.5 times, since the launcher draws it
at 0.62 over its dark page (JPEG quality 92). SHA-256 (first 20 hex): `9f97e2245228d14e8d70`. The artwork is its rights holders' (FromSoftware, K2,
Activision), used here only as the interface of a non-commercial fan port.
