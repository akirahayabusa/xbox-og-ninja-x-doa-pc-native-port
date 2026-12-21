# What the launcher allows while it is busy or the game cannot start (the 1.0.0 list, docs/37): a copy of the launcher in a
# folder of its own, real mouse messages on its live window, a picture after each step, and what happened.
#   tools\launcher_busy.ps1 -Bin <build folder> -Game <DOA3 game folder> -Out <folder> -Saves <a Partition1 with DOA3 saves> [-Lang zh | en]
# Cases:
#   install: an install that only waits (--test-install): Play does nothing and says why; a game switch goes to the
#            install's progress, which says why; closing the window asks; "Keep installing" keeps it; "Cancel install
#            and close" closes it.
#   launch:  the game program is not a program (a text file under its name): Play says why Windows did not start it.
#   migrate: the old folder's program has a graphics preference: it carries over; the saves here go into a backup named
#            for the move.
#   rebuild: the console's save folder is relative (the launcher's folder's), one of its files in use: nothing moves.
#   running: a window of the game's class (BlackLoaderWindow) is open: installing or uninstalling Dead or Alive
#            Ultimate's update is refused (--update), nothing is written.
# A game window open would count as the game running: none may be when this starts.
param([Parameter(Mandatory = $true)][string]$Bin, [Parameter(Mandatory = $true)][string]$Game, [Parameter(Mandatory = $true)][string]$Out, [string]$Lang = 'zh', [Parameter(Mandatory = $true)][string]$Saves)
$ErrorActionPreference = 'Stop'
$launcher = 'XBOX OG NINJA x DOA PC Launcher.exe'
Add-Type -AssemblyName System.Drawing
Add-Type -Namespace NgbBusy -Name W -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool PostMessage(System.IntPtr h, uint m, System.IntPtr w, System.IntPtr l);
[DllImport("user32.dll")] public static extern bool GetClientRect(System.IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern bool PrintWindow(System.IntPtr h, System.IntPtr dc, uint flags);
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern System.IntPtr FindWindowW(string c, string t);
public struct RECT { public int L, T, R, B; }
'@
[NgbBusy.W]::SetProcessDPIAware() | Out-Null
if ([NgbBusy.W]::FindWindowW('BlackLoaderWindow', [NullString]::Value) -ne [IntPtr]::Zero) { throw 'a game window (BlackLoaderWindow) is open' }
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path -LiteralPath $Out).Path
$Game = (Resolve-Path -LiteralPath $Game).Path
$report = @()

function New-Pkg($name) {
    $d = "$Out\$name"
    Remove-Item -Recurse -Force -LiteralPath $d -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $d | Out-Null
    foreach ($f in $launcher, 'hayabusa.dll', 'Dead or Alive 3.exe', 'Dead or Alive 2 Ultimate.exe') { Copy-Item -LiteralPath "$Bin\$f" $d }
    "[launcher]`r`nmodule=doa3`r`ngame_doa3=$Game`r`nlang=$Lang`r`n" | Set-Content -LiteralPath "$d\launcher.ini" -Encoding unicode
    $d
}
function Start-L($d, [string[]]$a) {
    $p = Start-Process -FilePath "$d\$launcher" -ArgumentList $a -WorkingDirectory $d -PassThru
    $h = [IntPtr]::Zero
    for ($i = 0; $i -lt 50 -and $h -eq [IntPtr]::Zero; $i++) { Start-Sleep -Milliseconds 100; $p.Refresh(); $h = $p.MainWindowHandle }
    if ($h -eq [IntPtr]::Zero) { throw "no launcher window in $d" }
    Start-Sleep -Milliseconds 1500
    @{ p = $p; h = $h }
}
function Click($w, $x, $y) {
    $r = New-Object NgbBusy.W+RECT
    [NgbBusy.W]::GetClientRect($w.h, [ref]$r) | Out-Null
    $sc = ($r.R - $r.L) / 1180.0
    $l = [IntPtr]((([int]($y * $sc)) -shl 16) -bor (([int]($x * $sc)) -band 0xFFFF))
    [NgbBusy.W]::PostMessage($w.h, 0x200, [IntPtr]0, $l) | Out-Null
    [NgbBusy.W]::PostMessage($w.h, 0x201, [IntPtr]1, $l) | Out-Null
    [NgbBusy.W]::PostMessage($w.h, 0x202, [IntPtr]0, $l) | Out-Null
    Start-Sleep -Milliseconds 700
}
function Shot($w, $name) {
    $r = New-Object NgbBusy.W+RECT
    [NgbBusy.W]::GetClientRect($w.h, [ref]$r) | Out-Null
    $bmp = New-Object System.Drawing.Bitmap ($r.R - $r.L), ($r.B - $r.T)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $dc = $g.GetHdc(); [NgbBusy.W]::PrintWindow($w.h, $dc, 3) | Out-Null; $g.ReleaseHdc($dc); $g.Dispose()
    $bmp.Save("$Out\$name.png"); $bmp.Dispose()
}
function Check($what, $ok) { $script:report += ('{0}  {1}' -f $(if ($ok) { 'ok  ' } else { 'FAIL' }), $what) }
function Alive($w) { $w.p.Refresh(); -not $w.p.HasExited }
# where things are, in the launcher's 1180 x 700 (app.h kW, kH)
$play = @(410, 297)        # page_start.cpp: the start button, x kNavW + 56, y 268..326, 236 wide
$doa2u = @(166, 140)       # ui.cpp: the series' games, two to a row; Dead or Alive's second (2 Ultimate)
$keep = @(564, 462)        # ui.cpp ask_panel: 560 x 300 in the middle; its no and (180 wide here) yes
$stop = @(746, 462)

