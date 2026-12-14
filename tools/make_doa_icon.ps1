# Draws launcher_doa/art/icon.ico, the icon of Dead or Alive.exe and its launcher: "DOA" in bone on a dark plate with the
# launcher's blood red bar and gold edge. Drawn here, no game art. The same plate with other lettering for another series
# (-Text, \uXXXX escapes for CJK; -SmallText for the sizes up to -SmallUpTo, where the full text cannot be read):
#   powershell -ExecutionPolicy Bypass -File tools/make_doa_icon.ps1 [-Out launcher_doa/art/icon.ico] [-Preview x.png]
#   Tenchu 3 (launcher_tenchu/art/icon.ico): -Out launcher_tenchu/art/icon.ico -Text "\u5929\u8bdb" -Font "Microsoft YaHei"
#     -Style Bold -Stretch 1 -Height 150 -Bar indigo -SmallWidth 240 -SmallHeight 210 -SmallEdge 0.6
# -SmallWidth / -SmallHeight / -SmallEdge: the text's width, height cap and outline (pixels; 0 none) up to -SmallUpTo,
# to give the letters more of a small plate. -PreviewDir <folder>: each size also as icon-<size>.png there. Paths are relative to the current folder.
param([string]$Out = "launcher_doa/art/icon.ico", [string]$Preview = "", [string]$Text = "DOA", [string]$SmallText = "",
      [int]$SmallUpTo = 24, [double]$SmallWidth = 206, [double]$SmallHeight = 0, [double]$SmallEdge = -1, [string]$Font = "Arial Black", [string]$Style = "Italic", [double]$Stretch = 1.25,
      [double]$Height = 0, [ValidateSet("red", "indigo")][string]$Bar = "red", [string]$PreviewDir = "")
$Text = [regex]::Unescape($Text); $SmallText = [regex]::Unescape($SmallText)
# the bar: the launcher's blood red, or the indigo of a night sky (Tenchu)
$barColours = @{ red = @((224, 72, 79), (140, 28, 38)); indigo = @((70, 86, 140), (24, 30, 58)) }[$Bar]
Add-Type -AssemblyName System.Drawing

function New-Picture([int]$n) {
    $b = New-Object System.Drawing.Bitmap($n, $n, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($b)
    $g.SmoothingMode = 'AntiAlias'
    $g.TextRenderingHint = 'AntiAliasGridFit'
    $g.Clear([System.Drawing.Color]::Transparent)
    $s = $n / 256.0
    # the plate: a rounded square
    $r = 44 * $s
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $a = 6 * $s; $z = 250 * $s
    $p.AddArc($a, $a, 2 * $r, 2 * $r, 180, 90)
    $p.AddArc($z - 2 * $r, $a, 2 * $r, 2 * $r, 270, 90)
    $p.AddArc($z - 2 * $r, $z - 2 * $r, 2 * $r, 2 * $r, 0, 90)
    $p.AddArc($a, $z - 2 * $r, 2 * $r, 2 * $r, 90, 90)
    $p.CloseFigure()
    $rect = New-Object System.Drawing.RectangleF(0, 0, $n, $n)
    $fill = New-Object System.Drawing.Drawing2D.LinearGradientBrush($rect, [System.Drawing.Color]::FromArgb(255, 42, 38, 48), [System.Drawing.Color]::FromArgb(255, 11, 10, 13), 90.0)
    $g.FillPath($fill, $p)
    # the slanted bar
    $g.SetClip($p)
    $bar = [System.Drawing.PointF[]]@(
        (New-Object System.Drawing.PointF((150 * $s), 0)), (New-Object System.Drawing.PointF((232 * $s), 0)),
        (New-Object System.Drawing.PointF((106 * $s), $n)), (New-Object System.Drawing.PointF((24 * $s), $n)))
    $top = $barColours[0]; $bottom = $barColours[1]
    $red = New-Object System.Drawing.Drawing2D.LinearGradientBrush($rect, [System.Drawing.Color]::FromArgb(255, $top[0], $top[1], $top[2]), [System.Drawing.Color]::FromArgb(255, $bottom[0], $bottom[1], $bottom[2]), 90.0)
    $g.FillPolygon($red, $bar)
    $g.ResetClip()
    $pen = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(230, 207, 166, 80), [Math]::Max(1.0, 7 * $s))
    $g.DrawPath($pen, $p)
    # the letters: one path, scaled to the plate's width
    $t = New-Object System.Drawing.Drawing2D.GraphicsPath
    $fam = New-Object System.Drawing.FontFamily($Font)
    $str = if ($SmallText -and $n -le $SmallUpTo) { $SmallText } else { $Text }
    $t.AddString($str, $fam, [int][System.Drawing.FontStyle]$Style, 100, (New-Object System.Drawing.PointF(0, 0)), [System.Drawing.StringFormat]::GenericTypographic)
    $tb = $t.GetBounds()
    $m = New-Object System.Drawing.Drawing2D.Matrix
    $m.Translate($n / 2, $n / 2)
    $small = $n -le $SmallUpTo
    $wide = if ($small) { $SmallWidth } else { 206 }
    $high = if ($small -and $SmallHeight -gt 0) { $SmallHeight } else { $Height }
    $k = $wide * $s / $tb.Width
    if ($high -gt 0) { $k = [Math]::Min($k, $high * $s / ($tb.Height * $Stretch)) }
    $m.Scale($k, $k * $Stretch)
    $m.Translate(-($tb.X + $tb.Width / 2), -($tb.Y + $tb.Height / 2))
    $t.Transform($m)
    $ew = if ($small -and $SmallEdge -ge 0) { $SmallEdge } else { [Math]::Max(1.5, 12 * $s) }
    if ($ew -gt 0) {
        $edge = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(255, 11, 10, 13), $ew)
        $edge.LineJoin = 'Round'
        $g.DrawPath($edge, $t)
    }
    $g.FillPath((New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 236, 231, 221))), $t)
    $g.Dispose()
    return $b
}

$sizes = 256, 64, 48, 32, 24, 16
$pngs = @()
foreach ($n in $sizes) {
    $b = New-Picture $n
    $ms = New-Object System.IO.MemoryStream
    $b.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
    $pngs += , $ms.ToArray()
    if ($Preview -and $n -eq 256) { $b.Save([System.IO.Path]::GetFullPath((Join-Path (Get-Location) $Preview))) }
    if ($PreviewDir) { $b.Save([System.IO.Path]::GetFullPath((Join-Path (Get-Location) (Join-Path $PreviewDir "icon-$n.png")))) }
    $b.Dispose()
}
$o = New-Object System.IO.MemoryStream
$w = New-Object System.IO.BinaryWriter($o)
$w.Write([uint16]0); $w.Write([uint16]1); $w.Write([uint16]$sizes.Count)
$at = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) {
    $d = $sizes[$i] % 256
    $w.Write([byte]$d); $w.Write([byte]$d); $w.Write([byte]0); $w.Write([byte]0)
    $w.Write([uint16]1); $w.Write([uint16]32); $w.Write([uint32]$pngs[$i].Length); $w.Write([uint32]$at)
    $at += $pngs[$i].Length
}
foreach ($p in $pngs) { $w.Write($p) }
[System.IO.File]::WriteAllBytes([System.IO.Path]::GetFullPath((Join-Path (Get-Location) $Out)), $o.ToArray())
"icon: $($o.Length) bytes"
