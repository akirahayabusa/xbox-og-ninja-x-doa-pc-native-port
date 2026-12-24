# The Dead or Alive part of the checks a release must pass (tools\make_release.ps1 runs it after tools\ngb_checks.ps1, on
# the files about to be zipped, and packs nothing when it throws). From doa-native's tools\doa_checks.ps1 (doa-v1.1.0-final);
# what ngb_checks.ps1 does for both series is left out: the launcher's controls (check_launcher_hits.py), its pages in
# both languages, the clicks.
#   1. the two tests of Dead or Alive's input (ports_test: a controller for each player; padkeys_test: two players on one
#      keyboard). They run when they are built (loader\CMakeLists.txt: POST_BUILD, and hayabusa depends on both), so no
#      hayabusa.dll is made while one fails; with -Tests <build folder> they run here again.
#   2. each Dead or Alive program starts its game and draws for -Seconds with no stop and no fault, as a player has it:
#      the program, hayabusa.dll and the package's seed\ copied into a folder of their own (the game writes cache\ and
#      logs\ beside itself, which must not end up in the package), an empty hard disk. The games are the player's own
#      unpacked ones, never in the repository: -Games names the folder or folders that hold them (dou, doa3, doa3eu, doa3jp,
#      doa3as, doax, and Tenchu 3's discs tenchu3\disc_us, disc_eu, disc_jp, disc_zh: it has no checks of its own). One missing
#      stops the check before any game runs; -AllowMissing (by hand, never for a release) leaves it out with a warning.
#      -Programs: the package's game programs; one that neither this script nor ngb_checks.ps1 starts stops it too.
#      Each run's setup lines (the first program's log up to the game's first instruction, tools\startup_log.py, as
#      ngb_checks.ps1) are kept with -SaveGames <folder> and must match those in -GameBaseline <folder>, in order.
# Throws at the first failure. Without -Games, 2 is refused unless -NoGames says so.
#   tools\doa_checks.ps1 -Bin <the package's folder> [-Games <folder>[,<folder>]] [-AllowMissing] [-NoGames] [-Tests <build>\RelWithDebInfo] [-Seconds 45]
#       [-SaveGames <folder>] [-GameBaseline <folder>]
param([Parameter(Mandatory = $true)][string]$Bin, [string[]]$Games, [switch]$AllowMissing, [string[]]$Programs, [switch]$NoGames, [string]$Tests, [int]$Seconds = 45,
      [string]$SaveGames, [string]$GameBaseline)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$Bin = (Resolve-Path -LiteralPath $Bin).Path