# --- install ---
$d = New-Pkg 'install'
$w = Start-L $d @('--test-install', '--page', '0')
Shot $w 'install-1-start'
Click $w $play[0] $play[1]
Check 'install: Play does not start the game, the launcher stays' (Alive $w)
Shot $w 'install-2-play'
Click $w $doa2u[0] $doa2u[1]
Shot $w 'install-3-switch'
[NgbBusy.W]::PostMessage($w.h, 0x10, [IntPtr]0, [IntPtr]0) | Out-Null # WM_CLOSE
Start-Sleep -Milliseconds 700
Check 'install: closing asks first' (Alive $w)
Shot $w 'install-4-close-asked'
Click $w $keep[0] $keep[1]
Check 'install: Keep installing keeps the launcher' (Alive $w)
Shot $w 'install-5-kept'
[NgbBusy.W]::PostMessage($w.h, 0x10, [IntPtr]0, [IntPtr]0) | Out-Null
Start-Sleep -Milliseconds 700
Click $w $stop[0] $stop[1]
Start-Sleep -Milliseconds 1500
Check 'install: Cancel install and close closes it' (-not (Alive $w))
if (Alive $w) { $w.p | Stop-Process }

# --- launch ---
$d = New-Pkg 'launch'
'not a program' | Set-Content -LiteralPath "$d\Dead or Alive 3.exe"
$w = Start-L $d @('--page', '0')
Click $w $play[0] $play[1]
Check 'launch: a program Windows cannot start leaves the launcher open' (Alive $w)
Shot $w 'launch-1-failed'
$w.p | Stop-Process -ErrorAction SilentlyContinue

