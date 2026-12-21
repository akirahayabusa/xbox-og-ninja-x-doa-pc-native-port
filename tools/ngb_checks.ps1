# The checks a release must pass (tools\make_release.ps1 runs them on the package's own files before it zips them;
# docs/33 stage 0). Throws at the first failure.
#   1. the launcher: no click area drawn that nothing handles (check_launcher_hits.py); the loader: no game address
#      written into its shared code (check_addresses.py), its layers in their order (check_layers.py)
#   2. the launcher draws its 9 pages for all six games in both languages (--snap) and exits cleanly; with -LauncherBaseline
#      the pictures must be the same pixel for pixel as those saved there (-SaveLauncher <folder> saves them).
#      -LauncherFull adds what opens over the pages: the "?" panels, the confirmations, the drop-down lists (for a change
#      to the launcher; about 380 pictures, a few minutes)
#   3. each game program on the player's own unpacked games (never in the repository) runs to the timeout from an empty
#      hard disk: no unimplemented function, no unhandled exception, at least 300 frames, its load meter timing some
#      Direct3D functions. -Games names the folder holding the installed games, one folder each: every one found is run,
#      by the program its title ID calls for. -Ng04UpdateHdd: hard disk folders (comma-separated) each with a 2004 title
#      update installed (TDATA\54430003\$u), copied for a second run of each 2004 disc it updates (the loader's rule,
#      title_update.h: the same region, newer; the US 1.06.04, the European 1.14.05). Without -Games, 3 is refused unless
#      -NoGames says so.
#      Each run's setup lines (build, tables, patches, hooks) are kept with -SaveGames <folder> and must match those in
#      -GameBaseline <folder>.
#      The bundled programs found beside them (shared/known_xbes.inc, need Bundled: Black's arcade game, the SNES trilogy)
#      run too, for -BundledSeconds, started as their game starts them (a launch data page); no load meter needed there.
#      -OnlineHdd <hdd>: a hard disk folder with the port's registered online console (online_*.bin in it). With it each
#      2004 disc's downloader (NEW NOTICE!) runs too, online (Insignia), copied hard disk and a launch page as the game
#      leaves it, for -BundledSeconds: it waits at its sign-in page, so the same rules as above. It is the one Ninja
#      Gaiden program asking for supersampling (2x2; docs/35 section 8, the user 2026-12-12). Offline it goes back to the
#      game at once, so without -OnlineHdd it is not run (a warning says so).
#   4. with -SaveFingerprints <folder> or -FingerprintBaseline <folder>, each main program (and title update) runs again
#      -FingerprintRuns times for -FingerprintSeconds: fixed game clock, videos played, no seed files, every frame's
#      picture hashed, the sound recorded (tools/fingerprint.py: what a run shows, and whether a new run shows what all
#      the baseline's runs show; docs/35 step 1). -SaveFingerprints adds the runs to <folder>\<game>\run<n>.json (a
#      baseline is at least 2 runs, better 3: run it again to add more); -FingerprintBaseline compares each with them.
#      Ninja Gaiden (2004) has no attract demo (its CG plays, then the title waits), so its runs are driven from the empty
#      hard disk into chapter 1 ($Ng04Chapter1) and last 400 s at least.
#      -Only <names> keeps the games whose folder names are given (e.g. x21,ng04).
# The games run on the integrated GPU (-Gpu 1, Windows' per-program preference, removed afterwards; 2 = the dedicated one).
#   tools\ngb_checks.ps1 -Bin <folder of the programs> -Games <folder> [-Ng04UpdateHdd <hdd>] [-OnlineHdd <hdd>] [-NoGames] [-Seconds 40] [-BundledSeconds 20]
param([Parameter(Mandatory = $true)][string]$Bin, [string]$Games, [string[]]$Ng04UpdateHdd, [string]$OnlineHdd, [switch]$NoGames, [int]$Seconds = 40,
      [int]$BundledSeconds = 20,
      [int]$Gpu = 1, [string]$LauncherBaseline, [string]$SaveLauncher, [switch]$LauncherFull,
      [string]$SaveGames, [string]$GameBaseline,
      [string]$SaveFingerprints, [string]$FingerprintBaseline, [int]$FingerprintRuns = 1, [int]$FingerprintSeconds = 150,
      [string[]]$Only)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$Bin = (Resolve-Path -LiteralPath $Bin).Path
