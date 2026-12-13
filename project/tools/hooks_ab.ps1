param([string]$Old, [string]$New, [string]$Out, [string]$List, [int]$Seconds = 5)
# Every program of the list (project/tools/program_list.py's output: every known build found on this machine) on the old
# and the new build: --hooks-dump and the setup lines, each run on an empty hard disk of its own, deleted after.
# Prints SAME / DIFF per program; a run that did not recognise its program (the log's "xbe: sha256" line not the
# list's hash) or wrote no hooks dump is BAD, so a program that never got going cannot pass as SAME.
# Runs with --background --offline: no window in front, no network.
$ErrorActionPreference = 'Stop'
$runs = @()
foreach ($line in Get-Content -LiteralPath $List) {
    if (-not $line.Trim()) { continue }
    $f = $line -split "`t"
    $runs += @{ tag = $f[0]; profile = $f[1]; sha = $f[4]; xbe = $f[5]; exe = $f[6] }
}
if (-not $runs) { "no programs in $List"; exit 1 }

$prefs = 'HKCU:\Software\Microsoft\DirectX\UserGpuPreferences'
New-Item -ItemType Directory -Force $Out | Out-Null
$same = 0; $diff = 0; $bad = 0
foreach ($r in $runs) {
    $res = @{}
    foreach ($side in @(@{ n = 'old'; bin = $Old }, @{ n = 'new'; bin = $New })) {
        $free = (Get-PSDrive E).Free
        if ($free -lt 1.5GB) { "stopped before $($r.tag) $($side.n): E: has $([math]::Round($free / 1GB, 2)) GB free"; exit 1 }
        $d = Join-Path $Out "$($side.n)_$($r.tag)"
        New-Item -ItemType Directory -Force "$d\hdd" | Out-Null
        $prog = Join-Path $side.bin $r.exe
        $hadPref = $null -ne (Get-ItemProperty $prefs -Name $prog -ErrorAction SilentlyContinue)
        if (-not $hadPref) { Set-ItemProperty $prefs -Name $prog -Value 'GpuPreference=2;' }
        # A program that starts another (XLaunchNewImage) passes the next one the same --hooks-dump, and its log name
        # with the next program's stem (kernel/k_misc.cpp relaunch: "game.log" for default.xbe): so the log is named
        # by this program (game.<stem>.log, kept), and its dump is copied as soon as it is written (at the hooks'
        # install, well before the program could start another), before the next program writes over it.
        $stem = [IO.Path]::GetFileNameWithoutExtension($r.xbe)
        $logFile = "$d\game.$stem.log"
        Remove-Item -LiteralPath "$d\hooks.txt", "$d\hooks.first.txt" -ErrorAction SilentlyContinue
        try {
            $p = Start-Process -FilePath $prog -WorkingDirectory $side.bin -PassThru -ArgumentList @(
                "`"$($r.xbe)`"", '--background', '--offline', '--window', '1280x720', '--timeout', $Seconds,
                '--hdd', "`"$d\hdd`"", '--log', "`"$logFile`"", '--hooks-dump', "`"$d\hooks.txt`"")
            $deadline = (Get-Date).AddSeconds($Seconds + 60)
            while (-not $p.HasExited -and (Get-Date) -lt $deadline) {
                if (-not (Test-Path -LiteralPath "$d\hooks.first.txt") -and (Test-Path -LiteralPath "$d\hooks.txt") -and
                    (Select-String -LiteralPath $logFile -Pattern 'starting XBE entry point' -SimpleMatch -Quiet -ErrorAction SilentlyContinue)) {
                    # the entry point is logged after the hooks are installed and the dump written (main.cpp)
                    Copy-Item -LiteralPath "$d\hooks.txt" "$d\hooks.first.txt"
                }
                Start-Sleep -Milliseconds 50
            }
            if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force; "$($r.tag) $($side.n): killed" }
            # not copied while it ran (it ended, or started another program, between two looks): hooks.txt is still its
            # own when it started none, or when the loader named the next program's dump apart (hooks.<stem>.txt, from
            # the per-program dumps on); a dump this program logged as empty is empty whatever came after
            if (-not (Test-Path -LiteralPath "$d\hooks.first.txt")) {
                $relaunched = Select-String -LiteralPath $logFile -Pattern 'XLaunchNewImage' -SimpleMatch -Quiet -ErrorAction SilentlyContinue
                if ($relaunched) {
                    # the next program writes its dump (apart, or over hooks.txt on an older loader) before its entry point:
                    # wait for that line in its log, so the dump in the folder is decided (a boot program ends 0.07 s in)
                    $until = (Get-Date).AddSeconds(30)
                    while ((Get-Date) -lt $until -and -not (Get-ChildItem -LiteralPath $d -Filter 'game.*.log' |
                            Where-Object { $_.FullName -ne $logFile } |
                            Where-Object { Select-String -LiteralPath $_.FullName -Pattern 'starting XBE entry point' -SimpleMatch -Quiet })) {
                        Start-Sleep -Milliseconds 100
                    }
                }
                $apart = Get-ChildItem -LiteralPath $d -Filter 'hooks.*.txt' | Where-Object { $_.Name -ne 'hooks.first.txt' }
                $empty = Select-String -LiteralPath $logFile -Pattern 'hooks: --hooks-dump: 0 lines written' -SimpleMatch -Quiet -ErrorAction SilentlyContinue
                if ((Test-Path -LiteralPath "$d\hooks.txt") -and (-not $relaunched -or $apart)) { Copy-Item -LiteralPath "$d\hooks.txt" "$d\hooks.first.txt" }
                elseif ($empty) { New-Item -ItemType File -Force "$d\hooks.first.txt" | Out-Null }
            }
        } finally { if (-not $hadPref) { Remove-ItemProperty $prefs -Name $prog -ErrorAction SilentlyContinue } }
        # a program that starts another (XLaunchNewImage: the downloader, Dead or Alive's boot program) ends as it starts the
        # new one: wait for every process of this build to end before the disk is deleted
        $until = (Get-Date).AddSeconds($Seconds + 60)
        while ((Get-Process | Where-Object { $_.Path -like "$($side.bin)\*" }) -and (Get-Date) -lt $until) { Start-Sleep -Milliseconds 500 }
        Get-Process | Where-Object { $_.Path -like "$($side.bin)\*" } | ForEach-Object { "$($r.tag) $($side.n): killed $($_.ProcessName) $($_.Id)"; Stop-Process -Id $_.Id -Force }
        for ($i = 0; $i -lt 10 -and (Test-Path -LiteralPath "$d\hdd"); $i++) {
            try { Remove-Item -Recurse -Force -LiteralPath "$d\hdd" -ErrorAction Stop } catch { Start-Sleep -Seconds 1 }
        }
        if (Test-Path -LiteralPath "$d\hdd") { "$($r.tag) $($side.n): its disk could not be deleted"; exit 1 }
        $log = if (Test-Path -LiteralPath $logFile) { Get-Content -LiteralPath $logFile -Raw } else { '' }
        $chained = ([regex]::Matches($log, 'XLaunchNewImage')).Count
        $recognised = $log -match ("xbe: sha256 " + $r.sha + " \((?!UNKNOWN)")
        $setup = @()
        foreach ($l in ($log -split "`r?`n")) {
            $t = $l -replace '^\s*[\d.]+ \[\s*\d+\] ', ''
            if ($t -match '^starting XBE entry point') { break }
            if ($t -match '^(xbe: sha256|fs patch:|kernel: |hooks:|\[dsound\] I3DL2|game load:|fiber:|rdtsc:|exit menu:|ng04 exit menu:|music 5\.1:|\[cputex\]|\[sound\]|\[hud\]|live boxes:|image: game code|aspect|wide)') { $setup += $t }
        }
        $setup | Set-Content -LiteralPath "$d\setup.txt" -Encoding utf8
        $hooks = if (Test-Path -LiteralPath "$d\hooks.first.txt") { [string](Get-Content -LiteralPath "$d\hooks.first.txt" -Raw) } else { $null }
        $res[$side.n] = @{ hooks = $hooks; setup = ($setup -join "`n"); n = if ($hooks) { ($hooks -split "`n").Count } else { 0 };
                           chained = $chained; ok = $recognised -and (Test-Path -LiteralPath "$d\hooks.first.txt") }
    }
    if (-not ($res.old.ok -and $res.new.ok)) {
        $bad++
        '{0,-34} BAD  old: {1}, new: {2} (program not recognised or no hooks dump)' -f $r.tag,
            $(if ($res.old.ok) { 'ok' } else { 'failed' }), $(if ($res.new.ok) { 'ok' } else { 'failed' })
        continue
    }
    $ok = $res.old.hooks -eq $res.new.hooks -and $res.old.setup -eq $res.new.setup
    if ($ok) { $same++ } else { $diff++ }
    '{0,-34} {1} hooks {2} lines, setup {3}{4}' -f $r.tag, $(if ($ok) { 'SAME' } else { 'DIFF' }), $res.new.n,
        $(if ($res.old.setup -eq $res.new.setup) { 'same' } else { 'differs' }), $(if ($res.new.chained) { ', XLaunchNewImage in the log' } else { '' })
}
"$($runs.Count) programs: $same same, $diff differ, $bad bad"
if ($bad) { exit 1 }