# --- running ---
$d = New-Pkg 'running'
$fake = Start-Process python -ArgumentList @('-I', "`"$PSScriptRoot\fake_game_window.py`"", '60') -PassThru -WindowStyle Hidden
for ($i = 0; $i -lt 50 -and [NgbBusy.W]::FindWindowW('BlackLoaderWindow', [NullString]::Value) -eq [IntPtr]::Zero; $i++) { Start-Sleep -Milliseconds 100 }
if ([NgbBusy.W]::FindWindowW('BlackLoaderWindow', [NullString]::Value) -eq [IntPtr]::Zero) { throw 'the fake game window did not open' }
New-Item -ItemType Directory -Force "$d\upd" | Out-Null
foreach ($what in 'install', 'uninstall') {
    Remove-Item -LiteralPath "$d\update_test.txt" -ErrorAction SilentlyContinue
    $a = @('--module', 'doa2', '--update', $what) + $(if ($what -eq 'install') { @("`"$d\upd`"") } else { @() })
    Start-Process -FilePath "$d\$launcher" -ArgumentList $a -WorkingDirectory $d -Wait
    $t = Get-Content -LiteralPath "$d\update_test.txt" -Raw -Encoding utf8
    $script:report += "running: $what -> $($t.Trim())"
    Check "running: $what refused" ($t -match '游戏正在运行|The game is running')
}
Check 'running: nothing written to the save folder' (-not (Test-Path -LiteralPath "$d\savedata\Partition1"))
$fake | Stop-Process -ErrorAction SilentlyContinue
# --- migrate: the graphics preference and the backup's name ---
$gk = 'HKCU:\Software\Microsoft\DirectX\UserGpuPreferences'
$old = "$Out\migrate-old"
Remove-Item -Recurse -Force -LiteralPath $old -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force "$old\savedata" | Out-Null
Copy-Item -LiteralPath "$Bin\Dead or Alive 3.exe" $old
Copy-Item -Recurse -LiteralPath $Saves "$old\savedata\Partition1"
$d = New-Pkg 'migrate'
New-Item -ItemType Directory -Force "$d\savedata" | Out-Null
Copy-Item -Recurse -LiteralPath $Saves "$d\savedata\Partition1"
if (-not (Test-Path $gk)) { New-Item -Path $gk -Force | Out-Null }
New-ItemProperty -Path $gk -Name "$old\Dead or Alive 3.exe" -Value 'GpuPreference=1;' -PropertyType String -Force | Out-Null
try {
    Start-Process -FilePath "$d\$launcher" -ArgumentList @('--module', 'doa3', '--migrate-ask', "`"$old`"", '--snap', "`"$Out\migrate-1-ask.png`"", '1') -WorkingDirectory $d -Wait
    $o = "$Out\migrate-out.txt"
    Start-Process -FilePath "$d\$launcher" -ArgumentList @('--module', 'doa3', '--migrate', "`"$old`"") -WorkingDirectory $d -Wait -RedirectStandardOutput $o
    $script:report += 'migrate: ' + ((Get-Content -LiteralPath $o -Encoding Default -ErrorAction SilentlyContinue) -join ' / ')
    $v = (Get-ItemProperty -Path $gk -Name "$d\Dead or Alive 3.exe" -ErrorAction SilentlyContinue)."$d\Dead or Alive 3.exe"
    Check "migrate: the old program's graphics preference carried over ($v)" ($v -eq 'GpuPreference=1;')
    Start-Process -FilePath "$d\$launcher" -ArgumentList @('--module', 'doa3', '--snap', "`"$Out\migrate-2-saves.png`"", '5') -WorkingDirectory $d -Wait
} finally { # the test's own values only
    Remove-ItemProperty -Path $gk -Name "$old\Dead or Alive 3.exe", "$d\Dead or Alive 3.exe" -ErrorAction SilentlyContinue
}

# --- rebuild: a relative save folder, and a console file in use ---
$d = New-Pkg 'rebuild'
Add-Content -LiteralPath "$d\launcher.ini" -Value 'hdd=sd2' -Encoding unicode
New-Item -ItemType Directory -Force "$d\sd2" | Out-Null
'eeprom' | Set-Content "$d\sd2\online_eeprom.bin"; 'accounts' | Set-Content "$d\sd2\online_accounts.bin"
$lock = [IO.File]::Open("$d\sd2\online_accounts.bin", 'Open', 'Read', 'None')
Start-Process -FilePath "$d\$launcher" -ArgumentList @('--module', 'doa3', '--rebuild-now', '--snap', "`"$Out\rebuild-1-locked.png`"", '6') -WorkingDirectory $Out -Wait
$lock.Close()
Check 'rebuild, a file in use: the console stays whole' ((Test-Path "$d\sd2\online_eeprom.bin") -and (Test-Path "$d\sd2\online_accounts.bin") -and -not (Test-Path "$d\sd2\online_eeprom.bin.old"))
Check 'rebuild, a relative save folder: the launcher''s, not the working folder''s' (-not (Test-Path "$Out\sd2"))
$report | Set-Content "$Out\report.txt" -Encoding utf8
$report