# The runtime beside a build's programs: hayabusa.dll, or blackrt.dll in builds before 2026-12-11
function Get-Runtime($dir) {
    foreach ($n in 'hayabusa.dll', 'blackrt.dll') { if (Test-Path -LiteralPath "$dir\$n") { return "$dir\$n" } }
    throw "no runtime (hayabusa.dll or blackrt.dll) in $dir"
}
$runtime = Get-Runtime $Bin
# the games run from another folder: every path made absolute here
if ($Games) { $Games = (Resolve-Path -LiteralPath $Games).Path }
# (split here too: powershell -File passes "a,b" as one string)
$Ng04UpdateHdd = @($Ng04UpdateHdd | ForEach-Object { $_ -split ',' } | Where-Object { $_ } | ForEach-Object { (Resolve-Path -LiteralPath $_).Path })
if ($OnlineHdd) {
    $OnlineHdd = (Resolve-Path -LiteralPath $OnlineHdd).Path
    if (-not (Test-Path -LiteralPath "$OnlineHdd\online_eeprom.bin")) { throw "-OnlineHdd: no online console in $OnlineHdd (online_eeprom.bin)" }
}
. "$PSScriptRoot\ng04_updates.ps1"
# 2004 from an empty hard disk into chapter 1, timed in frames (the fixed game clock): at the title START (the pad used
# once), START, NEW GAME, NORMAL; the opening CG plays (a first game cannot skip it), then A turns the Book of the
# Fiends' pages (left alone it starts over) and leaves the chapter card; play from frame 12120 (US, its title update;
# two runs side by side alike), 12480 (EU, its title update), 11040 (Japanese demo), 2026-12-11. Presses after that
# jump, at the same frames every run.
$Ng04Chapter1 = '4220:start*1200,4460:a*600,4700:start*80,4940:a,5180:a,' + ((0..14 | ForEach-Object { "$(9480 + $_ * 360):a" }) -join ',')
$Ng04Chapter1Seconds = 400
if ($LauncherBaseline) { $LauncherBaseline = (Resolve-Path -LiteralPath $LauncherBaseline).Path }
if ($GameBaseline) { $GameBaseline = (Resolve-Path -LiteralPath $GameBaseline).Path }
if ($SaveGames) { $SaveGames = [IO.Path]::GetFullPath([IO.Path]::Combine((Get-Location).Path, $SaveGames)) }
if ($SaveLauncher) { $SaveLauncher = [IO.Path]::GetFullPath([IO.Path]::Combine((Get-Location).Path, $SaveLauncher)) }
if ($SaveFingerprints) { $SaveFingerprints = [IO.Path]::GetFullPath([IO.Path]::Combine((Get-Location).Path, $SaveFingerprints)) }
if ($FingerprintBaseline) { $FingerprintBaseline = (Resolve-Path -LiteralPath $FingerprintBaseline).Path }
$Only = @($Only | ForEach-Object { $_ -split ',' } | Where-Object { $_ })
if (-not $Games -and -not $NoGames) { throw 'name the unpacked games with -Games <folder>, or say -NoGames to leave the game checks out' }
# On the project's drive, not C:
$work = "$root\dist\_checks-$PID"
New-Item -ItemType Directory -Force $work | Out-Null
$prefs = 'HKCU:\Software\Microsoft\DirectX\UserGpuPreferences'
try {
    # 1
    & python -I "$root\tools\check_launcher_hits.py" "$root\launcher\src\main.cpp"
    if ($LASTEXITCODE) { throw 'the launcher has a click area nothing handles' }
    # 1b: no game address written into the loader's shared code (check_addresses.py; docs/33 stage 1)
    & python -I "$root\tools\check_addresses.py"
    if ($LASTEXITCODE) { throw "a game's address is written into the loader's shared code" }
    # 1c: the loader's layers in their order (check_layers.py; docs/35 section 2.1)
    & python -I "$root\tools\check_layers.py"
    if ($LASTEXITCODE) { throw "the loader's shared code reaches into a game's files or asks which game it runs" }

    # 2: a copy of the launcher in a folder of its own (it writes launcher.ini beside itself). A game program running
    # anywhere adds "the game is running" to the settings pages, so the pictures would not compare: refused then.
    # The launcher tells it by the window class BlackLoaderWindow, which Dead or Alive's port uses too: a picture is taken
    # when no such window is open (waiting up to 10 minutes) and taken again when one opened meanwhile.
    Add-Type -Namespace NgbChecks -Name Win -MemberDefinition '[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern System.IntPtr FindWindowW(string c, string t);'
    function Game-Window { [NgbChecks.Win]::FindWindowW('BlackLoaderWindow', [NullString]::Value) -ne [IntPtr]::Zero }
    function Wait-NoGame {
        $until = (Get-Date).AddMinutes(10)
        while (Game-Window) {
            if ((Get-Date) -gt $until) { throw 'a game window (BlackLoaderWindow: this port or Dead or Alive''s) stayed open 10 minutes: the launcher''s pages show it' }
            Start-Sleep -Seconds 2
        }
    }
    $l = "$work\launcher"
    New-Item -ItemType Directory -Force $l | Out-Null
    $name = 'XBOX OG NINJA x DOA PC Launcher.exe' # docs/37 section 16; a build from before 2026-12-12: the old name
    if (-not (Test-Path -LiteralPath "$Bin\$name")) { $name = 'Ninja Gaiden Black&2004 PC Launcher.exe' }
    Copy-Item -LiteralPath "$Bin\$name" $l
    $exe = "$l\$name"
    # Each picture: a page, and with -LauncherFull also what opens over the pages (every "?" panel, every confirmation,
    # every drop-down list on the pages that hold them, the pad tab): what a change to the launcher's clicks must keep
    $shots = [System.Collections.Generic.List[object]]::new()
    foreach ($p in 0..8) { $shots.Add(@("p$p", @("$p"))) }
    # and each page scrolled to its end (--snap-bottom): what lies below the window's first screen, as the Install page's
    # games list with its seventh game, which drew outside its card in 1.1.0
    foreach ($p in 0..8) { $shots.Add(@("p$p-end", @('--snap-bottom', "$p"))) }
    # as if a game ran, and with a change not saved: their notes and refusals are longer than the page's usual words
    foreach ($p in 0..8) { $shots.Add(@("p$p-run", @('--as-running', "$p"))) }
    foreach ($p in 0..8) { $shots.Add(@("p$p-run-end", @('--as-running', '--snap-bottom', "$p"))) }
    foreach ($p in 2, 3, 4, 6) { $shots.Add(@("p$p-unsaved", @('--as-unsaved', "$p"))) }
    if ($LauncherFull) {
        . "$PSScriptRoot\launcher_counts.ps1" # $asks confirmations, $helps settings' helps, as app.h has them
        foreach ($h in @('image', 'installed', 'register', 'dlc') + (0..($helps - 1) | ForEach-Object { "$_" })) { $shots.Add(@("help-$h", @('--show-help', $h, '0'))) }
        foreach ($a in 1..$asks) { $shots.Add(@("ask-$a", @('--show-ask', "$a", '0'))) }
        foreach ($list in 'gpu', 'mode', 'aspect', 'window', 'shadow', 'aniso', 'aa', 'language', 'res', 'uninstall', 'padmap0', 'series') {
            foreach ($p in 1..4) { $shots.Add(@("list-$list-p$p", @('--tab', '1', '--show-list', $list, "$p"))) }
        }
        $shots.Add(@('pad-tab', @('--tab', '1', '4')))
    }
    $n = 0
    # every game's pages: the module keys launcher\src\games.cpp gives kGames, so a new game's are drawn without a list here
    $modules = @([regex]::Matches((Get-Content -LiteralPath "$root\launcher\src\games.cpp" -Raw), '\bg\.key = L"(\w+)"') | ForEach-Object { $_.Groups[1].Value })
    if ($modules.Count -lt 7) { throw "launcher\src\games.cpp: $($modules.Count) module keys read, 7 games expected at least" }
    foreach ($module in $modules) {
        foreach ($lang in 'zh', 'en') {
            foreach ($s in $shots) {
                $png = "$l\$module-$lang-$($s[0]).png"
                $page = $s[1][-1]
                $opts = @($s[1] | Select-Object -SkipLast 1)
                do {
                    Wait-NoGame
                    $proc = Start-Process -FilePath $exe -ArgumentList (@('--module', $module, '--lang', $lang, '--overflow', "`"$l\overflow.txt`"") + $opts + @('--snap', "`"$png`"", $page)) -WorkingDirectory $l -PassThru -Wait
                } while (Game-Window)
                if ($proc.ExitCode -or -not (Test-Path -LiteralPath $png) -or (Get-Item -LiteralPath $png).Length -lt 10000) {
                    throw "the launcher did not draw $($s[0]) of $module in $lang (exit $($proc.ExitCode))"
                }
                # every text fits its place (a folder's path cut short is meant: the mouse on it shows it whole)
                $over = @([IO.File]::ReadAllLines("$l\overflow.txt") | Where-Object { $_ -notmatch '^cut short: [A-Za-z]:\\' })
                if ($over) { throw "text that does not fit in $($s[0]) of $module in $lang`: $($over -join ' / ')" }
                $n++
            }
        }
    }
    "launcher: $n pictures drawn ($($shots.Count) per game and language$(if ($LauncherFull) { ': pages, panels, confirmations, lists' } else { ': the 9 pages, at the top and at the end' }))"
    if ($SaveLauncher) {
        New-Item -ItemType Directory -Force $SaveLauncher | Out-Null
        Copy-Item "$l\*.png" $SaveLauncher -Force
        "launcher: pictures saved in $SaveLauncher"
    }
    if ($LauncherBaseline) {
        & python -I "$root\tools\same_pictures.py" $LauncherBaseline $l
        if ($LASTEXITCODE) { throw "the launcher's pages differ from $LauncherBaseline" }
    }

    # 3
    if ($Games) {
        # Every installed game under -Games (a folder with default.xbe and the game's files; one with the program alone is
        # skipped), each by its own program (the XBE's title ID: 54430003 Ninja Gaiden 2004, else Ninja Gaiden Black), so a
        # build added to the port is run as soon as its files are there (docs/34 section 3). 2004 also with its title update.
        $runs = @()
        # The bundled programs (shared/known_xbes.inc, need Bundled), each run as its game starts it: with the launch data
        # page XAPI's XLaunchNewImage leaves (kernel/k_misc.cpp), the program's own title ID in it (with another the SNES
        # trilogy goes back at once) and the game's return path in the title's data.
        $bundled = @{}
        # A program's identity, as the loader and the launcher take it (shared/xbe_identity.h): its SHA-256 with
        # extract-xiso's changed start-up byte put back (E8 CA FD FF FF 85 C0 EB -> 7D)
        function Get-XbeId([string]$path) {
            $b = [IO.File]::ReadAllBytes($path)
            $s = [Text.Encoding]::GetEncoding(28591).GetString($b)
            $pat = -join ([char[]](0xE8, 0xCA, 0xFD, 0xFF, 0xFF, 0x85, 0xC0, 0xEB))
            for ($i = $s.IndexOf($pat, [StringComparison]::Ordinal); $i -ge 0; $i = $s.IndexOf($pat, $i + 8, [StringComparison]::Ordinal)) { $b[$i + 7] = 0x7D }
            $sha = [Security.Cryptography.SHA256]::Create()
            return ([BitConverter]::ToString($sha.ComputeHash($b)) -replace '-', '').ToLower()
        }
        foreach ($m in [regex]::Matches((Get-Content -LiteralPath "$root\shared\known_xbes.inc" -Raw), 'X\("([0-9a-f]{64})", "([^"]+)", [^,]+, Bundled,')) { $bundled[$m.Groups[1].Value] = $m.Groups[2].Value }
        function New-LaunchPage([string]$file, [uint32]$title, [string]$out) {
            $p = New-Object byte[] 4096
            $put = { param($at, [string]$s) $b = [Text.Encoding]::ASCII.GetBytes($s); [Array]::Copy($b, 0, $p, $at, $b.Length) }
            [BitConverter]::GetBytes($title).CopyTo($p, 4)
            & $put 8 "\Device\CdRom0;$file"
            # XAPI's own copy of the path, device and file apart (its length with the 0 at +0x216)
            [BitConverter]::GetBytes([uint16]1).CopyTo($p, 0x214); [BitConverter]::GetBytes([uint16]15).CopyTo($p, 0x216)
            & $put 0x21C '\Device\CdRom0'; & $put 0x22B $file
            # the title's data (+0x400): the game's "go back to D:\default.xbe" (2 at +0x220); what Black keeps after it
            # (+0x328 on, its own state) is left out: no bundled program needs it to start
            [BitConverter]::GetBytes([uint32]2).CopyTo($p, 0x620); & $put 0x624 'D:\default.xbe'
            [IO.File]::WriteAllBytes($out, $p)
        }
        foreach ($dir in Get-ChildItem -LiteralPath $Games -Directory | Sort-Object Name) {
            $x = Join-Path $dir.FullName 'default.xbe'
            if (-not (Test-Path -LiteralPath $x)) { continue }
            if ($Only -and $Only -notcontains $dir.Name) { continue }
            if (@(Get-ChildItem -LiteralPath $dir.FullName -File -Recurse).Count -lt 6) {
                Write-Warning "$($dir.Name): default.xbe without the game's files, skipped"
                continue
            }
            $b = [IO.File]::ReadAllBytes($x)
            $ng04 = Test-Ng04Xbe $b
            $exe = if ($ng04) { 'Ninja Gaiden.exe' } else { 'Ninja Gaiden Black.exe' }
            $runs += @{ exe = $exe; xbe = "$($dir.Name)\default.xbe"; name = $dir.Name; hdd = ''; ng04 = $ng04 }
            # with each title update it takes (tools\ng04_updates.ps1, the loader's rule)
            if ($ng04) {
                foreach ($uh in Get-Ng04UpdateHdds $b $Ng04UpdateHdd) {
                    $runs += @{ exe = $exe; xbe = "$($dir.Name)\default.xbe"; name = "$($dir.Name) title update"; hdd = $uh; ng04 = $true; tu = $true }
                }
                # its downloader, online (see the head: -OnlineHdd); a title update on that disk runs its own instead
                if (Test-Path -LiteralPath (Join-Path $dir.FullName 'downloader.xbe')) {
                    if ($OnlineHdd) {
                        $runs += @{ exe = $exe; xbe = "$($dir.Name)\downloader.xbe"; name = "$($dir.Name) downloader"; hdd = $OnlineHdd; page = 'downloader.xbe'; title = [uint32]0x54430003; online = $true }
                    } else { Write-Warning "$($dir.Name): its downloader was not run (no -OnlineHdd)" }
                }
            }
            foreach ($f in Get-ChildItem -LiteralPath $dir.FullName -File -Filter *.xbe | Sort-Object Name) {
                $h = Get-XbeId $f.FullName
                if (-not $bundled.ContainsKey($h)) { continue }
                $fb = [IO.File]::ReadAllBytes($f.FullName)
                $fc = [BitConverter]::ToUInt32($fb, 0x118) - [BitConverter]::ToUInt32($fb, 0x104)
                $runs += @{ exe = $exe; xbe = "$($dir.Name)\$($f.Name)"; name = "$($dir.Name) $($f.BaseName)"; hdd = ''; page = $f.Name; title = [BitConverter]::ToUInt32($fb, [int]$fc + 8) }
            }
        }
        if (-not $runs) { throw "no installed game under $Games" }
        # One run of $r in $work\game: the program, its runtime and (with $seeds) the seed files in a folder of their own
        # (the caches it writes stay there), an empty or copied hard disk; returns the exit code. $extra: more options.
        function Start-Game($r, [int]$secs, [string[]]$extra, [bool]$seeds) {
            $d = "$work\game"
            Remove-Item -Recurse -Force -LiteralPath $d -ErrorAction SilentlyContinue
            New-Item -ItemType Directory -Force $d | Out-Null
            Copy-Item -LiteralPath "$Bin\$($r.exe)", $runtime $d
            if ($seeds) {
                # seed\<game>\ (project\docs\35 section 5d): the package's own when -Bin is one, else the repository's
                $f = if (Test-Path -LiteralPath "$Bin\seed") { "$Bin\seed" } else { "$root\seed" }
                Copy-Item -Recurse -LiteralPath $f "$d\seed"
            }
            if ($r.hdd) { Copy-Item -Recurse -LiteralPath $r.hdd "$d\hdd" } else { New-Item -ItemType Directory -Force "$d\hdd" | Out-Null }
            $prog = "$d\$($r.exe)"
            Set-ItemProperty $prefs -Name $prog -Value "GpuPreference=$Gpu;"
            if ($r.page) { New-LaunchPage $r.page $r.title "$d\launch.bin"; $extra += @('--launch-data', "`"$d\launch.bin`"") }
            try {
                $proc = Start-Process -FilePath $prog -WorkingDirectory $d -PassThru -ArgumentList (@(
                    "`"$(Join-Path $Games $r.xbe)`"", '--background', $(if ($r.online) { '--online' } else { '--offline' }), '--window', '1280x720', '--timeout', $secs,
                    '--shot-every', '100000000', '--hdd', "`"$d\hdd`"", '--log', "`"$d\game.log`"") + $extra)
                if (-not $proc.WaitForExit(($secs + 120) * 1000)) { Stop-Process -Id $proc.Id -Force; throw "$($r.name): still running $($secs + 120) s after start" }
            } finally { Remove-ItemProperty $prefs -Name $prog -ErrorAction SilentlyContinue }
            $proc.ExitCode
        }
        foreach ($r in $runs) {
            $d = "$work\game"
            $log = "$d\game.log"
            $secs = if ($r.page) { $BundledSeconds } else { $Seconds }
            $exit = Start-Game $r $secs @() $true
            $text = if (Test-Path -LiteralPath $log) { Get-Content -LiteralPath $log -Raw } else { '' }
            $faults = [regex]::Matches($text, 'UNIMPLEMENTED|exiting with code 1 \(unhandled').Count
            $frames = ([regex]::Matches($text, 'frame (\d+) presented') | ForEach-Object { [int]$_.Groups[1].Value } | Measure-Object -Maximum).Maximum
            $timed = if ($text -match 'the time of (\d+) Direct3D functions') { [int]$Matches[1] } else { 0 }
            $timeout = $text -match 'exit requested: timeout'
            # the title update's run must really be the update (main.cpp: the disc's program swapped for it)
            if ($r.tu -and $text -notmatch 'the title update on the hard disk runs instead') { throw "$($r.name): the disc's program ran, not the update in $($r.hdd)" }
            # the load meter times the main programs' Direct3D only (the bundled ones have no loading)
            if ($faults -or -not $timeout -or $frames -lt 300 -or ($timed -lt 1 -and -not $r.page)) {
                $keep = "$root\dist\check-$($r.name -replace '[^\w]', '_').log"
                Copy-Item -LiteralPath $log $keep -ErrorAction SilentlyContinue
                throw "$($r.name): $faults faults, $([int]$frames) frames, $timed Direct3D functions timed, ran to the timeout: $timeout (exit $exit; log $keep)"
            }
            # What the program was given before it started: its build, tables, patches and hooks, as the log's setup lines say
            # (docs/34 section 3: a patch quietly not installed shows nowhere else). Kept with -SaveGames, compared with -GameBaseline.
            # Every line of the main thread before the game's first instruction (tools\startup_log.py, the one rule for both
            # series): a list of the lines to keep let a new patch's line go unseen. Baselines from before 2026-12-19 kept
            # that list's lines only: save them again.
            $tag = $r.name -replace '[^\w]', '_'
            $out = @(& python -I "$root\tools\startup_log.py" keep $log $d $tag $(if ($SaveGames) { $SaveGames } else { '-' }) $(if ($GameBaseline) { $GameBaseline } else { '-' }))
            if ($LASTEXITCODE) { throw "$($r.name): $($out -join "`n")" }
            "$($r.name): $secs s, $frames frames, $timed Direct3D functions timed, no faults, $($out[-1]) setup lines$(if ($GameBaseline) { ' as the baseline' })"

            # 4: the fingerprint runs (main programs only: a bundled program's picture follows its own timer)
            if ($r.page -or -not ($SaveFingerprints -or $FingerprintBaseline)) { continue }
            $fpSecs, $fpExtra = $FingerprintSeconds, @()
            if ($r.ng04) { $fpSecs, $fpExtra = [Math]::Max($FingerprintSeconds, $Ng04Chapter1Seconds), @('--press', $Ng04Chapter1) }
            for ($k = 0; $k -lt $FingerprintRuns; $k++) {
                $exit = Start-Game $r $fpSecs (@('--timer-vblank', '--frame-hashes', "`"$d\hashes.txt`"",
                                                 '--wav', "`"$d\out.wav`"") + $fpExtra) $false
                if (-not (Test-Path -LiteralPath "$d\hashes.txt")) { throw "$($r.name): the fingerprint run wrote no frame hashes (exit $exit)" }
                $json = "$work\fingerprint.json"
                & python -I "$root\tools\fingerprint.py" summarize $d $json | Out-Null
                if ($LASTEXITCODE) { throw "$($r.name): the fingerprint run could not be summarized" }
                if ($FingerprintBaseline) {
                    $base = @(Get-ChildItem -LiteralPath "$FingerprintBaseline\$tag" -Filter 'run*.json' -ErrorAction SilentlyContinue | ForEach-Object FullName)
                    if ($base.Count -lt 2) { throw "$($r.name): no fingerprint baseline in $FingerprintBaseline\$tag (2 runs at least)" }
                    "$($r.name): fingerprint against $($base.Count) baseline runs"
                    & python -I "$root\tools\fingerprint.py" compare $json @base
                    if ($LASTEXITCODE) { throw "$($r.name): its fingerprint does not match the baseline (tools/fingerprint.py)" }
                }
                if ($SaveFingerprints) {
                    New-Item -ItemType Directory -Force "$SaveFingerprints\$tag" | Out-Null
                    $n = 1
                    while (Test-Path -LiteralPath "$SaveFingerprints\$tag\run$n.json") { $n++ }
                    Copy-Item -LiteralPath $json "$SaveFingerprints\$tag\run$n.json"
                    "$($r.name): fingerprint run $n saved"
                }
            }
        }
    } else { Write-Warning 'the games were not run (-NoGames)' }
} finally {
    Remove-Item -Recurse -Force -LiteralPath $work -ErrorAction SilentlyContinue
}
'all checks passed'