if (-not $Games -and -not $NoGames) { throw 'name the unpacked Dead or Alive games with -Games <folder>, or say -NoGames to leave the game runs out' }
$runtime = 'hayabusa.dll'
if ($GameBaseline) { $GameBaseline = (Resolve-Path -LiteralPath $GameBaseline).Path }
if ($SaveGames) { $SaveGames = [IO.Path]::GetFullPath([IO.Path]::Combine((Get-Location).Path, $SaveGames)) }
$work = Join-Path ([IO.Path]::GetTempPath()) "doa_checks_$PID"
New-Item -ItemType Directory -Force $work | Out-Null
try {
    # 1
    if ($Tests) {
        foreach ($t in 'ports_test.exe', 'padkeys_test.exe') {
            $exe = Join-Path (Resolve-Path -LiteralPath $Tests).Path $t
            if (-not (Test-Path -LiteralPath $exe)) { throw "no $t in $Tests`: build the test targets" }
            $out = & $exe
            if ($LASTEXITCODE) { $out | Select-String 'FAIL'; throw "$t failed" }
            "${t}: all passed"
        }
    } else { 'ports_test, padkeys_test: passed when hayabusa.dll was built (it depends on both)' }

    # 2
    if ($Games) {
        # through powershell -File "a,b" arrives as one string
        $folders = @($Games | ForEach-Object { $_ -split ',' } | Where-Object { $_ } | ForEach-Object { (Resolve-Path -LiteralPath $_).Path })
        $runs = @(
            @{ exe = 'Dead or Alive 2 Ultimate.exe'; xbe = 'dou\DOA2.xbe'; name = 'DOA2U' },
            # the disc's entry program, which only starts DOA2.xbe or Doa1.xbe: the launcher never gives it, but the game comes
            # back to it after a title update (update.xbe) and from the Xbox Live dashboard (CdRom0;default.xbe)
            @{ exe = 'Dead or Alive 2 Ultimate.exe'; xbe = 'dou\default.xbe'; name = 'DOA2U (the disc''s default.xbe)'; boot = $true },
            @{ exe = 'Dead or Alive 1 Ultimate.exe'; xbe = 'dou\Doa1.xbe'; name = 'DOA1U' },
            @{ exe = 'Dead or Alive 3.exe'; xbe = 'doa3\default.xbe'; name = 'DOA3 (US)' },
            @{ exe = 'Dead or Alive 3.exe'; xbe = 'doa3eu\Default.xbe'; name = 'DOA3 (Europe)' },
            @{ exe = 'Dead or Alive 3.exe'; xbe = 'doa3jp\Default.xbe'; name = 'DOA3 (Japan)' },
            @{ exe = 'Dead or Alive 3.exe'; xbe = 'doa3as\default.xbe'; name = 'DOA3 (Asia)' },
            @{ exe = 'Dead or Alive Xtreme Beach Volleyball.exe'; xbe = 'doax\default.xbe'; name = 'DOAX' },
            @{ exe = 'Tenchu Return from Darkness.exe'; xbe = 'tenchu3\disc_us\default.xbe'; name = 'Tenchu 3 (US)' },
            @{ exe = 'Tenchu Return from Darkness.exe'; xbe = 'tenchu3\disc_eu\default.xbe'; name = 'Tenchu 3 (Europe)' },
            @{ exe = 'Tenchu Return from Darkness.exe'; xbe = 'tenchu3\disc_jp\default.xbe'; name = 'Tenchu 3 (Japan)' },
            @{ exe = 'Tenchu Return from Darkness.exe'; xbe = 'tenchu3\disc_zh\default.xbe'; name = 'Tenchu 3 (Chinese translation)' })
        $started = @('Ninja Gaiden Black.exe', 'Ninja Gaiden.exe') + @($runs | ForEach-Object { $_.exe }) # ngb_checks.ps1's two
        $unstarted = @($Programs | Where-Object { $_ -and $started -notcontains $_ })
        if ($unstarted) { throw "no check starts $($unstarted -join ', '): add it to `$runs here" }
        foreach ($r in $runs) {
            $r.path = $folders | ForEach-Object { Join-Path $_ $r.xbe } | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
        }
        $missing = @($runs | Where-Object { -not $_.path })
        if ($missing) {
            $what = "not in $($folders -join ' or '): $(($missing | ForEach-Object { "$($_.name) ($($_.xbe))" }) -join ', ')"
            if (-not $AllowMissing) { throw $what }
            Write-Warning "$what; not checked"
        }
        foreach ($r in $runs) {
            if (-not $r.path) { continue }
            $xbe = $r.path
            foreach ($f in $r.exe, $runtime) { if (-not (Test-Path -LiteralPath "$Bin\$f")) { throw "$f is not in $Bin" } }
            $d = "$work\game"
            Remove-Item -Recurse -Force -LiteralPath $d -ErrorAction SilentlyContinue
            New-Item -ItemType Directory -Force "$d\hdd" | Out-Null
            Copy-Item -LiteralPath "$Bin\$($r.exe)", "$Bin\$runtime" $d
            if (Test-Path -LiteralPath "$Bin\seed") { Copy-Item -Recurse -LiteralPath "$Bin\seed" "$d\seed" }
            $log = "$d\game.log"
            $proc = Start-Process -FilePath "$d\$($r.exe)" -WorkingDirectory $d -PassThru -ArgumentList @(
                '--background', '--offline', '--timeout', $Seconds, '--shot-every', '100000000', '--hdd', "`"$d\hdd`"", '--log', "`"$log`"", "`"$xbe`"")
            # the game may start itself again (XLaunchNewImage, a restart): wait for every process of this program, all logs
            $until = (Get-Date).AddSeconds($Seconds + 90)
            $proc.WaitForExit(($Seconds + 90) * 1000) | Out-Null
            while ($mine = @(Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq "$d\$($r.exe)" })) {
                if ((Get-Date) -gt $until) { $mine | Stop-Process -Force -Confirm:$false; throw "$($r.name): still running $($Seconds + 90) s after start" }
                Start-Sleep 1
            }
            $first = if (Test-Path -LiteralPath $log) { Get-Content -LiteralPath $log -Raw } else { '' }
            $text = (Get-ChildItem -LiteralPath $d -Filter 'game*.log' | ForEach-Object { Get-Content -LiteralPath $_.FullName -Raw }) -join "`n"
            if ($r.boot -and $first -notmatch 'relaunched as process \d+.* on .*\\(DOA2|Doa1)\.xbe') {
                New-Item -ItemType Directory -Force "$root\dist" | Out-Null
                Copy-Item -LiteralPath $log "$root\dist\check-DOA2U_default_xbe.log" -ErrorAction SilentlyContinue
                throw "$($r.name): did not start DOA2.xbe or Doa1.xbe (exit $($proc.ExitCode); its log in dist\)"
            }
            $faults = [regex]::Matches($text, 'UNIMPLEMENTED (D3D|DSOUND|XPP|kernel)|VIOLATION|UNHANDLED').Count
            $frames = [regex]::Matches($text, 'frame (\d+) presented') | ForEach-Object { [int]$_.Groups[1].Value } | Measure-Object -Maximum
            $timeout = $text -match 'exit requested: timeout'
            if ($faults -or -not $timeout -or $frames.Maximum -lt 300) {
                New-Item -ItemType Directory -Force "$root\dist" | Out-Null
                Copy-Item -LiteralPath $log "$root\dist\check-$($r.name -replace '[^\w]', '_').log" -ErrorAction SilentlyContinue
                throw "$($r.name): $faults faults, $([int]$frames.Maximum) frames, ran to the timeout: $timeout (exit $($proc.ExitCode); its log in dist\)"
            }
            $out = @(& python -I "$root\tools\startup_log.py" keep $log $d ($r.name -replace '[^\w]', '_') $(if ($SaveGames) { $SaveGames } else { '-' }) $(if ($GameBaseline) { $GameBaseline } else { '-' }))
            if ($LASTEXITCODE) { throw "$($r.name): $($out -join "`n")" }
            "$($r.name): ran ${Seconds} s, $([int]$frames.Maximum) frames, no faults, $($out[-1]) setup lines$(if ($GameBaseline) { ' as the baseline' })"
        }
    } else { Write-Warning 'the Dead or Alive games were not run (-NoGames)' }
} finally {
    Remove-Item -Recurse -Force -LiteralPath $work -ErrorAction SilentlyContinue
}
'Dead or Alive: all checks passed'
